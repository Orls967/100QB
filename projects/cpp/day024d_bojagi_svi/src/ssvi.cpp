#include "ssvi.hpp"
#include "special.hpp"
#include "svi_detect.hpp"
#include "treehash.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <thread>

namespace bojagi {

namespace {

constexpr double kEtaGrid[9] = {0.25, 0.50, 0.75, 1.00, 1.25, 1.50, 2.00, 2.50, 3.00};
constexpr double kGammaGrid[4] = {0.0, 0.25, 0.50, 0.75};
constexpr double kRhoBGrid[7] = {-0.9, -0.6, -0.3, 0.0, 0.3, 0.6, 0.9};
constexpr double kThetaGrid[12] = {0.01, 0.02, 0.04, 0.06, 0.08, 0.10, 0.15, 0.20, 0.30, 0.40, 0.60, 0.80};

}  // namespace

double ssvi_w_direct(double k, double theta, double phi, double rho) noexcept {
    const double fk = phi * k;
    const double s = std::sqrt((fk + rho) * (fk + rho) + (1.0 - rho * rho));
    return 0.5 * theta * (1.0 + rho * fk + s);
}

RawSVI ssvi_to_raw(double theta, double phi, double rho) noexcept {
    const double one_m_r2 = 1.0 - rho * rho;
    return RawSVI{
        0.5 * theta * one_m_r2,
        0.5 * theta * phi,
        rho,
        -rho / phi,
        std::sqrt(one_m_r2) / phi
    };
}

double ssvi_mass_simpson_u(const RawSVI& raw, double k0, double k1, int n_intervals) noexcept {
    if (n_intervals < 2) n_intervals = 2;
    if (n_intervals % 2 != 0) ++n_intervals;

    const double u0 = std::asinh((k0 - raw.m) / raw.sigma);
    const double u1 = std::asinh((k1 - raw.m) / raw.sigma);
    const double h = (u1 - u0) / static_cast<double>(n_intervals);
    const double b_over_sig = raw.b / raw.sigma;

    auto eval_integrand = [&](double u) noexcept -> double {
        const double sh = std::sinh(u);
        const double ch = std::cosh(u);
        const double th = sh / ch;
        const double x = raw.sigma * sh;
        const double k = raw.m + x;
        const double s = raw.sigma * ch;
        const double w = raw.a + raw.b * (raw.rho * x + s);
        const double inv_w = 1.0 / w;
        const double sw = std::sqrt(w);
        const double w1 = raw.b * (raw.rho + th);
        const double ic = 1.0 / ch;
        const double w2 = b_over_sig * (ic * ic * ic);
        const double t1 = 1.0 - 0.5 * (k * w1) * inv_w;
        const double t2 = 0.25 * (w1 * w1) * (inv_w + 0.25);
        const double g = (t1 * t1 - t2) + 0.5 * w2;
        const double dm = -k / sw - 0.5 * sw;
        const double p = g * norm_pdf(dm) / sw;
        return p * s;  // dk/du = sigma * cosh(u) = s
    };

    const double f0 = eval_integrand(u0);
    const double fn = eval_integrand(u1);
    double sum_odd = 0.0;
    double sum_even = 0.0;
    for (int i = 1; i < n_intervals; ++i) {
        const double u = u0 + h * static_cast<double>(i);
        const double v = eval_integrand(u);
        if (i & 1) sum_odd += v;
        else sum_even += v;
    }
    return (f0 + fn + 4.0 * sum_odd + 2.0 * sum_even) * (h / 3.0);
}

std::vector<SSVISliceSpec> build_layer_b_specs(bool full_mode) {
    std::vector<int> eta_ids;
    std::vector<int> gam_ids;
    std::vector<int> rho_ids;
    std::vector<int> th_ids;
    if (full_mode) {
        eta_ids = {0, 1, 2, 3, 4, 5, 6, 7, 8};
        gam_ids = {0, 1, 2, 3};
        rho_ids = {0, 1, 2, 3, 4, 5, 6};
        th_ids = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    } else {
        // Exact 1/12 subgrid: 3 * 2 * 7 * 6 = 252 slices (42 surfaces).
        eta_ids = {0, 4, 8};
        gam_ids = {0, 2};
        rho_ids = {0, 1, 2, 3, 4, 5, 6};
        th_ids = {0, 3, 6, 9, 10, 11};
    }

    std::vector<SSVISliceSpec> out;
    out.reserve(eta_ids.size() * gam_ids.size() * rho_ids.size() * th_ids.size());
    int id = 0;
    for (int ei : eta_ids) {
        for (int gi : gam_ids) {
            for (int ri : rho_ids) {
                for (int ti : th_ids) {
                    const double eta = kEtaGrid[ei];
                    const double gam = kGammaGrid[gi];
                    const double rho = kRhoBGrid[ri];
                    const double th = kThetaGrid[ti];
                    const double phi = eta * std::pow(th, -gam);
                    const double c1 = th * phi * (1.0 + std::fabs(rho));
                    const double c2 = th * phi * phi * (1.0 + std::fabs(rho));
                    const bool gj = (c1 < 4.0) && (c2 <= 4.0);
                    out.push_back(SSVISliceSpec{id++, ei, gi, ri, ti, eta, gam, rho, th, phi, c1, c2, gj});
                }
            }
        }
    }
    return out;
}

void select_ssvi_subsets(
    const std::vector<SSVISliceSpec>& full_specs,
    std::vector<SSVISliceSpec>& s_free,
    std::vector<SSVISliceSpec>& s12,
    std::vector<SSVISliceSpec>& s64) {
    s_free.clear();
    for (const auto& sp : full_specs) {
        if (sp.gj_sufficient) s_free.push_back(sp);
    }
    const std::size_t nf = s_free.size();
    s12.clear();
    s64.clear();
    if (nf == 0) return;
    for (std::size_t i = 0; i < 12; ++i) {
        const std::size_t pos = (i * (nf - 1)) / 11;
        s12.push_back(s_free[pos]);
    }
    for (std::size_t i = 0; i < 64; ++i) {
        const std::size_t pos = (i * (nf - 1)) / 63;
        s64.push_back(s_free[pos]);
    }
}

LayerBResult run_layer_b(
    const std::vector<SSVISliceSpec>& specs,
    const double* k_grid,
    int nk,
    int simpson_intervals,
    int workers) {
    init_detector_tables();
    const auto t0 = std::chrono::steady_clock::now();
    if (workers < 1) workers = 1;

    const std::size_t n = specs.size();
    LayerBResult out;
    out.slices.resize(n);

    const double k0 = k_grid[0];
    const double k1 = k_grid[nk - 1];

    // Group contiguous slices into surfaces (same eta_idx, gamma_idx, rho_idx) for calendar check.
    struct SurfRange {
        std::size_t start;
        std::size_t count;
    };
    std::vector<SurfRange> surfaces;
    for (std::size_t i = 0; i < n;) {
        std::size_t j = i + 1;
        while (j < n &&
               specs[j].eta_idx == specs[i].eta_idx &&
               specs[j].gamma_idx == specs[i].gamma_idx &&
               specs[j].rho_idx == specs[i].rho_idx) {
            ++j;
        }
        surfaces.push_back(SurfRange{i, j - i});
        i = j;
    }
    out.surfaces_count = static_cast<int>(surfaces.size());

    // 1. Evaluate all slices in parallel.
    std::atomic<std::size_t> next_slice{0};
    const int n_th = std::min<int>(workers, static_cast<int>(n > 0 ? n : 1));
    {
        std::vector<std::thread> ths;
        ths.reserve(static_cast<std::size_t>(n_th));
        for (int w = 0; w < n_th; ++w) {
            ths.emplace_back([&]() {
                while (true) {
                    const std::size_t idx = next_slice.fetch_add(1, std::memory_order_relaxed);
                    if (idx >= n) break;
                    const auto& sp = specs[idx];
                    const RawSVI raw = ssvi_to_raw(sp.theta, sp.phi, sp.rho);
                    const ButterflyDetectResult det = svi_butterfly_detect(raw, k0, k1);

                    double max_map_err = 0.0;
                    int nf = 0;
                    int bv = 0;
                    for (int j = 0; j < nk; ++j) {
                        const double kj = k_grid[j];
                        const double ws = ssvi_w_direct(kj, sp.theta, sp.phi, sp.rho);
                        const double wr = svi_eval_k(raw, kj).w;
                        if (ws <= 0.0 || wr <= 0.0) ++bv;
                        if (!std::isfinite(ws) || !std::isfinite(wr)) ++nf;
                        const double denom = std::max(1.0, std::fabs(ws));
                        const double rel = std::fabs(ws - wr) / denom;
                        if (rel > max_map_err) max_map_err = rel;
                    }

                    const double mass_quad = ssvi_mass_simpson_u(raw, k0, k1, simpson_intervals);
                    const double mass_exact = svi_survival_D(raw, k0) - svi_survival_D(raw, k1);
                    const double mass_err = std::fabs(mass_quad - mass_exact);
                    const double lee_slope = raw.b * (1.0 + std::fabs(raw.rho));

                    if (!std::isfinite(det.det_gmin) || !std::isfinite(mass_quad) ||
                        !std::isfinite(mass_exact) || !std::isfinite(lee_slope)) {
                        ++nf;
                    }

                    out.slices[idx] = SSVISliceResult{
                        sp, raw, det.det_gmin, det.det_neg_R, det.det_neg_in,
                        det.det_intervals, det.det_wing,
                        mass_quad, mass_exact, mass_err, lee_slope, max_map_err, nf, bv
                    };
                }
            });
        }
        for (auto& t : ths) t.join();
    }

    // 2. Evaluate calendar arbitrage checks across all surfaces in parallel.
    struct SurfCal {
        int64_t checks{0};
        int64_t viols{0};
        double min_margin{1e300};
    };
    std::vector<SurfCal> surf_cals(surfaces.size());
    std::atomic<std::size_t> next_surf{0};
    const int n_th_s = std::min<int>(workers, static_cast<int>(surfaces.size() > 0 ? surfaces.size() : 1));
    {
        std::vector<std::thread> ths;
        ths.reserve(static_cast<std::size_t>(n_th_s));
        for (int w = 0; w < n_th_s; ++w) {
            ths.emplace_back([&]() {
                while (true) {
                    const std::size_t si = next_surf.fetch_add(1, std::memory_order_relaxed);
                    if (si >= surfaces.size()) break;
                    const auto sr = surfaces[si];
                    SurfCal sc{};
                    for (std::size_t t = 0; t + 1 < sr.count; ++t) {
                        const auto& s0 = specs[sr.start + t];
                        const auto& s1 = specs[sr.start + t + 1];
                        for (int j = 0; j < nk; ++j) {
                            const double kj = k_grid[j];
                            const double w0 = ssvi_w_direct(kj, s0.theta, s0.phi, s0.rho);
                            const double w1 = ssvi_w_direct(kj, s1.theta, s1.phi, s1.rho);
                            const double margin = w1 - w0;
                            ++sc.checks;
                            if (margin < sc.min_margin) sc.min_margin = margin;
                            if (margin < -1e-15) ++sc.viols;
                        }
                    }
                    surf_cals[si] = sc;
                }
            });
        }
        for (auto& t : ths) t.join();
    }

    for (const auto& sc : surf_cals) {
        out.calendar_checks += sc.checks;
        out.calendar_violations += sc.viols;
        if (sc.min_margin < out.calendar_min_margin) out.calendar_min_margin = sc.min_margin;
    }

    // 3. Deterministic canonical reduction and Layer B tree digest.
    std::vector<uint64_t> slice_digests(n);
    char buf[256];
    for (std::size_t i = 0; i < n; ++i) {
        const auto& r = out.slices[i];
        out.non_finite_count += r.non_finite_count;
        out.bounds_viol_count += r.bounds_viol_count;
        if (r.max_map_rel_err > out.max_a4_map_err) out.max_a4_map_err = r.max_map_rel_err;
        if (r.mass_abs_err > out.max_a5_mass_err) out.max_a5_mass_err = r.mass_abs_err;

        if (r.spec.gj_sufficient) {
            ++out.gj_sufficient_count;
            if (r.det_gmin < out.gj_sufficient_min_g) out.gj_sufficient_min_g = r.det_gmin;
            if (r.det_gmin < -1e-12) ++out.gj_sufficient_violations;
        }
        if (r.spec.c1 >= 4.0) {
            ++out.c1_ge4_count;
            if (r.det_neg_R != 0) ++out.c1_ge4_arb_count;
        }
        if (r.spec.c2 > 4.0) {
            ++out.c2_gt4_count;
            if (r.det_neg_R != 0) ++out.c2_gt4_arb_count;
            if (r.spec.c1 < 4.0) {
                ++out.c2_gt4_c1_lt4_count;
                if (r.det_neg_R == 0) ++out.c2_gt4_c1_lt4_arb_free;
            }
        }

        char* p = buf;
        p = append_i64(p, r.spec.slice_id); *p++ = '|';
        p = append_hex_double(p, r.spec.c1); *p++ = '|';
        p = append_hex_double(p, r.spec.c2); *p++ = '|';
        p = append_i64(p, r.spec.gj_sufficient ? 1 : 0); *p++ = '|';
        p = append_hex_double(p, r.det_gmin); *p++ = '|';
        p = append_i64(p, r.det_neg_R); *p++ = '|';
        p = append_hex_double(p, r.mass_quad); *p++ = '|';
        p = append_hex_double(p, r.mass_exact); *p++ = '|';
        p = append_hex_double(p, r.lee_wing_slope); *p++ = '\n';
        slice_digests[i] = fnv1a64_update(fnv1a64_init(), buf, static_cast<std::size_t>(p - buf));
    }
    out.digest = combine_digests_be(slice_digests);
    out.elapsed_sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    return out;
}

}  // namespace bojagi
