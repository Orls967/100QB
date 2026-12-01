#ifndef SY_EXPERIENCE_INDEX_H
#define SY_EXPERIENCE_INDEX_H

#include "analytics.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double regime_exp_quality[SY_NUM_QUALITIES];
    double regime_crowding_pen[SY_NUM_QUALITIES];
    double policy_exp_score[SY_NUM_POLICIES];
    double exp_gini;
    double mean_exp_quality;
} SyExperienceReport;

void sy_analyze_experience_index(const SyScenarioRow *rows,
                                 uint32_t n_rows,
                                 const SyDeepAnalytics *deep,
                                 SyExperienceReport *out);

bool sy_verify_experience_report_invariants(const SyExperienceReport *rep);

#endif /* SY_EXPERIENCE_INDEX_H */
