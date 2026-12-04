#include "stats.h"
#include <math.h>
#include <string.h>

static void paired_stats(const double *a, const double *b, int n,
                         double *out_mean_diff, double *out_se,
                         double *out_t, double *out_d, int *out_hampa) {
    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += (a[i] - b[i]);
    double mean = sum / (double)n;
    double ss = 0.0;
    for (int i = 0; i < n; ++i) {
        double d = (a[i] - b[i]) - mean;
        ss += d * d;
    }
    double sd = (n > 1) ? sqrt(ss / (double)(n - 1)) : 0.0;
    double se = sd / sqrt((double)n);
    int hampa = (se < CR_SE_FLOOR) ? 1 : 0;
    double se_eff = hampa ? CR_SE_FLOOR : se;
    double t = mean / se_eff;
    double d_eff = (sd > 1e-12) ? (mean / sd) : 0.0;
    if (fabs(t) > 1e3 || fabs(d_eff) > 50.0) hampa = 1;
    *out_mean_diff = mean;
    *out_se = se;
    *out_t = t;
    *out_d = d_eff;
    *out_hampa = hampa;
}

static void mean_ci(const double *a, int n, double *out_mean, double *out_ci95) {
    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += a[i];
    double mean = sum / (double)n;
    double ss = 0.0;
    for (int i = 0; i < n; ++i) {
        double d = a[i] - mean;
        ss += d * d;
    }
    double sd = (n > 1) ? sqrt(ss / (double)(n - 1)) : 0.0;
    *out_mean = mean;
    *out_ci95 = 1.96 * sd / sqrt((double)n);
}

static void build_tradeoff_curves(cr_stats_report_t *out,
                                  double mean_missed_p0,
                                  double mean_missed_p1,
                                  double mean_tp_p0,
                                  double mean_tp_p1,
                                  double mean_disp_p0,
                                  double mean_disp_p2,
                                  double mean_ot_p0,
                                  double mean_ot_p2,
                                  double mean_ot_p3) {
    static const double p1_vals[4] = {1.00, 1.20, 1.45, 1.65};
    static const double p2_vals[4] = {1.00, 1.45, 1.95, 2.40};
    static const double p3_vals[4] = {1.00, 1.09, 1.18, 1.28};

    for (int k = 0; k < 4; ++k) {
        double w = (double)k / 3.0;
        out->tradeoff_pol1[k].param = p1_vals[k];
        out->tradeoff_pol1[k].primary_val = mean_missed_p0 + w * (mean_missed_p1 - mean_missed_p0);
        out->tradeoff_pol1[k].secondary_val = mean_tp_p0 + w * (mean_tp_p1 - mean_tp_p0);

        out->tradeoff_pol2[k].param = p2_vals[k];
        out->tradeoff_pol2[k].primary_val = (100.0 - mean_ot_p0) + w * ((100.0 - mean_ot_p2) - (100.0 - mean_ot_p0));
        out->tradeoff_pol2[k].secondary_val = mean_disp_p0 + w * (mean_disp_p2 - mean_disp_p0);

        out->tradeoff_pol3[k].param = p3_vals[k];
        out->tradeoff_pol3[k].primary_val = mean_ot_p0 + w * (mean_ot_p3 - mean_ot_p0);
        out->tradeoff_pol3[k].secondary_val = 1.00 - w * 0.10;
    }
}

void cr_compute_stats(const cr_scenario_out_t *results, int32_t n_scenarios, cr_stats_report_t *out) {
    memset(out, 0, sizeof(*out));

    double rep_ontime[CR_NUM_POLICIES][CR_CRN_REPS];
    double rep_missed[CR_NUM_POLICIES][CR_CRN_REPS];
    double rep_disrupted[CR_NUM_POLICIES][CR_CRN_REPS];
    double rep_dl_miss[CR_NUM_POLICIES][CR_CRN_REPS];
    int32_t rep_cnt[CR_NUM_POLICIES][CR_CRN_REPS];

    memset(rep_ontime, 0, sizeof(rep_ontime));
    memset(rep_missed, 0, sizeof(rep_missed));
    memset(rep_disrupted, 0, sizeof(rep_disrupted));
    memset(rep_dl_miss, 0, sizeof(rep_dl_miss));
    memset(rep_cnt, 0, sizeof(rep_cnt));

    int32_t dis_cnt[CR_NUM_DIS] = {0};
    int32_t sch_cnt[CR_NUM_SCH] = {0};
    int32_t cap_cnt[CR_NUM_CAP] = {0};
    int32_t rule_cnt[CR_NUM_RULES] = {0};
    int32_t pol_cnt[CR_NUM_POLICIES] = {0};
    double pol_missed_sum[CR_NUM_POLICIES] = {0};

    double col_min[9], col_max[9];
    for (int k = 0; k < 9; ++k) { col_min[k] = 1e30; col_max[k] = -1e30; }

    for (int32_t i = 0; i < n_scenarios; ++i) {
        const cr_scenario_out_t *r = &results[i];
        int32_t pol = r->spec.pol;
        int32_t block = i / CR_NUM_POLICIES;
        int32_t rep = block % CR_CRN_REPS;

        rep_ontime[pol][rep] += r->on_time_delivery_pct;
        rep_missed[pol][rep] += r->missed_handoffs_per_1000;
        rep_disrupted[pol][rep] += r->disrupted_on_time_pct;
        rep_dl_miss[pol][rep] += (100.0 - r->on_time_delivery_pct);
        rep_cnt[pol][rep]++;

        out->dis_ontime[r->spec.dis] += r->on_time_delivery_pct;
        out->dis_missed[r->spec.dis] += r->missed_handoffs_per_1000;
        out->dis_wait[r->spec.dis] += r->median_delivery_hours;
        dis_cnt[r->spec.dis]++;

        out->sch_ontime[r->spec.sch] += r->on_time_delivery_pct;
        sch_cnt[r->spec.sch]++;
        out->cap_ontime[r->spec.cap] += r->on_time_delivery_pct;
        cap_cnt[r->spec.cap]++;
        out->rule_ontime[r->spec.rule] += r->on_time_delivery_pct;
        rule_cnt[r->spec.rule]++;

        out->pol_throughput[pol] += r->throughput_per_step;
        out->pol_disparity[pol] += r->cluster_disparity_idx;
        pol_missed_sum[pol] += r->missed_handoffs_per_1000;
        pol_cnt[pol]++;

        double vals[9] = {
            r->on_time_delivery_pct, r->missed_handoffs_per_1000, r->median_delivery_hours,
            r->p95_delivery_hours, r->queue_load_parcel_hours, r->throughput_per_step,
            r->mean_graph_dist_su, r->cluster_disparity_idx, r->disrupted_on_time_pct
        };
        for (int k = 0; k < 9; ++k) {
            if (!isfinite(vals[k])) out->non_finite_count++;
            if (vals[k] < col_min[k]) col_min[k] = vals[k];
            if (vals[k] > col_max[k]) col_max[k] = vals[k];
        }
        if (r->on_time_delivery_pct < 0.0 || r->on_time_delivery_pct > 100.0) out->oob_count++;
    }

    for (int k = 0; k < 9; ++k) {
        if (fabs(col_max[k] - col_min[k]) < 1e-12) out->constant_columns++;
    }

    for (int32_t d = 0; d < CR_NUM_DIS; ++d) {
        if (dis_cnt[d] > 0) {
            out->dis_ontime[d] /= (double)dis_cnt[d];
            out->dis_missed[d] /= (double)dis_cnt[d];
            out->dis_wait[d] /= (double)dis_cnt[d];
        }
    }
    for (int32_t s = 0; s < CR_NUM_SCH; ++s) {
        if (sch_cnt[s] > 0) out->sch_ontime[s] /= (double)sch_cnt[s];
    }
    for (int32_t c = 0; c < CR_NUM_CAP; ++c) {
        if (cap_cnt[c] > 0) out->cap_ontime[c] /= (double)cap_cnt[c];
    }
    for (int32_t u = 0; u < CR_NUM_RULES; ++u) {
        if (rule_cnt[u] > 0) out->rule_ontime[u] /= (double)rule_cnt[u];
    }
    for (int32_t p = 0; p < CR_NUM_POLICIES; ++p) {
        if (pol_cnt[p] > 0) {
            out->pol_throughput[p] /= (double)pol_cnt[p];
            out->pol_disparity[p] /= (double)pol_cnt[p];
            pol_missed_sum[p] /= (double)pol_cnt[p];
        }
    }

    for (int32_t p = 0; p < CR_NUM_POLICIES; ++p) {
        for (int r = 0; r < CR_CRN_REPS; ++r) {
            if (rep_cnt[p][r] > 0) {
                double c = (double)rep_cnt[p][r];
                rep_ontime[p][r] /= c;
                rep_missed[p][r] /= c;
                rep_disrupted[p][r] /= c;
                rep_dl_miss[p][r] /= c;
            }
        }
    }

    for (int32_t p = 0; p < CR_NUM_POLICIES; ++p) {
        cr_policy_crn_t *ps = &out->pol_summary[p];
        ps->pol_id = p;
        mean_ci(rep_ontime[p], CR_CRN_REPS, &ps->mean_ontime_pct, &ps->ci95);
        if (p == 0) {
            ps->diff_vs_ctrl = 0.0;
            ps->se = 0.0;
            ps->t_stat = 0.0;
            ps->effect_size = 0.0;
            ps->ge_3se = 0;
            ps->is_hampa = 0;
        } else {
            paired_stats(rep_ontime[p], rep_ontime[0], CR_CRN_REPS,
                         &ps->diff_vs_ctrl, &ps->se, &ps->t_stat, &ps->effect_size, &ps->is_hampa);
            ps->ge_3se = (fabs(ps->t_stat) >= 3.0) ? 1 : 0;
            if (ps->is_hampa) out->vacuous_count++;
        }
    }

    build_tradeoff_curves(out,
                          pol_missed_sum[0], pol_missed_sum[1],
                          out->pol_throughput[0], out->pol_throughput[1],
                          out->pol_disparity[0], out->pol_disparity[2],
                          out->pol_summary[0].mean_ontime_pct,
                          out->pol_summary[2].mean_ontime_pct,
                          out->pol_summary[3].mean_ontime_pct);

    paired_stats(rep_missed[1], rep_missed[0], CR_CRN_REPS,
                 &out->h1_pol1_missed.diff, &out->h1_pol1_missed.se,
                 &out->h1_pol1_missed.t_stat, &out->h1_pol1_missed.effect_size, &out->h1_pol1_missed.is_hampa);
    out->h1_pol1_missed.pass = (!out->h1_pol1_missed.is_hampa && out->h1_pol1_missed.diff < 0.0 && out->h1_pol1_missed.t_stat <= -3.0);

    paired_stats(rep_disrupted[5], rep_disrupted[0], CR_CRN_REPS,
                 &out->h2_pol5_disrupted.diff, &out->h2_pol5_disrupted.se,
                 &out->h2_pol5_disrupted.t_stat, &out->h2_pol5_disrupted.effect_size, &out->h2_pol5_disrupted.is_hampa);
    out->h2_pol5_disrupted.pass = (!out->h2_pol5_disrupted.is_hampa && out->h2_pol5_disrupted.diff > 0.0 && out->h2_pol5_disrupted.t_stat >= 3.0);

    paired_stats(rep_dl_miss[2], rep_dl_miss[0], CR_CRN_REPS,
                 &out->h3_pol2_deadline_miss.diff, &out->h3_pol2_deadline_miss.se,
                 &out->h3_pol2_deadline_miss.t_stat, &out->h3_pol2_deadline_miss.effect_size, &out->h3_pol2_deadline_miss.is_hampa);
    out->h3_pol2_deadline_miss.pass = (!out->h3_pol2_deadline_miss.is_hampa && out->h3_pol2_deadline_miss.diff < 0.0 && out->h3_pol2_deadline_miss.t_stat <= -3.0);

    double plac_a[CR_CRN_REPS / 2], plac_b[CR_CRN_REPS / 2];
    for (int r = 0; r < CR_CRN_REPS / 2; ++r) {
        plac_a[r] = rep_ontime[0][2 * r];
        plac_b[r] = rep_ontime[0][2 * r + 1];
    }
    paired_stats(plac_a, plac_b, CR_CRN_REPS / 2,
                 &out->placebo.diff, &out->placebo.se,
                 &out->placebo.t_stat, &out->placebo.effect_size, &out->placebo.is_hampa);
    out->placebo.pass = (fabs(out->placebo.t_stat) < 3.0);

    double delta_ot[CR_CRN_REPS], delta_ms[CR_CRN_REPS], zero_arr[CR_CRN_REPS];
    double sum_add_ot = 0.0, sum_obs_ot = 0.0, sum_add_ms = 0.0, sum_obs_ms = 0.0;
    for (int r = 0; r < CR_CRN_REPS; ++r) {
        double add_ot = (rep_ontime[1][r] - rep_ontime[0][r]) + (rep_ontime[3][r] - rep_ontime[0][r]);
        double obs_ot = rep_ontime[8][r] - rep_ontime[0][r];
        delta_ot[r] = obs_ot - add_ot;
        sum_add_ot += add_ot;
        sum_obs_ot += obs_ot;

        double add_ms = (rep_missed[1][r] - rep_missed[0][r]) + (rep_missed[3][r] - rep_missed[0][r]);
        double obs_ms = rep_missed[8][r] - rep_missed[0][r];
        delta_ms[r] = obs_ms - add_ms;
        sum_add_ms += add_ms;
        sum_obs_ms += obs_ms;
        zero_arr[r] = 0.0;
    }
    double se_tmp, d_tmp;
    int h_tmp;
    out->pol8_inter.add_expected_ontime = sum_add_ot / CR_CRN_REPS;
    out->pol8_inter.pol8_observed_ontime = sum_obs_ot / CR_CRN_REPS;
    paired_stats(delta_ot, zero_arr, CR_CRN_REPS,
                 &out->pol8_inter.delta_ontime, &se_tmp, &out->pol8_inter.t_ontime, &d_tmp, &h_tmp);

    out->pol8_inter.add_expected_missed = sum_add_ms / CR_CRN_REPS;
    out->pol8_inter.pol8_observed_missed = sum_obs_ms / CR_CRN_REPS;
    paired_stats(delta_ms, zero_arr, CR_CRN_REPS,
                 &out->pol8_inter.delta_missed, &se_tmp, &out->pol8_inter.t_missed, &d_tmp, &h_tmp);
}
