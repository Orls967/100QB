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
    "MountainStations",
    "CoastBuoys",
    "UrbanSensors",
    "FarmSensors",
    "RainGauges",
    "WindMasts",
    "RadiosondeSites",
    "RadarSites",
    "SatelliteLinks",
    "DataLoggers",
    "RelayTowers",
    "SolarPowerUnits",
    "BatteryPacks",
    "MaintenanceCrews",
    "CalibrationLabs",
    "QualityControlDesks",
    "InterpolationGrids",
    "AssimilationCycles",
    "ForecastModels",
    "EnsembleRuns",
    "WarningDesks",
    "FloodGauges",
    "SnowStations",
    "FogSensors",
    "LightningDetectors",
    "AirQualityNodes",
    "SoilMoistureProbes",
    "DataArchives",
    "FundingPrograms",
    "EmergencyTeams",
];

pub const FAMILY_NAMES: [&str; NUM_FAMILIES] = [
    "MountainObserver",
    "BuoyMaintainer",
    "UrbanNodeKeeper",
    "AgriProbeTech",
    "RainGaugeReader",
    "WindMastTech",
    "SondeLauncher",
    "RadarOperator",
    "SatLinkEngineer",
    "LoggerTechnician",
    "RelayRigger",
    "SolarBatteryTech",
    "FieldRepairCrew",
    "CalibrationAnalyst",
    "QcDeskReviewer",
    "GridInterpolator",
    "AssimilationSci",
    "ForecastModeler",
    "EnsembleOperator",
    "WarningOfficer",
    "ArchiveSteward",
    "EmergencyLiaison",
];

#[derive(Clone, Debug)]
pub struct RoleSpec {
    pub id: usize,
    pub family_id: usize,
    pub code: String,
    pub name: String,
    pub mandate: String,
    pub auth_level: u8,
    pub action_kind: String,
}

#[derive(Clone, Debug)]
pub struct EntitySpec {
    pub id: usize,
    pub code: String,
    pub role_id: usize,
    pub ecosystem_id: usize,
    pub cluster_id: usize,
    pub downstream_eco: usize,
    pub neighbor_eco: usize,
    pub obs_rate_mult: f64,
    pub hazard_rate: f64,
    pub noise_sigma: f64,
    pub bw_cost_per_obs: f64,
    pub skill_weight: f64,
}

#[derive(Clone, Debug)]
pub struct ObsEdge {
    pub from_eco: usize,
    pub to_eco: usize,
    pub share: f64,
}

pub struct Registry {
    pub roles: Vec<RoleSpec>,
    pub entities: Vec<EntitySpec>,
    pub edges: Vec<ObsEdge>,
    pub eco_clusters: [usize; NUM_ECOSYSTEMS],
    pub eco_downstream: [usize; NUM_ECOSYSTEMS],
}

pub fn eco_cluster(eco_id: usize) -> usize {
    match eco_id {
        0 | 22 | 21 => 0,
        1 | 23 | 4 => 1,
        2 | 25 | 24 => 2,
        3 | 26 | 5 => 3,
        6..=8 => 4,
        9 | 10 => 5,
        11 | 12 => 6,
        13 | 14 => 7,
        15..=17 => 8,
        _ => 9,
    }
}

pub fn eco_downstream_target(eco_id: usize) -> usize {
    match eco_id {
        0..=7 | 21..=26 => 9,
        9 => 10,
        10 => 8,
        8 => 15,
        15 => 16,
        16 => 17,
        17 => 18,
        18 => 19,
        19 => 20,
        11 | 12 => 10,
        13 | 14 => 0,
        _ => 27,
    }
}

impl Registry {
    pub fn build() -> Self {
        let mut roles = Vec::with_capacity(NUM_ROLES);
        for (fam, &fam_name) in FAMILY_NAMES.iter().enumerate().take(NUM_FAMILIES) {
            for sub in 0..ROLES_PER_FAMILY {
                let id = fam * ROLES_PER_FAMILY + sub;
                let ak = match fam % 6 {
                    0 => "collect_weather_obs",
                    1 => "relay_sat_transmit",
                    2 => "repair_calibrate_sensor",
                    3 => "qc_screen_observations",
                    4 => "interpolate_assimilate",
                    _ => "forecast_issue_warning",
                };
                roles.push(RoleSpec {
                    id,
                    family_id: fam,
                    code: format!("ROLE_{:03}", id),
                    name: format!("{}_{:02}", fam_name, sub + 1),
                    mandate: format!("Synthetic weather network role {} tier {}", fam_name, sub + 1),
                    auth_level: ((fam + sub) % 5 + 1) as u8,
                    action_kind: ak.to_string(),
                });
            }
        }

        let mut entities = Vec::with_capacity(NUM_ENTITIES);
        for eco in 0..NUM_ECOSYSTEMS {
            let cl = eco_cluster(eco);
            let ds = eco_downstream_target(eco);
            let nb = (eco + 1) % NUM_ECOSYSTEMS;
            for slot in 0..ENTITIES_PER_ECO {
                let id = eco * ENTITIES_PER_ECO + slot;
                entities.push(EntitySpec {
                    id,
                    code: format!("ENT_{:04}", id),
                    role_id: id % NUM_ROLES,
                    ecosystem_id: eco,
                    cluster_id: cl,
                    downstream_eco: ds,
                    neighbor_eco: nb,
                    obs_rate_mult: 0.72 + 0.04 * ((id % 11) as f64),
                    hazard_rate: 0.015 + 0.003 * ((eco + slot) % 9) as f64,
                    noise_sigma: 0.12 + 0.025 * ((eco % 7) as f64),
                    bw_cost_per_obs: 0.85 + 0.05 * ((slot % 6) as f64),
                    skill_weight: 0.65 + 0.04 * ((eco % 8) as f64),
                });
            }
        }

        let edges = vec![
            ObsEdge { from_eco: 0, to_eco: 9, share: 1.0 },
            ObsEdge { from_eco: 1, to_eco: 9, share: 1.0 },
            ObsEdge { from_eco: 2, to_eco: 9, share: 1.0 },
            ObsEdge { from_eco: 3, to_eco: 9, share: 1.0 },
            ObsEdge { from_eco: 4, to_eco: 9, share: 1.0 },
            ObsEdge { from_eco: 5, to_eco: 9, share: 1.0 },
            ObsEdge { from_eco: 9, to_eco: 10, share: 0.75 },
            ObsEdge { from_eco: 9, to_eco: 8, share: 0.25 },
            ObsEdge { from_eco: 10, to_eco: 15, share: 1.0 },
            ObsEdge { from_eco: 8, to_eco: 15, share: 1.0 },
            ObsEdge { from_eco: 15, to_eco: 16, share: 1.0 },
            ObsEdge { from_eco: 16, to_eco: 17, share: 1.0 },
            ObsEdge { from_eco: 17, to_eco: 18, share: 1.0 },
            ObsEdge { from_eco: 18, to_eco: 19, share: 1.0 },
            ObsEdge { from_eco: 19, to_eco: 20, share: 1.0 },
            ObsEdge { from_eco: 11, to_eco: 10, share: 1.0 },
            ObsEdge { from_eco: 12, to_eco: 10, share: 1.0 },
            ObsEdge { from_eco: 13, to_eco: 0, share: 1.0 },
            ObsEdge { from_eco: 14, to_eco: 0, share: 1.0 },
        ];

        let mut eco_clusters = [0usize; NUM_ECOSYSTEMS];
        let mut eco_downstream = [0usize; NUM_ECOSYSTEMS];
        for eco in 0..NUM_ECOSYSTEMS {
            eco_clusters[eco] = eco_cluster(eco);
            eco_downstream[eco] = eco_downstream_target(eco);
        }

        Self {
            roles,
            entities,
            edges,
            eco_clusters,
            eco_downstream,
        }
    }
}
