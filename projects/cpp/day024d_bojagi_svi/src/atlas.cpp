#include "atlas.hpp"
#include "alloc_probe.hpp"
#include "svi_detect.hpp"
#include "treehash.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <mutex>
#include <thread>

namespace bojagi {

namespace {

alignas(64) double g_k_table[kNK];
std::once_flag g_k_once;

struct PartialAgg {
    int64_t series_count{0};
    int64_t neg_grid_count{0};
    int64_t neg_R_count{0};
    int64_t lee_class2_count{0};
    int64_t lee_safe_count{0};
    int64_t lee_safe_arb_count{0};
    double sum_g_min_grid{0.0};
    double min_g_min_grid{1e300};
    int64_t sum_neg_count{0};

    void add_series(int lee_cls, int neg_cnt, int det_neg_R, double g_min_grid) noexcept {
        ++series_count;
        if (neg_cnt > 0) ++neg_grid_count;
        if (det_neg_R != 0) ++neg_R_count;
        if (lee_cls == 2) ++lee_class2_count;
        if (lee_cls == 0) {
            ++lee_safe_count;
            if (det_neg_R != 0) ++lee_safe_arb_count;
        }
        sum_g_min_grid += g_min_grid;
        if (g_min_grid < min_g_min_grid) min_g_min_grid = g_min_grid;
        sum_neg_count += neg_cnt;
    }

    void merge_from(const PartialAgg& o) noexcept {
        series_count += o.series_count;
        neg_grid_count += o.neg_grid_count;
        neg_R_count += o.neg_R_count;
        lee_class2_count += o.lee_class2_count;
        lee_safe_count += o.lee_safe_count;
        lee_safe_arb_count += o.lee_safe_arb_count;
        sum_g_min_grid += o.sum_g_min_grid;
        if (o.min_g_min_grid < min_g_min_grid) min_g_min_grid = o.min_g_min_grid;
        sum_neg_count += o.sum_neg_count;
    }
};

struct EnumRec {
    int neg_count;
    int neg_runs;
    int first_neg;
    int last_neg;
    double g_min_grid;
    double w_min_grid;
};

struct BlockOutput {
    int iw{0};
    int irho{0};
    int64_t cells{0};
    int64_t series{0};
    uint64_t digest{0};
    uint64_t enum_fwd{0};
    uint64_t enum_mir{0};

    double max_a1{0.0};
    double max_a2_wstar{0.0};
    double max_a2_wdef{0.0};

    int64_t lee0{0}, lee1{0}, lee2{0};
    int64_t neg_grid_cnt{0}, neg_R_cnt{0};
    int64_t lee_safe_arb{0}, arb_out_only{0};
    int64_t h1_viol{0};
    int64_t h2_m1{0}, h2_m2{0}, h2_m3{0};
    int64_t h3_pass{0}, h3_tot{0};
    int64_t self_mir_cnt{0}, self_mir_mis{0};
    int64_t non_finite{0}, bounds_viol{0};

    // Per-block partial atlas aggregations (fixed small size: nb <= 50, nsig <= 30, nm <= 15).
    std::array<PartialAgg, kFullNB> agg_b{};
    std::array<PartialAgg, kFullNSig> agg_sig{};
    std::array<PartialAgg, kFullNM> agg_m{};

    // Bitset of det_neg_R for every series in this block (at most 22,500 bits = 2,813 bytes) for H4.
    std::vector<uint8_t> det_neg_bits;
    std::vector<SeriesSampleRow> samples;
};

inline uint64_t hash_enum_rec(uint64_t h, int neg_cnt, int neg_runs, int first_neg, int last_neg,
                              double g_min_grid, double w_min_grid) noexcept {
    char buf[128];
    char* p = buf;
    p = append_i64(p, neg_cnt); *p++ = '|';
    p = append_i64(p, neg_runs); *p++ = '|';
    p = append_i64(p, first_neg); *p++ = '|';
    p = append_i64(p, last_neg); *p++ = '|';
    p = append_hex_double(p, g_min_grid); *p++ = '|';
    p = append_hex_double(p, w_min_grid); *p++ = '\n';
    return fnv1a64_update(h, buf, static_cast<std::size_t>(p - buf));
}

inline uint64_t hash_series_rec(
    int64_t sid,
    int neg_cnt, int neg_runs, int first_neg, int last_neg, int j_gmin, int lee_cls,
    double g_min_grid, double w_min_grid,
    const ButterflyDetectResult& det) noexcept {
    char buf[256];
    char* p = buf;
    p = append_i64(p, sid); *p++ = '|';
    p = append_i64(p, neg_cnt); *p++ = '|';
    p = append_i64(p, neg_runs); *p++ = '|';
    p = append_i64(p, first_neg); *p++ = '|';
    p = append_i64(p, last_neg); *p++ = '|';
    p = append_i64(p, j_gmin); *p++ = '|';
    p = append_i64(p, lee_cls); *p++ = '|';
    p = append_hex_double(p, g_min_grid); *p++ = '|';
    p = append_hex_double(p, w_min_grid); *p++ = '|';
    p = append_i64(p, det.det_neg_R); *p++ = '|';
    p = append_i64(p, det.det_neg_in); *p++ = '|';
    p = append_i64(p, det.det_intervals); *p++ = '|';
    p = append_i64(p, det.det_wing); *p++ = '|';
    p = append_hex_double(p, det.det_gmin); *p++ = '|';
    p = append_hex_double(p, det.det_k_gmin); *p++ = '\n';
    return fnv1a64_update(fnv1a64_init(), buf, static_cast<std::size_t>(p - buf));
}

// Core cell-loop + detector kernel for a single series (zero heap allocations).
struct SeriesEvalScratch {
    double g_min_grid{1e300};
    double w_min_grid{1e300};
    int j_gmin{0};
    int neg_count{0};
    int neg_runs{0};
    int first_neg{-1};
    int last_neg{-1};
    int recorded_runs{0};
    int run_lo[16]{};
    int run_hi[16]{};
    int non_finite{0};
    int bounds_viol{0};
    ButterflyDetectResult det{};
};

inline void eval_series_kernel(const RawSVI& raw, double w_min, SeriesEvalScratch& sc) noexcept {
    const double a = raw.a;
    const double b = raw.b;
    const double rho = raw.rho;
    const double m = raw.m;
    const double s2 = raw.sigma * raw.sigma;
    const double half_bs2 = 0.5 * b * s2;

    double gmin = 1e300;
    double wming = 1e300;
    int jmin = 0;
    int neg_cnt = 0;
    int neg_runs = 0;
    int first_neg = -1;
    int last_neg = -1;
    int rec_runs = 0;
    bool in_neg = false;
    int nf = 0;
    int bv = 0;

    for (int j = 0; j < kNK; ++j) {
        const double k = g_k_table[j];
        const double x = k - m;
        const double s = std::sqrt(x * x + s2);
        const double inv_s = 1.0 / s;
        const double w = a + b * (rho * x + s);
        const double inv_w = 1.0 / w;
        const double w1 = b * (rho + x * inv_s);
        const double t1 = 1.0 - 0.5 * (k * w1) * inv_w;
        const double t2 = 0.25 * (w1 * w1) * (inv_w + 0.25);
        const double g = (t1 * t1 - t2) + half_bs2 * (inv_s * inv_s * inv_s);

        if (w < wming) wming = w;
        if (g < gmin) {
            gmin = g;
            jmin = j;
        }
        if (g < 0.0) {
            ++neg_cnt;
            if (!in_neg) {
                ++neg_runs;
                in_neg = true;
                if (first_neg < 0) first_neg = j;
                if (rec_runs < 16) {
                    sc.run_lo[rec_runs] = j;
                    sc.run_hi[rec_runs] = j;
                    ++rec_runs;
                }
            } else if (rec_runs > 0 && rec_runs <= 16) {
                sc.run_hi[rec_runs - 1] = j;
            }
            last_neg = j;
        } else {
            in_neg = false;
        }
    }

    if (!(wming > 0.0) || wming < w_min - 1e-14) ++bv;
    if (!std::isfinite(gmin) || !std::isfinite(wming)) ++nf;

    sc.g_min_grid = gmin;
    sc.w_min_grid = wming;
    sc.j_gmin = jmin;
    sc.neg_count = neg_cnt;
    sc.neg_runs = neg_runs;
    sc.first_neg = first_neg;
    sc.last_neg = last_neg;
    sc.recorded_runs = rec_runs;
    sc.non_finite = nf;
    sc.bounds_viol = bv;

    sc.det = svi_butterfly_detect(raw, g_k_table[0], g_k_table[kNK - 1]);
    if (!std::isfinite(sc.det.det_gmin) || !std::isfinite(sc.det.det_k_gmin)) {
        ++sc.non_finite;
    }
}

void eval_single_block(
    const LayerAConfig& cfg,
    int iw_pos,
    int irho_pos,
    std::vector<EnumRec>& enum_scratch,
    BlockOutput& out) {
    const int iw = cfg.iw_vals[static_cast<std::size_t>(iw_pos)];
    const int irho = cfg.irho_vals[static_cast<std::size_t>(irho_pos)];
    const int nm = static_cast<int>(cfg.im_vals.size());
    const int nsig = static_cast<int>(cfg.isig_vals.size());
    const int nb = static_cast<int>(cfg.ib_vals.size());
    const int n_series_blk = nm * nsig * nb;

    out.iw = iw;
    out.irho = irho;
    out.det_neg_bits.assign(static_cast<std::size_t>((n_series_blk + 7) / 8), 0U);
    out.samples.clear();

    if (static_cast<int>(enum_scratch.size()) < n_series_blk) {
        enum_scratch.resize(static_cast<std::size_t>(n_series_blk));
    }

    const double w_min = w_min_of(iw);
    const int rho_c = rho_c_of(irho);
    const double rho = rho_of(irho);
    const double sq1r2 = std::sqrt(1.0 - rho * rho);
    const int block_id = encode_block_id(iw, irho);
    const double k0 = g_k_table[0];
    const double k1 = g_k_table[kNK - 1];

    uint64_t h_blk = fnv1a64_init();
    uint64_t h_enum_fwd = fnv1a64_init();
    int local_idx = 0;

    SeriesEvalScratch sc{};
    for (int im_pos = 0; im_pos < nm; ++im_pos) {
        const int im = cfg.im_vals[static_cast<std::size_t>(im_pos)];
        const int m_c = m_c_of(im);
        const double m = m_of(im);

        for (int isig_pos = 0; isig_pos < nsig; ++isig_pos) {
            const int isig = cfg.isig_vals[static_cast<std::size_t>(isig_pos)];
            const double sig = sig_of(isig);

            // H3: upward-closed in b along this column (w_min, rho, m, sigma).
            bool seen_neg_in_col = false;
            bool col_monotone_ok = true;

            for (int ib_pos = 0; ib_pos < nb; ++ib_pos) {
                const int ib = cfg.ib_vals[static_cast<std::size_t>(ib_pos)];
                const int b_c = b_c_of(ib);
                const double b = b_of(ib);
                const double a = w_min - b * sig * sq1r2;
                const RawSVI raw{a, b, rho, m, sig};
                const int lee_cls = lee_class_int(b_c, rho_c);
                const int64_t sid = encode_sid(iw, irho, im, isig, ib);

                eval_series_kernel(raw, w_min, sc);

                // A1: wing limits at k = +-1e12.
                double g_inf_m = 0.0, g_inf_p = 0.0;
                svi_wing_limits(raw, g_inf_m, g_inf_p);
                const double err_m = std::fabs(svi_eval_k(raw, -1e12).g - g_inf_m);
                const double err_p = std::fabs(svi_eval_k(raw, +1e12).g - g_inf_p);
                if (err_m > out.max_a1) out.max_a1 = err_m;
                if (err_p > out.max_a1) out.max_a1 = err_p;

                // A2: exact minimum variance w(k*) == w_min and w_min_grid >= w_min - 1e-14.
                const double k_star = svi_k_star(raw);
                const double w_star_err = std::fabs(svi_eval_k(raw, k_star).w - w_min);
                if (w_star_err > out.max_a2_wstar) out.max_a2_wstar = w_star_err;
                const double w_def = std::max(0.0, w_min - sc.w_min_grid);
                if (w_def > out.max_a2_wdef) out.max_a2_wdef = w_def;

                // H1: Lee class 2 => det_neg_R == 1.
                if (lee_cls == 0) {
                    ++out.lee0;
                    if (sc.det.det_neg_R != 0) ++out.lee_safe_arb;
                } else if (lee_cls == 1) {
                    ++out.lee1;
                } else {
                    ++out.lee2;
                    if (sc.det.det_neg_R == 0) ++out.h1_viol;
                }

                if (sc.neg_count > 0) ++out.neg_grid_cnt;
                if (sc.det.det_neg_R != 0) {
                    ++out.neg_R_cnt;
                    if (sc.det.det_neg_in == 0) ++out.arb_out_only;
                    out.det_neg_bits[static_cast<std::size_t>(local_idx >> 3)] |=
                        static_cast<uint8_t>(1U << (local_idx & 7));
                    seen_neg_in_col = true;
                } else if (seen_neg_in_col) {
                    col_monotone_ok = false;
                }

                // H2: detector vs brute-force enumeration (3 sub-conditions).
                if (sc.neg_count > 0 && sc.det.det_neg_in == 0) ++out.h2_m1;
                for (int iv = 0; iv < sc.det.interval_count; ++iv) {
                    const auto& seg = sc.det.intervals[static_cast<std::size_t>(iv)];
                    const double lo = seg.open_left ? k0 : std::max(seg.k_left, k0);
                    const double hi = seg.open_right ? k1 : std::min(seg.k_right, k1);
                    if (hi - lo >= 0.002) {
                        bool hit_grid = false;
                        for (int ri = 0; ri < sc.recorded_runs; ++ri) {
                            const double rk_lo = g_k_table[sc.run_lo[ri]];
                            const double rk_hi = g_k_table[sc.run_hi[ri]];
                            if (rk_hi >= lo - 1e-12 && rk_lo <= hi + 1e-12) {
                                hit_grid = true;
                                break;
                            }
                        }
                        if (!hit_grid) ++out.h2_m2;
                    }
                }
                if (sc.neg_runs > sc.det.det_intervals_in) ++out.h2_m3;

                // H9 self-mirror series check (rho == 0, m == 0).
                if (rho_c == 0 && m_c == 0) {
                    ++out.self_mir_cnt;
                    if (sc.neg_count > 0 && (sc.first_neg + sc.last_neg) != (kNK - 1)) {
                        ++out.self_mir_mis;
                    }
                }

                out.non_finite += sc.non_finite;
                out.bounds_viol += sc.bounds_viol;
                out.cells += kNK;
                ++out.series;

                // Partial atlas accumulations (deterministic per block).
                out.agg_b[static_cast<std::size_t>(ib)].add_series(lee_cls, sc.neg_count, sc.det.det_neg_R, sc.g_min_grid);
                out.agg_sig[static_cast<std::size_t>(isig)].add_series(lee_cls, sc.neg_count, sc.det.det_neg_R, sc.g_min_grid);
                out.agg_m[static_cast<std::size_t>(im)].add_series(lee_cls, sc.neg_count, sc.det.det_neg_R, sc.g_min_grid);

                // Canonical series digest -> block digest.
                const uint64_t s_dig = hash_series_rec(
                    sid, sc.neg_count, sc.neg_runs, sc.first_neg, sc.last_neg, sc.j_gmin, lee_cls,
                    sc.g_min_grid, sc.w_min_grid, sc.det);
                h_blk = fnv1a64_update_u64_be(h_blk, s_dig);

                // Enumeration-only forward digest + store for mirror digest.
                h_enum_fwd = hash_enum_rec(
                    h_enum_fwd, sc.neg_count, sc.neg_runs, sc.first_neg, sc.last_neg,
                    sc.g_min_grid, sc.w_min_grid);
                enum_scratch[static_cast<std::size_t>(local_idx)] = EnumRec{
                    sc.neg_count, sc.neg_runs, sc.first_neg, sc.last_neg, sc.g_min_grid, sc.w_min_grid
                };

                // Sample row every sample_stride series.
                if (cfg.sample_stride > 0 && (sid % cfg.sample_stride) == 0) {
                    out.samples.push_back(SeriesSampleRow{
                        sid, block_id, w_min, rho, m, sig, b, a, lee_cls,
                        sc.g_min_grid, sc.j_gmin, sc.neg_count, sc.neg_runs,
                        sc.first_neg, sc.last_neg, sc.w_min_grid,
                        sc.det.det_neg_R, sc.det.det_neg_in, sc.det.det_gmin,
                        sc.det.det_k_gmin, sc.det.det_intervals, sc.det.det_wing
                    });
                }

                ++local_idx;
            }

            ++out.h3_tot;
            if (col_monotone_ok) ++out.h3_pass;
        }
    }

    // Build block enumeration mirror digest (m reversed, first_neg <-> 3999 - last_neg).
    uint64_t h_enum_mir = fnv1a64_init();
    for (int im_pos = nm - 1; im_pos >= 0; --im_pos) {
        for (int isig_pos = 0; isig_pos < nsig; ++isig_pos) {
            const int base = (im_pos * nsig + isig_pos) * nb;
            for (int ib_pos = 0; ib_pos < nb; ++ib_pos) {
                const EnumRec& er = enum_scratch[static_cast<std::size_t>(base + ib_pos)];
                const int m_first = (er.neg_count > 0) ? (kNK - 1 - er.last_neg) : -1;
                const int m_last = (er.neg_count > 0) ? (kNK - 1 - er.first_neg) : -1;
                h_enum_mir = hash_enum_rec(
                    h_enum_mir, er.neg_count, er.neg_runs, m_first, m_last, er.g_min_grid, er.w_min_grid);
            }
        }
    }

    out.digest = h_blk;
    out.enum_fwd = h_enum_fwd;
    out.enum_mir = h_enum_mir;
}

}  // namespace

void init_layer_a_tables() noexcept {
    std::call_once(g_k_once, []() {
        for (int j = 0; j < kNK; ++j) {
            g_k_table[j] = static_cast<double>(2 * j - 3999) / 2000.0;
        }
    });
}

const double* get_k_table() noexcept {
    init_layer_a_tables();
    return g_k_table;
}

int lee_class_int(int b_c, int rho_c) noexcept {
    const int prod = b_c * (100 + std::abs(rho_c));
    if (prod > 20000) return 2;
    if (prod == 20000) return 1;
    return 0;
}

int64_t encode_sid(int iw, int irho, int im, int isig, int ib) noexcept {
    return ((((static_cast<int64_t>(iw) * kFullNRho + irho) * kFullNM + im) * kFullNSig + isig) * kFullNB + ib);
}

SeriesCoords decode_sid(int64_t sid) noexcept {
    SeriesCoords c{};
    c.ib = static_cast<int>(sid % kFullNB); sid /= kFullNB;
    c.isig = static_cast<int>(sid % kFullNSig); sid /= kFullNSig;
    c.im = static_cast<int>(sid % kFullNM); sid /= kFullNM;
    c.irho = static_cast<int>(sid % kFullNRho); sid /= kFullNRho;
    c.iw = static_cast<int>(sid);
    return c;
}

int encode_block_id(int iw, int irho) noexcept {
    return iw * kFullNRho + irho;
}

void decode_block_id(int block_id, int& iw, int& irho) noexcept {
    iw = block_id / kFullNRho;
    irho = block_id % kFullNRho;
}

int64_t encode_cell_id(int64_t sid, int j) noexcept {
    return sid * static_cast<int64_t>(kNK) + static_cast<int64_t>(j);
}

void decode_cell_id(int64_t cell_id, int64_t& sid, int& j) noexcept {
    sid = cell_id / static_cast<int64_t>(kNK);
    j = static_cast<int>(cell_id % static_cast<int64_t>(kNK));
}

LayerAConfig build_layer_a_config(bool full_mode) {
    LayerAConfig cfg{};
    cfg.full_mode = full_mode;
    if (full_mode) {
        for (int i = 0; i < kFullNW; ++i) cfg.iw_vals.push_back(i);
        for (int i = 0; i < kFullNRho; ++i) cfg.irho_vals.push_back(i);
        for (int i = 0; i < kFullNM; ++i) cfg.im_vals.push_back(i);
        for (int i = 0; i < kFullNSig; ++i) cfg.isig_vals.push_back(i);
        for (int i = 0; i < kFullNB; ++i) cfg.ib_vals.push_back(i);
        cfg.sample_stride = kSampleStrideFull;
    } else {
        // Small subgrid: mirror-symmetric in rho and m, all 50 b, all 4,000 k (6,750 series, 27M cells).
        cfg.iw_vals = {0, 29, 59};
        cfg.irho_vals = {0, 11, 22, 33, 44};
        cfg.im_vals = {0, 7, 14};
        cfg.isig_vals = {0, 14, 29};
        for (int i = 0; i < kFullNB; ++i) cfg.ib_vals.push_back(i);
        cfg.sample_stride = 25;
    }
    return cfg;
}

LayerAResult run_layer_a(
    const LayerAConfig& cfg,
    int workers,
    const std::vector<int>* block_order,
    const std::string& dump_series_path) {
    init_layer_a_tables();
    init_detector_tables();
    const auto t0 = std::chrono::steady_clock::now();
    if (workers < 1) workers = 1;

    const int nw = static_cast<int>(cfg.iw_vals.size());
    const int nrho = static_cast<int>(cfg.irho_vals.size());
    const int n_blocks = nw * nrho;

    std::vector<int> order(static_cast<std::size_t>(n_blocks));
    if (block_order && static_cast<int>(block_order->size()) == n_blocks) {
        order = *block_order;
    } else {
        for (int i = 0; i < n_blocks; ++i) order[static_cast<std::size_t>(i)] = i;
    }

    std::vector<BlockOutput> blocks(static_cast<std::size_t>(n_blocks));
    std::atomic<int> next_pos{0};
    std::atomic<int> done_cnt{0};

    const int n_th = std::min<int>(workers, n_blocks > 0 ? n_blocks : 1);
    {
        std::vector<std::thread> ths;
        ths.reserve(static_cast<std::size_t>(n_th));
        for (int w = 0; w < n_th; ++w) {
            ths.emplace_back([&]() {
                std::vector<EnumRec> enum_scratch;
                enum_scratch.reserve(static_cast<std::size_t>(
                    cfg.im_vals.size() * cfg.isig_vals.size() * cfg.ib_vals.size()));
                while (true) {
                    const int pos = next_pos.fetch_add(1, std::memory_order_relaxed);
                    if (pos >= n_blocks) break;
                    const int b_idx = order[static_cast<std::size_t>(pos)];
                    const int iw_pos = b_idx / nrho;
                    const int irho_pos = b_idx % nrho;
                    eval_single_block(cfg, iw_pos, irho_pos, enum_scratch, blocks[static_cast<std::size_t>(b_idx)]);
                    const int finished = done_cnt.fetch_add(1, std::memory_order_relaxed) + 1;
                    if (cfg.full_mode && (finished % 300 == 0 || finished == n_blocks)) {
                        const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                        std::fprintf(stderr, "[layer_a] %d/%d blocks done (%.1fs)\n", finished, n_blocks, el);
                        std::fflush(stderr);
                    }
                }
            });
        }
        for (auto& t : ths) t.join();
    }

    // Optional untracked full series dump (never called in default full run).
    if (!dump_series_path.empty()) {
        std::ofstream ofs(dump_series_path, std::ios::binary | std::ios::trunc);
        ofs << "sid,block_id,w_min,rho,m,sigma,b,lee_class,g_min_grid,j_gmin,neg_count,neg_runs,first_neg,last_neg,w_min_grid,det_neg_R,det_neg_in,det_gmin,det_k_gmin,det_intervals,det_wing\n";
        SeriesEvalScratch sc{};
        for (int b_idx = 0; b_idx < n_blocks; ++b_idx) {
            const int iw = cfg.iw_vals[static_cast<std::size_t>(b_idx / nrho)];
            const int irho = cfg.irho_vals[static_cast<std::size_t>(b_idx % nrho)];
            const double w_min = w_min_of(iw);
            const int rho_c = rho_c_of(irho);
            const double rho = rho_of(irho);
            const double sq1r2 = std::sqrt(1.0 - rho * rho);
            const int bid = encode_block_id(iw, irho);
            for (int im : cfg.im_vals) {
                const double m = m_of(im);
                for (int isig : cfg.isig_vals) {
                    const double sig = sig_of(isig);
                    for (int ib : cfg.ib_vals) {
                        const int b_c = b_c_of(ib);
                        const double b = b_of(ib);
                        const RawSVI raw{w_min - b * sig * sq1r2, b, rho, m, sig};
                        eval_series_kernel(raw, w_min, sc);
                        const int64_t sid = encode_sid(iw, irho, im, isig, ib);
                        char line[256];
                        std::snprintf(line, sizeof(line),
                            "%lld,%d,%.4f,%.2f,%.2f,%.2f,%.2f,%d,%.10g,%d,%d,%d,%d,%d,%.10g,%d,%d,%.10g,%.10g,%d,%d\n",
                            static_cast<long long>(sid), bid, w_min, rho, m, sig, b,
                            lee_class_int(b_c, rho_c), sc.g_min_grid, sc.j_gmin, sc.neg_count, sc.neg_runs,
                            sc.first_neg, sc.last_neg, sc.w_min_grid, sc.det.det_neg_R, sc.det.det_neg_in,
                            sc.det.det_gmin, sc.det.det_k_gmin, sc.det.det_intervals, sc.det.det_wing);
                        ofs << line;
                    }
                }
            }
        }
    }

    // Canonical reduction in ascending block index order (bit-identical across 1/2/4/8 workers).
    LayerAResult res;
    res.blocks_processed = n_blocks;
    res.block_digests.resize(static_cast<std::size_t>(n_blocks));
    res.block_enum_fwd.resize(static_cast<std::size_t>(n_blocks));
    res.block_enum_mir.resize(static_cast<std::size_t>(n_blocks));

    std::vector<PartialAgg> by_b_rho(static_cast<std::size_t>(kFullNB * kFullNRho));
    std::vector<PartialAgg> by_sig_w(static_cast<std::size_t>(kFullNSig * kFullNW));
    std::vector<PartialAgg> by_m(static_cast<std::size_t>(kFullNM));

    for (int b_idx = 0; b_idx < n_blocks; ++b_idx) {
        const auto& bo = blocks[static_cast<std::size_t>(b_idx)];
        res.cells_processed += bo.cells;
        res.series_processed += bo.series;
        res.block_digests[static_cast<std::size_t>(b_idx)] = bo.digest;
        res.block_enum_fwd[static_cast<std::size_t>(b_idx)] = bo.enum_fwd;
        res.block_enum_mir[static_cast<std::size_t>(b_idx)] = bo.enum_mir;

        if (bo.max_a1 > res.max_a1_wing_err) res.max_a1_wing_err = bo.max_a1;
        if (bo.max_a2_wstar > res.max_a2_wstar_err) res.max_a2_wstar_err = bo.max_a2_wstar;
        if (bo.max_a2_wdef > res.max_a2_wgrid_deficit) res.max_a2_wgrid_deficit = bo.max_a2_wdef;

        res.lee_class0_count += bo.lee0;
        res.lee_class1_count += bo.lee1;
        res.lee_class2_count += bo.lee2;
        res.neg_grid_series_count += bo.neg_grid_cnt;
        res.neg_R_series_count += bo.neg_R_cnt;
        res.lee_safe_with_arb_count += bo.lee_safe_arb;
        res.arb_outside_grid_only_count += bo.arb_out_only;

        res.h1_lee2_violations += bo.h1_viol;
        res.h2_miss_i += bo.h2_m1;
        res.h2_miss_ii += bo.h2_m2;
        res.h2_miss_iii += bo.h2_m3;
        res.h3_cols_pass += bo.h3_pass;
        res.h3_cols_total += bo.h3_tot;
        res.h9_self_mirror_series += bo.self_mir_cnt;
        res.h9_self_mirror_mismatches += bo.self_mir_mis;
        res.non_finite_count += bo.non_finite;
        res.bounds_viol_count += bo.bounds_viol;

        for (int ib : cfg.ib_vals) {
            by_b_rho[static_cast<std::size_t>(ib * kFullNRho + bo.irho)].merge_from(bo.agg_b[static_cast<std::size_t>(ib)]);
        }
        for (int isig : cfg.isig_vals) {
            by_sig_w[static_cast<std::size_t>(isig * kFullNW + bo.iw)].merge_from(bo.agg_sig[static_cast<std::size_t>(isig)]);
        }
        for (int im : cfg.im_vals) {
            by_m[static_cast<std::size_t>(im)].merge_from(bo.agg_m[static_cast<std::size_t>(im)]);
        }

        res.sample_rows.insert(res.sample_rows.end(), bo.samples.begin(), bo.samples.end());
    }

    // H9 (PLB_MIRROR): compare forward enum digest of (iw_pos, irho_pos) vs mirror of (iw_pos, nrho-1-irho_pos).
    for (int iw_pos = 0; iw_pos < nw; ++iw_pos) {
        for (int irho_pos = 0; irho_pos < nrho; ++irho_pos) {
            const int b_fwd = iw_pos * nrho + irho_pos;
            const int b_mir = iw_pos * nrho + (nrho - 1 - irho_pos);
            if (res.block_enum_fwd[static_cast<std::size_t>(b_fwd)] !=
                res.block_enum_mir[static_cast<std::size_t>(b_mir)]) {
                ++res.h9_mirror_mismatches;
            }
        }
    }

    // H4: downward-closed in w_min across all (rho, m, sigma, b) tuples via 60-bit bitmask.
    const int n_series_blk = static_cast<int>(cfg.im_vals.size() * cfg.isig_vals.size() * cfg.ib_vals.size());
    res.h4_rows_total = static_cast<int64_t>(nrho) * static_cast<int64_t>(n_series_blk);
    for (int irho_pos = 0; irho_pos < nrho; ++irho_pos) {
        for (int loc = 0; loc < n_series_blk; ++loc) {
            uint64_t mask = 0ULL;
            const std::size_t byte_idx = static_cast<std::size_t>(loc >> 3);
            const uint8_t bit_mask = static_cast<uint8_t>(1U << (loc & 7));
            for (int iw_pos = 0; iw_pos < nw; ++iw_pos) {
                const auto& bo = blocks[static_cast<std::size_t>(iw_pos * nrho + irho_pos)];
                if ((bo.det_neg_bits[byte_idx] & bit_mask) != 0U) {
                    mask |= (1ULL << iw_pos);
                }
            }
            // Downward-closed iff mask is 0 or 0..01..1 (all 1s contiguous from bit 0).
            if ((mask & (mask + 1ULL)) == 0ULL) {
                ++res.h4_rows_pass;
            }
        }
    }

    // Build canonical atlas output table (views: by_b_rho, by_sigma_wmin, by_m).
    res.atlas_rows.reserve(static_cast<std::size_t>(
        cfg.ib_vals.size() * cfg.irho_vals.size() +
        cfg.isig_vals.size() * cfg.iw_vals.size() +
        cfg.im_vals.size()));
    auto push_agg = [&](const char* view, double ax1, double ax2, const PartialAgg& pa) {
        if (pa.series_count == 0) return;
        res.atlas_rows.push_back(AtlasBucket{
            view, ax1, ax2, pa.series_count, pa.neg_grid_count, pa.neg_R_count,
            pa.lee_class2_count, pa.lee_safe_count, pa.lee_safe_arb_count,
            pa.sum_g_min_grid, pa.min_g_min_grid, pa.sum_neg_count
        });
    };
    for (int ib : cfg.ib_vals) {
        for (int irho : cfg.irho_vals) {
            push_agg("by_b_rho", b_of(ib), rho_of(irho), by_b_rho[static_cast<std::size_t>(ib * kFullNRho + irho)]);
        }
    }
    for (int isig : cfg.isig_vals) {
        for (int iw : cfg.iw_vals) {
            push_agg("by_sigma_wmin", sig_of(isig), w_min_of(iw), by_sig_w[static_cast<std::size_t>(isig * kFullNW + iw)]);
        }
    }
    for (int im : cfg.im_vals) {
        push_agg("by_m", m_of(im), 0.0, by_m[static_cast<std::size_t>(im)]);
    }

    res.digest = combine_digests_be(res.block_digests);
    res.elapsed_sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    return res;
}

std::vector<uint64_t> run_layer_a_block_subset(
    const LayerAConfig& cfg,
    const std::vector<int>& subset_block_indices,
    int workers) {
    init_layer_a_tables();
    init_detector_tables();
    if (workers < 1) workers = 1;
    const int nrho = static_cast<int>(cfg.irho_vals.size());
    const std::size_t n_sub = subset_block_indices.size();
    std::vector<uint64_t> digests(n_sub, 0ULL);
    std::atomic<std::size_t> next_i{0};
    const int n_th = std::min<int>(workers, static_cast<int>(n_sub > 0 ? n_sub : 1));
    std::vector<std::thread> ths;
    for (int w = 0; w < n_th; ++w) {
        ths.emplace_back([&]() {
            std::vector<EnumRec> enum_scratch;
            BlockOutput bo{};
            while (true) {
                const std::size_t i = next_i.fetch_add(1, std::memory_order_relaxed);
                if (i >= n_sub) break;
                const int b_idx = subset_block_indices[i];
                eval_single_block(cfg, b_idx / nrho, b_idx % nrho, enum_scratch, bo);
                digests[i] = bo.digest;
            }
        });
    }
    for (auto& t : ths) t.join();
    return digests;
}

uint64_t measure_layer_a_loop_allocs() noexcept {
    init_layer_a_tables();
    init_detector_tables();
    SeriesEvalScratch sc{};
    // Warm up once before measuring.
    const RawSVI warm = make_raw_svi_from_wmin(0.04, -0.4, 0.0, 0.10, 0.60);
    eval_series_kernel(warm, 0.04, sc);

    alloc_probe_begin();
    for (int iw = 0; iw < 5; ++iw) {
        const double w_min = w_min_of(iw * 12);
        for (int ir = 0; ir < 5; ++ir) {
            const double rho = rho_of(ir * 10);
            for (int ib = 0; ib < 10; ++ib) {
                const RawSVI raw = make_raw_svi_from_wmin(w_min, rho, 0.0, 0.10, b_of(ib * 5));
                eval_series_kernel(raw, w_min, sc);
                const uint64_t d = hash_series_rec(
                    static_cast<int64_t>(ib), sc.neg_count, sc.neg_runs, sc.first_neg, sc.last_neg,
                    sc.j_gmin, 0, sc.g_min_grid, sc.w_min_grid, sc.det);
                volatile uint64_t sink = d;
                (void)sink;
            }
        }
    }
    return alloc_probe_end();
}

double run_anchor_a3_complex_step(
    const std::vector<SeriesSampleRow>& sample_rows,
    int workers,
    int64_t& eval_count_out) {
    init_layer_a_tables();
    if (workers < 1) workers = 1;
    const std::size_t n = sample_rows.size();
    eval_count_out = static_cast<int64_t>(n) * static_cast<int64_t>(kNK);
    std::vector<double> max_errs(static_cast<std::size_t>(workers), 0.0);
    std::atomic<std::size_t> next_i{0};
    std::vector<std::thread> ths;
    for (int w = 0; w < workers; ++w) {
        ths.emplace_back([&, w]() {
            double local_max = 0.0;
            while (true) {
                const std::size_t i = next_i.fetch_add(1, std::memory_order_relaxed);
                if (i >= n) break;
                const auto& sr = sample_rows[i];
                const RawSVI raw{sr.a, sr.b, sr.rho, sr.m, sr.sigma};
                for (int j = 0; j < kNK; ++j) {
                    const double kj = g_k_table[j];
                    const SVIPoint pt = svi_eval_k(raw, kj);
                    double w1_cs = 0.0, w2_cs = 0.0;
                    svi_complex_derivs(raw, kj, w1_cs, w2_cs);
                    const double e1 = std::fabs(pt.w1 - w1_cs) / std::max(1.0, std::fabs(pt.w1));
                    const double e2 = std::fabs(pt.w2 - w2_cs) / std::max(1.0, std::fabs(pt.w2));
                    if (e1 > local_max) local_max = e1;
                    if (e2 > local_max) local_max = e2;
                }
            }
            max_errs[static_cast<std::size_t>(w)] = local_max;
        });
    }
    for (auto& t : ths) t.join();
    double gmax = 0.0;
    for (double e : max_errs) {
        if (e > gmax) gmax = e;
    }
    return gmax;
}

void dump_single_series_cells(int64_t sid) {
    init_layer_a_tables();
    if (sid < 0 || sid >= kFullSeriesCount) {
        std::fprintf(stderr, "invalid sid: %lld (valid 0..%lld)\n",
                     static_cast<long long>(sid), static_cast<long long>(kFullSeriesCount - 1));
        return;
    }
    const SeriesCoords c = decode_sid(sid);
    const RawSVI raw = make_raw_svi_from_wmin(w_min_of(c.iw), rho_of(c.irho), m_of(c.im), sig_of(c.isig), b_of(c.ib));
    std::printf("cell_id,sid,j,k,w,w1,w2,g\n");
    for (int j = 0; j < kNK; ++j) {
        const double kj = g_k_table[j];
        const SVIPoint pt = svi_eval_k(raw, kj);
        std::printf("%lld,%lld,%d,%.6f,%.15g,%.15g,%.15g,%.15g\n",
                    static_cast<long long>(encode_cell_id(sid, j)),
                    static_cast<long long>(sid), j, kj, pt.w, pt.w1, pt.w2, pt.g);
    }
}

}  // namespace bojagi
