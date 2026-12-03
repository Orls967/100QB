#include "audit.h"

#include <string.h>

BcAuditSummary bc_audit_all_scenarios(const BcScenarioResult *res, uint32_t count) {
    BcAuditSummary a;
    memset(&a, 0, sizeof(a));
    a.checked_scenarios = count;
    if (count == 0U) return a;

    double eco_sum[BC_NUM_ECOSYSTEMS] = {0.0};
    double min_srv = res[0].served_ratio, max_srv = res[0].served_ratio;
    double min_gap = res[0].nectar_gap_mean, max_gap = res[0].nectar_gap_mean;
    double min_mort = res[0].mortality_rate, max_mort = res[0].mortality_rate;
    double min_dens = res[0].excess_density_ratio, max_dens = res[0].excess_density_ratio;

    for (uint32_t i = 0U; i < count; ++i) {
        const BcScenarioResult *r = &res[i];
        if (r->observed_pairs != BC_EXPECTED_PAIRS) a.pair_failures++;
        a.missing_total += r->missing_pairs;
        a.self_total += r->self_pairs;
        a.ledger_failures += r->unbalanced_ledgers;
        a.non_finite_total += r->non_finite;
        a.oob_total += r->oob;

        if (r->served_ratio < min_srv) min_srv = r->served_ratio;
        if (r->served_ratio > max_srv) max_srv = r->served_ratio;
        if (r->nectar_gap_mean < min_gap) min_gap = r->nectar_gap_mean;
        if (r->nectar_gap_mean > max_gap) max_gap = r->nectar_gap_mean;
        if (r->mortality_rate < min_mort) min_mort = r->mortality_rate;
        if (r->mortality_rate > max_mort) max_mort = r->mortality_rate;
        if (r->excess_density_ratio < min_dens) min_dens = r->excess_density_ratio;
        if (r->excess_density_ratio > max_dens) max_dens = r->excess_density_ratio;

        for (uint8_t e = 0; e < BC_NUM_ECOSYSTEMS; ++e) {
            eco_sum[e] += (double)r->eco_served_bp[e] / 10000.0;
        }
    }
    if (max_srv - min_srv <= 1e-12) a.constant_columns++;
    if (max_gap - min_gap <= 1e-12) a.constant_columns++;
    if (max_mort - min_mort <= 1e-12) a.constant_columns++;
    if (max_dens - min_dens <= 1e-12) a.constant_columns++;

    for (uint8_t e = 0; e < BC_NUM_ECOSYSTEMS; ++e) {
        a.eco_mean_served[e] = eco_sum[e] / (double)count;
    }
    return a;
}
