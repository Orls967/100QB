#[derive(Clone, Copy, Debug)]
pub struct FacilityCatalogEntry {
    pub code: &'static str,
    pub eco_group: &'static str,
    pub cluster_id: usize,
    pub base_beds: u16,
    pub base_amb_slots: u16,
    pub link_bandwidth_kbps: u32,
    pub solar_backup_kw: f64,
    pub road_grade: u8,
}

pub const FACILITY_CATALOG: &[FacilityCatalogEntry] = &[
    FacilityCatalogEntry { code: "MDG-VC-001", eco_group: "VillageClinics", cluster_id: 0, base_beds: 4, base_amb_slots: 1, link_bandwidth_kbps: 512, solar_backup_kw: 4.5, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-VC-002", eco_group: "VillageClinics", cluster_id: 1, base_beds: 6, base_amb_slots: 1, link_bandwidth_kbps: 768, solar_backup_kw: 5.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-VC-003", eco_group: "VillageClinics", cluster_id: 2, base_beds: 5, base_amb_slots: 1, link_bandwidth_kbps: 640, solar_backup_kw: 4.8, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-VC-004", eco_group: "VillageClinics", cluster_id: 3, base_beds: 4, base_amb_slots: 1, link_bandwidth_kbps: 384, solar_backup_kw: 4.2, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-VC-005", eco_group: "VillageClinics", cluster_id: 4, base_beds: 6, base_amb_slots: 2, link_bandwidth_kbps: 1024, solar_backup_kw: 6.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-VC-006", eco_group: "VillageClinics", cluster_id: 5, base_beds: 5, base_amb_slots: 1, link_bandwidth_kbps: 512, solar_backup_kw: 4.5, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-VC-007", eco_group: "VillageClinics", cluster_id: 6, base_beds: 4, base_amb_slots: 1, link_bandwidth_kbps: 384, solar_backup_kw: 3.8, road_grade: 4 },
    FacilityCatalogEntry { code: "MDG-VC-008", eco_group: "VillageClinics", cluster_id: 7, base_beds: 6, base_amb_slots: 1, link_bandwidth_kbps: 768, solar_backup_kw: 5.2, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-VC-009", eco_group: "VillageClinics", cluster_id: 8, base_beds: 5, base_amb_slots: 1, link_bandwidth_kbps: 512, solar_backup_kw: 4.6, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-VC-010", eco_group: "VillageClinics", cluster_id: 9, base_beds: 4, base_amb_slots: 1, link_bandwidth_kbps: 640, solar_backup_kw: 4.4, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-HP-001", eco_group: "HealthPosts", cluster_id: 0, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 256, solar_backup_kw: 2.5, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-HP-002", eco_group: "HealthPosts", cluster_id: 1, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 256, solar_backup_kw: 2.4, road_grade: 4 },
    FacilityCatalogEntry { code: "MDG-HP-003", eco_group: "HealthPosts", cluster_id: 2, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 192, solar_backup_kw: 2.2, road_grade: 4 },
    FacilityCatalogEntry { code: "MDG-HP-004", eco_group: "HealthPosts", cluster_id: 3, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 128, solar_backup_kw: 2.0, road_grade: 5 },
    FacilityCatalogEntry { code: "MDG-HP-005", eco_group: "HealthPosts", cluster_id: 4, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 256, solar_backup_kw: 2.6, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-HP-006", eco_group: "HealthPosts", cluster_id: 5, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 192, solar_backup_kw: 2.1, road_grade: 4 },
    FacilityCatalogEntry { code: "MDG-HP-007", eco_group: "HealthPosts", cluster_id: 6, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 128, solar_backup_kw: 1.8, road_grade: 5 },
    FacilityCatalogEntry { code: "MDG-HP-008", eco_group: "HealthPosts", cluster_id: 7, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 256, solar_backup_kw: 2.5, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-HP-009", eco_group: "HealthPosts", cluster_id: 8, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 192, solar_backup_kw: 2.3, road_grade: 4 },
    FacilityCatalogEntry { code: "MDG-HP-010", eco_group: "HealthPosts", cluster_id: 9, base_beds: 2, base_amb_slots: 0, link_bandwidth_kbps: 256, solar_backup_kw: 2.4, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-RH-001", eco_group: "ReferralHospitals", cluster_id: 0, base_beds: 40, base_amb_slots: 6, link_bandwidth_kbps: 4096, solar_backup_kw: 25.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-RH-002", eco_group: "ReferralHospitals", cluster_id: 1, base_beds: 48, base_amb_slots: 7, link_bandwidth_kbps: 4096, solar_backup_kw: 28.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-RH-003", eco_group: "ReferralHospitals", cluster_id: 2, base_beds: 36, base_amb_slots: 5, link_bandwidth_kbps: 2048, solar_backup_kw: 22.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-RH-004", eco_group: "ReferralHospitals", cluster_id: 3, base_beds: 42, base_amb_slots: 6, link_bandwidth_kbps: 4096, solar_backup_kw: 24.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-RH-005", eco_group: "ReferralHospitals", cluster_id: 4, base_beds: 52, base_amb_slots: 8, link_bandwidth_kbps: 8192, solar_backup_kw: 32.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-RH-006", eco_group: "ReferralHospitals", cluster_id: 5, base_beds: 38, base_amb_slots: 5, link_bandwidth_kbps: 2048, solar_backup_kw: 20.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-RH-007", eco_group: "ReferralHospitals", cluster_id: 6, base_beds: 34, base_amb_slots: 5, link_bandwidth_kbps: 2048, solar_backup_kw: 18.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-RH-008", eco_group: "ReferralHospitals", cluster_id: 7, base_beds: 44, base_amb_slots: 6, link_bandwidth_kbps: 4096, solar_backup_kw: 26.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-RH-009", eco_group: "ReferralHospitals", cluster_id: 8, base_beds: 40, base_amb_slots: 6, link_bandwidth_kbps: 4096, solar_backup_kw: 24.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-RH-010", eco_group: "ReferralHospitals", cluster_id: 9, base_beds: 46, base_amb_slots: 7, link_bandwidth_kbps: 4096, solar_backup_kw: 27.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-MU-001", eco_group: "MobileUnits", cluster_id: 0, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 256, solar_backup_kw: 1.5, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-MU-002", eco_group: "MobileUnits", cluster_id: 1, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 256, solar_backup_kw: 1.5, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-MU-003", eco_group: "MobileUnits", cluster_id: 2, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 192, solar_backup_kw: 1.4, road_grade: 4 },
    FacilityCatalogEntry { code: "MDG-MU-004", eco_group: "MobileUnits", cluster_id: 3, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 192, solar_backup_kw: 1.4, road_grade: 4 },
    FacilityCatalogEntry { code: "MDG-MU-005", eco_group: "MobileUnits", cluster_id: 4, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 256, solar_backup_kw: 1.6, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-MU-006", eco_group: "MobileUnits", cluster_id: 5, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 192, solar_backup_kw: 1.4, road_grade: 4 },
    FacilityCatalogEntry { code: "MDG-MU-007", eco_group: "MobileUnits", cluster_id: 6, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 128, solar_backup_kw: 1.2, road_grade: 5 },
    FacilityCatalogEntry { code: "MDG-MU-008", eco_group: "MobileUnits", cluster_id: 7, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 256, solar_backup_kw: 1.5, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-MU-009", eco_group: "MobileUnits", cluster_id: 8, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 192, solar_backup_kw: 1.4, road_grade: 4 },
    FacilityCatalogEntry { code: "MDG-MU-010", eco_group: "MobileUnits", cluster_id: 9, base_beds: 1, base_amb_slots: 2, link_bandwidth_kbps: 256, solar_backup_kw: 1.5, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-TH-001", eco_group: "TeleconsultHubs", cluster_id: 0, base_beds: 0, base_amb_slots: 0, link_bandwidth_kbps: 8192, solar_backup_kw: 12.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-TH-002", eco_group: "TeleconsultHubs", cluster_id: 2, base_beds: 0, base_amb_slots: 0, link_bandwidth_kbps: 8192, solar_backup_kw: 12.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-TH-003", eco_group: "TeleconsultHubs", cluster_id: 4, base_beds: 0, base_amb_slots: 0, link_bandwidth_kbps: 8192, solar_backup_kw: 14.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-TH-004", eco_group: "TeleconsultHubs", cluster_id: 6, base_beds: 0, base_amb_slots: 0, link_bandwidth_kbps: 4096, solar_backup_kw: 10.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-TH-005", eco_group: "TeleconsultHubs", cluster_id: 8, base_beds: 0, base_amb_slots: 0, link_bandwidth_kbps: 8192, solar_backup_kw: 12.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-AB-001", eco_group: "AmbulanceBases", cluster_id: 0, base_beds: 0, base_amb_slots: 8, link_bandwidth_kbps: 512, solar_backup_kw: 6.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-AB-002", eco_group: "AmbulanceBases", cluster_id: 1, base_beds: 0, base_amb_slots: 8, link_bandwidth_kbps: 512, solar_backup_kw: 6.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-AB-003", eco_group: "AmbulanceBases", cluster_id: 2, base_beds: 0, base_amb_slots: 6, link_bandwidth_kbps: 384, solar_backup_kw: 5.5, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-AB-004", eco_group: "AmbulanceBases", cluster_id: 3, base_beds: 0, base_amb_slots: 6, link_bandwidth_kbps: 384, solar_backup_kw: 5.5, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-AB-005", eco_group: "AmbulanceBases", cluster_id: 4, base_beds: 0, base_amb_slots: 10, link_bandwidth_kbps: 768, solar_backup_kw: 7.0, road_grade: 1 },
    FacilityCatalogEntry { code: "MDG-AB-006", eco_group: "AmbulanceBases", cluster_id: 5, base_beds: 0, base_amb_slots: 6, link_bandwidth_kbps: 384, solar_backup_kw: 5.0, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-AB-007", eco_group: "AmbulanceBases", cluster_id: 6, base_beds: 0, base_amb_slots: 6, link_bandwidth_kbps: 384, solar_backup_kw: 5.0, road_grade: 3 },
    FacilityCatalogEntry { code: "MDG-AB-008", eco_group: "AmbulanceBases", cluster_id: 7, base_beds: 0, base_amb_slots: 8, link_bandwidth_kbps: 512, solar_backup_kw: 6.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-AB-009", eco_group: "AmbulanceBases", cluster_id: 8, base_beds: 0, base_amb_slots: 8, link_bandwidth_kbps: 512, solar_backup_kw: 6.0, road_grade: 2 },
    FacilityCatalogEntry { code: "MDG-AB-010", eco_group: "AmbulanceBases", cluster_id: 9, base_beds: 0, base_amb_slots: 8, link_bandwidth_kbps: 512, solar_backup_kw: 6.0, road_grade: 2 },
];

#[derive(Clone, Copy, Debug)]
pub struct RoadCorridorSpec {
    pub corridor_id: &'static str,
    pub from_cluster: usize,
    pub to_cluster: usize,
    pub length_km: f64,
    pub flood_risk: f64,
    pub bridge_count: u8,
}

pub const ROAD_CORRIDORS: &[RoadCorridorSpec] = &[
    RoadCorridorSpec { corridor_id: "RC-01", from_cluster: 0, to_cluster: 1, length_km: 18.4, flood_risk: 0.14, bridge_count: 2 },
    RoadCorridorSpec { corridor_id: "RC-02", from_cluster: 1, to_cluster: 2, length_km: 22.1, flood_risk: 0.22, bridge_count: 3 },
    RoadCorridorSpec { corridor_id: "RC-03", from_cluster: 2, to_cluster: 3, length_km: 31.5, flood_risk: 0.35, bridge_count: 4 },
    RoadCorridorSpec { corridor_id: "RC-04", from_cluster: 3, to_cluster: 4, length_km: 15.8, flood_risk: 0.19, bridge_count: 1 },
    RoadCorridorSpec { corridor_id: "RC-05", from_cluster: 4, to_cluster: 5, length_km: 27.0, flood_risk: 0.28, bridge_count: 3 },
    RoadCorridorSpec { corridor_id: "RC-06", from_cluster: 5, to_cluster: 6, length_km: 34.2, flood_risk: 0.41, bridge_count: 5 },
    RoadCorridorSpec { corridor_id: "RC-07", from_cluster: 6, to_cluster: 7, length_km: 19.6, flood_risk: 0.24, bridge_count: 2 },
    RoadCorridorSpec { corridor_id: "RC-08", from_cluster: 7, to_cluster: 8, length_km: 25.3, flood_risk: 0.18, bridge_count: 2 },
    RoadCorridorSpec { corridor_id: "RC-09", from_cluster: 8, to_cluster: 9, length_km: 29.7, flood_risk: 0.31, bridge_count: 3 },
    RoadCorridorSpec { corridor_id: "RC-10", from_cluster: 9, to_cluster: 0, length_km: 21.0, flood_risk: 0.16, bridge_count: 2 },
];

#[derive(Clone, Copy, Debug)]
pub struct TriageProtocolSpec {
    pub protocol_code: &'static str,
    pub severity_tier: u8,
    pub max_wait_ticks: u16,
    pub teleconsult_eligible: bool,
    pub ambulance_priority: u8,
}

pub const TRIAGE_PROTOCOLS: &[TriageProtocolSpec] = &[
    TriageProtocolSpec { protocol_code: "TRG-MILD-01", severity_tier: 0, max_wait_ticks: 18, teleconsult_eligible: true, ambulance_priority: 1 },
    TriageProtocolSpec { protocol_code: "TRG-MILD-02", severity_tier: 0, max_wait_ticks: 16, teleconsult_eligible: true, ambulance_priority: 1 },
    TriageProtocolSpec { protocol_code: "TRG-MOD-01", severity_tier: 1, max_wait_ticks: 10, teleconsult_eligible: true, ambulance_priority: 2 },
    TriageProtocolSpec { protocol_code: "TRG-MOD-02", severity_tier: 1, max_wait_ticks: 8, teleconsult_eligible: true, ambulance_priority: 2 },
    TriageProtocolSpec { protocol_code: "TRG-SEV-01", severity_tier: 2, max_wait_ticks: 4, teleconsult_eligible: false, ambulance_priority: 3 },
    TriageProtocolSpec { protocol_code: "TRG-SEV-02", severity_tier: 2, max_wait_ticks: 3, teleconsult_eligible: false, ambulance_priority: 3 },
    TriageProtocolSpec { protocol_code: "TRG-MAT-01", severity_tier: 2, max_wait_ticks: 3, teleconsult_eligible: true, ambulance_priority: 3 },
    TriageProtocolSpec { protocol_code: "TRG-TRAU-01", severity_tier: 2, max_wait_ticks: 2, teleconsult_eligible: false, ambulance_priority: 3 },
];

pub fn verify_facility_catalog() -> bool {
    if FACILITY_CATALOG.len() < 50 || ROAD_CORRIDORS.len() < 10 || TRIAGE_PROTOCOLS.len() < 8 {
        return false;
    }
    for e in FACILITY_CATALOG {
        if e.cluster_id >= 10 || e.link_bandwidth_kbps == 0 || e.solar_backup_kw <= 0.0 || e.road_grade == 0 {
            return false;
        }
    }
    for rc in ROAD_CORRIDORS {
        if rc.from_cluster >= 10 || rc.to_cluster >= 10 || rc.length_km <= 0.0 || rc.flood_risk <= 0.0 {
            return false;
        }
    }
    true
}

pub fn catalog_total_bandwidth_kbps() -> u64 {
    FACILITY_CATALOG.iter().map(|e| u64::from(e.link_bandwidth_kbps)).sum()
}

pub fn catalog_total_beds() -> u64 {
    FACILITY_CATALOG.iter().map(|e| u64::from(e.base_beds)).sum()
}

pub fn catalog_total_amb_slots() -> u64 {
    FACILITY_CATALOG.iter().map(|e| u64::from(e.base_amb_slots)).sum()
}
