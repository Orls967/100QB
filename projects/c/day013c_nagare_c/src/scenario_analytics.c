#include "scenario_analytics.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void accumulate_dp_grid(const NgScenarioBatch *batch,
                               double sum_dp[NG_NUM_DISRUPTIONS][NG_NUM_POLICIES],
                               int cnt_dp[NG_NUM_DISRUPTIONS][NG_NUM_POLICIES]) {
    for (int i = 0; i < batch->num_rows; ++i) {
        const NgScenarioRow *r = &batch->rows[i];
        if (r->disruption < NG_NUM_DISRUPTIONS && r->policy < NG_NUM_POLICIES) {
            sum_dp[r->disruption][r->policy] += r->settled_ratio;
            cnt_dp[r->disruption][r->policy]++;
        }
    }
}

static void compute_quality_cliff(const NgScenarioBatch *batch, NgFactorialAnalytics *out) {
    double q_sum[NG_NUM_QUALITIES] = {0};
    int q_cnt[NG_NUM_QUALITIES] = {0};
    for (int i = 0; i < batch->num_rows; ++i) {
        const NgScenarioRow *r = &batch->rows[i];
        if (r->quality < NG_NUM_QUALITIES) {
            q_sum[r->quality] += r->settled_ratio;
            q_cnt[r->quality]++;
        }
    }
    double q_mean[NG_NUM_QUALITIES] = {0};
    for (int q = 0; q < NG_NUM_QUALITIES; ++q) {
        q_mean[q] = (q_cnt[q] > 0) ? (q_sum[q] / (double)q_cnt[q]) : 0.0;
    }
    double worst_drop = 0.0;
    int cliff = 0;
    for (int q = 0; q < NG_NUM_QUALITIES - 1; ++q) {
        double slope = q_mean[q + 1] - q_mean[q];
        out->quality_slope[q] = slope;
        if (slope < worst_drop) {
            worst_drop = slope;
            cliff = q + 1;
        }
    }
    out->quality_cliff_idx = cliff;
}

static void compute_capacity_saturation(const NgScenarioBatch *batch, NgFactorialAnalytics *out) {
    double k_sum[NG_NUM_CAPACITIES] = {0};
    int k_cnt[NG_NUM_CAPACITIES] = {0};
    for (int i = 0; i < batch->num_rows; ++i) {
        const NgScenarioRow *r = &batch->rows[i];
        if (r->capacity < NG_NUM_CAPACITIES) {
            k_sum[r->capacity] += r->settled_ratio;
            k_cnt[r->capacity]++;
        }
    }
    for (int k = 0; k < NG_NUM_CAPACITIES; ++k) {
        out->capacity_saturation[k] = (k_cnt[k] > 0) ? (k_sum[k] / (double)k_cnt[k]) : 0.0;
    }
}

static void compute_contract_and_funding(const NgScenarioBatch *batch, NgFactorialAnalytics *out) {
    double m_sum[NG_NUM_CONTRACTS] = {0};
    int m_cnt[NG_NUM_CONTRACTS] = {0};
    double f_sum[NG_NUM_FUNDING] = {0};
    int f_cnt[NG_NUM_FUNDING] = {0};
    for (int i = 0; i < batch->num_rows; ++i) {
        const NgScenarioRow *r = &batch->rows[i];
        if (r->contract < NG_NUM_CONTRACTS) {
            m_sum[r->contract] += r->netted_ratio;
            m_cnt[r->contract]++;
        }
        if (r->funding < NG_NUM_FUNDING) {
            f_sum[r->funding] += r->lost_ratio;
            f_cnt[r->funding]++;
        }
    }
    for (int m = 0; m < NG_NUM_CONTRACTS; ++m) {
        out->contract_netting_lift[m] = (m_cnt[m] > 0) ? (m_sum[m] / (double)m_cnt[m]) : 0.0;
    }
    for (int f = 0; f < NG_NUM_FUNDING; ++f) {
        out->funding_drag[f] = (f_cnt[f] > 0) ? (f_sum[f] / (double)f_cnt[f]) : 0.0;
    }
}

void ng_scenario_analytics_compute(const NgScenarioBatch *batch, NgFactorialAnalytics *out) {
    memset(out, 0, sizeof(*out));
    double sum_dp[NG_NUM_DISRUPTIONS][NG_NUM_POLICIES];
    int cnt_dp[NG_NUM_DISRUPTIONS][NG_NUM_POLICIES];
    memset(sum_dp, 0, sizeof(sum_dp));
    memset(cnt_dp, 0, sizeof(cnt_dp));

    accumulate_dp_grid(batch, sum_dp, cnt_dp);

    double pol_tot[NG_NUM_POLICIES] = {0};
    double dis_tot[NG_NUM_DISRUPTIONS] = {0};

    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        double base_p0 = (cnt_dp[d][0] > 0) ? (sum_dp[d][0] / (double)cnt_dp[d][0]) : 0.0;
        for (int p = 0; p < NG_NUM_POLICIES; ++p) {
            double mean_dp = (cnt_dp[d][p] > 0) ? (sum_dp[d][p] / (double)cnt_dp[d][p]) : 0.0;
            out->synergy[d][p] = mean_dp - base_p0;
            pol_tot[p] += mean_dp;
            dis_tot[d] += mean_dp;
        }
    }

    int best_p = 0;
    for (int p = 1; p < NG_NUM_POLICIES; ++p) {
        if (pol_tot[p] > pol_tot[best_p]) best_p = p;
    }
    int worst_d = 0;
    for (int d = 1; d < NG_NUM_DISRUPTIONS; ++d) {
        if (dis_tot[d] < dis_tot[worst_d]) worst_d = d;
    }
    out->best_overall_policy = best_p;
    out->worst_disruption = worst_d;

    compute_quality_cliff(batch, out);
    compute_capacity_saturation(batch, out);
    compute_contract_and_funding(batch, out);
}

int ng_scenario_analytics_write_csv(const char *out_dir, const NgFactorialAnalytics *fa) {
    char path[768];
    snprintf(path, sizeof(path), "%s/stages/factorial_analytics.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    fputs("disruption,P0,P1,P2,P3,P4,P5,P6,P7,P8\n", fp);
    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        fprintf(fp, "D%d", d);
        for (int p = 0; p < NG_NUM_POLICIES; ++p) {
            fprintf(fp, ",%.5f", fa->synergy[d][p]);
        }
        fputc('\n', fp);
    }
    fclose(fp);
    return 1;
}
