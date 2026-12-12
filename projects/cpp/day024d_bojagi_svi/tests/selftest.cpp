#include "alloc_probe.hpp"
#include "atlas.hpp"
#include "black.hpp"
#include "calib.hpp"
#include "eval.hpp"
#include "grid.hpp"
#include "ioout.hpp"
#include "mc_density.hpp"
#include "rng.hpp"
#include "special.hpp"
#include "ssvi.hpp"
#include "svi_detect.hpp"
#include "svi_raw.hpp"
#include "treehash.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <limits>
#include <vector>

using namespace bojagi;

int main() {
    init_layer_a_tables();
    init_detector_tables();
    const double* k_tab = get_k_table();

    // 1. PRNG fixed vectors, uniform/normal moments, and inv_norm_cdf (z_crit_A).
    uint64_t sm0 = 0, sm1 = 0, xo0 = 0, xo1 = 0;
    fixed_prng_vectors(kBojagiSeed, sm0, sm1, xo0, xo1);
    SplitMix64 sm_ref(kBojagiSeed);
    Xoshiro256PP xo_ref(kBojagiSeed);
    assert(sm_ref.next() == sm0 && sm_ref.next() == sm1);
    assert(xo_ref.next() == xo0 && xo_ref.next() == xo1);
    const double zc = z_crit_a();
    assert(std::fabs(zc - 3.9424746949812528) < 1e-11);
    assert(std::fabs(norm_cdf(zc) - (1.0 - 0.01 / 248.0)) < 1e-14);

    // 2. Non-FMA guard mul_no_fma.
    const double af = 1.0 + std::ldexp(1.0, -27);
    const double bf = 1.0 - std::ldexp(1.0, -27);
    assert(mul_no_fma(af, bf, -1.0) == 0.0);
    assert(mul_no_fma(1e16, 1.0, -1e16) == 0.0);

    // 3. Durrleman g(k) on hand-computed examples locked in SPEC.md.
    {
        // Flat slice: b = 0 => g(k) == 1 identically.
        const RawSVI flat = make_raw_svi_from_wmin(0.04, 0.0, 0.0, 0.2, 0.0);
        for (double kv : {-1.5, -0.3, 0.0, 0.7, 1.8}) {
            const SVIPoint pt = svi_eval_k(flat, kv);
            assert(std::fabs(pt.w - 0.04) < 1e-15);
            assert(std::fabs(pt.g - 1.0) < 1e-15);
        }
        // Symmetric rational slice: m=0, sig=1, rho=0, b=0.5, w_min=1 => a=0.5.
        const RawSVI sym = make_raw_svi_from_wmin(1.0, 0.0, 0.0, 1.0, 0.5);
        assert(std::fabs(svi_eval_k(sym, 0.0).g - 1.25) < 1e-15);
        assert(std::fabs(svi_eval_k(sym, 0.75).g - 0.912375) < 1e-15);
        // Skewed rational slice: m=0.25, sig=0.5, rho=0.6, b=1.0, w_min=0.5 => a=0.1.
        const RawSVI sk = make_raw_svi_from_wmin(0.5, 0.6, 0.25, 0.5, 1.0);
        assert(std::fabs(sk.a - 0.1) < 1e-15);
        assert(std::fabs(svi_eval_k(sk, 0.25).g - 1.593125) < 1e-15);
    }

    // 4. Wing limits (A1) and exact minimum total variance w(k*) = w_min (A2).
    {
        const RawSVI s1 = make_raw_svi_from_wmin(0.04, -0.72, 0.15, 0.08, 1.35);
        double gm = 0.0, gp = 0.0;
        svi_wing_limits(s1, gm, gp);
        assert(std::fabs(svi_eval_k(s1, -1e12).g - gm) < 1e-9);
        assert(std::fabs(svi_eval_k(s1, +1e12).g - gp) < 1e-9);
        const double ks = svi_k_star(s1);
        assert(std::fabs(svi_eval_k(s1, ks).w - 0.04) < 1e-15);
        assert(std::fabs(svi_w_min_exact(s1) - 0.04) < 1e-15);
    }

    // 5. Complex-step derivatives w' and w'' vs analytical (A3).
    {
        const RawSVI s1 = make_raw_svi_from_wmin(0.05, -0.60, -0.10, 0.12, 0.84);
        for (int j = 0; j < kNK; j += 40) {
            const double kv = k_tab[j];
            const SVIPoint pt = svi_eval_k(s1, kv);
            double w1c = 0.0, w2c = 0.0;
            svi_complex_derivs(s1, kv, w1c, w2c);
            assert(std::fabs(pt.w1 - w1c) / std::max(1.0, std::fabs(pt.w1)) < 1e-13);
            assert(std::fabs(pt.w2 - w2c) / std::max(1.0, std::fabs(pt.w2)) < 1e-13);
        }
    }

    // 6. SSVI -> raw SVI exact mapping (A4), Black call vs quadrature & PCP (A10), D(k) vs -e^{-k} dc/dk, mass Simpson (A5).
    {
        const double theta = 0.10, phi = 1.5, rho = -0.6;
        const RawSVI raw = ssvi_to_raw(theta, phi, rho);
        for (int j = 0; j < kNK; j += 50) {
            const double kv = k_tab[j];
            const double ws = ssvi_w_direct(kv, theta, phi, rho);
            const double wr = svi_eval_k(raw, kv).w;
            assert(std::fabs(ws - wr) / std::max(1.0, ws) < 1e-14);
        }
        for (double kv : {-1.2, -0.3, 0.0, 0.4, 1.1}) {
            const double wv = svi_eval_k(raw, kv).w;
            const double cb = black_call_norm(kv, wv);
            const double pb = black_put_norm(kv, wv);
            const double cq = black_call_quad_simpson(kv, wv, 20000);
            assert(std::fabs(cb - cq) < 1e-12);
            assert(std::fabs((cb - pb) - (1.0 - std::exp(kv))) < 1e-12);
            // D(k) vs numerical -exp(-k) * dc/dk
            const double h = 1e-6;
            const double cp = black_call_norm(kv + h, svi_eval_k(raw, kv + h).w);
            const double cm = black_call_norm(kv - h, svi_eval_k(raw, kv - h).w);
            const double d_num = -std::exp(-kv) * (cp - cm) / (2.0 * h);
            const double d_an = svi_survival_D(raw, kv);
            assert(std::fabs(d_an - d_num) < 1e-8);
        }
        const double m_quad = ssvi_mass_simpson_u(raw, k_tab[0], k_tab[kNK - 1], 20000);
        const double m_ex = svi_survival_D(raw, k_tab[0]) - svi_survival_D(raw, k_tab[kNK - 1]);
        assert(std::fabs(m_quad - m_ex) < 1e-11);
    }

    // 7. Detector checks: flat slice -> 0 intervals; known violating slice -> finds interval; Lee-safe interior arb detected.
    {
        const RawSVI flat = make_raw_svi_from_wmin(0.04, 0.0, 0.0, 0.2, 0.0);
        const ButterflyDetectResult df = svi_butterfly_detect(flat, k_tab[0], k_tab[kNK - 1]);
        assert(df.det_neg_R == 0 && df.det_intervals == 0 && df.det_wing == 0);

        // Lee-violating slice: b = 1.5, rho = 0.8 => beta+ = 2.7 > 2.
        const RawSVI lv = make_raw_svi_from_wmin(0.05, 0.8, 0.0, 0.1, 1.5);
        const ButterflyDetectResult dlv = svi_butterfly_detect(lv, k_tab[0], k_tab[kNK - 1]);
        assert(dlv.det_neg_R == 1 && dlv.det_wing == 1 && dlv.det_intervals >= 1);

        // Interior-violating Lee-safe slice: small w_min = 0.005, sharp sigma = 0.02, rho = -0.6, b = 1.0 (beta- = 1.6 <= 2).
        const RawSVI iv = make_raw_svi_from_wmin(0.005, -0.6, 0.25, 0.02, 1.0);
        const ButterflyDetectResult div = svi_butterfly_detect(iv, k_tab[0], k_tab[kNK - 1]);
        assert(div.det_neg_R == 1 && div.det_wing == 0 && div.det_intervals >= 1);
    }

    // 8. ID encode/decode round-trip (sid, block_id, cell_id).
    {
        const int64_t test_sids[4] = {0LL, 3375LL, 30375123LL, kFullSeriesCount - 1};
        for (int64_t sid : test_sids) {
            const SeriesCoords c = decode_sid(sid);
            assert(encode_sid(c.iw, c.irho, c.im, c.isig, c.ib) == sid);
            const int bid = encode_block_id(c.iw, c.irho);
            int iw2 = -1, ir2 = -1;
            decode_block_id(bid, iw2, ir2);
            assert(iw2 == c.iw && ir2 == c.irho);
            const int64_t cid = encode_cell_id(sid, 1999);
            int64_t sid2 = -1;
            int j2 = -1;
            decode_cell_id(cid, sid2, j2);
            assert(sid2 == sid && j2 == 1999);
        }
        // Mirror k_j exactness.
        for (int j = 0; j < kNK; ++j) {
            assert(k_tab[kNK - 1 - j] == -k_tab[j]);
        }
    }

    // 9. Active-set QP (solve_inner_qp_qr) vs brute-force random sampling over feasible Domain D polytope.
    {
        Xoshiro256PP qr_rng(987654321ULL);
        for (int trial = 0; trial < 10; ++trial) {
            const double sig = 0.05 + 0.5 * qr_rng.uniform_open();
            const double m = -0.3 + 0.6 * qr_rng.uniform_open();
            double ks[41], ys[41], ws[41];
            double w_max = 0.0;
            for (int i = 0; i < 41; ++i) {
                ks[i] = -0.8 + 1.6 * (static_cast<double>(i) / 40.0);
                ys[i] = (ks[i] - m) / sig;
                // Intentionally noisy/steep quotes to activate Domain D boundaries.
                ws[i] = std::max(0.01, 0.05 + 1.8 * std::fabs(ks[i] - 0.1) + 0.05 * qr_rng.norm_single());
                if (ws[i] > w_max) w_max = ws[i];
            }
            const QPInnerResult qp = solve_inner_qp_qr(ys, ws, 41, sig, true);
            assert(qp.ok);
            assert(qp.a >= -1e-12 && qp.a <= w_max + 1e-12);
            assert(qp.c >= -1e-12 && std::fabs(qp.d) <= qp.c + 1e-12 && qp.c + std::fabs(qp.d) <= 2.0 * sig + 1e-12);
            // Compare against 2,000 feasible random candidates in Domain D box (a, p, q).
            for (int r = 0; r < 2000; ++r) {
                const double av = w_max * qr_rng.uniform_open();
                const double pv = 2.0 * sig * qr_rng.uniform_open();
                const double qv = 2.0 * sig * qr_rng.uniform_open();
                const double cv = 0.5 * (pv + qv);
                const double dv = 0.5 * (pv - qv);
                double sse = 0.0;
                for (int i = 0; i < 41; ++i) {
                    const double pred = av + dv * ys[i] + cv * std::sqrt(ys[i] * ys[i] + 1.0);
                    const double diff = pred - ws[i];
                    sse += diff * diff;
                }
                assert(qp.sse <= sse + 1e-11);
            }
        }
    }

    // 10. Exact noiseless calibration parameter recovery on 2 S64 slices.
    {
        const std::vector<SSVISliceSpec> full_b = build_layer_b_specs(true);
        std::vector<SSVISliceSpec> s_free, s12, s64;
        select_ssvi_subsets(full_b, s_free, s12, s64);
        assert(s_free.size() == 2152 && s12.size() == 12 && s64.size() == 64);
        for (int idx : {10, 50}) {
            const auto& sp = s64[static_cast<std::size_t>(idx)];
            const RawSVI truth = ssvi_to_raw(sp.theta, sp.phi, sp.rho);
            const double kh = 2.5 * std::sqrt(sp.theta);
            double ks[41], ws[41];
            for (int j = 0; j < 41; ++j) {
                ks[j] = (static_cast<double>(j - 20) / 20.0) * kh;
                ws[j] = svi_eval_k(truth, ks[j]).w;
            }
            const CalibFitResult fit = svi_quasi_explicit_calibrate(ks, ws, 41, true, k_tab[0], k_tab[kNK - 1]);
            const double err = std::max({
                std::fabs(fit.params.a - truth.a),
                std::fabs(fit.params.b - truth.b),
                std::fabs(fit.params.rho - truth.rho),
                std::fabs(fit.params.m - truth.m),
                std::fabs(fit.params.sigma - truth.sigma)
            });
            assert(err < 1e-8);
        }
    }

    // 11. Mini-grid end-to-end: detector vs enumeration (H2), mirror placebo (H9), small SSVI calendar (H6),
    //     order placebo (A9), and worker 1 vs 4 invariance.
    {
        const FullRunBundle b1 = run_bojagi_bundle(false, kBojagiSeed, 1, nullptr, "");
        const FullRunBundle b4 = run_bojagi_bundle(false, kBojagiSeed, 4, nullptr, "");
        assert(b1.grid_checksum == b4.grid_checksum);
        assert(b1.layer_a.digest == b4.layer_a.digest);
        assert(b1.layer_b.digest == b4.layer_b.digest);
        assert(b1.layer_c_digest == b4.layer_c_digest);

        assert(b1.layer_a.h1_lee2_violations == 0);
        assert(b1.layer_a.h2_miss_i == 0 && b1.layer_a.h2_miss_ii == 0 && b1.layer_a.h2_miss_iii == 0);
        assert(b1.layer_a.h9_mirror_mismatches == 0 && b1.layer_a.h9_self_mirror_mismatches == 0);
        assert(b1.layer_b.calendar_violations == 0 && b1.layer_b.gj_sufficient_violations == 0);

        // Order placebo on mini grid.
        std::vector<int> rev_ord(15);
        for (int i = 0; i < 15; ++i) rev_ord[static_cast<std::size_t>(i)] = 14 - i;
        const uint64_t h_rev = run_mini_checksum(kBojagiSeed, 2, &rev_ord);
        assert(h_rev == b1.grid_checksum);
    }

    // 12. NaN/Infinity guard, vacuous/hampa detector probes, and zero heap allocations in cell loop.
    {
        std::vector<VacuousFlag> vf;
        assert(evaluate_criterion("NAN_CHK", std::numeric_limits<double>::quiet_NaN(), 1.0, "<=", 1.0, 0.0, 0.0, false, vf) == "belum diketahui");
        assert(evaluate_criterion("INF_CHK", std::numeric_limits<double>::infinity(), 1.0, "<=", 1.0, 0.0, 0.0, false, vf) == "belum diketahui");
        assert(run_vacuous_detector_probes() == 3);

        const uint64_t loop_allocs = measure_layer_a_loop_allocs();
        assert(loop_allocs == 0ULL);
        std::cout << "SELFTEST PASSED: z_crit_A=" << zc
                  << " loop_allocs=" << loop_allocs
                  << " alloc_probe=" << (alloc_probe_supported() ? "active" : "sanitizer")
                  << "\n";
    }

    return 0;
}
