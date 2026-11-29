//! Stages S01-S38 (Groups A-D): Foundations, Shaking, Fragility, and Service Dependencies.

use std::time::Instant;

use crate::cascade::eval_services;
use crate::city::{CityLifeline, CompKind, Layer};
use crate::config::{
    CITY_SIZE_M, DEP_CONFIGS, DISTRICT_NAMES, EQUAL_BUDGET_CAP, N_DISTRICTS, N_FACILITIES, N_POWER_NODES, N_ROAD_NODES, N_STEPS,
    N_TOTAL_NODES, N_WATER_NODES, QUAKES, RETROFITS, SOILS, STEP_HOURS,
};
use crate::hazard::{fragility_prob, sample_damage, shaking_intensity};
use crate::io::{RunContext, SharedMetrics10g};
use crate::rng::derive_seed;
use crate::selftest::SelftestOutcome;
use crate::stats::{gini_coeff, jain_equity};

fn s_f(v: f64) -> String {
    format!("{v:.6}")
}

fn s_i<T: std::fmt::Display>(v: T) -> String {
    format!("{v}")
}

pub fn run_groups_ad(ctx: &mut RunContext, city: &CityLifeline, m: &mut SharedMetrics10g, st_out: SelftestOutcome) {
    m.selftest_out = st_out;

    // Group A: S01-S08 Foundations
    let t01 = Instant::now();
    ctx.write_csv(
        "S01",
        "out/s01_config_units.csv",
        &["param", "value", "unit"],
        &[
            vec![s_i("city_size_m"), s_f(CITY_SIZE_M), s_i("m")],
            vec![s_i("total_nodes"), s_i(N_TOTAL_NODES), s_i("nodes")],
            vec![s_i("total_edges"), s_i(city.edges.len()), s_i("edges")],
            vec![s_i("facilities"), s_i(N_FACILITIES), s_i("sites")],
            vec![s_i("districts"), s_i(N_DISTRICTS), s_i("districts")],
            vec![s_i("recovery_steps"), s_i(N_STEPS), s_i("steps_2h")],
            vec![s_i("step_hours"), s_f(STEP_HOURS), s_i("hours")],
            vec![s_i("equal_budget_cap"), s_f(EQUAL_BUDGET_CAP), s_i("cost_units")],
        ],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S01", "config_units", t01.elapsed().as_secs_f64(), 1);

    let t02 = Instant::now();
    let seed_rows: Vec<Vec<String>> = [1u64, 21, 22, 41, 49, 51, 64]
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
    let mut node_rows = Vec::with_capacity(city.nodes.len());
    for n in &city.nodes {
        let l_str = match n.layer {
            Layer::Road => "road",
            Layer::Power => "power",
            Layer::Water => "water",
            Layer::Facility => "facility",
        };
        node_rows.push(vec![
            n.code.clone(),
            l_str.to_string(),
            DISTRICT_NAMES[n.district].to_string(),
            s_f(n.x),
            s_f(n.y),
            s_f(n.weight),
            s_i(n.base_repair_steps),
        ]);
    }
    ctx.write_csv(
        "S03",
        "out/s03_nodes_and_edges.csv",
        &["node_id", "layer", "district", "x_m", "y_m", "weight", "repair_steps"],
        &node_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S03", "nodes_and_edges", t03.elapsed().as_secs_f64(), 1);

    let t04 = Instant::now();
    let f_off = N_ROAD_NODES + N_POWER_NODES + N_WATER_NODES;
    let fac_rows: Vec<Vec<String>> = (0..N_FACILITIES)
        .map(|fi| {
            let n = &city.nodes[f_off + fi];
            vec![
                n.code.clone(),
                DISTRICT_NAMES[n.district].to_string(),
                s_f(n.x),
                s_f(n.y),
                s_f(n.weight),
                format!("RN{:02}", city.fac_road_node[fi]),
                format!("PN{:02}", city.fac_power_node[fi]),
                format!("WN{:02}", city.fac_water_node[fi]),
            ]
        })
        .collect();
    ctx.write_csv(
        "S04",
        "out/s04_facilities_districts.csv",
        &[
            "fac_id",
            "district",
            "x_m",
            "y_m",
            "weight",
            "road_node",
            "power_node",
            "water_node",
        ],
        &fac_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S04", "facilities_districts", t04.elapsed().as_secs_f64(), 1);

    let t05 = Instant::now();
    let sch_rows: Vec<Vec<String>> = crate::scenario::SCENARIO_HEADERS
        .iter()
        .enumerate()
        .map(|(i, &h)| vec![s_i(i + 1), h.to_string(), "scenario_csv".to_string()])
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
    let intact_n = vec![false; city.nodes.len()];
    let intact_e = vec![false; city.edges.len()];
    let svc_intact = eval_services(city, &intact_n, &intact_e, &DEP_CONFIGS[0]);
    ctx.write_csv(
        "S06",
        "out/s06_graph_fixture.csv",
        &["case_id", "road_access_pct", "power_avail_pct", "water_avail_pct", "active_fac"],
        &[vec![
            s_i("intact_city"),
            s_f(svc_intact.road_access_pct),
            s_f(svc_intact.power_avail_pct),
            s_f(svc_intact.water_avail_pct),
            s_i(svc_intact.active_fac_count),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S06", "graph_fixture", t06.elapsed().as_secs_f64(), 1);

    let t07 = Instant::now();
    let mut no_pow = intact_n.clone();
    no_pow[N_ROAD_NODES] = true;
    no_pow[N_ROAD_NODES + 10] = true;
    let svc_nopow = eval_services(city, &no_pow, &intact_e, &DEP_CONFIGS[0]);
    let svc_loose = eval_services(city, &no_pow, &intact_e, &DEP_CONFIGS[3]);
    ctx.write_csv(
        "S07",
        "out/s07_dependency_fixture.csv",
        &["dep_id", "power_avail_pct", "water_avail_pct", "active_fac"],
        &[
            vec![
                s_i("D0_power_off"),
                s_f(svc_nopow.power_avail_pct),
                s_f(svc_nopow.water_avail_pct),
                s_i(svc_nopow.active_fac_count),
            ],
            vec![
                s_i("D3_power_off"),
                s_f(svc_loose.power_avail_pct),
                s_f(svc_loose.water_avail_pct),
                s_i(svc_loose.active_fac_count),
            ],
        ],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S07", "dependency_fixture", t07.elapsed().as_secs_f64(), 1);

    let t08 = Instant::now();
    ctx.write_csv(
        "S08",
        "out/s08_selftest_summary.csv",
        &["hazard_err", "frag_mono", "zero_fails", "graph_ok", "dep_ok", "budget_ok"],
        &[vec![
            format!("{:.2e}", m.selftest_out.hazard_err),
            s_i(m.selftest_out.frag_mono_ok),
            s_i(m.selftest_out.zero_quake_fails),
            s_i(m.selftest_out.graph_fixture_ok),
            s_i(m.selftest_out.dep_power_off_ok),
            s_i(m.selftest_out.budget_parity_ok),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S08", "selftest_summary", t08.elapsed().as_secs_f64(), 1);

    // Group B: S09-S18 Shaking Hazard Field
    let t09 = Instant::now();
    let q_rows: Vec<Vec<String>> = QUAKES
        .iter()
        .map(|q| {
            vec![
                q.code.to_string(),
                q.name.to_string(),
                s_f(q.epi_x),
                s_f(q.epi_y),
                s_f(q.i0),
                s_f(q.r_char),
                s_f(q.dir_gain),
            ]
        })
        .collect();
    ctx.write_csv(
        "S09",
        "out/s09_quake_sources.csv",
        &["quake_id", "name", "epi_x_m", "epi_y_m", "i0", "r_char_m", "dir_gain"],
        &q_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S09", "quake_sources", t09.elapsed().as_secs_f64(), 1);

    let t10 = Instant::now();
    let mut dist_rows = Vec::new();
    for fi in 0..N_FACILITIES {
        let n = &city.nodes[f_off + fi];
        let d_q1 = ((n.x - QUAKES[1].epi_x).powi(2) + (n.y - QUAKES[1].epi_y).powi(2)).sqrt();
        let d_q4 = ((n.x - QUAKES[4].epi_x).powi(2) + (n.y - QUAKES[4].epi_y).powi(2)).sqrt();
        dist_rows.push(vec![n.code.clone(), DISTRICT_NAMES[n.district].to_string(), s_f(d_q1), s_f(d_q4)]);
    }
    ctx.write_csv(
        "S10",
        "out/s10_source_distances.csv",
        &["fac_id", "district", "dist_q1_m", "dist_q4_m"],
        &dist_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S10", "source_distances", t10.elapsed().as_secs_f64(), 1);

    let t11 = Instant::now();
    let i_rows: Vec<Vec<String>> = QUAKES
        .iter()
        .map(|q| {
            let mut sum = 0.0;
            let mut mx = 0.0;
            for n in &city.nodes {
                let inten = shaking_intensity(n.x, n.y, q, &SOILS[1]);
                sum += inten;
                if inten > mx {
                    mx = inten;
                }
            }
            vec![q.code.to_string(), s_f(sum / (city.nodes.len() as f64)), s_f(mx)]
        })
        .collect();
    ctx.write_csv(
        "S11",
        "out/s11_intensity_summary.csv",
        &["quake_id", "mean_intensity", "max_intensity"],
        &i_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S11", "intensity_summary", t11.elapsed().as_secs_f64(), 1);

    let t12 = Instant::now();
    let g_rows: Vec<Vec<String>> = SOILS
        .iter()
        .map(|g| {
            let i_sw = shaking_intensity(420.0, 420.0, &QUAKES[1], g);
            let i_ne = shaking_intensity(2040.0, 1520.0, &QUAKES[1], g);
            vec![
                g.code.to_string(),
                g.name.to_string(),
                s_f(g.amp_base),
                s_f(g.soft_basin_bonus),
                s_f(i_sw),
                s_f(i_ne),
            ]
        })
        .collect();
    ctx.write_csv(
        "S12",
        "out/s12_soil_conditions.csv",
        &["soil_id", "name", "amp_base", "basin_bonus", "i_sw", "i_ne"],
        &g_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S12", "soil_conditions", t12.elapsed().as_secs_f64(), 1);

    let t13 = Instant::now();
    let mut fld_rows = Vec::new();
    let mut range_viol = 0usize;
    for q in &QUAKES {
        for g in &SOILS {
            for fi in 0..N_FACILITIES {
                let n = &city.nodes[f_off + fi];
                let inten = shaking_intensity(n.x, n.y, q, g);
                if inten.is_nan() || inten.is_infinite() || inten < 0.0 {
                    range_viol += 1;
                }
                if q.idx == 1 && g.idx == 2 {
                    fld_rows.push(vec![n.code.clone(), DISTRICT_NAMES[n.district].to_string(), s_f(inten)]);
                }
            }
        }
    }
    m.hazard_range_viol = range_viol;
    ctx.write_csv(
        "S13",
        "out/s13_shaking_field_q1_g2.csv",
        &["fac_id", "district", "intensity"],
        &fld_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S13", "shaking_field", t13.elapsed().as_secs_f64(), 1);

    let t14 = Instant::now();
    ctx.write_csv(
        "S14",
        "out/s14_hazard_range_check.csv",
        &["range_viol", "checked_points"],
        &[vec![s_i(range_viol), s_i(QUAKES.len() * SOILS.len() * N_FACILITIES)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S14", "hazard_range_check", t14.elapsed().as_secs_f64(), 1);

    let t15 = Instant::now();
    let i_cen = shaking_intensity(1200.0, 1200.0, &QUAKES[1], &SOILS[0]);
    ctx.write_csv(
        "S15",
        "out/s15_central_source_fixture.csv",
        &["x_m", "y_m", "measured_i", "expected_i", "abs_err"],
        &[vec![
            s_f(1200.0),
            s_f(1200.0),
            s_f(i_cen),
            s_f(QUAKES[1].i0 * SOILS[0].amp_base),
            s_f((i_cen - QUAKES[1].i0 * SOILS[0].amp_base).abs()),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S15", "central_source_fixture", t15.elapsed().as_secs_f64(), 1);

    let t16 = Instant::now();
    let i_near = shaking_intensity(1200.0, 1200.0, &QUAKES[1], &SOILS[1]);
    let i_far = shaking_intensity(2350.0, 2350.0, &QUAKES[1], &SOILS[1]);
    ctx.write_csv(
        "S16",
        "out/s16_far_field_fixture.csv",
        &["i_near", "i_far", "far_lt_near"],
        &[vec![s_f(i_near), s_f(i_far), s_i(i_far < i_near)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S16", "far_field_fixture", t16.elapsed().as_secs_f64(), 1);

    let t17 = Instant::now();
    let mut q0 = QUAKES[0];
    q0.i0 = 0.0;
    let d0 = sample_damage(city, &q0, &SOILS[0], &RETROFITS[0], 777);
    ctx.write_csv(
        "S17",
        "out/s17_zero_shaking_control.csv",
        &[
            "mean_intensity",
            "road_fail_pct",
            "power_fail_pct",
            "water_fail_pct",
            "fac_fail_pct",
        ],
        &[vec![
            s_f(d0.mean_intensity),
            s_f(d0.road_fail_pct),
            s_f(d0.power_fail_pct),
            s_f(d0.water_fail_pct),
            s_f(d0.fac_fail_pct),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S17", "zero_shaking_control", t17.elapsed().as_secs_f64(), 1);

    let t18 = Instant::now();
    let mut h_sum = Vec::new();
    for q in &QUAKES {
        let dmg = sample_damage(city, q, &SOILS[2], &RETROFITS[0], derive_seed(18, q.idx as u64));
        h_sum.push(vec![
            q.code.to_string(),
            s_f(dmg.mean_intensity),
            s_f(dmg.max_intensity),
            s_f(dmg.road_fail_pct),
            s_f(dmg.fac_fail_pct),
        ]);
    }
    ctx.write_csv(
        "S18",
        "out/s18_hazard_summary.csv",
        &["quake_id", "mean_i", "max_i", "road_fail_pct", "fac_fail_pct"],
        &h_sum,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S18", "hazard_summary", t18.elapsed().as_secs_f64(), 1);

    // Group C: S19-S28 Fragility & Failure Sampling
    let t19 = Instant::now();
    let kinds = [
        ("RoadNode", CompKind::RoadNode),
        ("RoadBridge", CompKind::RoadBridge),
        ("PowerPlant", CompKind::PowerPlant),
        ("PowerSub", CompKind::PowerSub),
        ("PowerLine", CompKind::PowerLine),
        ("WaterPlant", CompKind::WaterPlant),
        ("WaterNode", CompKind::WaterNode),
        ("WaterPipe", CompKind::WaterPipe),
        ("FacilityCritical", CompKind::FacilityCritical),
    ];
    let c_rows: Vec<Vec<String>> = kinds
        .iter()
        .map(|&(name, k)| {
            vec![
                name.to_string(),
                s_f(fragility_prob(0.4, k, &RETROFITS[0])),
                s_f(fragility_prob(0.7, k, &RETROFITS[0])),
                s_f(fragility_prob(0.7, k, &RETROFITS[4])),
            ]
        })
        .collect();
    ctx.write_csv(
        "S19",
        "out/s19_component_types.csv",
        &["comp_type", "p_i04_r0", "p_i07_r0", "p_i07_r4"],
        &c_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S19", "component_types", t19.elapsed().as_secs_f64(), 1);

    let t20 = Instant::now();
    let f_rows: Vec<Vec<String>> = [0.0, 0.2, 0.4, 0.55, 0.7, 0.9, 1.1]
        .iter()
        .map(|&inten| {
            vec![
                s_f(inten),
                s_f(fragility_prob(inten, CompKind::RoadBridge, &RETROFITS[0])),
                s_f(fragility_prob(inten, CompKind::PowerSub, &RETROFITS[0])),
                s_f(fragility_prob(inten, CompKind::FacilityCritical, &RETROFITS[0])),
            ]
        })
        .collect();
    ctx.write_csv(
        "S20",
        "out/s20_fragility_curves.csv",
        &["intensity", "p_bridge", "p_powersub", "p_facility"],
        &f_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S20", "fragility_curves", t20.elapsed().as_secs_f64(), 1);

    let t21 = Instant::now();
    let dmg_sample = sample_damage(city, &QUAKES[6], &SOILS[2], &RETROFITS[0], 20261129);
    ctx.write_csv(
        "S21",
        "out/s21_failure_sample.csv",
        &["road_fail_pct", "power_fail_pct", "water_fail_pct", "fac_fail_pct"],
        &[vec![
            s_f(dmg_sample.road_fail_pct),
            s_f(dmg_sample.power_fail_pct),
            s_f(dmg_sample.water_fail_pct),
            s_f(dmg_sample.fac_fail_pct),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S21", "failure_sample", t21.elapsed().as_secs_f64(), 1);

    let t22 = Instant::now();
    let dmg_rep = sample_damage(city, &QUAKES[6], &SOILS[2], &RETROFITS[0], 20261129);
    let same_rep = dmg_sample.node_failed == dmg_rep.node_failed && dmg_sample.edge_failed == dmg_rep.edge_failed;
    ctx.write_csv(
        "S22",
        "out/s22_repeat_seed_check.csv",
        &["seed", "identical_nodes_edges"],
        &[vec![s_i(20261129), s_i(same_rep)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S22", "repeat_seed_check", t22.elapsed().as_secs_f64(), 1);

    let t23 = Instant::now();
    let dmg_r1 = sample_damage(city, &QUAKES[6], &SOILS[2], &RETROFITS[1], 20261129);
    ctx.write_csv(
        "S23",
        "out/s23_crn_failure_compare.csv",
        &["retrofit_id", "fac_fail_pct", "road_fail_pct"],
        &[
            vec![s_i("R0"), s_f(dmg_sample.fac_fail_pct), s_f(dmg_sample.road_fail_pct)],
            vec![s_i("R1"), s_f(dmg_r1.fac_fail_pct), s_f(dmg_r1.road_fail_pct)],
        ],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S23", "crn_failure_compare", t23.elapsed().as_secs_f64(), 1);

    let t24 = Instant::now();
    let l_rows: Vec<Vec<String>> = RETROFITS
        .iter()
        .map(|r| {
            let d = sample_damage(city, &QUAKES[6], &SOILS[2], r, 20261129);
            vec![
                r.code.to_string(),
                s_f(d.road_fail_pct),
                s_f(d.power_fail_pct),
                s_f(d.water_fail_pct),
                s_f(d.fac_fail_pct),
            ]
        })
        .collect();
    ctx.write_csv(
        "S24",
        "out/s24_layer_failure_counts.csv",
        &["retrofit_id", "road_fail_pct", "power_fail_pct", "water_fail_pct", "fac_fail_pct"],
        &l_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S24", "layer_failure_counts", t24.elapsed().as_secs_f64(), 1);

    let t25 = Instant::now();
    let mut dist_fail_rows = Vec::new();
    for d in 0..N_DISTRICTS {
        let mut tot = 0usize;
        let mut fl = 0usize;
        for (ni, n) in city.nodes.iter().enumerate() {
            if n.district == d {
                tot += 1;
                if dmg_sample.node_failed[ni] {
                    fl += 1;
                }
            }
        }
        dist_fail_rows.push(vec![
            DISTRICT_NAMES[d].to_string(),
            s_i(fl),
            s_i(tot),
            s_f(100.0 * (fl as f64) / (tot as f64)),
        ]);
    }
    ctx.write_csv(
        "S25",
        "out/s25_district_failures.csv",
        &["district_id", "failed_nodes", "total_nodes", "fail_pct"],
        &dist_fail_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S25", "district_failures", t25.elapsed().as_secs_f64(), 1);

    let t26 = Instant::now();
    let p_zero = fragility_prob(0.0, CompKind::FacilityCritical, &RETROFITS[0]);
    let p_ext = fragility_prob(10.0, CompKind::FacilityCritical, &RETROFITS[0]);
    ctx.write_csv(
        "S26",
        "out/s26_prob_bounds_control.csv",
        &["p_zero_shaking", "p_extreme_shaking", "bounds_ok"],
        &[vec![s_f(p_zero), s_f(p_ext), s_i(p_zero == 0.0 && p_ext <= 1.0)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S26", "prob_bounds_control", t26.elapsed().as_secs_f64(), 1);

    let t27 = Instant::now();
    ctx.write_csv(
        "S27",
        "out/s27_failure_audit.csv",
        &["total_nodes", "total_edges", "sample_failed_nodes", "sample_failed_edges"],
        &[vec![
            s_i(city.nodes.len()),
            s_i(city.edges.len()),
            s_i(dmg_sample.node_failed.iter().filter(|&&x| x).count()),
            s_i(dmg_sample.edge_failed.iter().filter(|&&x| x).count()),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S27", "failure_audit", t27.elapsed().as_secs_f64(), 1);

    let t28 = Instant::now();
    ctx.write_csv(
        "S28",
        "out/s28_fragility_summary.csv",
        &["q_ref", "soil_ref", "mean_i", "road_fail_pct", "fac_fail_pct"],
        &[vec![
            s_i("Q6"),
            s_i("G2"),
            s_f(dmg_sample.mean_intensity),
            s_f(dmg_sample.road_fail_pct),
            s_f(dmg_sample.fac_fail_pct),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S28", "fragility_summary", t28.elapsed().as_secs_f64(), 1);

    // Group D: S29-S38 Service Dependencies
    let t29 = Instant::now();
    let svc_s = eval_services(city, &dmg_sample.node_failed, &dmg_sample.edge_failed, &DEP_CONFIGS[0]);
    ctx.write_csv(
        "S29",
        "out/s29_road_status.csv",
        &["road_access_pct", "reachable_nodes"],
        &[vec![
            s_f(svc_s.road_access_pct),
            s_i(svc_s.road_reach.iter().filter(|&&x| x).count()),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S29", "road_status", t29.elapsed().as_secs_f64(), 1);

    let t30 = Instant::now();
    ctx.write_csv(
        "S30",
        "out/s30_power_status.csv",
        &["power_avail_pct", "powered_nodes"],
        &[vec![s_f(svc_s.power_avail_pct), s_i(svc_s.power_ok.iter().filter(|&&x| x).count())]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S30", "power_status", t30.elapsed().as_secs_f64(), 1);

    let t31 = Instant::now();
    ctx.write_csv(
        "S31",
        "out/s31_water_status.csv",
        &["water_avail_pct", "watered_nodes"],
        &[vec![s_f(svc_s.water_avail_pct), s_i(svc_s.water_ok.iter().filter(|&&x| x).count())]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S31", "water_status", t31.elapsed().as_secs_f64(), 1);

    let t32 = Instant::now();
    ctx.write_csv(
        "S32",
        "out/s32_facility_status.csv",
        &["active_fac", "active_weight_frac"],
        &[vec![s_i(svc_s.active_fac_count), s_f(svc_s.active_weight_frac)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S32", "facility_status", t32.elapsed().as_secs_f64(), 1);

    let t33 = Instant::now();
    let dep_rows: Vec<Vec<String>> = DEP_CONFIGS
        .iter()
        .map(|d| {
            let sv = eval_services(city, &dmg_sample.node_failed, &dmg_sample.edge_failed, d);
            vec![
                d.code.to_string(),
                d.name.to_string(),
                s_f(sv.road_access_pct),
                s_f(sv.power_avail_pct),
                s_f(sv.water_avail_pct),
                s_i(sv.active_fac_count),
            ]
        })
        .collect();
    ctx.write_csv(
        "S33",
        "out/s33_dependency_propagation.csv",
        &["dep_id", "name", "road_pct", "power_pct", "water_pct", "active_fac"],
        &dep_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S33", "dependency_propagation", t33.elapsed().as_secs_f64(), 1);

    let t34 = Instant::now();
    let mut dep_viol = 0usize;
    for d in &DEP_CONFIGS {
        let sv = eval_services(city, &dmg_sample.node_failed, &dmg_sample.edge_failed, d);
        for fi in 0..N_FACILITIES {
            if sv.fac_active[fi] {
                if d.fac_needs_power && !sv.power_ok[city.fac_power_node[fi]] {
                    dep_viol += 1;
                }
                if d.fac_needs_water && !sv.water_ok[city.fac_water_node[fi]] {
                    dep_viol += 1;
                }
                if d.fac_needs_road && !sv.road_reach[city.fac_road_node[fi]] {
                    dep_viol += 1;
                }
            }
        }
    }
    m.dep_viol = dep_viol;
    ctx.write_csv(
        "S34",
        "out/s34_dependency_validation.csv",
        &["acyclic_dag_order", "dep_viol"],
        &[vec![s_i("road_power_to_water_to_fac"), s_i(dep_viol)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S34", "dependency_validation", t34.elapsed().as_secs_f64(), 1);

    let t35 = Instant::now();
    ctx.write_csv(
        "S35",
        "out/s35_power_outage_fixture.csv",
        &["dep_id", "active_fac_when_power_off"],
        &[vec![s_i("D0"), s_i(svc_nopow.active_fac_count)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S35", "power_outage_fixture", t35.elapsed().as_secs_f64(), 1);

    let t36 = Instant::now();
    let mut cut_e = intact_e.clone();
    for eid in 0..24 {
        cut_e[eid] = true;
    }
    let svc_cut_all = eval_services(city, &intact_n, &cut_e, &DEP_CONFIGS[0]);
    ctx.write_csv(
        "S36",
        "out/s36_road_cut_fixture.csv",
        &["road_access_pct", "active_fac_when_roads_cut"],
        &[vec![s_f(svc_cut_all.road_access_pct), s_i(svc_cut_all.active_fac_count)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S36", "road_cut_fixture", t36.elapsed().as_secs_f64(), 1);

    let t37 = Instant::now();
    let all_down_n = vec![true; city.nodes.len()];
    let svc_zero = eval_services(city, &all_down_n, &intact_e, &DEP_CONFIGS[0]);
    ctx.write_csv(
        "S37",
        "out/s37_zero_service_control.csv",
        &["active_fac", "road_pct", "power_pct", "water_pct"],
        &[vec![
            s_i(svc_zero.active_fac_count),
            s_f(svc_zero.road_access_pct),
            s_f(svc_zero.power_avail_pct),
            s_f(svc_zero.water_avail_pct),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S37", "zero_service_control", t37.elapsed().as_secs_f64(), 1);

    let t38 = Instant::now();
    let j_eq = jain_equity(&[10.0, 10.0, 10.0, 10.0]);
    let g_eq = gini_coeff(&[10.0, 10.0, 10.0, 10.0]);
    ctx.write_csv(
        "S38",
        "out/s38_cascade_summary.csv",
        &["q6_g2_d0_active_fac", "q6_g2_d3_active_fac", "fixture_jain", "fixture_gini"],
        &[vec![
            s_i(svc_s.active_fac_count),
            s_i(eval_services(city, &dmg_sample.node_failed, &dmg_sample.edge_failed, &DEP_CONFIGS[3]).active_fac_count),
            s_f(j_eq),
            s_f(g_eq),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S38", "cascade_summary", t38.elapsed().as_secs_f64(), 1);
}
