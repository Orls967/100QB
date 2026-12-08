#ifndef CLOACA_SCENARIOS_H
#define CLOACA_SCENARIOS_H

#include <stdint.h>

#define CL_NUM_DISRUPTIONS 10
#define CL_NUM_LOADS 9
#define CL_NUM_RAINS 5
#define CL_NUM_CAPACITIES 4
#define CL_NUM_RULES 6
#define CL_NUM_POLICIES 9
#define CL_TOTAL_SCENARIOS (CL_NUM_DISRUPTIONS * CL_NUM_LOADS * CL_NUM_RAINS * CL_NUM_CAPACITIES * CL_NUM_RULES * CL_NUM_POLICIES)

typedef enum {
    CL_D0_NOMINAL = 0,
    CL_D1_MONSOON_DELUGE,
    CL_D2_SEPTIC_BACKLOG,
    CL_D3_DRAIN_BLOCKAGE,
    CL_D4_KIOSK_CONTAMINATION,
    CL_D5_FLEET_FUEL_SHORTAGE,
    CL_D6_PUMP_FAILURE,
    CL_D7_DRY_SEASON_WATER_DROP,
    CL_D8_ALLEY_FLOOD_CUT,
    CL_D9_COMPOUND_FLOOD_CONTAM
} cl_disruption_t;

typedef enum {
    CL_LOAD_0_LOW_STABLE = 0,
    CL_LOAD_1_MODERATE_STABLE,
    CL_LOAD_2_MORNING_EVENING_PEAK,
    CL_LOAD_3_MONSOON_PEAK,
    CL_LOAD_4_TRANSIENT_MIGRANT_SURGE,
    CL_LOAD_5_RIGHT_TAIL_SPIKE,
    CL_LOAD_6_WEEKLY_MARKET_WAVE,
    CL_LOAD_7_SEASONAL_SHIFT,
    CL_LOAD_8_DENSE_ALLEY_CORRELATED
} cl_load_regime_t;

typedef enum {
    CL_RAIN_0_DRY_STABLE = 0,
    CL_RAIN_1_MODERATE_STABLE,
    CL_RAIN_2_SEASONAL_PERIODIC,
    CL_RAIN_3_HEAVY_TAIL_STORMS,
    CL_RAIN_4_LOWLAND_CORRELATED_EXTREME
} cl_rain_regime_t;

typedef enum {
    CL_CAP_0_LOW = 0,
    CL_CAP_1_BASELINE,
    CL_CAP_2_EXPANDED,
    CL_CAP_3_PEAK
} cl_capacity_t;

typedef enum {
    CL_RULE_0_FIRST_COME = 0,
    CL_RULE_1_FULLEST_TANK_FIRST,
    CL_RULE_2_FLOOD_RISK_FIRST,
    CL_RULE_3_FAIR_CLUSTER_SHARE,
    CL_RULE_4_DENSE_ALLEY_PRIORITY,
    CL_RULE_5_ADAPTIVE_DISPATCH
} cl_rule_t;

typedef enum {
    CL_POL_0_CONTROL = 0,
    CL_POL_1_DYNAMIC_TARIFF,
    CL_POL_2_SCHEDULED_DESLUDGE,
    CL_POL_3_EXTRA_BUFFER_TANKS,
    CL_POL_4_FLEET_PUMP_EXPANSION,
    CL_POL_5_PREBOOK_DESLUDGE,
    CL_POL_6_DENSE_ALLEY_PRIORITY,
    CL_POL_7_VOUCHER_SUBSIDY,
    CL_POL_8_BUNDLE_POL2_POL3
} cl_policy_t;

typedef struct {
    int id;
    cl_disruption_t disruption;
    cl_load_regime_t load;
    cl_rain_regime_t rain;
    cl_capacity_t capacity;
    cl_rule_t rule;
    cl_policy_t policy;
    uint64_t seed;
    uint64_t crn_seed;
} cl_scenario_spec_t;

const char *cl_disruption_name(cl_disruption_t d);
const char *cl_load_name(cl_load_regime_t l);
const char *cl_rain_name(cl_rain_regime_t r);
const char *cl_capacity_name(cl_capacity_t c);
const char *cl_rule_name(cl_rule_t r);
const char *cl_policy_name(cl_policy_t p);
double cl_capacity_multiplier(cl_capacity_t c);

cl_scenario_spec_t cl_decode_scenario(int id);
int cl_small_grid(cl_scenario_spec_t *out, int max_count);
int cl_sentinel_cells(cl_scenario_spec_t *out, int max_count);

#endif
