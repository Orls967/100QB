#include "policy_optimizer.h"

#include <string.h>

void ng_policy_frontier_eval(const NgScenarioBatch *batch, NgPolicyFrontierPoint out[NG_NUM_POLICIES],
                             int *out_best_policy) {
    memset(out, 0, sizeof(NgPolicyFrontierPoint) * NG_NUM_POLICIES);
    int cnt[NG_NUM_POLICIES] = {0};

    for (int p = 0; p < NG_NUM_POLICIES; ++p) out[p].policy_id = p;

    for (int i = 0; i < batch->num_rows; ++i) {
        const NgScenarioRow *r = &batch->rows[i];
        int p = r->policy;
        if (p < 0 || p >= NG_NUM_POLICIES) continue;
        out[p].mean_settled += r->settled_ratio;
        out[p].mean_netted += r->netted_ratio;
        out[p].mean_lost += r->lost_ratio;
        out[p].mean_contagion += r->contagion_index;
        out[p].mean_latency += r->clearing_latency;
        cnt[p]++;
    }

    int best_p = 0;
    double best_score = -1e9;
    for (int p = 0; p < NG_NUM_POLICIES; ++p) {
        if (cnt[p] > 0) {
            out[p].mean_settled /= (double)cnt[p];
            out[p].mean_netted /= (double)cnt[p];
            out[p].mean_lost /= (double)cnt[p];
            out[p].mean_contagion /= (double)cnt[p];
            out[p].mean_latency /= (double)cnt[p];
        }
        out[p].pareto_score = out[p].mean_settled + 0.35 * out[p].mean_netted
                            - 1.60 * out[p].mean_lost - 0.85 * out[p].mean_contagion
                            - 0.05 * out[p].mean_latency;
        if (out[p].pareto_score > best_score) {
            best_score = out[p].pareto_score;
            best_p = p;
        }
    }

    for (int p = 0; p < NG_NUM_POLICIES; ++p) {
        int dominated = 0;
        for (int q = 0; q < NG_NUM_POLICIES; ++q) {
            if (p == q) continue;
            if (out[q].mean_settled >= out[p].mean_settled &&
                out[q].mean_lost <= out[p].mean_lost &&
                out[q].mean_contagion <= out[p].mean_contagion &&
                (out[q].mean_settled > out[p].mean_settled ||
                 out[q].mean_lost < out[p].mean_lost ||
                 out[q].mean_contagion < out[p].mean_contagion)) {
                dominated = 1;
                break;
            }
        }
        out[p].is_pareto_efficient = dominated ? 0 : 1;
    }

    if (out_best_policy) *out_best_policy = best_p;
}
