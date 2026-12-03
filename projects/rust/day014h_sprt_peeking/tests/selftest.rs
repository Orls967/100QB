use day014h_sprt_peeking::jsonout::run_anchors;
use day014h_sprt_peeking::mc::eval_multi_strategy_cell;
use day014h_sprt_peeking::rng::Rng;

#[test]
fn selftest() {
    // 1. PRNG determinism
    let mut r1 = Rng::new(12345);
    let mut r2 = Rng::new(12345);
    for _ in 0..50 {
        assert_eq!(r1.next_u64(), r2.next_u64());
    }

    // 2. Anchors A1-A5 & Placebo symmetry
    let anc = run_anchors();
    assert!(
        anc.a1_max_oc_err <= 1e-12,
        "A1 OC err: {}",
        anc.a1_max_oc_err
    );
    assert!(
        anc.a1_max_asn_err <= 1e-12,
        "A1 ASN err: {}",
        anc.a1_max_asn_err
    );
    assert!(
        anc.a3_max_wald_eq_err <= 1e-12,
        "A3 eq err: {}",
        anc.a3_max_wald_eq_err
    );
    assert!(anc.a3_com_err <= 1e-12, "A3 COM err: {}", anc.a3_com_err);
    assert!(
        anc.a3_max_residual <= 1e-12,
        "A3 residual: {}",
        anc.a3_max_residual
    );
    assert!(
        anc.a4_max_brute_err <= 1e-12,
        "A4 brute err: {}",
        anc.a4_max_brute_err
    );
    assert!(
        anc.a4_max_lit_diff <= 0.03,
        "A4 lit diff: {}",
        anc.a4_max_lit_diff
    );
    assert!(
        anc.a5_max_brute_err <= 1e-12,
        "A5 brute err: {}",
        anc.a5_max_brute_err
    );
    assert!(
        anc.a5_max_alpha_excess <= 1e-12,
        "A5 excess: {}",
        anc.a5_max_alpha_excess
    );
    assert!(anc.placebo_err <= 1e-12, "Placebo err: {}", anc.placebo_err);

    // 3. Worker parity (1, 2, 4)
    let a_b = (0.95_f64 / 0.05).ln();
    let b_b = (0.05_f64 / 0.95).ln();
    let c1 = eval_multi_strategy_cell(99, 5, 0.3, 1000, 1, 20_261_203, 0.50, 0.60, a_b, b_b, 0.044);
    let c2 = eval_multi_strategy_cell(99, 5, 0.3, 1000, 2, 20_261_203, 0.50, 0.60, a_b, b_b, 0.044);
    let c4 = eval_multi_strategy_cell(99, 5, 0.3, 1000, 4, 20_261_203, 0.50, 0.60, a_b, b_b, 0.044);
    assert_eq!(c1.mc_stats.mean, c2.mc_stats.mean);
    assert_eq!(c1.mc_stats.mean, c4.mc_stats.mean);
}
