pub const NUM_DISRUPTIONS: usize = 10;
pub const NUM_WX_REGIMES: usize = 9;
pub const NUM_SENSOR_REGIMES: usize = 5;
pub const NUM_CAP_LEVELS: usize = 4;
pub const NUM_RULES: usize = 6;
pub const NUM_POLICIES: usize = 9;

pub const TOTAL_SCENARIOS: usize =
    NUM_DISRUPTIONS * NUM_WX_REGIMES * NUM_SENSOR_REGIMES * NUM_CAP_LEVELS * NUM_RULES * NUM_POLICIES;

pub const DISRUPTION_NAMES: [&str; NUM_DISRUPTIONS] = [
    "D0_Nominal",
    "D1_StormFront",
    "D2_CommsOutage",
    "D3_SensorBatchFailure",
    "D4_PowerLoss",
    "D5_CalibrationDrift",
    "D6_BudgetCut",
    "D7_AccessBlocked",
    "D8_SpuriousData",
    "D9_CompoundStormOutage",
];

pub const WX_REGIME_NAMES: [&str; NUM_WX_REGIMES] = [
    "WX_0_CalmSteady",
    "WX_1_SmoothSeasonal",
    "WX_2_FrontalPassage",
    "WX_3_ShortConvectiveStorm",
    "WX_4_HeavyTailStorm",
    "WX_5_CoastalFog",
    "WX_6_MountainGradient",
    "WX_7_RegimeShift",
    "WX_8_ClusterCorrelated",
];

pub const SENSOR_REGIME_NAMES: [&str; NUM_SENSOR_REGIMES] = [
    "SENSOR_0_Reliable",
    "SENSOR_1_RareIndependent",
    "SENSOR_2_BatchClustered",
    "SENSOR_3_PowerDriven",
    "SENSOR_4_WeatherCorrelated",
];

pub const CAP_LEVEL_NAMES: [&str; NUM_CAP_LEVELS] = [
    "CAP_0_Constrained",
    "CAP_1_Moderate",
    "CAP_2_Enhanced",
    "CAP_3_HighReserve",
];

pub const RULE_NAMES: [&str; NUM_RULES] = [
    "RULE_0_CoverageFirst",
    "RULE_1_ForecastSkillFirst",
    "RULE_2_CostFirst",
    "RULE_3_WarningLeadFirst",
    "RULE_4_RepairFirst",
    "RULE_5_AdaptiveDeployment",
];

pub const POLICY_NAMES: [&str; NUM_POLICIES] = [
    "POL_0_Control",
    "POL_1_RedundantSensors",
    "POL_2_PreventiveMaintenance",
    "POL_3_AdaptiveSampling",
    "POL_4_StrictQC",
    "POL_5_EnsembleForecast",
    "POL_6_MeshRelay",
    "POL_7_CommunitySensors",
    "POL_8_ComboRedundantMaint",
];

#[derive(Clone, Copy, Debug)]
pub struct CapacitySpec {
    pub bw_per_tick: i64,
    pub repair_crews: i64,
    pub assim_compute_cap: i64,
    pub init_sensors: i64,
}

pub fn capacity_spec(cap_level: usize) -> CapacitySpec {
    match cap_level {
        0 => CapacitySpec {
            bw_per_tick: 140,
            repair_crews: 4,
            assim_compute_cap: 150,
            init_sensors: 900,
        },
        1 => CapacitySpec {
            bw_per_tick: 195,
            repair_crews: 6,
            assim_compute_cap: 210,
            init_sensors: 1020,
        },
        2 => CapacitySpec {
            bw_per_tick: 260,
            repair_crews: 8,
            assim_compute_cap: 280,
            init_sensors: 1140,
        },
        _ => CapacitySpec {
            bw_per_tick: 340,
            repair_crews: 11,
            assim_compute_cap: 370,
            init_sensors: 1260,
        },
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ScenarioParams {
    pub scenario_id: usize,
    pub disruption: usize,
    pub wx_regime: usize,
    pub sensor_regime: usize,
    pub cap_level: usize,
    pub rule: usize,
    pub policy: usize,
    pub crn_base_id: usize,
    pub is_sentinel: bool,
}

pub fn decode_scenario(scenario_id: usize) -> ScenarioParams {
    let policy = scenario_id % NUM_POLICIES;
    let r0 = scenario_id / NUM_POLICIES;
    let rule = r0 % NUM_RULES;
    let r1 = r0 / NUM_RULES;
    let cap_level = r1 % NUM_CAP_LEVELS;
    let r2 = r1 / NUM_CAP_LEVELS;
    let sensor_regime = r2 % NUM_SENSOR_REGIMES;
    let r3 = r2 / NUM_SENSOR_REGIMES;
    let wx_regime = r3 % NUM_WX_REGIMES;
    let disruption = r3 / NUM_WX_REGIMES;
    let crn_base_id = scenario_id / NUM_POLICIES;
    let is_sentinel = scenario_id.is_multiple_of(1080)
        || (disruption <= 2 && wx_regime == 2 && sensor_regime == 1 && cap_level == 1 && rule == 0);
    ScenarioParams {
        scenario_id,
        disruption,
        wx_regime,
        sensor_regime,
        cap_level,
        rule,
        policy,
        crn_base_id,
        is_sentinel,
    }
}

pub fn crn_seed(crn_base_id: usize) -> u64 {
    (crn_base_id as u64)
        .wrapping_add(1)
        .wrapping_mul(0xD6E8_FEB8_6659_FD93)
        ^ 0xA5A5_5A5A_1234_5678
}

pub fn small_grid() -> Vec<usize> {
    let mut ids = Vec::with_capacity(90);
    for d in 0..5 {
        for p in 0..NUM_POLICIES {
            let sid = ((((d * NUM_WX_REGIMES + (d % 3)) * NUM_SENSOR_REGIMES + (d % 2))
                * NUM_CAP_LEVELS
                + 1)
                * NUM_RULES
                + (d % NUM_RULES))
                * NUM_POLICIES
                + p;
            ids.push(sid);
        }
    }
    for wx in 0..5 {
        for p in 0..NUM_POLICIES {
            let sid = ((((5 * NUM_WX_REGIMES + wx) * NUM_SENSOR_REGIMES + (wx % NUM_SENSOR_REGIMES))
                * NUM_CAP_LEVELS
                + (wx % NUM_CAP_LEVELS))
                * NUM_RULES
                + (wx % NUM_RULES))
                * NUM_POLICIES
                + p;
            ids.push(sid);
        }
    }
    ids
}
