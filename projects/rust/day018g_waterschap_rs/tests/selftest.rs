use day018g_waterschap_rs::audit::{check_registry, verify_hand_fixtures, verify_reference_trace};
use day018g_waterschap_rs::catalogs::verify_all_catalogs;
use day018g_waterschap_rs::ecosystems::{
    evaluate_ecosystem_benchmarks, verify_ecosystem_distinctness,
};
use day018g_waterschap_rs::model::{run_parallel, run_scenario};
use day018g_waterschap_rs::output::hash_scenarios_csv;
use day018g_waterschap_rs::pairs::{evaluate_all_pairs, WorkerScratch};
use day018g_waterschap_rs::registry::{
    Registry, DIRECTED_PAIRS, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES,
};
use day018g_waterschap_rs::rng::{Fnv1a, Xoshiro256Pp};
use day018g_waterschap_rs::scenarios::small_grid;

#[test]
fn selftest_waterschap_all() {
    // 1. PRNG & FNV-1a determinism
    let mut r1 = Xoshiro256Pp::from_seed(42);
    let mut r2 = Xoshiro256Pp::from_seed(42);
    for _ in 0..16 {
        assert_eq!(r1.next_u64(), r2.next_u64());
    }
    let mut h = Fnv1a::new();
    h.update_bytes(b"waterschap");
    assert_ne!(h.finish(), 0);

    // 2. Registry & 34 catalogs
    let reg = Registry::build();
    let (unused, min_role) = check_registry(&reg);
    assert_eq!(unused, 0);
    assert!(min_role >= 3);
    assert_eq!(reg.entities.len(), NUM_ENTITIES);
    assert_eq!(reg.roles.len(), NUM_ROLES);
    assert!(verify_all_catalogs());

    // 3. Hand fixtures, hole negative control (missing_pairs=1), & sensitivity
    assert!(verify_hand_fixtures(&reg));
    let mut scratch = WorkerScratch::new();
    let hole = evaluate_all_pairs(&reg.entities, &reg, 0, &mut scratch, Some((5, 9)));
    assert_eq!(hole.observed_pairs, DIRECTED_PAIRS - 1);
    assert_eq!(hole.missing_pairs, 1);
    assert_eq!(hole.self_pairs, 0);

    // 4. Ecosystem distinctness (30/30)
    let eco_profiles = evaluate_ecosystem_benchmarks();
    assert_eq!(eco_profiles.len(), NUM_ECOSYSTEMS);
    assert_eq!(verify_ecosystem_distinctness(&eco_profiles), NUM_ECOSYSTEMS);

    // 5. Ledgers, finite bounds, reference trace, & placebo zero-label bitwise identity
    let (ctrl_row, ctrl_trace) = run_scenario(0, &reg, &eco_profiles, &mut scratch, true, false);
    let (plac_row, _) = run_scenario(0, &reg, &eco_profiles, &mut scratch, false, true);
    assert_eq!(ctrl_row.sed_residual, 0);
    assert_eq!(ctrl_row.fund_residual, 0);
    assert_eq!(ctrl_row.spoil_residual, 0);
    assert_eq!(ctrl_row.observed_pairs, DIRECTED_PAIRS);
    assert_eq!(ctrl_row.missing_pairs, 0);
    assert_eq!(ctrl_row.self_pairs, 0);
    assert!(verify_reference_trace(&ctrl_trace));
    assert_eq!(
        ctrl_row.flood_stage_exceedance_tick.to_bits(),
        plac_row.flood_stage_exceedance_tick.to_bits()
    );
    assert_eq!(
        ctrl_row.channel_depth_deficit_unit.to_bits(),
        plac_row.channel_depth_deficit_unit.to_bits()
    );
    assert_eq!(
        ctrl_row.disposed_spoil_unit.to_bits(),
        plac_row.disposed_spoil_unit.to_bits()
    );

    // 6. Worker parity 1 vs 4 on small grid
    let ids = small_grid();
    let (r_w1, _) = run_parallel(&ids, 1, &reg, &eco_profiles, false);
    let (r_w4, _) = run_parallel(&ids, 4, &reg, &eco_profiles, false);
    assert_eq!(hash_scenarios_csv(&r_w1), hash_scenarios_csv(&r_w4));
}
