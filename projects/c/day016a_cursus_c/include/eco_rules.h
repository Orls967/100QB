#ifndef CURSUS_ECO_RULES_H
#define CURSUS_ECO_RULES_H

#include "registry.h"
#include <stdint.h>

typedef enum {
    CR_DIST_POISSON = 0,
    CR_DIST_LOGNORMAL = 1,
    CR_DIST_DISCRETE = 2,
    CR_DIST_BETA_DISCRETE = 3
} cr_dist_kind_t;

typedef struct {
    int32_t eco_idx;
    cr_dist_kind_t dist_kind;
    double param_a;
    double param_b;
    double base_travel_hr;
    double handoff_cap_factor;
    double locker_pickup_hr;
    double relay_penalty_mult;
} cr_eco_rule_t;

void cr_eco_rules_init(cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS]);
double cr_eco_sample_metric(const cr_eco_rule_t *rule, uint64_t seed);
int cr_eco_benchmark_control(const cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS],
                             double out_ontime_pct[CR_NUM_ECOSYSTEMS],
                             int *out_distinct_count);

#endif
