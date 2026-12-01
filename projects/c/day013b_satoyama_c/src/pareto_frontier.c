#include "pareto_frontier.h"

#include <math.h>
#include <string.h>

void sy_analyze_pareto_and_regret(const SyAnalyticsSummary *ana,
                                  const SyTourismReport *trep,
                                  SyParetoReport *out) {
    memset(out, 0, sizeof(*out));

    double pol_conf[SY_NUM_POLICIES] = {0};
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        double c_sum = 0.0;
        uint32_t cnt = 0;
        for (uint32_t d = 0; d < SY_NUM_DISRUPTIONS; ++d) {
            if (trep->pol_x_dis[p][d].count > 0U) {
                c_sum += trep->pol_x_dis[p][d].mean_conflict;
                cnt++;
            }
        }
        pol_conf[p] = (cnt > 0U) ? (c_sum / (double)cnt) : 0.0;
    }

    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        bool dominated = false;
        for (uint32_t q = 0; q < SY_NUM_POLICIES; ++q) {
            if (p == q) continue;
            if (ana->policy_mean_cost_k[q] <= ana->policy_mean_cost_k[p] &&
                pol_conf[q] <= pol_conf[p] &&
                ana->policy_mean_resilience[q] >= ana->policy_mean_resilience[p] &&
                (ana->policy_mean_cost_k[q] < ana->policy_mean_cost_k[p] ||
                 pol_conf[q] < pol_conf[p] ||
                 ana->policy_mean_resilience[q] > ana->policy_mean_resilience[p])) {
                dominated = true;
                break;
            }
        }
        out->pareto_3d[p] = !dominated;
        if (out->pareto_3d[p]) out->pareto_3d_count++;
    }

    /* Minimax regret across 10 disruption profiles */
    for (uint32_t d = 0; d < SY_NUM_DISRUPTIONS; ++d) {
        double best_d = -1e300;
        for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
            if (trep->pol_x_dis[p][d].count > 0U &&
                trep->pol_x_dis[p][d].mean_resilience > best_d) {
                best_d = trep->pol_x_dis[p][d].mean_resilience;
            }
        }
        for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
            if (trep->pol_x_dis[p][d].count > 0U) {
                double reg = best_d - trep->pol_x_dis[p][d].mean_resilience;
                if (reg > out->max_regret[p]) out->max_regret[p] = reg;
            }
        }
    }

    double min_reg = 1e300;
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        if (out->max_regret[p] < min_reg) {
            min_reg = out->max_regret[p];
            out->minimax_regret_policy = (uint16_t)p;
        }
    }

    /* 5-tier ecosystem performance classification */
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        double sc = ana->eco_metrics[e].specific_metric_bp;
        int tier = (int)(sc / 2000.0);
        if (tier < 0) tier = 0;
        if (tier > 4) tier = 4;
        out->eco_tier_counts[tier]++;
    }
}

bool sy_verify_pareto_report_invariants(const SyParetoReport *rep) {
    if (rep->pareto_3d_count == 0U) return false;
    uint32_t sum_tiers = 0;
    for (int t = 0; t < 5; ++t) sum_tiers += rep->eco_tier_counts[t];
    if (sum_tiers != SY_NUM_ECOSYSTEMS) return false;
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        if (!isfinite(rep->max_regret[p]) || rep->max_regret[p] < 0.0) return false;
    }
    return true;
}
