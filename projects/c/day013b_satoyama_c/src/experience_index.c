#include "experience_index.h"

#include <math.h>
#include <string.h>

void sy_analyze_experience_index(const SyScenarioRow *rows,
                                 uint32_t n_rows,
                                 const SyDeepAnalytics *deep,
                                 SyExperienceReport *out) {
    memset(out, 0, sizeof(*out));

    uint32_t q_cnt[SY_NUM_QUALITIES] = {0};
    uint32_t p_cnt[SY_NUM_POLICIES] = {0};
    double tot_exp = 0.0;

    for (uint32_t i = 0; i < n_rows; ++i) {
        const SyScenarioRow *r = &rows[i];
        tot_exp += r->experience_quality;
        if (r->qual_id < SY_NUM_QUALITIES) {
            out->regime_exp_quality[r->qual_id] += r->experience_quality;
            out->regime_crowding_pen[r->qual_id] += r->overcrowding_idx;
            q_cnt[r->qual_id]++;
        }
        if (r->pol_id < SY_NUM_POLICIES) {
            out->policy_exp_score[r->pol_id] += r->experience_quality;
            p_cnt[r->pol_id]++;
        }
    }

    for (uint32_t q = 0; q < SY_NUM_QUALITIES; ++q) {
        if (q_cnt[q] > 0U) {
            out->regime_exp_quality[q] /= (double)q_cnt[q];
            out->regime_crowding_pen[q] /= (double)q_cnt[q];
        }
    }
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        if (p_cnt[p] > 0U) {
            out->policy_exp_score[p] /= (double)p_cnt[p];
        }
    }

    out->mean_exp_quality = (n_rows > 0U) ? (tot_exp / (double)n_rows) : 0.0;
    out->exp_gini = sy_compute_gini(deep->policies[0].mean_gini > 0.0 ? out->policy_exp_score : out->policy_exp_score,
                                    SY_NUM_POLICIES);
}

bool sy_verify_experience_report_invariants(const SyExperienceReport *rep) {
    if (!isfinite(rep->mean_exp_quality) || !isfinite(rep->exp_gini)) return false;
    for (uint32_t q = 0; q < SY_NUM_QUALITIES; ++q) {
        if (!isfinite(rep->regime_exp_quality[q]) ||
            !isfinite(rep->regime_crowding_pen[q])) {
            return false;
        }
    }
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        if (!isfinite(rep->policy_exp_score[p])) return false;
    }
    return true;
}
