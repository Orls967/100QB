#include "mc.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cmath>

namespace chronos {

static std::uint64_t derive_rep_seed(std::uint64_t base_seed, int group_tag, int m, const OptionParams& p, int rep) {
    // Common Random Numbers across methods (discrete vs bridge) for same contract/m/params/rep
    std::uint64_t h = base_seed;
    h ^= static_cast<std::uint64_t>(group_tag + 1) * 0x9e3779b97f4a7c15ULL;
    h ^= static_cast<std::uint64_t>(m) * 0xbf58476d1ce4e5b9ULL;
    h ^= static_cast<std::uint64_t>(std::llround(p.K * 100.0)) * 0x94d049bb133111ebULL;
    h ^= static_cast<std::uint64_t>(std::llround(p.sigma * 10000.0)) * 0x517cc1b727220a95ULL;
    h ^= static_cast<std::uint64_t>(std::llround(p.r * 10000.0)) * 0x2545f4914f6cdd1dULL;
    h ^= static_cast<std::uint64_t>(rep + 1) * 0x9e3779b97f4a7c15ULL;
    SplitMix64 sm(h);
    return sm.next();
}

static void mean_sd_var_se(const std::vector<double>& vals, double& mean, double& sd, double& var, double& se) {
    const double n = static_cast<double>(vals.size());
    double sum = 0.0;
    for (double v : vals) sum += v;
    mean = sum / n;
    double ss = 0.0;
    for (double v : vals) {
        const double d = v - mean;
        ss += d * d;
    }
    var = (vals.size() > 1) ? (ss / (n - 1.0)) : 0.0;
    sd = std::sqrt(var);
    se = sd / std::sqrt(n);
}

CellResult run_cell(const CellSpec& spec, std::uint64_t base_seed) {
    const OptionParams& p = spec.params;
    const double dt = p.T / static_cast<double>(spec.m);
    const double drift_dt = (p.r - 0.5 * p.sigma * p.sigma) * dt;
    const double sig_sqrt_dt = p.sigma * std::sqrt(dt);
    const double two_sig2_dt = 2.0 * p.sigma * p.sigma * dt;
    const double disc = std::exp(-p.r * p.T);
    const double x0 = std::log(p.S0);
    const bool use_bridge = (spec.method == MethodType::Bridge);

    std::vector<double> rep_means(spec.R, 0.0);

    for (int rep = 0; rep < spec.R; ++rep) {
        const std::uint64_t seed_skel = derive_rep_seed(base_seed, static_cast<int>(spec.contract), spec.m, p, rep);
        Xoshiro256PP rng_skel(seed_skel);
        Xoshiro256PP rng_br(seed_skel ^ 0xd1b54a32d192ed03ULL);

        double sum_payoff = 0.0;
        for (int path = 0; path < spec.N; ++path) {
            double x_curr = x0;
            double x_min = x0;
            double x_max = x0;

            for (int step = 0; step < spec.m; ++step) {
                const double z = normal_inv_cdf(rng_skel.next_uniform());
                const double x_next = x_curr + drift_dt + sig_sqrt_dt * z;

                if (use_bridge) {
                    const double dx = x_next - x_curr;
                    const double dx2 = dx * dx;
                    const double u_max = rng_br.next_uniform();
                    const double u_min = rng_br.next_uniform();
                    const double s_max = std::sqrt(dx2 - two_sig2_dt * std::log(u_max));
                    const double s_min = std::sqrt(dx2 - two_sig2_dt * std::log(u_min));
                    const double sub_max = 0.5 * (x_curr + x_next + s_max);
                    const double sub_min = 0.5 * (x_curr + x_next - s_min);
                    if (sub_max > x_max) x_max = sub_max;
                    if (sub_min < x_min) x_min = sub_min;
                } else {
                    if (x_next > x_max) x_max = x_next;
                    if (x_next < x_min) x_min = x_next;
                }
                x_curr = x_next;
            }

            const double ST = std::exp(x_curr);
            double payoff = 0.0;
            switch (spec.contract) {
                case ContractType::FloatCall: {
                    const double mT = std::exp(x_min);
                    payoff = (ST > mT) ? (ST - mT) : 0.0;
                    break;
                }
                case ContractType::FloatPut: {
                    const double MT = std::exp(x_max);
                    payoff = (MT > ST) ? (MT - ST) : 0.0;
                    break;
                }
                case ContractType::FixCall: {
                    const double MT = std::exp(x_max);
                    payoff = (MT > p.K) ? (MT - p.K) : 0.0;
                    break;
                }
                case ContractType::FixPut: {
                    const double mT = std::exp(x_min);
                    payoff = (p.K > mT) ? (p.K - mT) : 0.0;
                    break;
                }
            }
            sum_payoff += disc * payoff;
        }
        rep_means[rep] = sum_payoff / static_cast<double>(spec.N);
    }

    CellResult res;
    res.spec = spec;
    res.anchor_cont = gsg_price(spec.contract, p);
    mean_sd_var_se(rep_means, res.mean, res.sd, res.variance, res.se);
    res.bias = res.mean - res.anchor_cont;
    if (res.se > 0.0) res.z_score = res.bias / res.se;
    if (res.sd > 0.0) res.cohen_d = res.bias / res.sd;
    res.bgk_approx_disc = bgk_approx_discrete_price(spec.contract, p, spec.m);
    if (spec.method == MethodType::Discrete) {
        res.bgk_corrected = bgk_corrected_from_discrete(spec.contract, p, spec.m, res.mean);
    } else {
        res.bgk_corrected = res.mean;
    }
    return res;
}

PlaceboResult run_european_placebo(const OptionParams& p, int m, int N, int R, std::uint64_t seed) {
    const double dt = p.T / static_cast<double>(m);
    const double drift_dt = (p.r - 0.5 * p.sigma * p.sigma) * dt;
    const double sig_sqrt_dt = p.sigma * std::sqrt(dt);
    const double disc = std::exp(-p.r * p.T);
    const double x0 = std::log(p.S0);
    const double bs_anchor = bs_call(p);

    std::vector<double> rep_disc(R, 0.0);
    std::vector<double> rep_br(R, 0.0);
    double max_path_diff = 0.0;

    for (int rep = 0; rep < R; ++rep) {
        const std::uint64_t s = derive_rep_seed(seed, 99, m, p, rep);
        Xoshiro256PP rng_d(s);
        Xoshiro256PP rng_b(s);
        Xoshiro256PP rng_br_aux(s ^ 0xd1b54a32d192ed03ULL);

        double sum_d = 0.0;
        double sum_b = 0.0;
        for (int path = 0; path < N; ++path) {
            double xd = x0;
            double xb = x0;
            for (int step = 0; step < m; ++step) {
                const double zd = normal_inv_cdf(rng_d.next_uniform());
                const double zb = normal_inv_cdf(rng_b.next_uniform());
                xd = xd + drift_dt + sig_sqrt_dt * zd;
                xb = xb + drift_dt + sig_sqrt_dt * zb;
                // Bridge aux draws do not alter European endpoint xb
                (void)rng_br_aux.next_uniform();
                (void)rng_br_aux.next_uniform();
            }
            const double pd = disc * std::max(std::exp(xd) - p.K, 0.0);
            const double pb = disc * std::max(std::exp(xb) - p.K, 0.0);
            const double df = std::abs(pb - pd);
            if (df > max_path_diff) max_path_diff = df;
            sum_d += pd;
            sum_b += pb;
        }
        rep_disc[rep] = sum_d / static_cast<double>(N);
        rep_br[rep] = sum_b / static_cast<double>(N);
    }

    double m_d, sd_d, v_d, se_d;
    double m_b, sd_b, v_b, se_b;
    mean_sd_var_se(rep_disc, m_d, sd_d, v_d, se_d);
    mean_sd_var_se(rep_br, m_b, sd_b, v_b, se_b);

    PlaceboResult pr;
    pr.mean_a = m_d;
    pr.mean_b = m_b;
    pr.diff = m_b - m_d;
    pr.se_diff = se_d;
    pr.anchor = bs_anchor;
    if (se_d > 0.0) pr.z_score = (m_d - bs_anchor) / se_d;
    if (sd_d > 0.0) pr.cohen_d = (m_d - bs_anchor) / sd_d;
    pr.max_abs_path_diff = max_path_diff;
    return pr;
}

PlaceboResult run_reflection_placebo(double T, int m, int N, int R, std::uint64_t seed) {
    const double dt = T / static_cast<double>(m);
    const double sqrt_dt = std::sqrt(dt);
    const double two_dt = 2.0 * dt;

    std::vector<double> rep_diff(R, 0.0);
    std::vector<double> rep_max(R, 0.0);
    std::vector<double> rep_negmin(R, 0.0);

    OptionParams dummy{};
    for (int rep = 0; rep < R; ++rep) {
        const std::uint64_t s = derive_rep_seed(seed, 101, m, dummy, rep);
        Xoshiro256PP rng_skel(s);
        Xoshiro256PP rng_br(s ^ 0x94d049bb133111ebULL);

        double sum_max = 0.0;
        double sum_negmin = 0.0;
        for (int path = 0; path < N; ++path) {
            double w_curr = 0.0;
            double w_max = 0.0;
            double w_min = 0.0;
            for (int step = 0; step < m; ++step) {
                const double z = normal_inv_cdf(rng_skel.next_uniform());
                const double w_next = w_curr + sqrt_dt * z;
                const double dw = w_next - w_curr;
                const double dw2 = dw * dw;
                const double u1 = rng_br.next_uniform();
                const double u2 = rng_br.next_uniform();
                const double smax = 0.5 * (w_curr + w_next + std::sqrt(dw2 - two_dt * std::log(u1)));
                const double smin = 0.5 * (w_curr + w_next - std::sqrt(dw2 - two_dt * std::log(u2)));
                if (smax > w_max) w_max = smax;
                if (smin < w_min) w_min = smin;
                w_curr = w_next;
            }
            sum_max += w_max;
            sum_negmin += -w_min;
        }
        rep_max[rep] = sum_max / static_cast<double>(N);
        rep_negmin[rep] = sum_negmin / static_cast<double>(N);
        rep_diff[rep] = rep_max[rep] - rep_negmin[rep];
    }

    double m_max, sd_max, v_max, se_max;
    double m_min, sd_min, v_min, se_min;
    double m_diff, sd_diff, v_diff, se_diff;
    mean_sd_var_se(rep_max, m_max, sd_max, v_max, se_max);
    mean_sd_var_se(rep_negmin, m_min, sd_min, v_min, se_min);
    mean_sd_var_se(rep_diff, m_diff, sd_diff, v_diff, se_diff);

    PlaceboResult pr;
    pr.mean_a = m_max;
    pr.mean_b = m_min;
    pr.diff = m_diff;
    pr.se_diff = se_diff;
    pr.anchor = 0.0;
    if (se_diff > 0.0) pr.z_score = m_diff / se_diff;
    if (sd_diff > 0.0) pr.cohen_d = m_diff / sd_diff;
    return pr;
}

} // namespace chronos
