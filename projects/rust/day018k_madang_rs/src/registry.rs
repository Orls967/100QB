pub const NUM_ENTITIES: usize = 1020;
pub const NUM_FAMILIES: usize = 22;
pub const ROLES_PER_FAMILY: usize = 15;
pub const NUM_ROLES: usize = NUM_FAMILIES * ROLES_PER_FAMILY; // 330
pub const NUM_ECOSYSTEMS: usize = 30;
pub const ENTITIES_PER_ECO: usize = 34;
pub const NUM_CLUSTERS: usize = 10;
pub const DIRECTED_PAIRS: usize = NUM_ENTITIES * (NUM_ENTITIES - 1); // 1_039_380
pub const NUM_TIME_STEPS: usize = 630;
pub const NUM_STAGES: usize = 165;

pub const ECOSYSTEM_NAMES: [&str; NUM_ECOSYSTEMS] = [
    "VillageClinics",
    "HealthPosts",
    "ReferralHospitals",
    "MobileUnits",
    "TeleconsultHubs",
    "SpecialistPools",
    "SatelliteLinks",
    "MobileNetworks",
    "SolarClinics",
    "PharmacyStores",
    "LabCorners",
    "CommunityHealthWorkers",
    "AmbulanceBases",
    "AirTransfers",
    "TriageDesks",
    "BedWards",
    "MaternityWards",
    "Dispensaries",
    "VaccinationTeams",
    "MedicalSupplyDepots",
    "PatientRegistries",
    "FundingPrograms",
    "TrainingCenters",
    "RoadSegments",
    "RiverCrossings",
    "WeatherMonitors",
    "EmergencyDesks",
    "CommunityLeaders",
    "DataServers",
    "TransportVouchers",
];

pub const FAMILY_NAMES: [&str; NUM_FAMILIES] = [
    "RuralTriage",
    "TeleconsultOps",
    "SpecialistRoster",
    "SatelliteComms",
    "MobileRelay",
    "SolarPowerOps",
    "DispensaryRx",
    "PointOfCareLab",
    "CommunityOutreach",
    "AmbulanceDispatch",
    "AirMedEvac",
    "HospitalBedMgmt",
    "MaternalReferral",
    "ImmunizationTeam",
    "ColdChainDepot",
    "PatientRegistry",
    "HealthFinancing",
    "ClinicalTraining",
    "RoadCorridor",
    "RiverFerryOps",
    "EmergencyCoord",
    "HealthDataOps",
];

#[derive(Clone, Debug)]
pub struct RoleSpec {
    pub role_id: usize,
    pub family_id: usize,
    pub code: String,
    pub action_tag: &'static str,
    pub clearance_tier: u8,
}

#[derive(Clone, Debug)]
pub struct EntitySpec {
    pub entity_id: usize,
    pub role_id: usize,
    pub ecosystem_id: usize,
    pub cluster_id: usize,
    pub service_tier: u8, // 0=intake, 1=teleconsult/link, 2=referral/bed, 3=transport/support
    pub base_capacity: f64,
    pub latency_penalty: f64,
    pub road_exposure: f64,
}

#[derive(Clone, Debug)]
pub struct ServiceEdge {
    pub from_cluster: usize,
    pub to_cluster: usize,
    pub distance_km: f64,
    pub road_fragility: f64,
    pub link_redundancy: u8,
}

pub struct Registry {
    pub roles: Vec<RoleSpec>,
    pub entities: Vec<EntitySpec>,
    pub service_edges: Vec<ServiceEdge>,
}

impl Registry {
    pub fn build() -> Self {
        let mut roles = Vec::with_capacity(NUM_ROLES);
        let actions = [
            "triage_intake",
            "teleconsult_link",
            "referral_queue",
            "ambulance_dispatch",
            "bed_allocation",
        ];
        for (fam, fam_name) in FAMILY_NAMES.iter().enumerate().take(NUM_FAMILIES) {
            for r in 0..ROLES_PER_FAMILY {
                let role_id = fam * ROLES_PER_FAMILY + r;
                roles.push(RoleSpec {
                    role_id,
                    family_id: fam,
                    code: format!("MDG_{}_{:02}", fam_name, r),
                    action_tag: actions[role_id % actions.len()],
                    clearance_tier: ((role_id % 4) + 1) as u8,
                });
            }
        }

        let mut entities = Vec::with_capacity(NUM_ENTITIES);
        for eid in 0..NUM_ENTITIES {
            let ecosystem_id = eid / ENTITIES_PER_ECO;
            let role_id = eid % NUM_ROLES;
            let cluster_id = (eid * 7 + ecosystem_id) % NUM_CLUSTERS;
            let service_tier = match ecosystem_id {
                0 | 1 | 3 | 8 | 11 | 14 | 17 | 18 | 27 => 0,
                4 | 5 | 6 | 7 | 28 => 1,
                2 | 15 | 16 | 26 => 2,
                _ => 3,
            };
            let base_capacity = 1.0 + 0.08 * ((eid % 13) as f64);
            let latency_penalty = 0.05 + 0.025 * ((cluster_id + (eid % 5)) as f64);
            let road_exposure = 0.15 + 0.07 * ((eid * 3 + cluster_id) % 10) as f64;
            entities.push(EntitySpec {
                entity_id: eid,
                role_id,
                ecosystem_id,
                cluster_id,
                service_tier,
                base_capacity,
                latency_penalty,
                road_exposure,
            });
        }

        // Explicit deterministic service graph connecting the 10 service clusters
        let mut service_edges = Vec::with_capacity(NUM_CLUSTERS * 2);
        for c in 0..NUM_CLUSTERS {
            let hub = (c + 1) % NUM_CLUSTERS;
            let regional = (c + 3) % NUM_CLUSTERS;
            service_edges.push(ServiceEdge {
                from_cluster: c,
                to_cluster: hub,
                distance_km: 12.0 + 4.5 * (c as f64),
                road_fragility: 0.18 + 0.04 * ((c * 3) % 7) as f64,
                link_redundancy: if c % 2 == 0 { 2 } else { 1 },
            });
            service_edges.push(ServiceEdge {
                from_cluster: c,
                to_cluster: regional,
                distance_km: 28.0 + 6.0 * (c as f64),
                road_fragility: 0.25 + 0.05 * ((c * 5) % 6) as f64,
                link_redundancy: 1,
            });
        }

        Self {
            roles,
            entities,
            service_edges,
        }
    }
}
