#include "mc_density.hpp"
#include "black.hpp"
#include "rng.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <thread>

namespace bojagi {

DensityCDFTable build_density_cdf_table(const RawSVI& raw, int n_nodes) {
    DensityCDFTable tbl;
    tbl.raw = raw;
    tbl.n_nodes = n_nodes;

    double u_lo = -1.0;
    while (u_lo > -25.0) {
        const double k = raw.m + raw.sigma * std::sinh(u_lo);
        const double f_lo = 1.0 - svi_survival_D(raw, k);
        if (f_lo <= 1e-14) break;
        u_lo -= 0.5;
    }
    double u_hi = 1.0;
    while (u_hi < 25.0) {
        const double k = raw.m + raw.sigma * std::sinh(u_hi);
        const double d_hi = svi_survival_D(raw, k);
        const double w_hi = svi_eval_k(raw, k).w;
        const double c_hi = black_call_norm(k, w_hi);
        if (d_hi <= 1e-14 && c_hi <= 1e-12) break;
        u_hi += 0.5;
    }

    tbl.u_lo = u_lo;
    tbl.u_hi = u_hi;
    tbl.du = (u_hi - u_lo) / static_cast<double>(n_nodes - 1);
    tbl.u_vals.resize(static_cast<std::size_t>(n_nodes));
    tbl.F_vals.resize(static_cast<std::size_t>(n_nodes));

    bool mono = true;
    for (int i = 0; i < n_nodes; ++i) {
        const double u = u_lo + tbl.du * static_cast<double>(i);
        const double k = raw.m + raw.sigma * std::sinh(u);
        double f = 1.0 - svi_survival_D(raw, k);
        if (f < 0.0) f = 0.0;
        if (f > 1.0) f = 1.0;
        if (i > 0 && f < tbl.F_vals[static_cast<std::size_t>(i - 1)] - 1e-15) {
            mono = false;
        }
        if (i > 0 && f < tbl.F_vals[static_cast<std::size_t>(i - 1)]) {
            f = tbl.F_vals[static_cast<std::size_t>(i - 1)];
        }
        tbl.u_vals[static_cast<std::size_t>(i)] = u;
        tbl.F_vals[static_cast<std::size_t>(i)] = f;
    }
    tbl.left_tail = tbl.F_vals.front();
    tbl.right_tail = 1.0 - tbl.F_vals.back();
    tbl.monotone_ok = mono && (tbl.left_tail <= 1e-12) && (tbl.right_tail <= 1e-12);
    return tbl;
}

double DensityCDFTable::sample_x(double u_prob) const noexcept {
    if (u_prob <= F_vals.front()) {
        return raw.m + raw.sigma * std::sinh(u_lo);
    }
    if (u_prob >= F_vals.back()) {
        return raw.m + raw.sigma * std::sinh(u_hi);
    }
    auto it = std::lower_bound(F_vals.begin(), F_vals.end(), u_prob);
    std::size_t idx = static_cast<std::size_t>(it - F_vals.begin());
    if (idx == 0) idx = 1;
    const double f0 = F_vals[idx - 1];
    const double f1 = F_vals[idx];
    const double u0 = u_vals[idx - 1];
    const double u1 = u_vals[idx];
    const double t = (f1 > f0) ? ((u_prob - f0) / (f1 - f0)) : 0.5;
    const double u = u0 + t * (u1 - u0);
    return raw.m + raw.sigma * std::sinh(u);
}

A6RepriceResult run_anchor_a6(
    const std::vector<SSVISliceSpec>& s12,
    uint64_t seed,
    int n_samples,
    int cdf_nodes,
    int workers) {
    if (workers < 1) workers = 1;
    const int n_pairs = n_samples / 2;
    const std::size_t ns = s12.size();

    static constexpr double kQGrid[9] = {-2.0, -1.5, -1.0, -0.5, 0.0, 0.5, 1.0, 1.5, 2.0};

    struct SliceA6 {
        double max_z{0.0};
        double min_se{1e300};
        int tests{0};
        int nf{0};
        int mono_fail{0};
    };
    std::vector<SliceA6> per_slice(ns);
    std::atomic<std::size_t> next_s{0};
    const int n_th = std::min<int>(workers, static_cast<int>(ns > 0 ? ns : 1));

    std::vector<std::thread> ths;
    ths.reserve(static_cast<std::size_t>(n_th));
    for (int w = 0; w < n_th; ++w) {
        ths.emplace_back([&]() {
            while (true) {
                const std::size_t si = next_s.fetch_add(1, std::memory_order_relaxed);
                if (si >= ns) break;
                const auto& sp = s12[si];
                const RawSVI raw = ssvi_to_raw(sp.theta, sp.phi, sp.rho);
                const DensityCDFTable tbl = build_density_cdf_table(raw, cdf_nodes);

                SliceA6 sa{};
                if (!tbl.monotone_ok) sa.mono_fail = 1;

                const double sth = std::sqrt(sp.theta);
                double K_exp[9];
                double exact_val[10];
                exact_val[0] = 1.0;  // E[e^X] = 1
                for (int q = 0; q < 9; ++q) {
                    const double kq = kQGrid[q] * sth;
                    K_exp[q] = std::exp(kq);
                    const double wq = svi_eval_k(raw, kq).w;
                    exact_val[q + 1] = black_call_norm(kq, wq);
                }

                // Online Welford mean & variance across n_pairs antithetic pair averages.
                double mean[10] = {};
                double m2[10] = {};

                const uint64_t s_seed = mix_stream_seed(seed, 0xA601ULL, static_cast<uint64_t>(si));
                Xoshiro256PP rng(s_seed);
                for (int p = 0; p < n_pairs; ++p) {
                    const double u = rng.uniform_open();
                    const double x1 = tbl.sample_x(u);
                    const double x2 = tbl.sample_x(1.0 - u);
                    const double e1 = std::exp(x1);
                    const double e2 = std::exp(x2);

                    double obs[10];
                    obs[0] = 0.5 * (e1 + e2);
                    for (int q = 0; q < 9; ++q) {
                        const double ke = K_exp[q];
                        const double p1 = (e1 > ke) ? (e1 - ke) : 0.0;
                        const double p2 = (e2 > ke) ? (e2 - ke) : 0.0;
                        obs[q + 1] = 0.5 * (p1 + p2);
                    }
                    const double inv_cnt = 1.0 / static_cast<double>(p + 1);
                    for (int t = 0; t < 10; ++t) {
                        const double delta = obs[t] - mean[t];
                        mean[t] += delta * inv_cnt;
                        const double delta2 = obs[t] - mean[t];
                        m2[t] += delta * delta2;
                    }
                }

                for (int t = 0; t < 10; ++t) {
                    const double var = (n_pairs > 1) ? (m2[t] / static_cast<double>(n_pairs - 1)) : 0.0;
                    const double se = std::sqrt(std::max(0.0, var) / static_cast<double>(n_pairs));
                    if (!std::isfinite(mean[t]) || !std::isfinite(se)) {
                        ++sa.nf;
                        continue;
                    }
                    if (se < sa.min_se) sa.min_se = se;
                    const double z = (se > 0.0) ? (std::fabs(mean[t] - exact_val[t]) / se) : 1e9;
                    if (z > sa.max_z) sa.max_z = z;
                    ++sa.tests;
                }
                per_slice[si] = sa;
            }
        });
    }
    for (auto& t : ths) t.join();

    A6RepriceResult res{};
    for (const auto& sa : per_slice) {
        if (sa.max_z > res.max_abs_z) res.max_abs_z = sa.max_z;
        if (sa.min_se < res.min_se) res.min_se = sa.min_se;
        res.tests_count += sa.tests;
        res.non_finite_count += sa.nf;
        res.cdf_monotone_failures += sa.mono_fail;
    }
    return res;
}

double ols_log_slope(const std::array<int, 3>& sizes, const std::array<double, 3>& sds) noexcept {
    double xs[3], ys[3];
    double mx = 0.0, my = 0.0;
    for (int i = 0; i < 3; ++i) {
        if (sds[i] <= 0.0 || !std::isfinite(sds[i])) return std::numeric_limits<double>::quiet_NaN();
        xs[i] = std::log(static_cast<double>(sizes[i]));
        ys[i] = std::log(sds[i]);
        mx += xs[i];
        my += ys[i];
    }
    mx /= 3.0;
    my /= 3.0;
    double num = 0.0, den = 0.0;
    for (int i = 0; i < 3; ++i) {
        const double dx = xs[i] - mx;
        num += dx * (ys[i] - my);
        den += dx * dx;
    }
    return (den > 0.0) ? (num / den) : std::numeric_limits<double>::quiet_NaN();
}

MCConvResult run_mc_convergence(
    const std::vector<SSVISliceSpec>& s12,
    uint64_t seed,
    const std::array<int, 3>& sizes,
    int streams_per_size,
    int cdf_nodes,
    int workers) {
    const auto t0 = std::chrono::steady_clock::now();
    if (workers < 1) workers = 1;
    const std::size_t ns = s12.size();

    // Build CDF tables once per slice.
    std::vector<DensityCDFTable> tables(ns);
    for (std::size_t i = 0; i < ns; ++i) {
        const RawSVI raw = ssvi_to_raw(s12[i].theta, s12[i].phi, s12[i].rho);
        tables[i] = build_density_cdf_table(raw, cdf_nodes);
    }

    struct Task {
        int s_idx;
        int n_idx;
        int st_idx;
    };
    std::vector<Task> tasks;
    tasks.reserve(ns * 3 * static_cast<std::size_t>(streams_per_size));
    for (int si = 0; si < static_cast<int>(ns); ++si) {
        for (int ni = 0; ni < 3; ++ni) {
            for (int st = 0; st < streams_per_size; ++st) {
                tasks.push_back(Task{si, ni, st});
            }
        }
    }

    std::vector<double> ests(tasks.size(), 0.0);
    std::atomic<std::size_t> next_t{0};
    const int n_th = std::min<int>(workers, static_cast<int>(tasks.size() > 0 ? tasks.size() : 1));
    {
        std::vector<std::thread> ths;
        ths.reserve(static_cast<std::size_t>(n_th));
        for (int w = 0; w < n_th; ++w) {
            ths.emplace_back([&]() {
                while (true) {
                    const std::size_t ti = next_t.fetch_add(1, std::memory_order_relaxed);
                    if (ti >= tasks.size()) break;
                    const Task tk = tasks[ti];
                    const int n = sizes[static_cast<std::size_t>(tk.n_idx)];
                    const int n_pairs = n / 2;
                    const auto& tbl = tables[static_cast<std::size_t>(tk.s_idx)];
                    const uint64_t s_seed = mix_stream_seed(
                        seed, 0xC091ULL,
                        static_cast<uint64_t>(s12[static_cast<std::size_t>(tk.s_idx)].slice_id),
                        static_cast<uint64_t>(n),
                        static_cast<uint64_t>(tk.st_idx));
                    Xoshiro256PP rng(s_seed);
                    double sum = 0.0;
                    for (int p = 0; p < n_pairs; ++p) {
                        const double u = rng.uniform_open();
                        const double e1 = std::exp(tbl.sample_x(u));
                        const double e2 = std::exp(tbl.sample_x(1.0 - u));
                        if (e1 > 1.0) sum += (e1 - 1.0);
                        if (e2 > 1.0) sum += (e2 - 1.0);
                    }
                    ests[ti] = sum / static_cast<double>(n);
                }
            });
        }
        for (auto& t : ths) t.join();
    }

    MCConvResult res;
    res.slices.resize(ns);
    res.total_runs = static_cast<int>(tasks.size());
    for (std::size_t si = 0; si < ns; ++si) {
        MCConvSliceResult sr{};
        sr.slice_id = s12[si].slice_id;
        sr.s12_idx = static_cast<int>(si);
        sr.theta = s12[si].theta;
        sr.sizes = sizes;
        sr.cdf_monotone_ok = tables[si].monotone_ok;
        if (!sr.cdf_monotone_ok) ++res.cdf_monotone_failures;
        const double w_atm = svi_eval_k(tables[si].raw, 0.0).w;
        sr.exact_atm_call = black_call_norm(0.0, w_atm);

        sr.records.reserve(static_cast<std::size_t>(3 * streams_per_size));
        for (int ni = 0; ni < 3; ++ni) {
            double mean = 0.0;
            double m2 = 0.0;
            for (int st = 0; st < streams_per_size; ++st) {
                const std::size_t ti = (si * 3 + static_cast<std::size_t>(ni)) * static_cast<std::size_t>(streams_per_size) +
                                       static_cast<std::size_t>(st);
                const double val = ests[ti];
                if (!std::isfinite(val) || val < 0.0) ++sr.non_finite_count;
                const double d1 = val - mean;
                mean += d1 / static_cast<double>(st + 1);
                const double d2 = val - mean;
                m2 += d1 * d2;
            }
            sr.mean_call[static_cast<std::size_t>(ni)] = mean;
            sr.sd_n[static_cast<std::size_t>(ni)] =
                (streams_per_size > 1) ? std::sqrt(std::max(0.0, m2 / static_cast<double>(streams_per_size - 1))) : 0.0;
        }
        sr.slope = ols_log_slope(sizes, sr.sd_n);
        if (!std::isfinite(sr.slope)) ++sr.non_finite_count;

        for (int ni = 0; ni < 3; ++ni) {
            for (int st = 0; st < streams_per_size; ++st) {
                const std::size_t ti = (si * 3 + static_cast<std::size_t>(ni)) * static_cast<std::size_t>(streams_per_size) +
                                       static_cast<std::size_t>(st);
                sr.records.push_back(MCRunRecord{
                    sr.slice_id, static_cast<int>(si),
                    sizes[static_cast<std::size_t>(ni)], st,
                    ests[ti], sr.sd_n[static_cast<std::size_t>(ni)], sr.slope
                });
            }
        }
        res.non_finite_count += sr.non_finite_count;
        res.slices[si] = std::move(sr);
    }

    res.elapsed_sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    return res;
}

}  // namespace bojagi
