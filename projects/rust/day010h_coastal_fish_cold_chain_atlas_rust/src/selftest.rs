//! Self-test suite and unit tests verifying all a priori invariants for day010h.

use crate::config::{COLD_PACKAGES, EQUAL_BUDGET_CAP, N_LANDINGS, N_MARKETS, N_NODES};
use crate::network::TelukNetwork;
use crate::sim::{run_cold_chain_sim, RoutingCache, SimParams10h};
use crate::stats::jain_equity;
use crate::thermal::{fefo_order, quality_from_exposure, step_lot_thermal, Lot};

#[derive(Clone)]
pub struct SelftestOutcome {
    pub thermal_fixture_err: f64,
    pub quality_mono_ok: bool,
    pub cap_bounds_ok: bool,
    pub fefo_ok: bool,
    pub route_cut_ok: bool,
    pub budget_parity_ok: bool,
    pub equity_ok: bool,
}

pub fn run_selftest() -> Result<SelftestOutcome, String> {
    let net = TelukNetwork::build();
    if net.nodes.len() != N_NODES {
        return Err(format!("expected {N_NODES} nodes, got {}", net.nodes.len()));
    }

    // 1. Hand-calculated thermal & quality fixture
    let mut lot = Lot {
        hub_idx: 0,
        qty_kg: 100.0,
        age_hr: 0,
        temp_c: 10.0,
        exposure_ch: 0.0,
        quality: 100.0,
    };
    step_lot_thermal(&mut lot, 2.0, 0.5, 1.0); // T_next = 10 + 0.5*(2-10) = 6.0; excess = 2.0
    let exp_q = quality_from_exposure(2.0, 1.0);
    let thermal_fixture_err = (lot.temp_c - 6.0).abs() + (lot.exposure_ch - 2.0).abs() + (lot.quality - exp_q).abs();
    if thermal_fixture_err > 1e-9 {
        return Err(format!("thermal fixture err={thermal_fixture_err}"));
    }

    // 2. Quality monotonic non-increasing in exposure; ideal <= T_ref adds 0 exposure
    let q_hi = quality_from_exposure(0.0, 5.0);
    let q_lo = quality_from_exposure(25.0, 5.0);
    let mut ideal_lot = Lot {
        hub_idx: 0,
        qty_kg: 50.0,
        age_hr: 0,
        temp_c: 2.0,
        exposure_ch: 0.0,
        quality: 100.0,
    };
    step_lot_thermal(&mut ideal_lot, 2.0, 0.5, 1.0);
    let quality_mono_ok = q_lo <= q_hi && ideal_lot.exposure_ch == 0.0;

    // 3. FEFO order serves lowest quality first
    let lots = vec![
        Lot {
            hub_idx: 0,
            qty_kg: 50.0,
            age_hr: 2,
            temp_c: 3.0,
            exposure_ch: 0.0,
            quality: 92.0,
        },
        Lot {
            hub_idx: 0,
            qty_kg: 50.0,
            age_hr: 8,
            temp_c: 8.0,
            exposure_ch: 20.0,
            quality: 68.0,
        },
        Lot {
            hub_idx: 0,
            qty_kg: 50.0,
            age_hr: 4,
            temp_c: 4.0,
            exposure_ch: 5.0,
            quality: 84.0,
        },
    ];
    let ord = fefo_order(&lots);
    let fefo_ok = ord == vec![1, 2, 0];

    // 4. Route cut monotonicity & mass balance
    let rc_open = RoutingCache::build(&net, None);
    let rc_cut = RoutingCache::build(&net, Some(10));
    let r_open = run_cold_chain_sim(&net, &rc_open, SimParams10h::default_for(2, 2, 0, 1, 0, 0));
    let r_cut = run_cold_chain_sim(&net, &rc_cut, SimParams10h::default_for(2, 2, 0, 1, 0, 5));
    let cap_bounds_ok = r_open.delivered_kg <= r_open.demand_total_kg + 1e-6 && r_open.mass_balance_err_kg <= 1e-6;

    let (d_open, _) = net.shortest_paths(4, None);
    let (d_cut, _) = net.shortest_paths(4, Some(10));
    let reach_open = (0..N_MARKETS).filter(|&m| d_open[N_LANDINGS + 3 + m].is_finite()).count();
    let reach_cut = (0..N_MARKETS).filter(|&m| d_cut[N_LANDINGS + 3 + m].is_finite()).count();
    let route_cut_ok = reach_cut <= reach_open && r_cut.mass_balance_err_kg <= 1e-6;

    // 5. Budget parity & equity
    let budget_parity_ok = COLD_PACKAGES[1..].iter().all(|k| (k.cost_units - EQUAL_BUDGET_CAP).abs() < 1e-9);
    let j_bal = jain_equity(&[80.0, 80.0, 80.0, 80.0]);
    let j_skew = jain_equity(&[95.0, 40.0, 40.0, 40.0]);
    let equity_ok = (j_bal - 1.0).abs() < 1e-9 && j_skew < j_bal;

    if !quality_mono_ok || !fefo_ok || !cap_bounds_ok || !route_cut_ok || !budget_parity_ok || !equity_ok {
        return Err("selftest invariant failed".to_string());
    }

    println!("[selftest] Starting CoastalFishColdChainAtlas (Teluk Nirmala) self-test suite...");
    println!("  [OK] 1. Network (4 landings, 3 hubs, 16 markets) & thermal fixture err={thermal_fixture_err:.2e}");
    println!("  [OK] 2. Quality monotonic ({q_lo:.2} <= {q_hi:.2}), ideal exposure=0, FEFO order={ord:?}");
    println!(
        "  [OK] 3. Mass balance err={:.2e} kg, fill={:.2}%, route-cut mono={route_cut_ok}",
        r_open.mass_balance_err_kg, r_open.fill_rate_pct
    );
    println!("  [OK] 4. Equal-budget parity ({EQUAL_BUDGET_CAP:.1} units) & Jain equity ({j_bal:.3} > {j_skew:.3})");
    println!("[selftest] Finished with 0 failure(s).");

    Ok(SelftestOutcome {
        thermal_fixture_err,
        quality_mono_ok,
        cap_bounds_ok,
        fefo_ok,
        route_cut_ok,
        budget_parity_ok,
        equity_ok,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::rng::{fnv1a_bytes, sample_crn_shock, FNV_OFFSET};
    use crate::scenario::{build_factorial_jobs, run_factorial};

    #[test]
    fn test_selftest() {
        run_selftest().expect("selftest must pass");
    }

    #[test]
    fn test_zero_catch_and_crn() {
        let net = TelukNetwork::build();
        let rc = RoutingCache::build(&net, None);
        let mut p = SimParams10h::default_for(0, 1, 0, 0, 0, 0);
        p.catch_mult = 0.0;
        let r = run_cold_chain_sim(&net, &rc, p);
        assert!(r.delivered_kg == 0.0 && r.spoiled_kg == 0.0 && r.mass_balance_err_kg <= 1e-9);

        let sh = sample_crn_shock(0, 5);
        assert!(sh.catch_mult > 0.0);
    }

    #[test]
    fn test_worker_parity_small() {
        let net = TelukNetwork::build();
        let jobs = build_factorial_jobs(true);
        let h_for = |w: usize| -> u64 {
            let recs = run_factorial(&net, &jobs, w);
            let mut h = FNV_OFFSET;
            for r in recs {
                let s = format!(
                    "{}:{:.4}:{:.4}:{:.4}",
                    r.sc_num, r.fill_rate_pct, r.mean_arrival_quality, r.spoil_pct
                );
                h = fnv1a_bytes(s.as_bytes(), h);
            }
            h
        };
        let h1 = h_for(1);
        assert_eq!(h1, h_for(2));
        assert_eq!(h1, h_for(4));
    }
}
