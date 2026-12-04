#ifndef CURSUS_MODEL_H
#define CURSUS_MODEL_H

#include "registry.h"
#include "eco_rules.h"
#include "pairs.h"
#include <stdint.h>

#define CR_NUM_STEPS      630
#define CR_NUM_DIS        10
#define CR_NUM_SCH        9
#define CR_NUM_DEM        5
#define CR_NUM_CAP        4
#define CR_NUM_RULES      6
#define CR_NUM_POLICIES   9
#define CR_NUM_SCENARIOS  97200

typedef struct {
    int32_t scenario_id;
    int32_t dis;
    int32_t sch;
    int32_t dem;
    int32_t cap;
    int32_t rule;
    int32_t pol;
} cr_scenario_spec_t;

typedef struct {
    int64_t parcels_entered;
    int64_t parcels_delivered;
    int64_t parcels_on_time;
    int64_t parcels_missed_relay;
    int64_t parcels_in_transit_wait;
    int64_t parcels_lost_rule;
    int64_t parcels_end_queue;
    int64_t ledger_unbalanced;
} cr_ledger_t;

typedef struct {
    cr_scenario_spec_t spec;
    cr_ledger_t ledger;
    double on_time_delivery_pct;
    double missed_handoffs_per_1000;
    double median_delivery_hours;
    double p95_delivery_hours;
    double queue_load_parcel_hours;
    double throughput_per_step;
    double mean_graph_dist_su;
    double cluster_disparity_idx;
    double disrupted_on_time_pct;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    uint64_t routed_pairs;
    uint64_t row_hash;
} cr_scenario_out_t;

typedef struct {
    double arrival_hr;
    double sched_dep_hr;
    double travel_hr;
    double queue_hr;
    double service_hr;
    double deadline_hr;
    int32_t hub_cap;
    int32_t hub_used;
    double expected_total_hr;
    int expected_missed;
    int expected_on_time;
} cr_hand_fixture_t;

void cr_decode_scenario(int32_t scenario_id, cr_scenario_spec_t *out);
const char *cr_policy_name(int32_t pol);
const char *cr_dis_name(int32_t dis);
const char *cr_rule_name(int32_t rule);
double cr_dis_amplitude(int32_t dis, int32_t step);

void cr_run_scenario(const cr_registry_t *reg,
                     const cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS],
                     const cr_graph_t *graph,
                     cr_pair_scratch_t *scratch,
                     const cr_scenario_spec_t *spec,
                     int full_pairs_eval,
                     cr_scenario_out_t *out);

int cr_verify_hand_fixtures(void);
int cr_verify_topology_and_policies(const cr_registry_t *reg,
                                    const cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS],
                                    const cr_graph_t *graph);

#endif
