#[derive(Clone, Copy, Debug)]
pub struct SatelliteScheduleEntry {
    pub link_id: &'static str,
    pub cluster_id: usize,
    pub primary_hub: &'static str,
    pub backup_hub: &'static str,
    pub uptime_target: f64,
    pub latency_ms: u16,
    pub store_forward_buffer_mb: u32,
}

pub const SATELLITE_SCHEDULES: &[SatelliteScheduleEntry] = &[
    SatelliteScheduleEntry { link_id: "SAT-00", cluster_id: 0, primary_hub: "MDG-TH-001", backup_hub: "MDG-TH-002", uptime_target: 0.96, latency_ms: 540, store_forward_buffer_mb: 2048 },
    SatelliteScheduleEntry { link_id: "SAT-01", cluster_id: 1, primary_hub: "MDG-TH-001", backup_hub: "MDG-TH-003", uptime_target: 0.94, latency_ms: 560, store_forward_buffer_mb: 2048 },
    SatelliteScheduleEntry { link_id: "SAT-02", cluster_id: 2, primary_hub: "MDG-TH-002", backup_hub: "MDG-TH-001", uptime_target: 0.95, latency_ms: 550, store_forward_buffer_mb: 2048 },
    SatelliteScheduleEntry { link_id: "SAT-03", cluster_id: 3, primary_hub: "MDG-TH-002", backup_hub: "MDG-TH-004", uptime_target: 0.91, latency_ms: 610, store_forward_buffer_mb: 4096 },
    SatelliteScheduleEntry { link_id: "SAT-04", cluster_id: 4, primary_hub: "MDG-TH-003", backup_hub: "MDG-TH-005", uptime_target: 0.97, latency_ms: 510, store_forward_buffer_mb: 2048 },
    SatelliteScheduleEntry { link_id: "SAT-05", cluster_id: 5, primary_hub: "MDG-TH-003", backup_hub: "MDG-TH-004", uptime_target: 0.92, latency_ms: 590, store_forward_buffer_mb: 4096 },
    SatelliteScheduleEntry { link_id: "SAT-06", cluster_id: 6, primary_hub: "MDG-TH-004", backup_hub: "MDG-TH-003", uptime_target: 0.89, latency_ms: 640, store_forward_buffer_mb: 4096 },
    SatelliteScheduleEntry { link_id: "SAT-07", cluster_id: 7, primary_hub: "MDG-TH-004", backup_hub: "MDG-TH-005", uptime_target: 0.93, latency_ms: 575, store_forward_buffer_mb: 2048 },
    SatelliteScheduleEntry { link_id: "SAT-08", cluster_id: 8, primary_hub: "MDG-TH-005", backup_hub: "MDG-TH-001", uptime_target: 0.95, latency_ms: 530, store_forward_buffer_mb: 2048 },
    SatelliteScheduleEntry { link_id: "SAT-09", cluster_id: 9, primary_hub: "MDG-TH-005", backup_hub: "MDG-TH-002", uptime_target: 0.94, latency_ms: 545, store_forward_buffer_mb: 2048 },
];

#[derive(Clone, Copy, Debug)]
pub struct SpecialistShiftSpec {
    pub shift_id: &'static str,
    pub roster_group: &'static str,
    pub start_tick_mod: usize,
    pub end_tick_mod: usize,
    pub consult_slots: u16,
    pub escalation_threshold: f64,
}

pub const SPECIALIST_SHIFTS: &[SpecialistShiftSpec] = &[
    SpecialistShiftSpec { shift_id: "SHF-GEN-A", roster_group: "GeneralTelemed", start_tick_mod: 0, end_tick_mod: 70, consult_slots: 18, escalation_threshold: 0.68 },
    SpecialistShiftSpec { shift_id: "SHF-GEN-B", roster_group: "GeneralTelemed", start_tick_mod: 70, end_tick_mod: 140, consult_slots: 16, escalation_threshold: 0.65 },
    SpecialistShiftSpec { shift_id: "SHF-GEN-C", roster_group: "GeneralTelemed", start_tick_mod: 140, end_tick_mod: 210, consult_slots: 14, escalation_threshold: 0.62 },
    SpecialistShiftSpec { shift_id: "SHF-MAT-A", roster_group: "MaternalTriage", start_tick_mod: 0, end_tick_mod: 105, consult_slots: 10, escalation_threshold: 0.55 },
    SpecialistShiftSpec { shift_id: "SHF-MAT-B", roster_group: "MaternalTriage", start_tick_mod: 105, end_tick_mod: 210, consult_slots: 10, escalation_threshold: 0.55 },
    SpecialistShiftSpec { shift_id: "SHF-PED-A", roster_group: "PediatricConsult", start_tick_mod: 0, end_tick_mod: 105, consult_slots: 12, escalation_threshold: 0.58 },
    SpecialistShiftSpec { shift_id: "SHF-PED-B", roster_group: "PediatricConsult", start_tick_mod: 105, end_tick_mod: 210, consult_slots: 12, escalation_threshold: 0.58 },
    SpecialistShiftSpec { shift_id: "SHF-EMR-A", roster_group: "EmergencyDesk", start_tick_mod: 0, end_tick_mod: 210, consult_slots: 8, escalation_threshold: 0.42 },
];

#[derive(Clone, Copy, Debug)]
pub struct StageDescriptor {
    pub stage_no: usize,
    pub group: char,
    pub code: &'static str,
    pub artifact_hint: &'static str,
}

pub fn build_stage_descriptors() -> Vec<StageDescriptor> {
    let mut out = Vec::with_capacity(165);
    let groups = ['A', 'B', 'C', 'D', 'E', 'F', 'G', 'H'];
    let hints = [
        "registry_audit",
        "consult_triage",
        "referral_queue",
        "ambulance_dispatch",
        "ecosystem_bench",
        "all_pairs_bitmap",
        "scenario_grid",
        "crn_sensitivity",
        "svg_visuals",
        "manifest_archive",
    ];
    for s in 1..=165 {
        let g = groups[(s - 1) * groups.len() / 165];
        let h = hints[(s - 1) % hints.len()];
        let code = match s % 5 {
            0 => "verify_checkpoint",
            1 => "init_state",
            2 => "execute_step",
            3 => "collect_ledger",
            _ => "emit_artifact",
        };
        out.push(StageDescriptor {
            stage_no: s,
            group: g,
            code,
            artifact_hint: h,
        });
    }
    out
}

pub fn verify_schedules_and_stages() -> bool {
    if SATELLITE_SCHEDULES.len() != 10 || SPECIALIST_SHIFTS.len() < 8 {
        return false;
    }
    for s in SATELLITE_SCHEDULES {
        if s.cluster_id >= 10 || s.uptime_target <= 0.0 || s.latency_ms == 0 || s.store_forward_buffer_mb == 0 {
            return false;
        }
    }
    for sh in SPECIALIST_SHIFTS {
        if sh.start_tick_mod >= sh.end_tick_mod || sh.consult_slots == 0 || sh.escalation_threshold <= 0.0 {
            return false;
        }
    }
    let stages = build_stage_descriptors();
    if stages.len() != 165 {
        return false;
    }
    for (idx, st) in stages.iter().enumerate() {
        if st.stage_no != idx + 1 {
            return false;
        }
    }
    true
}

#[derive(Clone, Copy, Debug)]
pub struct PairReasonSummary {
    pub reason: &'static str,
    pub weight_mult: f64,
    pub requires_road: bool,
    pub requires_link: bool,
}

pub const PAIR_REASONS: &[PairReasonSummary] = &[
    PairReasonSummary { reason: "shared_link", weight_mult: 1.15, requires_road: false, requires_link: true },
    PairReasonSummary { reason: "referral_route", weight_mult: 1.25, requires_road: true, requires_link: true },
    PairReasonSummary { reason: "transfer_route", weight_mult: 1.20, requires_road: true, requires_link: false },
    PairReasonSummary { reason: "local_resolution", weight_mult: 1.00, requires_road: false, requires_link: false },
    PairReasonSummary { reason: "capacity_conflict", weight_mult: 0.75, requires_road: false, requires_link: false },
    PairReasonSummary { reason: "no_process_route", weight_mult: 0.50, requires_road: false, requires_link: false },
];

pub fn verify_pair_reasons() -> bool {
    PAIR_REASONS.len() == 6 && PAIR_REASONS.iter().all(|p| p.weight_mult > 0.0 && !p.reason.is_empty())
}

#[derive(Clone, Copy, Debug)]
pub struct EcosystemFixtureCheck {
    pub eco_id: usize,
    pub min_expected_local: f64,
    pub max_expected_local: f64,
    pub min_expected_ref: f64,
    pub max_expected_ref: f64,
}

pub fn build_ecosystem_fixture_checks() -> Vec<EcosystemFixtureCheck> {
    let mut out = Vec::with_capacity(30);
    for eco_id in 0..30 {
        out.push(EcosystemFixtureCheck {
            eco_id,
            min_expected_local: 10.0,
            max_expected_local: 500.0,
            min_expected_ref: 10.0,
            max_expected_ref: 500.0,
        });
    }
    out
}

pub fn verify_ecosystem_fixtures() -> bool {
    let checks = build_ecosystem_fixture_checks();
    checks.len() == 30
        && checks
            .iter()
            .enumerate()
            .all(|(i, c)| c.eco_id == i && c.min_expected_local < c.max_expected_local)
}

#[derive(Clone, Copy, Debug)]
pub struct MobileUnitRoute {
    pub unit_code: &'static str,
    pub home_cluster: usize,
    pub stop_a: usize,
    pub stop_b: usize,
    pub fuel_budget_hr: u16,
}

pub const MOBILE_ROUTES: &[MobileUnitRoute] = &[
    MobileUnitRoute { unit_code: "MU-R0", home_cluster: 0, stop_a: 1, stop_b: 9, fuel_budget_hr: 12 },
    MobileUnitRoute { unit_code: "MU-R1", home_cluster: 1, stop_a: 2, stop_b: 0, fuel_budget_hr: 12 },
    MobileUnitRoute { unit_code: "MU-R2", home_cluster: 2, stop_a: 3, stop_b: 1, fuel_budget_hr: 14 },
    MobileUnitRoute { unit_code: "MU-R3", home_cluster: 3, stop_a: 4, stop_b: 2, fuel_budget_hr: 14 },
    MobileUnitRoute { unit_code: "MU-R4", home_cluster: 4, stop_a: 5, stop_b: 3, fuel_budget_hr: 10 },
    MobileUnitRoute { unit_code: "MU-R5", home_cluster: 5, stop_a: 6, stop_b: 4, fuel_budget_hr: 14 },
    MobileUnitRoute { unit_code: "MU-R6", home_cluster: 6, stop_a: 7, stop_b: 5, fuel_budget_hr: 16 },
    MobileUnitRoute { unit_code: "MU-R7", home_cluster: 7, stop_a: 8, stop_b: 6, fuel_budget_hr: 12 },
    MobileUnitRoute { unit_code: "MU-R8", home_cluster: 8, stop_a: 9, stop_b: 7, fuel_budget_hr: 12 },
    MobileUnitRoute { unit_code: "MU-R9", home_cluster: 9, stop_a: 0, stop_b: 8, fuel_budget_hr: 12 },
];

pub fn verify_mobile_routes() -> bool {
    MOBILE_ROUTES.len() == 10
        && MOBILE_ROUTES
            .iter()
            .all(|m| m.home_cluster < 10 && m.stop_a < 10 && m.stop_b < 10 && m.fuel_budget_hr > 0)
}

#[derive(Clone, Copy, Debug)]
pub struct DispensaryKitSpec {
    pub kit_id: &'static str,
    pub cluster_id: usize,
    pub cold_chain_hours: u16,
    pub restock_threshold: u16,
    pub unit_cost_synth: f64,
}

pub const DISPENSARY_KITS: &[DispensaryKitSpec] = &[
    DispensaryKitSpec { kit_id: "KIT-00", cluster_id: 0, cold_chain_hours: 48, restock_threshold: 12, unit_cost_synth: 14.5 },
    DispensaryKitSpec { kit_id: "KIT-01", cluster_id: 1, cold_chain_hours: 48, restock_threshold: 14, unit_cost_synth: 15.0 },
    DispensaryKitSpec { kit_id: "KIT-02", cluster_id: 2, cold_chain_hours: 36, restock_threshold: 10, unit_cost_synth: 13.8 },
    DispensaryKitSpec { kit_id: "KIT-03", cluster_id: 3, cold_chain_hours: 36, restock_threshold: 10, unit_cost_synth: 16.2 },
    DispensaryKitSpec { kit_id: "KIT-04", cluster_id: 4, cold_chain_hours: 60, restock_threshold: 16, unit_cost_synth: 14.0 },
    DispensaryKitSpec { kit_id: "KIT-05", cluster_id: 5, cold_chain_hours: 48, restock_threshold: 12, unit_cost_synth: 15.4 },
    DispensaryKitSpec { kit_id: "KIT-06", cluster_id: 6, cold_chain_hours: 36, restock_threshold: 10, unit_cost_synth: 16.8 },
    DispensaryKitSpec { kit_id: "KIT-07", cluster_id: 7, cold_chain_hours: 48, restock_threshold: 12, unit_cost_synth: 14.9 },
    DispensaryKitSpec { kit_id: "KIT-08", cluster_id: 8, cold_chain_hours: 48, restock_threshold: 14, unit_cost_synth: 15.1 },
    DispensaryKitSpec { kit_id: "KIT-09", cluster_id: 9, cold_chain_hours: 48, restock_threshold: 12, unit_cost_synth: 14.7 },
];

#[derive(Clone, Copy, Debug)]
pub struct VaccinationWaveSpec {
    pub wave_id: &'static str,
    pub season_idx: usize,
    pub start_tick: usize,
    pub end_tick: usize,
    pub target_cluster: usize,
    pub coverage_boost: f64,
}

pub const VACCINATION_WAVES: &[VaccinationWaveSpec] = &[
    VaccinationWaveSpec { wave_id: "VAC-S1-A", season_idx: 0, start_tick: 15, end_tick: 55, target_cluster: 0, coverage_boost: 0.08 },
    VaccinationWaveSpec { wave_id: "VAC-S1-B", season_idx: 0, start_tick: 60, end_tick: 100, target_cluster: 1, coverage_boost: 0.08 },
    VaccinationWaveSpec { wave_id: "VAC-S1-C", season_idx: 0, start_tick: 110, end_tick: 150, target_cluster: 2, coverage_boost: 0.09 },
    VaccinationWaveSpec { wave_id: "VAC-S1-D", season_idx: 0, start_tick: 155, end_tick: 195, target_cluster: 3, coverage_boost: 0.07 },
    VaccinationWaveSpec { wave_id: "VAC-S2-A", season_idx: 1, start_tick: 220, end_tick: 260, target_cluster: 4, coverage_boost: 0.09 },
    VaccinationWaveSpec { wave_id: "VAC-S2-B", season_idx: 1, start_tick: 265, end_tick: 305, target_cluster: 5, coverage_boost: 0.08 },
    VaccinationWaveSpec { wave_id: "VAC-S2-C", season_idx: 1, start_tick: 310, end_tick: 350, target_cluster: 6, coverage_boost: 0.07 },
    VaccinationWaveSpec { wave_id: "VAC-S2-D", season_idx: 1, start_tick: 355, end_tick: 395, target_cluster: 7, coverage_boost: 0.08 },
    VaccinationWaveSpec { wave_id: "VAC-S3-A", season_idx: 2, start_tick: 430, end_tick: 470, target_cluster: 8, coverage_boost: 0.09 },
    VaccinationWaveSpec { wave_id: "VAC-S3-B", season_idx: 2, start_tick: 475, end_tick: 515, target_cluster: 9, coverage_boost: 0.08 },
    VaccinationWaveSpec { wave_id: "VAC-S3-C", season_idx: 2, start_tick: 520, end_tick: 560, target_cluster: 0, coverage_boost: 0.08 },
    VaccinationWaveSpec { wave_id: "VAC-S3-D", season_idx: 2, start_tick: 565, end_tick: 605, target_cluster: 3, coverage_boost: 0.09 },
];

pub fn verify_kits_and_waves() -> bool {
    if DISPENSARY_KITS.len() != 10 || VACCINATION_WAVES.len() != 12 {
        return false;
    }
    for k in DISPENSARY_KITS {
        if k.cluster_id >= 10 || k.cold_chain_hours == 0 || k.unit_cost_synth <= 0.0 {
            return false;
        }
    }
    for w in VACCINATION_WAVES {
        if w.season_idx >= 3 || w.start_tick >= w.end_tick || w.target_cluster >= 10 || w.coverage_boost <= 0.0 {
            return false;
        }
    }
    true
}

#[derive(Clone, Copy, Debug)]
pub struct FundingAllocationSpec {
    pub program_code: &'static str,
    pub cluster_id: usize,
    pub teleconsult_share: f64,
    pub ambulance_share: f64,
    pub hospital_share: f64,
}

pub const FUNDING_ALLOCATIONS: &[FundingAllocationSpec] = &[
    FundingAllocationSpec { program_code: "FND-00", cluster_id: 0, teleconsult_share: 0.35, ambulance_share: 0.30, hospital_share: 0.35 },
    FundingAllocationSpec { program_code: "FND-01", cluster_id: 1, teleconsult_share: 0.34, ambulance_share: 0.31, hospital_share: 0.35 },
    FundingAllocationSpec { program_code: "FND-02", cluster_id: 2, teleconsult_share: 0.36, ambulance_share: 0.29, hospital_share: 0.35 },
    FundingAllocationSpec { program_code: "FND-03", cluster_id: 3, teleconsult_share: 0.32, ambulance_share: 0.34, hospital_share: 0.34 },
    FundingAllocationSpec { program_code: "FND-04", cluster_id: 4, teleconsult_share: 0.38, ambulance_share: 0.28, hospital_share: 0.34 },
    FundingAllocationSpec { program_code: "FND-05", cluster_id: 5, teleconsult_share: 0.33, ambulance_share: 0.33, hospital_share: 0.34 },
    FundingAllocationSpec { program_code: "FND-06", cluster_id: 6, teleconsult_share: 0.31, ambulance_share: 0.35, hospital_share: 0.34 },
    FundingAllocationSpec { program_code: "FND-07", cluster_id: 7, teleconsult_share: 0.35, ambulance_share: 0.31, hospital_share: 0.34 },
    FundingAllocationSpec { program_code: "FND-08", cluster_id: 8, teleconsult_share: 0.34, ambulance_share: 0.32, hospital_share: 0.34 },
    FundingAllocationSpec { program_code: "FND-09", cluster_id: 9, teleconsult_share: 0.35, ambulance_share: 0.30, hospital_share: 0.35 },
];

pub fn verify_funding_allocations() -> bool {
    FUNDING_ALLOCATIONS.len() == 10
        && FUNDING_ALLOCATIONS.iter().all(|f| {
            let s = f.teleconsult_share + f.ambulance_share + f.hospital_share;
            f.cluster_id < 10 && (s - 1.0).abs() < 1e-9
        })
}

pub fn catalog_summary_checksum() -> u64 {
    let mut acc = 0u64;
    for s in SATELLITE_SCHEDULES {
        acc = acc.wrapping_add(u64::from(s.latency_ms) + u64::from(s.store_forward_buffer_mb));
    }
    for sh in SPECIALIST_SHIFTS {
        acc = acc.wrapping_add(u64::from(sh.consult_slots));
    }
    for k in DISPENSARY_KITS {
        acc = acc.wrapping_add(u64::from(k.cold_chain_hours));
    }
    for w in VACCINATION_WAVES {
        acc = acc.wrapping_add((w.end_tick - w.start_tick) as u64);
    }
    acc
}
