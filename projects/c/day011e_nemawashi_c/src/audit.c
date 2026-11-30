#include "audit.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

ScenarioAuditSummary audit_all_scenarios(
    const ScenarioResult *results,
    int n_results,
    const double eco_align[NUM_ECOSYSTEMS],
    const double pol_align[NUM_POLICY],
    int *out_vacuous_count,
    char out_vacuous_msg[256]
) {
    ScenarioAuditSummary s;
    memset(&s, 0, sizeof(s));
    s.checked_scenarios = n_results;

    if (n_results <= 0) {
        *out_vacuous_count = 1;
        snprintf(out_vacuous_msg, 256, "VACUOUS_EMPTY_RESULTS");
        return s;
    }

    /* Track min/max of every numeric column in scenarios_all.csv to detect constant columns */
    int64_t min_in = results[0].flow_in, max_in = results[0].flow_in;
    int64_t min_reu = results[0].aligned_reused, max_reu = results[0].aligned_reused;
    int64_t min_rec = results[0].recovered, max_rec = results[0].recovered;
    int64_t min_rej = results[0].rejected, max_rej = results[0].rejected;
    int64_t min_lost = results[0].rule_lost, max_lost = results[0].rule_lost;
    int64_t min_st = results[0].stored, max_st = results[0].stored;
    double min_ar = results[0].align_ratio, max_ar = results[0].align_ratio;
    double min_rr = results[0].reject_ratio, max_rr = results[0].reject_ratio;
    double min_ql = results[0].quality_loss_ratio, max_ql = results[0].quality_loss_ratio;
    double min_tc = results[0].total_cost_k, max_tc = results[0].total_cost_k;
    double min_cu = results[0].cap_util_ratio, max_cu = results[0].cap_util_ratio;
    double min_si = results[0].synth_impact, max_si = results[0].synth_impact;
    double min_cs = results[0].avg_consensus_steps, max_cs = results[0].avg_consensus_steps;
    double min_eg = results[0].equity_gini, max_eg = results[0].equity_gini;
    int32_t min_ap = results[0].accepted_pairs, max_ap = results[0].accepted_pairs;
    int32_t min_rp = results[0].rejected_pairs, max_rp = results[0].rejected_pairs;
    int32_t min_sp = results[0].stored_pairs, max_sp = results[0].stored_pairs;

    for (int i = 0; i < n_results; i++) {
        const ScenarioResult *r = &results[i];
        if (!isfinite(r->align_ratio) || !isfinite(r->reject_ratio) || !isfinite(r->quality_loss_ratio) ||
            !isfinite(r->total_cost_k) || !isfinite(r->cap_util_ratio) || !isfinite(r->synth_impact) ||
            !isfinite(r->avg_consensus_steps) || !isfinite(r->equity_gini)) {
            s.non_finite++;
        }
        if (r->align_ratio < 0.0 || r->align_ratio > 1.0 || r->reject_ratio < 0.0 || r->reject_ratio > 1.0 ||
            r->cap_util_ratio < 0.0 || r->cap_util_ratio > 1.0) {
            s.out_of_bounds++;
        }
        if (r->balance_residual != 0) s.unbalanced++;
        if (r->expected_pairs != EXPECTED_DIRECTED_PAIRS || r->observed_pairs != EXPECTED_DIRECTED_PAIRS ||
            r->missing_pairs != 0 || r->self_pairs != 0) {
            s.pair_mismatch++;
        }

        if (r->flow_in < min_in) min_in = r->flow_in; if (r->flow_in > max_in) max_in = r->flow_in;
        if (r->aligned_reused < min_reu) min_reu = r->aligned_reused; if (r->aligned_reused > max_reu) max_reu = r->aligned_reused;
        if (r->recovered < min_rec) min_rec = r->recovered; if (r->recovered > max_rec) max_rec = r->recovered;
        if (r->rejected < min_rej) min_rej = r->rejected; if (r->rejected > max_rej) max_rej = r->rejected;
        if (r->rule_lost < min_lost) min_lost = r->rule_lost; if (r->rule_lost > max_lost) max_lost = r->rule_lost;
        if (r->stored < min_st) min_st = r->stored; if (r->stored > max_st) max_st = r->stored;
        if (r->align_ratio < min_ar) min_ar = r->align_ratio; if (r->align_ratio > max_ar) max_ar = r->align_ratio;
        if (r->reject_ratio < min_rr) min_rr = r->reject_ratio; if (r->reject_ratio > max_rr) max_rr = r->reject_ratio;
        if (r->quality_loss_ratio < min_ql) min_ql = r->quality_loss_ratio; if (r->quality_loss_ratio > max_ql) max_ql = r->quality_loss_ratio;
        if (r->total_cost_k < min_tc) min_tc = r->total_cost_k; if (r->total_cost_k > max_tc) max_tc = r->total_cost_k;
        if (r->cap_util_ratio < min_cu) min_cu = r->cap_util_ratio; if (r->cap_util_ratio > max_cu) max_cu = r->cap_util_ratio;
        if (r->synth_impact < min_si) min_si = r->synth_impact; if (r->synth_impact > max_si) max_si = r->synth_impact;
        if (r->avg_consensus_steps < min_cs) min_cs = r->avg_consensus_steps; if (r->avg_consensus_steps > max_cs) max_cs = r->avg_consensus_steps;
        if (r->equity_gini < min_eg) min_eg = r->equity_gini; if (r->equity_gini > max_eg) max_eg = r->equity_gini;
        if (r->accepted_pairs < min_ap) min_ap = r->accepted_pairs; if (r->accepted_pairs > max_ap) max_ap = r->accepted_pairs;
        if (r->rejected_pairs < min_rp) min_rp = r->rejected_pairs; if (r->rejected_pairs > max_rp) max_rp = r->rejected_pairs;
        if (r->stored_pairs < min_sp) min_sp = r->stored_pairs; if (r->stored_pairs > max_sp) max_sp = r->stored_pairs;
    }

    int cc = 0;
    s.constant_col_names[0] = '\0';
    #define CHK_CONST_I(mn, mx, nm) if ((mn) == (mx)) { cc++; strncat(s.constant_col_names, nm " ", sizeof(s.constant_col_names) - strlen(s.constant_col_names) - 1); }
    #define CHK_CONST_D(mn, mx, nm) if (fabs((mx) - (mn)) < 1e-12) { cc++; strncat(s.constant_col_names, nm " ", sizeof(s.constant_col_names) - strlen(s.constant_col_names) - 1); }
    CHK_CONST_I(min_in, max_in, "flow_in")
    CHK_CONST_I(min_reu, max_reu, "aligned_reused")
    CHK_CONST_I(min_rec, max_rec, "recovered")
    CHK_CONST_I(min_rej, max_rej, "rejected")
    CHK_CONST_I(min_lost, max_lost, "rule_lost")
    CHK_CONST_I(min_st, max_st, "stored")
    CHK_CONST_D(min_ar, max_ar, "align_ratio")
    CHK_CONST_D(min_rr, max_rr, "reject_ratio")
    CHK_CONST_D(min_ql, max_ql, "quality_loss_ratio")
    CHK_CONST_D(min_tc, max_tc, "total_cost_k")
    CHK_CONST_D(min_cu, max_cu, "cap_util_ratio")
    CHK_CONST_D(min_si, max_si, "synth_impact")
    CHK_CONST_D(min_cs, max_cs, "avg_consensus_steps")
    CHK_CONST_D(min_eg, max_eg, "equity_gini")
    CHK_CONST_I(min_ap, max_ap, "accepted_pairs")
    CHK_CONST_I(min_rp, max_rp, "rejected_pairs")
    CHK_CONST_I(min_sp, max_sp, "stored_pairs")
    s.constant_columns = cc;

    int vflags = 0;
    out_vacuous_msg[0] = '\0';
    if (n_results > 1 && fabs(max_ar - min_ar) < 1e-12) {
        vflags++;
        strncat(out_vacuous_msg, "VACUOUS_CONSTANT_ALIGN ", 255);
    }
    int distinct_eco = 0;
    for (int e = 0; e < NUM_ECOSYSTEMS; e++) {
        int seen = 0;
        for (int k = 0; k < e; k++) {
            if (fabs(eco_align[e] - eco_align[k]) < 1e-4) { seen = 1; break; }
        }
        if (!seen) distinct_eco++;
    }
    if (distinct_eco < 6) {
        vflags++;
        strncat(out_vacuous_msg, "VACUOUS_ECOSYSTEM_COLLAPSE ", 255);
    }
    int distinct_pol = 0;
    for (int p = 0; p < NUM_POLICY; p++) {
        int seen = 0;
        for (int k = 0; k < p; k++) {
            if (fabs(pol_align[p] - pol_align[k]) < 1e-4) { seen = 1; break; }
        }
        if (!seen) distinct_pol++;
    }
    if (distinct_pol < 3) {
        vflags++;
        strncat(out_vacuous_msg, "VACUOUS_POLICY_INDIFFERENCE ", 255);
    }
    *out_vacuous_count = vflags;

    s.all_ok = (s.non_finite == 0 && s.out_of_bounds == 0 && s.unbalanced == 0 && s.pair_mismatch == 0);
    return s;
}
