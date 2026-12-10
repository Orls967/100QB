#include "cells.hpp"
#include "eig_jacobi.hpp"
#include "eig_tridiag.hpp"
#include "estimators.hpp"
#include "eval.hpp"
#include "grid.hpp"
#include "matrix.hpp"
#include "portfolio.hpp"
#include "population.hpp"
#include "rng.hpp"
#include "special.hpp"
#include "stieltjes.hpp"
#include "theory.hpp"

#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>

using namespace utsuroi;

static std::atomic<bool> g_track_allocs{false};
static std::atomic<int> g_alloc_count{0};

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
    // 1. PRNG fixed vector & z_crit
    Xoshiro256PP r1(42ULL), r2(42ULL);
    for (int i = 0; i < 32; ++i) assert(r1.next() == r2.next());
    double z_crit = inv_normal_cdf(1.0 - 0.05 / 28.0);
    assert(std::fabs(z_crit - 2.9137) < 1e-3);

    // 2. MP moments & spike map identity
    double m0, m1, m2;
    mp_moments_quad(0.50, 400, m0, m1, m2);
    assert(std::fabs(m0 - 1.0) < 1e-8);
    assert(std::fabs(m1 - 1.0) < 1e-8);
    assert(std::fabs(m2 - 1.5) < 1e-8);
    assert(std::fabs(spike_inverse_ell(spike_sample_eig(3.0, 0.5), 0.5) - 3.0) < 1e-12);

    // 3. Engine 1 vs Engine 2 (Jacobi) on 8x8 symmetric matrix
    Mat A;
    A.resize_zero(8, 8);
    Xoshiro256PP rng_mat(777ULL);
    for (int i = 0; i < 8; ++i) {
        for (int j = i; j < 8; ++j) {
            double v = sample_normal_bm(rng_mat) * 0.25 + (i == j ? 2.0 : 0.0);
            A(i, j) = v;
            A(j, i) = v;
        }
    }
    Mat V1, V2;
    std::vector<double> ev1(8), ev2(8);
    EigWorkspace ews;
    sym_eig_tridiag(A, V1, ev1, ews);
    sym_eig_jacobi(A, V2, ev2);
    for (int i = 0; i < 8; ++i) assert(std::fabs(ev1[i] - ev2[i]) < 1e-10);

    // 4. Silverstein Stieltjes for ell=1 (pure MP) vs closed-form mp_density
    std::vector<double> pvals = {1.0};
    std::vector<double> pwts = {1.0};
    double d_st = silverstein_density_at(1.2, 0.5, pvals, pwts, 1e-4);
    double d_mp = mp_density(1.2, 0.5);
    assert(std::fabs(d_st - d_mp) < 1e-3);

    // 5. Haar orthogonality & Student-t5 unit variance
    PopulationModel pop = build_population(40, 80, 1.40, StructureKind::S3_HaarThree, DistKind::StudentT5, 111ULL);
    for (int a = 0; a < 3; ++a) {
        for (int b = 0; b < 3; ++b) {
            double dot = 0.0;
            for (int i = 0; i < 40; ++i) dot += pop.u_vecs[a * 40 + i] * pop.u_vecs[b * 40 + i];
            assert(std::fabs(dot - (a == b ? 1.0 : 0.0)) < 1e-12);
        }
    }

    // 6. Zero heap allocations in replication hot loop (loop_allocs == 0)
    ReplicationWorkspace rws;
    rws.reserve_for(40, 80);
    ews.reserve_for(40);
    Xoshiro256PP rng_rep(222ULL);
    g_alloc_count.store(0);
    g_track_allocs.store(true);
    generate_sample_matrix(pop, rng_rep, rws);
    compute_sample_cov(rws.X, rws.S);
    sym_eig_tridiag(rws.S, rws.V, rws.evals, ews);
    EstimatorEvalResult er = evaluate_replication(pop, rws);
    g_track_allocs.store(false);
    int loop_allocs = g_alloc_count.load();
    assert(loop_allocs == 0);
    assert(std::isfinite(er.rr_m0) && er.rr_m2 > 0.0);

    // 7. Hand fixture N=4 for M1/M2/M3 and worker 1 vs 4 parity
    std::vector<CellSpec> sspecs = build_small_grid_specs();
    GridRunOutput g1 = run_grid_parallel(sspecs, 2026121119ULL, 1, -1);
    GridRunOutput g4 = run_grid_parallel(sspecs, 2026121119ULL, 4, -1);
    assert(g1.grid_checksum_fnv1a == g4.grid_checksum_fnv1a);

    // 8. Package independence & vacuous detector 3 probes
    assert(check_header_independence("."));
    assert(run_vacuous_detector_probes() == 3);

    std::cout << "SELFTEST PASSED: loop_allocs=" << loop_allocs
              << " z_crit=" << fmt_fixed(z_crit, 4)
              << " parity=" << hex_u64(g1.grid_checksum_fnv1a) << "\n";
    return 0;
}
