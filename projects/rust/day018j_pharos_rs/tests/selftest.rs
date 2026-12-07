use day018j_pharos_rs::output::hash_scenarios_csv;
use day018j_pharos_rs::registry::{DIRECTED_PAIRS, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES, NUM_STAGES, NUM_TIME_STEPS};
use day018j_pharos_rs::stages::execute_pharos_pipeline;
use day018j_pharos_rs::stats::{compute_policy_crn, count_constant_columns, evaluate_hypotheses};

#[test]
fn pharos_federation_selftest() {
    let r1 = execute_pharos_pipeline(true, 1);
    let r4 = execute_pharos_pipeline(true, 4);

    assert_eq!(r1.registry.entities.len(), NUM_ENTITIES);
    assert_eq!(NUM_ENTITIES, 1020);
    assert_eq!(NUM_ROLES, 330);
    assert_eq!(NUM_ECOSYSTEMS, 30);
    assert_eq!(DIRECTED_PAIRS, 1_039_380);
    assert_eq!(NUM_TIME_STEPS, 630);
    assert_eq!(NUM_STAGES, 165);

    assert_eq!(r1.audit_counts.0, 0);
    assert!(r1.audit_counts.1 >= 3);
    assert!(r1.catalog_ok);
    assert!(r1.hand_ok);
    assert!(r1.trace_ok);
    assert_eq!(r1.distinct_ecosystems, NUM_ECOSYSTEMS);
    assert!(r1.placebo_diff < 1e-12);

    for row in &r1.rows {
        assert_eq!(row.obs_residual, 0);
        assert_eq!(row.sensor_residual, 0);
        assert_eq!(row.bw_residual, 0);
        assert_eq!(row.observed_pairs, DIRECTED_PAIRS);
        assert_eq!(row.missing_pairs, 0);
        assert_eq!(row.self_pairs, 0);
    }

    let h1 = hash_scenarios_csv(&r1.rows);
    let h4 = hash_scenarios_csv(&r4.rows);
    assert_eq!(h1, h4, "determinism mismatch across worker counts");

    let const_cols = count_constant_columns(&r1.rows);
    assert_eq!(const_cols, 0, "found constant outcome column");

    let policies = compute_policy_crn(&r1.rows);
    assert_eq!(policies.len(), 9);
    let (hyps, _inter, vac_flags) = evaluate_hypotheses(&r1.rows);
    assert_eq!(hyps.len(), 3);
    assert!(vac_flags.is_empty(), "vacuous flags: {:?}", vac_flags);
}
