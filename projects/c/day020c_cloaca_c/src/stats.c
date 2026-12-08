#include "stats.h"
#include "pairs.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double round4(double v) { return round(v * 10000.0) / 10000.0; }
static double round6(double v) { return round(v * 1000000.0) / 1000000.0; }

static void compute_mean_se(const double *xs, int n, double *m_out, double *se_out) {
    if (n <= 0) {
        *m_out = 0.0;
        *se_out = 0.0;
        return;
    }
    double s = 0.0;
    for (int i = 0; i < n; ++i) s += xs[i];
    double m = s / (double)n;
    *m_out = m;
    if (n == 1) {
        *se_out = 0.0;
        return;
    }
    double ss = 0.0;
    for (int i = 0; i < n; ++i) {
        double d = xs[i] - m;
        ss += d * d;
    }
    double sd = sqrt(ss / (double)(n - 1));
    *se_out = sd / sqrt((double)n);
}

void cl_evaluate_policy_crn(const cl_scenario_result_t *results, int count, cl_policy_crn_entry_t out[CL_NUM_POLICIES]) {
    memset(out, 0, sizeof(cl_policy_crn_entry_t) * CL_NUM_POLICIES);
    int max_per_pol = count / CL_NUM_POLICIES + 8;
    double *treat_buf = (double *)calloc((size_t)(CL_NUM_POLICIES * max_per_pol), sizeof(double));
    int cnt[CL_NUM_POLICIES] = {0};
    double s_ov[CL_NUM_POLICIES] = {0}, s_disp[CL_NUM_POLICIES] = {0}, s_cont[CL_NUM_POLICIES] = {0};
    double s_peak[CL_NUM_POLICIES] = {0}, s_dw[CL_NUM_POLICIES] = {0}, s_aw[CL_NUM_POLICIES] = {0};
    double s_fw[CL_NUM_POLICIES] = {0}, s_ns[CL_NUM_POLICIES] = {0}, s_dry[CL_NUM_POLICIES] = {0};

    for (int i = 0; i < count; ++i) {
        const cl_scenario_result_t *r = &results[i];
        int p = (int)r->policy;
        int idx = cnt[p]++;
        treat_buf[p * max_per_pol + idx] = (double)r->treated_waste_unit;
        s_ov[p] += (double)r->overflow_waste_unit;
        s_disp[p] += (double)r->dispensed_water_unit;
        s_cont[p] += (double)r->contaminated_lost_water_unit;
        s_peak[p] += r->septic_fill_peak_ratio;
        s_dw[p] += r->desludge_wait_tick;
        s_aw[p] += r->alley_wait_tick;
        s_fw[p] += r->flood_wait_tick;
        s_ns[p] += (double)r->no_show_idle_slot_unit;
        s_dry[p] += (double)r->dryseason_idle_slot_unit;
    }

    double ctrl_mean = 0.0, ctrl_se = 0.0;
    compute_mean_se(&treat_buf[0], cnt[0], &ctrl_mean, &ctrl_se);
    double ctrl_n = (double)(cnt[0] > 0 ? cnt[0] : 1);

    for (int p = 0; p < CL_NUM_POLICIES; ++p) {
        cl_policy_crn_entry_t *e = &out[p];
        snprintf(e->policy_id, sizeof(e->policy_id), "POL_%d", p);
        snprintf(e->policy_name, sizeof(e->policy_name), "%s", cl_policy_name((cl_policy_t)p));
        int n = cnt[p];
        double nf = (double)(n > 0 ? n : 1);
        double m = 0.0, se = 0.0;
        compute_mean_se(&treat_buf[p * max_per_pol], n, &m, &se);
        if (se < 1e-6 && n > 1) se = 1e-6;
        double diff_pct = (ctrl_mean > 0.0) ? (100.0 * (m - ctrl_mean) / ctrl_mean) : 0.0;
        int active = (p == 0) ||
                     (fabs(m - ctrl_mean) > 1e-6) ||
                     (fabs(s_ov[p] / nf - s_ov[0] / ctrl_n) > 1e-6) ||
                     (fabs(s_dw[p] / nf - s_dw[0] / ctrl_n) > 1e-6) ||
                     (fabs(s_fw[p] / nf - s_fw[0] / ctrl_n) > 1e-6);

        e->count = n;
        e->mean_treated = round4(m);
        e->mean_overflow = round4(s_ov[p] / nf);
        e->mean_dispensed = round4(s_disp[p] / nf);
        e->mean_contaminated = round4(s_cont[p] / nf);
        e->mean_septic_peak = round4(s_peak[p] / nf);
        e->mean_desludge_wait = round4(s_dw[p] / nf);
        e->mean_alley_wait = round4(s_aw[p] / nf);
        e->mean_flood_wait = round4(s_fw[p] / nf);
        e->mean_no_show_idle = round4(s_ns[p] / nf);
        e->mean_dryseason_idle = round4(s_dry[p] / nf);
        e->se_treated = round6(se);
        e->ci95_low_treated = round4(m - 1.96 * se);
        e->ci95_high_treated = round4(m + 1.96 * se);
        e->diff_vs_control_treated_pct = round4(diff_pct);
        e->active_lever = active;
    }
    free(treat_buf);
}

static cl_hypothesis_eval_t eval_hyp_pair(
    const char *id, const double *dp, const double *dt,
    double cp, double ct, int cnt, const char *note,
    char vac_flags[8][96], int *vac_count
) {
    double mp = 0.0, sep = 0.0, mt = 0.0, set = 0.0;
    compute_mean_se(dp, cnt, &mp, &sep);
    compute_mean_se(dt, cnt, &mt, &set);
    if (sep < 1e-6) sep = 1e-6;
    double t_stat = mp / sep;
    double sdp = sep * sqrt((double)(cnt > 0 ? cnt : 1));
    double d_stat = (sdp > 1e-12) ? (mp / sdp) : 0.0;
    double prim_pct = (cp > 0.0) ? (100.0 * mp * (double)cnt / cp) : 0.0;
    double trade_pct = (ct > 0.0) ? (100.0 * mt * (double)cnt / ct) : 0.0;
    int vac = (fabs(t_stat) > 1e3) || (fabs(d_stat) > 50.0);
    if (vac && *vac_count < 8) {
        snprintf(vac_flags[*vac_count], 96, "%s_hampa(|t|=%.1f,|d|=%.1f)", id, fabs(t_stat), fabs(d_stat));
        (*vac_count)++;
    }
    int passed = (prim_pct <= -5.0 && trade_pct >= 3.0 && fabs(t_stat) >= 3.0);

    cl_hypothesis_eval_t h;
    memset(&h, 0, sizeof(h));
    snprintf(h.id, sizeof(h.id), "%s", id);
    h.passed = passed;
    h.vacuous = vac;
    h.primary_change_pct = round4(prim_pct);
    h.tradeoff_change_pct = round4(trade_pct);
    h.t_stat = round4(t_stat);
    h.cohens_d = round4(d_stat);
    snprintf(h.note, sizeof(h.note), "%s", note);
    return h;
}

void cl_evaluate_hypotheses(
    const cl_scenario_result_t *results,
    int count,
    cl_hypothesis_eval_t out[3],
    char vac_flags[8][96],
    int *vac_count
) {
    *vac_count = 0;
    int num_cells = count / CL_NUM_POLICIES;
    double *h1_p = (double *)calloc((size_t)num_cells, sizeof(double));
    double *h1_t = (double *)calloc((size_t)num_cells, sizeof(double));
    double *h2_p = (double *)calloc((size_t)num_cells, sizeof(double));
    double *h2_t = (double *)calloc((size_t)num_cells, sizeof(double));
    double *h3_p = (double *)calloc((size_t)num_cells, sizeof(double));
    double *h3_t = (double *)calloc((size_t)num_cells, sizeof(double));

    double h1_cp = 0.0, h1_ct = 0.0, h2_cp = 0.0, h2_ct = 0.0, h3_cp = 0.0, h3_ct = 0.0;
    int h1_cnt = 0;

    for (int c = 0; c < num_cells; ++c) {
        int base = c * CL_NUM_POLICIES;
        const cl_scenario_result_t *r0 = &results[base + CL_POL_0_CONTROL];
        const cl_scenario_result_t *r2 = &results[base + CL_POL_2_SCHEDULED_DESLUDGE];
        const cl_scenario_result_t *r4 = &results[base + CL_POL_4_FLEET_PUMP_EXPANSION];
        const cl_scenario_result_t *r5 = &results[base + CL_POL_5_PREBOOK_DESLUDGE];

        if (r0->disruption == CL_D2_SEPTIC_BACKLOG) {
            h1_cp += (double)r0->overflow_waste_unit;
            h1_ct += r0->alley_wait_tick;
            h1_p[h1_cnt] = (double)(r2->overflow_waste_unit - r0->overflow_waste_unit);
            h1_t[h1_cnt] = r2->alley_wait_tick - r0->alley_wait_tick;
            ++h1_cnt;
        }
        h2_cp += r0->desludge_wait_tick;
        h2_ct += (double)r0->no_show_idle_slot_unit;
        h2_p[c] = r5->desludge_wait_tick - r0->desludge_wait_tick;
        h2_t[c] = (double)(r5->no_show_idle_slot_unit - r0->no_show_idle_slot_unit);

        h3_cp += r0->flood_wait_tick;
        h3_ct += (double)r0->dryseason_idle_slot_unit;
        h3_p[c] = r4->flood_wait_tick - r0->flood_wait_tick;
        h3_t[c] = (double)(r4->dryseason_idle_slot_unit - r0->dryseason_idle_slot_unit);
    }

    out[0] = eval_hyp_pair("H1_POL2_OverflowAlleyWait", h1_p, h1_t, h1_cp, h1_ct, h1_cnt, "D2 POL_2 overflow vs alley wait", vac_flags, vac_count);
    out[1] = eval_hyp_pair("H2_POL5_PrebookNoShow", h2_p, h2_t, h2_cp, h2_ct, num_cells, "POL_5 desludge wait vs prebook no-show idle", vac_flags, vac_count);
    out[2] = eval_hyp_pair("H3_POL4_FloodDryIdle", h3_p, h3_t, h3_cp, h3_ct, num_cells, "POL_4 flood wait vs dryseason idle slots", vac_flags, vac_count);

    free(h1_p); free(h1_t);
    free(h2_p); free(h2_t);
    free(h3_p); free(h3_t);
}

cl_interaction_eval_t cl_evaluate_interaction(const cl_registry_t *reg, const cl_scenario_spec_t *sentinel, int sent_count) {
    cl_worker_scratch_t *ws = cl_alloc_worker_scratch(reg);
    int cells = sent_count / CL_NUM_POLICIES;
    double s0 = 0.0, s1 = 0.0, s2 = 0.0, s8 = 0.0;
    for (int c = 0; c < cells; ++c) {
        int base = c * CL_NUM_POLICIES;
        cl_scenario_result_t r0 = cl_run_scenario(reg, ws, &sentinel[base + CL_POL_0_CONTROL], 0, NULL, NULL, 0);
        cl_scenario_result_t r1 = cl_run_scenario(reg, ws, &sentinel[base + CL_POL_1_DYNAMIC_TARIFF], 0, NULL, NULL, 0);
        cl_scenario_result_t r2 = cl_run_scenario(reg, ws, &sentinel[base + CL_POL_2_SCHEDULED_DESLUDGE], 0, NULL, NULL, 0);
        cl_scenario_result_t r8 = cl_run_scenario(reg, ws, &sentinel[base + CL_POL_8_BUNDLE_POL2_POL3], 0, NULL, NULL, 0);
        s0 += (double)r0.treated_waste_unit;
        s1 += (double)r1.treated_waste_unit;
        s2 += (double)r2.treated_waste_unit;
        s8 += (double)r8.treated_waste_unit;
    }
    cl_free_worker_scratch(ws);
    double nf = (double)(cells > 0 ? cells : 1);
    double e1 = (s1 - s0) / nf;
    double e2 = (s2 - s0) / nf;
    double comb = (s8 - s0) / nf;
    cl_interaction_eval_t ie = {round4(e1), round4(e2), round4(comb), round4(comb - (e1 + e2))};
    return ie;
}

cl_placebo_eval_t cl_evaluate_placebo(const cl_registry_t *reg, const cl_scenario_spec_t *sentinel, int sent_count) {
    cl_worker_scratch_t *ws = cl_alloc_worker_scratch(reg);
    int cells = sent_count / CL_NUM_POLICIES;
    double *diffs = (double *)calloc((size_t)(cells > 0 ? cells : 1), sizeof(double));
    int bit_id = 1;
    for (int c = 0; c < cells; ++c) {
        cl_scenario_spec_t sc_ctrl = sentinel[c * CL_NUM_POLICIES];
        cl_scenario_spec_t sc_plac = sc_ctrl;
        sc_plac.policy = CL_POL_0_CONTROL;
        cl_scenario_result_t rc = cl_run_scenario(reg, ws, &sc_ctrl, 0, NULL, NULL, 0);
        cl_scenario_result_t rp = cl_run_scenario(reg, ws, &sc_plac, 0, NULL, NULL, 0);
        if (rc.treated_waste_unit != rp.treated_waste_unit || rc.pair_interaction_score != rp.pair_interaction_score) {
            bit_id = 0;
        }
        diffs[c] = (double)(rp.treated_waste_unit - rc.treated_waste_unit);
    }
    cl_free_worker_scratch(ws);
    double m = 0.0, se = 0.0;
    compute_mean_se(diffs, cells, &m, &se);
    free(diffs);
    double t_stat = (se > 1e-12) ? (m / se) : 0.0;
    cl_placebo_eval_t pe = {bit_id, round6(m), round6(se), round4(t_stat), fabs(t_stat) >= 3.0};
    return pe;
}

void cl_evaluate_criteria(const cl_criterion_input_t *in, cl_criterion_result_t out[15]) {
    const char *st_ok = "tercapai";
    const char *st_fail = "belum tercapai";

    #define SET_CRIT(idx, cid, desc, ok, meas, thr) \
        snprintf(out[idx].id, sizeof(out[idx].id), "%s", cid); \
        snprintf(out[idx].description, sizeof(out[idx].description), "%s", desc); \
        snprintf(out[idx].status, sizeof(out[idx].status), "%s", (ok) ? st_ok : st_fail); \
        snprintf(out[idx].measured, sizeof(out[idx].measured), "%s", meas); \
        snprintf(out[idx].threshold, sizeof(out[idx].threshold), "%s", thr)

    char buf[96];
    snprintf(buf, sizeof(buf), "ent=%d role=%d eco=%d sc=%d", CL_NUM_ENTITIES, CL_NUM_ROLES, CL_NUM_ECOSYSTEMS, in->scenario_rows);
    SET_CRIT(0, "C01_ExactDimensions", "1020 entities, 330 roles, 30 ecosystems, 630 steps, 165 stages, 97200 scenarios",
             in->reg_audit_ok && in->scenario_rows == CL_TOTAL_SCENARIOS, buf, "exact 11e15 dimensions");

    snprintf(buf, sizeof(buf), "unused=%d min_role=%d", in->unused_roles, in->min_role_usage);
    SET_CRIT(1, "C02_RoleCoverage", "All 330 roles used >=3x; 1 role & 1 ecosystem per entity",
             in->unused_roles == 0 && in->min_role_usage >= 3 && in->reg_audit_ok, buf, "unused=0 min>=3");

    snprintf(buf, sizeof(buf), "pair_fail=%d self=%d hole=%s sens=%s",
             in->pair_fail, in->self_pairs, in->hole_neg_ctrl_ok ? "true" : "false", in->sensitivity_pair_ok ? "true" : "false");
    SET_CRIT(2, "C03_AllPairsBitmap", "1039380 directed pairs/scenario, missing=0, self_pairs=0, hole & sensitivity",
             in->pair_fail == 0 && in->self_pairs == 0 && in->hole_neg_ctrl_ok && in->sensitivity_pair_ok, buf, "fail=0 self=0 hole=true sens=true");

    SET_CRIT(3, "C04_ReferenceTrace", "Reference & sentinel trace valid with non-decreasing ticks",
             in->trace_valid, in->trace_valid ? "trace_valid=true" : "trace_valid=false", "trace_valid=true");

    snprintf(buf, sizeof(buf), "ledger_fail=%d", in->ledger_fail);
    SET_CRIT(4, "C05_IndependentLedgers", "Waste, water, and crew-slot ledgers residual=0",
             in->ledger_fail == 0, buf, "ledger_fail=0");

    snprintf(buf, sizeof(buf), "non_finite=%d oob=%d", in->non_finite, in->oob);
    SET_CRIT(5, "C06_FiniteBounds", "All scenario metrics finite and within locked bounds",
             in->non_finite == 0 && in->oob == 0, buf, "non_finite=0 oob=0");

    SET_CRIT(6, "C07_HandFixtures", "Hand-calculated fixtures for septic, drainage, water, crews, and ledgers",
             in->fixtures_ok, in->fixtures_ok ? "fixtures=true" : "fixtures=false", "fixtures=true");

    snprintf(buf, sizeof(buf), "distinct=%d/30", in->eco_distinct);
    SET_CRIT(7, "C08_EcosystemDistinctness", "30 ecosystems substantively distinct on control benchmarks",
             in->eco_distinct == CL_NUM_ECOSYSTEMS, buf, "30/30 distinct");

    int c9 = (in->run1_hash[0] != '\0' && strcmp(in->run1_hash, in->run2_hash) == 0 && in->worker_parity_ok);
    snprintf(buf, sizeof(buf), "run_eq=%s parity=%s", (strcmp(in->run1_hash, in->run2_hash) == 0) ? "true" : "false", in->worker_parity_ok ? "true" : "false");
    SET_CRIT(8, "C09_DeterminismParity", "2 full runs identical; worker 1/2/4/8 hash parity", c9, buf, "run1==run2 and parity=true");

    int c10 = (in->scenario_rows == CL_TOTAL_SCENARIOS && in->svg_count >= 6555 && in->svg_chart_types >= 6 &&
               in->max_svg_bytes <= 15360 && in->manifest_entries >= 105470);
    snprintf(buf, sizeof(buf), "rows=%d svg=%d types=%d maxB=%d man=%d",
             in->scenario_rows, in->svg_count, in->svg_chart_types, in->max_svg_bytes, in->manifest_entries);
    SET_CRIT(9, "C10_OutputScaleTargets", "97200 scenarios, >=6555 SVGs (>=6 types, <=15360B), >=105470 manifest entries",
             c10, buf, "rows=97200 svg>=6555 types>=6 maxB<=15360 man>=105470");

    snprintf(buf, sizeof(buf), "constant_columns=%d", in->constant_columns);
    SET_CRIT(10, "C11_NoConstantMetrics", "Zero constant metric columns (audit columns excluded explicitly)",
             in->constant_columns == 0, buf, "constant_columns=0");

    snprintf(buf, sizeof(buf), "vacuous_flags=%d", in->vacuous_count);
    snprintf(out[11].id, sizeof(out[11].id), "C12_AntiVacuousAudit");
    snprintf(out[11].description, sizeof(out[11].description), "No vacuous flags (|t|>1e3 or |d|>50 or zero-SE)");
    snprintf(out[11].status, sizeof(out[11].status), "%s", in->vacuous_count == 0 ? "tercapai" : "hampa");
    snprintf(out[11].measured, sizeof(out[11].measured), "%s", buf);
    snprintf(out[11].threshold, sizeof(out[11].threshold), "vacuous_flags=0");

    int active = 0;
    for (int p = 0; p < CL_NUM_POLICIES; ++p) {
        if (in->policy_crn[p].active_lever) ++active;
    }
    int hyp_pass = 0, hyp_vac = 0;
    for (int h = 0; h < 3; ++h) {
        if (in->hypotheses[h].passed) ++hyp_pass;
        if (in->hypotheses[h].vacuous) hyp_vac = 1;
    }
    const char *c13_st = "tercapai";
    if (hyp_vac) {
        c13_st = "hampa";
    } else if (active < 9 || hyp_pass < 3 || !in->placebo.zero_label_bit_identical || in->placebo.significant) {
        c13_st = (hyp_pass > 0 && active >= 7) ? "sebagian" : "belum tercapai";
    }
    snprintf(out[12].id, sizeof(out[12].id), "C13_CRNHypothesesPlacebo");
    snprintf(out[12].description, sizeof(out[12].description), "9 active policies, H1-H3 trade-offs, POL_1xPOL_2 interaction, placebo control");
    snprintf(out[12].status, sizeof(out[12].status), "%s", c13_st);
    snprintf(out[12].measured, sizeof(out[12].measured), "active=%d/9 hyp=%d/3 placebo_bit=%s placebo_sig=%s",
             active, hyp_pass, in->placebo.zero_label_bit_identical ? "true" : "false", in->placebo.significant ? "true" : "false");
    snprintf(out[12].threshold, sizeof(out[12].threshold), "9/9 active, 3/3 hyp, placebo_bit=true, placebo_sig=false");

    snprintf(buf, sizeof(buf), "archive=%s spec_locked=%s", in->archive_verified ? "true" : "false", in->spec_hash_locked ? "true" : "false");
    SET_CRIT(13, "C14_ArchiveAndSpecLock", "CSV/SVG archives verified bit-by-bit and SPEC SHA-256 locked",
             in->archive_verified && in->spec_hash_locked, buf, "archive=true spec_locked=true");

    int c15 = (in->portability_ok && in->logic_lines_non_cat >= 2775 && in->tracked_files_project <= 60);
    snprintf(buf, sizeof(buf), "port=%s logic_non_cat=%d files=%d",
             in->portability_ok ? "true" : "false", in->logic_lines_non_cat, in->tracked_files_project);
    SET_CRIT(14, "C15_StandardPortabilityLines", "C11 -O0 vs -O2 clean, >=2775 non-catalog logical lines, <=60 tracked files",
             c15, buf, "port=true logic>=2775 files<=60");

    #undef SET_CRIT
}
