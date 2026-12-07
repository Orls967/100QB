use day019d_kairos_rs::audit::verify_ems_fixtures;
use day019d_kairos_rs::execute_kairos_parallel;
use day019d_kairos_rs::model::execute_kairos_scenario;
use day019d_kairos_rs::pairs::{evaluate_all_pairs, PairsWorkspace, TOTAL_DIRECTED_PAIRS};
use day019d_kairos_rs::registry::{KairosRegistry, ENTITY_COUNT, ROLE_COUNT};
use day019d_kairos_rs::rng::{fnv1a_bytes, KairosRng};
use day019d_kairos_rs::scenarios::KairosScenario;

#[test]
fn kairos_single_integration_selftest() {
    let mut r1 = KairosRng::from_seed(42);
    let mut r2 = KairosRng::from_seed(42);
    assert_eq!(r1.draw_u64(), r2.draw_u64());
    assert_eq!(fnv1a_bytes(b"kairos_s33"), fnv1a_bytes(b"kairos_s33"));

    let reg = KairosRegistry::construct();
    assert_eq!(reg.entities.len(), ENTITY_COUNT);
    assert_eq!(reg.roles.len(), ROLE_COUNT);
    assert!(reg.min_role_usage() >= 3);

    assert!(verify_ems_fixtures());

    let mut ws = PairsWorkspace::build(&reg);
    let ok_pa = evaluate_all_pairs(&mut ws, 0, 1.0, false);
    assert_eq!(ok_pa.expected_pairs, TOTAL_DIRECTED_PAIRS);
    assert_eq!(ok_pa.observed_pairs, TOTAL_DIRECTED_PAIRS);
    assert_eq!(ok_pa.missing_pairs, 0);
    assert_eq!(ok_pa.self_pairs, 0);

    let hole_pa = evaluate_all_pairs(&mut ws, 0, 1.0, true);
    assert_eq!(hole_pa.missing_pairs, 1);
    assert_eq!(hole_pa.self_pairs, 0);

    ws.cap[0] += 5.0;
    let sens_pa = evaluate_all_pairs(&mut ws, 0, 1.0, false);
    assert_ne!(ok_pa.pair_hash, sens_pa.pair_hash);

    let sc_ctrl = KairosScenario::decode(0);
    let sc_plac = KairosScenario::decode(8);
    let mut ws_p = PairsWorkspace::build(&reg);
    let res_ctrl = execute_kairos_scenario(&sc_ctrl, &mut ws_p, Some(777), false, false);
    let res_plac = execute_kairos_scenario(&sc_plac, &mut ws_p, Some(777), true, false);
    assert_eq!(res_ctrl.treated_patient_unit, res_plac.treated_patient_unit);
    assert_eq!(res_ctrl.er_crowding_unit.to_bits(), res_plac.er_crowding_unit.to_bits());
    assert!(res_ctrl.er_crowding_unit.is_finite());
    assert_eq!(res_ctrl.patient_ledger_residual, 0);
    assert_eq!(res_ctrl.call_ledger_residual, 0);
    assert_eq!(res_ctrl.ambulance_ledger_residual, 0);

    let ids: Vec<u32> = (0..18).collect();
    let w1 = execute_kairos_parallel(&reg, &ids, 1, false);
    let w4 = execute_kairos_parallel(&reg, &ids, 4, false);
    assert_eq!(w1.len(), w4.len());
    for (a, b) in w1.iter().zip(w4.iter()) {
        assert_eq!(a.scenario_id, b.scenario_id);
        assert_eq!(a.treated_patient_unit, b.treated_patient_unit);
        assert_eq!(a.er_crowding_unit.to_bits(), b.er_crowding_unit.to_bits());
    }
}
