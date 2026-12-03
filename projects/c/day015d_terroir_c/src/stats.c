#include "stats.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>

static const char *TR_POLICY_NAMES[TR_NUM_POLICIES] = {
    "POL_0_Control",
    "POL_1_HigherBufferContribution",
    "POL_2_IllegalLoggingPatrol",
    "POL_3_FireEarlyWarning",
    "POL_4_PeriodicThirdPartyVerification",
    "POL_5_SharedReversalInsurance",
    "POL_6_CommunityBenefitSharing",
    "POL_7_SpeciesAgeDiversification",
    "POL_8_BalancedTerroir"
};

const char *tr_policy_name(uint8_t pol) {
    if (pol >= TR_NUM_POLICIES) return "POL_UNKNOWN";
    return TR_POLICY_NAMES[pol];
}

static void tr_paired_stats(const double *x, const double *ctrl, uint32_t n,
                            double *mean_out, double *diff_out, double *se_out,
                            double *t_out, double *d_out, bool *hampa_out) {
    double sum_x = 0.0, sum_d = 0.0;
    for (uint32_t i = 0U; i < n; ++i) {
        sum_x += x[i];
        sum_d += (x[i] - ctrl[i]);
    }
    double mean_x = sum_x / (double)n;
    double mean_d = sum_d / (double)n;
    double var_d = 0.0;
    for (uint32_t i = 0U; i < n; ++i) {
        double delta = (x[i] - ctrl[i]) - mean_d;
        var_d += delta * delta;
    }
    var_d /= (double)(n > 1U ? n - 1U : 1U);
    double sd = sqrt(var_d);
    double se = sd / sqrt((double)n);
    bool hampa = (se < TR_SE_FLOOR);
    double t_stat = (!hampa) ? (mean_d / se) : 0.0;
    double d_eff = (sd > TR_SE_FLOOR) ? (mean_d / sd) : 0.0;
    if (fabs(t_stat) > 1e3 || fabs(d_eff) > 50.0) hampa = true;

    *mean_out = mean_x;
    *diff_out = mean_d;
    *se_out = se;
    *t_out = t_stat;
    *d_out = d_eff;
    *hampa_out = hampa;
}

void tr_run_crn_sentinel_study(const TrRegistry *reg, const TrPairTable *pt,
                               TrCrnRow rows[TR_NUM_POLICIES], uint32_t *sig_cnt) {
    TrPairBitmap *bm = (TrPairBitmap *)malloc(sizeof(TrPairBitmap));
    if (!bm) return;

    double iss_mat[TR_NUM_POLICIES][TR_CRN_REPS];
    for (uint32_t r = 0U; r < TR_CRN_REPS; ++r) {
        uint64_t rep_seed = tr_derive_seed(TR_MASTER_SEED, 9001ULL, (uint64_t)r);
        for (uint8_t pol = 0; pol < TR_NUM_POLICIES; ++pol) {
            TrScenarioParams sc = {
                r,
                (uint8_t)(r % TR_NUM_DISTURBANCES),
                (uint8_t)((r * 3U) % TR_NUM_REVERSALS),
                (uint8_t)(r % TR_NUM_PRICES),
                (uint8_t)(r % TR_NUM_CAPS),
                (uint8_t)((r + 1U) % TR_NUM_RULES),
                pol
            };
            TrScenarioEval ev;
            tr_run_all_pairs_scenario(reg, pt, &sc, rep_seed, bm, &ev);
            iss_mat[pol][r] = ev.issued_ratio;
        }
    }
    free(bm);

    uint32_t sig = 0U;
    for (uint8_t pol = 0; pol < TR_NUM_POLICIES; ++pol) {
        double mean_x = 0.0, diff = 0.0, se = 0.0, t_st = 0.0, d_eff = 0.0;
        bool hampa = false;
        if (pol == 0U) {
            double s = 0.0;
            for (uint32_t r = 0U; r < TR_CRN_REPS; ++r) s += iss_mat[0][r];
            mean_x = s / (double)TR_CRN_REPS;
        } else {
            tr_paired_stats(iss_mat[pol], iss_mat[0], TR_CRN_REPS,
                            &mean_x, &diff, &se, &t_st, &d_eff, &hampa);
        }
        double var_x = 0.0;
        for (uint32_t r = 0U; r < TR_CRN_REPS; ++r) {
            double dx = iss_mat[pol][r] - mean_x;
            var_x += dx * dx;
        }
        double se_x = sqrt(var_x / (double)(TR_CRN_REPS * (TR_CRN_REPS - 1U)));

        rows[pol].policy_id = pol;
        rows[pol].policy_name = TR_POLICY_NAMES[pol];
        rows[pol].mean_issued = mean_x;
        rows[pol].ci95 = 1.96 * se_x;
        rows[pol].diff_vs_ctrl = diff;
        rows[pol].se = se;
        rows[pol].t_stat = t_st;
        rows[pol].effect_size = d_eff;
        rows[pol].is_hampa = hampa;
        rows[pol].ge_3se = (pol > 0U && !hampa && fabs(t_st) >= 3.0);
        if (rows[pol].ge_3se) sig++;
    }
    *sig_cnt = sig;
}

void tr_run_locked_hypotheses(const TrRegistry *reg, const TrPairTable *pt,
                              TrHypothesisResult *h1, TrHypothesisResult *h2,
                              TrHypothesisResult *h3, TrHypothesisResult *placebo) {
    TrPairBitmap *bm = (TrPairBitmap *)malloc(sizeof(TrPairBitmap));
    if (!bm) return;

    double u0[TR_CRN_REPS], u1[TR_CRN_REPS];
    double p0[TR_CRN_REPS], p4[TR_CRN_REPS];
    double l0[TR_CRN_REPS], l6[TR_CRN_REPS];
    double pl_a_arr[TR_CRN_REPS], pl_b_arr[TR_CRN_REPS];

    for (uint32_t r = 0U; r < TR_CRN_REPS; ++r) {
        uint64_t rep_seed = tr_derive_seed(TR_MASTER_SEED, 7007ULL, (uint64_t)r);
        TrScenarioParams base = {
            r,
            (uint8_t)(r % TR_NUM_DISTURBANCES),
            (uint8_t)(r % TR_NUM_REVERSALS),
            (uint8_t)(r % TR_NUM_PRICES),
            (uint8_t)(r % TR_NUM_CAPS),
            (uint8_t)(r % TR_NUM_RULES),
            0U
        };
        TrScenarioEval ev0, ev1, ev4, ev6;

        tr_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev0);
        base.pol = 1U;
        tr_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev1);
        base.pol = 4U;
        tr_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev4);
        base.pol = 6U;
        tr_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev6);

        u0[r] = ev0.uncovered_reversal_ratio;
        u1[r] = ev1.uncovered_reversal_ratio;
        p0[r] = ev0.problematic_issued_ratio;
        p4[r] = ev4.problematic_issued_ratio;
        l0[r] = ev0.illegal_logging_rate;
        l6[r] = ev6.illegal_logging_rate;

        /* Placebo negative control: shuffled seed labels on POL_0 (null by construction). */
        TrScenarioParams pl_a = {r, base.dis, base.rev, base.price_reg, base.cap, base.rule, 0U};
        TrScenarioParams pl_b = pl_a;
        TrScenarioEval eva, evb;
        tr_run_all_pairs_scenario(reg, pt, &pl_a, rep_seed ^ 0x111ULL, bm, &eva);
        tr_run_all_pairs_scenario(reg, pt, &pl_b, rep_seed ^ 0x222ULL, bm, &evb);
        pl_a_arr[r] = eva.issued_ratio;
        pl_b_arr[r] = evb.issued_ratio;
    }
    free(bm);

    double m;
    h1->id = "C13a";
    h1->claim = "POL_1_HigherBufferContribution lowers uncovered_reversal_ratio vs POL_0";
    tr_paired_stats(u1, u0, TR_CRN_REPS, &m, &h1->diff, &h1->se, &h1->t_stat, &h1->effect_size, &h1->is_hampa);
    h1->passed = (!h1->is_hampa && h1->diff < 0.0 && h1->t_stat <= -3.0);

    h2->id = "C13b";
    h2->claim = "POL_4_PeriodicThirdPartyVerification lowers problematic_issued_ratio vs POL_0";
    tr_paired_stats(p4, p0, TR_CRN_REPS, &m, &h2->diff, &h2->se, &h2->t_stat, &h2->effect_size, &h2->is_hampa);
    h2->passed = (!h2->is_hampa && h2->diff < 0.0 && h2->t_stat <= -3.0);

    h3->id = "C13c";
    h3->claim = "POL_6_CommunityBenefitSharing lowers illegal_logging_rate vs POL_0";
    tr_paired_stats(l6, l0, TR_CRN_REPS, &m, &h3->diff, &h3->se, &h3->t_stat, &h3->effect_size, &h3->is_hampa);
    h3->passed = (!h3->is_hampa && h3->diff < 0.0 && h3->t_stat <= -3.0);

    placebo->id = "C13d_placebo";
    placebo->claim = "Placebo shuffled-label POL_0 vs POL_0 has null effect (|t| < 3.0)";
    tr_paired_stats(pl_a_arr, pl_b_arr, TR_CRN_REPS, &m, &placebo->diff, &placebo->se,
                    &placebo->t_stat, &placebo->effect_size, &placebo->is_hampa);
    placebo->passed = (!placebo->is_hampa && fabs(placebo->t_stat) < 3.0);
}

static int tr_cmp_double(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

TrMedianMad tr_compute_median_mad(const double *vals, uint32_t n) {
    TrMedianMad out = {0.0, 0.0};
    if (!vals || n == 0U) return out;
    double *tmp = (double *)malloc((size_t)n * sizeof(double));
    double *dev = (double *)malloc((size_t)n * sizeof(double));
    if (!tmp || !dev) {
        free(tmp);
        free(dev);
        return out;
    }
    for (uint32_t i = 0U; i < n; ++i) tmp[i] = vals[i];
    qsort(tmp, n, sizeof(double), tr_cmp_double);
    out.median = (n % 2U == 1U) ? tmp[n / 2U] : 0.5 * (tmp[n / 2U - 1U] + tmp[n / 2U]);
    for (uint32_t i = 0U; i < n; ++i) dev[i] = fabs(tmp[i] - out.median);
    qsort(dev, n, sizeof(double), tr_cmp_double);
    out.mad = (n % 2U == 1U) ? dev[n / 2U] : 0.5 * (dev[n / 2U - 1U] + dev[n / 2U]);
    free(tmp);
    free(dev);
    return out;
}

uint32_t tr_run_disturbance_policy_matrix(const TrRegistry *reg, const TrPairTable *pt,
                                          double mat[TR_NUM_DISTURBANCES][TR_NUM_POLICIES]) {
    TrPairBitmap *bm = (TrPairBitmap *)malloc(sizeof(TrPairBitmap));
    if (!bm) return 0U;

    uint32_t pol8_wins = 0U;
    for (uint8_t d = 0U; d < TR_NUM_DISTURBANCES; ++d) {
        uint64_t dseed = tr_derive_seed(TR_MASTER_SEED, 4242ULL, (uint64_t)d);
        for (uint8_t p = 0U; p < TR_NUM_POLICIES; ++p) {
            TrScenarioParams sc = {
                (uint32_t)d * TR_NUM_POLICIES + p,
                d, (uint8_t)(d % TR_NUM_REVERSALS),
                2U, 1U, (uint8_t)(d % TR_NUM_RULES), p
            };
            TrScenarioEval ev;
            tr_run_all_pairs_scenario(reg, pt, &sc, dseed, bm, &ev);
            mat[d][p] = ev.issued_ratio;
        }
        if (mat[d][8] > mat[d][0]) pol8_wins++;
    }
    free(bm);
    return pol8_wins;
}
