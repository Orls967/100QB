use day018c_meitheal_rs::audit::{check_registry, verify_reference_trace};
use day018c_meitheal_rs::ecosystems::{
    build_eco_interaction_matrix, compute_cascade_risk_index, compute_supply_readiness,
    evaluate_ecosystem_benchmarks, verify_all_catalogs, verify_all_ecosystem_fixtures,
    verify_drug_class_weights, verify_eco_graph_routes, verify_ecosystem_distinctness,
    verify_supply_cluster_coverage,
};
use day018c_meitheal_rs::expiry::age_and_expire_stock;
use day018c_meitheal_rs::model::{run_parallel, run_scenario, TraceEntry};
use day018c_meitheal_rs::ordering::{
    place_replenishment_orders, OrderLedger, OrderStepCtx, PendingOrder,
};
use day018c_meitheal_rs::output::format_scenario_row;
use day018c_meitheal_rs::pairs::{evaluate_all_pairs, WorkerScratch};
use day018c_meitheal_rs::registry::{Registry, DIRECTED_PAIRS, NUM_SUPPLY_CLUSTERS};
use day018c_meitheal_rs::rng::{hash_bytes, Fnv1a, Xoshiro256Pp};
use day018c_meitheal_rs::scenarios::{decode_scenario, small_grid};
use day018c_meitheal_rs::stock::{
    CapacityLevel, DisruptionProfile, EcoMedState, OperationRule, PolicyId, SupplyReliability,
};
use day018c_meitheal_rs::supply::propagate_supplier_disruption;

#[test]
fn selftest_meitheal() {
    // 1. PRNG & FNV-1a determinism
    let mut g1 = Xoshiro256Pp::new(11223344);
    let mut g2 = Xoshiro256Pp::new(11223344);
    for _ in 0..64 {
        assert_eq!(g1.next_u64(), g2.next_u64());
    }
    assert_ne!(hash_bytes(b"meitheal"), 0);

    // 2. Registry & 30-ecosystem distinctness & fixtures
    let reg = Registry::build();
    let reg_aud = check_registry(&reg);
    assert!(reg_aud.ok);
    assert_eq!(reg_aud.entities, 1020);
    assert_eq!(reg_aud.roles, 330);
    assert_eq!(reg_aud.ecosystems, 30);
    assert!(reg_aud.min_role_usage >= 3);

    let benches = evaluate_ecosystem_benchmarks(&reg);
    assert_eq!(verify_ecosystem_distinctness(&benches).unwrap(), 30);
    assert_eq!(verify_all_ecosystem_fixtures(&reg).unwrap(), 30);
    assert!(verify_all_catalogs().is_ok());
    assert!(verify_supply_cluster_coverage(&reg).is_ok());
    assert!(verify_eco_graph_routes(&reg).is_ok());
    assert!(verify_drug_class_weights().is_ok());
    assert!(compute_cascade_risk_index(&reg, DisruptionProfile::D1SupplierOutage) > 0.0);
    assert_eq!(build_eco_interaction_matrix(&reg).len(), 900);
    let _ = compute_supply_readiness(&reg, CapacityLevel::Baseline, DisruptionProfile::D0Nominal);

    // 3. Hand-calculated fixtures: reorder, supplier disruption cascade, expiry, order ledger
    let mut st = EcoMedState {
        eco_id: 0,
        cluster_id: 0,
        capacity: 30,
        batches: [10, 10, 10],
        shelf_life_scale: 12.0,
        init_stock: 30,
        ..EcoMedState::default()
    };
    let exp = age_and_expire_stock(0, &mut st, DisruptionProfile::D0Nominal, PolicyId::Pol0Control);
    assert!(exp > 0);
    assert_eq!(st.stock_ledger_residual(), 0);

    let mut halted = [false; NUM_SUPPLY_CLUSTERS];
    let mut g_sup = Xoshiro256Pp::new(99);
    let q = propagate_supplier_disruption(
        &mut g_sup,
        190,
        SupplyReliability::Reliable,
        DisruptionProfile::D1SupplierOutage,
        &mut halted,
    );
    assert!(halted[0] && halted[4] && !halted[5]);
    assert!((q - 1.0).abs() < 1e-12);

    let mut states: Vec<EcoMedState> = (0..30)
        .map(|e| EcoMedState::new(&mut g_sup, e, e % 10, 30, 24.0, CapacityLevel::Baseline, PolicyId::Pol0Control))
        .collect();
    let mut pending = [PendingOrder::default(); 32];
    let mut ord_ledger = OrderLedger::default();
    let ctx = OrderStepCtx {
        tick: 0,
        total_ticks: 630,
        cap_lvl: CapacityLevel::Baseline,
        rule: OperationRule::FillRateFirst,
        disruption: DisruptionProfile::D0Nominal,
        pol: PolicyId::Pol0Control,
        supplier_halted: &[false; 10],
        quota_scale: 1.0,
    };
    place_replenishment_orders(&mut g_sup, &reg, &mut states, &mut pending, &mut ord_ledger, &ctx);
    assert!(ord_ledger.placed_orders > 0);
    assert_eq!(ord_ledger.residual(), 0);

    // 4. All-pairs bitmap + intentional hole + sensitivity
    let mut ws = WorkerScratch::new(&reg);
    let ps_full = evaluate_all_pairs(&reg, &mut ws, 0, None);
    assert_eq!(ps_full.observed_pairs, DIRECTED_PAIRS);
    assert_eq!(ps_full.missing_pairs, 0);
    assert_eq!(ps_full.self_pairs, 0);

    let ps_hole = evaluate_all_pairs(&reg, &mut ws, 0, Some((10, 25)));
    assert_eq!(ps_hole.missing_pairs, 1);
    assert_eq!(ps_hole.observed_pairs, DIRECTED_PAIRS - 1);

    let mut ws_p = WorkerScratch::new(&reg);
    ws_p.supplier_dep[8] += 1.5;
    let ps_p = evaluate_all_pairs(&reg, &mut ws_p, 0, None);
    assert_ne!(ps_p.score_sum, ps_full.score_sum);

    // 5. Worker parity 1 vs 4 on small_grid
    let small = small_grid();
    let r1 = run_parallel(&reg, &small, 1, false);
    let r4 = run_parallel(&reg, &small, 4, false);
    let mut h1 = Fnv1a::new();
    let mut h4 = Fnv1a::new();
    for (a, b) in r1.iter().zip(r4.iter()) {
        h1.write_str(&format_scenario_row(a));
        h4.write_str(&format_scenario_row(b));
    }
    assert_eq!(h1.hex(), h4.hex());

    // 6. Placebo zero-label bitwise identity
    let sc0 = decode_scenario(0);
    let ctrl = run_scenario(&reg, &mut ws, &sc0, false, None);
    let plac = run_scenario(&reg, &mut ws, &sc0, true, None);
    assert_eq!(format_scenario_row(&ctrl), format_scenario_row(&plac));

    // 7. Reference trace validation
    let mut tr: Vec<TraceEntry> = Vec::new();
    let _ = run_scenario(&reg, &mut ws, &sc0, false, Some(&mut tr));
    let scs: Vec<&str> = tr.iter().map(|t| t.scenario_code.as_str()).collect();
    let tks: Vec<usize> = tr.iter().map(|t| t.tick).collect();
    let evs: Vec<&str> = tr.iter().map(|t| t.event.as_str()).collect();
    assert!(verify_reference_trace(&scs, &tks, &evs).is_ok());
}
