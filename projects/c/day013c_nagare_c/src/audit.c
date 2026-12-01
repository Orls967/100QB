#include "audit.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int32_t encode_scen(int d, int q, int f, int k, int m, int p) {
    int32_t id = d;
    id = id * NG_NUM_QUALITIES + q;
    id = id * NG_NUM_FUNDING + f;
    id = id * NG_NUM_CAPACITIES + k;
    id = id * NG_NUM_CONTRACTS + m;
    id = id * NG_NUM_POLICIES + p;
    return id;
}

static double extract_metric(const NgScenarioRow *r, int metric_kind) {
    switch (metric_kind) {
        case 0: return r->settled_ratio;
        case 1: return r->lost_ratio;
        case 2: return r->netted_ratio;
        case 3: return r->contagion_index;
        default: return r->settled_ratio;
    }
}

static void compute_extended_diagnostics(const double *va, const double *vb, int n,
                                         double min_diff, int direction, uint64_t seed,
                                         NgHypothesisAudit *out) {
    double diffs[NG_SENTINEL_N48];
    for (int i = 0; i < n; ++i) diffs[i] = va[i] - vb[i];

    out->welch_stat = ng_stats_eval_welch_two_sample(va, n, vb, n, min_diff, direction);
    out->p_value = ng_stats_student_t_pvalue_two_sided(out->stat.t_stat, (double)(n - 1));
    out->statistical_power = ng_stats_statistical_power(out->stat.effect_size, n, 0.05);
    ng_stats_bootstrap_ci95(diffs, n, seed ^ 0xB007574ULL, 400, &out->boot_ci_low, &out->boot_ci_high);
}

static void eval_sentinel_hyp(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt,
                              uint64_t base_seed, const char *id, const char *label,
                              int32_t scen_a, int32_t scen_b, int metric_kind,
                              double min_diff, int direction, NgHypothesisAudit *out) {
    NgSentinelPair sp;
    ng_run_sentinel_pair(reg, pt, mt, scen_a, scen_b, base_seed, NG_SENTINEL_N48, &sp);

    double va[NG_SENTINEL_N48];
    double vb[NG_SENTINEL_N48];
    double vset[NG_SENTINEL_N48];
    double sum_a = 0.0, sum_b = 0.0;

    for (int i = 0; i < NG_SENTINEL_N48; ++i) {
        va[i] = extract_metric(&sp.rep_a[i], metric_kind);
        vb[i] = extract_metric(&sp.rep_b[i], metric_kind);
        vset[i] = sp.rep_a[i].settled_ratio;
        sum_a += va[i];
        sum_b += vb[i];
    }

    snprintf(out->id, sizeof(out->id), "%s", id);
    snprintf(out->label, sizeof(out->label), "%s", label);
    out->mean_a = sum_a / (double)NG_SENTINEL_N48;
    out->mean_b = sum_b / (double)NG_SENTINEL_N48;
    out->stat = ng_stats_eval_paired_diff(va, vb, NG_SENTINEL_N48, min_diff, direction);
    out->drift_n24_n48_pct = ng_stats_convergence_drift_pct(vset, NG_SENTINEL_N24, NG_SENTINEL_N48);
    out->nonzero_variance_ok = (out->stat.sd > 1e-12 && out->stat.status != NG_STAT_HAMPA) ? 1 : 0;

    compute_extended_diagnostics(va, vb, NG_SENTINEL_N48, min_diff, direction, base_seed, out);
}

void ng_audit_run_sentinels(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt,
                            uint64_t base_seed, NgAuditBundle *out) {
    memset(out, 0, sizeof(*out));
    out->all_nonzero_var = 1;

    /* C25: D1_RepoFreeze + P1_CentralBankRepo vs P0_LaissezFaire on settled_ratio (+0.06) */
    eval_sentinel_hyp(reg, pt, mt, base_seed ^ 0x101ULL, "C25",
                      "D1_RepoFreeze: P1_CentralBankRepo vs P0 settled_ratio",
                      encode_scen(1, 8, 2, 2, 1, 1), encode_scen(1, 8, 2, 2, 1, 0),
                      0, 0.06, +1, &out->hyp[0]);

    /* C26: D3_CcpMarginSpike + P3_HaircutFloor vs P0 on lost_ratio (-0.025) */
    eval_sentinel_hyp(reg, pt, mt, base_seed ^ 0x202ULL, "C26",
                      "D3_CcpMarginSpike: P3_HaircutFloor vs P0 lost_ratio",
                      encode_scen(3, 12, 2, 2, 2, 3), encode_scen(3, 12, 2, 2, 2, 0),
                      1, -0.025, -1, &out->hyp[1]);

    /* C27: D8_FireSaleCascade + P2_MultilateralNetting vs P0 on netted_ratio (+0.05) */
    eval_sentinel_hyp(reg, pt, mt, base_seed ^ 0x303ULL, "C27",
                      "D8_FireSaleCascade: P2_MultilateralNetting vs P0 netted_ratio",
                      encode_scen(8, 14, 3, 2, 2, 2), encode_scen(8, 14, 3, 2, 2, 0),
                      2, 0.05, +1, &out->hyp[2]);

    /* C28: D9_SystemicCompound + P8_BalancedPackage vs P0 on contagion_index (-0.08) */
    eval_sentinel_hyp(reg, pt, mt, base_seed ^ 0x404ULL, "C28",
                      "D9_SystemicCompound: P8_BalancedPackage vs P0 contagion_index",
                      encode_scen(9, 15, 3, 1, 2, 8), encode_scen(9, 15, 3, 1, 2, 0),
                      3, -0.08, -1, &out->hyp[3]);

    /* C29: D5_FxSwapSqueeze + P7_EmergencySwapLine vs P0 on settled_ratio (+0.04) */
    eval_sentinel_hyp(reg, pt, mt, base_seed ^ 0x505ULL, "C29",
                      "D5_FxSwapSqueeze: P7_EmergencySwapLine vs P0 settled_ratio",
                      encode_scen(5, 10, 2, 2, 1, 7), encode_scen(5, 10, 2, 2, 1, 0),
                      0, 0.04, +1, &out->hyp[4]);

    /* C30: P8_BalancedPackage vs P4_ExposureCap under stress on settled_ratio (+0.02) */
    eval_sentinel_hyp(reg, pt, mt, base_seed ^ 0x606ULL, "C30",
                      "D7_BankRunSynthetic: P8_BalancedPackage vs P4_ExposureCap settled_ratio",
                      encode_scen(7, 10, 2, 2, 1, 8), encode_scen(7, 10, 2, 2, 1, 4),
                      0, 0.02, +1, &out->hyp[5]);

    /* C31 (Negative control): D0_BaselineNormal + Q00 + K4_Elastic, P5 vs P0 lost_ratio (null expected) */
    eval_sentinel_hyp(reg, pt, mt, base_seed ^ 0x707ULL, "C31",
                      "NegativeControl D0+Q00+K4: P5_MarginBuffer vs P0 lost_ratio",
                      encode_scen(0, 0, 0, 4, 2, 5), encode_scen(0, 0, 0, 4, 2, 0),
                      1, 0.0, 0, &out->hyp[6]);

    for (int i = 0; i < 7; ++i) {
        if (out->hyp[i].drift_n24_n48_pct > out->max_drift_pct) {
            out->max_drift_pct = out->hyp[i].drift_n24_n48_pct;
        }
        if (!out->hyp[i].nonzero_variance_ok) out->all_nonzero_var = 0;
        if (out->hyp[i].stat.status == NG_STAT_HAMPA) out->se_floor_triggered = 1;
    }
}
