#include "scenarios.h"

static const char *kDisruptionNames[CL_NUM_DISRUPTIONS] = {
    "D0_Nominal",
    "D1_MonsoonDeluge",
    "D2_SepticBacklog",
    "D3_DrainBlockage",
    "D4_KioskContamination",
    "D5_FleetFuelShortage",
    "D6_PumpFailure",
    "D7_DrySeasonWaterDrop",
    "D8_AlleyFloodCut",
    "D9_CompoundFloodContam"
};

static const char *kLoadNames[CL_NUM_LOADS] = {
    "LOAD_0_LowStable",
    "LOAD_1_ModerateStable",
    "LOAD_2_MorningEveningPeak",
    "LOAD_3_MonsoonPeak",
    "LOAD_4_TransientMigrantSurge",
    "LOAD_5_RightTailSpike",
    "LOAD_6_WeeklyMarketWave",
    "LOAD_7_SeasonalShift",
    "LOAD_8_DenseAlleyCorrelated"
};

static const char *kRainNames[CL_NUM_RAINS] = {
    "RAIN_0_DryStable",
    "RAIN_1_ModerateStable",
    "RAIN_2_SeasonalPeriodic",
    "RAIN_3_HeavyTailStorms",
    "RAIN_4_LowlandCorrelatedExtreme"
};

static const char *kCapNames[CL_NUM_CAPACITIES] = {
    "CAP_0_Low",
    "CAP_1_Baseline",
    "CAP_2_Expanded",
    "CAP_3_Peak"
};

static const char *kRuleNames[CL_NUM_RULES] = {
    "RULE_0_FirstCome",
    "RULE_1_FullestTankFirst",
    "RULE_2_FloodRiskFirst",
    "RULE_3_FairClusterShare",
    "RULE_4_DenseAlleyPriority",
    "RULE_5_AdaptiveDispatch"
};

static const char *kPolicyNames[CL_NUM_POLICIES] = {
    "POL_0_Control",
    "POL_1_DynamicTariff",
    "POL_2_ScheduledDesludge",
    "POL_3_ExtraBufferTanks",
    "POL_4_FleetPumpExpansion",
    "POL_5_PrebookDesludge",
    "POL_6_DenseAlleyPriority",
    "POL_7_VoucherSubsidy",
    "POL_8_BundlePol2Pol3"
};

static const double kCapMult[CL_NUM_CAPACITIES] = {0.75, 1.00, 1.28, 1.56};

const char *cl_disruption_name(cl_disruption_t d) { return kDisruptionNames[(int)d]; }
const char *cl_load_name(cl_load_regime_t l) { return kLoadNames[(int)l]; }
const char *cl_rain_name(cl_rain_regime_t r) { return kRainNames[(int)r]; }
const char *cl_capacity_name(cl_capacity_t c) { return kCapNames[(int)c]; }
const char *cl_rule_name(cl_rule_t r) { return kRuleNames[(int)r]; }
const char *cl_policy_name(cl_policy_t p) { return kPolicyNames[(int)p]; }
double cl_capacity_multiplier(cl_capacity_t c) { return kCapMult[(int)c]; }

cl_scenario_spec_t cl_decode_scenario(int id) {
    int rem = id;
    cl_policy_t pol = (cl_policy_t)(rem % CL_NUM_POLICIES);
    rem /= CL_NUM_POLICIES;
    cl_rule_t rule = (cl_rule_t)(rem % CL_NUM_RULES);
    rem /= CL_NUM_RULES;
    cl_capacity_t cap = (cl_capacity_t)(rem % CL_NUM_CAPACITIES);
    rem /= CL_NUM_CAPACITIES;
    cl_rain_regime_t rain = (cl_rain_regime_t)(rem % CL_NUM_RAINS);
    rem /= CL_NUM_RAINS;
    cl_load_regime_t load = (cl_load_regime_t)(rem % CL_NUM_LOADS);
    rem /= CL_NUM_LOADS;
    cl_disruption_t dis = (cl_disruption_t)(rem % CL_NUM_DISRUPTIONS);

    uint64_t crn_cell = (uint64_t)(id / CL_NUM_POLICIES);
    uint64_t crn_seed = ((crn_cell + 1ULL) * UINT64_C(0x9e3779b97f4a7c15)) ^ UINT64_C(0x20c0c10aca000001);
    uint64_t seed = crn_seed ^ ((uint64_t)pol * UINT64_C(0xbf58476d1ce4e5b9));

    cl_scenario_spec_t s;
    s.id = id;
    s.disruption = dis;
    s.load = load;
    s.rain = rain;
    s.capacity = cap;
    s.rule = rule;
    s.policy = pol;
    s.seed = seed;
    s.crn_seed = crn_seed;
    return s;
}

int cl_small_grid(cl_scenario_spec_t *out, int max_count) {
    int cnt = 0;
    for (int cell = 0; cell < 10 && cnt + CL_NUM_POLICIES <= max_count; ++cell) {
        int dis = cell % CL_NUM_DISRUPTIONS;
        int load = cell % CL_NUM_LOADS;
        int rain = cell % CL_NUM_RAINS;
        int cap = cell % CL_NUM_CAPACITIES;
        int rule = cell % CL_NUM_RULES;
        int base_id = ((((dis * CL_NUM_LOADS + load) * CL_NUM_RAINS + rain) * CL_NUM_CAPACITIES + cap) * CL_NUM_RULES + rule) * CL_NUM_POLICIES;
        for (int p = 0; p < CL_NUM_POLICIES; ++p) {
            out[cnt++] = cl_decode_scenario(base_id + p);
        }
    }
    return cnt;
}

int cl_sentinel_cells(cl_scenario_spec_t *out, int max_count) {
    int cnt = 0;
    for (int d = 0; d < CL_NUM_DISRUPTIONS; ++d) {
        for (int rep = 0; rep < 4; ++rep) {
            if (cnt + CL_NUM_POLICIES > max_count) {
                return cnt;
            }
            int load = (d + rep * 2) % CL_NUM_LOADS;
            int rain = (d + rep) % CL_NUM_RAINS;
            int cap = rep % CL_NUM_CAPACITIES;
            int rule = (d + rep) % CL_NUM_RULES;
            int base_id = ((((d * CL_NUM_LOADS + load) * CL_NUM_RAINS + rain) * CL_NUM_CAPACITIES + cap) * CL_NUM_RULES + rule) * CL_NUM_POLICIES;
            for (int p = 0; p < CL_NUM_POLICIES; ++p) {
                out[cnt++] = cl_decode_scenario(base_id + p);
            }
        }
    }
    return cnt;
}
