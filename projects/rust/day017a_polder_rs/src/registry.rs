//! Registry of 30 coastal ecosystems, 330 canonical roles (22 families x 15),
//! 1020 unique entities (`ENT_0000`..`ENT_1019`), and 10 coastal clusters with
//! explicit spatial topology, sediment paths, and vegetation corridors.

pub const NUM_ENTITIES: usize = 1020;
pub const NUM_ECOSYSTEMS: usize = 30;
pub const ENTITIES_PER_ECO: usize = 34;
pub const NUM_ROLE_FAMILIES: usize = 22;
pub const ROLES_PER_FAMILY: usize = 15;
pub const NUM_ROLES: usize = 330;
pub const NUM_CLUSTERS: usize = 10;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DistKind {
    LognormalSediment,
    GammaFlux,
    BetaCover,
    CategoricalLand,
}

#[derive(Clone, Debug)]
pub struct EcosystemSpec {
    pub id: usize,
    pub code: &'static str,
    pub zone_tier: u8, // 0=seaward front, 1=intertidal marsh/mangrove, 2=creek/channel, 3=inland/asset
    pub dist_kind: DistKind,
    pub dist_param_a: f64,
    pub dist_param_b: f64,
    pub base_cover_unit: i64,
    pub max_cover_unit: i64,
    pub base_bed_unit: i64,
    pub base_mobile_unit: i64,
    pub trapping_coeff: f64,
    pub surge_attenuation_coeff: f64,
    pub erosion_sensitivity: f64,
    pub conversion_pressure: f64,
    pub recovery_rate: f64,
    pub benchmark_target_cover: f64,
    pub objective: &'static str,
    pub primary_metric: &'static str,
}

#[derive(Clone, Debug)]
pub struct RoleSpec {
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
pub struct EntitySpec {
    pub id: usize,
    pub code: String,
    pub ecosystem_id: usize,
    pub role_id: usize,
    pub cluster_id: usize,
    pub tier: u8,
    pub is_protected_node: bool,
    pub is_neighbor_reflect_target: bool,
    pub is_corridor_node: bool,
    pub initial_mobile_unit: i64,
    pub initial_bed_unit: i64,
    pub initial_cover_unit: i64,
    pub max_cover_unit: i64,
    pub land_area_unit: i64,
}

#[derive(Clone, Debug)]
pub struct ClusterTopology {
    pub id: usize,
    pub code: String,
    pub neighbors: Vec<usize>,
    pub downstream_clusters: Vec<usize>,
    pub path_distance: [u8; NUM_CLUSTERS],
    pub corridor_connected: [bool; NUM_CLUSTERS],
    pub sediment_connected: [bool; NUM_CLUSTERS],
    pub exposure_weight: f64,
}

#[derive(Clone, Debug)]
pub struct Registry {
    pub ecosystems: Vec<EcosystemSpec>,
    pub roles: Vec<RoleSpec>,
    pub entities: Vec<EntitySpec>,
    pub clusters: Vec<ClusterTopology>,
    pub role_usage_counts: Vec<usize>,
}

const FAMILY_NAMES: [&str; NUM_ROLE_FAMILIES] = [
    "MangroveCanopySteward",
    "TidalSedimentTracker",
    "PropaguleNurseryKeeper",
    "CorridorConnectivityLead",
    "SurgeBarrierOperator",
    "SiltRetentionMonitor",
    "FishpondExchangeCoordinator",
    "SubstrateHysteresisAnalyst",
    "ErosionFrontResponder",
    "AccretionPlatformEngineer",
    "SalinityMixingObserver",
    "CreekMouthRegulator",
    "RestorationLagPlanner",
    "ZoningComplianceOfficer",
    "FloodBasinAllocator",
    "CoastalRoadProtector",
    "IntakePumpDispatcher",
    "NurseryHabitatGuardian",
    "CrustaceanBedSurveyor",
    "WaterQualityAuditor",
    "CommunitySetbackLiaison",
    "EmbankmentGateController",
];

const AUTHORIZATIONS: [&str; 5] = [
    "sediment_gate_control",
    "corridor_zoning_lock",
    "restoration_plot_dispatch",
    "surge_barrier_actuation",
    "fishpond_exchange_audit",
];

const ACTIONS: [&str; 6] = [
    "trap_sediment",
    "attenuate_surge",
    "plant_propagules",
    "regulate_gate",
    "protect_corridor",
    "audit_substrate",
];

type EcoDef = (
    &'static str,
    u8,
    DistKind,
    f64,
    f64,
    i64,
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

pub fn build_ecosystems() -> Vec<EcosystemSpec> {
    let defs: [EcoDef; NUM_ECOSYSTEMS] = [
        ("MangroveBelts", 1, DistKind::BetaCover, 4.2, 1.8, 720, 1000, 1400, 260, 0.36, 0.42, 0.45, 0.14, 0.12, 740.0, "Max cover and surge attenuation", "vegetation_cover_unit"),
        ("TidalFlats", 0, DistKind::LognormalSediment, 5.4, 0.45, 220, 480, 1650, 380, 0.22, 0.18, 0.62, 0.08, 0.09, 210.0, "Stabilize intertidal substrate", "final_bed_sediment_unit"),
        ("Fishponds", 3, DistKind::GammaFlux, 3.2, 42.0, 180, 420, 920, 210, 0.12, 0.10, 0.38, 0.28, 0.07, 165.0, "Maintain water exchange and dikes", "fishpond_exchange_water_unit"),
        ("SeaWalls", 0, DistKind::CategoricalLand, 2.5, 1.5, 90, 240, 1800, 190, 0.08, 0.48, 0.22, 0.05, 0.05, 92.0, "Deflect primary wave surge", "peak_surge_exposure_unit"),
        ("RootCanopyCells", 1, DistKind::BetaCover, 4.8, 1.6, 680, 960, 1350, 250, 0.40, 0.44, 0.42, 0.12, 0.13, 700.0, "Maximize root sediment trapping", "trapped_sediment_unit"),
        ("PropaguleNurseries", 1, DistKind::GammaFlux, 2.8, 35.0, 540, 880, 1180, 220, 0.28, 0.26, 0.50, 0.16, 0.18, 590.0, "Supply propagules for lagged recovery", "median_recovery_tick"),
        ("SeedDispersalCorridors", 2, DistKind::BetaCover, 3.6, 2.1, 510, 840, 1120, 230, 0.26, 0.30, 0.48, 0.22, 0.15, 530.0, "Keep inter-cluster habitat corridors open", "habitat_connectivity_ratio"),
        ("SedimentPlumes", 0, DistKind::LognormalSediment, 5.8, 0.55, 140, 360, 1250, 460, 0.16, 0.12, 0.58, 0.06, 0.08, 135.0, "Route incoming coastal sediment loads", "incoming_sediment_unit"),
        ("FineSedimentSinks", 2, DistKind::LognormalSediment, 5.5, 0.40, 310, 620, 1780, 340, 0.38, 0.20, 0.35, 0.10, 0.10, 320.0, "Retain fine silt in sheltered basins", "trapped_sediment_unit"),
        ("ChannelMouths", 0, DistKind::GammaFlux, 3.6, 52.0, 240, 520, 1320, 410, 0.18, 0.16, 0.66, 0.12, 0.09, 230.0, "Balance tidal export and scouring", "exported_sediment_unit"),
        ("CreekNetworks", 2, DistKind::GammaFlux, 3.1, 38.0, 420, 740, 1280, 300, 0.29, 0.27, 0.46, 0.15, 0.12, 435.0, "Distribute sediment and exchange water", "fishpond_exchange_water_unit"),
        ("WaveExposureCells", 0, DistKind::LognormalSediment, 5.2, 0.62, 160, 400, 1460, 390, 0.14, 0.15, 0.72, 0.09, 0.07, 150.0, "Measure outer surge forcing", "peak_surge_exposure_unit"),
        ("SurgeFrontNodes", 0, DistKind::CategoricalLand, 3.0, 1.4, 150, 380, 1520, 350, 0.15, 0.24, 0.70, 0.10, 0.08, 148.0, "Buffer initial surge front impact", "surge_attenuation_ratio"),
        ("ShorelineTransects", 1, DistKind::BetaCover, 3.4, 2.2, 490, 820, 1390, 280, 0.31, 0.33, 0.52, 0.18, 0.11, 505.0, "Track shoreline accretion vs erosion", "final_bed_sediment_unit"),
        ("LandConversionParcels", 3, DistKind::CategoricalLand, 2.2, 2.8, 360, 780, 1080, 180, 0.17, 0.19, 0.44, 0.38, 0.08, 300.0, "Track cover loss from land conversion", "land_conversion_area_unit"),
        ("RestorationPlots", 2, DistKind::BetaCover, 3.0, 2.5, 440, 900, 1220, 210, 0.30, 0.29, 0.47, 0.11, 0.20, 520.0, "Test lagged propagule restoration", "vegetation_cover_unit"),
        ("NurseryHabitats", 1, DistKind::BetaCover, 4.1, 1.9, 610, 920, 1310, 240, 0.33, 0.35, 0.43, 0.15, 0.14, 625.0, "Sustain juvenile shelter cover", "habitat_connectivity_ratio"),
        ("JuvenileFishReaches", 2, DistKind::GammaFlux, 2.9, 32.0, 380, 680, 1150, 270, 0.24, 0.22, 0.51, 0.19, 0.11, 385.0, "Link mangrove cover to creek exchange", "fishpond_exchange_water_unit"),
        ("CrustaceanBeds", 1, DistKind::BetaCover, 3.8, 2.0, 470, 760, 1420, 260, 0.28, 0.25, 0.49, 0.14, 0.12, 480.0, "Maintain benthic sediment quality", "final_bed_sediment_unit"),
        ("WaterQualityStations", 2, DistKind::GammaFlux, 4.0, 28.0, 260, 540, 1190, 250, 0.20, 0.18, 0.36, 0.11, 0.10, 265.0, "Monitor turbidity and exchange", "exported_sediment_unit"),
        ("SalinityMixingCells", 1, DistKind::GammaFlux, 3.4, 34.0, 340, 660, 1240, 290, 0.23, 0.21, 0.56, 0.13, 0.10, 340.0, "Capture salinity stress response", "vegetation_cover_unit"),
        ("ErosionFronts", 0, DistKind::LognormalSediment, 5.1, 0.58, 210, 500, 1180, 360, 0.19, 0.17, 0.78, 0.21, 0.08, 195.0, "Detect substrate hysteresis collapse", "final_bed_sediment_unit"),
        ("AccretionPlatforms", 1, DistKind::LognormalSediment, 5.3, 0.42, 580, 940, 1680, 280, 0.41, 0.38, 0.34, 0.12, 0.13, 600.0, "Build vertical bed elevation", "trapped_sediment_unit"),
        ("EmbankmentGates", 2, DistKind::CategoricalLand, 2.7, 1.6, 130, 320, 1580, 220, 0.21, 0.39, 0.28, 0.07, 0.06, 132.0, "Regulate sediment vs water exchange", "fishpond_exchange_water_unit"),
        ("CommunitySetbacks", 3, DistKind::BetaCover, 3.5, 2.3, 460, 820, 1260, 190, 0.25, 0.36, 0.33, 0.17, 0.12, 475.0, "Buffer inland communities via setbacks", "peak_surge_exposure_unit"),
        ("CoastalRoadAssets", 3, DistKind::CategoricalLand, 2.1, 1.9, 110, 260, 1720, 160, 0.09, 0.22, 0.25, 0.24, 0.05, 108.0, "Protect linear coastal transport assets", "peak_surge_exposure_unit"),
        ("IntakePumps", 3, DistKind::GammaFlux, 3.3, 30.0, 170, 380, 1100, 200, 0.11, 0.14, 0.40, 0.20, 0.07, 172.0, "Sustain pond intake under silt load", "fishpond_exchange_water_unit"),
        ("SiltMonitoringPosts", 2, DistKind::LognormalSediment, 5.0, 0.38, 280, 560, 1340, 260, 0.22, 0.19, 0.41, 0.10, 0.10, 285.0, "Audit suspended vs bed sediment", "incoming_sediment_unit"),
        ("FloodStorageBasins", 3, DistKind::GammaFlux, 3.5, 45.0, 320, 640, 1480, 240, 0.27, 0.37, 0.31, 0.13, 0.11, 335.0, "Absorb surge volume in inland basins", "surge_attenuation_ratio"),
        ("HabitatConnectivityNodes", 2, DistKind::BetaCover, 4.0, 1.8, 560, 890, 1300, 230, 0.34, 0.34, 0.44, 0.16, 0.15, 580.0, "Bridge fragmented marsh-mangrove patches", "habitat_connectivity_ratio"),
    ];

    defs.iter()
        .enumerate()
        .map(|(id, d)| EcosystemSpec {
            id,
            code: d.0,
            zone_tier: d.1,
            dist_kind: d.2,
            dist_param_a: d.3,
            dist_param_b: d.4,
            base_cover_unit: d.5,
            max_cover_unit: d.6,
            base_bed_unit: d.7,
            base_mobile_unit: d.8,
            trapping_coeff: d.9,
            surge_attenuation_coeff: d.10,
            erosion_sensitivity: d.11,
            conversion_pressure: d.12,
            recovery_rate: d.13,
            benchmark_target_cover: d.14,
            objective: d.15,
            primary_metric: d.16,
        })
        .collect()
}

pub fn build_roles() -> Vec<RoleSpec> {
    let mut roles = Vec::with_capacity(NUM_ROLES);
    for fam in 0..NUM_ROLE_FAMILIES {
        let fam_name = FAMILY_NAMES[fam];
        for sub in 0..ROLES_PER_FAMILY {
            let id = fam * ROLES_PER_FAMILY + sub;
            let auth = AUTHORIZATIONS[(fam + sub) % AUTHORIZATIONS.len()];
            let action = ACTIONS[(fam * 3 + sub) % ACTIONS.len()];
            let code = format!("ROLE_{id:03}");
            let name = format!("{fam_name}_{:02}", sub + 1);
            let jobdesk = format!(
                "Execute {action} protocol #{:02} under {fam_name} with {auth} authority",
                sub + 1
            );
            roles.push(RoleSpec {
                id,
                code,
                family_id: fam,
                family_name: fam_name,
                name,
                jobdesk,
                authorization: auth,
                action,
            });
        }
    }
    roles
}

pub fn build_clusters() -> Vec<ClusterTopology> {
    let mut clusters = Vec::with_capacity(NUM_CLUSTERS);
    for cid in 0..NUM_CLUSTERS {
        let mut neighbors = Vec::new();
        if cid > 0 {
            neighbors.push(cid - 1);
        }
        if cid + 1 < NUM_CLUSTERS {
            neighbors.push(cid + 1);
        }
        // Cross-estuary tidal links for explicit coastal topology
        let cross = (cid + 3) % NUM_CLUSTERS;
        if cross != cid && !neighbors.contains(&cross) {
            neighbors.push(cross);
        }
        neighbors.sort_unstable();

        let mut downstream_clusters = Vec::new();
        if cid + 1 < NUM_CLUSTERS {
            downstream_clusters.push(cid + 1);
        }
        if cid + 2 < NUM_CLUSTERS && cid % 2 == 0 {
            downstream_clusters.push(cid + 2);
        }

        let mut path_distance = [0u8; NUM_CLUSTERS];
        let mut corridor_connected = [false; NUM_CLUSTERS];
        let mut sediment_connected = [false; NUM_CLUSTERS];

        for other in 0..NUM_CLUSTERS {
            let linear_dist = cid.abs_diff(other);
            let jump_dist = if neighbors.contains(&other) { 1 } else { linear_dist };
            path_distance[other] = linear_dist.min(jump_dist) as u8;
            corridor_connected[other] = cid == other || linear_dist == 1;
            sediment_connected[other] = cid == other || neighbors.contains(&other);
        }

        let exposure_weight = 0.85 + 0.05 * ((cid % 5) as f64);
        clusters.push(ClusterTopology {
            id: cid,
            code: format!("CL_{cid}"),
            neighbors,
            downstream_clusters,
            path_distance,
            corridor_connected,
            sediment_connected,
            exposure_weight,
        });
    }
    clusters
}

pub fn build_registry() -> Registry {
    let ecosystems = build_ecosystems();
    let roles = build_roles();
    let clusters = build_clusters();
    let mut entities = Vec::with_capacity(NUM_ENTITIES);
    let mut role_usage_counts = vec![0usize; NUM_ROLES];

    // Deterministic assignment: 34 entities per ecosystem, cycling clusters 0..9
    // and cycling roles so all 330 roles are used >= 3 times (30 roles x 4, 300 roles x 3).
    for id in 0..NUM_ENTITIES {
        let ecosystem_id = id / ENTITIES_PER_ECO;
        let local_idx = id % ENTITIES_PER_ECO;
        let role_id = (id * 7) % NUM_ROLES;
        let cluster_id = (local_idx + ecosystem_id * 3) % NUM_CLUSTERS;
        role_usage_counts[role_id] += 1;

        let eco = &ecosystems[ecosystem_id];
        let tier = eco.zone_tier;
        let is_protected_node = (cluster_id == 2 || cluster_id == 3 || cluster_id == 4)
            && (tier == 0 || tier == 1 || tier == 3);
        let is_neighbor_reflect_target = (cluster_id == 1 || cluster_id == 5) && tier <= 2;
        let is_corridor_node = tier == 1 || tier == 2;

        let jitter = (local_idx % 5) as i64 - 2;
        let initial_cover_unit = (eco.base_cover_unit + jitter * 12).max(40);
        let max_cover_unit = eco.max_cover_unit + jitter * 15;
        let initial_bed_unit = (eco.base_bed_unit + jitter * 25).max(200);
        let initial_mobile_unit = (eco.base_mobile_unit + jitter * 8).max(50);
        let land_area_unit = 100 + ((local_idx % 4) as i64) * 15;

        entities.push(EntitySpec {
            id,
            code: format!("ENT_{id:04}"),
            ecosystem_id,
            role_id,
            cluster_id,
            tier,
            is_protected_node,
            is_neighbor_reflect_target,
            is_corridor_node,
            initial_mobile_unit,
            initial_bed_unit,
            initial_cover_unit,
            max_cover_unit,
            land_area_unit,
        });
    }

    Registry {
        ecosystems,
        roles,
        entities,
        clusters,
        role_usage_counts,
    }
}
