#ifndef KL_MODEL_H
#define KL_MODEL_H

#include "registry.h"
#include "rng.h"
#include <stdint.h>

#define KL_STEPS 630
#define KL_NUM_DIS 10
#define KL_NUM_ISC 9
#define KL_NUM_DEM 5
#define KL_NUM_CAP 4
#define KL_NUM_RULE 6
#define KL_NUM_POL 9

typedef enum {
    KL_REASON_CANDIDATE_SELECTED = 0,
    KL_REASON_WRONG_ROLE = 1,
    KL_REASON_INCOMPATIBLE_CLASS = 2,
    KL_REASON_ROUTE_UNAVAILABLE = 3,
    KL_REASON_ISCHEMIA_EXPIRED = 4,
    KL_REASON_LOW_MATCH = 5,
    KL_REASON_CAPACITY_FULL = 6
} kl_gate_reason_t;

typedef struct {
    int64_t units_available;
    int64_t units_allocated;
    int64_t units_rejected;
    int64_t units_expired;
    int64_t units_pending;
    int64_t units_end_stock;
    int64_t total_demand_units;
    int64_t far_demand_units;
    int64_t far_allocated_units;
    int64_t low_match_allocs;
    int64_t transferred_out;
    int64_t transferred_in;
    int64_t transit_lost;
} kl_ledger_t;

typedef struct {
    int id;
    const char *name;
    double amplitude;
    int start_step;
    int duration_steps;
    int affected_clusters;
    int recovery_mode;
} kl_disturbance_t;

typedef struct {
    int id;
    const char *name;
    double w_match;
    double w_urgency;
    double w_distance;
    double w_wait;
    double match_threshold;
    double cap_budget_mult;
    double backup_corridor_share;
    double reserve_boost;
} kl_policy_spec_t;

typedef struct {
    int scenario_id;
    int dis_idx;
    int isc_idx;
    int dem_idx;
    int cap_idx;
    int rule_idx;
    int pol_idx;
    uint64_t seed;
} kl_scenario_cfg_t;

typedef struct {
    int scenario_id;
    int dis_idx;
    int isc_idx;
    int dem_idx;
    int cap_idx;
    int rule_idx;
    int pol_idx;
    kl_ledger_t ledger;
    double demand_fulfillment_pct;
    double expired_per_1000;
    double median_wait_hours;
    double mean_route_dist_su;
    double throughput_per_step;
    double cluster_disparity_idx;
    double low_match_alloc_ratio;
    double far_cluster_fulfill_pct;
    double mean_match_score;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    int64_t candidate_pairs;
    int ledger_balanced;
    int is_finite_ok;
} kl_scenario_res_t;

typedef struct {
    int src_id;
    int rcv_id;
    int step;
    double match_score;
    double wait_hr;
    double transit_hr;
    double ischemia_limit_hr;
    double dist_su;
    double lottery_weight;
    kl_gate_reason_t reason;
} kl_pair_eval_t;

int64_t kl_add_i64(int64_t a, int64_t b);
int64_t kl_mul_div_i64(int64_t a, int64_t num, int64_t den);
void kl_ledger_init(kl_ledger_t *l);
int kl_ledger_is_balanced(const kl_ledger_t *l);
void kl_get_disturbance(int dis_idx, kl_disturbance_t *out);
void kl_get_policy_spec(int pol_idx, kl_policy_spec_t *out);
double kl_disturbance_effect(const kl_disturbance_t *d, int step, int cluster_id);
double kl_demand_ar1_step(double base_demand, int step, double prev_dev, double eps,
                          double phi_ar, double dis_amp);
void kl_eval_pair(const kl_registry_t *reg, const kl_scenario_cfg_t *cfg,
                  int src_id, int rcv_id, int step, double wait_hr,
                  double dis_amp, double cap_avail_ratio, kl_rng_t *rng,
                  kl_pair_eval_t *out);
const char *kl_reason_name(kl_gate_reason_t r);
int kl_kleroterion_draw(const kl_pair_eval_t *cands, int n_cands, kl_rng_t *rng);
int kl_verify_model_fixtures_and_negatives(const kl_registry_t *reg);

#endif
