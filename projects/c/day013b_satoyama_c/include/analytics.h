#ifndef SY_ANALYTICS_H
#define SY_ANALYTICS_H

#include "audit.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t count;
    double mean_resilience;
    double std_resilience;
    double min_resilience;
    double max_resilience;
    double mean_served;
    double mean_overcrowd;
    double mean_eco_damage;
    double mean_conflict;
    double mean_cost_k;
    double mean_gini;
} SyFactorBucket;

typedef struct {
    SyFactorBucket disruptions[SY_NUM_DISRUPTIONS];
    SyFactorBucket qualities[SY_NUM_QUALITIES];
    SyFactorBucket prices[SY_NUM_PRICES];
    SyFactorBucket capacities[SY_NUM_CAPACITIES];
    SyFactorBucket contracts[SY_NUM_CONTRACTS];
    SyFactorBucket policies[SY_NUM_POLICIES];
    double season_served[3];
    double season_drej[3];
    double cat_served[3];
    double eco_dispersion_std;
    double eco_dispersion_iqr;
    uint16_t top_eco_id;
    uint16_t bottom_eco_id;
} SyDeepAnalytics;

void sy_compute_deep_analytics(const SyRegistry *reg,
                               const SyScenarioRow *rows,
                               uint32_t n_rows,
                               const SyEcoAgg *eco_agg,
                               const SyAnalyticsSummary *ana,
                               SyDeepAnalytics *out);

#endif /* SY_ANALYTICS_H */
