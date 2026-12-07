//! 30 ekosistem gawat darurat & dispatch ambulans S33 (Kairos), masing-masing 34 entitas.

use crate::rng::KairosRng;

pub const ECO_COUNT: usize = 30;
pub const ENTITIES_PER_ECO: usize = 34;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum EmsRoleGroup {
    HospitalER,
    PrehospitalFleet,
    CallDispatch,
    ClinicalSupport,
    CoordinationOps,
    FleetLogistics,
    TelemetryAlert,
}

#[derive(Clone, Copy, Debug)]
pub struct KairosEcosystem {
    pub idx: u8,
    pub label: &'static str,
    pub group: EmsRoleGroup,
    pub bed_or_unit_cap: f64,
    pub call_sensitivity: f64,
    pub road_sensitivity: f64,
    pub er_load_weight: f64,
    pub primary_kpi: &'static str,
    pub baseline_target: f64,
}

pub const KAIROS_ECOSYSTEMS: [KairosEcosystem; ECO_COUNT] = [
    KairosEcosystem { idx: 0, label: "EmergencyRooms", group: EmsRoleGroup::HospitalER, bed_or_unit_cap: 130.0, call_sensitivity: 1.35, road_sensitivity: 0.90, er_load_weight: 1.45, primary_kpi: "er_boarding_clearance", baseline_target: 0.82 },
    KairosEcosystem { idx: 1, label: "AmbulanceBases", group: EmsRoleGroup::PrehospitalFleet, bed_or_unit_cap: 110.0, call_sensitivity: 1.25, road_sensitivity: 1.40, er_load_weight: 0.85, primary_kpi: "dispatch_readiness_pct", baseline_target: 0.85 },
    KairosEcosystem { idx: 2, label: "TraumaCenters", group: EmsRoleGroup::HospitalER, bed_or_unit_cap: 95.0, call_sensitivity: 1.15, road_sensitivity: 1.10, er_load_weight: 1.50, primary_kpi: "critical_survival_proxy", baseline_target: 0.80 },
    KairosEcosystem { idx: 3, label: "CallCenters", group: EmsRoleGroup::CallDispatch, bed_or_unit_cap: 145.0, call_sensitivity: 1.50, road_sensitivity: 0.70, er_load_weight: 0.65, primary_kpi: "call_answer_timeliness", baseline_target: 0.90 },
    KairosEcosystem { idx: 4, label: "TriageDesks", group: EmsRoleGroup::HospitalER, bed_or_unit_cap: 120.0, call_sensitivity: 1.30, road_sensitivity: 0.60, er_load_weight: 1.25, primary_kpi: "triage_accuracy_index", baseline_target: 0.86 },
    KairosEcosystem { idx: 5, label: "ObservationWards", group: EmsRoleGroup::HospitalER, bed_or_unit_cap: 135.0, call_sensitivity: 1.05, road_sensitivity: 0.55, er_load_weight: 1.30, primary_kpi: "ward_turnover_rate", baseline_target: 0.79 },
    KairosEcosystem { idx: 6, label: "OperatingTheaters", group: EmsRoleGroup::ClinicalSupport, bed_or_unit_cap: 75.0, call_sensitivity: 0.90, road_sensitivity: 0.50, er_load_weight: 1.40, primary_kpi: "surgical_slot_uptime", baseline_target: 0.83 },
    KairosEcosystem { idx: 7, label: "ICUBeds", group: EmsRoleGroup::ClinicalSupport, bed_or_unit_cap: 80.0, call_sensitivity: 0.95, road_sensitivity: 0.45, er_load_weight: 1.48, primary_kpi: "icu_headroom_margin", baseline_target: 0.76 },
    KairosEcosystem { idx: 8, label: "ImagingLabs", group: EmsRoleGroup::ClinicalSupport, bed_or_unit_cap: 105.0, call_sensitivity: 1.00, road_sensitivity: 0.40, er_load_weight: 1.15, primary_kpi: "scan_turnaround_idx", baseline_target: 0.84 },
    KairosEcosystem { idx: 9, label: "BloodBanks", group: EmsRoleGroup::ClinicalSupport, bed_or_unit_cap: 92.0, call_sensitivity: 0.85, road_sensitivity: 0.75, er_load_weight: 1.10, primary_kpi: "component_reserve_idx", baseline_target: 0.88 },
    KairosEcosystem { idx: 10, label: "PharmacyUnits", group: EmsRoleGroup::ClinicalSupport, bed_or_unit_cap: 118.0, call_sensitivity: 0.95, road_sensitivity: 0.50, er_load_weight: 1.05, primary_kpi: "stat_kit_availability", baseline_target: 0.91 },
    KairosEcosystem { idx: 11, label: "HelicopterPads", group: EmsRoleGroup::PrehospitalFleet, bed_or_unit_cap: 65.0, call_sensitivity: 0.80, road_sensitivity: 0.35, er_load_weight: 1.20, primary_kpi: "air_lift_dispatch_rate", baseline_target: 0.74 },
    KairosEcosystem { idx: 12, label: "FireRescueUnits", group: EmsRoleGroup::PrehospitalFleet, bed_or_unit_cap: 125.0, call_sensitivity: 1.20, road_sensitivity: 1.30, er_load_weight: 0.80, primary_kpi: "first_responder_reach", baseline_target: 0.87 },
    KairosEcosystem { idx: 13, label: "PoliceLiaisons", group: EmsRoleGroup::CoordinationOps, bed_or_unit_cap: 100.0, call_sensitivity: 1.10, road_sensitivity: 1.25, er_load_weight: 0.65, primary_kpi: "corridor_escort_rate", baseline_target: 0.82 },
    KairosEcosystem { idx: 14, label: "TrafficControl", group: EmsRoleGroup::TelemetryAlert, bed_or_unit_cap: 138.0, call_sensitivity: 0.85, road_sensitivity: 1.50, er_load_weight: 0.60, primary_kpi: "signal_preemption_gain", baseline_target: 0.84 },
    KairosEcosystem { idx: 15, label: "DispatchSoftware", group: EmsRoleGroup::CallDispatch, bed_or_unit_cap: 150.0, call_sensitivity: 1.35, road_sensitivity: 1.15, er_load_weight: 0.75, primary_kpi: "cad_routing_latency", baseline_target: 0.92 },
    KairosEcosystem { idx: 16, label: "RadioNetworks", group: EmsRoleGroup::CallDispatch, bed_or_unit_cap: 142.0, call_sensitivity: 1.25, road_sensitivity: 0.95, er_load_weight: 0.70, primary_kpi: "channel_uptime_pct", baseline_target: 0.93 },
    KairosEcosystem { idx: 17, label: "HospitalDiversions", group: EmsRoleGroup::CoordinationOps, bed_or_unit_cap: 88.0, call_sensitivity: 1.10, road_sensitivity: 1.20, er_load_weight: 1.35, primary_kpi: "diversion_balance_idx", baseline_target: 0.77 },
    KairosEcosystem { idx: 18, label: "TransferCoordinators", group: EmsRoleGroup::CoordinationOps, bed_or_unit_cap: 96.0, call_sensitivity: 1.05, road_sensitivity: 1.15, er_load_weight: 1.25, primary_kpi: "handover_smoothness", baseline_target: 0.81 },
    KairosEcosystem { idx: 19, label: "NurseStaffing", group: EmsRoleGroup::ClinicalSupport, bed_or_unit_cap: 112.0, call_sensitivity: 1.15, road_sensitivity: 0.50, er_load_weight: 1.40, primary_kpi: "nurse_bay_coverage", baseline_target: 0.80 },
    KairosEcosystem { idx: 20, label: "PhysicianRosters", group: EmsRoleGroup::ClinicalSupport, bed_or_unit_cap: 98.0, call_sensitivity: 1.10, road_sensitivity: 0.45, er_load_weight: 1.35, primary_kpi: "attending_coverage", baseline_target: 0.83 },
    KairosEcosystem { idx: 21, label: "ParamedicTeams", group: EmsRoleGroup::PrehospitalFleet, bed_or_unit_cap: 116.0, call_sensitivity: 1.30, road_sensitivity: 1.35, er_load_weight: 0.95, primary_kpi: "field_crew_availability", baseline_target: 0.84 },
    KairosEcosystem { idx: 22, label: "TrainingPrograms", group: EmsRoleGroup::CoordinationOps, bed_or_unit_cap: 86.0, call_sensitivity: 0.70, road_sensitivity: 0.55, er_load_weight: 0.90, primary_kpi: "protocol_adherence", baseline_target: 0.85 },
    KairosEcosystem { idx: 23, label: "MaintenanceShops", group: EmsRoleGroup::FleetLogistics, bed_or_unit_cap: 90.0, call_sensitivity: 0.75, road_sensitivity: 1.05, er_load_weight: 0.65, primary_kpi: "fleet_mttr_score", baseline_target: 0.81 },
    KairosEcosystem { idx: 24, label: "FuelDepots", group: EmsRoleGroup::FleetLogistics, bed_or_unit_cap: 128.0, call_sensitivity: 0.80, road_sensitivity: 0.95, er_load_weight: 0.55, primary_kpi: "fuel_reserve_days", baseline_target: 0.90 },
    KairosEcosystem { idx: 25, label: "MassCasualtyPlans", group: EmsRoleGroup::CoordinationOps, bed_or_unit_cap: 102.0, call_sensitivity: 1.40, road_sensitivity: 1.10, er_load_weight: 1.30, primary_kpi: "surge_activation_idx", baseline_target: 0.78 },
    KairosEcosystem { idx: 26, label: "PublicHealthDesks", group: EmsRoleGroup::TelemetryAlert, bed_or_unit_cap: 108.0, call_sensitivity: 1.05, road_sensitivity: 0.65, er_load_weight: 0.95, primary_kpi: "syndromic_lead_score", baseline_target: 0.83 },
    KairosEcosystem { idx: 27, label: "HospitalRegistries", group: EmsRoleGroup::TelemetryAlert, bed_or_unit_cap: 134.0, call_sensitivity: 0.95, road_sensitivity: 0.60, er_load_weight: 1.05, primary_kpi: "bed_telemetry_freshness", baseline_target: 0.89 },
    KairosEcosystem { idx: 28, label: "FundingPrograms", group: EmsRoleGroup::FleetLogistics, bed_or_unit_cap: 104.0, call_sensitivity: 0.65, road_sensitivity: 0.70, er_load_weight: 0.95, primary_kpi: "ems_grant_leverage", baseline_target: 0.82 },
    KairosEcosystem { idx: 29, label: "WeatherFeeds", group: EmsRoleGroup::TelemetryAlert, bed_or_unit_cap: 122.0, call_sensitivity: 0.90, road_sensitivity: 1.25, er_load_weight: 0.75, primary_kpi: "flood_alert_lead", baseline_target: 0.86 },
];

pub fn evaluate_ecosystem_benchmark(eco_idx: usize, seed: u64) -> f64 {
    let eco = &KAIROS_ECOSYSTEMS[eco_idx % ECO_COUNT];
    let mut rng = KairosRng::from_seed(seed ^ ((eco_idx as u64) << 16));
    let call_arr = rng.poisson(7.5 + eco.call_sensitivity * 4.2) as f64;
    let stay_gamma = rng.gamma(2.3 + eco.er_load_weight, 1.2);
    let high_acuity = rng.beta(2.0 + eco.er_load_weight * 1.5, 2.5);
    let fleet_wb = rng.weibull(1.7 + eco.road_sensitivity * 0.3, 1.25);
    let grp_offset = match eco.group {
        EmsRoleGroup::HospitalER => -0.02,
        EmsRoleGroup::CallDispatch => 0.03,
        EmsRoleGroup::PrehospitalFleet => 0.015,
        EmsRoleGroup::TelemetryAlert => 0.02,
        _ => 0.005,
    };
    let val = eco.baseline_target * 0.50
        + high_acuity * 0.24
        + (eco.bed_or_unit_cap / (eco.bed_or_unit_cap + call_arr * 2.3 + stay_gamma + fleet_wb)) * 0.26
        + grp_offset;
    val.clamp(0.10, 0.99)
}

pub fn check_ecosystem_spread(benchmarks: &[f64]) -> (bool, f64, f64) {
    if benchmarks.len() != ECO_COUNT {
        return (false, 0.0, 0.0);
    }
    let mn = benchmarks.iter().copied().fold(f64::INFINITY, f64::min);
    let mx = benchmarks.iter().copied().fold(f64::NEG_INFINITY, f64::max);
    let mean = benchmarks.iter().sum::<f64>() / (ECO_COUNT as f64);
    let var = benchmarks.iter().map(|&v| (v - mean) * (v - mean)).sum::<f64>() / (ECO_COUNT as f64);
    let sd = var.sqrt();
    let spread = mx - mn;
    (spread > 0.05 && sd > 0.01, spread, sd)
}

pub fn compute_er_surge_headroom(eco_idx: usize, incoming_patients: f64, cap_scale: f64) -> f64 {
    let eco = &KAIROS_ECOSYSTEMS[eco_idx % ECO_COUNT];
    let eff_beds = (eco.bed_or_unit_cap * cap_scale).max(1.0);
    let weighted_demand = incoming_patients * eco.er_load_weight;
    ((eff_beds - weighted_demand) / eff_beds).clamp(-1.5, 1.0)
}

pub fn compute_fleet_availability_curve(eco_idx: usize, road_delay: f64, cap_scale: f64) -> f64 {
    let eco = &KAIROS_ECOSYSTEMS[eco_idx % ECO_COUNT];
    let base_fleet = (eco.bed_or_unit_cap * 0.45 * cap_scale).max(1.0);
    let delay_drag = (road_delay * eco.road_sensitivity).clamp(0.4, 3.5);
    (base_fleet / (base_fleet + delay_drag * 12.0)).clamp(0.10, 0.99)
}

pub fn compute_all_ems_pressures(base_calls: f64, road_delay: f64, cap_scale: f64, seed: u64) -> Vec<(f64, f64)> {
    let mut out = Vec::with_capacity(ECO_COUNT);
    for idx in 0..ECO_COUNT {
        let mut rng = KairosRng::from_seed(seed ^ ((idx as u64).wrapping_mul(0x9e37_79b9_7f4a_7c15)));
        let jitter = 0.88 + 0.24 * rng.unit_f64();
        let er_h = compute_er_surge_headroom(idx, base_calls * jitter, cap_scale);
        let fl_a = compute_fleet_availability_curve(idx, road_delay * jitter, cap_scale);
        out.push((er_h, fl_a));
    }
    out
}

pub fn summarize_ems_cluster_weights() -> [f64; 10] {
    let mut weights = [0.0; 10];
    for (idx, eco) in KAIROS_ECOSYSTEMS.iter().enumerate() {
        let cid = idx % 10;
        weights[cid] += eco.er_load_weight + eco.road_sensitivity;
    }
    weights
}

pub fn summarize_ems_domain_capacities() -> [f64; 7] {
    let mut caps = [0.0; 7];
    for eco in &KAIROS_ECOSYSTEMS {
        let idx = match eco.group {
            EmsRoleGroup::HospitalER => 0,
            EmsRoleGroup::PrehospitalFleet => 1,
            EmsRoleGroup::CallDispatch => 2,
            EmsRoleGroup::ClinicalSupport => 3,
            EmsRoleGroup::CoordinationOps => 4,
            EmsRoleGroup::FleetLogistics => 5,
            EmsRoleGroup::TelemetryAlert => 6,
        };
        caps[idx] += eco.bed_or_unit_cap;
    }
    caps
}

pub fn compute_weighted_ems_index(eco_benchmarks: &[f64]) -> f64 {
    if eco_benchmarks.len() != ECO_COUNT {
        return 0.0;
    }
    let mut acc = 0.0;
    let mut wsum = 0.0;
    for (i, &b) in eco_benchmarks.iter().enumerate() {
        let w = KAIROS_ECOSYSTEMS[i].er_load_weight;
        acc += b * w;
        wsum += w;
    }
    if wsum > 0.0 { acc / wsum } else { 0.0 }
}

pub fn compute_dispatch_saturation_index(
    active_calls: f64,
    available_units: f64,
    er_boarding: f64,
) -> f64 {
    let denom = available_units.max(1.0);
    let fleet_ratio = active_calls / denom;
    let boarding_penalty = (er_boarding / 100.0).clamp(0.0, 2.5);
    (fleet_ratio * (1.0 + 0.35 * boarding_penalty)).clamp(0.0, 10.0)
}

pub fn compute_ems_headroom_profile(eco_benchmarks: &[f64]) -> [f64; 3] {
    if eco_benchmarks.len() != ECO_COUNT {
        return [0.0; 3];
    }
    let mut min_val = f64::INFINITY;
    let mut max_val = f64::NEG_INFINITY;
    let mut sum = 0.0;
    for &b in eco_benchmarks {
        if b < min_val {
            min_val = b;
        }
        if b > max_val {
            max_val = b;
        }
        sum += b;
    }
    [min_val, sum / (ECO_COUNT as f64), max_val]
}

pub fn classify_surge_tier(saturation_idx: f64) -> &'static str {
    if saturation_idx >= 2.2 {
        "RED_DIVERSION"
    } else if saturation_idx >= 1.3 {
        "AMBER_ELEVATED"
    } else {
        "GREEN_NOMINAL"
    }
}
