use day017b_mezzadria_rs::audit::{format_farm_csv_row, run_farm_parallel};
use day017b_mezzadria_rs::leaching::verify_leaching_fixture;
use day017b_mezzadria_rs::model::{run_farm_scenario, FarmRunOpts, FarmWorkerScratch};
use day017b_mezzadria_rs::nutrient::verify_nutrient_fixture;
use day017b_mezzadria_rs::pairs::{
    evaluate_all_pairs, AgriPairState, FlatDistrictGraph, PairBitmap, EXPECTED_PAIRS,
};
use day017b_mezzadria_rs::registry::{
    build_farm_registry, ENTITIES_PER_ECO, NUM_DISTRICTS, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES,
};
use day017b_mezzadria_rs::rng::{fnv1a_bytes, pair_hash_noise, Xoshiro256Pp, FNV1A_OFFSET_BASIS};
use day017b_mezzadria_rs::rotation::verify_rotation_fixture;
use day017b_mezzadria_rs::scenarios::{MezzadriaScenario, NUM_POLICIES};

#[test]
fn selftest_mezzadria_s14() {
    // 1. PRNG & FNV-1a determinism
    let mut ra = Xoshiro256Pp::from_seed(98765);
    let mut rb = Xoshiro256Pp::from_seed(98765);
    for _ in 0..64 {
        assert_eq!(ra.next_u64(), rb.next_u64());
    }
    assert_eq!(fnv1a_bytes(b""), FNV1A_OFFSET_BASIS);
    assert_eq!(fnv1a_bytes(b"hello"), 0xa430_d846_80aa_bd0b);

    // 2. Registry & 10-district topology
    let reg = build_farm_registry();
    assert_eq!(reg.entities.len(), NUM_ENTITIES);
    assert_eq!(reg.roles.len(), NUM_ROLES);
    assert_eq!(reg.ecosystems.len(), NUM_ECOSYSTEMS);
    assert_eq!(reg.districts.len(), NUM_DISTRICTS);
    assert!(*reg.role_usage_counts.iter().min().unwrap_or(&0) >= 3);

    let mut eco_counts = [0usize; NUM_ECOSYSTEMS];
    for e in &reg.entities {
        eco_counts[e.ecosystem_id] += 1;
    }
    assert!(eco_counts.iter().all(|&c| c == ENTITIES_PER_ECO));

    // 3. Hand-calculated fixtures
    assert!(verify_nutrient_fixture());
    assert!(verify_rotation_fixture());
    assert!(verify_leaching_fixture(&reg.districts));

    // 4. Independent 3 ledgers & finite bounds
    let graph = FlatDistrictGraph::from_districts(&reg.districts);
    let mut scratch = FarmWorkerScratch::new(&reg);
    let spec0 = MezzadriaScenario::from_id(0);
    let m0 = run_farm_scenario(
        spec0,
        &reg,
        &graph,
        &mut scratch,
        FarmRunOpts {
            placebo_zero_label: false,
            hole_pair: None,
            capture_trace: None,
        },
    );
    assert_eq!(m0.soil_ledger_residual, 0);
    assert_eq!(m0.amend_ledger_residual, 0);
    assert_eq!(m0.soc_ledger_residual, 0);
    assert_eq!(m0.observed_pairs, EXPECTED_PAIRS);
    assert_eq!(m0.missing_pairs, 0);
    assert_eq!(m0.self_pairs, 0);
    assert!(m0.peak_leachate_exposure_unit.is_finite());
    assert!(m0.nutrient_use_efficiency_ratio.is_finite());

    // 5. All-pairs hole negative control (missing_pairs == 1) & sensitivity
    let mut bitmap = PairBitmap::new();
    let dist = [0u8; NUM_ENTITIES];
    let mut sn = [0.8f64; NUM_ENTITIES];
    let soc = [1.0f64; NUM_ENTITIES];
    let lch = [0.2f64; NUM_ENTITIES];
    let hole_res = evaluate_all_pairs(
        11,
        &AgriPairState {
            entity_district: &dist,
            entity_soil_n_ratio: &sn,
            entity_soc_ratio: &soc,
            entity_leach_exp: &lch,
        },
        &graph,
        &mut bitmap,
        Some((15, 42)),
    );
    assert_eq!(hole_res.observed_pairs, EXPECTED_PAIRS - 1);
    assert_eq!(hole_res.missing_pairs, 1);
    assert_eq!(hole_res.self_pairs, 0);

    let full_a = evaluate_all_pairs(
        11,
        &AgriPairState {
            entity_district: &dist,
            entity_soil_n_ratio: &sn,
            entity_soc_ratio: &soc,
            entity_leach_exp: &lch,
        },
        &graph,
        &mut bitmap,
        None,
    );
    sn[15] = 1.45;
    let full_b = evaluate_all_pairs(
        11,
        &AgriPairState {
            entity_district: &dist,
            entity_soil_n_ratio: &sn,
            entity_soc_ratio: &soc,
            entity_leach_exp: &lch,
        },
        &graph,
        &mut bitmap,
        None,
    );
    assert_ne!(full_a.mean_pair_flux.to_bits(), full_b.mean_pair_flux.to_bits());
    assert_ne!(
        pair_hash_noise(15, 42, 11).to_bits(),
        pair_hash_noise(42, 15, 11).to_bits()
    );

    // 6. Worker parity 1 vs 4
    let ids: Vec<u32> = (0..18).map(|k| k * (NUM_POLICIES as u32)).collect();
    let (_m1, _t1, a1) = run_farm_parallel(&ids, &reg, 1, None);
    let (_m4, _t4, a4) = run_farm_parallel(&ids, &reg, 4, None);
    assert_eq!(a1.csv_fnv1a, a4.csv_fnv1a);
    assert_eq!(a1.loop_allocs, 0);
    assert_eq!(a1.pair_failures, 0);
    assert_eq!(a1.ledger_failures, 0);

    // 7. Placebo bit-identical to control on zero-label path
    let spec_pol4 = MezzadriaScenario::from_id(4);
    let ctrl = run_farm_scenario(
        spec0,
        &reg,
        &graph,
        &mut scratch,
        FarmRunOpts {
            placebo_zero_label: false,
            hole_pair: None,
            capture_trace: None,
        },
    );
    let plac = run_farm_scenario(
        spec_pol4,
        &reg,
        &graph,
        &mut scratch,
        FarmRunOpts {
            placebo_zero_label: true,
            hole_pair: None,
            capture_trace: None,
        },
    );
    let mut row_c = String::new();
    let mut row_p = String::new();
    format_farm_csv_row(&ctrl, &mut row_c);
    format_farm_csv_row(&plac, &mut row_p);
    let mc = row_c.splitn(8, ',').nth(7).unwrap();
    let mp = row_p.splitn(8, ',').nth(7).unwrap();
    assert_eq!(mc, mp);
}
