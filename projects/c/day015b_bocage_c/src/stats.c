#include "stats.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>

static const char *BC_POLICY_NAMES[BC_NUM_POLICIES] = {
    "POL_0_NoIntervention",
    "POL_1_RotatingBloomStrips",
    "POL_2_ScheduledColonyLease",
    "POL_3_PesticideFreeZones",
    "POL_4_CoordinatedHiveRoutes",
    "POL_5_SharedWinterShelters",
    "POL_6_DiseaseQuarantineMonitor",
    "POL_7_PollinatorDiversification",
    "POL_8_BalancedBocage"
};

static void bc_paired_stats(const double *x, const double *ctrl, uint32_t n,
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
    bool hampa = (se < BC_SE_FLOOR);
    double t_stat = (!hampa) ? (mean_d / se) : 0.0;
    double d_eff = (sd > BC_SE_FLOOR) ? (mean_d / sd) : 0.0;
    if (fabs(t_stat) > 1e3 || fabs(d_eff) > 50.0) hampa = true;

    *mean_out = mean_x;
    *diff_out = mean_d;
    *se_out = se;
    *t_out = t_stat;
    *d_out = d_eff;
    *hampa_out = hampa;
}

void bc_run_crn_sentinel_study(const BcRegistry *reg, const BcPairTable *pt,
                               BcCrnRow rows[BC_NUM_POLICIES], uint32_t *sig_cnt) {
    BcPairBitmap *bm = (BcPairBitmap *)malloc(sizeof(BcPairBitmap));
    if (!bm) return;

    double srv_mat[BC_NUM_POLICIES][BC_CRN_REPS];
    for (uint32_t r = 0U; r < BC_CRN_REPS; ++r) {
        uint64_t rep_seed = bc_derive_seed(BC_MASTER_SEED, 9001ULL, (uint64_t)r);
        for (uint8_t pol = 0; pol < BC_NUM_POLICIES; ++pol) {
            BcScenarioParams sc = {
                r,
                (uint8_t)(r % 10U),
                (uint8_t)((r * 3U) % 9U),
                (uint8_t)(r % 5U),
                (uint8_t)(r % 4U),
                (uint8_t)((r + 1U) % 4U),
                pol
            };
            BcScenarioEval ev;
            bc_run_all_pairs_scenario(reg, pt, &sc, rep_seed, bm, &ev);
            srv_mat[pol][r] = ev.served_ratio;
        }
    }
    free(bm);

    uint32_t sig = 0U;
    for (uint8_t pol = 0; pol < BC_NUM_POLICIES; ++pol) {
        double mean_x = 0.0, diff = 0.0, se = 0.0, t_st = 0.0, d_eff = 0.0;
        bool hampa = false;
        if (pol == 0U) {
            double s = 0.0;
            for (uint32_t r = 0U; r < BC_CRN_REPS; ++r) s += srv_mat[0][r];
            mean_x = s / (double)BC_CRN_REPS;
        } else {
            bc_paired_stats(srv_mat[pol], srv_mat[0], BC_CRN_REPS,
                            &mean_x, &diff, &se, &t_st, &d_eff, &hampa);
        }
        double var_x = 0.0;
        for (uint32_t r = 0U; r < BC_CRN_REPS; ++r) {
            double dx = srv_mat[pol][r] - mean_x;
            var_x += dx * dx;
        }
        double se_x = sqrt(var_x / (double)(BC_CRN_REPS * (BC_CRN_REPS - 1U)));

        rows[pol].policy_id = pol;
        rows[pol].policy_name = BC_POLICY_NAMES[pol];
        rows[pol].mean_served = mean_x;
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

void bc_run_locked_hypotheses(const BcRegistry *reg, const BcPairTable *pt,
                              BcHypothesisResult *h1, BcHypothesisResult *h2,
                              BcHypothesisResult *h3, BcHypothesisResult *placebo) {
    BcPairBitmap *bm = (BcPairBitmap *)malloc(sizeof(BcPairBitmap));
    if (!bm) return;

    double g0[BC_CRN_REPS], g1[BC_CRN_REPS];
    double m0[BC_CRN_REPS], m3[BC_CRN_REPS];
    double d0[BC_CRN_REPS], d4[BC_CRN_REPS];
    double p_a[BC_CRN_REPS], p_b[BC_CRN_REPS];

    for (uint32_t r = 0U; r < BC_CRN_REPS; ++r) {
        uint64_t rep_seed = bc_derive_seed(BC_MASTER_SEED, 7007ULL, (uint64_t)r);
        BcScenarioParams base = {r, (uint8_t)(r % 10U), (uint8_t)(r % 9U),
                                 (uint8_t)(r % 5U), (uint8_t)(r % 4U), (uint8_t)(r % 4U), 0U};
        BcScenarioEval ev0, ev1, ev3, ev4;

        bc_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev0);
        base.pol = 1U;
        bc_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev1);
        base.pol = 3U;
        bc_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev3);
        base.pol = 4U;
        bc_run_all_pairs_scenario(reg, pt, &base, rep_seed, bm, &ev4);

        g0[r] = ev0.nectar_gap_mean;
        g1[r] = ev1.nectar_gap_mean;
        m0[r] = ev0.mortality_rate;
        m3[r] = ev3.mortality_rate;
        d0[r] = ev0.excess_density_ratio;
        d4[r] = ev4.excess_density_ratio;

        BcScenarioParams pl_a = {r, base.dis, base.phen, base.cost, base.cap, base.route, 0U};
        BcScenarioParams pl_b = pl_a;
        BcScenarioEval eva, evb;
        bc_run_all_pairs_scenario(reg, pt, &pl_a, rep_seed ^ 0x111ULL, bm, &eva);
        bc_run_all_pairs_scenario(reg, pt, &pl_b, rep_seed ^ 0x222ULL, bm, &evb);
        p_a[r] = eva.served_ratio;
        p_b[r] = evb.served_ratio;
    }
    free(bm);

    double m;
    h1->id = "C13a";
    h1->claim = "POL_1_RotatingBloomStrips lowers nectar gap days per block vs POL_0";
    bc_paired_stats(g1, g0, BC_CRN_REPS, &m, &h1->diff, &h1->se, &h1->t_stat, &h1->effect_size, &h1->is_hampa);
    h1->passed = (!h1->is_hampa && h1->diff < 0.0 && h1->t_stat <= -3.0);

    h2->id = "C13b";
    h2->claim = "POL_3_PesticideFreeZones lowers colony mortality rate vs POL_0";
    bc_paired_stats(m3, m0, BC_CRN_REPS, &m, &h2->diff, &h2->se, &h2->t_stat, &h2->effect_size, &h2->is_hampa);
    h2->passed = (!h2->is_hampa && h2->diff < 0.0 && h2->t_stat <= -3.0);

    h3->id = "C13c";
    h3->claim = "POL_4_CoordinatedHiveRoutes lowers excess hive density ratio vs POL_0";
    bc_paired_stats(d4, d0, BC_CRN_REPS, &m, &h3->diff, &h3->se, &h3->t_stat, &h3->effect_size, &h3->is_hampa);
    h3->passed = (!h3->is_hampa && h3->diff < 0.0 && h3->t_stat <= -3.0);

    placebo->id = "C13d";
    placebo->claim = "Placebo randomized null assignment yields zero contrast";
    bc_paired_stats(p_a, p_b, BC_CRN_REPS, &m, &placebo->diff, &placebo->se,
                    &placebo->t_stat, &placebo->effect_size, &placebo->is_hampa);
    placebo->passed = (!placebo->is_hampa && fabs(placebo->t_stat) < 3.0);
}
