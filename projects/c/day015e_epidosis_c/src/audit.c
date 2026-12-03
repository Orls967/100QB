#include "audit.h"
#include <math.h>
#include <string.h>

void ep_audit_scenarios(const EpScenarioResult *res, uint32_t count,
                        EpGlobalAudit *out) {
    memset(out, 0, sizeof(*out));
    if (count == 0U) return;

    double mins[12], maxs[12];
    for (int c = 0; c < 12; ++c) {
        mins[c] = 1e30;
        maxs[c] = -1e30;
    }

    double eco_sum[EP_NUM_ECOSYSTEMS] = {0};
    double dis_ful_sum[EP_NUM_DISTURBANCES] = {0};
    double dis_lost_sum[EP_NUM_DISTURBANCES] = {0};
    uint32_t dis_cnt[EP_NUM_DISTURBANCES] = {0};

    for (uint32_t i = 0U; i < count; ++i) {
        const EpScenarioResult *r = &res[i];
        out->checked_scenarios++;
        if (r->observed_pairs != EP_EXPECTED_PAIRS || r->missing_pairs != 0U || r->self_pairs != 0U) {
            out->pair_failures++;
        }
        out->missing_total += r->missing_pairs;
        out->self_total += r->self_pairs;
        out->ledger_failures += r->unbalanced_ledgers;
        out->non_finite_total += r->non_finite;
        out->oob_total += r->oob;

        double cols[12] = {
            (double)r->scenario_id, (double)r->dis, (double)r->dec,
            (double)r->dem, (double)r->cap, (double)r->rule,
            (double)r->pol, r->exchange_fulfillment_ratio, r->viable_end_ratio,
            r->dispatched_fail_ratio, r->transit_loss_rate, r->duplicate_coverage_idx
        };
        for (int c = 0; c < 12; ++c) {
            if (cols[c] < mins[c]) mins[c] = cols[c];
            if (cols[c] > maxs[c]) maxs[c] = cols[c];
        }
        for (uint8_t e = 0U; e < EP_NUM_ECOSYSTEMS; ++e) {
            eco_sum[e] += (double)r->eco_fulfill_bp[e] / 10000.0;
        }
        if (r->pol < EP_NUM_POLICIES) {
            EpPolicyAuditSummary *ps = &out->pol_summary[r->pol];
            ps->scenario_count++;
            ps->total_offered += r->offered;
            ps->total_transferred_out += r->transferred_out;
            ps->total_transferred_in += r->transferred_in;
            ps->total_retained += r->retained;
            ps->total_rejected += r->rejected;
            ps->total_lost += r->lost;
            ps->total_quarantined += r->quarantined;
            ps->mean_fulfill_ratio += r->exchange_fulfillment_ratio;
            ps->mean_viable_end += r->viable_end_ratio;
            ps->mean_dispatched_fail += r->dispatched_fail_ratio;
            ps->mean_transit_loss += r->transit_loss_rate;
        }
        if (r->dis < EP_NUM_DISTURBANCES) {
            dis_cnt[r->dis]++;
            dis_ful_sum[r->dis] += r->exchange_fulfillment_ratio;
            double lr = (r->offered > 0) ? ((double)r->lost / (double)r->offered) : 0.0;
            dis_lost_sum[r->dis] += lr;
        }
    }

    uint32_t const_cols = 0U;
    for (int c = 0; c < 12; ++c) {
        if (fabs(maxs[c] - mins[c]) < 1e-12) const_cols++;
    }
    out->constant_columns = const_cols;

    for (uint8_t e = 0U; e < EP_NUM_ECOSYSTEMS; ++e) {
        out->eco_mean_fulfill[e] = eco_sum[e] / (double)count;
    }
    for (uint8_t p = 0U; p < EP_NUM_POLICIES; ++p) {
        EpPolicyAuditSummary *ps = &out->pol_summary[p];
        if (ps->scenario_count > 0U) {
            double n = (double)ps->scenario_count;
            ps->mean_fulfill_ratio /= n;
            ps->mean_viable_end /= n;
            ps->mean_dispatched_fail /= n;
            ps->mean_transit_loss /= n;
        }
    }
    for (uint8_t d = 0U; d < EP_NUM_DISTURBANCES; ++d) {
        if (dis_cnt[d] > 0U) {
            out->dis_mean_fulfill[d] = dis_ful_sum[d] / (double)dis_cnt[d];
            out->dis_mean_lost_ratio[d] = dis_lost_sum[d] / (double)dis_cnt[d];
        }
    }
}

bool ep_audit_policy_conservation(const EpGlobalAudit *audit) {
    if (!audit) return false;
    for (uint8_t p = 0U; p < EP_NUM_POLICIES; ++p) {
        const EpPolicyAuditSummary *ps = &audit->pol_summary[p];
        if (ps->scenario_count == 0U) continue;
        int64_t sum = ps->total_transferred_out + ps->total_retained +
                      ps->total_rejected + ps->total_lost + ps->total_quarantined;
        if (sum != ps->total_offered) return false;
        if (ps->total_transferred_in > ps->total_transferred_out) return false;
    }
    return true;
}
