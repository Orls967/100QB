#include "audit.h"
#include <math.h>
#include <string.h>

void tr_audit_scenarios(const TrScenarioResult *res, uint32_t count,
                        TrGlobalAudit *out) {
    memset(out, 0, sizeof(*out));
    if (count == 0U) return;

    double mins[12], maxs[12];
    for (int c = 0; c < 12; ++c) {
        mins[c] = 1e30;
        maxs[c] = -1e30;
    }

    double eco_sum[TR_NUM_ECOSYSTEMS] = {0};
    double dis_iss_sum[TR_NUM_DISTURBANCES] = {0};
    double dis_rev_sum[TR_NUM_DISTURBANCES] = {0};
    uint32_t dis_cnt[TR_NUM_DISTURBANCES] = {0};

    for (uint32_t i = 0U; i < count; ++i) {
        const TrScenarioResult *r = &res[i];
        out->checked_scenarios++;
        if (r->observed_pairs != TR_EXPECTED_PAIRS || r->missing_pairs != 0U || r->self_pairs != 0U) {
            out->pair_failures++;
        }
        out->missing_total += r->missing_pairs;
        out->self_total += r->self_pairs;
        out->ledger_failures += r->unbalanced_ledgers;
        out->non_finite_total += r->non_finite;
        out->oob_total += r->oob;

        double cols[12] = {
            (double)r->scenario_id, (double)r->dis, (double)r->rev,
            (double)r->price_reg, (double)r->cap, (double)r->rule,
            (double)r->pol, r->issued_ratio, r->uncovered_reversal_ratio,
            r->problematic_issued_ratio, r->illegal_logging_rate, r->carbon_price_idx
        };
        for (int c = 0; c < 12; ++c) {
            if (cols[c] < mins[c]) mins[c] = cols[c];
            if (cols[c] > maxs[c]) maxs[c] = cols[c];
        }
        for (uint8_t e = 0U; e < TR_NUM_ECOSYSTEMS; ++e) {
            eco_sum[e] += (double)r->eco_issued_bp[e] / 10000.0;
        }
        if (r->pol < TR_NUM_POLICIES) {
            TrPolicyAuditSummary *ps = &out->pol_summary[r->pol];
            ps->scenario_count++;
            ps->total_offered += r->offered;
            ps->total_issued += r->issued;
            ps->total_buffered += r->buffered;
            ps->total_rejected += r->rejected;
            ps->total_reversed += r->reversed;
            ps->total_stored += r->stored;
            ps->mean_issued_ratio += r->issued_ratio;
            ps->mean_uncovered_rev += r->uncovered_reversal_ratio;
            ps->mean_problem_cred += r->problematic_issued_ratio;
            ps->mean_illegal_log += r->illegal_logging_rate;
        }
        if (r->dis < TR_NUM_DISTURBANCES) {
            dis_cnt[r->dis]++;
            dis_iss_sum[r->dis] += r->issued_ratio;
            double rev_r = (r->offered > 0) ? ((double)r->reversed / (double)r->offered) : 0.0;
            dis_rev_sum[r->dis] += rev_r;
        }
    }

    uint32_t const_cols = 0U;
    for (int c = 0; c < 12; ++c) {
        if (fabs(maxs[c] - mins[c]) < 1e-12) const_cols++;
    }
    out->constant_columns = const_cols;

    for (uint8_t e = 0U; e < TR_NUM_ECOSYSTEMS; ++e) {
        out->eco_mean_issued[e] = eco_sum[e] / (double)count;
    }
    for (uint8_t p = 0U; p < TR_NUM_POLICIES; ++p) {
        TrPolicyAuditSummary *ps = &out->pol_summary[p];
        if (ps->scenario_count > 0U) {
            double n = (double)ps->scenario_count;
            ps->mean_issued_ratio /= n;
            ps->mean_uncovered_rev /= n;
            ps->mean_problem_cred /= n;
            ps->mean_illegal_log /= n;
        }
    }
    for (uint8_t d = 0U; d < TR_NUM_DISTURBANCES; ++d) {
        if (dis_cnt[d] > 0U) {
            out->dis_mean_issued[d] = dis_iss_sum[d] / (double)dis_cnt[d];
            out->dis_mean_reversed_ratio[d] = dis_rev_sum[d] / (double)dis_cnt[d];
        }
    }
}

bool tr_audit_policy_conservation(const TrGlobalAudit *audit) {
    if (!audit) return false;
    for (uint8_t p = 0U; p < TR_NUM_POLICIES; ++p) {
        const TrPolicyAuditSummary *ps = &audit->pol_summary[p];
        if (ps->scenario_count == 0U) continue;
        int64_t sum = ps->total_issued + ps->total_buffered + ps->total_rejected +
                      ps->total_reversed + ps->total_stored;
        if (sum != ps->total_offered) return false;
    }
    return true;
}
