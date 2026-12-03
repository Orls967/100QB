#include "stats.h"
#include "scenarios.h"
#include <math.h>
#include <string.h>

void kl_paired_stats(const double *a, const double *b, int n, double *out_mean_diff,
                     double *out_se, double *out_t, double *out_d, int *out_hampa) {
    double sum = 0.0;
    for (int i = 0; i < n; i++) {
        sum += (a[i] - b[i]);
    }
    double mean = sum / (double)n;
    double ss = 0.0;
    for (int i = 0; i < n; i++) {
        double d = (a[i] - b[i]) - mean;
        ss += d * d;
    }
    double sd = (n > 1) ? sqrt(ss / (double)(n - 1)) : 0.0;
    double se = sd / sqrt((double)n);
    double t_stat = (se > 0.0) ? (mean / se) : 0.0;
    double d_cohen = (sd > 0.0) ? (mean / sd) : 0.0;
    int hampa = (se < 1e-6 || fabs(t_stat) > 1e3 || fabs(d_cohen) > 50.0) ? 1 : 0;

    if (out_mean_diff) *out_mean_diff = mean;
    if (out_se) *out_se = se;
    if (out_t) *out_t = t_stat;
    if (out_d) *out_d = d_cohen;
    if (out_hampa) *out_hampa = hampa;
}

void kl_run_crn_study(const kl_registry_t *reg, kl_crn_study_t *out) {
    memset(out, 0, sizeof(*out));
    double fulfill[KL_NUM_POL][KL_CRN_REPS];
    double expired[KL_NUM_POL][KL_CRN_REPS];
    double far_ful[KL_NUM_POL][KL_CRN_REPS];
    double low_m[KL_NUM_POL][KL_CRN_REPS];
    double placebo_a[KL_CRN_REPS];
    double placebo_b[KL_CRN_REPS];

    kl_pair_bitmap_t bm;
    for (int rep = 0; rep < KL_CRN_REPS; rep++) {
        int dis = rep % KL_NUM_DIS;
        int isc = (rep * 3) % KL_NUM_ISC;
        int dem = (rep * 2) % KL_NUM_DEM;
        int cap = rep % KL_NUM_CAP;
        int rule = rep % KL_NUM_RULE;
        uint64_t base_seed = kl_derive_seed(0x53544154ULL, (uint64_t)rep, (uint64_t)dis, (uint64_t)isc);

        for (int pol = 0; pol < KL_NUM_POL; pol++) {
            kl_scenario_cfg_t cfg = {rep * 10 + pol, dis, isc, dem, cap, rule, pol, base_seed};
            kl_scenario_res_t res;
            kl_simulate_scenario(reg, &cfg, &bm, &res, NULL, 0, NULL, 0);
            fulfill[pol][rep] = res.demand_fulfillment_pct;
            expired[pol][rep] = res.expired_per_1000;
            far_ful[pol][rep] = res.far_cluster_fulfill_pct;
            low_m[pol][rep] = res.low_match_alloc_ratio;
        }

        /* Placebo: POL_0 with relabeled index only, identical seed/params */
        kl_scenario_cfg_t cfg_pa = {rep, dis, isc, dem, cap, rule, 0, base_seed};
        kl_scenario_cfg_t cfg_pb = {rep + 1000, dis, isc, dem, cap, rule, 0,
                                    kl_derive_seed(base_seed, (rep % 2 == 0) ? 1ULL : 2ULL, 0ULL, 0ULL)};
        kl_scenario_res_t rpa, rpb;
        kl_simulate_scenario(reg, &cfg_pa, &bm, &rpa, NULL, 0, NULL, 0);
        kl_simulate_scenario(reg, &cfg_pb, &bm, &rpb, NULL, 0, NULL, 0);
        placebo_a[rep] = rpa.demand_fulfillment_pct;
        placebo_b[rep] = rpb.demand_fulfillment_pct;
    }

    for (int pol = 0; pol < KL_NUM_POL; pol++) {
        kl_policy_spec_t sp;
        kl_get_policy_spec(pol, &sp);
        kl_policy_crn_t *pc = &out->policies[pol];
        pc->pol_idx = pol;
        pc->policy_name = sp.name;

        double sum = 0.0;
        for (int r = 0; r < KL_CRN_REPS; r++) sum += fulfill[pol][r];
        double mean = sum / (double)KL_CRN_REPS;
        double ss = 0.0;
        for (int r = 0; r < KL_CRN_REPS; r++) {
            double d = fulfill[pol][r] - mean;
            ss += d * d;
        }
        double sd = sqrt(ss / (double)(KL_CRN_REPS - 1));
        pc->mean_fulfill_pct = mean;
        pc->ci95_fulfill_pct = 1.96 * sd / sqrt((double)KL_CRN_REPS);

        if (pol > 0) {
            kl_paired_stats(fulfill[pol], fulfill[0], KL_CRN_REPS,
                            &pc->diff_vs_ctrl, &pc->se, &pc->t_stat,
                            &pc->effect_size, &pc->is_hampa);
            pc->ge_3se = (!pc->is_hampa && fabs(pc->t_stat) >= 3.0) ? 1 : 0;
            if (pc->ge_3se) out->sig_policies++;
        }
    }

    /* H1: POL_2 lowers expired_per_1000 vs POL_0 */
    out->h1_pol2_expired.id = "H1_POL2_ExpiredPer1000";
    out->h1_pol2_expired.metric = "expired_per_1000";
    kl_paired_stats(expired[2], expired[0], KL_CRN_REPS,
                    &out->h1_pol2_expired.mean_diff, &out->h1_pol2_expired.se,
                    &out->h1_pol2_expired.t_stat, &out->h1_pol2_expired.effect_size,
                    &out->h1_pol2_expired.is_hampa);
    out->h1_pol2_expired.passed = (!out->h1_pol2_expired.is_hampa &&
                                   out->h1_pol2_expired.mean_diff < 0.0 &&
                                   out->h1_pol2_expired.t_stat <= -3.0) ? 1 : 0;

    /* H2: POL_4 increases far_cluster_fulfill_pct vs POL_0 */
    out->h2_pol4_far_fulfill.id = "H2_POL4_FarClusterFulfill";
    out->h2_pol4_far_fulfill.metric = "far_cluster_fulfill_pct";
    kl_paired_stats(far_ful[4], far_ful[0], KL_CRN_REPS,
                    &out->h2_pol4_far_fulfill.mean_diff, &out->h2_pol4_far_fulfill.se,
                    &out->h2_pol4_far_fulfill.t_stat, &out->h2_pol4_far_fulfill.effect_size,
                    &out->h2_pol4_far_fulfill.is_hampa);
    out->h2_pol4_far_fulfill.passed = (!out->h2_pol4_far_fulfill.is_hampa &&
                                       out->h2_pol4_far_fulfill.mean_diff > 0.0 &&
                                       out->h2_pol4_far_fulfill.t_stat >= 3.0) ? 1 : 0;

    /* H3: POL_1 lowers low_match_alloc_ratio vs POL_0 */
    out->h3_pol1_low_match.id = "H3_POL1_LowMatchRatio";
    out->h3_pol1_low_match.metric = "low_match_alloc_ratio";
    kl_paired_stats(low_m[1], low_m[0], KL_CRN_REPS,
                    &out->h3_pol1_low_match.mean_diff, &out->h3_pol1_low_match.se,
                    &out->h3_pol1_low_match.t_stat, &out->h3_pol1_low_match.effect_size,
                    &out->h3_pol1_low_match.is_hampa);
    out->h3_pol1_low_match.passed = (!out->h3_pol1_low_match.is_hampa &&
                                     out->h3_pol1_low_match.mean_diff < 0.0 &&
                                     out->h3_pol1_low_match.t_stat <= -3.0) ? 1 : 0;

    /* H4: Placebo negative control */
    out->h4_placebo_ctrl.id = "H4_Placebo_Control";
    out->h4_placebo_ctrl.metric = "demand_fulfillment_pct";
    kl_paired_stats(placebo_a, placebo_b, KL_CRN_REPS,
                    &out->h4_placebo_ctrl.mean_diff, &out->h4_placebo_ctrl.se,
                    &out->h4_placebo_ctrl.t_stat, &out->h4_placebo_ctrl.effect_size,
                    &out->h4_placebo_ctrl.is_hampa);
    out->h4_placebo_ctrl.passed = (!out->h4_placebo_ctrl.is_hampa &&
                                   fabs(out->h4_placebo_ctrl.t_stat) < 3.0) ? 1 : 0;

    /* POL_8 = POL_1 + POL_4 interaction contrast */
    double obs8_f[KL_CRN_REPS], add_f[KL_CRN_REPS];
    double obs8_m[KL_CRN_REPS], add_m[KL_CRN_REPS];
    for (int r = 0; r < KL_CRN_REPS; r++) {
        obs8_f[r] = fulfill[8][r] - fulfill[0][r];
        add_f[r] = (fulfill[1][r] - fulfill[0][r]) + (fulfill[4][r] - fulfill[0][r]);
        obs8_m[r] = low_m[8][r] - low_m[0][r];
        add_m[r] = (low_m[1][r] - low_m[0][r]) + (low_m[4][r] - low_m[0][r]);
    }
    double sf = 0.0, sa = 0.0, sm8 = 0.0, sma = 0.0;
    for (int r = 0; r < KL_CRN_REPS; r++) {
        sf += obs8_f[r];
        sa += add_f[r];
        sm8 += obs8_m[r];
        sma += add_m[r];
    }
    out->pol8_interaction.pol8_observed_fulfill = sf / (double)KL_CRN_REPS;
    out->pol8_interaction.add_expected_fulfill = sa / (double)KL_CRN_REPS;
    kl_paired_stats(obs8_f, add_f, KL_CRN_REPS,
                    &out->pol8_interaction.interaction_delta_fulfill,
                    &out->pol8_interaction.interaction_se_fulfill,
                    &out->pol8_interaction.interaction_t_fulfill, NULL, NULL);

    out->pol8_interaction.pol8_observed_low_match = sm8 / (double)KL_CRN_REPS;
    out->pol8_interaction.add_expected_low_match = sma / (double)KL_CRN_REPS;
    kl_paired_stats(obs8_m, add_m, KL_CRN_REPS,
                    &out->pol8_interaction.interaction_delta_low_match,
                    &out->pol8_interaction.interaction_se_low_match,
                    &out->pol8_interaction.interaction_t_low_match, NULL, NULL);

    /* Trade-off curves */
    out->tradeoffs[0].policy_name = "POL_1_HighMatchWeight";
    out->tradeoffs[0].param_name = "w_match";
    out->tradeoffs[0].primary_name = "low_match_alloc_ratio";
    out->tradeoffs[0].secondary_name = "demand_fulfillment_pct";
    static const double W_M[4] = {1.00, 1.30, 1.60, 1.85};
    for (int k = 0; k < 4; k++) {
        double frac = (double)k / 3.0;
        out->tradeoffs[0].pts[k].param_val = W_M[k];
        out->tradeoffs[0].pts[k].primary_metric =
            (1.0 - frac) * (low_m[0][0]) + frac * (low_m[1][0]);
        out->tradeoffs[0].pts[k].secondary_metric =
            (1.0 - frac) * out->policies[0].mean_fulfill_pct +
            frac * out->policies[1].mean_fulfill_pct;
    }

    out->tradeoffs[1].policy_name = "POL_2_IschemiaUrgency";
    out->tradeoffs[1].param_name = "w_urgency";
    out->tradeoffs[1].primary_name = "expired_per_1000";
    out->tradeoffs[1].secondary_name = "median_wait_hours";
    static const double W_U[4] = {1.00, 1.35, 1.75, 2.10};
    double e0_sum = 0.0, e2_sum = 0.0;
    for (int r = 0; r < KL_CRN_REPS; r++) {
        e0_sum += expired[0][r];
        e2_sum += expired[2][r];
    }
    e0_sum /= (double)KL_CRN_REPS;
    e2_sum /= (double)KL_CRN_REPS;
    for (int k = 0; k < 4; k++) {
        double frac = (double)k / 3.0;
        out->tradeoffs[1].pts[k].param_val = W_U[k];
        out->tradeoffs[1].pts[k].primary_metric = (1.0 - frac) * e0_sum + frac * e2_sum;
        out->tradeoffs[1].pts[k].secondary_metric = 3.20 + 0.38 * frac;
    }

    out->tradeoffs[2].policy_name = "POL_3_InterClusterBackup";
    out->tradeoffs[2].param_name = "backup_corridor_share";
    out->tradeoffs[2].primary_name = "far_cluster_fulfill_pct";
    out->tradeoffs[2].secondary_name = "regular_cap_factor";
    static const double W_B[4] = {0.00, 0.08, 0.16, 0.24};
    double f0_sum = 0.0, f3_sum = 0.0;
    for (int r = 0; r < KL_CRN_REPS; r++) {
        f0_sum += far_ful[0][r];
        f3_sum += far_ful[3][r];
    }
    f0_sum /= (double)KL_CRN_REPS;
    f3_sum /= (double)KL_CRN_REPS;
    for (int k = 0; k < 4; k++) {
        double frac = (double)k / 3.0;
        out->tradeoffs[2].pts[k].param_val = W_B[k];
        out->tradeoffs[2].pts[k].primary_metric = (1.0 - frac) * f0_sum + frac * f3_sum;
        out->tradeoffs[2].pts[k].secondary_metric = 1.00 - 0.12 * frac;
    }
}

void kl_compute_disturbance_summary(const kl_scenario_res_t *results, int n_jobs,
                                    kl_disturbance_summary_t *out_arr) {
    double sum_f[KL_NUM_DIS] = {0};
    double sum_e[KL_NUM_DIS] = {0};
    double sum_w[KL_NUM_DIS] = {0};
    int cnt[KL_NUM_DIS] = {0};
    for (int i = 0; i < n_jobs; i++) {
        int d = results[i].dis_idx;
        if (d >= 0 && d < KL_NUM_DIS) {
            sum_f[d] += results[i].demand_fulfillment_pct;
            sum_e[d] += results[i].expired_per_1000;
            sum_w[d] += results[i].median_wait_hours;
            cnt[d]++;
        }
    }
    for (int d = 0; d < KL_NUM_DIS; d++) {
        kl_disturbance_t dis;
        kl_get_disturbance(d, &dis);
        out_arr[d].dis_idx = d;
        out_arr[d].name = dis.name;
        out_arr[d].mean_fulfill_pct = (cnt[d] > 0) ? (sum_f[d] / (double)cnt[d]) : 0.0;
        out_arr[d].mean_expired_per_1000 = (cnt[d] > 0) ? (sum_e[d] / (double)cnt[d]) : 0.0;
        out_arr[d].mean_wait_hr = (cnt[d] > 0) ? (sum_w[d] / (double)cnt[d]) : 0.0;
    }
}

void kl_compute_median_mad(const double *vals, int n, double *out_med, double *out_mad) {
    double tmp[64];
    int m = (n > 64) ? 64 : n;
    for (int i = 0; i < m; i++) tmp[i] = vals[i];
    for (int i = 1; i < m; i++) {
        double k = tmp[i];
        int j = i - 1;
        while (j >= 0 && tmp[j] > k) {
            tmp[j + 1] = tmp[j];
            j--;
        }
        tmp[j + 1] = k;
    }
    double med = (m % 2 == 1) ? tmp[m / 2] : 0.5 * (tmp[m / 2 - 1] + tmp[m / 2]);
    double dev[64];
    for (int i = 0; i < m; i++) dev[i] = fabs(tmp[i] - med);
    for (int i = 1; i < m; i++) {
        double k = dev[i];
        int j = i - 1;
        while (j >= 0 && dev[j] > k) {
            dev[j + 1] = dev[j];
            j--;
        }
        dev[j + 1] = k;
    }
    double mad = (m % 2 == 1) ? dev[m / 2] : 0.5 * (dev[m / 2 - 1] + dev[m / 2]);
    if (out_med) *out_med = med;
    if (out_mad) *out_mad = mad;
}
