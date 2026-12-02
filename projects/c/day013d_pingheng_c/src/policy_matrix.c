#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int policy_id;
    int contract_id;
    double delivered_mean;
    double congestion_mean;
    double cost_mean;
    double welfare_score;
} ContractPolicyAgg;

static void eval_contract_policy_grid(const PhScenarioBatch *batch,
                                      ContractPolicyAgg cp[PH_NUM_POLICIES][PH_NUM_CONTRACT]) {
    double sd[PH_NUM_POLICIES][PH_NUM_CONTRACT] = {{0}};
    double sc[PH_NUM_POLICIES][PH_NUM_CONTRACT] = {{0}};
    double sk[PH_NUM_POLICIES][PH_NUM_CONTRACT] = {{0}};
    int64_t cnt[PH_NUM_POLICIES][PH_NUM_CONTRACT] = {{0}};

    for (int32_t i = 0; i < batch->count; ++i) {
        const PhScenarioRow *r = &batch->rows[i];
        sd[r->p][r->c] += r->delivered_ratio;
        sc[r->p][r->c] += r->congestion_idx;
        sk[r->p][r->c] += r->unit_dispatch_cost;
        cnt[r->p][r->c]++;
    }

    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        for (int c = 0; c < PH_NUM_CONTRACT; ++c) {
            double n = (cnt[p][c] > 0) ? (double)cnt[p][c] : 1.0;
            cp[p][c].policy_id = p;
            cp[p][c].contract_id = c;
            cp[p][c].delivered_mean = sd[p][c] / n;
            cp[p][c].congestion_mean = sc[p][c] / n;
            cp[p][c].cost_mean = sk[p][c] / n;
            cp[p][c].welfare_score = cp[p][c].delivered_mean * 100.0 -
                                     cp[p][c].congestion_mean * 6.0 -
                                     cp[p][c].cost_mean * 0.25;
        }
    }
}

static void check_pareto_dominance(PhPolicyMatrixCell cells[PH_NUM_POLICIES][PH_NUM_DISRUPTIONS]) {
    for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
        for (int p = 0; p < PH_NUM_POLICIES; ++p) {
            int dominated = 0;
            for (int q = 0; q < PH_NUM_POLICIES; ++q) {
                if (q == p) continue;
                int better_all = (cells[q][d].delivered_gain_vs_p0 >= cells[p][d].delivered_gain_vs_p0 &&
                                  cells[q][d].congestion_reduction >= cells[p][d].congestion_reduction &&
                                  cells[q][d].emission_abatement_tco2 >= cells[p][d].emission_abatement_tco2);
                int strict_one = (cells[q][d].delivered_gain_vs_p0 > cells[p][d].delivered_gain_vs_p0 + 1e-6 ||
                                  cells[q][d].congestion_reduction > cells[p][d].congestion_reduction + 1e-6 ||
                                  cells[q][d].emission_abatement_tco2 > cells[p][d].emission_abatement_tco2 + 1e-3);
                if (better_all && strict_one) {
                    dominated = 1;
                    break;
                }
            }
            cells[p][d].pareto_efficient = dominated ? 0 : 1;
        }
    }
}

static double eval_eco_gini_dispersion(const PhScenarioBatch *batch) {
    double ratios[PH_NUM_ECOSYSTEMS];
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        double off = batch->eco_offered[e] > 0.0 ? batch->eco_offered[e] : 1.0;
        ratios[e] = batch->eco_delivered[e] / off;
    }
    double sum_abs = 0.0, sum_r = 0.0;
    for (int i = 0; i < PH_NUM_ECOSYSTEMS; ++i) {
        sum_r += ratios[i];
        for (int j = 0; j < PH_NUM_ECOSYSTEMS; ++j) {
            sum_abs += fabs(ratios[i] - ratios[j]);
        }
    }
    double mean_r = sum_r / (double)PH_NUM_ECOSYSTEMS;
    if (mean_r < 1e-9) return 0.0;
    return sum_abs / (2.0 * (double)PH_NUM_ECOSYSTEMS * (double)PH_NUM_ECOSYSTEMS * mean_r);
}

void ph_policy_matrix_evaluate(const PhRegistry *reg, const PhModelTables *mt,
                               const PhScenarioBatch *batch, PhPolicyMatrixReport *out) {
    memset(out, 0, sizeof(*out));
    (void)reg;

    double sum_deliv[PH_NUM_POLICIES][PH_NUM_DISRUPTIONS] = {{0}};
    double sum_cong[PH_NUM_POLICIES][PH_NUM_DISRUPTIONS] = {{0}};
    double sum_em[PH_NUM_POLICIES][PH_NUM_DISRUPTIONS] = {{0}};
    double sum_cost[PH_NUM_POLICIES][PH_NUM_DISRUPTIONS] = {{0}};
    double sum_stab[PH_NUM_POLICIES][PH_NUM_DISRUPTIONS] = {{0}};
    int64_t cnt[PH_NUM_POLICIES][PH_NUM_DISRUPTIONS] = {{0}};

    for (int32_t i = 0; i < batch->count; ++i) {
        const PhScenarioRow *r = &batch->rows[i];
        int p = r->p;
        int d = r->d;
        sum_deliv[p][d] += r->delivered_ratio;
        sum_cong[p][d] += r->congestion_idx;
        sum_em[p][d] += r->emission_intensity;
        sum_cost[p][d] += r->unit_dispatch_cost;
        sum_stab[p][d] += r->stability_score;
        cnt[p][d]++;
    }

    ContractPolicyAgg cp[PH_NUM_POLICIES][PH_NUM_CONTRACT];
    eval_contract_policy_grid(batch, cp);
    double gini = eval_eco_gini_dispersion(batch);

    double pol_welfare[PH_NUM_POLICIES] = {0};
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
            double c = (cnt[p][d] > 0) ? (double)cnt[p][d] : 1.0;
            double c0 = (cnt[0][d] > 0) ? (double)cnt[0][d] : 1.0;

            double del_p = sum_deliv[p][d] / c;
            double del_0 = sum_deliv[0][d] / c0;
            double cong_p = sum_cong[p][d] / c;
            double cong_0 = sum_cong[0][d] / c0;
            double em_p = sum_em[p][d] / c;
            double em_0 = sum_em[0][d] / c0;
            double cost_p = sum_cost[p][d] / c;
            double cost_0 = sum_cost[0][d] / c0;
            double stab_p = sum_stab[p][d] / c;

            PhPolicyMatrixCell *cell = &out->cells[p][d];
            cell->policy_id = p;
            cell->disruption_id = d;
            cell->delivered_gain_vs_p0 = del_p - del_0;
            cell->congestion_reduction = cong_0 - cong_p;
            cell->emission_abatement_tco2 = (em_0 - em_p) * 12.0;
            double cost_delta = (cost_p - cost_0) * 100.0;
            cell->macc_usd_per_tco2 = (fabs(cell->emission_abatement_tco2) > 1e-3)
                                          ? (cost_delta / cell->emission_abatement_tco2) : 0.0;

            double ps_weight = 1.0 + 0.15 * mt->policies[p].contract_hedge;
            cell->consumer_surplus_idx = del_p * 100.0 - cost_p * 0.45 + cell->congestion_reduction * 8.0;
            cell->producer_surplus_idx = (cost_p * 0.38 * ps_weight) - cong_p * 3.0;
            cell->social_welfare_idx = cell->consumer_surplus_idx + cell->producer_surplus_idx +
                                       stab_p * 25.0 - gini * 4.0 + cp[p][1].welfare_score * 0.02;
            pol_welfare[p] += cell->social_welfare_idx;
        }
    }

    check_pareto_dominance(out->cells);

    int best_p = 0;
    double best_w = -1e18;
    for (int p = 0; p < PH_NUM_POLICIES; ++p) {
        double w = pol_welfare[p] / (double)PH_NUM_DISRUPTIONS;
        if (w > best_w) {
            best_w = w;
            best_p = p;
        }
    }
    out->best_overall_policy = best_p;
    out->best_welfare_score = best_w;
    out->macc_curve_slope = out->cells[5][0].macc_usd_per_tco2 - out->cells[3][0].macc_usd_per_tco2;
}
