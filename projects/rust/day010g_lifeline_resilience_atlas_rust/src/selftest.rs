//! Self-test suite and unit tests verifying all a priori invariants for day010g.

use crate::cascade::eval_services;
use crate::city::{CityLifeline, CompKind};
use crate::config::{DEP_CONFIGS, EQUAL_BUDGET_CAP, N_FACILITIES, N_ROAD_NODES, QUAKES, RETROFITS, SOILS};
use crate::hazard::{fragility_prob, sample_damage, shaking_intensity};
use crate::stats::jain_equity;

pub struct SelftestOutcome {
    pub hazard_err: f64,
    pub frag_mono_ok: bool,
    pub zero_quake_fails: usize,
    pub graph_fixture_ok: bool,
    pub dep_power_off_ok: bool,
    pub road_cut_mono_ok: bool,
    pub budget_parity_ok: bool,
    pub equity_ok: bool,
}

pub fn run_selftest() -> Result<SelftestOutcome, String> {
    let city = CityLifeline::build();
    if city.nodes.len() < 48 || city.edges.len() < 80 {
        return Err(format!("graph too small: nodes={} edges={}", city.nodes.len(), city.edges.len()));
    }

    // 1. Hand-calculated shaking intensity fixture at epicenter (1200, 1200) for Q1, G0
    let i_epi = shaking_intensity(1200.0, 1200.0, &QUAKES[1], &SOILS[0]);
    let exp_epi = QUAKES[1].i0 * SOILS[0].amp_base;
    let hazard_err = (i_epi - exp_epi).abs();
    if hazard_err > 1e-9 || i_epi.is_nan() {
        return Err(format!("hazard fixture err={hazard_err}"));
    }

    // 2. Fragility in [0,1] and strictly monotonic in intensity
    let p_low = fragility_prob(0.25, CompKind::RoadBridge, &RETROFITS[0]);
    let p_mid = fragility_prob(0.50, CompKind::RoadBridge, &RETROFITS[0]);
    let p_hi = fragility_prob(0.85, CompKind::RoadBridge, &RETROFITS[0]);
    let frag_mono_ok = (0.0..=1.0).contains(&p_low) && p_low < p_mid && p_mid < p_hi && p_hi <= 1.0;
    if !frag_mono_ok {
        return Err(format!("fragility mono failed: {p_low} {p_mid} {p_hi}"));
    }

    // 3. Zero-shaking control produces 0 failures
    let mut q_zero = QUAKES[0];
    q_zero.i0 = 0.0;
    let dmg_zero = sample_damage(&city, &q_zero, &SOILS[0], &RETROFITS[0], 12345);
    let zero_quake_fails = dmg_zero.node_failed.iter().filter(|&&f| f).count() + dmg_zero.edge_failed.iter().filter(|&&f| f).count();
    if zero_quake_fails != 0 {
        return Err(format!("zero quake produced {zero_quake_fails} failures"));
    }

    // 4. Intact graph must activate all 12 facilities; 5. Power-off deactivates facilities under D0
    let intact_n = vec![false; city.nodes.len()];
    let intact_e = vec![false; city.edges.len()];
    let svc_full = eval_services(&city, &intact_n, &intact_e, &DEP_CONFIGS[0]);
    let graph_fixture_ok = svc_full.active_fac_count == N_FACILITIES && (svc_full.road_access_pct - 100.0).abs() < 1e-9;

    let mut no_power_n = intact_n.clone();
    no_power_n[N_ROAD_NODES] = true; // PN00 down
    no_power_n[N_ROAD_NODES + 10] = true; // PN10 down
    let svc_nopow = eval_services(&city, &no_power_n, &intact_e, &DEP_CONFIGS[0]);
    let dep_power_off_ok = svc_nopow.active_fac_count == 0 && svc_nopow.power_avail_pct == 0.0;
    if !graph_fixture_ok || !dep_power_off_ok {
        return Err(format!(
            "service fixture failed: full={} nopow={}",
            svc_full.active_fac_count, svc_nopow.active_fac_count
        ));
    }

    // 6. Cutting road edges never increases road reachability
    let mut cut_e = intact_e.clone();
    for eid in 0..8 {
        cut_e[eid] = true;
    }
    let svc_cut = eval_services(&city, &intact_n, &cut_e, &DEP_CONFIGS[0]);
    let road_cut_mono_ok = svc_cut.road_access_pct <= svc_full.road_access_pct;
    if !road_cut_mono_ok {
        return Err("road cut increased reachability".to_string());
    }

    // 7. Equal-budget parity across R1..R4 & equity bounds
    let budget_parity_ok = RETROFITS[1..].iter().all(|r| (r.cost_units - EQUAL_BUDGET_CAP).abs() < 1e-9);
    let j_bal = jain_equity(&[10.0, 10.0, 10.0, 10.0]);
    let j_skew = jain_equity(&[40.0, 5.0, 5.0, 5.0]);
    let equity_ok = (j_bal - 1.0).abs() < 1e-9 && j_skew < j_bal;
    if !budget_parity_ok || !equity_ok {
        return Err("budget or equity check failed".to_string());
    }

    println!("[selftest] Starting LifelineResilienceAtlas (Kota Wanasagara) self-test suite...");
    println!("  [OK] 1. Graph (60 nodes, 84 edges) & epicenter intensity err={hazard_err:.2e}");
    println!("  [OK] 2. Fragility monotonic ({p_low:.4} < {p_mid:.4} < {p_hi:.4}) & zero-quake fails={zero_quake_fails}");
    println!(
        "  [OK] 3. Intact facilities={}/12, power-outage active={}/12, road-cut mono={road_cut_mono_ok}",
        svc_full.active_fac_count, svc_nopow.active_fac_count
    );
    println!("  [OK] 4. Equal-budget parity ({EQUAL_BUDGET_CAP:.1} units) & Jain equity ({j_bal:.3} > {j_skew:.3})");
    println!("[selftest] Finished with 0 failure(s).");

    Ok(SelftestOutcome {
        hazard_err,
        frag_mono_ok,
        zero_quake_fails,
        graph_fixture_ok,
        dep_power_off_ok,
        road_cut_mono_ok,
        budget_parity_ok,
        equity_ok,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::config::{CREW_POLICIES, RESPONSE_CAPS};
    use crate::recovery::simulate_recovery;
    use crate::rng::{fnv1a_bytes, FNV_OFFSET};
    use crate::scenario::{build_factorial_jobs, run_factorial};

    #[test]
    fn test_selftest() {
        run_selftest().expect("selftest must pass");
    }

    #[test]
    fn test_recovery_monotonicity_and_crn() {
        let city = CityLifeline::build();
        let d0 = sample_damage(&city, &QUAKES[6], &SOILS[2], &RETROFITS[0], 999);
        let d4 = sample_damage(&city, &QUAKES[6], &SOILS[2], &RETROFITS[4], 999);
        let r0 = simulate_recovery(&city, &d0, &DEP_CONFIGS[0], 2, &RESPONSE_CAPS[3], false);
        let r4 = simulate_recovery(&city, &d4, &DEP_CONFIGS[0], 2, &RESPONSE_CAPS[3], false);
        assert_eq!(r0.monotonicity_viol, 0);
        assert_eq!(r4.monotonicity_viol, 0);
        assert!(r4.weighted_loss_hr <= r0.weighted_loss_hr + 1e-6);
        let _ = CREW_POLICIES;
    }

    #[test]
    fn test_worker_parity_small() {
        let city = CityLifeline::build();
        let jobs = build_factorial_jobs(true);
        let h_for = |w: usize| -> u64 {
            let recs = run_factorial(&city, &jobs, w);
            let mut h = FNV_OFFSET;
            for r in recs {
                let s = format!("{}:{:.4}:{:.2}:{:.4}", r.sc_num, r.weighted_loss_hr, r.t90_hr, r.disparity_hr);
                h = fnv1a_bytes(s.as_bytes(), h);
            }
            h
        };
        let h1 = h_for(1);
        assert_eq!(h1, h_for(2));
        assert_eq!(h1, h_for(4));
    }

    #[test]
    fn test_audit_layers_and_ranking() {
        let city = CityLifeline::build();
        let dmg = sample_damage(&city, &QUAKES[6], &SOILS[2], &RETROFITS[0], 111);
        let aud = crate::audit::audit_layers(&city, &dmg);
        assert_eq!(aud.len(), 4);
        let tot: usize = aud.iter().map(|a| a.total_components).sum();
        // 60 nodes + 72 layer edges (excluding 12 facility feeder edges) = 132
        assert_eq!(tot, 132);
        let jobs = build_factorial_jobs(true);
        let recs = run_factorial(&city, &jobs, 2);
        let (best, worst) = crate::audit::rank_scenarios_by_loss(&recs, 3);
        assert_eq!(best.len(), 3);
        assert_eq!(worst.len(), 3);
        assert!(best[0].weighted_loss_hr <= worst[0].weighted_loss_hr);
    }

    #[test]
    fn test_hazard_distance_decay_and_soil() {
        let i_near = shaking_intensity(1200.0, 1200.0, &QUAKES[1], &SOILS[0]);
        let i_far = shaking_intensity(2200.0, 2200.0, &QUAKES[1], &SOILS[0]);
        assert!(i_near > i_far && i_far >= 0.0);
        let i_firm = shaking_intensity(420.0, 420.0, &QUAKES[1], &SOILS[0]);
        let i_soft = shaking_intensity(420.0, 420.0, &QUAKES[1], &SOILS[3]);
        assert!(i_soft > i_firm);
    }
}
