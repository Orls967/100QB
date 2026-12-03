#include "audit.h"

#include <string.h>

LmAuditSummary lm_audit_all_scenarios(const LmScenarioResult *res, uint32_t count) {
    LmAuditSummary a;
    memset(&a, 0, sizeof(a));
    a.checked_scenarios = count;
    if (count == 0U) return a;

    double eco_sum[LM_NUM_ECOSYSTEMS] = {0.0};
    double min_dep = res[0].deployed_ratio, max_dep = res[0].deployed_ratio;
    double min_burn = res[0].burn_area_ratio, max_burn = res[0].burn_area_ratio;
    double min_resp = res[0].response_min, max_resp = res[0].response_min;
    double min_fat = res[0].fatigue_loss_rate, max_fat = res[0].fatigue_loss_rate;

    for (uint32_t i = 0U; i < count; ++i) {
        const LmScenarioResult *r = &res[i];
        if (r->observed_pairs != LM_EXPECTED_PAIRS) a.pair_failures++;
        a.missing_total += r->missing_pairs;
        a.self_total += r->self_pairs;
        a.ledger_failures += r->unbalanced_ledgers;
        a.non_finite_total += r->non_finite;
        a.oob_total += r->oob;

        if (r->deployed_ratio < min_dep) min_dep = r->deployed_ratio;
        if (r->deployed_ratio > max_dep) max_dep = r->deployed_ratio;
        if (r->burn_area_ratio < min_burn) min_burn = r->burn_area_ratio;
        if (r->burn_area_ratio > max_burn) max_burn = r->burn_area_ratio;
        if (r->response_min < min_resp) min_resp = r->response_min;
        if (r->response_min > max_resp) max_resp = r->response_min;
        if (r->fatigue_loss_rate < min_fat) min_fat = r->fatigue_loss_rate;
        if (r->fatigue_loss_rate > max_fat) max_fat = r->fatigue_loss_rate;

        for (uint8_t e = 0; e < LM_NUM_ECOSYSTEMS; ++e) {
            eco_sum[e] += (double)r->eco_deployed_bp[e] / 10000.0;
        }
    }
    if (max_dep - min_dep <= 1e-12) a.constant_columns++;
    if (max_burn - min_burn <= 1e-12) a.constant_columns++;
    if (max_resp - min_resp <= 1e-12) a.constant_columns++;
    if (max_fat - min_fat <= 1e-12) a.constant_columns++;

    for (uint8_t e = 0; e < LM_NUM_ECOSYSTEMS; ++e) {
        a.eco_mean_deployed[e] = eco_sum[e] / (double)count;
    }
    return a;
}
