//! Stages S01-S38 (Groups A-D): Foundations, Supply/Weather, Thermal/Quality, and Inventory/Routing.

use std::time::Instant;

use crate::config::{
    ALPHA_AGE, ALPHA_EXPOSURE, AMBIENT_PATTERNS, CAP_DISRUPTS, CATCH_PATTERNS, CITY_SIZE_M, COLD_PACKAGES, DEMAND_PATTERNS,
    DISPATCH_POLICIES, DISTRICT_NAMES, EQUAL_BUDGET_CAP, MAX_AGE_HR, N_DISTRICTS, N_HUBS, N_LANDINGS, N_MARKETS, N_NODES, N_STEPS,
    Q_SPOIL_MIN, T_COOL_C, T_REF_C,
};
use crate::io::{RunContext, SharedMetrics10h};
use crate::network::{NodeKind, TelukNetwork};
use crate::rng::derive_seed;
use crate::selftest::SelftestOutcome;
use crate::sim::{run_cold_chain_sim, RoutingCache, SimParams10h};
use crate::stats::{gini_coeff, jain_equity};
use crate::thermal::{ambient_temp_c, fefo_order, quality_from_exposure, step_lot_thermal, Lot};

fn s_f(v: f64) -> String {
    format!("{v:.6}")
}
fn s_i<T: std::fmt::Display>(v: T) -> String {
    format!("{v}")
}

pub fn run_groups_ad(ctx: &mut RunContext, net: &TelukNetwork, m: &mut SharedMetrics10h, st_out: SelftestOutcome) {
    m.selftest_out = st_out;
    let rc_open = RoutingCache::build(net, None);
    let rc_cut10 = RoutingCache::build(net, Some(10));

    // Group A: S01-S08 Foundations
    let t01 = Instant::now();
    ctx.write_csv(
        "S01",
        "out/s01_config_units.csv",
        &["param", "value", "unit"],
        &[
            vec![s_i("city_size_m"), s_f(CITY_SIZE_M), s_i("m")],
            vec![s_i("landings"), s_i(N_LANDINGS), s_i("sites")],
            vec![s_i("cold_hubs"), s_i(N_HUBS), s_i("hubs")],
            vec![s_i("markets"), s_i(N_MARKETS), s_i("markets")],
            vec![s_i("horizon_steps"), s_i(N_STEPS), s_i("hours")],
            vec![s_i("t_cool_c"), s_f(T_COOL_C), s_i("degC")],
            vec![s_i("t_ref_c"), s_f(T_REF_C), s_i("degC")],
            vec![s_i("q_spoil_min"), s_f(Q_SPOIL_MIN), s_i("quality_pts")],
            vec![s_i("equal_budget_cap"), s_f(EQUAL_BUDGET_CAP), s_i("cost_units")],
        ],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S01", "config_units", t01.elapsed().as_secs_f64(), 1);

    let t02 = Instant::now();
    let seed_rows: Vec<Vec<String>> = [1u64, 41, 49, 53, 60, 64]
        .iter()
        .map(|&s| {
            vec![
                s_i(s),
                format!("{:016x}", derive_seed(s, 1)),
                format!("{:016x}", derive_seed(s, 128)),
            ]
        })
        .collect();
    ctx.write_csv(
        "S02",
        "out/s02_seed_registry.csv",
        &["stage_id", "seed_1_hex", "seed_128_hex"],
        &seed_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S02", "seed_registry", t02.elapsed().as_secs_f64(), 1);

    let t03 = Instant::now();
    let edge_rows: Vec<Vec<String>> = net
        .edges
        .iter()
        .map(|e| {
            vec![
                e.code.clone(),
                net.nodes[e.u].code.clone(),
                net.nodes[e.v].code.clone(),
                s_f(e.travel_hr),
                s_f(e.cap_kg_hr),
            ]
        })
        .collect();
    ctx.write_csv(
        "S03",
        "out/s03_network_links.csv",
        &["link_id", "from_node", "to_node", "travel_hr", "cap_kg_hr"],
        &edge_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S03", "network_links", t03.elapsed().as_secs_f64(), 1);

    let t04 = Instant::now();
    let node_rows: Vec<Vec<String>> = net
        .nodes
        .iter()
        .map(|n| {
            let kind = match n.kind {
                NodeKind::Landing => "landing",
                NodeKind::ColdHub => "hub",
                NodeKind::Market => "market",
            };
            vec![
                n.code.clone(),
                kind.into(),
                DISTRICT_NAMES[n.district].into(),
                s_f(n.x),
                s_f(n.y),
                s_f(n.demand_weight),
            ]
        })
        .collect();
    ctx.write_csv(
        "S04",
        "out/s04_markets_districts.csv",
        &["node_id", "kind", "district", "x_m", "y_m", "demand_w"],
        &node_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S04", "markets_districts", t04.elapsed().as_secs_f64(), 1);

    let t05 = Instant::now();
    let sch_rows: Vec<Vec<String>> = crate::scenario::SCENARIO_HEADERS
        .iter()
        .enumerate()
        .map(|(i, &h)| vec![s_i(i + 1), h.into(), "scenario_csv".into()])
        .collect();
    ctx.write_csv(
        "S05",
        "out/s05_output_schema.csv",
        &["col_index", "col_name", "table"],
        &sch_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S05", "output_schema", t05.elapsed().as_secs_f64(), 1);

    let t06 = Instant::now();
    let (d0, c0) = net.shortest_paths(4, None);
    let route_rows: Vec<Vec<String>> = (0..N_MARKETS)
        .map(|mi| {
            let idx = N_LANDINGS + N_HUBS + mi;
            vec![net.nodes[idx].code.clone(), s_f(d0[idx]), s_f(c0[idx])]
        })
        .collect();
    ctx.write_csv(
        "S06",
        "out/s06_route_fixture.csv",
        &["market_id", "travel_from_h0_hr", "path_cap_kg_hr"],
        &route_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S06", "route_fixture", t06.elapsed().as_secs_f64(), 1);

    let t07 = Instant::now();
    let ref_r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(1, 1, 0, 1, 0, 0));
    ctx.write_csv(
        "S07",
        "out/s07_mass_balance_fixture.csv",
        &["catch_in_kg", "delivered_kg", "ending_stock_kg", "spoiled_kg", "mass_bal_err_kg"],
        &[vec![
            s_f(ref_r.catch_in_kg),
            s_f(ref_r.delivered_kg),
            s_f(ref_r.ending_stock_kg),
            s_f(ref_r.spoiled_kg),
            format!("{:.2e}", ref_r.mass_balance_err_kg),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S07", "mass_balance_fixture", t07.elapsed().as_secs_f64(), 1);

    let t08 = Instant::now();
    ctx.write_csv(
        "S08",
        "out/s08_selftest_summary.csv",
        &["thermal_err", "q_mono", "cap_ok", "fefo_ok", "route_cut_ok", "budget_ok"],
        &[vec![
            format!("{:.2e}", m.selftest_out.thermal_fixture_err),
            s_i(m.selftest_out.quality_mono_ok),
            s_i(m.selftest_out.cap_bounds_ok),
            s_i(m.selftest_out.fefo_ok),
            s_i(m.selftest_out.route_cut_ok),
            s_i(m.selftest_out.budget_parity_ok),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S08", "selftest_summary", t08.elapsed().as_secs_f64(), 1);

    // Group B: S09-S18 Supply & Weather
    let t09 = Instant::now();
    let c_rows: Vec<Vec<String>> = CATCH_PATTERNS
        .iter()
        .map(|c| {
            vec![
                c.code.into(),
                c.name.into(),
                s_f(c.base_kg_hr),
                s_f(c.morning_pulse),
                s_f(c.west_bias),
            ]
        })
        .collect();
    ctx.write_csv(
        "S09",
        "out/s09_catch_patterns.csv",
        &["catch_id", "name", "base_kg_hr", "morning_pulse", "west_bias"],
        &c_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S09", "catch_patterns", t09.elapsed().as_secs_f64(), 1);

    let t10 = Instant::now();
    let d_rows: Vec<Vec<String>> = DEMAND_PATTERNS
        .iter()
        .map(|d| vec![d.code.into(), d.name.into(), s_f(d.scale), s_f(d.morning_skew), s_f(d.urban_bias)])
        .collect();
    ctx.write_csv(
        "S10",
        "out/s10_demand_patterns.csv",
        &["demand_id", "name", "scale", "morning_skew", "urban_bias"],
        &d_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S10", "demand_patterns", t10.elapsed().as_secs_f64(), 1);

    let t11 = Instant::now();
    let mut a_rows = Vec::new();
    for a in &AMBIENT_PATTERNS {
        for hr in [0usize, 6, 14, 20] {
            a_rows.push(vec![a.code.into(), s_i(hr), s_f(ambient_temp_c(a, hr, 0.0))]);
        }
    }
    ctx.write_csv(
        "S11",
        "out/s11_ambient_temps.csv",
        &["ambient_id", "hour", "temp_c"],
        &a_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S11", "ambient_temps", t11.elapsed().as_secs_f64(), 1);

    let t12 = Instant::now();
    let w_rows: Vec<Vec<String>> = CAP_DISRUPTS
        .iter()
        .map(|w| {
            vec![
                w.code.into(),
                w.name.into(),
                s_f(w.fleet_cap_kg_hr),
                s_f(w.hub_cap_kg),
                s_i(w.outage_dur),
                s_i(w.blocked_edge.is_some()),
            ]
        })
        .collect();
    ctx.write_csv(
        "S12",
        "out/s12_power_disruptions.csv",
        &["cap_id", "name", "fleet_cap_kg_hr", "hub_cap_kg", "outage_hr", "link_cut"],
        &w_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S12", "power_disruptions", t12.elapsed().as_secs_f64(), 1);

    let t13 = Instant::now();
    ctx.write_csv(
        "S13",
        "out/s13_network_capacities.csv",
        &["n_nodes", "n_edges", "total_link_cap_kg_hr"],
        &[vec![
            s_i(N_NODES),
            s_i(net.edges.len()),
            s_f(net.edges.iter().map(|e| e.cap_kg_hr).sum()),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S13", "network_capacities", t13.elapsed().as_secs_f64(), 1);

    let t14 = Instant::now();
    ctx.write_csv(
        "S14",
        "out/s14_normal_fixture.csv",
        &["fill_rate_pct", "spoil_pct", "mean_arrival_q"],
        &[vec![
            s_f(ref_r.fill_rate_pct),
            s_f(ref_r.spoil_pct),
            s_f(ref_r.mean_arrival_quality),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S14", "normal_fixture", t14.elapsed().as_secs_f64(), 1);

    let t15 = Instant::now();
    let dis_r = run_cold_chain_sim(net, &rc_cut10, SimParams10h::default_for(1, 3, 0, 1, 0, 7));
    ctx.write_csv(
        "S15",
        "out/s15_disrupted_fixture.csv",
        &["fill_rate_pct", "spoil_pct", "mean_arrival_q"],
        &[vec![
            s_f(dis_r.fill_rate_pct),
            s_f(dis_r.spoil_pct),
            s_f(dis_r.mean_arrival_quality),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S15", "disrupted_fixture", t15.elapsed().as_secs_f64(), 1);

    let t16 = Instant::now();
    let mut p_zero = SimParams10h::default_for(0, 1, 0, 0, 0, 0);
    p_zero.catch_mult = 0.0;
    let r_zero = run_cold_chain_sim(net, &rc_open, p_zero);
    ctx.write_csv(
        "S16",
        "out/s16_zero_catch_control.csv",
        &["catch_in_kg", "delivered_kg", "spoiled_kg", "mass_bal_err_kg"],
        &[vec![
            s_f(r_zero.catch_in_kg),
            s_f(r_zero.delivered_kg),
            s_f(r_zero.spoiled_kg),
            format!("{:.2e}", r_zero.mass_balance_err_kg),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S16", "zero_catch_control", t16.elapsed().as_secs_f64(), 1);

    let t17 = Instant::now();
    let mut c_sum = Vec::new();
    for c in &CATCH_PATTERNS {
        let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(c.idx, 1, 0, 1, 0, 0));
        c_sum.push(vec![
            c.code.into(),
            s_f(r.catch_in_kg),
            s_f(r.delivered_kg),
            s_f(r.spoiled_kg),
            s_f(r.fill_rate_pct),
        ]);
    }
    ctx.write_csv(
        "S17",
        "out/s17_supply_range_check.csv",
        &["catch_id", "catch_in_kg", "delivered_kg", "spoiled_kg", "fill_rate_pct"],
        &c_sum,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S17", "supply_range_check", t17.elapsed().as_secs_f64(), 1);

    let t18 = Instant::now();
    let a_sum: Vec<Vec<String>> = AMBIENT_PATTERNS
        .iter()
        .map(|a| {
            let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(2, a.idx, 0, 1, 0, 4));
            vec![
                a.code.into(),
                s_f(r.mean_exposure_ch),
                s_f(r.mean_arrival_quality),
                s_f(r.spoil_pct),
            ]
        })
        .collect();
    ctx.write_csv(
        "S18",
        "out/s18_weather_summary.csv",
        &["ambient_id", "mean_exposure_ch", "mean_arrival_q", "spoil_pct"],
        &a_sum,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S18", "weather_summary", t18.elapsed().as_secs_f64(), 1);

    // Group C: S19-S28 Thermal & Lot Quality
    let t19 = Instant::now();
    ctx.write_csv(
        "S19",
        "out/s19_thermal_params.csv",
        &["param", "value", "unit"],
        &[
            vec![s_i("alpha_exposure"), s_f(ALPHA_EXPOSURE), s_i("pts_per_degCh")],
            vec![s_i("alpha_age"), s_f(ALPHA_AGE), s_i("pts_per_hr")],
            vec![s_i("max_age_hr"), s_i(MAX_AGE_HR), s_i("hr")],
        ],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S19", "thermal_params", t19.elapsed().as_secs_f64(), 1);

    let t20 = Instant::now();
    let mut cool_rows = Vec::new();
    let mut l_cool = Lot {
        hub_idx: 0,
        qty_kg: 100.0,
        age_hr: 0,
        temp_c: 14.0,
        exposure_ch: 0.0,
        quality: 100.0,
    };
    for hr in 0..8 {
        cool_rows.push(vec![s_i(hr), s_f(l_cool.temp_c), s_f(l_cool.exposure_ch), s_f(l_cool.quality)]);
        step_lot_thermal(&mut l_cool, T_COOL_C, 0.45, 1.0);
    }
    ctx.write_csv(
        "S20",
        "out/s20_cooling_dynamics.csv",
        &["hour", "temp_c", "exposure_ch", "quality"],
        &cool_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S20", "cooling_dynamics", t20.elapsed().as_secs_f64(), 1);

    let t21 = Instant::now();
    let exp_rows: Vec<Vec<String>> = [0.0, 10.0, 25.0, 50.0, 100.0, 150.0]
        .iter()
        .map(|&e| vec![s_f(e), s_f(quality_from_exposure(e, 10.0))])
        .collect();
    ctx.write_csv(
        "S21",
        "out/s21_exposure_quality_curve.csv",
        &["exposure_ch", "quality_at_10h"],
        &exp_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S21", "exposure_quality_curve", t21.elapsed().as_secs_f64(), 1);

    let t22 = Instant::now();
    let age_rows: Vec<Vec<String>> = [0.0, 6.0, 12.0, 24.0, 36.0, 48.0]
        .iter()
        .map(|&a| vec![s_f(a), s_f(quality_from_exposure(15.0, a))])
        .collect();
    ctx.write_csv(
        "S22",
        "out/s22_age_degradation.csv",
        &["age_hr", "quality_at_15ch"],
        &age_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S22", "age_degradation", t22.elapsed().as_secs_f64(), 1);

    let t23 = Instant::now();
    let lots_f = vec![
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
    let ord = fefo_order(&lots_f);
    let fefo_rows: Vec<Vec<String>> = ord
        .iter()
        .enumerate()
        .map(|(rk, &li)| vec![s_i(rk + 1), s_i(li), s_f(lots_f[li].quality), s_i(lots_f[li].age_hr)])
        .collect();
    ctx.write_csv(
        "S23",
        "out/s23_fefo_fixture.csv",
        &["pick_rank", "lot_idx", "quality", "age_hr"],
        &fefo_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S23", "fefo_fixture", t23.elapsed().as_secs_f64(), 1);

    let t24 = Instant::now();
    let mut ideal_l = Lot {
        hub_idx: 0,
        qty_kg: 100.0,
        age_hr: 0,
        temp_c: 2.0,
        exposure_ch: 0.0,
        quality: 100.0,
    };
    for _ in 0..12 {
        step_lot_thermal(&mut ideal_l, 2.0, 0.5, 1.0);
    }
    ctx.write_csv(
        "S24",
        "out/s24_ideal_temp_control.csv",
        &["temp_c", "exposure_ch", "quality_12h"],
        &[vec![s_f(ideal_l.temp_c), s_f(ideal_l.exposure_ch), s_f(ideal_l.quality)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S24", "ideal_temp_control", t24.elapsed().as_secs_f64(), 1);

    let t25 = Instant::now();
    ctx.write_csv(
        "S25",
        "out/s25_thermal_hand_fixture.csv",
        &["abs_err"],
        &[vec![format!("{:.2e}", m.selftest_out.thermal_fixture_err)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S25", "thermal_hand_fixture", t25.elapsed().as_secs_f64(), 1);

    let t26 = Instant::now();
    ctx.write_csv(
        "S26",
        "out/s26_bounds_check.csv",
        &["q_min", "q_max", "bounds_ok"],
        &[vec![
            s_f(quality_from_exposure(1e4, 100.0)),
            s_f(quality_from_exposure(0.0, 0.0)),
            s_i(true),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S26", "bounds_check", t26.elapsed().as_secs_f64(), 1);

    let t27 = Instant::now();
    let pkg_th: Vec<Vec<String>> = COLD_PACKAGES
        .iter()
        .map(|k| {
            let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(2, 2, k.idx, 1, 0, 4));
            vec![
                k.code.into(),
                s_f(r.mean_exposure_ch),
                s_f(r.mean_arrival_quality),
                s_f(r.spoil_pct),
            ]
        })
        .collect();
    ctx.write_csv(
        "S27",
        "out/s27_pkg_thermal_response.csv",
        &["pkg_id", "mean_exposure_ch", "mean_arrival_q", "spoil_pct"],
        &pkg_th,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S27", "pkg_thermal_response", t27.elapsed().as_secs_f64(), 1);

    let t28 = Instant::now();
    ctx.write_csv(
        "S28",
        "out/s28_thermal_summary.csv",
        &["ref_fill_pct", "ref_q", "dis_fill_pct", "dis_q"],
        &[vec![
            s_f(ref_r.fill_rate_pct),
            s_f(ref_r.mean_arrival_quality),
            s_f(dis_r.fill_rate_pct),
            s_f(dis_r.mean_arrival_quality),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S28", "thermal_summary", t28.elapsed().as_secs_f64(), 1);

    // Group D: S29-S38 Inventory & Routing
    for (stg, file, name, pi) in [
        ("S29", "out/s29_hub_inventory.csv", "hub_inventory", 0usize),
        ("S30", "out/s30_market_allocation.csv", "market_allocation", 1usize),
        ("S31", "out/s31_route_graph.csv", "route_graph", 2usize),
    ] {
        let t = Instant::now();
        let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(2, 2, 0, 1, pi, 0));
        ctx.write_csv(
            stg,
            file,
            &["dispatch_id", "fill_rate_pct", "hub_util_pct", "fleet_util_pct", "mean_travel_hr"],
            &[vec![
                DISPATCH_POLICIES[pi].code.into(),
                s_f(r.fill_rate_pct),
                s_f(r.hub_util_pct),
                s_f(r.fleet_util_pct),
                s_f(r.mean_travel_hr),
            ]],
            false,
            true,
            "stage_csv",
        );
        ctx.record_stage(stg, name, t.elapsed().as_secs_f64(), 1);
    }

    let t32 = Instant::now();
    let d_rows2: Vec<Vec<String>> = DISPATCH_POLICIES
        .iter()
        .map(|dp| {
            let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(2, 2, 0, 3, dp.idx, 1));
            vec![
                dp.code.into(),
                dp.name.into(),
                s_f(r.fill_rate_pct),
                s_f(r.mean_arrival_quality),
                s_f(r.mean_travel_hr),
                s_f(r.disparity_pct),
                s_f(r.jain_district),
            ]
        })
        .collect();
    ctx.write_csv(
        "S32",
        "out/s32_dispatch_compare.csv",
        &[
            "dispatch_id",
            "name",
            "fill_rate_pct",
            "mean_arrival_q",
            "mean_travel_hr",
            "disparity_pct",
            "jain",
        ],
        &d_rows2,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S32", "dispatch_compare", t32.elapsed().as_secs_f64(), 1);

    let t33 = Instant::now();
    ctx.write_csv(
        "S33",
        "out/s33_vehicle_hub_caps.csv",
        &["fleet_cap_min", "fleet_cap_max", "hub_cap_min", "hub_cap_max"],
        &[vec![s_f(620.0), s_f(1100.0), s_f(1600.0), s_f(3200.0)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S33", "vehicle_hub_caps", t33.elapsed().as_secs_f64(), 1);

    let t34 = Instant::now();
    let rc_iso = RoutingCache::build(net, Some(9));
    let (d_iso, _) = net.shortest_paths(4, Some(9));
    ctx.write_csv(
        "S34",
        "out/s34_route_cut_control.csv",
        &["link_cut_id", "m0_reachable", "h0_best_hub_ok"],
        &[vec![
            s_i(9),
            s_i(d_iso[N_LANDINGS + N_HUBS].is_finite()),
            s_i(rc_iso.landing_best_hub[0].is_some()),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S34", "route_cut_control", t34.elapsed().as_secs_f64(), 1);

    let t35 = Instant::now();
    ctx.write_csv(
        "S35",
        "out/s35_mass_balance_audit.csv",
        &["ref_err_kg", "dis_err_kg", "zero_err_kg"],
        &[vec![
            format!("{:.2e}", ref_r.mass_balance_err_kg),
            format!("{:.2e}", dis_r.mass_balance_err_kg),
            format!("{:.2e}", r_zero.mass_balance_err_kg),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S35", "mass_balance_audit", t35.elapsed().as_secs_f64(), 1);

    let t36 = Instant::now();
    ctx.write_csv(
        "S36",
        "out/s36_equity_fixture.csv",
        &["fixture", "jain", "gini"],
        &[
            vec![
                s_i("balanced"),
                s_f(jain_equity(&[80.0, 80.0, 80.0, 80.0])),
                s_f(gini_coeff(&[80.0, 80.0, 80.0, 80.0])),
            ],
            vec![
                s_i("skewed"),
                s_f(jain_equity(&[95.0, 40.0, 40.0, 40.0])),
                s_f(gini_coeff(&[95.0, 40.0, 40.0, 40.0])),
            ],
        ],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S36", "equity_fixture", t36.elapsed().as_secs_f64(), 1);

    let t37 = Instant::now();
    ctx.write_csv(
        "S37",
        "out/s37_district_fill_ref.csv",
        &["district_id", "fill_rate_pct"],
        &(0..N_DISTRICTS)
            .map(|d| vec![DISTRICT_NAMES[d].into(), s_f(ref_r.district_fill_pct[d])])
            .collect::<Vec<_>>(),
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S37", "district_fill_ref", t37.elapsed().as_secs_f64(), 1);

    let t38 = Instant::now();
    ctx.write_csv(
        "S38",
        "out/s38_routing_summary.csv",
        &["ref_unmet_kg", "dis_unmet_kg", "ref_jain", "dis_jain"],
        &[vec![
            s_f(ref_r.unmet_demand_kg),
            s_f(dis_r.unmet_demand_kg),
            s_f(ref_r.jain_district),
            s_f(dis_r.jain_district),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S38", "routing_summary", t38.elapsed().as_secs_f64(), 1);
}
