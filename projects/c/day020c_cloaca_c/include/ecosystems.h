#ifndef CLOACA_ECOSYSTEMS_H
#define CLOACA_ECOSYSTEMS_H

#include "registry.h"

typedef struct {
    int id;
    char name[32];
    int cluster_id;
    char goal[48];
    char primary_metric[36];
    double benchmark_target;
    double waste_gen_rate;
    double water_demand_rate;
    double blockage_alpha;
    double blockage_beta;
    double pump_weibull_k;
    double pump_weibull_scale;
} cl_eco_profile_t;

typedef struct {
    int eco_id;
    char name[32];
    double control_score;
    double septic_index;
    double expected_treated;
} cl_eco_benchmark_t;

void cl_build_profiles(const cl_registry_t *reg, cl_eco_profile_t out[CL_NUM_ECOSYSTEMS]);
void cl_evaluate_benchmarks(const cl_registry_t *reg, cl_eco_benchmark_t out[CL_NUM_ECOSYSTEMS]);
int cl_verify_distinctness(const cl_eco_benchmark_t benches[CL_NUM_ECOSYSTEMS]);
int cl_verify_fixtures(const cl_registry_t *reg);
int cl_verify_sanitation_routes(const cl_registry_t *reg);
double cl_compute_cluster_flood_risk(const cl_registry_t *reg, int cluster_id);
double cl_compute_alley_access_factor(const cl_eco_profile_t *prof, int season_tick);

#endif
