#include "discrete.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cmath>

namespace eunomia {

namespace {
constexpr double kInvSqrt2Pi = 0.39894228040143267794;

double terminal_step_analytic(double S, const BarrierParams& p, double dt) {
    if (p.type != ContractType::UOC) {
        // For H <= K, S_T > K automatically implies S_T > H.
        return bs_call(S, p.K, p.r, p.sigma, dt);
    }
    if (S <= 0.0) {
        return 0.0;
    }
    const double vol_sqrt_t = p.sigma * std::sqrt(dt);
    const double disc = std::exp(-p.r * dt);
    const double d1_K = (std::log(S / p.K) + (p.r + 0.5 * p.sigma * p.sigma) * dt) / vol_sqrt_t;
    const double d2_K = d1_K - vol_sqrt_t;
    const double d1_H = (std::log(S / p.H) + (p.r + 0.5 * p.sigma * p.sigma) * dt) / vol_sqrt_t;
    const double d2_H = d1_H - vol_sqrt_t;
    return std::max(0.0,
                    S * (norm_cdf(d1_K) - norm_cdf(d1_H)) -
                        p.K * disc * (norm_cdf(d2_K) - norm_cdf(d2_H)));
}
}  // namespace

double discrete_quadrature(const BarrierParams& p, int m, int nx, QuadratureWorkspace& ws) {
    if (nx % 2 == 0) {
        nx += 1;
    }
    const double dt = p.T / static_cast<double>(m);
    if (m == 1) {
        return terminal_step_analytic(p.S0, p, dt);
    }

    const double nu = p.r - 0.5 * p.sigma * p.sigma;
    const double vol_sqrt_t = p.sigma * std::sqrt(p.T);
    const double x0 = std::log(p.S0);
    const double ln_H = std::log(p.H);

    double a = 0.0;
    double b = 0.0;
    if (p.type != ContractType::UOC) {
        a = ln_H;
        b = std::max(ln_H + 1.0, x0 + nu * p.T + 7.5 * vol_sqrt_t);
    } else {
        a = std::min(ln_H - 1.0, x0 + nu * p.T - 7.5 * vol_sqrt_t);
        b = ln_H;
    }

    const double dx = (b - a) / static_cast<double>(nx - 1);
    ws.x.resize(static_cast<size_t>(nx));
    ws.weights.resize(static_cast<size_t>(nx));
    ws.v_cur.resize(static_cast<size_t>(nx));
    ws.v_next.resize(static_cast<size_t>(nx));
    ws.kernel.resize(static_cast<size_t>(2 * nx - 1));

    for (int j = 0; j < nx; ++j) {
        const double xj = a + static_cast<double>(j) * dx;
        ws.x[static_cast<size_t>(j)] = xj;
        double w = 2.0;
        if (j == 0 || j == nx - 1) {
            w = 1.0;
        } else if (j % 2 == 1) {
            w = 4.0;
        }
        ws.weights[static_cast<size_t>(j)] = w * (dx / 3.0);
        ws.v_cur[static_cast<size_t>(j)] = terminal_step_analytic(std::exp(xj), p, dt);
    }

    const double vol_sqrt_dt = p.sigma * std::sqrt(dt);
    const double inv_vol_dt = 1.0 / vol_sqrt_dt;
    const double disc_dt = std::exp(-p.r * dt);
    const double pref = disc_dt * kInvSqrt2Pi * inv_vol_dt;
    const double drift_dt = nu * dt;

    for (int d = -(nx - 1); d <= (nx - 1); ++d) {
        const double diff = static_cast<double>(d) * dx - drift_dt;
        const double z = diff * inv_vol_dt;
        ws.kernel[static_cast<size_t>(d + nx - 1)] = pref * std::exp(-0.5 * z * z);
    }

    const int half_bw = std::min(nx - 1, static_cast<int>(std::ceil(8.5 * vol_sqrt_dt / dx)) + 4);
    const int offset = nx - 1;

    for (int step = 0; step < m - 2; ++step) {
        for (int i = 0; i < nx; ++i) {
            const int j_lo = std::max(0, i - half_bw);
            const int j_hi = std::min(nx - 1, i + half_bw);
            double sum = 0.0;
            for (int j = j_lo; j <= j_hi; ++j) {
                sum += ws.weights[static_cast<size_t>(j)] * ws.v_cur[static_cast<size_t>(j)] *
                       ws.kernel[static_cast<size_t>(j - i + offset)];
            }
            ws.v_next[static_cast<size_t>(i)] = sum;
        }
        std::swap(ws.v_cur, ws.v_next);
    }

    // Final backward step directly to x0 = ln(S0) to avoid interpolation error.
    double price = 0.0;
    for (int j = 0; j < nx; ++j) {
        const double diff = ws.x[static_cast<size_t>(j)] - x0 - drift_dt;
        const double z = diff * inv_vol_dt;
        const double k = pref * std::exp(-0.5 * z * z);
        price += ws.weights[static_cast<size_t>(j)] * ws.v_cur[static_cast<size_t>(j)] * k;
    }
    return price;
}

double discrete_crr_binomial(const BarrierParams& p, int m, int steps_per_interval) {
    const int N = m * steps_per_interval;
    const double dt = p.T / static_cast<double>(N);
    const double u = std::exp(p.sigma * std::sqrt(dt));
    const double d = 1.0 / u;
    const double growth = std::exp(p.r * dt);
    const double q = (growth - d) / (u - d);
    const double disc = std::exp(-p.r * dt);

    std::vector<double> v(static_cast<size_t>(N + 1), 0.0);
    for (int j = 0; j <= N; ++j) {
        const double S = p.S0 * std::pow(u, 2 * j - N);
        const bool alive = (p.type == ContractType::UOC) ? (S < p.H) : (S > p.H);
        v[static_cast<size_t>(j)] = alive ? std::max(S - p.K, 0.0) : 0.0;
    }

    for (int step = N - 1; step >= 0; --step) {
        const bool is_monitor = (step > 0) && (step % steps_per_interval == 0);
        for (int j = 0; j <= step; ++j) {
            double val = disc * (q * v[static_cast<size_t>(j + 1)] +
                                 (1.0 - q) * v[static_cast<size_t>(j)]);
            if (is_monitor) {
                const double S = p.S0 * std::pow(u, 2 * j - step);
                const bool alive = (p.type == ContractType::UOC) ? (S < p.H) : (S > p.H);
                if (!alive) {
                    val = 0.0;
                }
            }
            v[static_cast<size_t>(j)] = val;
        }
    }
    return v[0];
}

double discrete_mc_single_rep(const BarrierParams& p,
                              int m,
                              int M_pairs,
                              uint64_t rep_seed,
                              double beta_cv,
                              double c_bs) {
    Xoshiro256PP rng(rep_seed);
    const double dt = p.T / static_cast<double>(m);
    const double drift = (p.r - 0.5 * p.sigma * p.sigma) * dt;
    const double vol = p.sigma * std::sqrt(dt);
    const double disc = std::exp(-p.r * p.T);
    const double x0 = std::log(p.S0);
    const double ln_H = std::log(p.H);
    const bool is_uoc = (p.type == ContractType::UOC);

    double sum = 0.0;
    for (int pair = 0; pair < M_pairs; ++pair) {
        double xp = x0;
        double xn = x0;
        bool alive_p = true;
        bool alive_n = true;
        for (int step = 0; step < m; ++step) {
            const double z = rng.next_normal();
            xp += drift + vol * z;
            xn += drift - vol * z;
            if (is_uoc) {
                if (xp >= ln_H) alive_p = false;
                if (xn >= ln_H) alive_n = false;
            } else {
                if (xp <= ln_H) alive_p = false;
                if (xn <= ln_H) alive_n = false;
            }
        }
        const double sp = std::exp(xp);
        const double sn = std::exp(xn);
        const double van_p = disc * std::max(sp - p.K, 0.0);
        const double van_n = disc * std::max(sn - p.K, 0.0);
        const double pay_p = alive_p ? van_p : 0.0;
        const double pay_n = alive_n ? van_n : 0.0;

        const double est_p = pay_p - beta_cv * (van_p - c_bs);
        const double est_n = pay_n - beta_cv * (van_n - c_bs);
        sum += 0.5 * (est_p + est_n);
    }
    return sum / static_cast<double>(M_pairs);
}

MCResult discrete_mc_replicated(const BarrierParams& p,
                                int m,
                                int R,
                                int M_pairs,
                                uint64_t base_seed,
                                uint64_t cell_id,
                                double beta_cv) {
    MCResult res;
    res.rep_means.resize(static_cast<size_t>(R));
    const double c_bs = bs_call(p.S0, p.K, p.r, p.sigma, p.T);

    double sum = 0.0;
    for (int r = 0; r < R; ++r) {
        const uint64_t s = derive_seed(base_seed, cell_id, static_cast<uint64_t>(r));
        const double val = discrete_mc_single_rep(p, m, M_pairs, s, beta_cv, c_bs);
        res.rep_means[static_cast<size_t>(r)] = val;
        sum += val;
    }
    res.mean = sum / static_cast<double>(R);

    double sq = 0.0;
    for (int r = 0; r < R; ++r) {
        const double d = res.rep_means[static_cast<size_t>(r)] - res.mean;
        sq += d * d;
    }
    const double var = (R > 1) ? (sq / static_cast<double>(R - 1)) : 0.0;
    res.std_dev = std::sqrt(var);
    res.se = res.std_dev / std::sqrt(static_cast<double>(R));
    return res;
}

}  // namespace eunomia
