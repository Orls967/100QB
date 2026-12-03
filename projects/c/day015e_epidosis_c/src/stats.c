#include "stats.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>

static const char *EP_POLICY_NAMES[EP_NUM_POLICIES] = {
    "POL_0_Control",
    "POL_1_ShorterRegenInterval",
    "POL_2_ThresholdTriggeredRegen",
    "POL_3_InterBankDuplicateBackup",
    "POL_4_ExchangeFulfillmentPriority",
    "POL_5_SharedViabilityTesting",
    "POL_6_DemandAccessionMatching",
    "POL_7_StorageTransitResilience",
    "POL_8_BalancedEpidosis"
};

const char *ep_policy_name(uint8_t pol) {
    if (pol >= EP_NUM_POLICIES) return "POL_UNKNOWN";
    return EP_POLICY_NAMES[pol];
}

static void ep_paired_stats(const double *x, const double *ctrl, uint32_t n,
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
    bool hampa = (se < EP_SE_FLOOR);
    double t_stat = (!hampa) ? (mean_d / se) : 0.0;
    double d_eff = (sd > EP_SE_FLOOR) ? (mean_d / sd) : 0.0;
    if (fabs(t_stat) > 1e3 || fabs(d_eff) > 50.0) hampa = true;

    *mean_out = mean_x;
    *diff_out = mean_d;
    *se_out = se;
    *t_out = t_stat;
    *d_out = d_eff;
    *hampa_out = hampa;
}

void ep_run_crn_sentinel_study(const EpRegistry *reg, const EpPairTable *pt,
                               EpCrnRow rows[EP_NUM_POLICIES], uint32_t *sig_cnt) {
    EpPairBitmap *bm = (EpPairBitmap *)malloc(sizeof(EpPairBitmap));
    if (!bm) return;

    double ful_mat[EP_NUM_POLICIES][EP_CRN_REPS];
    for (uint32_t r = 0U; r < EP_CRN_REPS; ++r) {
        uint64_t rep_seed = ep_derive_seed(EP_MASTER_SEED, 9005ULL, (uint64_t)r);
        for (uint8_t pol = 0; pol < EP_NUM_POLICIES; ++pol) {
            EpScenarioParams sc = {
                r,
                (uint8_t)(r % EP_NUM_DISTURBANCES),
                (uint8_t)((r * 3U) % EP_NUM_DECAYS),
                (uint8_t)(r % EP_NUM_DEMANDS),
                (uint8_t)(r % EP_NUM_CAPS),
                (uint8_t)((r + 1U) % EP_NUM_RULES),
                pol
            };
            EpScenarioEval ev;
            ep_run_all_pairs_scenario(reg, pt, &sc, rep_seed, bm, &ev);
            ful_mat[pol][r] = ev.exchange_fulfillment_ratio;
        }
    }
    free(bm);

    uint32_t sig = 0U;
    for (uint8_t pol = 0; pol < EP_NUM_POLICIES; ++pol) {
        double mean_x = 0.0, diff = 0.0, se = 0.0, t_st = 0.0, d_eff = 0.0;
        bool hampa = false;
        if (pol == 0U) {
            double s = 0.0;
            for (uint32_t r = 0U; r < EP_CRN_REPS; ++r) s += ful_mat[0][r];
            mean_x = s / (double)EP_CRN_REPS;
        } else {
            ep_paired_stats(ful_mat[pol], ful_mat[0], EP_CRN_REPS,
                            &mean_x, &diff, &se, &t_st, &d_eff, &hampa);
        }
        double var_x = 0.0;
        for (uint32_t r = 0U; r < EP_CRN_REPS; ++r) {
            double dx = ful_mat[pol][r] - mean_x;
            var_x += dx * dx;
        }
        double se_x = sqrt(var_x / (double)(EP_CRN_REPS * (EP_CRN_REPS - 1U)));

        rows[pol].policy_id = pol;
        rows[pol].policy_name = EP_POLICY_NAMES[pol];
        rows[pol].mean_fulfill = mean_x;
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

void ep_run_locked_hypotheses(const EpRegistry *reg, const EpPairTable *pt,
                              EpHypothesisResult *h1, EpHypothesisResult *h2,
                              EpHypothesisResult *h3, EpHypothesisResult *placebo) {
    EpPairBitmap *bm = (EpPairBitmap *)malloc(sizeof(EpPairBitmap));
    if (!bm) return;

    double v0[EP_CRN_REPS], v1[EP_CRN_REPS];
    double e0[EP_CRN_REPS], e4[EP_CRN_REPS];
    double f0[EP_CRN_REPS], f5[EP_CRN_REPS];
    double pl_a_arr[EP_CRN_REPS], pl_b_arr[EP_CRN_REPS];

    for (uint32_t r = 0U; r < EP_CRN_REPS; ++r) {
        uint64_t rep_seed = ep_derive_seed(EP_MASTER_SEED, 7005ULL, (uint64_t)r);
        EpScenarioParams base = {
            r,
            (uint8_t)(r % EP_NUM_DISTURBANCES),
            (uint8_t)(r % EP_NUM_DECAYS),
            (uint8_t)(r % EP_NUM_DEMANDS),
            (uint8_t)(r % EP_NUM_CAPS),
            (uint8_t)(r % EP_NUM_RULES),
            0U
        };
        EpScenarioEval ev0, ev1, ev4, ev5;

        ep_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev0);
        base.pol = 1U;
        ep_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev1);
        base.pol = 4U;
        ep_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev4);
        base.pol = 5U;
        ep_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev5);

        v0[r] = ev0.viable_end_ratio;
        v1[r] = ev1.viable_end_ratio;
        e0[r] = ev0.exchange_fulfillment_ratio;
        e4[r] = ev4.exchange_fulfillment_ratio;
        f0[r] = ev0.dispatched_fail_ratio;
        f5[r] = ev5.dispatched_fail_ratio;

        /* Placebo negative control: shuffled seed labels on POL_0 (null by construction). */
        EpScenarioParams pl_a = {r, base.dis, base.dec, base.dem, base.cap, base.rule, 0U};
        EpScenarioParams pl_b = pl_a;
        EpScenarioEval eva, evb;
        ep_run_all_pairs_scenario(reg, pt, &pl_a, rep_seed ^ 0x111ULL, bm, &eva);
        ep_run_all_pairs_scenario(reg, pt, &pl_b, rep_seed ^ 0x222ULL, bm, &evb);
        pl_a_arr[r] = eva.exchange_fulfillment_ratio;
        pl_b_arr[r] = evb.exchange_fulfillment_ratio;
    }
    free(bm);

    double m;
    h1->id = "C13a";
    h1->claim = "POL_1_ShorterRegenInterval increases viable_end_ratio vs POL_0";
    ep_paired_stats(v1, v0, EP_CRN_REPS, &m, &h1->diff, &h1->se, &h1->t_stat, &h1->effect_size, &h1->is_hampa);
    h1->passed = (!h1->is_hampa && h1->diff > 0.0 && h1->t_stat >= 3.0);

    h2->id = "C13b";
    h2->claim = "POL_4_ExchangeFulfillmentPriority increases exchange_fulfillment_ratio vs POL_0";
    ep_paired_stats(e4, e0, EP_CRN_REPS, &m, &h2->diff, &h2->se, &h2->t_stat, &h2->effect_size, &h2->is_hampa);
    h2->passed = (!h2->is_hampa && h2->diff > 0.0 && h2->t_stat >= 3.0);

    h3->id = "C13c";
    h3->claim = "POL_5_SharedViabilityTesting lowers dispatched_fail_ratio vs POL_0";
    ep_paired_stats(f5, f0, EP_CRN_REPS, &m, &h3->diff, &h3->se, &h3->t_stat, &h3->effect_size, &h3->is_hampa);
    h3->passed = (!h3->is_hampa && h3->diff < 0.0 && h3->t_stat <= -3.0);

    placebo->id = "C13d_placebo";
    placebo->claim = "Placebo shuffled-label POL_0 vs POL_0 has null effect (|t| < 3.0)";
    ep_paired_stats(pl_a_arr, pl_b_arr, EP_CRN_REPS, &m, &placebo->diff, &placebo->se,
                    &placebo->t_stat, &placebo->effect_size, &placebo->is_hampa);
    placebo->passed = (!placebo->is_hampa && fabs(placebo->t_stat) < 3.0);
}

static int ep_cmp_double(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

EpMedianMad ep_compute_median_mad(const double *vals, uint32_t n) {
    EpMedianMad out = {0.0, 0.0};
    if (!vals || n == 0U) return out;
    double *tmp = (double *)malloc((size_t)n * sizeof(double));
    double *dev = (double *)malloc((size_t)n * sizeof(double));
    if (!tmp || !dev) {
        free(tmp);
        free(dev);
        return out;
    }
    for (uint32_t i = 0U; i < n; ++i) tmp[i] = vals[i];
    qsort(tmp, n, sizeof(double), ep_cmp_double);
    out.median = (n % 2U == 1U) ? tmp[n / 2U] : 0.5 * (tmp[n / 2U - 1U] + tmp[n / 2U]);
    for (uint32_t i = 0U; i < n; ++i) dev[i] = fabs(tmp[i] - out.median);
    qsort(dev, n, sizeof(double), ep_cmp_double);
    out.mad = (n % 2U == 1U) ? dev[n / 2U] : 0.5 * (dev[n / 2U - 1U] + dev[n / 2U]);
    free(tmp);
    free(dev);
    return out;
}

uint32_t ep_run_disturbance_policy_matrix(const EpRegistry *reg, const EpPairTable *pt,
                                          double mat[EP_NUM_DISTURBANCES][EP_NUM_POLICIES]) {
    EpPairBitmap *bm = (EpPairBitmap *)malloc(sizeof(EpPairBitmap));
    if (!bm) return 0U;

    uint32_t pol8_wins = 0U;
    for (uint8_t d = 0U; d < EP_NUM_DISTURBANCES; ++d) {
        uint64_t dseed = ep_derive_seed(EP_MASTER_SEED, 4545ULL, (uint64_t)d);
        for (uint8_t p = 0U; p < EP_NUM_POLICIES; ++p) {
            EpScenarioParams sc = {
                (uint32_t)d * EP_NUM_POLICIES + p,
                d, (uint8_t)(d % EP_NUM_DECAYS),
                2U, 1U, (uint8_t)(d % EP_NUM_RULES), p
            };
            EpScenarioEval ev;
            ep_run_all_pairs_scenario(reg, pt, &sc, dseed, bm, &ev);
            mat[d][p] = ev.exchange_fulfillment_ratio;
        }
        if (mat[d][8] > mat[d][0]) pol8_wins++;
    }
    free(bm);
    return pol8_wins;
}
