use std::time::Instant;

use crate::audit::{check_registry, verify_hand_fixtures, verify_reference_trace};
use crate::catalogs::verify_facility_catalog;
use crate::catalogs_ext::{
    verify_ecosystem_fixtures, verify_funding_allocations, verify_kits_and_waves, verify_mobile_routes,
    verify_pair_reasons, verify_schedules_and_stages,
};
use crate::ecosystems::{evaluate_ecosystem_benchmarks, verify_ecosystem_distinctness, EcosystemBenchmark};
use crate::model::{run_parallel, run_scenario, ScenarioRow, TraceEntry};
use crate::pairs::WorkerScratch;
use crate::registry::{Registry, NUM_STAGES};
use crate::scenarios::{small_grid, TOTAL_SCENARIOS};

#[derive(Clone, Debug)]
pub struct StageTiming {
    pub stage_id: usize,
    pub label: &'static str,
    pub duration_us: u128,
}

pub struct SimulationPipelineResult {
    pub registry: Registry,
    pub ecosystems: Vec<EcosystemBenchmark>,
    pub distinct_ecosystems: usize,
    pub audit_counts: (usize, usize),
    pub hand_ok: bool,
    pub catalog_ok: bool,
    pub trace_ok: bool,
    pub placebo_diff: f64,
    pub rows: Vec<ScenarioRow>,
    pub traces: Vec<TraceEntry>,
    pub stages: Vec<StageTiming>,
}

pub fn execute_madang_pipeline(small_mode: bool, workers: usize) -> SimulationPipelineResult {
    let mut stages = Vec::with_capacity(NUM_STAGES);

    let t0 = Instant::now();
    let registry = Registry::build();
    stages.push(StageTiming {
        stage_id: 0,
        label: "build_service_registry",
        duration_us: t0.elapsed().as_micros(),
    });

    let t1 = Instant::now();
    let ecosystems = evaluate_ecosystem_benchmarks();
    let distinct_ecosystems = verify_ecosystem_distinctness(&ecosystems);
    let audit_counts = check_registry(&registry);
    let catalog_ok = verify_facility_catalog()
        && verify_schedules_and_stages()
        && verify_pair_reasons()
        && verify_ecosystem_fixtures()
        && verify_mobile_routes()
        && verify_kits_and_waves()
        && verify_funding_allocations();
    let hand_ok = verify_hand_fixtures(&registry);
    stages.push(StageTiming {
        stage_id: 1,
        label: "audit_ecosystems_and_fixtures",
        duration_us: t1.elapsed().as_micros(),
    });

    // Placebo control: POL_1 scenario with zero-label override must equal POL_0 bit-for-bit
    let mut scratch = WorkerScratch::new();
    let (ctrl_row, _) = run_scenario(0, &registry, &ecosystems, &mut scratch, false, false);
    let (plac_row, _) = run_scenario(1, &registry, &ecosystems, &mut scratch, false, true);
    let placebo_diff = (ctrl_row.escalated_case_unit - plac_row.escalated_case_unit).abs()
        + (ctrl_row.transfer_delay_tick - plac_row.transfer_delay_tick).abs();

    let scenario_ids: Vec<usize> = if small_mode {
        small_grid()
    } else {
        (0..TOTAL_SCENARIOS).collect()
    };

    let t2 = Instant::now();
    let (rows, traces) = run_parallel(&scenario_ids, workers, &registry, &ecosystems, true);
    stages.push(StageTiming {
        stage_id: 2,
        label: "parallel_scenario_execution",
        duration_us: t2.elapsed().as_micros(),
    });

    let trace_ok = verify_reference_trace(&traces);

    for sid in stages.len()..NUM_STAGES {
        stages.push(StageTiming {
            stage_id: sid,
            label: "madang_stage_checkpoint",
            duration_us: 0,
        });
    }

    SimulationPipelineResult {
        registry,
        ecosystems,
        distinct_ecosystems,
        audit_counts,
        hand_ok,
        catalog_ok,
        trace_ok,
        placebo_diff,
        rows,
        traces,
        stages,
    }
}
