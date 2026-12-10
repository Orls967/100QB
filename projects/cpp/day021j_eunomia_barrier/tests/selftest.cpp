#include "analytic.hpp"
#include "discrete.hpp"
#include "eval.hpp"
#include "grid.hpp"
#include "metrics.hpp"
#include "rng.hpp"

#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>
#include <vector>

namespace {
std::atomic<bool> g_track_allocs{false};
std::atomic<size_t> g_alloc_count{0};
}  // namespace

void* operator new(std::size_t sz) {
    if (g_track_allocs.load(std::memory_order_relaxed)) {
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
    using namespace eunomia;

    // 1. PRNG determinism & normal CDF check.
    {
        Xoshiro256PP r1(123456789ULL);
        Xoshiro256PP r2(123456789ULL);
        for (int i = 0; i < 64; ++i) {
            assert(r1.next_u64() == r2.next_u64());
        }
        assert(std::abs(norm_cdf(0.0) - 0.5) < 1e-15);
        assert(std::abs(norm_cdf(1.959963984540054) - 0.975) < 1e-12);
    }

    // 2. Reiner-Rubinstein boundary identities & BGK beta.
    {
        const double c_bs = bs_call(100.0, 100.0, 0.05, 0.20, 1.0);
        assert(std::abs(doc_continuous(100.0, 100.0, 0.05, 0.20, 1.0, 1e-6) - c_bs) < 1e-10);
        assert(std::abs(uoc_continuous(100.0, 100.0, 0.05, 0.20, 1.0, 1e13) - c_bs) < 1e-10);
        assert(std::abs(doc_continuous(90.0, 100.0, 0.05, 0.20, 1.0, 90.0)) < 1e-12);
        const double beta = compute_bgk_beta();
        assert(std::abs(beta - 0.5825971579) < 1e-8);
    }

    // 3. Discrete quadrature vs CRR binomial tree (DOC H=90, m=16) & UOC limit.
    {
        BarrierParams p{100.0, 100.0, 0.05, 0.20, 1.0, 90.0, ContractType::DOC};
        QuadratureWorkspace ws;
        ws.reserve(601);
        const double q_val = discrete_quadrature(p, 16, 601, ws);
        const double crr_val = discrete_crr_binomial(p, 16, 164);
        if (std::abs(q_val - crr_val) > 5e-3) {
            std::cerr << "q_val=" << q_val << " crr_val=" << crr_val << "\n";
        }
        assert(std::abs(q_val - crr_val) <= 5e-3);

        BarrierParams pu{100.0, 100.0, 0.05, 0.20, 1.0, 125.0, ContractType::UOC};
        const double qu = discrete_quadrature(pu, 16, 601, ws);
        const double crru = discrete_crr_binomial(pu, 16, 212);
        assert(std::abs(qu - crru) <= 1.5e-2);
    }

    // 4. Hot-loop zero heap allocations (loop_allocs == 0).
    {
        BarrierParams p{100.0, 100.0, 0.05, 0.20, 1.0, 90.0, ContractType::DOC};
        QuadratureWorkspace ws;
        ws.reserve(401);
        const double c_bs = bs_call(100.0, 100.0, 0.05, 0.20, 1.0);

        g_alloc_count.store(0, std::memory_order_relaxed);
        g_track_allocs.store(true, std::memory_order_relaxed);
        const double qv = discrete_quadrature(p, 16, 401, ws);
        const double mcv = discrete_mc_single_rep(p, 16, 256, 98765ULL, 0.85, c_bs);
        g_track_allocs.store(false, std::memory_order_relaxed);

        const size_t loop_allocs = g_alloc_count.load(std::memory_order_relaxed);
        assert(loop_allocs == 0);
        assert(std::isfinite(qv) && std::isfinite(mcv));
    }

    // 5. Vacuous (hampa) detector tests (se < se_floor, |t_stat| > 1e3, |cohen_d| > 50).
    {
        std::vector<VacuousFlag> flags;
        const Status s1 =
            evaluate_criterion(true, false, true, 1e-13, 1e-12, 5.0, 1.0, "T1", flags);
        const Status s2 =
            evaluate_criterion(true, false, true, 1e-3, 1e-12, 1500.0, 1.0, "T2", flags);
        const Status s3 =
            evaluate_criterion(true, false, true, 1e-3, 1e-12, 5.0, 60.0, "T3", flags);
        assert(s1 == Status::Hampa);
        assert(s2 == Status::Hampa);
        assert(s3 == Status::Hampa);
        assert(flags.size() == 3);
    }

    // 6. Multi-worker parity on small grid (1 vs 4 workers).
    {
        GridConfig c1;
        c1.small_mode = true;
        c1.workers = 1;
        GridConfig c4 = c1;
        c4.workers = 4;
        const uint64_t ck1 = compute_grid_checksum(run_grid(c1));
        const uint64_t ck4 = compute_grid_checksum(run_grid(c4));
        assert(ck1 == ck4);
    }

    std::cout << "SELFTEST PASSED (all 6 checks, loop_allocs=0, hampa=3/3, parity OK)\n";
    return 0;
}
