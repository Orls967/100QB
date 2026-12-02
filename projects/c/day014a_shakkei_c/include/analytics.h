#ifndef SHAKKEI_ANALYTICS_H
#define SHAKKEI_ANALYTICS_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double pol_dis_health[SH_NUM_POLICIES][SH_NUM_DISRUPTIONS];
    double pol_qual_lic[SH_NUM_POLICIES][SH_NUM_QUALITIES];
    double theil_index;
    double atkinson_index;
    int64_t step_bin_offered[11];
    int64_t step_bin_licensed[11];
} ShDeepAnalytics;

ShDeepAnalytics sh_compute_deep_analytics(const ShScenarioResult *results, uint32_t n_jobs,
                                          const ShRegistry *reg, const ShPairTable *pt);

bool sh_verify_analytics_invariants(const ShDeepAnalytics *da);

#endif
