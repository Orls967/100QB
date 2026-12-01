#include "policy_matrix.h"

#include <string.h>

void ng_policy_matrix_build(const NgScenarioBatch *batch, NgPolicyPayoffMatrix *out) {
    memset(out, 0, sizeof(*out));
    int cnt[NG_NUM_DISRUPTIONS][NG_NUM_POLICIES];
    memset(cnt, 0, sizeof(cnt));

    for (int i = 0; i < batch->num_rows; ++i) {
        const NgScenarioRow *r = &batch->rows[i];
        int d = r->disruption;
        int p = r->policy;
        if (d < 0 || d >= NG_NUM_DISRUPTIONS || p < 0 || p >= NG_NUM_POLICIES) continue;
        double score = r->settled_ratio + 0.30 * r->netted_ratio - 1.50 * r->lost_ratio - 0.65 * r->contagion_index;
        out->payoff[d][p] += score;
        cnt[d][p]++;
    }

    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        double best_d = -1e9;
        for (int p = 0; p < NG_NUM_POLICIES; ++p) {
            if (cnt[d][p] > 0) out->payoff[d][p] /= (double)cnt[d][p];
            if (out->payoff[d][p] > best_d) best_d = out->payoff[d][p];
        }
        for (int p = 0; p < NG_NUM_POLICIES; ++p) {
            out->regret[d][p] = best_d - out->payoff[d][p];
        }
    }

    int best_p = 0;
    double best_min = -1e9;
    for (int p = 0; p < NG_NUM_POLICIES; ++p) {
        double worst = 1e9;
        for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
            if (out->payoff[d][p] < worst) worst = out->payoff[d][p];
        }
        out->min_worst_case[p] = worst;
        if (worst > best_min) {
            best_min = worst;
            best_p = p;
        }
    }
    out->minimax_policy = best_p;
}
