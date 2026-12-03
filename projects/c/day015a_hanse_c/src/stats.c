#include "stats.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>

static const char *HS_POLICY_NAMES[HS_NUM_POLICIES] = {
    "POL_0_NoIntervention",
    "POL_1_WindowedSlotReserve",
    "POL_2_DynamicCongestionFee",
    "POL_3_LinerPriority",
    "POL_4_ReservePortDiversion",
    "POL_5_ExtraTugPilot",
    "POL_6_VirtualArrival",
    "POL_7_SharedBerthPool",
    "POL_8_BalancedHanse"
};

static void hs_paired_stats(const double *x, const double *ctrl, uint32_t n,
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
    bool hampa = (se < HS_SE_FLOOR);
    double t_stat = (!hampa) ? (mean_d / se) : 0.0;
    double d_eff = (sd > HS_SE_FLOOR) ? (mean_d / sd) : 0.0;
    if (fabs(t_stat) > 1e3 || fabs(d_eff) > 50.0) hampa = true;

    *mean_out = mean_x;
    *diff_out = mean_d;
    *se_out = se;
    *t_out = t_stat;
    *d_out = d_eff;
    *hampa_out = hampa;
}

void hs_run_crn_sentinel_study(const HsRegistry *reg, const HsPairTable *pt,
                               HsCrnRow rows[HS_NUM_POLICIES], uint32_t *sig_cnt) {
    HsPairBitmap *bm = (HsPairBitmap *)malloc(sizeof(HsPairBitmap));
    if (!bm) return;

    double used_mat[HS_NUM_POLICIES][HS_CRN_REPS];
    for (uint32_t r = 0U; r < HS_CRN_REPS; ++r) {
        uint64_t rep_seed = hs_derive_seed(HS_MASTER_SEED, 9001ULL, (uint64_t)r);
        for (uint8_t pol = 0; pol < HS_NUM_POLICIES; ++pol) {
            HsScenarioParams sc = {
                r,
                (uint8_t)(r % 10U),
                (uint8_t)((r * 3U) % 9U),
                (uint8_t)(r % 5U),
                (uint8_t)(r % 4U),
                (uint8_t)((r + 1U) % 4U),
                pol
            };
            HsScenarioEval ev;
            hs_run_all_pairs_scenario(reg, pt, &sc, rep_seed, bm, &ev);
            used_mat[pol][r] = ev.used_ratio;
        }
    }
    free(bm);

    uint32_t sig = 0U;
    for (uint8_t pol = 0; pol < HS_NUM_POLICIES; ++pol) {
        double mean_x = 0.0, diff = 0.0, se = 0.0, t_st = 0.0, d_eff = 0.0;
        bool hampa = false;
        if (pol == 0U) {
            double s = 0.0;
            for (uint32_t r = 0U; r < HS_CRN_REPS; ++r) s += used_mat[0][r];
            mean_x = s / (double)HS_CRN_REPS;
        } else {
            hs_paired_stats(used_mat[pol], used_mat[0], HS_CRN_REPS,
                            &mean_x, &diff, &se, &t_st, &d_eff, &hampa);
        }
        double var_x = 0.0;
        for (uint32_t r = 0U; r < HS_CRN_REPS; ++r) {
            double dx = used_mat[pol][r] - mean_x;
            var_x += dx * dx;
        }
        double se_x = sqrt(var_x / (double)(HS_CRN_REPS * (HS_CRN_REPS - 1U)));

        rows[pol].policy_id = pol;
        rows[pol].policy_name = HS_POLICY_NAMES[pol];
        rows[pol].mean_used = mean_x;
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

void hs_run_locked_hypotheses(const HsRegistry *reg, const HsPairTable *pt,
                              HsHypothesisResult *h1, HsHypothesisResult *h2,
                              HsHypothesisResult *h3, HsHypothesisResult *placebo) {
    HsPairBitmap *bm = (HsPairBitmap *)malloc(sizeof(HsPairBitmap));
    if (!bm) return;

    double w0[HS_CRN_REPS], w1[HS_CRN_REPS];
    double b0[HS_CRN_REPS], b6[HS_CRN_REPS];
    double q0[HS_CRN_REPS], q2[HS_CRN_REPS];
    double p_a[HS_CRN_REPS], p_b[HS_CRN_REPS];

    for (uint32_t r = 0U; r < HS_CRN_REPS; ++r) {
        uint64_t rep_seed = hs_derive_seed(HS_MASTER_SEED, 7007ULL, (uint64_t)r);
        HsScenarioParams base = {r, (uint8_t)(r % 10U), (uint8_t)(r % 9U),
                                 (uint8_t)(r % 5U), (uint8_t)(r % 4U), (uint8_t)(r % 4U), 0U};
        HsScenarioEval ev0, ev1, ev2, ev6;

        hs_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev0);
        base.pol = 1U;
        hs_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev1);
        base.pol = 2U;
        hs_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev2);
        base.pol = 6U;
        hs_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev6);

        w0[r] = ev0.wait_mean;
        w1[r] = ev1.wait_mean;
        b0[r] = ev0.bunch_ratio;
        b6[r] = ev6.bunch_ratio;
        q0[r] = ev0.peak_queue;
        q2[r] = ev2.peak_queue;

        /* Placebo negative control: randomized null-effect label assignment on same POL_0 */
        HsScenarioParams pl_a = {r, base.dis, base.tide, base.cost, base.cap, base.prio, 0U};
        HsScenarioParams pl_b = pl_a;
        HsScenarioEval eva, evb;
        hs_run_all_pairs_scenario(reg, pt, &pl_a, rep_seed ^ 0x111ULL, bm, &eva);
        hs_run_all_pairs_scenario(reg, pt, &pl_b, rep_seed ^ 0x222ULL, bm, &evb);
        p_a[r] = eva.used_ratio;
        p_b[r] = evb.used_ratio;
    }
    free(bm);

    double m;
    h1->id = "C13a";
    h1->claim = "POL_1_WindowedSlotReserve lowers mean wait time vs POL_0";
    hs_paired_stats(w1, w0, HS_CRN_REPS, &m, &h1->diff, &h1->se, &h1->t_stat, &h1->effect_size, &h1->is_hampa);
    h1->passed = (!h1->is_hampa && h1->diff < 0.0 && h1->t_stat <= -3.0);

    h2->id = "C13b";
    h2->claim = "POL_6_VirtualArrival lowers anchorage bunching ratio vs POL_0";
    hs_paired_stats(b6, b0, HS_CRN_REPS, &m, &h2->diff, &h2->se, &h2->t_stat, &h2->effect_size, &h2->is_hampa);
    h2->passed = (!h2->is_hampa && h2->diff < 0.0 && h2->t_stat <= -3.0);

    h3->id = "C13c";
    h3->claim = "POL_2_DynamicCongestionFee lowers peak queue vs POL_0";
    hs_paired_stats(q2, q0, HS_CRN_REPS, &m, &h3->diff, &h3->se, &h3->t_stat, &h3->effect_size, &h3->is_hampa);
    h3->passed = (!h3->is_hampa && h3->diff < 0.0 && h3->t_stat <= -3.0);

    placebo->id = "C13d";
    placebo->claim = "Placebo randomized null assignment yields zero contrast";
    hs_paired_stats(p_a, p_b, HS_CRN_REPS, &m, &placebo->diff, &placebo->se,
                    &placebo->t_stat, &placebo->effect_size, &placebo->is_hampa);
    placebo->passed = (!placebo->is_hampa && fabs(placebo->t_stat) < 3.0);
}
