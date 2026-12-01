#ifndef SY_SEASONALITY_H
#define SY_SEASONALITY_H

#include "analytics.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

#define SY_SEASON_BUCKETS 12U /* 12 x 86 = 1032 steps */

typedef struct {
    uint32_t bucket_id;
    uint32_t start_step;
    uint32_t end_step;
    uint32_t pair_count;
    double seasonal_multiplier;
    double mean_load_share;
} SySeasonBucket;

typedef struct {
    SySeasonBucket buckets[SY_SEASON_BUCKETS];
    double strong_peak_to_mean;
    double moderate_peak_to_mean;
    double steady_peak_to_mean;
    double offseason_smoothing_gain;
    uint32_t total_pairs_verified;
} SySeasonalityReport;

void sy_analyze_seasonality(const SyRegistry *reg,
                            const SyPairTable *pt,
                            const SyCrnSummary *crn,
                            SySeasonalityReport *out);

bool sy_verify_seasonality_invariants(const SySeasonalityReport *rep);

#endif /* SY_SEASONALITY_H */
