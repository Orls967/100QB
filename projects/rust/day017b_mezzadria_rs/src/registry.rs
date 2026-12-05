//! Registry of 30 agricultural ecosystems (4 locked + 26 synthetic), 330 canonical roles
//! (22 families x 15), 1020 unique entities (`ENT_0000`..`ENT_1019`), and 10 farming districts
//! with explicit haul routes, downslope leachate graphs, and rotation corridors.

pub const NUM_ENTITIES: usize = 1020;
pub const NUM_ECOSYSTEMS: usize = 30;
pub const ENTITIES_PER_ECO: usize = 34;
pub const NUM_ROLE_FAMILIES: usize = 22;
pub const ROLES_PER_FAMILY: usize = 15;
pub const NUM_ROLES: usize = 330;
pub const NUM_DISTRICTS: usize = 10;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum AgriDistKind {
    LognormalNutrient,
    GammaFlux,
    BetaRetention,
    PoissonEvent,
    CategoricalCrop,
}

#[derive(Clone, Debug)]
pub struct FarmEcosystemSpec {
    pub id: usize,
    pub code: &'static str,
    pub role_tier: u8, // 0=livestock/manure source, 1=arable/rotation field, 2=compost/depot, 3=drainage/buffer
    pub dist_kind: AgriDistKind,
    pub dist_param_a: f64,
    pub dist_param_b: f64,
    pub base_soil_n: i64,
    pub base_amendment_stock: i64,
    pub base_soc_unit: i64,
    pub manure_production_rate: f64,
    pub uptake_coeff: f64,
    pub leaching_susceptibility: f64,
    pub retention_capacity: f64,
    pub fixation_potential: f64,
    pub benchmark_target_soil_n: f64,
    pub objective: &'static str,
    pub primary_metric: &'static str,
}

#[derive(Clone, Debug)]
pub struct AgriRoleSpec {
    pub id: usize,
    pub code: String,
    pub family_id: usize,
    pub family_name: &'static str,
    pub name: String,
    pub jobdesk: String,
    pub authorization: &'static str,
    pub action: &'static str,
}

#[derive(Clone, Debug)]
pub struct FarmEntitySpec {
    pub id: usize,
    pub code: String,
    pub ecosystem_id: usize,
    pub role_id: usize,
    pub district_id: usize,
    pub tier: u8,
    pub is_source_farm: bool,
    pub is_deficit_farm: bool,
    pub is_riparian_protected: bool,
    pub is_downslope_neighbor: bool,
    pub initial_soil_n: i64,
    pub initial_amendment_stock: i64,
    pub initial_soc: i64,
    pub parcel_area_unit: i64,
}

#[derive(Clone, Debug)]
pub struct DistrictTopology {
    pub id: usize,
    pub code: String,
    pub haul_neighbors: Vec<usize>,
    pub downslope_neighbors: Vec<usize>,
    pub haul_distance: [u8; NUM_DISTRICTS],
    pub downslope_connected: [bool; NUM_DISTRICTS],
    pub haul_connected: [bool; NUM_DISTRICTS],
    pub rain_exposure_weight: f64,
}

#[derive(Clone, Debug)]
pub struct FarmRegistry {
    pub ecosystems: Vec<FarmEcosystemSpec>,
    pub roles: Vec<AgriRoleSpec>,
    pub entities: Vec<FarmEntitySpec>,
    pub districts: Vec<DistrictTopology>,
    pub role_usage_counts: Vec<usize>,
}

const AGRI_FAMILIES: [&str; NUM_ROLE_FAMILIES] = [
    "ManureLogisticsPlanner",
    "CompostYardOperator",
    "LegumeRotationAgronomist",
    "CoverCropSteward",
    "LeachateMonitoringLead",
    "RiparianBufferKeeper",
    "TileDrainRegulator",
    "SoilCarbonAnalyst",
    "MineralizationTracker",
    "CooperativeTradeBroker",
    "DairyNutrientCollector",
    "PoultryLitterDispatcher",
    "OrchardMulchManager",
    "PastureGrazingCoordinator",
    "FallowRecoveryPlanner",
    "IrrigationTurnoutLead",
    "MicrobialSoilAuditor",
    "WatertableObserver",
    "HaulRouteScheduler",
    "GrainStoreAllocator",
    "SeedBankCustodian",
    "FertilizerDepotController",
];

const AGRI_AUTHS: [&str; 5] = [
    "amendment_dispatch_auth",
    "rotation_mandate_auth",
    "riparian_drainage_auth",
    "compost_yard_routing_auth",
    "cooperative_trade_auth",
];

const AGRI_ACTIONS: [&str; 6] = [
    "apply_manure",
    "rotate_legume",
    "buffer_leachate",
    "process_compost",
    "split_application",
    "audit_soc",
];

type FarmEcoDef = (
    &'static str,
    u8,
    AgriDistKind,
    f64,
    f64,
    i64,
    i64,
    i64,
    f64,
    f64,
    f64,
    f64,
    f64,
    f64,
    &'static str,
    &'static str,
);

pub fn build_farm_ecosystems() -> Vec<FarmEcosystemSpec> {
    let defs: [FarmEcoDef; NUM_ECOSYSTEMS] = [
        ("MixedFarms", 1, AgriDistKind::GammaFlux, 3.4, 24.0, 920, 480, 1450, 0.28, 0.34, 0.36, 0.72, 0.42, 940.0, "Balance crop yield and N retention", "final_soil_nutrient_unit"),
        ("Orchards", 1, AgriDistKind::BetaRetention, 4.0, 1.9, 840, 320, 1680, 0.12, 0.28, 0.29, 0.78, 0.25, 860.0, "Sustain perennial root N uptake", "soil_organic_carbon_unit"),
        ("Pastures", 0, AgriDistKind::GammaFlux, 2.9, 28.0, 780, 620, 1820, 0.48, 0.24, 0.25, 0.82, 0.38, 795.0, "Supply manure and maintain SOC", "produced_amendment_unit"),
        ("CompostYards", 2, AgriDistKind::PoissonEvent, 8.5, 1.0, 420, 1150, 1340, 0.65, 0.08, 0.22, 0.85, 0.10, 430.0, "Process raw manure into stable compost", "compost_yard_throughput_unit"),
        ("ManureLagoons", 0, AgriDistKind::LognormalNutrient, 5.2, 0.42, 360, 1280, 980, 0.72, 0.06, 0.44, 0.64, 0.05, 355.0, "Store liquid manure safely", "amendment_transferred_unit"),
        ("LegumeStrips", 1, AgriDistKind::BetaRetention, 4.5, 1.6, 890, 210, 1560, 0.08, 0.26, 0.27, 0.76, 0.85, 930.0, "Fix atmospheric N into soil pool", "fixed_nutrient_unit"),
        ("CoverCropFields", 1, AgriDistKind::BetaRetention, 4.2, 1.8, 860, 260, 1620, 0.10, 0.25, 0.19, 0.86, 0.52, 885.0, "Scavenge residual N and curb leaching", "leached_nutrient_unit"),
        ("TileDrains", 3, AgriDistKind::LognormalNutrient, 5.0, 0.55, 510, 140, 1040, 0.04, 0.12, 0.74, 0.48, 0.08, 490.0, "Route subsurface drainage leachate", "peak_leachate_exposure_unit"),
        ("RiparianBuffers", 3, AgriDistKind::BetaRetention, 4.8, 1.4, 740, 180, 1790, 0.06, 0.22, 0.16, 0.90, 0.34, 760.0, "Intercept downslope nutrient runoff", "leached_nutrient_unit"),
        ("PercolationZones", 3, AgriDistKind::LognormalNutrient, 5.3, 0.48, 560, 150, 1120, 0.05, 0.14, 0.68, 0.52, 0.12, 540.0, "Track deep vertical N percolation", "leached_nutrient_unit"),
        ("SoilSamplingPlots", 1, AgriDistKind::CategoricalCrop, 3.0, 1.5, 810, 290, 1480, 0.14, 0.30, 0.34, 0.70, 0.40, 815.0, "Audit soil N and SOC hysteresis", "final_soil_nutrient_unit"),
        ("RotationBlocks", 1, AgriDistKind::CategoricalCrop, 3.4, 1.8, 870, 310, 1520, 0.15, 0.32, 0.31, 0.75, 0.62, 895.0, "Rotate cereals, legumes, and fallow", "rotation_complementarity_ratio"),
        ("FallowParcels", 1, AgriDistKind::BetaRetention, 3.2, 2.2, 690, 160, 1410, 0.05, 0.10, 0.38, 0.68, 0.28, 705.0, "Rest depleted soils between cycles", "median_recovery_tick"),
        ("HedgerowBelts", 3, AgriDistKind::BetaRetention, 4.4, 1.7, 720, 190, 1750, 0.07, 0.18, 0.18, 0.88, 0.30, 735.0, "Buffer wind and surface runoff", "soil_organic_carbon_unit"),
        ("IrrigationTurnouts", 2, AgriDistKind::GammaFlux, 3.1, 22.0, 640, 240, 1260, 0.09, 0.29, 0.49, 0.62, 0.18, 630.0, "Deliver water without excess leaching", "nutrient_use_efficiency_ratio"),
        ("FertilizerDepots", 2, AgriDistKind::PoissonEvent, 7.2, 1.0, 480, 960, 1180, 0.35, 0.10, 0.30, 0.80, 0.10, 485.0, "Dispatch stored amendments to farms", "amendment_transferred_unit"),
        ("DairyBarns", 0, AgriDistKind::GammaFlux, 3.8, 32.0, 590, 1120, 1380, 0.78, 0.14, 0.35, 0.72, 0.12, 600.0, "Generate high-volume dairy manure", "amendment_transferred_unit"),
        ("PoultrySheds", 0, AgriDistKind::LognormalNutrient, 5.1, 0.38, 540, 980, 1290, 0.74, 0.12, 0.39, 0.69, 0.10, 545.0, "Supply N-rich poultry litter", "applied_nutrient_unit"),
        ("MillingYards", 2, AgriDistKind::PoissonEvent, 6.0, 1.0, 520, 440, 1310, 0.22, 0.16, 0.28, 0.76, 0.14, 525.0, "Recycle milling hulls into compost", "compost_yard_throughput_unit"),
        ("SeedBanks", 2, AgriDistKind::CategoricalCrop, 2.8, 1.4, 760, 230, 1460, 0.08, 0.22, 0.24, 0.78, 0.55, 770.0, "Provide legume and cover crop seed", "rotation_complementarity_ratio"),
        ("WeedPatches", 1, AgriDistKind::GammaFlux, 2.6, 18.0, 610, 170, 1210, 0.06, 0.36, 0.45, 0.58, 0.16, 595.0, "Model competitive N uptake pressure", "crop_offtake_unit"),
        ("MicrobialPlots", 1, AgriDistKind::BetaRetention, 4.1, 1.7, 830, 280, 1690, 0.11, 0.25, 0.26, 0.83, 0.48, 845.0, "Drive mineralization and humification", "soil_organic_carbon_unit"),
        ("WatertableWells", 3, AgriDistKind::LognormalNutrient, 4.9, 0.50, 490, 130, 1080, 0.04, 0.10, 0.66, 0.54, 0.08, 480.0, "Monitor district nitrate plume", "peak_leachate_exposure_unit"),
        ("DrainageDitches", 3, AgriDistKind::GammaFlux, 3.0, 25.0, 500, 150, 1090, 0.05, 0.13, 0.70, 0.50, 0.10, 495.0, "Convey storm leachate downslope", "leached_nutrient_unit"),
        ("HaulRoutes", 2, AgriDistKind::PoissonEvent, 6.5, 1.0, 460, 680, 1140, 0.20, 0.10, 0.32, 0.74, 0.08, 465.0, "Connect manure surplus to deficit farms", "amendment_transferred_unit"),
        ("ApplicationEquipment", 2, AgriDistKind::PoissonEvent, 7.0, 1.0, 620, 520, 1330, 0.18, 0.20, 0.29, 0.77, 0.20, 625.0, "Execute split amendment applications", "applied_nutrient_unit"),
        ("CropBuyers", 2, AgriDistKind::GammaFlux, 3.5, 26.0, 710, 250, 1390, 0.10, 0.35, 0.33, 0.70, 0.22, 715.0, "Track harvested crop N offtake", "crop_offtake_unit"),
        ("GrainStores", 2, AgriDistKind::LognormalNutrient, 5.0, 0.35, 670, 270, 1360, 0.11, 0.33, 0.31, 0.72, 0.20, 675.0, "Store cereal yield and straw", "crop_offtake_unit"),
        ("StrawBaleStacks", 0, AgriDistKind::GammaFlux, 2.7, 21.0, 630, 590, 1640, 0.36, 0.15, 0.23, 0.84, 0.18, 645.0, "Supply high-C bedding for composting", "soil_organic_carbon_unit"),
        ("FarmCooperatives", 2, AgriDistKind::BetaRetention, 3.9, 1.9, 800, 640, 1510, 0.30, 0.27, 0.28, 0.79, 0.44, 820.0, "Coordinate inter-farm nutrient trade", "nutrient_use_efficiency_ratio"),
    ];

    defs.iter()
        .enumerate()
        .map(|(id, d)| FarmEcosystemSpec {
            id,
            code: d.0,
            role_tier: d.1,
            dist_kind: d.2,
            dist_param_a: d.3,
            dist_param_b: d.4,
            base_soil_n: d.5,
            base_amendment_stock: d.6,
            base_soc_unit: d.7,
            manure_production_rate: d.8,
            uptake_coeff: d.9,
            leaching_susceptibility: d.10,
            retention_capacity: d.11,
            fixation_potential: d.12,
            benchmark_target_soil_n: d.13,
            objective: d.14,
            primary_metric: d.15,
        })
        .collect()
}

pub fn build_agri_roles() -> Vec<AgriRoleSpec> {
    let mut roles = Vec::with_capacity(NUM_ROLES);
    for fam in 0..NUM_ROLE_FAMILIES {
        let fam_name = AGRI_FAMILIES[fam];
        for sub in 0..ROLES_PER_FAMILY {
            let id = fam * ROLES_PER_FAMILY + sub;
            let auth = AGRI_AUTHS[(fam + sub) % AGRI_AUTHS.len()];
            let action = AGRI_ACTIONS[(fam * 5 + sub) % AGRI_ACTIONS.len()];
            roles.push(AgriRoleSpec {
                id,
                code: format!("ROLE_{id:03}"),
                family_id: fam,
                family_name: fam_name,
                name: format!("{fam_name}_{:02}", sub + 1),
                jobdesk: format!(
                    "Perform {action} task #{:02} in {fam_name} under {auth}",
                    sub + 1
                ),
                authorization: auth,
                action,
            });
        }
    }
    roles
}

pub fn build_districts() -> Vec<DistrictTopology> {
    let mut districts = Vec::with_capacity(NUM_DISTRICTS);
    for did in 0..NUM_DISTRICTS {
        let mut haul_neighbors = Vec::new();
        if did > 0 {
            haul_neighbors.push(did - 1);
        }
        if did + 1 < NUM_DISTRICTS {
            haul_neighbors.push(did + 1);
        }
        let coop_link = (did + 2) % NUM_DISTRICTS;
        if coop_link != did && !haul_neighbors.contains(&coop_link) {
            haul_neighbors.push(coop_link);
        }
        haul_neighbors.sort_unstable();

        let mut downslope_neighbors = Vec::new();
        if did + 1 < NUM_DISTRICTS {
            downslope_neighbors.push(did + 1);
        }
        if did + 3 < NUM_DISTRICTS && did % 2 == 0 {
            downslope_neighbors.push(did + 3);
        }

        let mut haul_distance = [0u8; NUM_DISTRICTS];
        let mut downslope_connected = [false; NUM_DISTRICTS];
        let mut haul_connected = [false; NUM_DISTRICTS];

        for other in 0..NUM_DISTRICTS {
            let lin = did.abs_diff(other);
            let hop = if haul_neighbors.contains(&other) { 1 } else { lin };
            haul_distance[other] = lin.min(hop) as u8;
            haul_connected[other] = did == other || haul_distance[other] <= 2;
            downslope_connected[other] =
                did == other || downslope_neighbors.contains(&other) || other == did + 1;
        }

        let rain_exposure_weight = 0.88 + 0.04 * ((did % 5) as f64);
        districts.push(DistrictTopology {
            id: did,
            code: format!("DIST_{did}"),
            haul_neighbors,
            downslope_neighbors,
            haul_distance,
            downslope_connected,
            haul_connected,
            rain_exposure_weight,
        });
    }
    districts
}

pub fn build_farm_registry() -> FarmRegistry {
    let ecosystems = build_farm_ecosystems();
    let roles = build_agri_roles();
    let districts = build_districts();
    let mut entities = Vec::with_capacity(NUM_ENTITIES);
    let mut role_usage_counts = vec![0usize; NUM_ROLES];

    for id in 0..NUM_ENTITIES {
        let ecosystem_id = id / ENTITIES_PER_ECO;
        let local_idx = id % ENTITIES_PER_ECO;
        // 13 is coprime to 330 => every role used >= 3 times (30 roles x 4, 300 roles x 3)
        let role_id = (id * 13) % NUM_ROLES;
        let district_id = (local_idx + ecosystem_id * 3) % NUM_DISTRICTS;
        role_usage_counts[role_id] += 1;

        let eco = &ecosystems[ecosystem_id];
        let tier = eco.role_tier;
        let is_source_farm = tier == 0 || (district_id <= 3 && eco.manure_production_rate > 0.25);
        let is_deficit_farm = tier == 1 && !is_source_farm;
        let is_riparian_protected = (2..=4).contains(&district_id) && (tier == 1 || tier == 3);
        let is_downslope_neighbor = (district_id == 1 || district_id == 5) && tier >= 1;

        let jitter = (local_idx % 5) as i64 - 2;
        let initial_soil_n = (eco.base_soil_n + jitter * 18).max(120);
        let initial_amendment_stock = (eco.base_amendment_stock + jitter * 22).max(80);
        let initial_soc = (eco.base_soc_unit + jitter * 25).max(300);
        let parcel_area_unit = 90 + ((local_idx % 4) as i64) * 15;

        entities.push(FarmEntitySpec {
            id,
            code: format!("ENT_{id:04}"),
            ecosystem_id,
            role_id,
            district_id,
            tier,
            is_source_farm,
            is_deficit_farm,
            is_riparian_protected,
            is_downslope_neighbor,
            initial_soil_n,
            initial_amendment_stock,
            initial_soc,
            parcel_area_unit,
        });
    }

    FarmRegistry {
        ecosystems,
        roles,
        entities,
        districts,
        role_usage_counts,
    }
}
