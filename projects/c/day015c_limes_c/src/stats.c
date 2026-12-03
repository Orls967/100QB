#include "stats.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>

static const char *LM_POLICY_NAMES[LM_NUM_POLICIES] = {
    "POL_0_NoIntervention",
    "POL_1_FirebreakMaintenance",
    "POL_2_CrewPrePositioning",
    "POL_3_CoordinatedInterRegionLoan",
    "POL_4_FireWeatherEarlyWarning",
    "POL_5_PrescribedBurning",
    "POL_6_AntiFatigueCrewRotation",
    "POL_7_SharedWaterTankSupply",
    "POL_8_BalancedLimes"
};

static void lm_paired_stats(const double *x, const double *ctrl, uint32_t n,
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
    bool hampa = (se < LM_SE_FLOOR);
    double t_stat = (!hampa) ? (mean_d / se) : 0.0;
    double d_eff = (sd > LM_SE_FLOOR) ? (mean_d / sd) : 0.0;
    if (fabs(t_stat) > 1e3 || fabs(d_eff) > 50.0) hampa = true;

    *mean_out = mean_x;
    *diff_out = mean_d;
    *se_out = se;
    *t_out = t_stat;
    *d_out = d_eff;
    *hampa_out = hampa;
}

void lm_run_crn_sentinel_study(const LmRegistry *reg, const LmPairTable *pt,
                               LmCrnRow rows[LM_NUM_POLICIES], uint32_t *sig_cnt) {
    LmPairBitmap *bm = (LmPairBitmap *)malloc(sizeof(LmPairBitmap));
    if (!bm) return;

    double dep_mat[LM_NUM_POLICIES][LM_CRN_REPS];
    for (uint32_t r = 0U; r < LM_CRN_REPS; ++r) {
        uint64_t rep_seed = lm_derive_seed(LM_MASTER_SEED, 9001ULL, (uint64_t)r);
        for (uint8_t pol = 0; pol < LM_NUM_POLICIES; ++pol) {
            LmScenarioParams sc = {
                r,
                (uint8_t)(r % 10U),
                (uint8_t)((r * 3U) % 9U),
                (uint8_t)(r % 5U),
                (uint8_t)(r % 4U),
                (uint8_t)((r + 1U) % 4U),
                pol
            };
            LmScenarioEval ev;
            lm_run_all_pairs_scenario(reg, pt, &sc, rep_seed, bm, &ev);
            dep_mat[pol][r] = ev.deployed_ratio;
        }
    }
    free(bm);

    uint32_t sig = 0U;
    for (uint8_t pol = 0; pol < LM_NUM_POLICIES; ++pol) {
        double mean_x = 0.0, diff = 0.0, se = 0.0, t_st = 0.0, d_eff = 0.0;
        bool hampa = false;
        if (pol == 0U) {
            double s = 0.0;
            for (uint32_t r = 0U; r < LM_CRN_REPS; ++r) s += dep_mat[0][r];
            mean_x = s / (double)LM_CRN_REPS;
        } else {
            lm_paired_stats(dep_mat[pol], dep_mat[0], LM_CRN_REPS,
                            &mean_x, &diff, &se, &t_st, &d_eff, &hampa);
        }
        double var_x = 0.0;
        for (uint32_t r = 0U; r < LM_CRN_REPS; ++r) {
            double dx = dep_mat[pol][r] - mean_x;
            var_x += dx * dx;
        }
        double se_x = sqrt(var_x / (double)(LM_CRN_REPS * (LM_CRN_REPS - 1U)));

        rows[pol].policy_id = pol;
        rows[pol].policy_name = LM_POLICY_NAMES[pol];
        rows[pol].mean_deployed = mean_x;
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

void lm_run_locked_hypotheses(const LmRegistry *reg, const LmPairTable *pt,
                              LmHypothesisResult *h1, LmHypothesisResult *h2,
                              LmHypothesisResult *h3, LmHypothesisResult *placebo) {
    LmPairBitmap *bm = (LmPairBitmap *)malloc(sizeof(LmPairBitmap));
    if (!bm) return;

    double b0[LM_CRN_REPS], b1[LM_CRN_REPS];
    double r0[LM_CRN_REPS], r3[LM_CRN_REPS];
    double f0[LM_CRN_REPS], f6[LM_CRN_REPS];
    double p_a[LM_CRN_REPS], p_b[LM_CRN_REPS];

    for (uint32_t r = 0U; r < LM_CRN_REPS; ++r) {
        uint64_t rep_seed = lm_derive_seed(LM_MASTER_SEED, 7007ULL, (uint64_t)r);
        LmScenarioParams base = {r, (uint8_t)(r % 10U), (uint8_t)(r % 9U),
                                 (uint8_t)(r % 5U), (uint8_t)(r % 4U), (uint8_t)(r % 4U), 0U};
        LmScenarioEval ev0, ev1, ev3, ev6;

        lm_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev0);
        base.pol = 1U;
        lm_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev1);
        base.pol = 3U;
        lm_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev3);
        base.pol = 6U;
        lm_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev6);

        b0[r] = ev0.burn_area_ratio;
        b1[r] = ev1.burn_area_ratio;
        r0[r] = ev0.response_min;
        r3[r] = ev3.response_min;
        f0[r] = ev0.fatigue_loss_rate;
        f6[r] = ev6.fatigue_loss_rate;

        LmScenarioParams pl_a = {r, base.dis, base.fuel, base.cost, base.cap, base.prio, 0U};
        LmScenarioParams pl_b = pl_a;
        LmScenarioEval eva, evb;
        lm_run_all_pairs_scenario(reg, pt, &pl_a, rep_seed ^ 0x111ULL, bm, &eva);
        lm_run_all_pairs_scenario(reg, pt, &pl_b, rep_seed ^ 0x222ULL, bm, &evb);
        p_a[r] = eva.deployed_ratio;
        p_b[r] = evb.deployed_ratio;
    }
    free(bm);

    double m;
    h1->id = "C13a";
    h1->claim = "POL_1_FirebreakMaintenance lowers burn_area_ratio vs POL_0";
    lm_paired_stats(b1, b0, LM_CRN_REPS, &m, &h1->diff, &h1->se, &h1->t_stat, &h1->effect_size, &h1->is_hampa);
    h1->passed = (!h1->is_hampa && h1->diff < 0.0 && h1->t_stat <= -3.0);

    h2->id = "C13b";
    h2->claim = "POL_3_CoordinatedInterRegionLoan lowers response_min vs POL_0";
    lm_paired_stats(r3, r0, LM_CRN_REPS, &m, &h2->diff, &h2->se, &h2->t_stat, &h2->effect_size, &h2->is_hampa);
    h2->passed = (!h2->is_hampa && h2->diff < 0.0 && h2->t_stat <= -3.0);

    h3->id = "C13c";
    h3->claim = "POL_6_AntiFatigueCrewRotation lowers fatigue_loss_rate vs POL_0";
    lm_paired_stats(f6, f0, LM_CRN_REPS, &m, &h3->diff, &h3->se, &h3->t_stat, &h3->effect_size, &h3->is_hampa);
    h3->passed = (!h3->is_hampa && h3->diff < 0.0 && h3->t_stat <= -3.0);

    placebo->id = "C13d";
    placebo->claim = "Placebo randomized null assignment yields zero contrast";
    lm_paired_stats(p_a, p_b, LM_CRN_REPS, &m, &placebo->diff, &placebo->se,
                    &placebo->t_stat, &placebo->effect_size, &placebo->is_hampa);
    placebo->passed = (!placebo->is_hampa && fabs(placebo->t_stat) < 3.0);
}
