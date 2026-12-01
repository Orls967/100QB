#ifndef DJ_ANALYTICS_H
#define DJ_ANALYTICS_H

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
    double mean_utilization;
    double mean_salt_idx;
    double mean_crop_fail;
    double mean_conflict;
    double mean_cost_k;
    double mean_gini;
} DjFactorBucket;

typedef struct {
    DjFactorBucket disruptions[DJ_NUM_DISRUPTIONS];
    DjFactorBucket qualities[DJ_NUM_QUALITIES];
    DjFactorBucket tariffs[DJ_NUM_TARIFFS];
    DjFactorBucket capacities[DJ_NUM_CAPACITIES];
    DjFactorBucket contracts[DJ_NUM_CONTRACTS];
    DjFactorBucket policies[DJ_NUM_POLICIES];
    double zone_utilization[3];
    double zone_quality_reject[3];
    double zone_loss_ratio[3];
    double eco_dispersion_std;
    double eco_dispersion_iqr;
    uint16_t top_eco_id;
    uint16_t bottom_eco_id;
} DjDeepAnalytics;

void dj_compute_deep_analytics(const DjRegistry *reg,
                               const DjScenarioRow *rows,
                               uint32_t n_rows,
                               const DjEcoAgg *eco_agg,
                               const DjAnalyticsSummary *ana,
                               DjDeepAnalytics *out);

bool dj_write_deep_analytics_csvs(const char *out_dir,
                                  const DjRegistry *reg,
                                  const DjAnalyticsSummary *ana,
                                  const DjDeepAnalytics *deep);

#endif /* DJ_ANALYTICS_H */
