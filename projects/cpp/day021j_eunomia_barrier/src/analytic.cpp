#include "analytic.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>

namespace eunomia {

namespace {
constexpr double kPi = 3.14159265358979323846;

double d1_term(double S, double X, double r, double sigma, double T) {
    const double vol_sqrt_t = sigma * std::sqrt(T);
    return (std::log(S / X) + (r + 0.5 * sigma * sigma) * T) / vol_sqrt_t;
}
}  // namespace

std::string contract_name(ContractType t, double H) {
    std::ostringstream oss;
    if (t == ContractType::DOC) {
        oss << "DOC_H" << static_cast<int>(std::llround(H));
    } else if (t == ContractType::UOC) {
        oss << "UOC_H" << static_cast<int>(std::llround(H));
    } else {
        oss << "PLB_FAR_H" << static_cast<int>(std::llround(H));
    }
    return oss.str();
}

double bs_call(double S, double K, double r, double sigma, double T) {
    if (T <= 0.0) {
        return std::max(S - K, 0.0);
    }
    if (S <= 0.0) {
        return 0.0;
    }
    if (K <= 0.0) {
        return S;
    }
    const double d1 = d1_term(S, K, r, sigma, T);
    const double d2 = d1 - sigma * std::sqrt(T);
    return S * norm_cdf(d1) - K * std::exp(-r * T) * norm_cdf(d2);
}

double doc_continuous(double S0, double K, double r, double sigma, double T, double H) {
    if (S0 <= H) {
        return 0.0;
    }
    if (H <= 0.0) {
        return bs_call(S0, K, r, sigma, T);
    }
    // Assumes H <= K (all DOC and PLB_FAR contracts in Eunomia satisfy H <= K = 100).
    const double lambda = (r + 0.5 * sigma * sigma) / (sigma * sigma);
    const double ratio = H / S0;
    const double reflect = std::pow(ratio, 2.0 * lambda - 2.0);
    const double c_main = bs_call(S0, K, r, sigma, T);
    const double c_ref = bs_call((H * H) / S0, K, r, sigma, T);
    return std::max(0.0, c_main - reflect * c_ref);
}

double uoc_continuous(double S0, double K, double r, double sigma, double T, double H) {
    if (S0 >= H) {
        return 0.0;
    }
    if (H <= K) {
        return 0.0;
    }
    if (H > 1.0e12) {
        return bs_call(S0, K, r, sigma, T);
    }
    const double disc = std::exp(-r * T);
    const double lambda = (r + 0.5 * sigma * sigma) / (sigma * sigma);
    const double reflect = std::pow(H / S0, 2.0 * lambda - 2.0);
    const double S_ref = (H * H) / S0;

    const double d1_SK = d1_term(S0, K, r, sigma, T);
    const double d2_SK = d1_SK - sigma * std::sqrt(T);
    const double d1_SH = d1_term(S0, H, r, sigma, T);
    const double d2_SH = d1_SH - sigma * std::sqrt(T);

    const double d1_RK = d1_term(S_ref, K, r, sigma, T);
    const double d2_RK = d1_RK - sigma * std::sqrt(T);
    const double d1_RH = d1_term(S_ref, H, r, sigma, T);
    const double d2_RH = d1_RH - sigma * std::sqrt(T);

    const double term1 = S0 * (norm_cdf(d1_SK) - norm_cdf(d1_SH)) -
                         K * disc * (norm_cdf(d2_SK) - norm_cdf(d2_SH));
    const double term2 = reflect * (S_ref * (norm_cdf(d1_RK) - norm_cdf(d1_RH)) -
                                    K * disc * (norm_cdf(d2_RK) - norm_cdf(d2_RH)));
    return std::max(0.0, term1 - term2);
}

double barrier_continuous(const BarrierParams& p) {
    if (p.type == ContractType::UOC) {
        return uoc_continuous(p.S0, p.K, p.r, p.sigma, p.T, p.H);
    }
    return doc_continuous(p.S0, p.K, p.r, p.sigma, p.T, p.H);
}

double compute_bgk_beta() {
    // Euler transform for alternating Dirichlet eta(1/2) = sum_{n=0}^\infty (-1)^n (n+1)^(-1/2).
    constexpr int kN = 55;
    std::vector<double> diff(kN);
    for (int j = 0; j < kN; ++j) {
        diff[j] = 1.0 / std::sqrt(static_cast<double>(j + 1));
    }
    double eta = 0.0;
    double half_pow = 0.5;
    for (int k = 0; k < kN; ++k) {
        eta += half_pow * diff[0];
        for (int j = 0; j < kN - k - 1; ++j) {
            diff[j] = diff[j] - diff[j + 1];
        }
        half_pow *= 0.5;
    }
    const double zeta_half = eta / (1.0 - std::sqrt(2.0));
    return -zeta_half / std::sqrt(2.0 * kPi);
}

double bgk_shifted_barrier(const BarrierParams& p, int m, double beta, int sign_override) {
    const double dt = p.T / static_cast<double>(m);
    const double step = beta * p.sigma * std::sqrt(dt);
    int sign = (p.type == ContractType::UOC) ? +1 : -1;
    if (sign_override != 0) {
        sign = (sign_override > 0) ? +1 : -1;
    }
    return p.H * std::exp(static_cast<double>(sign) * step);
}

double barrier_bgk(const BarrierParams& p, int m, double beta, int sign_override) {
    BarrierParams shifted = p;
    shifted.H = bgk_shifted_barrier(p, m, beta, sign_override);
    return barrier_continuous(shifted);
}

}  // namespace eunomia
