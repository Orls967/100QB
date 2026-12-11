#include "population.hpp"
#include "special.hpp"

#include <cmath>

namespace utsuroi {

PopulationModel build_population(
    int N,
    int T,
    double rho,
    StructureKind structure,
    DistKind dist,
    uint64_t pop_seed) {
    PopulationModel pop;
    pop.N = N;
    pop.T = T;
    pop.c = static_cast<double>(N) / static_cast<double>(T);
    pop.rho = rho;
    pop.structure = structure;
    pop.dist = dist;

    double bbp = 1.0 + std::sqrt(pop.c);
    if (rho <= 0.0) {
        pop.num_spikes = 0;
    } else if (structure == StructureKind::S3_HaarThree) {
        pop.num_spikes = 3;
        double mults[3] = {1.0, 0.75, 0.50};
        for (int k = 0; k < 3; ++k) {
            double ell = std::max(1.0, rho * mults[k] * bbp);
            pop.spike_ells[k] = ell;
        }
    } else {
        pop.num_spikes = 1;
        pop.spike_ells[0] = std::max(1.0, rho * bbp);
    }

    for (int k = 0; k < pop.num_spikes; ++k) {
        pop.spike_sqrt_m1[k] = std::sqrt(pop.spike_ells[k]) - 1.0;
        pop.spike_m1[k] = pop.spike_ells[k] - 1.0;
        pop.spike_inv_m1[k] = (1.0 / pop.spike_ells[k]) - 1.0;
    }

    pop.u_vecs.assign(static_cast<std::size_t>(pop.num_spikes) * N, 0.0);
    if (pop.num_spikes > 0) {
        if (structure == StructureKind::S2_MarketMode) {
            double val = 1.0 / std::sqrt(static_cast<double>(N));
            for (int i = 0; i < N; ++i) pop.u_vecs[i] = val;
        } else {
            Xoshiro256PP rng(pop_seed);
            for (int k = 0; k < pop.num_spikes; ++k) {
                double* uk = pop.u_vecs.data() + static_cast<std::size_t>(k) * N;
                for (int i = 0; i < N; ++i) {
                    uk[i] = sample_normal_bm(rng);
                }
                // Gram-Schmidt orthonormalization against previous spikes
                for (int p = 0; p < k; ++p) {
                    const double* up = pop.u_vecs.data() + static_cast<std::size_t>(p) * N;
                    double dot = 0.0;
                    for (int i = 0; i < N; ++i) dot += uk[i] * up[i];
                    for (int i = 0; i < N; ++i) uk[i] -= dot * up[i];
                }
                double norm = 0.0;
                for (int i = 0; i < N; ++i) norm += uk[i] * uk[i];
                double inv_norm = 1.0 / std::sqrt(norm);
                for (int i = 0; i < N; ++i) uk[i] *= inv_norm;
            }
        }
    }

    // ||Sigma||_F^2 = (N - num_spikes) * 1^2 + sum_k ell_k^2
    pop.sigma_frob_sq = static_cast<double>(N - pop.num_spikes);
    for (int k = 0; k < pop.num_spikes; ++k) {
        pop.sigma_frob_sq += pop.spike_ells[k] * pop.spike_ells[k];
    }

    // 1^T Sigma^{-1} 1 = N + sum_k (1/ell_k - 1) * (1^T u_k)^2
    double ones_inv_ones = static_cast<double>(N);
    for (int k = 0; k < pop.num_spikes; ++k) {
        const double* uk = pop.u_vecs.data() + static_cast<std::size_t>(k) * N;
        double sum_u = 0.0;
        for (int i = 0; i < N; ++i) sum_u += uk[i];
        ones_inv_ones += pop.spike_inv_m1[k] * (sum_u * sum_u);
    }
    pop.oracle_gmv_var = 1.0 / ones_inv_ones;

    return pop;
}

namespace {

// Exact 128-layer Marsaglia-Tsang Ziggurat table for standard normal N(0, 1) (zero heap allocs).
struct ZigguratTable {
    static constexpr double kR = 3.442619855899;
    static constexpr double kV = 9.91256303526217e-3;
    uint32_t kn[128];
    double wn[128];
    double fn[128];

    ZigguratTable() {
        const double m1 = 2147483648.0;
        double dn = kR, tn = kR;
        double q = kV / std::exp(-0.5 * dn * dn);
        kn[0] = static_cast<uint32_t>((dn / q) * m1);
        kn[1] = 0;
        wn[0] = q / m1;
        wn[127] = dn / m1;
        fn[0] = 1.0;
        fn[127] = std::exp(-0.5 * dn * dn);
        for (int i = 126; i >= 1; --i) {
            dn = std::sqrt(-2.0 * std::log(kV / dn + std::exp(-0.5 * dn * dn)));
            kn[i + 1] = static_cast<uint32_t>((dn / tn) * m1);
            tn = dn;
            fn[i] = std::exp(-0.5 * dn * dn);
            wn[i] = dn / m1;
        }
    }
};

static const ZigguratTable g_zig;

inline double sample_normal_zig(Xoshiro256PP& rng) {
    for (;;) {
        uint64_t r = rng.next();
        int32_t hz = static_cast<int32_t>(r >> 32);
        uint32_t iz = static_cast<uint32_t>(r) & 127U;
        uint32_t abs_hz = (hz < 0) ? static_cast<uint32_t>(-static_cast<int64_t>(hz)) : static_cast<uint32_t>(hz);
        if (abs_hz < g_zig.kn[iz]) {
            return static_cast<double>(hz) * g_zig.wn[iz];
        }
        if (iz == 0) {
            // Tail x > kR via Marsaglia rejection
            for (;;) {
                double u1 = rng.uniform_u01();
                if (u1 < 1e-15) u1 = 1e-15;
                double u2 = rng.uniform_u01();
                if (u2 < 1e-15) u2 = 1e-15;
                double x = -std::log(u1) / ZigguratTable::kR;
                double y = -std::log(u2);
                if (y + y >= x * x) {
                    return (hz > 0) ? (ZigguratTable::kR + x) : -(ZigguratTable::kR + x);
                }
            }
        }
        double x = static_cast<double>(hz) * g_zig.wn[iz];
        if (g_zig.fn[iz] + rng.uniform_u01() * (g_zig.fn[iz - 1] - g_zig.fn[iz]) < std::exp(-0.5 * x * x)) {
            return x;
        }
    }
}

}  // namespace

void generate_sample_matrix(
    const PopulationModel& pop,
    Xoshiro256PP& rng,
    ReplicationWorkspace& ws) {
    const int T = pop.T;
    const int N = pop.N;
    double* __restrict xp = ws.X.data.data();
    double* __restrict zp = ws.z_row.data();

    for (int t = 0; t < T; ++t) {
        if (pop.dist == DistKind::Gaussian) {
            for (int i = 0; i < N; ++i) zp[i] = sample_normal_zig(rng);
        } else {
            // Exact unit-variance Student-t(5) via 2 Ziggurat normals + chi2(4) = -2*log(u3*u4)
            for (int i = 0; i < N; ++i) {
                double z0 = sample_normal_zig(rng);
                double z1 = sample_normal_zig(rng);
                double u3 = rng.uniform_u01();
                if (u3 < 1e-15) u3 = 1e-15;
                double u4 = rng.uniform_u01();
                if (u4 < 1e-15) u4 = 1e-15;
                double chi2 = -2.0 * std::log(u3 * u4) + z1 * z1;
                if (chi2 < 1e-30) chi2 = 1e-30;
                zp[i] = z0 * std::sqrt(3.0 / chi2);
            }
        }

        double* __restrict row = xp + static_cast<std::size_t>(t) * N;
        for (int i = 0; i < N; ++i) row[i] = zp[i];

        for (int k = 0; k < pop.num_spikes; ++k) {
            const double* __restrict uk = pop.u_vecs.data() + static_cast<std::size_t>(k) * N;
            double dot = 0.0;
            for (int i = 0; i < N; ++i) dot += zp[i] * uk[i];
            double coeff = pop.spike_sqrt_m1[k] * dot;
            for (int i = 0; i < N; ++i) row[i] += coeff * uk[i];
        }
    }
}

}  // namespace utsuroi
