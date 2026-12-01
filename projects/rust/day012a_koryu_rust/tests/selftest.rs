use day012a_koryu_rust::model::{
    run_ecosystem_control_benchmarks, verify_96_ecosystem_fixtures,
    verify_model_fixtures_and_negatives,
};
use day012a_koryu_rust::pairs::{build_pairs_table, test_holed_pair_table_negative_control};
use day012a_koryu_rust::registry::{
    audit_registry, build_entities_1088, build_role_compat_matrix, build_roles_352,
    EXPECTED_DIRECTED_PAIRS, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES, TOTAL_SCENARIOS,
};
use day012a_koryu_rust::rng::{derive_scenario_seed, splitmix64_next, Xoshiro256};
use day012a_koryu_rust::scenarios::hash_worker_run;

#[test]
fn selftest() {
    // 1. PRNG determinism & independence
    let mut sm1 = 123456789u64;
    let mut sm2 = 123456789u64;
    assert_eq!(splitmix64_next(&mut sm1), splitmix64_next(&mut sm2));
    assert_ne!(
        derive_scenario_seed(0x4B4F_5259_5530_3132, 0),
        derive_scenario_seed(0x4B4F_5259_5530_3132, 1)
    );
    let mut x1 = Xoshiro256::new(777);
    let mut x2 = Xoshiro256::new(777);
    for _ in 0..32 {
        assert_eq!(x1.next_u64(), x2.next_u64());
    }

    // 2. Registry & role coverage (352 roles >= 3x, 1088 entities, 32 ecosystems)
    let roles = build_roles_352();
    let compat = build_role_compat_matrix(&roles);
    let entities = build_entities_1088(&roles);
    let reg = audit_registry(&roles, &entities);
    assert!(reg.ok, "Registry audit failed: {:?}", reg);
    assert_eq!(reg.total_entities, NUM_ENTITIES);
    assert_eq!(reg.total_roles, NUM_ROLES);
    assert_eq!(reg.total_ecosystems, NUM_ECOSYSTEMS);
    assert_eq!(EXPECTED_DIRECTED_PAIRS, 1_182_656);
    assert_eq!(TOTAL_SCENARIOS, 101_250);

    // 3. Hand-calculated model fixtures, ledger conservation, negative controls, & 96 eco fixtures
    assert!(
        verify_model_fixtures_and_negatives(),
        "Model fixtures/negatives failed"
    );
    assert!(
        verify_96_ecosystem_fixtures(),
        "96 ecosystem fixtures failed"
    );

    let (_eco_b, distinct_eco) = run_ecosystem_control_benchmarks();
    assert!(
        distinct_eco >= 24,
        "Distinct ecosystems {} < 24",
        distinct_eco
    );

    // 4. All-pairs table & negative hole-detection control (missing_pairs == 1)
    let table = build_pairs_table(&entities, &compat);
    assert_eq!(table.entries.len(), EXPECTED_DIRECTED_PAIRS);
    assert!(
        test_holed_pair_table_negative_control(&table),
        "Holed pair table negative control failed to detect missing_pairs == 1"
    );

    // 5. Two-run & worker-parity determinism hash check
    let h_w1 = hash_worker_run(&table, 1, true);
    let h_w2 = hash_worker_run(&table, 2, true);
    let h_w4 = hash_worker_run(&table, 4, true);
    let h_w8 = hash_worker_run(&table, 8, true);
    assert_eq!(h_w1, h_w2, "Worker 1 vs 2 hash mismatch");
    assert_eq!(h_w2, h_w4, "Worker 2 vs 4 hash mismatch");
    assert_eq!(h_w4, h_w8, "Worker 4 vs 8 hash mismatch");

    let h_run2 = hash_worker_run(&table, 4, true);
    assert_eq!(h_w4, h_run2, "Two-run determinism hash mismatch");
}
