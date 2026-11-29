//! Synthetic constants and 6-factor grid definitions for Teluk Nirmala.

pub const CITY_SIZE_M: f64 = 2400.0;
pub const N_DISTRICTS: usize = 4;
pub const N_LANDINGS: usize = 4;
pub const N_HUBS: usize = 3;
pub const N_MARKETS: usize = 16;
pub const N_NODES: usize = N_LANDINGS + N_HUBS + N_MARKETS; // 23
pub const N_STEPS: usize = 72; // 72 hourly steps
pub const T_COOL_C: f64 = 2.0;
pub const T_REF_C: f64 = 4.0;
pub const Q_SPOIL_MIN: f64 = 40.0;
pub const MAX_AGE_HR: usize = 48;
pub const ALPHA_EXPOSURE: f64 = 0.22; // synthetic quality loss per degC*h above T_ref
pub const ALPHA_AGE: f64 = 0.55; // synthetic quality loss per hour
pub const EQUAL_BUDGET_CAP: f64 = 120.0;

pub const DISTRICT_NAMES: [&str; N_DISTRICTS] = ["D0_TelukBarat", "D1_TanjungUtara", "D2_PelabuhanTimur", "D3_PesisirSelatan"];

#[derive(Clone, Copy)]
pub struct CatchSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub base_kg_hr: f64,
    pub morning_pulse: f64,
    pub west_bias: f64,
}

pub const CATCH_PATTERNS: [CatchSpec; 8] = [
    CatchSpec {
        idx: 0,
        code: "C0",
        name: "LowSteady",
        base_kg_hr: 180.0,
        morning_pulse: 1.15,
        west_bias: 1.00,
    },
    CatchSpec {
        idx: 1,
        code: "C1",
        name: "BalancedMorning",
        base_kg_hr: 260.0,
        morning_pulse: 1.45,
        west_bias: 1.00,
    },
    CatchSpec {
        idx: 2,
        code: "C2",
        name: "PeakPulse",
        base_kg_hr: 300.0,
        morning_pulse: 1.85,
        west_bias: 1.05,
    },
    CatchSpec {
        idx: 3,
        code: "C3",
        name: "WestLandingSurge",
        base_kg_hr: 290.0,
        morning_pulse: 1.35,
        west_bias: 1.55,
    },
    CatchSpec {
        idx: 4,
        code: "C4",
        name: "EastSeaHarvest",
        base_kg_hr: 310.0,
        morning_pulse: 1.40,
        west_bias: 0.65,
    },
    CatchSpec {
        idx: 5,
        code: "C5",
        name: "DoubleTide",
        base_kg_hr: 340.0,
        morning_pulse: 1.60,
        west_bias: 1.10,
    },
    CatchSpec {
        idx: 6,
        code: "C6",
        name: "HighUniform",
        base_kg_hr: 390.0,
        morning_pulse: 1.10,
        west_bias: 1.00,
    },
    CatchSpec {
        idx: 7,
        code: "C7",
        name: "ExtremeGlut",
        base_kg_hr: 450.0,
        morning_pulse: 1.75,
        west_bias: 1.25,
    },
];

#[allow(dead_code)]
#[derive(Clone, Copy)]
pub struct AmbientSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub t_mean_c: f64,
    pub t_amp_c: f64,
}

pub const AMBIENT_PATTERNS: [AmbientSpec; 4] = [
    AmbientSpec {
        idx: 0,
        code: "A0",
        name: "CoolBreeze",
        t_mean_c: 24.0,
        t_amp_c: 2.5,
    },
    AmbientSpec {
        idx: 1,
        code: "A1",
        name: "WarmCoast",
        t_mean_c: 28.5,
        t_amp_c: 3.0,
    },
    AmbientSpec {
        idx: 2,
        code: "A2",
        name: "HotMidday",
        t_mean_c: 31.5,
        t_amp_c: 4.0,
    },
    AmbientSpec {
        idx: 3,
        code: "A3",
        name: "Heatwave",
        t_mean_c: 34.5,
        t_amp_c: 4.5,
    },
];

#[derive(Clone, Copy)]
pub struct ColdPkgSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub cost_units: f64,
    pub transit_k: f64,       // warming rate during transit (lower = better insulation)
    pub ice_offset_c: f64,    // cooling boost at landing & transit
    pub hub_backup_frac: f64, // cooling retention during power outage [0, 1]
}

pub const COLD_PACKAGES: [ColdPkgSpec; 5] = [
    ColdPkgSpec {
        idx: 0,
        code: "K0",
        name: "Baseline_NoUpgrade",
        cost_units: 0.0,
        transit_k: 0.36,
        ice_offset_c: 0.0,
        hub_backup_frac: 0.0,
    },
    ColdPkgSpec {
        idx: 1,
        code: "K1",
        name: "InsulatedBoxes",
        cost_units: 120.0,
        transit_k: 0.14,
        ice_offset_c: 0.5,
        hub_backup_frac: 0.0,
    },
    ColdPkgSpec {
        idx: 2,
        code: "K2",
        name: "ScheduledIce",
        cost_units: 120.0,
        transit_k: 0.30,
        ice_offset_c: 4.2,
        hub_backup_frac: 0.25,
    },
    ColdPkgSpec {
        idx: 3,
        code: "K3",
        name: "HubBackupPower",
        cost_units: 120.0,
        transit_k: 0.36,
        ice_offset_c: 0.0,
        hub_backup_frac: 1.0,
    },
    ColdPkgSpec {
        idx: 4,
        code: "K4",
        name: "BalancedColdChain",
        cost_units: 120.0,
        transit_k: 0.23,
        ice_offset_c: 2.2,
        hub_backup_frac: 0.65,
    },
];

#[derive(Clone, Copy)]
pub struct DemandSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub scale: f64,
    pub morning_skew: f64,
    pub urban_bias: f64,
}

pub const DEMAND_PATTERNS: [DemandSpec; 4] = [
    DemandSpec {
        idx: 0,
        code: "D0",
        name: "UniformMarket",
        scale: 0.90,
        morning_skew: 1.00,
        urban_bias: 1.00,
    },
    DemandSpec {
        idx: 1,
        code: "D1",
        name: "MorningMarket",
        scale: 1.00,
        morning_skew: 1.45,
        urban_bias: 1.05,
    },
    DemandSpec {
        idx: 2,
        code: "D2",
        name: "EveningFeast",
        scale: 1.05,
        morning_skew: 0.72,
        urban_bias: 1.15,
    },
    DemandSpec {
        idx: 3,
        code: "D3",
        name: "PolarizedHubs",
        scale: 1.15,
        morning_skew: 1.15,
        urban_bias: 1.50,
    },
];

#[derive(Clone, Copy)]
pub struct DispatchSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
}

pub const DISPATCH_POLICIES: [DispatchSpec; 3] = [
    DispatchSpec {
        idx: 0,
        code: "P0",
        name: "FastestRoute",
    },
    DispatchSpec {
        idx: 1,
        code: "P1",
        name: "QualityUrgencyFEFO",
    },
    DispatchSpec {
        idx: 2,
        code: "P2",
        name: "BalancedEquity",
    },
];

#[derive(Clone, Copy)]
pub struct CapDisruptSpec {
    pub idx: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub fleet_cap_kg_hr: f64,
    pub hub_cap_kg: f64,
    pub outage_start: usize,
    pub outage_dur: usize,
    pub blocked_edge: Option<usize>,
}

pub const CAP_DISRUPTS: [CapDisruptSpec; 8] = [
    CapDisruptSpec {
        idx: 0,
        code: "W0",
        name: "Nominal_NoOutage",
        fleet_cap_kg_hr: 1100.0,
        hub_cap_kg: 3200.0,
        outage_start: 0,
        outage_dur: 0,
        blocked_edge: None,
    },
    CapDisruptSpec {
        idx: 1,
        code: "W1",
        name: "TightFleet_NoOutage",
        fleet_cap_kg_hr: 650.0,
        hub_cap_kg: 3000.0,
        outage_start: 0,
        outage_dur: 0,
        blocked_edge: None,
    },
    CapDisruptSpec {
        idx: 2,
        code: "W2",
        name: "SmallHub_NoOutage",
        fleet_cap_kg_hr: 1000.0,
        hub_cap_kg: 1600.0,
        outage_start: 0,
        outage_dur: 0,
        blocked_edge: None,
    },
    CapDisruptSpec {
        idx: 3,
        code: "W3",
        name: "PowerOutage_8h",
        fleet_cap_kg_hr: 1050.0,
        hub_cap_kg: 3000.0,
        outage_start: 24,
        outage_dur: 8,
        blocked_edge: None,
    },
    CapDisruptSpec {
        idx: 4,
        code: "W4",
        name: "PowerOutage_16h",
        fleet_cap_kg_hr: 1050.0,
        hub_cap_kg: 3000.0,
        outage_start: 20,
        outage_dur: 16,
        blocked_edge: None,
    },
    CapDisruptSpec {
        idx: 5,
        code: "W5",
        name: "LinkCut_8hOutage",
        fleet_cap_kg_hr: 950.0,
        hub_cap_kg: 2600.0,
        outage_start: 24,
        outage_dur: 8,
        blocked_edge: Some(10),
    },
    CapDisruptSpec {
        idx: 6,
        code: "W6",
        name: "TightFleet_16hOutage",
        fleet_cap_kg_hr: 700.0,
        hub_cap_kg: 2200.0,
        outage_start: 18,
        outage_dur: 16,
        blocked_edge: None,
    },
    CapDisruptSpec {
        idx: 7,
        code: "W7",
        name: "SevereCompound",
        fleet_cap_kg_hr: 620.0,
        hub_cap_kg: 1600.0,
        outage_start: 16,
        outage_dur: 18,
        blocked_edge: Some(10),
    },
];
