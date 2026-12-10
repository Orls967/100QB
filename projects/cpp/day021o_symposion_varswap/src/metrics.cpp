#include "metrics.hpp"
#include <cmath>

namespace symposion {

double ols_slope(const std::vector<double>& x, const std::vector<double>& y) {
    const size_t n = x.size();
    if (n < 2 || n != y.size()) return 0.0;
    double sx = 0.0, sy = 0.0;
    for (size_t i = 0; i < n; ++i) {
        sx += x[i];
        sy += y[i];
    }
    const double mx = sx / static_cast<double>(n);
    const double my = sy / static_cast<double>(n);
    double num = 0.0, den = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double dx = x[i] - mx;
        num += dx * (y[i] - my);
        den += dx * dx;
    }
    return (den > 0.0) ? (num / den) : 0.0;
}

std::string evaluate_criterion(
    bool pass_cond,
    bool partial_cond,
    bool is_stochastic,
    double se,
    double se_floor,
    double t_stat,
    double cohen_d,
    const std::string& criterion_id,
    std::vector<VacuousFlag>& vacuous_flags
) {
    if (is_stochastic) {
        if (!std::isfinite(se) || se < se_floor) {
            vacuous_flags.push_back({criterion_id, "se_below_floor"});
            return "hampa";
        }
        if (!std::isfinite(t_stat) || std::abs(t_stat) > 1000.0) {
            vacuous_flags.push_back({criterion_id, "t_stat_extreme"});
            return "hampa";
        }
        if (!std::isfinite(cohen_d) || std::abs(cohen_d) > 50.0) {
            vacuous_flags.push_back({criterion_id, "cohen_d_extreme"});
            return "hampa";
        }
    }
    if (pass_cond) return "tercapai";
    if (partial_cond) return "sebagian";
    return "belum tercapai";
}

} // namespace symposion
