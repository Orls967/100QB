//! Synthetic constants and factorial factor definitions for Kota Wanasagara.

pub const CITY_SIZE_M: f64 = 2400.0;
pub const N_DISTRICTS: usize = 4;
pub const N_ROAD_NODES: usize = 16;
pub const N_POWER_NODES: usize = 16;
pub const N_WATER_NODES: usize = 16;
pub const N_FACILITIES: usize = 12;
pub const N_TOTAL_NODES: usize = N_ROAD_NODES + N_POWER_NODES + N_WATER_NODES + N_FACILITIES; // 60 >= 48
pub const N_STEPS: usize = 48; // 48 discrete steps x 2h = 96h recovery horizon
pub const STEP_HOURS: f64 = 2.0;
pub const EQUAL_BUDGET_CAP: f64 = 120.0;

pub const DISTRICT_NAMES: [&str; N_DISTRICTS] = ["D0_BaratDaya", "D1_BaratLaut", "D2_TimurLaut", "D3_Tenggara"];

#[derive(Clone, Copy)]
pub struct QuakeSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub epi_x: f64,
    pub epi_y: f64,
    pub i0: f64,       // synthetic peak intensity at epicenter
    pub r_char: f64,   // characteristic decay radius (m)
    pub dir_x: f64,    // rupture directivity unit x
    pub dir_y: f64,    // rupture directivity unit y
    pub dir_gain: f64, // directional amplification factor
}

pub const QUAKES: [QuakeSpec; 8] = [
    QuakeSpec {
        idx: 0,
        code: "Q0",
        name: "MildFarWest",
        epi_x: -400.0,
        epi_y: 1200.0,
        i0: 0.48,
        r_char: 1400.0,
        dir_x: 1.0,
        dir_y: 0.0,
        dir_gain: 0.12,
    },
    QuakeSpec {
        idx: 1,
        code: "Q1",
        name: "ModerateCentral",
        epi_x: 1200.0,
        epi_y: 1200.0,
        i0: 0.68,
        r_char: 1100.0,
        dir_x: 0.707,
        dir_y: 0.707,
        dir_gain: 0.15,
    },
    QuakeSpec {
        idx: 2,
        code: "Q2",
        name: "ShallowSouth",
        epi_x: 1200.0,
        epi_y: 350.0,
        i0: 0.76,
        r_char: 950.0,
        dir_x: 0.0,
        dir_y: 1.0,
        dir_gain: 0.18,
    },
    QuakeSpec {
        idx: 3,
        code: "Q3",
        name: "NorthFault",
        epi_x: 1050.0,
        epi_y: 2050.0,
        i0: 0.80,
        r_char: 1000.0,
        dir_x: 1.0,
        dir_y: 0.0,
        dir_gain: 0.20,
    },
    QuakeSpec {
        idx: 4,
        code: "Q4",
        name: "EastPortRupture",
        epi_x: 2150.0,
        epi_y: 1100.0,
        i0: 0.84,
        r_char: 1050.0,
        dir_x: -1.0,
        dir_y: 0.0,
        dir_gain: 0.22,
    },
    QuakeSpec {
        idx: 5,
        code: "Q5",
        name: "DeepRegional",
        epi_x: 600.0,
        epi_y: 600.0,
        i0: 0.74,
        r_char: 1750.0,
        dir_x: 0.707,
        dir_y: 0.707,
        dir_gain: 0.10,
    },
    QuakeSpec {
        idx: 6,
        code: "Q6",
        name: "DualCorridorStrong",
        epi_x: 1450.0,
        epi_y: 1350.0,
        i0: 0.92,
        r_char: 1150.0,
        dir_x: -0.707,
        dir_y: -0.707,
        dir_gain: 0.22,
    },
    QuakeSpec {
        idx: 7,
        code: "Q7",
        name: "SevereNearCentral",
        epi_x: 1150.0,
        epi_y: 1150.0,
        i0: 1.05,
        r_char: 1250.0,
        dir_x: 1.0,
        dir_y: 0.0,
        dir_gain: 0.25,
    },
];

#[derive(Clone, Copy)]
pub struct SoilSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub amp_base: f64,
    pub soft_basin_bonus: f64, // extra amplification in low-x/low-y basin
}

pub const SOILS: [SoilSpec; 4] = [
    SoilSpec {
        idx: 0,
        code: "G0",
        name: "FirmRock",
        amp_base: 0.85,
        soft_basin_bonus: 0.00,
    },
    SoilSpec {
        idx: 1,
        code: "G1",
        name: "StiffAlluvium",
        amp_base: 1.00,
        soft_basin_bonus: 0.08,
    },
    SoilSpec {
        idx: 2,
        code: "G2",
        name: "SoftBasin",
        amp_base: 1.15,
        soft_basin_bonus: 0.22,
    },
    SoilSpec {
        idx: 3,
        code: "G3",
        name: "LiquefiableEdge",
        amp_base: 1.24,
        soft_basin_bonus: 0.30,
    },
];

#[derive(Clone, Copy)]
pub struct RetrofitSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub cost_units: f64,
    pub fac_hardening: f64,   // fractional reduction in effective shaking for facilities
    pub road_hardening: f64,  // fractional reduction for road edges/bridges
    pub util_redundancy: f64, // fractional reduction for power/water components
}

pub const RETROFITS: [RetrofitSpec; 5] = [
    RetrofitSpec {
        idx: 0,
        code: "R0",
        name: "Baseline_NoRetrofit",
        cost_units: 0.0,
        fac_hardening: 0.00,
        road_hardening: 0.00,
        util_redundancy: 0.00,
    },
    RetrofitSpec {
        idx: 1,
        code: "R1",
        name: "FacilityHardening",
        cost_units: 120.0,
        fac_hardening: 0.45,
        road_hardening: 0.00,
        util_redundancy: 0.05,
    },
    RetrofitSpec {
        idx: 2,
        code: "R2",
        name: "RoadBridgeReinforce",
        cost_units: 120.0,
        fac_hardening: 0.05,
        road_hardening: 0.48,
        util_redundancy: 0.00,
    },
    RetrofitSpec {
        idx: 3,
        code: "R3",
        name: "UtilityRedundancy",
        cost_units: 120.0,
        fac_hardening: 0.05,
        road_hardening: 0.00,
        util_redundancy: 0.44,
    },
    RetrofitSpec {
        idx: 4,
        code: "R4",
        name: "BalancedPortfolio",
        cost_units: 120.0,
        fac_hardening: 0.22,
        road_hardening: 0.22,
        util_redundancy: 0.20,
    },
];

#[derive(Clone, Copy)]
pub struct DepConfigSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub water_needs_power: bool,
    pub fac_needs_power: bool,
    pub fac_needs_water: bool,
    pub fac_needs_road: bool,
}

pub const DEP_CONFIGS: [DepConfigSpec; 4] = [
    DepConfigSpec {
        idx: 0,
        code: "D0",
        name: "StrictCoupled_All",
        water_needs_power: true,
        fac_needs_power: true,
        fac_needs_water: true,
        fac_needs_road: true,
    },
    DepConfigSpec {
        idx: 1,
        code: "D1",
        name: "UtilityCoupled_NoRoadGate",
        water_needs_power: true,
        fac_needs_power: true,
        fac_needs_water: true,
        fac_needs_road: false,
    },
    DepConfigSpec {
        idx: 2,
        code: "D2",
        name: "PowerAndRoad_WaterBackup",
        water_needs_power: false,
        fac_needs_power: true,
        fac_needs_water: false,
        fac_needs_road: true,
    },
    DepConfigSpec {
        idx: 3,
        code: "D3",
        name: "LooseDecoupled_RoadOnly",
        water_needs_power: false,
        fac_needs_power: false,
        fac_needs_water: false,
        fac_needs_road: true,
    },
];

#[derive(Clone, Copy)]
pub struct CrewPolicySpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
}

pub const CREW_POLICIES: [CrewPolicySpec; 3] = [
    CrewPolicySpec {
        idx: 0,
        code: "C0",
        name: "NearestFirst",
    },
    CrewPolicySpec {
        idx: 1,
        code: "C1",
        name: "CriticalWeightFirst",
    },
    CrewPolicySpec {
        idx: 2,
        code: "C2",
        name: "BalancedTravelService",
    },
];

#[allow(dead_code)]
#[derive(Clone, Copy)]
pub struct ResponseCapSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub n_crews: usize,
    pub delay_steps: usize,
    pub repair_speed: f64, // multiplier on repair duration (lower = faster)
}

pub const RESPONSE_CAPS: [ResponseCapSpec; 8] = [
    ResponseCapSpec {
        idx: 0,
        code: "P0",
        name: "2Crews_Delay2_Slow",
        n_crews: 2,
        delay_steps: 2,
        repair_speed: 1.25,
    },
    ResponseCapSpec {
        idx: 1,
        code: "P1",
        name: "2Crews_Delay0_Std",
        n_crews: 2,
        delay_steps: 0,
        repair_speed: 1.00,
    },
    ResponseCapSpec {
        idx: 2,
        code: "P2",
        name: "3Crews_Delay1_Std",
        n_crews: 3,
        delay_steps: 1,
        repair_speed: 1.00,
    },
    ResponseCapSpec {
        idx: 3,
        code: "P3",
        name: "3Crews_Delay0_Fast",
        n_crews: 3,
        delay_steps: 0,
        repair_speed: 0.80,
    },
    ResponseCapSpec {
        idx: 4,
        code: "P4",
        name: "4Crews_Delay2_Std",
        n_crews: 4,
        delay_steps: 2,
        repair_speed: 1.00,
    },
    ResponseCapSpec {
        idx: 5,
        code: "P5",
        name: "4Crews_Delay0_Std",
        n_crews: 4,
        delay_steps: 0,
        repair_speed: 1.00,
    },
    ResponseCapSpec {
        idx: 6,
        code: "P6",
        name: "5Crews_Delay1_Fast",
        n_crews: 5,
        delay_steps: 1,
        repair_speed: 0.80,
    },
    ResponseCapSpec {
        idx: 7,
        code: "P7",
        name: "5Crews_Delay0_Rapid",
        n_crews: 5,
        delay_steps: 0,
        repair_speed: 0.65,
    },
];
