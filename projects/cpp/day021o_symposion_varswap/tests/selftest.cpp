#include "cos_pricer.hpp"
#include "eval.hpp"
#include "gil_pelaez.hpp"
#include "grid.hpp"
#include "heston.hpp"
#include "metrics.hpp"
#include "qe_mc.hpp"
#include "replication.hpp"
#include "rng.hpp"
#include "special.hpp"
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>

static std::atomic<bool> g_track_alloc{false};
static std::atomic<size_t> g_alloc_count{0};

void* operator new(std::size_t sz) {
    if (g_track_alloc.load(std::memory_order_relaxed)) {
        g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz);
    if (!p) throw std::bad_alloc();
    return p;
}

void operator delete(void* p) noexcept {
    std::free(p);
}

void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}

int main() {
    using namespace symposion;

    // 1. PRNG deterministic fixed-vector check
    Xoshiro256PP r1(2026121015ULL);
    Xoshiro256PP r2(2026121015ULL);
    for (int i = 0; i < 10; ++i) {
        assert(r1.next() == r2.next());
    }

    // 2. z_crit for m=20 Bonferroni (~3.0233)
    const double z_crit = inv_norm_cdf(1.0 - 0.05 / 40.0);
    assert(std::abs(z_crit - 3.023338) < 1e-4);

    // 3. Heston CF phi(0)=1, martingale E[S_T]=F, and K_var vs CF derivative
    const auto sets = get_parameter_sets(true);
    const HestonParams& p1 = sets[0];
    const std::complex<double> phi0 = char_func_log_s(p1, 1.0, std::complex<double>(0.0, 0.0));
    const std::complex<double> phimi = char_func_log_s(p1, 1.0, std::complex<double>(0.0, -1.0));
    const double F1 = forward_price(p1, 1.0);
    assert(std::abs(phi0 - 1.0) < 1e-12);
    assert(std::abs(phimi - F1 / p1.S0) < 1e-10);
    assert(std::abs(fair_variance(p1, 1.0) - kvar_from_cf(p1, 1.0)) < 1e-8);

    // 4. Put-call parity & Gil-Pelaez vs COS
    const double disc = std::exp(-p1.r * 1.0);
    for (double K : {80.0, 100.0, 125.0}) {
        const double gpc = gp_price_option(p1, K, 1.0, true);
        const double gpp = gp_price_option(p1, K, 1.0, false);
        const double cosc = cos_price_option(p1, K, 1.0, true);
        const double cosp = cos_price_option(p1, K, 1.0, false);
        assert(std::abs((gpc - gpp) - disc * (F1 - K)) < 1e-8);
        assert(std::abs((cosc - cosp) - disc * (F1 - K)) < 1e-8);
        assert(std::abs(gpc - cosc) < 1e-7);
        assert(std::abs(gpp - cosp) < 1e-7);
    }

    // 5. BS limit P0 (xi=0), Euler-Maclaurin prediction, and symmetry placebo
    const HestonParams& p0 = sets.back();
    assert(std::abs(fair_variance(p0, 1.0) - 0.04) < 1e-12);
    const double rep0 = replicate_varswap(p0, 1.0, 1.0, 3.0, true, false);
    const double rep0_sym = replicate_varswap(p0, 1.0, 1.0, 3.0, true, true);
    const double pred0 = predict_bs_discretization_bias(p0, 1.0, 1.0, 3.0);
    assert(std::abs((rep0 - 0.04) - pred0) < 1e-6);
    assert(std::abs(rep0 - rep0_sym) < 1e-10);

    // 6. IV roundtrip
    const double c_bs = bs_call(100.0, 105.0, 0.03, 0.01, 0.25, 1.0);
    assert(std::abs(implied_vol(100.0, 105.0, 0.03, 0.01, 1.0, c_bs, true) - 0.25) < 1e-10);

    // 7. MC QE unbiasedness on mini grid & zero hot-loop heap allocations (loop_allocs == 0)
    const auto mc1 = run_qe_mc(p1, 0.5, 24, 1000, 504, 2026121077ULL);
    assert(std::abs(mc1.t_stat) < z_crit);
    assert(mc1.se >= 1e-12);

    Xoshiro256PP rng_alloc(777ULL);
    g_alloc_count.store(0, std::memory_order_relaxed);
    g_track_alloc.store(true, std::memory_order_relaxed);
    volatile double v_sink = qe_single_path_var(p1, 0.5, 504, rng_alloc);
    g_track_alloc.store(false, std::memory_order_relaxed);
    (void)v_sink;
    assert(g_alloc_count.load() == 0);

    // 8. Worker 1 vs 4 parity on small grid
    const auto g1 = run_grid("small", 1, 2026121015ULL);
    const auto g4 = run_grid("small", 4, 2026121015ULL);
    assert(g1.grid_checksum_fnv1a == g4.grid_checksum_fnv1a);

    // 9. Vacuous detector (hampa) synthetic cases
    std::vector<VacuousFlag> vf;
    assert(evaluate_criterion(true, false, true, 1e-15, 1e-12, 0.0, 0.0, "S1", vf) == "hampa");
    assert(evaluate_criterion(true, false, true, 1e-3, 1e-12, 2000.0, 0.0, "S2", vf) == "hampa");
    assert(evaluate_criterion(true, false, true, 1e-3, 1e-12, 2.0, 75.0, "S3", vf) == "hampa");
    assert(vf.size() == 3);

    std::cout << "SELFTEST OK: all 9 suites passed (loop_allocs=0, z_crit=" << z_crit << ")\n";
    return 0;
}
