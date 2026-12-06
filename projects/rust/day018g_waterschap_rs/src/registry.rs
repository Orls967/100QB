pub const NUM_ENTITIES: usize = 1020;
pub const NUM_FAMILIES: usize = 22;
pub const ROLES_PER_FAMILY: usize = 15;
pub const NUM_ROLES: usize = NUM_FAMILIES * ROLES_PER_FAMILY;
pub const NUM_ECOSYSTEMS: usize = 30;
pub const ENTITIES_PER_ECO: usize = 34;
pub const DIRECTED_PAIRS: usize = NUM_ENTITIES * (NUM_ENTITIES - 1);
pub const NUM_TIME_STEPS: usize = 630;
pub const NUM_STAGES: usize = 165;
pub const NUM_CLUSTERS: usize = 10;

pub const ECOSYSTEM_NAMES: [&str; NUM_ECOSYSTEMS] = [
    "UpperReaches",
    "MidDelta",
    "Harbors",
    "IrrigationCanals",
    "TributaryCatchments",
    "ErodingBanks",
    "Floodplains",
    "Levees",
    "Weirs",
    "SedimentTraps",
    "Reservoirs",
    "NavigationChannels",
    "DredgingFleets",
    "SpoilDisposalSites",
    "BeneficialReuseSites",
    "CoastalMouths",
    "Wetlands",
    "FarmPlots",
    "SandQuarries",
    "ConstructionSites",
    "GaugeStations",
    "FloodForecasts",
    "PumpStations",
    "DrainageDitches",
    "WaterBoards",
    "LevyCollectors",
    "PermitDesks",
    "EnvironmentalMonitors",
    "FishHabitats",
    "EmergencyCrews",
];

pub const FAMILY_NAMES: [&str; NUM_FAMILIES] = [
    "HeadwaterSteward",
    "TributaryScout",
    "BankStabilizer",
    "WeirOperator",
    "TrapMaintainer",
    "ReservoirController",
    "DeltaHydrologist",
    "FloodplainKeeper",
    "LeveeInspector",
    "CanalDispatcher",
    "PumpEngineer",
    "DrainageWarden",
    "ChannelPilot",
    "DredgeMaster",
    "SpoilHauler",
    "ReusePlanner",
    "MouthSurveyor",
    "WetlandEcologist",
    "GaugeTechnician",
    "BoardTreasurer",
    "PermitOfficer",
    "EmergencyResponder",
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ReachTier {
    Headwater,
    MidRiver,
    Delta,
    EstuaryHarbor,
    CanalDiversion,
    SupportFleet,
    GovernanceMonitor,
}

#[derive(Clone, Debug)]
pub struct RoleSpec {
    pub id: usize,
    pub family_id: usize,
    pub code: String,
    pub name: String,
    pub mandate: String,
    pub authorization_level: u8,
    pub action_kind: String,
}

#[derive(Clone, Debug)]
pub struct EntitySpec {
    pub id: usize,
    pub code: String,
    pub role_id: usize,
    pub ecosystem_id: usize,
    pub cluster_id: usize,
    pub reach_tier: ReachTier,
    pub downstream_eco: usize,
    pub diversion_eco: Option<usize>,
    pub base_erodibility: f64,
    pub transport_capacity: f64,
    pub channel_depth_m: f64,
    pub flood_threshold_m: f64,
    pub habitat_sensitivity: f64,
    pub nav_importance: f64,
}

#[derive(Clone, Debug)]
pub struct RiverEdge {
    pub from_eco: usize,
    pub to_eco: usize,
    pub flow_share: f64,
    pub is_diversion: bool,
}

pub struct Registry {
    pub roles: Vec<RoleSpec>,
    pub entities: Vec<EntitySpec>,
    pub river_edges: Vec<RiverEdge>,
    pub eco_clusters: [usize; NUM_ECOSYSTEMS],
    pub eco_downstream: [usize; NUM_ECOSYSTEMS],
}

pub fn eco_cluster(eco_id: usize) -> usize {
    match eco_id {
        0 | 4 | 5 => 0,
        8..=10 => 1,
        1 | 6 | 7 => 2,
        2 | 11 | 15 => 3,
        3 | 22 | 23 => 4,
        12..=14 => 5,
        16 | 27 | 28 => 6,
        17..=19 => 7,
        20 | 21 | 29 => 8,
        _ => 9,
    }
}

pub fn eco_tier(eco_id: usize) -> ReachTier {
    match eco_id {
        0 | 4 => ReachTier::Headwater,
        5 | 8 | 9 | 10 => ReachTier::MidRiver,
        1 | 6 | 7 | 16 | 17 | 28 => ReachTier::Delta,
        2 | 11 | 15 => ReachTier::EstuaryHarbor,
        3 | 22 | 23 => ReachTier::CanalDiversion,
        12 | 13 | 14 | 18 | 19 | 29 => ReachTier::SupportFleet,
        _ => ReachTier::GovernanceMonitor,
    }
}

pub fn eco_downstream_target(eco_id: usize) -> usize {
    match eco_id {
        0 => 5,  // UpperReaches -> ErodingBanks
        4 => 9,  // TributaryCatchments -> SedimentTraps
        5 => 8,  // ErodingBanks -> Weirs
        8 => 9,  // Weirs -> SedimentTraps
        9 => 10, // SedimentTraps -> Reservoirs
        10 => 1, // Reservoirs -> MidDelta
        1 => 11, // MidDelta -> NavigationChannels
        6 => 1,  // Floodplains -> MidDelta
        7 => 1,  // Levees -> MidDelta
        11 => 2, // NavigationChannels -> Harbors
        2 => 15, // Harbors -> CoastalMouths
        3 => 22, // IrrigationCanals -> PumpStations
        22 => 23,// PumpStations -> DrainageDitches
        23 => 16,// DrainageDitches -> Wetlands
        16 => 15,// Wetlands -> CoastalMouths
        17 => 23,// FarmPlots -> DrainageDitches
        18 => 5, // SandQuarries -> ErodingBanks
        19 => 14,// ConstructionSites -> BeneficialReuseSites
        _ => 15, // CoastalMouths sink
    }
}

impl Registry {
    pub fn build() -> Self {
        let mut roles = Vec::with_capacity(NUM_ROLES);
        for (fam, &fam_name) in FAMILY_NAMES.iter().enumerate().take(NUM_FAMILIES) {
            for sub in 0..ROLES_PER_FAMILY {
                let id = fam * ROLES_PER_FAMILY + sub;
                let auth = ((fam + sub) % 5 + 1) as u8;
                let action_kind = match fam % 6 {
                    0 => "monitor_flow_load",
                    1 => "stabilize_bank_trap",
                    2 => "divert_canal_pump",
                    3 => "schedule_dredge_fleet",
                    4 => "dispose_reuse_spoil",
                    _ => "govern_levy_permit",
                };
                roles.push(RoleSpec {
                    id,
                    family_id: fam,
                    code: format!("ROLE_{:03}", id),
                    name: format!("{}_{:02}", fam_name, sub + 1),
                    mandate: format!("Synthesize {} tier-{} sediment and dredging action", fam_name, sub + 1),
                    authorization_level: auth,
                    action_kind: action_kind.to_string(),
                });
            }
        }

        let mut entities = Vec::with_capacity(NUM_ENTITIES);
        for eco_id in 0..NUM_ECOSYSTEMS {
            let cl = eco_cluster(eco_id);
            let tier = eco_tier(eco_id);
            let ds = eco_downstream_target(eco_id);
            let div = if eco_id == 10 || eco_id == 1 { Some(3) } else { None };
            for slot in 0..ENTITIES_PER_ECO {
                let id = eco_id * ENTITIES_PER_ECO + slot;
                let role_id = id % NUM_ROLES;
                let erod = 0.70 + 0.04 * ((id % 13) as f64) + 0.08 * ((eco_id % 5) as f64);
                let cap = 85.0 + 9.0 * ((eco_id % 7) as f64) + 2.5 * ((slot % 9) as f64);
                let depth = 3.2 + 0.15 * ((eco_id % 6) as f64) + 0.04 * ((slot % 7) as f64);
                let flood_th = depth + 1.4 + 0.08 * ((eco_id % 4) as f64);
                let hab_sens = 0.20 + 0.05 * ((eco_id % 11) as f64);
                let nav_imp = 0.35 + 0.06 * ((eco_id % 9) as f64);
                entities.push(EntitySpec {
                    id,
                    code: format!("ENT_{:04}", id),
                    role_id,
                    ecosystem_id: eco_id,
                    cluster_id: cl,
                    reach_tier: tier,
                    downstream_eco: ds,
                    diversion_eco: div,
                    base_erodibility: erod,
                    transport_capacity: cap,
                    channel_depth_m: depth,
                    flood_threshold_m: flood_th,
                    habitat_sensitivity: hab_sens,
                    nav_importance: nav_imp,
                });
            }
        }

        let river_edges = vec![
            RiverEdge { from_eco: 0, to_eco: 5, flow_share: 1.0, is_diversion: false },
            RiverEdge { from_eco: 4, to_eco: 9, flow_share: 1.0, is_diversion: false },
            RiverEdge { from_eco: 5, to_eco: 8, flow_share: 1.0, is_diversion: false },
            RiverEdge { from_eco: 8, to_eco: 9, flow_share: 1.0, is_diversion: false },
            RiverEdge { from_eco: 9, to_eco: 10, flow_share: 1.0, is_diversion: false },
            RiverEdge { from_eco: 10, to_eco: 1, flow_share: 0.88, is_diversion: false },
            RiverEdge { from_eco: 10, to_eco: 3, flow_share: 0.12, is_diversion: true },
            RiverEdge { from_eco: 6, to_eco: 1, flow_share: 1.0, is_diversion: false },
            RiverEdge { from_eco: 7, to_eco: 1, flow_share: 1.0, is_diversion: false },
            RiverEdge { from_eco: 1, to_eco: 11, flow_share: 0.90, is_diversion: false },
            RiverEdge { from_eco: 1, to_eco: 3, flow_share: 0.10, is_diversion: true },
            RiverEdge { from_eco: 11, to_eco: 2, flow_share: 1.0, is_diversion: false },
            RiverEdge { from_eco: 2, to_eco: 15, flow_share: 1.0, is_diversion: false },
            RiverEdge { from_eco: 3, to_eco: 22, flow_share: 1.0, is_diversion: true },
            RiverEdge { from_eco: 22, to_eco: 23, flow_share: 1.0, is_diversion: true },
            RiverEdge { from_eco: 23, to_eco: 16, flow_share: 1.0, is_diversion: true },
            RiverEdge { from_eco: 16, to_eco: 15, flow_share: 1.0, is_diversion: false },
        ];

        let mut eco_clusters = [0usize; NUM_ECOSYSTEMS];
        let mut eco_downstream = [0usize; NUM_ECOSYSTEMS];
        for eco_id in 0..NUM_ECOSYSTEMS {
            eco_clusters[eco_id] = eco_cluster(eco_id);
            eco_downstream[eco_id] = eco_downstream_target(eco_id);
        }

        Self {
            roles,
            entities,
            river_edges,
            eco_clusters,
            eco_downstream,
        }
    }
}
