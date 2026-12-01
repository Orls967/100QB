#ifndef NG_SCENARIO_ANALYTICS_H
#define NG_SCENARIO_ANALYTICS_H

#include "nagare.h"
#include "scenarios.h"

typedef struct {
    double synergy[NG_NUM_DISRUPTIONS][NG_NUM_POLICIES];
    double quality_slope[NG_NUM_QUALITIES - 1];
    int quality_cliff_idx;
    double capacity_saturation[NG_NUM_CAPACITIES];
    double contract_netting_lift[NG_NUM_CONTRACTS];
    double funding_drag[NG_NUM_FUNDING];
    int best_overall_policy;
    int worst_disruption;
} NgFactorialAnalytics;

void ng_scenario_analytics_compute(const NgScenarioBatch *batch, NgFactorialAnalytics *out);
int ng_scenario_analytics_write_csv(const char *out_dir, const NgFactorialAnalytics *fa);

#endif /* NG_SCENARIO_ANALYTICS_H */
