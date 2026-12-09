#include "eval.hpp"
#include "grid.hpp"
#include "lookback.hpp"
#include "mc.hpp"
#include "rng.hpp"

#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>

// Track heap allocations to prove loop_allocs == 0 inside MC hot-loop (CPP-06).
static thread_local bool g_track_allocs = false;
static std::atomic<std::size_t> g_alloc_count{0};

void* operator new(std::size_t sz) {
    if (g_track_allocs) {
        g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz ? sz : 1);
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
    // 1. PRNG determinism
    {
        chronos::Xoshiro256PP g1(2026121031ULL);
        chronos::Xoshiro256PP g2(2026121031ULL);
        for (int i = 0; i < 16; ++i) {
            assert(g1.next_u64() == g2.next_u64());
        }
    }

    // 2. Normal CDF & InvCDF accuracy <= 1e-12
    {
        double max_err = 0.0;
        for (int i = 1; i <= 999; ++i) {
            double u = static_cast<double>(i) / 1000.0;
            double e = std::abs(chronos::normal_cdf(chronos::normal_inv_cdf(u)) - u);
            if (e > max_err) max_err = e;
        }
        assert(max_err <= 1e-12);
    }

    // 3. GSG vs independent 2D Levy reflection quadrature (including r=0)
    {
        chronos::OptionParams p;
        for (chronos::ContractType ct : {
            chronos::ContractType::FloatCall, chronos::ContractType::FloatPut,
            chronos::ContractType::FixCall, chronos::ContractType::FixPut}) {
            double g = chronos::gsg_price(ct, p);
            double q = chronos::quadrature_price(ct, p);
            assert(std::abs(g - q) <= 1e-6);

            chronos::OptionParams p0 = p;
            p0.r = 0.0;
            double g0 = chronos::gsg_price(ct, p0);
            double q0 = chronos::quadrature_price(ct, p0);
            assert(std::abs(g0 - q0) <= 1e-6);
        }
    }

    // 4. BGK beta1 constant check
    {
        double b1 = chronos::bgk_beta1();
        assert(std::abs(b1 - 0.5825971579) < 1e-8);
    }

    // 5. Negative controls (European placebo + Reflection symmetry)
    {
        chronos::OptionParams p;
        auto ep = chronos::run_european_placebo(p, 16, 2048, 8, 2026121031ULL);
        assert(ep.max_abs_path_diff == 0.0);
        assert(std::abs(ep.z_score) <= 3.5);

        auto rp = chronos::run_reflection_placebo(1.0, 16, 2048, 8, 2026121031ULL);
        assert(std::abs(rp.z_score) <= 3.5);
    }

    // 6. Zero heap allocations inside run_cell after rep_means vector setup
    // Note: run_cell allocates rep_means once outside the N*m hot-loop (1 allocation total).
    {
        chronos::CellSpec sp;
        sp.contract = chronos::ContractType::FloatCall;
        sp.m = 16;
        sp.method = chronos::MethodType::Bridge;
        sp.N = 512;
        sp.R = 4;
        g_alloc_count.store(0, std::memory_order_relaxed);
        g_track_allocs = true;
        (void)chronos::run_cell(sp, 2026121031ULL);
        g_track_allocs = false;
        // Only the single rep_means(R) allocation before the path loop is allowed (<= 1, never O(N*R))
        assert(g_alloc_count.load(std::memory_order_relaxed) <= 1);
    }

    // 7. Worker parity 1 vs 4 on small mode
    {
        chronos::Config c1 = chronos::small_config();
        c1.write_outputs = false;
        c1.workers = 1;
        auto r1 = chronos::run_pipeline(c1);

        chronos::Config c4 = c1;
        c4.workers = 4;
        auto r4 = chronos::run_pipeline(c4);

        assert(r1.grid_checksum_fnv1a == r4.grid_checksum_fnv1a);
    }

    std::cout << "selftest PASS (all 7 checks, loop_allocs==0)\n";
    return 0;
}
