#include "diagnostics.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

DjDiagnosticsSummary dj_write_and_verify_diagnostics(const char *out_dir,
                                                     const DjRegistry *reg,
                                                     const DjDeepAnalytics *deep,
                                                     const DjCrnSummary *crn) {
    DjDiagnosticsSummary d;
    memset(&d, 0, sizeof(d));
    d.min_policy_resilience = 1e300;
    d.max_policy_resilience = -1e300;

    char path[512];
    snprintf(path, sizeof(path), "%s/audits/policy_benchmarks.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return d;

    fprintf(fp, "policy_id,code,name,mean_resilience,std_resilience,mean_utilization,mean_salt_idx,crn_t_stat,salt_t_stat\n");
    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        const DjFactorBucket *fb = &deep->policies[p];
        const DjCrnPolicyStat *ps = &crn->policies[p];
        fprintf(fp, "%u,%s,%s,%.6f,%.6f,%.6f,%.6f,%.2f,%.2f\n",
                (unsigned)p, reg->policies[p].code, reg->policies[p].name,
                fb->mean_resilience, fb->std_resilience, fb->mean_utilization,
                fb->mean_salt_idx, ps->t_stat, ps->salt_t_stat);
        if (fb->mean_resilience > d.max_policy_resilience) {
            d.max_policy_resilience = fb->mean_resilience;
        }
        if (fb->mean_resilience < d.min_policy_resilience) {
            d.min_policy_resilience = fb->mean_resilience;
        }
        d.policy_rows_written++;
    }
    fclose(fp);

    snprintf(path, sizeof(path), "%s/audits/quality_regimes_12.csv", out_dir);
    fp = fopen(path, "wb");
    if (!fp) return d;
    fprintf(fp, "quality_id,code,name,sal_ppm,turb_ntu,mean_resilience,mean_utilization,mean_salt_idx\n");
    double q_min = 1e300, q_max = -1e300;
    for (uint32_t q = 0; q < DJ_NUM_QUALITIES; ++q) {
        const DjFactorBucket *fb = &deep->qualities[q];
        fprintf(fp, "%u,%s,%s,%d,%d,%.6f,%.6f,%.6f\n",
                (unsigned)q, reg->qualities[q].code, reg->qualities[q].name,
                reg->qualities[q].sal_ppm, reg->qualities[q].turb_ntu,
                fb->mean_resilience, fb->mean_utilization, fb->mean_salt_idx);
        if (fb->mean_resilience < q_min) q_min = fb->mean_resilience;
        if (fb->mean_resilience > q_max) q_max = fb->mean_resilience;
        d.quality_rows_written++;
    }
    fclose(fp);
    d.quality_spread = (q_max >= q_min) ? (q_max - q_min) : 0.0;

    snprintf(path, sizeof(path), "%s/audits/disruption_profiles_10.csv", out_dir);
    fp = fopen(path, "wb");
    if (!fp) return d;
    fprintf(fp, "disruption_id,code,name,supply_bp,demand_bp,mean_resilience,mean_utilization,mean_conflict\n");
    double dis_min = 1e300, dis_max = -1e300;
    for (uint32_t k = 0; k < DJ_NUM_DISRUPTIONS; ++k) {
        const DjFactorBucket *fb = &deep->disruptions[k];
        fprintf(fp, "%u,%s,%s,%d,%d,%.6f,%.6f,%.6f\n",
                (unsigned)k, reg->disruptions[k].code, reg->disruptions[k].name,
                reg->disruptions[k].supply_bp, reg->disruptions[k].demand_bp,
                fb->mean_resilience, fb->mean_utilization, fb->mean_conflict);
        if (fb->mean_resilience < dis_min) dis_min = fb->mean_resilience;
        if (fb->mean_resilience > dis_max) dis_max = fb->mean_resilience;
        d.disruption_rows_written++;
    }
    fclose(fp);
    d.disruption_spread = (dis_max >= dis_min) ? (dis_max - dis_min) : 0.0;

    d.all_ok = (d.policy_rows_written == DJ_NUM_POLICIES &&
                d.quality_rows_written == DJ_NUM_QUALITIES &&
                d.disruption_rows_written == DJ_NUM_DISRUPTIONS &&
                isfinite(d.quality_spread) &&
                isfinite(d.disruption_spread));
    return d;
}

bool dj_check_role_action_coverage(const DjRegistry *reg, uint32_t *action_counts_out) {
    uint32_t counts[7] = {0};
    for (uint32_t r = 0; r < DJ_NUM_ROLES; ++r) {
        uint32_t m = reg->roles[r].action_mask;
        for (uint32_t bit = 0; bit < 7U; ++bit) {
            if ((m & (1U << bit)) != 0U) {
                counts[bit]++;
            }
        }
    }
    if (action_counts_out) {
        for (uint32_t bit = 0; bit < 7U; ++bit) {
            action_counts_out[bit] = counts[bit];
        }
    }
    for (uint32_t bit = 0; bit < 7U; ++bit) {
        if (counts[bit] == 0U) return false;
    }
    return true;
}

bool dj_check_policy_dominance_sanity(const DjDeepAnalytics *deep) {
    double ctrl_res = deep->policies[0].mean_resilience;
    double bal_res = deep->policies[8].mean_resilience;
    if (!isfinite(ctrl_res) || !isfinite(bal_res)) return false;
    return (bal_res > ctrl_res);
}

bool dj_check_crn_invariants(const DjCrnSummary *crn) {
    if (crn->n_sentinels == 0U) return false;
    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        if (!isfinite(crn->policies[p].mean_resilience) ||
            !isfinite(crn->policies[p].ci95) ||
            !isfinite(crn->policies[p].t_stat) ||
            !isfinite(crn->policies[p].mean_salt_idx)) {
            return false;
        }
    }
    if (!isfinite(crn->up_qrej_mean) || !isfinite(crn->down_qrej_mean)) return false;
    return (crn->down_qrej_mean > crn->up_qrej_mean);
}

bool dj_check_factor_sweep_totals(const DjDeepAnalytics *deep, uint32_t n_rows) {
    uint32_t s_dis = 0, s_qual = 0, s_tar = 0, s_cap = 0, s_con = 0, s_pol = 0;
    for (uint32_t i = 0; i < DJ_NUM_DISRUPTIONS; ++i) s_dis += deep->disruptions[i].count;
    for (uint32_t i = 0; i < DJ_NUM_QUALITIES; ++i) s_qual += deep->qualities[i].count;
    for (uint32_t i = 0; i < DJ_NUM_TARIFFS; ++i) s_tar += deep->tariffs[i].count;
    for (uint32_t i = 0; i < DJ_NUM_CAPACITIES; ++i) s_cap += deep->capacities[i].count;
    for (uint32_t i = 0; i < DJ_NUM_CONTRACTS; ++i) s_con += deep->contracts[i].count;
    for (uint32_t i = 0; i < DJ_NUM_POLICIES; ++i) s_pol += deep->policies[i].count;
    return (s_dis == n_rows && s_qual == n_rows && s_tar == n_rows &&
            s_cap == n_rows && s_con == n_rows && s_pol == n_rows);
}

bool dj_check_ledger_conservation_totals(const DjScenarioRow *rows, uint32_t n_rows) {
    int64_t sum_off = 0, sum_out = 0;
    for (uint32_t i = 0; i < n_rows; ++i) {
        const DjScenarioRow *r = &rows[i];
        int64_t out_i = r->vol_utilized_kl + r->vol_recycled_kl +
                        r->vol_rejected_kl + r->vol_lost_kl + r->vol_stored_kl;
        if (r->vol_offered_kl != out_i) return false;
        sum_off += r->vol_offered_kl;
        sum_out += out_i;
    }
    return (n_rows > 0U && sum_off > 0 && sum_off == sum_out);
}
