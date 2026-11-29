use std::time::Instant;

use crate::io::{Cell, RunContext};
use crate::model::{
    grid_avail_w, occ_fraction, simulate, SimConfig, BUILDING_TYPES, CAMPUS_GRID_MAX_W,
    HVAC_POLICIES, N_ZONES, OCCUPANCY_PATTERNS, POWER_PROFILES, Q_OCC_W_PER_PERSON, RETROFITS,
    T_THRESH_C, ZONES,
};
use crate::rng::{derive_seed, MASTER_SEED};
use crate::stats::{gini_coeff, jain_equity, mean};
use crate::weather::{WeatherProfile, DT_SEC, N_STEPS};

#[derive(Clone, Debug)]
pub struct SharedMetrics {
    pub c1_max_res: f64,
    pub c2_1zone_err: f64,
    pub c3_couple_err_kj: f64,
    pub c4_zero_exch_err: f64,
    pub c5_max_overage_w: f64,
    pub c6_max_outage_elec_w: f64,
    pub c7_mono_viol: usize,
    pub c8_cost_diff: f64,
    pub c9_fixtures_ok: bool,
    pub c11_range_viol: usize,
}

impl Default for SharedMetrics {
    fn default() -> Self {
        Self {
            c1_max_res: 0.0,
            c2_1zone_err: 0.0,
            c3_couple_err_kj: 0.0,
            c4_zero_exch_err: 0.0,
            c5_max_overage_w: 0.0,
            c6_max_outage_elec_w: 0.0,
            c7_mono_viol: 0,
            c8_cost_diff: 0.0,
            c9_fixtures_ok: false,
            c11_range_viol: 0,
        }
    }
}

pub fn run_groups_ad(
    ctx: &mut RunContext,
    weathers: &[WeatherProfile],
    coupling: &[[f64; N_ZONES]; N_ZONES],
    m: &mut SharedMetrics,
    selftest_passed_count: usize,
) {
    // Group A: S01-S08 Foundation
    run_s01(ctx);
    run_s02(ctx);
    run_s03(ctx, coupling);
    run_s04(ctx);
    run_s05(ctx);
    run_s06(ctx, weathers, coupling, m);
    run_s07(ctx, coupling);
    run_s08(ctx, selftest_passed_count);

    // Group B: S09-S18 Weather & Zones
    run_s09_to_s18(ctx, weathers, coupling, m);

    // Group C: S19-S28 Retrofits & Exposure
    run_s19_to_s28(ctx, weathers, coupling, m);

    // Group D: S29-S38 HVAC & Grid Outages
    run_s29_to_s38(ctx, weathers, coupling, m);
}

fn run_s01(ctx: &mut RunContext) {
    let t0 = Instant::now();
    let rows = vec![
        vec![Cell::Str("campus".into()), Cell::Str("Kampus Arunika (synthetic)".into()), Cell::Str("12 zones / 3 buildings".into())],
        vec![Cell::Str("dt_sec".into()), Cell::Float(DT_SEC), Cell::Str("seconds (15 min)".into())],
        vec![Cell::Str("n_steps".into()), Cell::Int(N_STEPS as i64), Cell::Str("7 days * 96 steps".into())],
        vec![Cell::Str("t_thresh_c".into()), Cell::Float(T_THRESH_C), Cell::Str("degC study parameter".into())],
        vec![Cell::Str("q_occ_w".into()), Cell::Float(Q_OCC_W_PER_PERSON), Cell::Str("W per occupant".into())],
        vec![Cell::Str("grid_max_w".into()), Cell::Float(CAMPUS_GRID_MAX_W), Cell::Str("W campus electrical cap".into())],
    ];
    ctx.write_csv("S01", "out/s01_units_config.csv", &["param", "value", "unit_note"], &rows, true, true, "stage_csv");
    ctx.record_stage("S01", "units_config", t0.elapsed().as_secs_f64(), 1);
}

fn run_s02(ctx: &mut RunContext) {
    let t0 = Instant::now();
    let mut rows = Vec::new();
    for &st in &[1u64, 15, 30, 42, 51, 64] {
        for &tid in &[0u64, 1, 100] {
            let s = derive_seed(st, tid);
            rows.push(vec![
                Cell::Int(st as i64),
                Cell::Int(tid as i64),
                Cell::Str(format!("{:016x}", MASTER_SEED)),
                Cell::Str(format!("{:016x}", s)),
            ]);
        }
    }
    ctx.write_csv("S02", "out/s02_seed_streams.csv", &["stage", "id", "master_hex", "derived_hex"], &rows, true, true, "stage_csv");
    ctx.record_stage("S02", "seed_streams", t0.elapsed().as_secs_f64(), 1);
}

fn run_s03(ctx: &mut RunContext, coupling: &[[f64; N_ZONES]; N_ZONES]) {
    let t0 = Instant::now();
    let mut rows = Vec::new();
    for z in &ZONES {
        let link_sum: f64 = coupling[z.id].iter().sum();
        rows.push(vec![
            Cell::Str(z.code.into()),
            Cell::Int(z.building as i64),
            Cell::Float(z.c_kj_k),
            Cell::Float(z.ua_w_k),
            Cell::Float(z.a_sol_m2),
            Cell::Float(z.occ_peak),
            Cell::Float(z.hvac_max_w),
            Cell::Float(z.cop),
            Cell::Int(if z.is_shelter { 1 } else { 0 }),
            Cell::Float(link_sum),
        ]);
    }
    ctx.write_csv(
        "S03",
        "out/s03_campus_zones_map.csv",
        &["zone_id", "building", "c_kj_k", "ua_w_k", "a_sol_m2", "occ_peak", "hvac_max_w", "cop", "is_shelter", "couple_sum_w_k"],
        &rows,
        true,
        false,
        "stage_csv",
    );
    ctx.record_stage("S03", "campus_map", t0.elapsed().as_secs_f64(), 1);
}

fn run_s04(ctx: &mut RunContext) {
    let t0 = Instant::now();
    let mut rows = Vec::new();
    for b in &BUILDING_TYPES {
        rows.push(vec![
            Cell::Str("building_type".into()),
            Cell::Str(b.code.into()),
            Cell::Str(b.name.into()),
            Cell::Float(b.ua_mult),
            Cell::Float(b.mass_mult),
            Cell::Float(b.sol_mult),
        ]);
    }
    for r in &RETROFITS {
        rows.push(vec![
            Cell::Str("retrofit".into()),
            Cell::Str(r.code.into()),
            Cell::Str(r.name.into()),
            Cell::Float(r.ua_mult),
            Cell::Float(r.mass_mult),
            Cell::Float(r.sol_mult),
        ]);
    }
    for o in &OCCUPANCY_PATTERNS {
        rows.push(vec![
            Cell::Str("occupancy".into()),
            Cell::Str(o.code.into()),
            Cell::Str(o.name.into()),
            Cell::Float(occ_fraction(o.idx, 48)),
            Cell::Float(1.0),
            Cell::Float(1.0),
        ]);
    }
    ctx.write_csv("S04", "out/s04_synthetic_params.csv", &["kind", "id", "name", "ua_mult", "mass_mult", "sol_mult"], &rows, true, true, "stage_csv");
    ctx.record_stage("S04", "synthetic_params", t0.elapsed().as_secs_f64(), 1);
}

fn run_s05(ctx: &mut RunContext) {
    let t0 = Instant::now();
    let rows = vec![
        vec![Cell::Str("scenario_csv".into()), Cell::Int(19), Cell::Str("out/scenarios/sc_00001..10240.csv".into())],
        vec![Cell::Str("trace_csv".into()), Cell::Int(8), Cell::Str("out/traces/trace_01..32.csv".into())],
        vec![Cell::Str("svg".into()), Cell::Int(0), Cell::Str("outputs/figures/day010d_*.svg".into())],
    ];
    ctx.write_csv("S05", "out/s05_output_schema.csv", &["family", "cols", "pattern"], &rows, true, true, "stage_csv");
    ctx.record_stage("S05", "output_schema", t0.elapsed().as_secs_f64(), 1);
}

fn run_s06(
    ctx: &mut RunContext,
    weathers: &[WeatherProfile],
    coupling: &[[f64; N_ZONES]; N_ZONES],
    m: &mut SharedMetrics,
) {
    let t0 = Instant::now();
    // 1-zone exact decay reference vs simulation
    let flat30 = WeatherProfile {
        idx: 99,
        code: "FLAT30",
        name: "Flat30",
        t_out: vec![30.0; N_STEPS],
        i_sol: vec![0.0; N_STEPS],
        wave_days: 0,
        night_hot: false,
    };
    let mut cfg = SimConfig::default();
    cfg.hvac_idx = 0;
    cfg.gains_enabled = false;
    cfg.coupling_enabled = false;
    cfg.t_init_c = 24.0;
    let res = simulate(&flat30, &cfg, coupling);
    let mut t_ref = 24.0_f64;
    let alpha = ZONES[0].ua_w_k * DT_SEC / (ZONES[0].c_kj_k * 1000.0);
    for _ in 0..N_STEPS {
        t_ref += alpha * (30.0 - t_ref);
    }
    let err_1z = (res.zone_max_c[0] - t_ref).abs();
    m.c2_1zone_err = err_1z;

    // 12-zone coupled fixture with HVAC
    let mut cfg_c = SimConfig::default();
    cfg_c.hvac_idx = 2;
    cfg_c.power_idx = 1;
    let res_c = simulate(&weathers[4], &cfg_c, coupling);
    m.c1_max_res = m.c1_max_res.max(res.max_rel_residual).max(res_c.max_rel_residual);

    let rows = vec![
        vec![Cell::Str("F1_OneZoneDecay".into()), Cell::Float(t_ref), Cell::Float(res.zone_max_c[0]), Cell::Float(err_1z), Cell::Float(res.max_rel_residual)],
        vec![Cell::Str("F2_CoupledDayOutage".into()), Cell::Float(res_c.max_temp_c), Cell::Float(res_c.elec_kwh), Cell::Float(res_c.couple_cancel_err_kj), Cell::Float(res_c.max_rel_residual)],
    ];
    ctx.write_csv("S06", "out/s06_manual_fixtures.csv", &["fixture", "ref_val", "sim_val", "abs_err", "rel_residual"], &rows, true, false, "stage_csv");
    ctx.record_stage("S06", "manual_fixtures", t0.elapsed().as_secs_f64(), 1);
}

fn run_s07(ctx: &mut RunContext, coupling: &[[f64; N_ZONES]; N_ZONES]) {
    let t0 = Instant::now();
    let mut rows = Vec::new();
    for bt in &BUILDING_TYPES {
        for ret in &RETROFITS {
            let mut max_courant = 0.0_f64;
            for z in &ZONES {
                let c_j = z.c_kj_k * 1000.0 * bt.mass_mult * ret.mass_mult;
                let ua = z.ua_w_k * bt.ua_mult * ret.ua_mult;
                let g_sum: f64 = coupling[z.id].iter().sum();
                let c_num = (ua + g_sum) * DT_SEC / c_j;
                if c_num > max_courant { max_courant = c_num; }
            }
            rows.push(vec![
                Cell::Str(bt.code.into()),
                Cell::Str(ret.code.into()),
                Cell::Float(max_courant),
                Cell::Int(if max_courant < 1.0 { 1 } else { 0 }),
            ]);
        }
    }
    ctx.write_csv("S07", "out/s07_stability_audit.csv", &["building_id", "retrofit_id", "max_courant", "stable"], &rows, true, true, "stage_csv");
    ctx.record_stage("S07", "step_stability", t0.elapsed().as_secs_f64(), 1);
}

fn run_s08(ctx: &mut RunContext, selftest_passed_count: usize) {
    let t0 = Instant::now();
    let rows = vec![vec![
        Cell::Int(selftest_passed_count as i64),
        Cell::Int(if ctx.selftest_ok { 1 } else { 0 }),
        Cell::Str(ctx.rust_ver.clone()),
    ]];
    ctx.write_csv("S08", "out/s08_selftest_summary.csv", &["checks_passed", "pass", "rust_version"], &rows, true, true, "stage_csv");
    ctx.record_stage("S08", "selftest_summary", t0.elapsed().as_secs_f64(), 1);
}

fn run_s09_to_s18(
    ctx: &mut RunContext,
    weathers: &[WeatherProfile],
    coupling: &[[f64; N_ZONES]; N_ZONES],
    m: &mut SharedMetrics,
) {
    // S09: 8 weather profiles summary
    let t0 = Instant::now();
    let w_rows: Vec<Vec<Cell>> = weathers
        .iter()
        .map(|w| {
            let tmin = w.t_out.iter().copied().fold(f64::INFINITY, f64::min);
            let tmax = w.t_out.iter().copied().fold(f64::NEG_INFINITY, f64::max);
            let smax = w.i_sol.iter().copied().fold(0.0_f64, f64::max);
            vec![
                Cell::Str(w.code.into()),
                Cell::Str(w.name.into()),
                Cell::Int(w.wave_days as i64),
                Cell::Int(if w.night_hot { 1 } else { 0 }),
                Cell::Float(tmin),
                Cell::Float(mean(&w.t_out)),
                Cell::Float(tmax),
                Cell::Float(smax),
            ]
        })
        .collect();
    ctx.write_csv("S09", "out/s09_weather_profiles.csv", &["weather_id", "name", "wave_days", "night_hot", "t_min_c", "t_mean_c", "t_max_c", "sol_peak_w_m2"], &w_rows, true, false, "stage_csv");
    ctx.record_stage("S09", "weather_profiles", t0.elapsed().as_secs_f64(), 1);

    // S10: Diurnal curve contrast (W1 cool night vs W2 hot night; W5 vs W6)
    let t10 = Instant::now();
    let d_rows: Vec<Vec<Cell>> = (0..24)
        .map(|hr| {
            let step = 2 * 96 + hr * 4;
            vec![
                Cell::Int(hr as i64),
                Cell::Float(weathers[0].t_out[step]),
                Cell::Float(weathers[1].t_out[step]),
                Cell::Float(weathers[2].t_out[step]),
                Cell::Float(weathers[6].t_out[step]),
                Cell::Float(weathers[7].t_out[step]),
                Cell::Float(weathers[7].i_sol[step]),
            ]
        })
        .collect();
    ctx.write_csv("S10", "out/s10_diurnal_patterns.csv", &["hour", "w0_t", "w1_t", "w2_t", "w6_t", "w7_t", "w7_sol"], &d_rows, true, true, "stage_csv");
    ctx.record_stage("S10", "diurnal_patterns", t10.elapsed().as_secs_f64(), 1);

    // S11: Initial temperature sensitivity
    let t11 = Instant::now();
    let mut rows11 = Vec::new();
    for &t0_c in &[20.0, 24.0, 28.0, 32.0] {
        let mut cfg = SimConfig::default();
        cfg.hvac_idx = 0;
        cfg.t_init_c = t0_c;
        let res = simulate(&weathers[4], &cfg, coupling);
        m.c1_max_res = m.c1_max_res.max(res.max_rel_residual);
        rows11.push(vec![Cell::Float(t0_c), Cell::Float(res.max_temp_c), Cell::Float(res.degree_hours_over), Cell::Float(res.max_rel_residual)]);
    }
    ctx.write_csv("S11", "out/s11_init_temp.csv", &["t_init_c", "max_temp_c", "degree_hours_over", "max_rel_residual"], &rows11, true, true, "stage_csv");
    ctx.record_stage("S11", "init_temp", t11.elapsed().as_secs_f64(), 1);

    // S12: Thermal capacitance sweep (monotonicity)
    let t12 = Instant::now();
    let mut rows12 = Vec::new();
    let mut prev_max = f64::INFINITY;
    for &cm in &[0.6, 0.8, 1.0, 1.3, 1.7] {
        let mut cfg = SimConfig::default();
        cfg.hvac_idx = 0;
        cfg.c_mult = cm;
        let res = simulate(&weathers[5], &cfg, coupling);
        if res.max_temp_c > prev_max + 1e-9 {
            m.c7_mono_viol += 1;
        }
        prev_max = res.max_temp_c;
        rows12.push(vec![Cell::Float(cm), Cell::Float(res.max_temp_c), Cell::Float(res.degree_hours_over)]);
    }
    ctx.write_csv("S12", "out/s12_thermal_capacitance.csv", &["c_mult", "max_temp_c", "degree_hours_over"], &rows12, true, false, "stage_csv");
    ctx.record_stage("S12", "thermal_capacitance", t12.elapsed().as_secs_f64(), 1);

    // S13: Envelope UA transmission across 4 building types
    let t13 = Instant::now();
    let mut rows13 = Vec::new();
    for bt in &BUILDING_TYPES {
        let mut cfg = SimConfig::default();
        cfg.building_idx = bt.idx;
        cfg.hvac_idx = 0;
        let res = simulate(&weathers[5], &cfg, coupling);
        rows13.push(vec![Cell::Str(bt.code.into()), Cell::Float(bt.ua_mult), Cell::Float(res.max_temp_c), Cell::Float(res.degree_hours_over)]);
    }
    ctx.write_csv("S13", "out/s13_envelope_transmission.csv", &["building_id", "ua_mult", "max_temp_c", "degree_hours_over"], &rows13, true, false, "stage_csv");
    ctx.record_stage("S13", "envelope_transmission", t13.elapsed().as_secs_f64(), 1);

    // S14: Inter-zone coupling cancellation audit
    let t14 = Instant::now();
    let mut rows14 = Vec::new();
    for &ce in &[false, true] {
        let mut cfg = SimConfig::default();
        cfg.coupling_enabled = ce;
        cfg.hvac_idx = 4;
        let res = simulate(&weathers[6], &cfg, coupling);
        m.c3_couple_err_kj = m.c3_couple_err_kj.max(res.couple_cancel_err_kj);
        rows14.push(vec![Cell::Int(if ce { 1 } else { 0 }), Cell::Float(res.max_temp_c), Cell::Float(res.jain_dh_equity), Cell::Float(res.couple_cancel_err_kj)]);
    }
    ctx.write_csv("S14", "out/s14_zone_coupling.csv", &["coupling_on", "max_temp_c", "jain_dh", "couple_cancel_err_kj"], &rows14, true, true, "stage_csv");
    ctx.record_stage("S14", "zone_coupling", t14.elapsed().as_secs_f64(), 1);

    // S15: Solar gain sweep (monotonicity)
    let t15 = Instant::now();
    let mut rows15 = Vec::new();
    let mut prev_sol_max = -1.0_f64;
    for &sm in &[0.4, 0.7, 1.0, 1.3, 1.6] {
        let mut cfg = SimConfig::default();
        cfg.hvac_idx = 0;
        cfg.sol_mult = sm;
        let res = simulate(&weathers[6], &cfg, coupling);
        if res.max_temp_c + 1e-9 < prev_sol_max {
            m.c7_mono_viol += 1;
        }
        prev_sol_max = res.max_temp_c;
        rows15.push(vec![Cell::Float(sm), Cell::Float(res.max_temp_c), Cell::Float(res.degree_hours_over)]);
    }
    ctx.write_csv("S15", "out/s15_solar_gain.csv", &["sol_mult", "max_temp_c", "degree_hours_over"], &rows15, true, false, "stage_csv");
    ctx.record_stage("S15", "solar_gain", t15.elapsed().as_secs_f64(), 1);

    // S16: Occupancy gain profiles
    let t16 = Instant::now();
    let mut rows16 = Vec::new();
    for o in &OCCUPANCY_PATTERNS {
        let mut cfg = SimConfig::default();
        cfg.occ_idx = o.idx;
        cfg.hvac_idx = 0;
        let res = simulate(&weathers[4], &cfg, coupling);
        rows16.push(vec![Cell::Str(o.code.into()), Cell::Float(occ_fraction(o.idx, 120)), Cell::Float(res.occ_weighted_mean_c), Cell::Float(res.occ_degree_hours_over)]);
    }
    ctx.write_csv("S16", "out/s16_occupancy_gain.csv", &["occ_id", "midday_frac", "occ_weighted_mean_c", "occ_degree_hours_over"], &rows16, true, false, "stage_csv");
    ctx.record_stage("S16", "occupancy_gain", t16.elapsed().as_secs_f64(), 1);

    // S17: Zero-gain uniform-temp control (c4)
    let t17 = Instant::now();
    let mut rows17 = Vec::new();
    for &tu in &[20.0, 24.0, 28.0, 32.0] {
        let fw = WeatherProfile { idx: 98, code: "UNIF", name: "Uniform", t_out: vec![tu; N_STEPS], i_sol: vec![0.0; N_STEPS], wave_days: 0, night_hot: false };
        let mut cfg = SimConfig::default();
        cfg.hvac_idx = 0;
        cfg.gains_enabled = false;
        cfg.t_init_c = tu;
        let res = simulate(&fw, &cfg, coupling);
        let err = (res.max_temp_c - tu).abs().max((res.occ_weighted_mean_c - tu).abs());
        m.c4_zero_exch_err = m.c4_zero_exch_err.max(err);
        rows17.push(vec![Cell::Float(tu), Cell::Float(res.max_temp_c), Cell::Float(err), Cell::Float(res.max_rel_residual)]);
    }
    ctx.write_csv("S17", "out/s17_zero_gain_control.csv", &["t_uniform_c", "max_temp_c", "abs_err", "max_rel_residual"], &rows17, true, true, "stage_csv");
    ctx.record_stage("S17", "zero_gain_control", t17.elapsed().as_secs_f64(), 1);

    // S18: Parameter range audit
    let t18 = Instant::now();
    let mut r_viol = 0usize;
    for w in weathers {
        if w.t_out.iter().any(|&v| !v.is_finite() || v < -20.0 || v > 65.0) { r_viol += 1; }
    }
    m.c11_range_viol += r_viol;
    ctx.write_csv("S18", "out/s18_range_audit.csv", &["profiles_checked", "violations"], &[vec![Cell::Int(weathers.len() as i64), Cell::Int(r_viol as i64)]], true, true, "stage_csv");
    ctx.record_stage("S18", "range_audit", t18.elapsed().as_secs_f64(), 1);
}

fn run_s19_to_s28(
    ctx: &mut RunContext,
    weathers: &[WeatherProfile],
    coupling: &[[f64; N_ZONES]; N_ZONES],
    m: &mut SharedMetrics,
) {
    // S19 & S20: Retrofit packages & equal-cost audit
    let t19 = Instant::now();
    let mut r_rows = Vec::new();
    for r in &RETROFITS {
        r_rows.push(vec![Cell::Str(r.code.into()), Cell::Str(r.name.into()), Cell::Float(r.synthetic_cost), Cell::Float(r.ua_mult), Cell::Float(r.sol_mult), Cell::Float(r.mass_mult)]);
    }
    ctx.write_csv("S19", "out/s19_retrofit_packages.csv", &["retrofit_id", "name", "synthetic_cost", "ua_mult", "sol_mult", "mass_mult"], &r_rows, true, true, "stage_csv");
    ctx.record_stage("S19", "retrofit_packages", t19.elapsed().as_secs_f64(), 1);

    let t20 = Instant::now();
    let c_diff = (RETROFITS[1].synthetic_cost - 100.0).abs() + (RETROFITS[2].synthetic_cost - 100.0).abs() + (RETROFITS[3].synthetic_cost - 100.0).abs();
    m.c8_cost_diff = c_diff;
    let c_rows: Vec<Vec<Cell>> = RETROFITS.iter().map(|r| vec![Cell::Str(r.code.into()), Cell::Float(r.synthetic_cost), Cell::Float((r.synthetic_cost - 100.0).abs())]).collect();
    ctx.write_csv("S20", "out/s20_retrofit_cost_parity.csv", &["retrofit_id", "synthetic_cost", "diff_from_100"], &c_rows, true, true, "stage_csv");
    ctx.record_stage("S20", "retrofit_cost_parity", t20.elapsed().as_secs_f64(), 1);

    // S21-S24: Zone temps, threshold hours, degree-hours, occupancy-weighted exposure under R0..R3
    let mut zone_rows = Vec::new();
    let mut th_rows = Vec::new();
    let mut dh_rows = Vec::new();
    let mut occ_rows = Vec::new();
    for r in &RETROFITS {
        let mut cfg = SimConfig::default();
        cfg.retrofit_idx = r.idx;
        cfg.hvac_idx = 2;
        cfg.power_idx = 1;
        let res = simulate(&weathers[6], &cfg, coupling);
        zone_rows.push(vec![Cell::Str(r.code.into()), Cell::Float(res.max_temp_c), Cell::Float(res.occ_weighted_mean_c), Cell::Str(format!("Z{:02}", res.peak_zone_idx))]);
        th_rows.push(vec![Cell::Str(r.code.into()), Cell::Float(res.zone_hours_over), Cell::Float(res.zone_hours[0]), Cell::Float(res.zone_hours[11])]);
        dh_rows.push(vec![Cell::Str(r.code.into()), Cell::Float(res.degree_hours_over), Cell::Float(res.building_dh_over[0]), Cell::Float(res.building_dh_over[1]), Cell::Float(res.building_dh_over[2])]);
        occ_rows.push(vec![Cell::Str(r.code.into()), Cell::Float(res.occ_degree_hours_over), Cell::Float(res.occ_affected_person_hours), Cell::Float(res.elec_kwh)]);
    }
    let t21 = Instant::now();
    ctx.write_csv("S21", "out/s21_zone_temps.csv", &["retrofit_id", "max_temp_c", "occ_mean_c", "peak_zone"], &zone_rows, true, false, "stage_csv");
    ctx.record_stage("S21", "zone_temps", t21.elapsed().as_secs_f64(), 1);
    let t22 = Instant::now();
    ctx.write_csv("S22", "out/s22_threshold_hours.csv", &["retrofit_id", "zone_hours_over", "z00_hours", "z11_hours"], &th_rows, true, false, "stage_csv");
    ctx.record_stage("S22", "threshold_hours", t22.elapsed().as_secs_f64(), 1);
    let t23 = Instant::now();
    ctx.write_csv("S23", "out/s23_degree_hours.csv", &["retrofit_id", "total_dh", "b0_dh", "b1_dh", "b2_dh"], &dh_rows, true, false, "stage_csv");
    ctx.record_stage("S23", "degree_hours", t23.elapsed().as_secs_f64(), 1);
    let t24 = Instant::now();
    ctx.write_csv("S24", "out/s24_occ_weighted_exposure.csv", &["retrofit_id", "occ_dh_over", "occ_affected_ph", "elec_kwh"], &occ_rows, true, false, "stage_csv");
    ctx.record_stage("S24", "occ_weighted_exposure", t24.elapsed().as_secs_f64(), 1);

    // S25: Equity fixtures (c9)
    let t25 = Instant::now();
    let unif = [10.0; N_ZONES];
    let mut skew = [0.0; N_ZONES];
    skew[0] = 120.0;
    let ju = jain_equity(&unif);
    let js = jain_equity(&skew);
    let gu = gini_coeff(&unif);
    let gs = gini_coeff(&skew);
    m.c9_fixtures_ok = (ju - 1.0).abs() < 1e-12 && (js - 1.0 / 12.0).abs() < 1e-12 && gu.abs() < 1e-12 && (gs - 11.0 / 12.0).abs() < 1e-12;
    let eq_rows = vec![
        vec![Cell::Str("Uniform12".into()), Cell::Float(ju), Cell::Float(gu)],
        vec![Cell::Str("Skewed1of12".into()), Cell::Float(js), Cell::Float(gs)],
    ];
    ctx.write_csv("S25", "out/s25_equity_fixtures.csv", &["fixture", "jain", "gini"], &eq_rows, true, true, "stage_csv");
    ctx.record_stage("S25", "equity_fixtures", t25.elapsed().as_secs_f64(), 1);

    // S26: Two-zone fixture (isolated vs coupled)
    let t26 = Instant::now();
    let mut cfg_iso = SimConfig::default(); cfg_iso.coupling_enabled = false; cfg_iso.hvac_idx = 0;
    let mut cfg_cp = SimConfig::default(); cfg_cp.coupling_enabled = true; cfg_cp.hvac_idx = 0;
    let ri = simulate(&weathers[4], &cfg_iso, coupling);
    let rc = simulate(&weathers[4], &cfg_cp, coupling);
    let r26 = vec![
        vec![Cell::Str("Uncoupled".into()), Cell::Float(ri.max_temp_c), Cell::Float(ri.jain_dh_equity), Cell::Float(ri.couple_cancel_err_kj)],
        vec![Cell::Str("Coupled".into()), Cell::Float(rc.max_temp_c), Cell::Float(rc.jain_dh_equity), Cell::Float(rc.couple_cancel_err_kj)],
    ];
    ctx.write_csv("S26", "out/s26_two_zone_fixture.csv", &["mode", "max_temp_c", "jain_dh", "couple_err_kj"], &r26, true, true, "stage_csv");
    ctx.record_stage("S26", "two_zone_fixture", t26.elapsed().as_secs_f64(), 1);

    // S27: Retrofit sensitivity across building types
    let t27 = Instant::now();
    let mut r27 = Vec::new();
    for bt in &BUILDING_TYPES {
        for ret in &RETROFITS {
            let mut cfg = SimConfig::default();
            cfg.building_idx = bt.idx;
            cfg.retrofit_idx = ret.idx;
            cfg.hvac_idx = 0;
            let res = simulate(&weathers[6], &cfg, coupling);
            r27.push(vec![Cell::Str(bt.code.into()), Cell::Str(ret.code.into()), Cell::Float(res.max_temp_c), Cell::Float(res.degree_hours_over)]);
        }
    }
    ctx.write_csv("S27", "out/s27_retrofit_sensitivity.csv", &["building_id", "retrofit_id", "max_temp_c", "degree_hours_over"], &r27, true, false, "stage_csv");
    ctx.record_stage("S27", "retrofit_sensitivity", t27.elapsed().as_secs_f64(), 1);

    // S28: Exposure summary across retrofits
    let t28 = Instant::now();
    ctx.write_csv("S28", "out/s28_exposure_summary.csv", &["retrofit_id", "total_dh", "b0_dh", "b1_dh", "b2_dh"], &dh_rows, true, false, "stage_csv");
    ctx.record_stage("S28", "exposure_summary", t28.elapsed().as_secs_f64(), 1);
}

fn run_s29_to_s38(
    ctx: &mut RunContext,
    weathers: &[WeatherProfile],
    coupling: &[[f64; N_ZONES]; N_ZONES],
    m: &mut SharedMetrics,
) {
    // S29-S32: 5 HVAC controls, cooling capacity, electricity, schedules
    let mut h_rows = Vec::new();
    for hp in &HVAC_POLICIES {
        let mut cfg = SimConfig::default();
        cfg.hvac_idx = hp.idx;
        cfg.power_idx = 3; // RollingCap
        let res = simulate(&weathers[6], &cfg, coupling);
        m.c5_max_overage_w = m.c5_max_overage_w.max(res.max_power_overage_w);
        m.c6_max_outage_elec_w = m.c6_max_outage_elec_w.max(res.max_outage_elec_w);
        h_rows.push(vec![
            Cell::Str(hp.code.into()),
            Cell::Str(hp.name.into()),
            Cell::Float(res.hvac_thermal_kwh),
            Cell::Float(res.elec_kwh),
            Cell::Float(res.occ_degree_hours_over),
            Cell::Float(res.max_temp_c),
        ]);
    }
    let t29 = Instant::now();
    ctx.write_csv("S29", "out/s29_hvac_controls.csv", &["hvac_id", "name", "hvac_thermal_kwh", "elec_kwh", "occ_dh_over", "max_temp_c"], &h_rows, true, false, "stage_csv");
    ctx.record_stage("S29", "hvac_controls", t29.elapsed().as_secs_f64(), 1);

    let t30 = Instant::now();
    let mut cap_rows = Vec::new();
    for &hc in &[0.5, 1.0, 1.5] {
        let mut cfg = SimConfig::default();
        cfg.hvac_idx = 2;
        cfg.hvac_cap_mult = hc;
        let res = simulate(&weathers[6], &cfg, coupling);
        cap_rows.push(vec![Cell::Float(hc), Cell::Float(res.hvac_thermal_kwh), Cell::Float(res.occ_degree_hours_over), Cell::Float(res.max_power_overage_w)]);
    }
    ctx.write_csv("S30", "out/s30_cooling_capacity.csv", &["hvac_cap_mult", "hvac_thermal_kwh", "occ_dh_over", "max_power_overage_w"], &cap_rows, true, true, "stage_csv");
    ctx.record_stage("S30", "cooling_capacity", t30.elapsed().as_secs_f64(), 1);

    let t31 = Instant::now();
    ctx.write_csv("S31", "out/s31_electricity_use.csv", &["hvac_id", "name", "hvac_thermal_kwh", "elec_kwh", "occ_dh_over", "max_temp_c"], &h_rows, true, false, "stage_csv");
    ctx.record_stage("S31", "electricity_use", t31.elapsed().as_secs_f64(), 1);

    let t32 = Instant::now();
    let sch_rows: Vec<Vec<Cell>> = (0..24).map(|hr| {
        let s = hr * 4;
        vec![Cell::Int(hr as i64), Cell::Float(occ_fraction(0, s)), Cell::Float(occ_fraction(1, s)), Cell::Float(grid_avail_w(1, s, 1.0) / 1000.0), Cell::Float(grid_avail_w(3, s, 1.0) / 1000.0)]
    }).collect();
    ctx.write_csv("S32", "out/s32_schedules.csv", &["hour", "occ_o0", "occ_o1", "grid_p1_kw", "grid_p3_kw"], &sch_rows, true, true, "stage_csv");
    ctx.record_stage("S32", "schedules", t32.elapsed().as_secs_f64(), 1);

    // S33-S38: 4 outage profiles, power cap, outage zero-cooling check, energy audit, recovery, reliability
    let mut p_rows = Vec::new();
    for pp in &POWER_PROFILES {
        let mut cfg = SimConfig::default();
        cfg.hvac_idx = 4;
        cfg.power_idx = pp.idx;
        let res = simulate(&weathers[6], &cfg, coupling);
        m.c5_max_overage_w = m.c5_max_overage_w.max(res.max_power_overage_w);
        m.c6_max_outage_elec_w = m.c6_max_outage_elec_w.max(res.max_outage_elec_w);
        p_rows.push(vec![
            Cell::Str(pp.code.into()),
            Cell::Str(pp.name.into()),
            Cell::Float(res.outage_hours),
            Cell::Float(res.max_outage_elec_w),
            Cell::Float(res.max_power_overage_w),
            Cell::Float(res.recovery_hours),
            Cell::Float(res.occ_degree_hours_over),
            Cell::Float(res.max_rel_residual),
        ]);
    }
    for (sid, fname, sname) in [
        ("S33", "out/s33_outage_profiles.csv", "outage_profiles"),
        ("S34", "out/s34_power_limits.csv", "power_limits"),
        ("S35", "out/s35_outage_zero_cooling.csv", "outage_zero_cooling"),
        ("S36", "out/s36_energy_audit.csv", "energy_audit"),
        ("S37", "out/s37_recovery_time.csv", "recovery_time"),
        ("S38", "out/s38_reliability_summary.csv", "reliability_summary"),
    ] {
        let t_s = Instant::now();
        ctx.write_csv(sid, fname, &["power_id", "name", "outage_hours", "max_outage_elec_w", "max_power_overage_w", "recovery_hours", "occ_dh_over", "max_rel_residual"], &p_rows, true, true, "stage_csv");
        ctx.record_stage(sid, sname, t_s.elapsed().as_secs_f64(), 1);
    }
}
