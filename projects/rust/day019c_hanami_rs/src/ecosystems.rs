//! 30 ekosistem sintetis S32 (Hanami), dengan benchmark kontrol dan sensitivitas kerumunan/dampak.

pub const NUM_ECOSYSTEMS: usize = 30;
pub const ENTITIES_PER_ECOSYSTEM: usize = 34;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum EcoDomain {
    Attraction,
    EntryGate,
    TransitParking,
    Stewardship,
    Restoration,
    LocalEconomy,
    Monitoring,
}

#[derive(Clone, Copy, Debug)]
pub struct EcosystemSpec {
    pub id: u8,
    pub name: &'static str,
    pub domain: EcoDomain,
    pub base_capacity: f64,
    pub attraction_weight: f64,
    pub fragility_weight: f64,
    pub recovery_weight: f64,
    pub target_metric: &'static str,
    pub benchmark_target: f64,
}

pub const ECOSYSTEMS: [EcosystemSpec; NUM_ECOSYSTEMS] = [
    EcosystemSpec { id: 0, name: "ParkTrails", domain: EcoDomain::Attraction, base_capacity: 135.0, attraction_weight: 1.40, fragility_weight: 1.25, recovery_weight: 0.90, target_metric: "trail_crowding_index", benchmark_target: 0.84 },
    EcosystemSpec { id: 1, name: "TempleGrounds", domain: EcoDomain::Attraction, base_capacity: 115.0, attraction_weight: 1.45, fragility_weight: 1.15, recovery_weight: 1.00, target_metric: "precinct_density_ratio", benchmark_target: 0.81 },
    EcosystemSpec { id: 2, name: "ViewPoints", domain: EcoDomain::Attraction, base_capacity: 95.0, attraction_weight: 1.50, fragility_weight: 1.20, recovery_weight: 0.85, target_metric: "overlook_saturation", benchmark_target: 0.77 },
    EcosystemSpec { id: 3, name: "CoastalBeaches", domain: EcoDomain::Attraction, base_capacity: 150.0, attraction_weight: 1.30, fragility_weight: 1.35, recovery_weight: 0.80, target_metric: "shoreline_erosion_idx", benchmark_target: 0.79 },
    EcosystemSpec { id: 4, name: "ShrineGates", domain: EcoDomain::EntryGate, base_capacity: 125.0, attraction_weight: 1.20, fragility_weight: 0.80, recovery_weight: 1.05, target_metric: "gate_throughput_rate", benchmark_target: 0.88 },
    EcosystemSpec { id: 5, name: "ForestRoutes", domain: EcoDomain::Attraction, base_capacity: 120.0, attraction_weight: 1.10, fragility_weight: 1.30, recovery_weight: 0.95, target_metric: "canopy_trail_wear", benchmark_target: 0.82 },
    EcosystemSpec { id: 6, name: "MountainPeaks", domain: EcoDomain::Attraction, base_capacity: 80.0, attraction_weight: 1.25, fragility_weight: 1.45, recovery_weight: 0.70, target_metric: "alpine_recovery_rate", benchmark_target: 0.72 },
    EcosystemSpec { id: 7, name: "LakeShores", domain: EcoDomain::Attraction, base_capacity: 118.0, attraction_weight: 1.15, fragility_weight: 1.25, recovery_weight: 0.88, target_metric: "riparian_buffer_idx", benchmark_target: 0.80 },
    EcosystemSpec { id: 8, name: "CampingGrounds", domain: EcoDomain::LocalEconomy, base_capacity: 105.0, attraction_weight: 0.95, fragility_weight: 1.10, recovery_weight: 1.00, target_metric: "site_rotation_score", benchmark_target: 0.83 },
    EcosystemSpec { id: 9, name: "ParkingAreas", domain: EcoDomain::TransitParking, base_capacity: 140.0, attraction_weight: 1.15, fragility_weight: 0.75, recovery_weight: 1.15, target_metric: "lot_overflow_ratio", benchmark_target: 0.76 },
    EcosystemSpec { id: 10, name: "ShuttleBuses", domain: EcoDomain::TransitParking, base_capacity: 130.0, attraction_weight: 1.05, fragility_weight: 0.65, recovery_weight: 1.25, target_metric: "shuttle_mode_share", benchmark_target: 0.85 },
    EcosystemSpec { id: 11, name: "TicketOffices", domain: EcoDomain::EntryGate, base_capacity: 112.0, attraction_weight: 1.10, fragility_weight: 0.60, recovery_weight: 1.10, target_metric: "quota_issuance_rate", benchmark_target: 0.89 },
    EcosystemSpec { id: 12, name: "GuideAssociations", domain: EcoDomain::LocalEconomy, base_capacity: 92.0, attraction_weight: 0.90, fragility_weight: 0.70, recovery_weight: 1.20, target_metric: "guided_dispersal_share", benchmark_target: 0.84 },
    EcosystemSpec { id: 13, name: "RangerPosts", domain: EcoDomain::Stewardship, base_capacity: 98.0, attraction_weight: 0.80, fragility_weight: 0.95, recovery_weight: 1.35, target_metric: "patrol_compliance_idx", benchmark_target: 0.87 },
    EcosystemSpec { id: 14, name: "VisitorCenters", domain: EcoDomain::EntryGate, base_capacity: 128.0, attraction_weight: 1.00, fragility_weight: 0.65, recovery_weight: 1.10, target_metric: "orientation_reach", benchmark_target: 0.90 },
    EcosystemSpec { id: 15, name: "FoodVendors", domain: EcoDomain::LocalEconomy, base_capacity: 136.0, attraction_weight: 1.15, fragility_weight: 0.85, recovery_weight: 1.00, target_metric: "vendor_revenue_equity", benchmark_target: 0.81 },
    EcosystemSpec { id: 16, name: "Lodgings", domain: EcoDomain::LocalEconomy, base_capacity: 122.0, attraction_weight: 0.95, fragility_weight: 0.80, recovery_weight: 1.05, target_metric: "bed_occupancy_balance", benchmark_target: 0.83 },
    EcosystemSpec { id: 17, name: "ToiletBlocks", domain: EcoDomain::Stewardship, base_capacity: 145.0, attraction_weight: 0.85, fragility_weight: 0.90, recovery_weight: 1.20, target_metric: "sanitation_uptime", benchmark_target: 0.91 },
    EcosystemSpec { id: 18, name: "WasteStations", domain: EcoDomain::Stewardship, base_capacity: 138.0, attraction_weight: 0.80, fragility_weight: 1.05, recovery_weight: 1.30, target_metric: "litter_capture_ratio", benchmark_target: 0.88 },
    EcosystemSpec { id: 19, name: "WildlifeZones", domain: EcoDomain::Restoration, base_capacity: 85.0, attraction_weight: 0.75, fragility_weight: 1.50, recovery_weight: 1.15, target_metric: "habitat_integrity_idx", benchmark_target: 0.78 },
    EcosystemSpec { id: 20, name: "RestorationCrews", domain: EcoDomain::Restoration, base_capacity: 90.0, attraction_weight: 0.65, fragility_weight: 1.10, recovery_weight: 1.50, target_metric: "recovery_velocity", benchmark_target: 0.82 },
    EcosystemSpec { id: 21, name: "TrailMaintenance", domain: EcoDomain::Restoration, base_capacity: 96.0, attraction_weight: 0.70, fragility_weight: 1.15, recovery_weight: 1.40, target_metric: "surface_repair_rate", benchmark_target: 0.80 },
    EcosystemSpec { id: 22, name: "WeatherStations", domain: EcoDomain::Monitoring, base_capacity: 110.0, attraction_weight: 0.75, fragility_weight: 0.85, recovery_weight: 1.05, target_metric: "weather_alert_lead", benchmark_target: 0.86 },
    EcosystemSpec { id: 23, name: "EmergencyPosts", domain: EcoDomain::Stewardship, base_capacity: 88.0, attraction_weight: 0.70, fragility_weight: 0.90, recovery_weight: 1.15, target_metric: "incident_response_idx", benchmark_target: 0.89 },
    EcosystemSpec { id: 24, name: "ReservationSystems", domain: EcoDomain::EntryGate, base_capacity: 142.0, attraction_weight: 1.10, fragility_weight: 0.70, recovery_weight: 1.25, target_metric: "slot_adherence_ratio", benchmark_target: 0.87 },
    EcosystemSpec { id: 25, name: "CrowdCounters", domain: EcoDomain::Monitoring, base_capacity: 132.0, attraction_weight: 1.05, fragility_weight: 0.80, recovery_weight: 1.15, target_metric: "sensor_coverage_pct", benchmark_target: 0.92 },
    EcosystemSpec { id: 26, name: "LocalVillages", domain: EcoDomain::LocalEconomy, base_capacity: 108.0, attraction_weight: 0.95, fragility_weight: 0.95, recovery_weight: 1.10, target_metric: "local_benefit_share", benchmark_target: 0.79 },
    EcosystemSpec { id: 27, name: "EventOrganizers", domain: EcoDomain::Monitoring, base_capacity: 100.0, attraction_weight: 1.35, fragility_weight: 1.15, recovery_weight: 0.85, target_metric: "festival_pacing_idx", benchmark_target: 0.75 },
    EcosystemSpec { id: 28, name: "FundingPrograms", domain: EcoDomain::Restoration, base_capacity: 104.0, attraction_weight: 0.60, fragility_weight: 0.90, recovery_weight: 1.45, target_metric: "grant_restoration_yield", benchmark_target: 0.83 },
    EcosystemSpec { id: 29, name: "ConservationLabs", domain: EcoDomain::Monitoring, base_capacity: 94.0, attraction_weight: 0.65, fragility_weight: 1.20, recovery_weight: 1.35, target_metric: "ecological_audit_score", benchmark_target: 0.86 },
];

pub fn compute_ecosystem_benchmark(eco_idx: usize, seed: u64) -> f64 {
    let eco = &ECOSYSTEMS[eco_idx % NUM_ECOSYSTEMS];
    let mut rng = crate::rng::Xoshiro256Pp::from_seed(seed ^ ((eco_idx as u64) << 16));
    let arrivals = rng.sample_poisson(7.0 + eco.attraction_weight * 4.5) as f64;
    let stay_gamma = rng.sample_gamma(2.2 + eco.fragility_weight, 1.25);
    let pop_beta = rng.sample_beta(2.0 + eco.attraction_weight * 1.9, 2.1);
    let wear_wb = rng.sample_weibull(1.5 + eco.recovery_weight * 0.4, 1.3);
    let dom_adj = match eco.domain {
        EcoDomain::Attraction => -0.02,
        EcoDomain::Restoration => 0.04,
        EcoDomain::Stewardship => 0.025,
        EcoDomain::Monitoring => 0.015,
        _ => 0.005,
    };
    let score = (eco.benchmark_target * 0.50)
        + (pop_beta * 0.25)
        + (eco.base_capacity / (eco.base_capacity + arrivals * 2.2 + stay_gamma + wear_wb)) * 0.25
        + dom_adj;
    score.clamp(0.10, 0.99)
}

pub fn verify_ecosystem_diversity(benchmarks: &[f64]) -> (bool, f64, f64) {
    if benchmarks.len() != NUM_ECOSYSTEMS {
        return (false, 0.0, 0.0);
    }
    let mut min_v = f64::INFINITY;
    let mut max_v = f64::NEG_INFINITY;
    let mut sum = 0.0;
    for &v in benchmarks {
        if !v.is_finite() {
            return (false, 0.0, 0.0);
        }
        min_v = min_v.min(v);
        max_v = max_v.max(v);
        sum += v;
    }
    let mean = sum / (NUM_ECOSYSTEMS as f64);
    let var: f64 = benchmarks.iter().map(|&v| (v - mean) * (v - mean)).sum::<f64>() / (NUM_ECOSYSTEMS as f64);
    let sd = var.sqrt();
    let spread = max_v - min_v;
    (spread > 0.05 && sd > 0.01, spread, sd)
}

pub fn ecosystem_carrying_pressure(eco_idx: usize, visitors: f64, cap_mult: f64) -> f64 {
    let eco = &ECOSYSTEMS[eco_idx % NUM_ECOSYSTEMS];
    let eff_cap = (eco.base_capacity * cap_mult).max(1.0);
    let weighted = visitors * eco.attraction_weight;
    (weighted / eff_cap).clamp(0.01, 4.0)
}

pub fn ecosystem_habitat_vulnerability(eco_idx: usize, crowd_pressure: f64) -> f64 {
    let eco = &ECOSYSTEMS[eco_idx % NUM_ECOSYSTEMS];
    let net_stress = crowd_pressure * eco.fragility_weight / eco.recovery_weight.max(0.25);
    net_stress.clamp(0.01, 5.0)
}

pub fn compute_all_ecosystem_pressures(base_visitors: f64, cap_mult: f64, seed: u64) -> Vec<f64> {
    let mut out = Vec::with_capacity(NUM_ECOSYSTEMS);
    for idx in 0..NUM_ECOSYSTEMS {
        let mut rng = crate::rng::Xoshiro256Pp::from_seed(seed ^ ((idx as u64).wrapping_mul(0x9e37_79b9_7f4a_7c15)));
        let jitter = 0.90 + 0.20 * rng.next_f64();
        let p = ecosystem_carrying_pressure(idx, base_visitors * jitter, cap_mult);
        out.push(ecosystem_habitat_vulnerability(idx, p));
    }
    out
}
