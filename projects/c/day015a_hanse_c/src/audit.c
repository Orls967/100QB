#include "audit.h"

#include <string.h>

HsAuditSummary hs_audit_all_scenarios(const HsScenarioResult *res, uint32_t count) {
    HsAuditSummary a;
    memset(&a, 0, sizeof(a));
    a.checked_scenarios = count;
    if (count == 0U) return a;

    double eco_sum[HS_NUM_ECOSYSTEMS] = {0.0};
    double min_used = res[0].used_ratio, max_used = res[0].used_ratio;
    double min_wait = res[0].wait_mean, max_wait = res[0].wait_mean;
    double min_bunch = res[0].bunch_ratio, max_bunch = res[0].bunch_ratio;
    double min_dem = res[0].demurrage_cost, max_dem = res[0].demurrage_cost;

    for (uint32_t i = 0U; i < count; ++i) {
        const HsScenarioResult *r = &res[i];
        if (r->observed_pairs != HS_EXPECTED_PAIRS) a.pair_failures++;
        a.missing_total += r->missing_pairs;
        a.self_total += r->self_pairs;
        a.ledger_failures += r->unbalanced_ledgers;
        a.non_finite_total += r->non_finite;
        a.oob_total += r->oob;

        if (r->used_ratio < min_used) min_used = r->used_ratio;
        if (r->used_ratio > max_used) max_used = r->used_ratio;
        if (r->wait_mean < min_wait) min_wait = r->wait_mean;
        if (r->wait_mean > max_wait) max_wait = r->wait_mean;
        if (r->bunch_ratio < min_bunch) min_bunch = r->bunch_ratio;
        if (r->bunch_ratio > max_bunch) max_bunch = r->bunch_ratio;
        if (r->demurrage_cost < min_dem) min_dem = r->demurrage_cost;
        if (r->demurrage_cost > max_dem) max_dem = r->demurrage_cost;

        for (uint8_t e = 0; e < HS_NUM_ECOSYSTEMS; ++e) {
            eco_sum[e] += (double)r->eco_used_bp[e] / 10000.0;
        }
    }
    if (max_used - min_used <= 1e-12) a.constant_columns++;
    if (max_wait - min_wait <= 1e-12) a.constant_columns++;
    if (max_bunch - min_bunch <= 1e-12) a.constant_columns++;
    if (max_dem - min_dem <= 1e-12) a.constant_columns++;

    for (uint8_t e = 0; e < HS_NUM_ECOSYSTEMS; ++e) {
        a.eco_mean_used[e] = eco_sum[e] / (double)count;
    }
    return a;
}
