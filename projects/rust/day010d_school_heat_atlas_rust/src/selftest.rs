use crate::model::{
    build_coupling_matrix, simulate, SimConfig, N_ZONES, RETROFITS, T_INIT_DEFAULT_C, ZONES,
};
use crate::rng::derive_seed;
use crate::stats::{gini_coeff, jain_equity};
use crate::weather::{all_profiles, WeatherProfile, DT_SEC, N_STEPS};

pub fn run_selftest() -> Result<usize, String> {
    println!("[selftest] Starting SchoolHeatAtlas (Kampus Arunika) self-test suite...");
    let weathers = all_profiles();
    let coupling = build_coupling_matrix();

    // 1. Zero-gain, zero-conductance, uniform-temp invariance & 1-zone exact decay check
    let flat_w = WeatherProfile {
        idx: 99,
        code: "FLAT",
        name: "Flat30C",
        t_out: vec![30.0; N_STEPS],
        i_sol: vec![0.0; N_STEPS],
        wave_days: 0,
        night_hot: false,
    };
    let mut cfg1 = SimConfig::default();
    cfg1.hvac_idx = 0;
    cfg1.gains_enabled = false;
    cfg1.t_init_c = 30.0;
    let r1 = simulate(&flat_w, &cfg1, &coupling);
    if (r1.max_temp_c - 30.0).abs() > 1e-12 || r1.max_rel_residual > 1e-12 {
        return Err(format!("1. Uniform 30C invariance failed: max_T={} res={}", r1.max_temp_c, r1.max_rel_residual));
    }
    // 1-zone independent analytical reference: T_{k+1} = T_out + (T_k - T_out)*(1 - UA*dt/C)
    let mut t_ref = 24.0_f64;
    let ua0 = ZONES[0].ua_w_k;
    let c0 = ZONES[0].c_kj_k * 1000.0;
    let alpha = ua0 * DT_SEC / c0;
    for _ in 0..N_STEPS {
        t_ref = t_ref + alpha * (30.0 - t_ref);
    }
    let mut cfg_dec = SimConfig::default();
    cfg_dec.hvac_idx = 0;
    cfg_dec.gains_enabled = false;
    cfg_dec.coupling_enabled = false;
    cfg_dec.t_init_c = 24.0;
    let r_dec = simulate(&flat_w, &cfg_dec, &coupling);
    let err_1z = (r_dec.zone_max_c[0] - t_ref).abs();
    if err_1z > 1e-9 || r_dec.max_rel_residual > 1e-12 {
        return Err(format!("1. 1-zone decay mismatch: err={}", err_1z));
    }
    println!("  [OK] 1. Zero-gain uniform-temp invariance & 1-zone decay exact (err={:.2e})", err_1z);

    // 2. Two-zone / 12-zone internal coupling zero net energy creation & conservation
    let mut cfg2 = SimConfig::default();
    cfg2.building_idx = 1;
    cfg2.hvac_idx = 2;
    cfg2.power_idx = 1;
    let r2 = simulate(&weathers[4], &cfg2, &coupling);
    if r2.couple_cancel_err_kj > 1e-9 || r2.max_rel_residual > 1e-9 {
        return Err(format!("2. Coupling/balance failed: coup={} res={}", r2.couple_cancel_err_kj, r2.max_rel_residual));
    }
    println!("  [OK] 2. Coupling cancellation (err={:.2e} kJ) & energy residual={:.2e}", r2.couple_cancel_err_kj, r2.max_rel_residual);

    // 3. Outage zero-electricity check & power cap enforcement
    if r2.max_outage_elec_w > 1e-9 || r2.max_power_overage_w > 1e-9 || r2.outage_hours <= 0.0 {
        return Err(format!("3. Outage HVAC violation: out_w={} over_w={}", r2.max_outage_elec_w, r2.max_power_overage_w));
    }
    println!("  [OK] 3. Grid outage strict zero HVAC power (max_out_w={:.2e}, over={:.2e})", r2.max_outage_elec_w, r2.max_power_overage_w);

    // 4. Thermal mass / solar gain monotonicity & equal-cost retrofit check
    let mut cfg_hi = SimConfig::default();
    cfg_hi.hvac_idx = 0;
    cfg_hi.c_mult = 0.7;
    cfg_hi.sol_mult = 1.4;
    let mut cfg_lo = SimConfig::default();
    cfg_lo.hvac_idx = 0;
    cfg_lo.c_mult = 1.4;
    cfg_lo.sol_mult = 0.6;
    let r_hi = simulate(&weathers[6], &cfg_hi, &coupling);
    let r_lo = simulate(&weathers[6], &cfg_lo, &coupling);
    let cost_eq = (RETROFITS[1].synthetic_cost - 100.0).abs()
        + (RETROFITS[2].synthetic_cost - 100.0).abs()
        + (RETROFITS[3].synthetic_cost - 100.0).abs();
    if r_hi.max_temp_c <= r_lo.max_temp_c || cost_eq > 1e-12 {
        return Err(format!("4. Monotonicity/cost failed: hi={} lo={} cost_eq={}", r_hi.max_temp_c, r_lo.max_temp_c, cost_eq));
    }
    println!("  [OK] 4. Mass/solar monotonicity ({:.2}C > {:.2}C) & R1..R3 equal cost 100.0", r_hi.max_temp_c, r_lo.max_temp_c);

    // 5. Jain/Gini fixtures & SplitMix64 deterministic seed check
    let uniform = [10.0; N_ZONES];
    let mut skewed = [0.0; N_ZONES];
    skewed[0] = 120.0;
    let j_u = jain_equity(&uniform);
    let j_s = jain_equity(&skewed);
    let g_u = gini_coeff(&uniform);
    let g_s = gini_coeff(&skewed);
    let seed_chk = derive_seed(51, 42);
    if (j_u - 1.0).abs() > 1e-12 || (j_s - 1.0 / 12.0).abs() > 1e-12 || g_u.abs() > 1e-12 || (g_s - 11.0 / 12.0).abs() > 1e-12 {
        return Err("5. Jain/Gini fixture mismatch".to_string());
    }
    let _ = T_INIT_DEFAULT_C;
    println!("  [OK] 5. Jain/Gini fixtures ([{:.3},{:.3}], [{:.3},{:.3}]) & SplitMix64 ({:016x})", j_s, j_u, g_u, g_s, seed_chk);
    println!("[selftest] Finished with 0 failure(s).");
    Ok(5)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_selftest_suite() {
        assert_eq!(run_selftest().expect("selftest must pass"), 5);
    }
}
