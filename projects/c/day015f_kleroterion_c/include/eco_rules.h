#ifndef KL_ECO_RULES_H
#define KL_ECO_RULES_H

#include "registry.h"
#include "rng.h"

typedef enum {
    KL_DIST_BETA = 0,
    KL_DIST_LOGNORMAL = 1,
    KL_DIST_WEIBULL = 2,
    KL_DIST_DISCRETE = 3
} kl_dist_family_t;

typedef struct {
    int eco_id;
    kl_dist_family_t dist_family;
    double param_a;
    double param_b;
    double base_match_mean;
    double base_ischemia_hr;
    double base_transit_hr;
    double base_service_hr;
    double base_cap_factor;
} kl_eco_spec_t;

void kl_eco_get_spec(int eco_id, kl_eco_spec_t *out);
double kl_eco_sample_match(int eco_id, kl_rng_t *rng);
double kl_eco_sample_transit_hr(int eco_id, kl_rng_t *rng, double dist_su);
double kl_eco_sample_ischemia_limit_hr(int eco_id, kl_rng_t *rng, double regime_scale);
double kl_eco_sample_service_hr(int eco_id, kl_rng_t *rng);
void kl_eco_eval_benchmark(int eco_id, uint64_t seed, double *out_fulfill_pct,
                           double *out_expired_per_1000, double *out_wait_hr);
int kl_eco_distinct_count(void);
int kl_eco_verify_all_rules(void);

#endif
