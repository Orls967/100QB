use day017a_polder_rs::audit::{format_csv_row, run_scenarios_parallel};
use day017a_polder_rs::land_change::verify_land_change_fixture;
use day017a_polder_rs::model::{run_single_scenario, RunOpts, WorkerScratch};
use day017a_polder_rs::pairs::{
    evaluate_all_pairs, FlatTopology, PairBitmap, PairEntityState, EXPECTED_PAIRS,
};
use day017a_polder_rs::registry::{
    build_registry, ENTITIES_PER_ECO, NUM_CLUSTERS, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES,
};
use day017a_polder_rs::rng::{fnv1a_bytes, pair_hash_noise, Xoshiro256Pp, FNV1A_OFFSET_BASIS};
use day017a_polder_rs::scenarios::{ScenarioSpec, NUM_POLICIES};
use day017a_polder_rs::sediment::verify_sediment_fixture;
use day017a_polder_rs::surge::verify_surge_fixture;

#[test]
fn selftest_polder_s13() {
    // 1. PRNG & FNV-1a determinism
    let mut rng_a = Xoshiro256Pp::from_seed(12345);
    let mut rng_b = Xoshiro256Pp::from_seed(12345);
    for _ in 0..64 {
        assert_eq!(rng_a.next_u64(), rng_b.next_u64());
    }
    assert_eq!(fnv1a_bytes(b""), FNV1A_OFFSET_BASIS);
    assert_eq!(fnv1a_bytes(b"hello"), 0xa430_d846_80aa_bd0b);

    // 2. Registry & topology
    let reg = build_registry();
    assert_eq!(reg.entities.len(), NUM_ENTITIES);
    assert_eq!(reg.roles.len(), NUM_ROLES);
    assert_eq!(reg.ecosystems.len(), NUM_ECOSYSTEMS);
    assert_eq!(reg.clusters.len(), NUM_CLUSTERS);
    assert!(*reg.role_usage_counts.iter().min().unwrap_or(&0) >= 3);

    let mut eco_counts = [0usize; NUM_ECOSYSTEMS];
    for e in &reg.entities {
        eco_counts[e.ecosystem_id] += 1;
    }
    assert!(eco_counts.iter().all(|&c| c == ENTITIES_PER_ECO));

    // 3. Hand-calculated fixtures
    assert!(verify_sediment_fixture());
    assert!(verify_surge_fixture(&reg.clusters));
    assert!(verify_land_change_fixture());

    // 4. Independent ledgers & finite bounds
    let topo = FlatTopology::from_clusters(&reg.clusters);
    let mut scratch = WorkerScratch::new(&reg);
    let spec0 = ScenarioSpec::from_id(0);
    let m0 = run_single_scenario(
        spec0,
        &reg,
        &topo,
        &mut scratch,
        RunOpts {
            placebo_zero_label: false,
            hole_pair: None,
            capture_trace: None,
        },
    );
    assert_eq!(m0.mobile_ledger_residual, 0);
    assert_eq!(m0.bed_ledger_residual, 0);
    assert_eq!(m0.cover_ledger_residual, 0);
    assert_eq!(m0.observed_pairs, EXPECTED_PAIRS);
    assert_eq!(m0.missing_pairs, 0);
    assert_eq!(m0.self_pairs, 0);
    assert!(m0.peak_surge_exposure_unit.is_finite());
    assert!(m0.surge_attenuation_ratio.is_finite());

    // 5. All-pairs hole negative control (missing_pairs == 1) and attribute sensitivity
    let mut bitmap = PairBitmap::new();
    let cl = [0u8; NUM_ENTITIES];
    let mut cov = [0.5f64; NUM_ENTITIES];
    let sur = [0.3f64; NUM_ENTITIES];
    let bed = [1.0f64; NUM_ENTITIES];
    let state_a = PairEntityState {
        entity_cluster: &cl,
        entity_cover_frac: &cov,
        entity_surge: &sur,
        entity_bed_ratio: &bed,
    };
    let hole_res = evaluate_all_pairs(7, &state_a, &topo, &mut bitmap, Some((10, 25)));
    assert_eq!(hole_res.observed_pairs, EXPECTED_PAIRS - 1);
    assert_eq!(hole_res.missing_pairs, 1);
    assert_eq!(hole_res.self_pairs, 0);

    let full_res_a = evaluate_all_pairs(7, &state_a, &topo, &mut bitmap, None);
    cov[10] = 0.95;
    let state_b = PairEntityState {
        entity_cluster: &cl,
        entity_cover_frac: &cov,
        entity_surge: &sur,
        entity_bed_ratio: &bed,
    };
    let full_res_b = evaluate_all_pairs(7, &state_b, &topo, &mut bitmap, None);
    assert_ne!(full_res_a.mean_pair_flux.to_bits(), full_res_b.mean_pair_flux.to_bits());
    assert_ne!(
        pair_hash_noise(10, 25, 7).to_bits(),
        pair_hash_noise(25, 10, 7).to_bits()
    );

    // 6. Worker parity 1 vs 4
    let small_ids: Vec<u32> = (0..18).map(|k| k * (NUM_POLICIES as u32)).collect();
    let (_m1, _t1, a1) = run_scenarios_parallel(&small_ids, &reg, 1, None);
    let (_m4, _t4, a4) = run_scenarios_parallel(&small_ids, &reg, 4, None);
    assert_eq!(a1.csv_fnv1a, a4.csv_fnv1a);
    assert_eq!(a1.loop_allocs, 0);
    assert_eq!(a1.pair_failures, 0);
    assert_eq!(a1.ledger_failures, 0);

    // 7. Placebo bit-identical to control on zero-label path
    let spec_pol3 = ScenarioSpec::from_id(3); // policy_id = 3, same CRN seed as id 0
    let ctrl = run_single_scenario(
        spec0,
        &reg,
        &topo,
        &mut scratch,
        RunOpts {
            placebo_zero_label: false,
            hole_pair: None,
            capture_trace: None,
        },
    );
    let plac = run_single_scenario(
        spec_pol3,
        &reg,
        &topo,
        &mut scratch,
        RunOpts {
            placebo_zero_label: true,
            hole_pair: None,
            capture_trace: None,
        },
    );
    let mut row_ctrl = String::new();
    let mut row_plac = String::new();
    format_csv_row(&ctrl, &mut row_ctrl);
    format_csv_row(&plac, &mut row_plac);
    // Metrics after the metadata columns (first 7 columns) must be bit-identical
    let ctrl_metrics = row_ctrl.splitn(8, ',').nth(7).unwrap();
    let plac_metrics = row_plac.splitn(8, ',').nth(7).unwrap();
    assert_eq!(ctrl_metrics, plac_metrics);
}
