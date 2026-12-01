#ifndef SY_CROSS_VALIDATION_H
#define SY_CROSS_VALIDATION_H

#include "analytics.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double lopo_mean_resilience[SY_NUM_POLICIES];
    double lodo_mean_resilience[SY_NUM_DISRUPTIONS];
    double max_policy_leverage;
    double max_disruption_leverage;
    double overall_mean_resilience;
} SyCrossValidationReport;

void sy_analyze_cross_validation(const SyDeepAnalytics *deep,
                                 uint32_t n_rows,
                                 SyCrossValidationReport *out);

bool sy_verify_cross_validation_invariants(const SyCrossValidationReport *rep);

#endif /* SY_CROSS_VALIDATION_H */
