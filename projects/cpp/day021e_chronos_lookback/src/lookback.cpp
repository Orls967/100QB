#include "lookback.hpp"
#include "rng.hpp"

#include <array>
#include <cmath>
#include <vector>

namespace chronos {

double bs_call(const OptionParams& p) {
    const double sqrtT = std::sqrt(p.T);
    const double d1 = (std::log(p.S0 / p.K) + (p.r + 0.5 * p.sigma * p.sigma) * p.T) / (p.sigma * sqrtT);
    const double d2 = d1 - p.sigma * sqrtT;
    return p.S0 * normal_cdf(d1) - p.K * std::exp(-p.r * p.T) * normal_cdf(d2);
}

double bs_put(const OptionParams& p) {
    const double sqrtT = std::sqrt(p.T);
    const double d1 = (std::log(p.S0 / p.K) + (p.r + 0.5 * p.sigma * p.sigma) * p.T) / (p.sigma * sqrtT);
    const double d2 = d1 - p.sigma * sqrtT;
    return p.K * std::exp(-p.r * p.T) * normal_cdf(-d2) - p.S0 * normal_cdf(-d1);
}

double gsg_price(ContractType ct, const OptionParams& p) {
    const double sig = p.sigma;
    const double sig2 = sig * sig;
    const double sqrtT = std::sqrt(p.T);
    const double sigSqrtT = sig * sqrtT;
    const double disc = std::exp(-p.r * p.T);
    const bool r_zero = std::abs(p.r) < 1e-12;

    switch (ct) {
        case ContractType::FloatCall: {
            if (r_zero) {
                const double d0 = 0.5 * sigSqrtT;
                return p.S0 * (normal_cdf(d0) - normal_cdf(-d0)
                             - 0.5 * sig2 * p.T * normal_cdf(-d0)
                             + sigSqrtT * normal_pdf(d0));
            }
            const double a1 = (p.r + 0.5 * sig2) * p.T / sigSqrtT;
            const double a2 = a1 - sigSqrtT;
            const double factor = sig2 / (2.0 * p.r);
            return p.S0 * normal_cdf(a1)
                 - p.S0 * disc * normal_cdf(a2)
                 - factor * p.S0 * (normal_cdf(-a1) - disc * normal_cdf(a2));
        }
        case ContractType::FloatPut: {
            if (r_zero) {
                const double d0 = 0.5 * sigSqrtT;
                return p.S0 * (normal_cdf(d0) - normal_cdf(-d0)
                             + 0.5 * sig2 * p.T * normal_cdf(d0)
                             + sigSqrtT * normal_pdf(d0));
            }
            const double b1 = (p.r + 0.5 * sig2) * p.T / sigSqrtT;
            const double b2 = b1 - sigSqrtT;
            const double factor = sig2 / (2.0 * p.r);
            return p.S0 * disc * normal_cdf(-b2)
                 - p.S0 * normal_cdf(-b1)
                 + factor * p.S0 * (normal_cdf(b1) - disc * normal_cdf(-b2));
        }
        case ContractType::FixCall: {
            if (p.K < p.S0) {
                OptionParams at_spot = p;
                at_spot.K = p.S0;
                return disc * (p.S0 - p.K) + gsg_price(ContractType::FixCall, at_spot);
            }
            if (r_zero) {
                const double logSK = std::log(p.S0 / p.K);
                const double d0 = (logSK + 0.5 * sig2 * p.T) / sigSqrtT;
                const double d0m = d0 - sigSqrtT;
                return p.S0 * normal_cdf(d0) - p.K * normal_cdf(d0m)
                     + p.S0 * ((0.5 * sig2 * p.T + logSK) * normal_cdf(d0) + sigSqrtT * normal_pdf(d0));
            }
            const double d1 = (std::log(p.S0 / p.K) + (p.r + 0.5 * sig2) * p.T) / sigSqrtT;
            const double d2 = d1 - sigSqrtT;
            const double factor = sig2 / (2.0 * p.r);
            const double power_term = std::pow(p.S0 / p.K, -2.0 * p.r / sig2);
            const double d3 = d1 - 2.0 * p.r * sqrtT / sig;
            return p.S0 * normal_cdf(d1) - p.K * disc * normal_cdf(d2)
                 + factor * p.S0 * (normal_cdf(d1) - disc * power_term * normal_cdf(d3));
        }
        case ContractType::FixPut: {
            if (p.K > p.S0) {
                OptionParams at_spot = p;
                at_spot.K = p.S0;
                return disc * (p.K - p.S0) + gsg_price(ContractType::FixPut, at_spot);
            }
            if (r_zero) {
                const double logSK = std::log(p.S0 / p.K);
                const double d0 = (logSK + 0.5 * sig2 * p.T) / sigSqrtT;
                const double d0m = d0 - sigSqrtT;
                return p.K * normal_cdf(-d0m) - p.S0 * normal_cdf(-d0)
                     + p.S0 * (-(0.5 * sig2 * p.T + logSK) * normal_cdf(-d0) + sigSqrtT * normal_pdf(d0));
            }
            const double d1 = (std::log(p.S0 / p.K) + (p.r + 0.5 * sig2) * p.T) / sigSqrtT;
            const double d2 = d1 - sigSqrtT;
            const double factor = sig2 / (2.0 * p.r);
            const double power_term = std::pow(p.S0 / p.K, -2.0 * p.r / sig2);
            const double d3 = -d1 + 2.0 * p.r * sqrtT / sig;
            return p.K * disc * normal_cdf(-d2) - p.S0 * normal_cdf(-d1)
                 + factor * p.S0 * (-normal_cdf(-d1) + disc * power_term * normal_cdf(d3));
        }
    }
    return 0.0;
}

static void gauss_legendre(int n, std::vector<double>& nodes, std::vector<double>& weights) {
    constexpr double kPi = 3.1415926535897932384626433832795;
    nodes.assign(n, 0.0);
    weights.assign(n, 0.0);
    const int m = (n + 1) / 2;
    for (int i = 0; i < m; ++i) {
        double z = std::cos(kPi * (i + 0.75) / (n + 0.5));
        double pp = 0.0;
        for (int iter = 0; iter < 50; ++iter) {
            double p1 = 1.0;
            double p2 = 0.0;
            for (int j = 1; j <= n; ++j) {
                double p3 = p2;
                p2 = p1;
                p1 = ((2.0 * j - 1.0) * z * p2 - (j - 1.0) * p3) / j;
            }
            pp = n * (z * p1 - p2) / (z * z - 1.0);
            double z1 = z;
            z = z1 - p1 / pp;
            if (std::abs(z - z1) < 1e-15) break;
        }
        nodes[i] = -z;
        nodes[n - 1 - i] = z;
        double w = 2.0 / ((1.0 - z * z) * pp * pp);
        weights[i] = w;
        weights[n - 1 - i] = w;
    }
}

double quadrature_price(ContractType ct, const OptionParams& p, int n_quad) {
    constexpr double kInvSqrt2Pi = 0.39894228040143267793994605993438;
    std::vector<double> nodes, weights;
    gauss_legendre(n_quad, nodes, weights);

    const double sqrtT = std::sqrt(p.T);
    const double T32 = p.T * sqrtT;
    const double theta = (p.r - 0.5 * p.sigma * p.sigma) / p.sigma;
    const double girsanov_const = -0.5 * theta * theta * p.T;
    const double disc = std::exp(-p.r * p.T);

    // Truncation bound in standard BM units: 9 standard deviations
    // For fixed-strike OTM (FixCall K>S0, FixPut K<S0), start outer integral at m_kink
    // so Gauss-Legendre does not integrate across the payoff kink.
    double m_min = 0.0;
    if (ct == ContractType::FixCall && p.K > p.S0) {
        m_min = std::log(p.K / p.S0) / p.sigma;
    } else if (ct == ContractType::FixPut && p.K < p.S0) {
        m_min = std::log(p.S0 / p.K) / p.sigma;
    }
    const double m_max = 9.0 * sqrtT;
    const double m_span = m_max - m_min;
    const double w_min = -9.0 * sqrtT;
    const bool is_min_type = (ct == ContractType::FloatCall || ct == ContractType::FixPut);

    double sum = 0.0;
    for (int i = 0; i < n_quad; ++i) {
        const double m = m_min + 0.5 * m_span * (1.0 + nodes[i]);
        const double wm = 0.5 * m_span * weights[i];
        const double w_span = m - w_min;

        for (int j = 0; j < n_quad; ++j) {
            const double w = w_min + 0.5 * w_span * (1.0 + nodes[j]);
            const double ww = 0.5 * w_span * weights[j];

            const double u = 2.0 * m - w;
            const double dens = 2.0 * u * kInvSqrt2Pi / T32 * std::exp(-(u * u) / (2.0 * p.T));

            double payoff = 0.0;
            double girs = 0.0;
            if (!is_min_type) {
                // W_T = w, sup W_t = m
                girs = std::exp(theta * w + girsanov_const);
                const double ST = p.S0 * std::exp(p.sigma * w);
                const double MT = p.S0 * std::exp(p.sigma * m);
                if (ct == ContractType::FloatPut) {
                    payoff = (MT > ST) ? (MT - ST) : 0.0;
                } else {
                    payoff = (MT > p.K) ? (MT - p.K) : 0.0;
                }
            } else {
                // -W_T = w => W_T = -w; inf W_t = -m
                girs = std::exp(-theta * w + girsanov_const);
                const double ST = p.S0 * std::exp(-p.sigma * w);
                const double mT = p.S0 * std::exp(-p.sigma * m);
                if (ct == ContractType::FloatCall) {
                    payoff = (ST > mT) ? (ST - mT) : 0.0;
                } else {
                    payoff = (p.K > mT) ? (p.K - mT) : 0.0;
                }
            }
            sum += wm * ww * dens * girs * payoff;
        }
    }
    return disc * sum;
}

double bgk_beta1() {
    // Euler-accelerated Dirichlet eta(1/2) = sum_{n=1}^inf (-1)^(n-1) / sqrt(n)
    // Using van Wijngaarden / Euler transformation with 50 terms.
    constexpr int N = 50;
    std::array<double, N> diff{};
    for (int k = 0; k < N; ++k) {
        diff[k] = 1.0 / std::sqrt(static_cast<double>(k + 1));
    }
    double eta = 0.0;
    double pow2 = 0.5;
    for (int k = 0; k < N; ++k) {
        eta += pow2 * diff[0];
        pow2 *= 0.5;
        for (int j = 0; j < N - 1 - k; ++j) {
            diff[j] = diff[j] - diff[j + 1];
        }
    }
    // zeta(1/2) = eta(1/2) / (1 - 2^(1 - 1/2)) = eta(1/2) / (1 - sqrt(2))
    constexpr double kSqrt2 = 1.4142135623730950488016887242097;
    constexpr double kSqrt2Pi = 2.5066282746310005024157652848110;
    const double zeta_half = eta / (1.0 - kSqrt2);
    return -zeta_half / kSqrt2Pi;
}

double bgk_approx_discrete_price(ContractType ct, const OptionParams& p, int m) {
    const double dt = p.T / static_cast<double>(m);
    const double shift = bgk_beta1() * p.sigma * std::sqrt(dt);
    switch (ct) {
        case ContractType::FixCall: {
            OptionParams q = p;
            q.K = p.K * std::exp(shift);
            return std::exp(-shift) * gsg_price(ContractType::FixCall, q);
        }
        case ContractType::FixPut: {
            OptionParams q = p;
            q.K = p.K * std::exp(-shift);
            return std::exp(shift) * gsg_price(ContractType::FixPut, q);
        }
        case ContractType::FloatCall: {
            // Broadie-Glasserman-Kou (1999) Theorem 2 for floating-strike call:
            // E[e^(-rT)(S_T - m_m)] = e^(+shift) * C_float(S0) - (e^(+shift) - 1) * S0
            // Wait: more accurately, C_float_disc(S0) ~ e^(-shift) * C_float_cont(S0 * e^(shift))? No,
            // by BGK (1999) eq (11): C_float_disc(S0) = e^(shift)*C_float_cont(S0) - (e^(shift)-1)*S0? No:
            // E[e^(-rT) m_m] ~ e^(shift) * E[e^(-rT) m_inf], and C_float = S0 - E[e^(-rT) m]:
            // Wait: near S0, m_m <= S0, so BGK (1999) gives:
            // C_float_disc(S0) ~ e^(-shift) * C_float_cont(S0 * e^(shift))? That equals C_float_cont(S0)!
            // Actually, in BGK (1999) Theorem 2:
            // C_float_disc(S0) = e^(+shift) * C_float_cont(S0) - (e^(+shift) - 1) * S0 gives
            // S0 - e^(shift)*(S0 - C_float_cont(S0))! Wait: let's check sign:
            // C_float_cont(S0) < S0, so S0 - C_float_cont(S0) > 0, and multiplying by e^(shift) > 1
            // REDUCES the call price! Let's check:
            // S0 - e^(shift)*(S0 - C_float_cont) = e^(shift)*C_float_cont - (e^(shift)-1)*S0.
            // Wait: what about FloatPut: E[e^(-rT)(M_inf - S_T)] = E[e^(-rT)M_inf] - S0,
            // and M_m ~ e^(-shift)*M_inf => P_float_disc ~ e^(-shift)*E[e^(-rT)M_inf] - S0
            // = e^(-shift)*(P_float_cont + S0) - S0 = e^(-shift)*P_float_cont - (1 - e^(-shift))*S0!
            // Both are exact consequences of M_m ~ M_inf * e^(-shift) and m_m ~ m_inf * e^(+shift)!
            const double c_cont = gsg_price(ContractType::FloatCall, p);
            const double e_pos = std::exp(shift);
            return e_pos * c_cont - (e_pos - 1.0) * p.S0;
        }
        case ContractType::FloatPut: {
            const double p_cont = gsg_price(ContractType::FloatPut, p);
            const double e_neg = std::exp(-shift);
            return e_neg * p_cont - (1.0 - e_neg) * p.S0;
        }
    }
    return 0.0;
}

double bgk_corrected_from_discrete(ContractType ct, const OptionParams& p, int m, double discrete_mc) {
    const double v_cont = gsg_price(ct, p);
    const double v_bgk_disc = bgk_approx_discrete_price(ct, p, m);
    return discrete_mc + (v_cont - v_bgk_disc);
}

} // namespace chronos
