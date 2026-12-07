use day019c_hanami_rs::audit::verify_hand_fixtures;
use day019c_hanami_rs::model::run_scenario_core;
use day019c_hanami_rs::pairs::{evaluate_all_pairs, PairScratch, EXPECTED_PAIRS};
use day019c_hanami_rs::registry::{Registry, NUM_ENTITIES, NUM_ROLES};
use day019c_hanami_rs::rng::{fnv1a_64, Xoshiro256Pp};
use day019c_hanami_rs::run_scenarios_parallel;
use day019c_hanami_rs::scenarios::ScenarioParams;

#[test]
fn hanami_single_integration_selftest() {
    let mut r1 = Xoshiro256Pp::from_seed(42);
    let mut r2 = Xoshiro256Pp::from_seed(42);
    assert_eq!(r1.next_u64(), r2.next_u64());
    assert_eq!(fnv1a_64(b"hanami_s32"), fnv1a_64(b"hanami_s32"));

    let reg = Registry::build();
    assert_eq!(reg.entities.len(), NUM_ENTITIES);
    assert_eq!(reg.roles.len(), NUM_ROLES);
    assert!(reg.min_role_coverage() >= 3);

    assert!(verify_hand_fixtures());

    let mut scratch = PairScratch::from_registry(&reg);
    let ok_pairs = evaluate_all_pairs(&mut scratch, 0, 1.0, false);
    assert_eq!(ok_pairs.expected_pairs, EXPECTED_PAIRS);
    assert_eq!(ok_pairs.observed_pairs, EXPECTED_PAIRS);
    assert_eq!(ok_pairs.missing_pairs, 0);
    assert_eq!(ok_pairs.self_pairs, 0);

    let hole_pairs = evaluate_all_pairs(&mut scratch, 0, 1.0, true);
    assert_eq!(hole_pairs.missing_pairs, 1);
    assert_eq!(hole_pairs.self_pairs, 0);

    scratch.cap[0] += 5.0;
    let sens_pairs = evaluate_all_pairs(&mut scratch, 0, 1.0, false);
    assert_ne!(ok_pairs.pair_hash, sens_pairs.pair_hash);

    let p_ctrl = ScenarioParams::from_id(0);
    let p_plac = ScenarioParams::from_id(8);
    let mut s_ctrl = PairScratch::from_registry(&reg);
    let res_ctrl = run_scenario_core(&p_ctrl, &mut s_ctrl, Some(777), false, false);
    let res_plac = run_scenario_core(&p_plac, &mut s_ctrl, Some(777), true, false);
    assert_eq!(res_ctrl.admitted_visitor_unit, res_plac.admitted_visitor_unit);
    assert_eq!(res_ctrl.peak_crowd_unit.to_bits(), res_plac.peak_crowd_unit.to_bits());
    assert!(res_ctrl.peak_crowd_unit.is_finite());
    assert_eq!(res_ctrl.visitor_ledger_residual, 0);
    assert_eq!(res_ctrl.quota_ledger_residual, 0);
    assert_eq!(res_ctrl.habitat_ledger_residual, 0);

    let ids: Vec<u32> = (0..18).collect();
    let w1 = run_scenarios_parallel(&reg, &ids, 1, false);
    let w4 = run_scenarios_parallel(&reg, &ids, 4, false);
    assert_eq!(w1.len(), w4.len());
    for (a, b) in w1.iter().zip(w4.iter()) {
        assert_eq!(a.scenario_id, b.scenario_id);
        assert_eq!(a.admitted_visitor_unit, b.admitted_visitor_unit);
        assert_eq!(a.peak_crowd_unit.to_bits(), b.peak_crowd_unit.to_bits());
    }
}
