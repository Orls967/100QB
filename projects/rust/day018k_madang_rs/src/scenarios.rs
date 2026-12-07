pub const NUM_DISRUPTIONS: usize = 10;
pub const NUM_CASE_REGIMES: usize = 9;
pub const NUM_CONN_REGIMES: usize = 5;
pub const NUM_CAP_LEVELS: usize = 4;
pub const NUM_RULES: usize = 6;
pub const NUM_POLICIES: usize = 9;

pub const TOTAL_SCENARIOS: usize =
    NUM_DISRUPTIONS * NUM_CASE_REGIMES * NUM_CONN_REGIMES * NUM_CAP_LEVELS * NUM_RULES * NUM_POLICIES; // 97_200

pub const DISRUPTION_NAMES: [&str; NUM_DISRUPTIONS] = [
    "D0_Nominal",
    "D1_OutbreakSurge",
    "D2_ConnectivityOutage",
    "D3_RoadFlood",
    "D4_SpecialistShortage",
    "D5_AmbulanceBreakdown",
    "D6_BedCapacityCut",
    "D7_PowerOutage",
    "D8_FundingGap",
    "D9_CompoundOutbreakFlood",
];

pub const CASE_REGIME_NAMES: [&str; NUM_CASE_REGIMES] = [
    "CASE_0_LowSteady",
    "CASE_1_ModSteady",
    "CASE_2_SeasonalDisease",
    "CASE_3_ShortOutbreakSpike",
    "CASE_4_RightTailSeverity",
    "CASE_5_MaternityCluster",
    "CASE_6_ChronicSteady",
    "CASE_7_SeasonShift",
    "CASE_8_VillageCorrelated",
];

pub const CONN_REGIME_NAMES: [&str; NUM_CONN_REGIMES] = [
    "CONN_0_StableGood",
    "CONN_1_StableWeak",
    "CONN_2_DailyIntermittent",
    "CONN_3_HeavyTailOutage",
    "CONN_4_LinkClusterCorr",
];

pub const CAP_LEVEL_NAMES: [&str; NUM_CAP_LEVELS] = [
    "CAP_0_Constrained",
    "CAP_1_Moderate",
    "CAP_2_Enhanced",
    "CAP_3_HighReserve",
];

pub const RULE_NAMES: [&str; NUM_RULES] = [
    "RULE_0_SeverityFirst",
    "RULE_1_WaitFirst",
    "RULE_2_CostFirst",
    "RULE_3_EquityFirst",
    "RULE_4_ContinuityFirst",
    "RULE_5_AdaptiveTriage",
];

pub const POLICY_NAMES: [&str; NUM_POLICIES] = [
    "POL_0_Control",
    "POL_1_TeleconsultExpand",
    "POL_2_ChwTriage",
    "POL_3_AmbulancePreposition",
    "POL_4_SeverityReferral",
    "POL_5_MobileUnits",
    "POL_6_StoreAndForward",
    "POL_7_RegionalBedPool",
    "POL_8_ComboTeleStoreForward",
];

#[derive(Clone, Copy, Debug)]
pub struct CapacitySpec {
    pub specialist_cap: i64,
    pub bed_cap: i64,
    pub amb_hours_per_tick: i64,
    pub init_waiting: i64,
    pub init_referrals: i64,
    pub init_amb_hours: i64,
}

pub fn capacity_spec(cap_level: usize) -> CapacitySpec {
    match cap_level {
        0 => CapacitySpec {
            specialist_cap: 28,
            bed_cap: 20,
            amb_hours_per_tick: 26,
            init_waiting: 18,
            init_referrals: 10,
            init_amb_hours: 32,
        },
        1 => CapacitySpec {
            specialist_cap: 42,
            bed_cap: 30,
            amb_hours_per_tick: 38,
            init_waiting: 16,
            init_referrals: 9,
            init_amb_hours: 46,
        },
        2 => CapacitySpec {
            specialist_cap: 58,
            bed_cap: 42,
            amb_hours_per_tick: 52,
            init_waiting: 14,
            init_referrals: 8,
            init_amb_hours: 62,
        },
        _ => CapacitySpec {
            specialist_cap: 76,
            bed_cap: 56,
            amb_hours_per_tick: 68,
            init_waiting: 12,
            init_referrals: 7,
            init_amb_hours: 80,
        },
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ScenarioConfig {
    pub scenario_id: usize,
    pub crn_base_id: usize,
    pub disruption: usize,
    pub case_regime: usize,
    pub conn_regime: usize,
    pub cap_level: usize,
    pub rule: usize,
    pub policy: usize,
    pub is_sentinel: bool,
}

pub fn decode_scenario(scenario_id: usize) -> ScenarioConfig {
    let policy = scenario_id % NUM_POLICIES;
    let rem = scenario_id / NUM_POLICIES;
    let rule = rem % NUM_RULES;
    let rem = rem / NUM_RULES;
    let cap_level = rem % NUM_CAP_LEVELS;
    let rem = rem / NUM_CAP_LEVELS;
    let conn_regime = rem % NUM_CONN_REGIMES;
    let rem = rem / NUM_CONN_REGIMES;
    let case_regime = rem % NUM_CASE_REGIMES;
    let disruption = rem / NUM_CASE_REGIMES;
    let crn_base_id = scenario_id / NUM_POLICIES;
    let is_sentinel = crn_base_id.is_multiple_of(1200);
    ScenarioConfig {
        scenario_id,
        crn_base_id,
        disruption,
        case_regime,
        conn_regime,
        cap_level,
        rule,
        policy,
        is_sentinel,
    }
}

pub fn crn_seed(crn_base_id: usize) -> u64 {
    0x7c31_5f9a_208b_4e11 ^ ((crn_base_id as u64).wrapping_mul(0x9e37_79b9_7f4a_7c15))
}

pub fn small_grid() -> Vec<usize> {
    let mut out = Vec::with_capacity(90);
    // 10 CRN base cells (covering D0, D1_OutbreakSurge, D2, D3, D4, D6, D9) x 9 policies = 90 scenarios
    let bases = [0usize, 18, 60, 1200, 1218, 2400, 3600, 4800, 7200, 9600];
    for b in bases {
        for p in 0..NUM_POLICIES {
            out.push(b * NUM_POLICIES + p);
        }
    }
    out
}
