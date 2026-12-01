#include "cross_validation.h"

#include <math.h>
#include <string.h>

void sy_analyze_cross_validation(const SyDeepAnalytics *deep,
                                 uint32_t n_rows,
                                 SyCrossValidationReport *out) {
    memset(out, 0, sizeof(*out));
    if (n_rows == 0U) return;

    double tot_res = 0.0;
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        tot_res += deep->policies[p].mean_resilience * (double)deep->policies[p].count;
    }
    out->overall_mean_resilience = tot_res / (double)n_rows;

    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        uint32_t rem = n_rows - deep->policies[p].count;
        double rem_sum = tot_res - deep->policies[p].mean_resilience * (double)deep->policies[p].count;
        out->lopo_mean_resilience[p] = (rem > 0U) ? (rem_sum / (double)rem) : out->overall_mean_resilience;
        double lev = fabs(out->lopo_mean_resilience[p] - out->overall_mean_resilience);
        if (lev > out->max_policy_leverage) out->max_policy_leverage = lev;
    }

    for (uint32_t d = 0; d < SY_NUM_DISRUPTIONS; ++d) {
        uint32_t rem = n_rows - deep->disruptions[d].count;
        double rem_sum = tot_res - deep->disruptions[d].mean_resilience * (double)deep->disruptions[d].count;
        out->lodo_mean_resilience[d] = (rem > 0U) ? (rem_sum / (double)rem) : out->overall_mean_resilience;
        double lev = fabs(out->lodo_mean_resilience[d] - out->overall_mean_resilience);
        if (lev > out->max_disruption_leverage) out->max_disruption_leverage = lev;
    }
}

bool sy_verify_cross_validation_invariants(const SyCrossValidationReport *rep) {
    if (!isfinite(rep->overall_mean_resilience) ||
        !isfinite(rep->max_policy_leverage) ||
        !isfinite(rep->max_disruption_leverage)) {
        return false;
    }
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        if (!isfinite(rep->lopo_mean_resilience[p])) return false;
    }
    for (uint32_t d = 0; d < SY_NUM_DISRUPTIONS; ++d) {
        if (!isfinite(rep->lodo_mean_resilience[d])) return false;
    }
    return true;
}
