#ifndef CHRONOS_LOOKBACK_HPP
#define CHRONOS_LOOKBACK_HPP

#include <string>

namespace chronos {

enum class ContractType {
    FloatCall = 0,
    FloatPut  = 1,
    FixCall   = 2,
    FixPut    = 3
};

inline const char* contract_name(ContractType ct) {
    switch (ct) {
        case ContractType::FloatCall: return "float_call";
        case ContractType::FloatPut:  return "float_put";
        case ContractType::FixCall:   return "fix_call";
        case ContractType::FixPut:    return "fix_put";
    }
    return "unknown";
}

struct OptionParams {
    double S0 = 100.0;
    double K  = 100.0;
    double r  = 0.05;
    double sigma = 0.20;
    double T  = 1.0;
};

double bs_call(const OptionParams& p);
double bs_put(const OptionParams& p);

// Goldman-Sosin-Gatto (1979) / Conze-Viswanathan (1991) continuous lookback formulas,
// including exact r -> 0 limit without division by zero.
double gsg_price(ContractType ct, const OptionParams& p);

// Independent 2D Gauss-Legendre quadrature over Levy reflection joint density (W_T, M_W).
double quadrature_price(ContractType ct, const OptionParams& p, int n_quad = 80);

// Broadie-Glasserman-Kou constant beta1 = -zeta(1/2) / sqrt(2*pi),
// computed via Euler-accelerated Dirichlet eta(1/2) series.
double bgk_beta1();

// BGK continuity-corrected discrete price approximation for m monitoring points.
double bgk_approx_discrete_price(ContractType ct, const OptionParams& p, int m);

// BGK-corrected estimator from observed discrete MC price: V_disc + (V_cont - V_bgk_disc).
double bgk_corrected_from_discrete(ContractType ct, const OptionParams& p, int m, double discrete_mc);

} // namespace chronos

#endif
