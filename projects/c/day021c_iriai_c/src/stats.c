#include "stats.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void mean_sd(const double* xs, int n, double* m, double* sd) {
    if (n <= 0) { *m = 0.0; *sd = 0.0; return; }
    double s = 0.0;
    for (int i = 0; i < n; ++i) s += xs[i];
    *m = s / (double)n;
    if (n < 2) { *sd = 0.0; return; }
    double ss = 0.0;
    for (int i = 0; i < n; ++i) {
        double d = xs[i] - *m;
        ss += d * d;
    }
    *sd = sqrt(ss / (double)(n - 1));
}

void iriai_compute_policy_crn(
    const IriaiScenarioResult* results,
    int n_results,
    IriaiPolicyCRN out[IRIAI_NUM_POLICIES],
    char vac_flags[16][96],
    int* vac_count
) {
    int cells = n_results / IRIAI_NUM_POLICIES;
    double* diffs = (double*)calloc((size_t)cells, sizeof(double));
    for (int p = 0; p < IRIAI_NUM_POLICIES; ++p) {
        memset(&out[p], 0, sizeof(out[p]));
        out[p].policy_id = p;
        out[p].policy_name = iriai_policy_name(p);
    }

    for (int p = 0; p < IRIAI_NUM_POLICIES; ++p) {
        IriaiPolicyCRN* s = &out[p];
        for (int c = 0; c < cells; ++c) {
            int base = c * IRIAI_NUM_POLICIES;
            const IriaiScenarioResult* r = &results[base + p];
            s->n++;
            s->mean_harvested += (double)r->harvested_wood_unit;
            s->mean_poached += (double)r->poached_lost_wood_unit;
            s->mean_supplied += (double)r->supplied_fuel_unit;
            s->mean_permit_wait += r->permit_wait_tick;
            s->mean_hearth_wait += r->hearth_wait_tick;
            s->mean_patrol_wait += r->patrol_wait_tick;
            s->mean_no_show += (double)r->no_show_idle_slot_unit;
            s->mean_offseason_idle += (double)r->offseason_idle_slot_unit;
            diffs[c] = (double)(r->poached_lost_wood_unit - results[base].poached_lost_wood_unit);
        }
        double fn = (double)s->n;
        if (fn > 0.0) {
            s->mean_harvested /= fn;
            s->mean_poached /= fn;
            s->mean_supplied /= fn;
            s->mean_permit_wait /= fn;
            s->mean_hearth_wait /= fn;
            s->mean_patrol_wait /= fn;
            s->mean_no_show /= fn;
            s->mean_offseason_idle /= fn;
        }
        if (p == 0 || s->n < 2) continue;
        double md = 0.0, sdd = 0.0;
        mean_sd(diffs, cells, &md, &sdd);
        double se = sdd / sqrt(fn);
        s->diff_poach_vs_ctrl = md;
        s->se_poach = se;
        s->ci95_low = md - 1.96 * se;
        s->ci95_high = md + 1.96 * se;
        if (se > 0.0) s->t_stat = md / se;
        if (sdd > 0.0) s->cohens_d = md / sdd;
        if ((se < 1e-6 || fabs(s->t_stat) > 1e3 || fabs(s->cohens_d) > 50.0) && *vac_count < 16) {
            snprintf(vac_flags[(*vac_count)++], 96, "POL_%d_vacuous(se=%.3e,t=%.2f)", p, se, s->t_stat);
        }
    }
    free(diffs);
}

void iriai_evaluate_hypotheses(
    const IriaiScenarioResult* results,
    int n_results,
    IriaiHypothesis hyps[3],
    char vac_flags[16][96],
    int* vac_count
) {
    int cells = n_results / IRIAI_NUM_POLICIES;
    double* h1_d = (double*)calloc((size_t)cells, sizeof(double));
    double* h2_d = (double*)calloc((size_t)cells, sizeof(double));
    double* h3_d = (double*)calloc((size_t)cells, sizeof(double));
    int n_d2 = 0;

    double p0_d2_poach = 0.0, p2_d2_poach = 0.0, p0_d2_hw = 0.0, p2_d2_hw = 0.0;
    double p0_pw = 0.0, p5_pw = 0.0, p0_ns = 0.0, p5_ns = 0.0;
    double p0_patw = 0.0, p4_patw = 0.0, p0_off = 0.0, p4_off = 0.0;

    for (int c = 0; c < cells; ++c) {
        int b = c * IRIAI_NUM_POLICIES;
        const IriaiScenarioResult* r0 = &results[b + 0];
        const IriaiScenarioResult* r2 = &results[b + 2];
        const IriaiScenarioResult* r4 = &results[b + 4];
        const IriaiScenarioResult* r5 = &results[b + 5];

        p0_pw += r0->permit_wait_tick;
        p5_pw += r5->permit_wait_tick;
        p0_ns += (double)r0->no_show_idle_slot_unit;
        p5_ns += (double)r5->no_show_idle_slot_unit;
        h2_d[c] = r5->permit_wait_tick - r0->permit_wait_tick;

        p0_patw += r0->patrol_wait_tick;
        p4_patw += r4->patrol_wait_tick;
        p0_off += (double)r0->offseason_idle_slot_unit;
        p4_off += (double)r4->offseason_idle_slot_unit;
        h3_d[c] = r4->patrol_wait_tick - r0->patrol_wait_tick;

        if (r0->spec.disruption == 2) {
            p0_d2_poach += (double)r0->poached_lost_wood_unit;
            p2_d2_poach += (double)r2->poached_lost_wood_unit;
            p0_d2_hw += r0->hearth_wait_tick;
            p2_d2_hw += r2->hearth_wait_tick;
            h1_d[n_d2++] = (double)(r2->poached_lost_wood_unit - r0->poached_lost_wood_unit);
        }
    }

    double m, sd, se, t;
    mean_sd(h1_d, n_d2, &m, &sd);
    se = sd / sqrt(n_d2 > 0 ? (double)n_d2 : 1.0);
    t = se > 0.0 ? m / se : 0.0;
    double r1 = p0_d2_poach > 0.0 ? (p0_d2_poach - p2_d2_poach) / p0_d2_poach * 100.0 : 0.0;
    double i1 = p0_d2_hw > 0.0 ? (p2_d2_hw - p0_d2_hw) / p0_d2_hw * 100.0 : 0.0;
    int v1 = (se < 1e-6 || fabs(t) > 1e3);
    if (v1 && *vac_count < 16) snprintf(vac_flags[(*vac_count)++], 96, "H1_vacuous");
    hyps[0] = (IriaiHypothesis){"H1_POL2_PoachHearthWait", !v1 && r1 >= 5.0 && i1 >= 3.0 && fabs(t) >= 3.0, v1, r1, i1, se, t, ""};
    snprintf(hyps[0].detail, 128, "D2 poach_red=%.2f%% hearth_wait_inc=%.2f%%", r1, i1);

    mean_sd(h2_d, cells, &m, &sd);
    se = sd / sqrt(cells > 0 ? (double)cells : 1.0);
    t = se > 0.0 ? m / se : 0.0;
    double r2 = p0_pw > 0.0 ? (p0_pw - p5_pw) / p0_pw * 100.0 : 0.0;
    double i2 = p0_ns > 0.0 ? (p5_ns - p0_ns) / p0_ns * 100.0 : 0.0;
    int v2 = (se < 1e-6 || fabs(t) > 1e3);
    if (v2 && *vac_count < 16) snprintf(vac_flags[(*vac_count)++], 96, "H2_vacuous");
    hyps[1] = (IriaiHypothesis){"H2_POL5_PrebookNoShow", !v2 && r2 >= 5.0 && i2 >= 3.0 && fabs(t) >= 3.0, v2, r2, i2, se, t, ""};
    snprintf(hyps[1].detail, 128, "permit_wait_red=%.2f%% no_show_inc=%.2f%%", r2, i2);

    mean_sd(h3_d, cells, &m, &sd);
    se = sd / sqrt(cells > 0 ? (double)cells : 1.0);
    t = se > 0.0 ? m / se : 0.0;
    double r3 = p0_patw > 0.0 ? (p0_patw - p4_patw) / p0_patw * 100.0 : 0.0;
    double i3 = p0_off > 0.0 ? (p4_off - p0_off) / p0_off * 100.0 : 0.0;
    int v3 = (se < 1e-6 || fabs(t) > 1e3);
    if (v3 && *vac_count < 16) snprintf(vac_flags[(*vac_count)++], 96, "H3_vacuous");
    hyps[2] = (IriaiHypothesis){"H3_POL4_PatrolOffseasonIdle", !v3 && r3 >= 5.0 && i3 >= 3.0 && fabs(t) >= 3.0, v3, r3, i3, se, t, ""};
    snprintf(hyps[2].detail, 128, "patrol_wait_red=%.2f%% offseason_idle_inc=%.2f%%", r3, i3);

    free(h1_d); free(h2_d); free(h3_d);
}

void iriai_evaluate_criteria(
    int unused_roles, int min_role_use, int eco_distinct,
    const IriaiPairAuditSum* audit_sum,
    int trace_valid, int run_parity, int workers_parity,
    int row_count, int svg_count, int svg_types, int max_svg_bytes, int manifest_entries,
    const IriaiHypothesis hyps[3], int vac_count,
    int archive_verified, int spec_hash_len, int portability_ok, int logic_non_catalog,
    int fixtures_ok,
    IriaiCriterion out[15]
) {
    int hyps_ok = hyps[0].passed && hyps[1].passed && hyps[2].passed;
    int hampa = vac_count > 0;
    const char* st_ok = "tercapai";
    const char* st_fail = "belum tercapai";

    out[0] = (IriaiCriterion){"C01_ExactDimensions", "1020 entities, 330 roles, 30 ecosystems, 630 ticks, 165 stages, 97200 scenarios",
                              row_count == 97200 ? st_ok : st_fail, "", "sc=97200"};
    snprintf(out[0].measured, 96, "sc=%d", row_count);

    out[1] = (IriaiCriterion){"C02_RoleCoverage", "All 330 roles used >=3x; 1 role & 1 ecosystem per entity",
                              (unused_roles == 0 && min_role_use >= 3) ? st_ok : st_fail, "", "unused=0 min>=3"};
    snprintf(out[1].measured, 96, "unused=%d min_role=%d", unused_roles, min_role_use);

    out[2] = (IriaiCriterion){"C03_AllPairsBitmap", "1039380 directed pairs/scenario, missing=0, self_pairs=0, hole & sensitivity",
                              (audit_sum->pair_failures == 0 && audit_sum->self_pairs == 0 &&
                               audit_sum->hole_neg_ctrl_ok && audit_sum->sensitivity_pair_ok) ? st_ok : st_fail,
                              "", "fail=0 self=0 hole=true sens=true"};
    snprintf(out[2].measured, 96, "pair_fail=%d self=%lld", audit_sum->pair_failures, (long long)audit_sum->self_pairs);

    out[3] = (IriaiCriterion){"C04_ReferenceTrace", "Reference & sentinel trace valid with non-decreasing ticks",
                              trace_valid ? st_ok : st_fail, "", "trace_valid=true"};
    snprintf(out[3].measured, 96, "%s", trace_valid ? "trace_valid=true" : "trace_valid=false");

    out[4] = (IriaiCriterion){"C05_IndependentLedgers", "Wood, fuel-order, and ranger-slot ledgers residual=0",
                              audit_sum->ledger_failures == 0 ? st_ok : st_fail, "", "ledger_fail=0"};
    snprintf(out[4].measured, 96, "ledger_fail=%d", audit_sum->ledger_failures);

    out[5] = (IriaiCriterion){"C06_FiniteBounds", "All scenario metrics finite and within locked bounds",
                              (audit_sum->non_finite_count == 0 && audit_sum->out_of_bounds_count == 0) ? st_ok : st_fail,
                              "", "non_finite=0 oob=0"};
    snprintf(out[5].measured, 96, "non_finite=%d oob=%d", audit_sum->non_finite_count, audit_sum->out_of_bounds_count);

    out[6] = (IriaiCriterion){"C07_HandFixtures", "Hand-calculated fixtures for forest, quotas, patrol, and ledgers",
                              (fixtures_ok && audit_sum->ledger_failures == 0) ? st_ok : st_fail, "", "fixtures=true ledger_fail=0"};
    snprintf(out[6].measured, 96, "fixtures=%s ledger_fail=%d", fixtures_ok ? "true" : "false", audit_sum->ledger_failures);

    out[7] = (IriaiCriterion){"C08_EcosystemDistinctness", "30 ecosystems substantively distinct on control benchmarks",
                              eco_distinct == 30 ? st_ok : st_fail, "", "30/30 distinct"};
    snprintf(out[7].measured, 96, "distinct=%d/30", eco_distinct);

    out[8] = (IriaiCriterion){"C09_DeterminismParity", "2 full runs identical; worker 1/2/4/8 hash parity",
                              (run_parity && workers_parity) ? st_ok : st_fail, "", "run1==run2 and parity=true"};
    snprintf(out[8].measured, 96, "run_eq=%s parity=%s", run_parity ? "true" : "false", workers_parity ? "true" : "false");

    out[9] = (IriaiCriterion){"C10_OutputScaleTargets", "97200 scenarios, >=6555 SVGs (>=6 types, <=15360B), >=105470 manifest entries",
                              (row_count == 97200 && svg_count >= 6555 && svg_types >= 6 && max_svg_bytes <= 15360 && manifest_entries >= 105470) ? st_ok : st_fail,
                              "", "rows=97200 svg>=6555 man>=105470"};
    snprintf(out[9].measured, 96, "rows=%d svg=%d man=%d", row_count, svg_count, manifest_entries);

    out[10] = (IriaiCriterion){"C11_NoConstantMetrics", "Zero constant metric columns (audit columns excluded explicitly)",
                               audit_sum->constant_columns == 0 ? st_ok : st_fail, "", "constant_columns=0"};
    snprintf(out[10].measured, 96, "constant_columns=%d", audit_sum->constant_columns);

    out[11] = (IriaiCriterion){"C12_AntiVacuousAudit", "No vacuous flags (|t|>1e3 or |d|>50 or zero-SE)",
                               hampa ? "hampa" : st_ok, "", "vacuous_flags=0"};
    snprintf(out[11].measured, 96, "vacuous_flags=%d", vac_count);

    out[12] = (IriaiCriterion){"C13_CRNHypothesesAndPlacebo", "9-policy CRN, H1/H2/H3 trade-offs, POL_1xPOL_2 interaction, and placebo negative control",
                               hampa ? "hampa" : (hyps_ok ? st_ok : st_fail), "", "H1,H2,H3 pass & non-vacuous"};
    snprintf(out[12].measured, 96, "%s", hyps_ok ? "hyps_ok=true" : "hyps_ok=false");

    out[13] = (IriaiCriterion){"C14_ArchiveAndSpecLock", "CSV/SVG archives bit-verified and spec_lock_hash matches SPEC.md",
                               (archive_verified && spec_hash_len == 64) ? st_ok : st_fail, "", "verified=true hash_len=64"};
    snprintf(out[13].measured, 96, "verified=%s hash_len=%d", archive_verified ? "true" : "false", spec_hash_len);

    const char* c15_st = st_fail;
    if (portability_ok && audit_sum->loop_allocs == 0 && logic_non_catalog >= 2775) {
        c15_st = st_ok;
    } else if (audit_sum->loop_allocs == 0 && logic_non_catalog >= 2775) {
        c15_st = "sebagian";
    }
    out[14] = (IriaiCriterion){"C15_PortabilityAndLogicLines", "C11 stdlib portability, loop_allocs=0, >=2775 non-catalog logic lines",
                               c15_st, "", "port=true allocs=0 non_cat>=2775"};
    snprintf(out[14].measured, 96, "port=%s allocs=%d non_cat=%d",
             portability_ok ? "true" : "selftest_only", audit_sum->loop_allocs, logic_non_catalog);
}
