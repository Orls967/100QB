use crate::model::ScenarioRow;
use crate::scenarios::{NUM_POLICIES, POLICY_NAMES};

#[derive(Clone, Debug)]
pub struct PolicyCrnSummary {
    pub policy_id: usize,
    pub policy_name: &'static str,
    pub n: usize,
    pub mean_flood_exceedance: f64,
    pub mean_depth_deficit: f64,
    pub mean_deposited_load: f64,
    pub mean_exported_load: f64,
    pub mean_downstream_dep: f64,
    pub mean_dredged_spoil: f64,
    pub mean_disposed_spoil: f64,
    pub mean_habitat_disturbance: f64,
    pub mean_spoil_handling_cost: f64,
    pub mean_navigation_delay: f64,
    pub mean_dredging_fund_ratio: f64,
    pub mean_median_recovery_tick: f64,
    pub mean_levy_burden: f64,
    pub se_flood: f64,
    pub ci95_low: f64,
    pub ci95_high: f64,
    pub t_stat_vs_control: f64,
    pub cohens_d_vs_control: f64,
    pub vacuous: bool,
}

#[derive(Clone, Debug)]
pub struct HypothesisCheck {
    pub id: &'static str,
    pub description: &'static str,
    pub passed: bool,
    pub metric_a_pct_change: f64,
    pub metric_b_pct_change: f64,
    pub t_a: f64,
    pub t_b: f64,
    pub d_a: f64,
    pub d_b: f64,
    pub falsifier: &'static str,
    pub vacuous: bool,
}

#[derive(Clone, Debug)]
pub struct InteractionCheck {
    pub name: &'static str,
    pub pol1_effect: f64,
    pub pol2_effect: f64,
    pub pol8_effect: f64,
    pub expected_additive: f64,
    pub interaction_gap: f64,
}

#[derive(Clone, Debug)]
pub struct PlaceboCheck {
    pub mean_diff: f64,
    pub se: f64,
    pub t_stat: f64,
    pub significant: bool,
    pub zero_label_bitwise_equal: bool,
}

fn mean_std(vals: &[f64]) -> (f64, f64) {
    if vals.is_empty() {
        return (0.0, 0.0);
    }
    let n = vals.len() as f64;
    let mean = vals.iter().sum::<f64>() / n;
    if vals.len() < 2 {
        return (mean, 0.0);
    }
    let var = vals.iter().map(|v| (v - mean) * (v - mean)).sum::<f64>() / (n - 1.0);
    (mean, var.sqrt())
}

fn paired_stats(ctrl: &[f64], treat: &[f64]) -> (f64, f64, f64, f64) {
    let n = ctrl.len().min(treat.len());
    if n < 2 {
        return (0.0, 1e-6, 0.0, 0.0);
    }
    let diffs: Vec<f64> = (0..n).map(|i| treat[i] - ctrl[i]).collect();
    let (md, sd) = mean_std(&diffs);
    let se = (sd / (n as f64).sqrt()).max(1e-6);
    let t = md / se;
    let (_, sc) = mean_std(ctrl);
    let (_, st) = mean_std(treat);
    let pooled = ((sc * sc + st * st) * 0.5).sqrt().max(1e-6);
    let d = md / pooled;
    (md, se, t, d)
}

pub fn count_constant_columns(rows: &[ScenarioRow]) -> usize {
    if rows.len() < 2 {
        return 0;
    }
    let extractors: [fn(&ScenarioRow) -> f64; 14] = [
        |r| r.flood_stage_exceedance_tick,
        |r| r.channel_depth_deficit_unit,
        |r| r.deposited_load_unit,
        |r| r.exported_load_unit,
        |r| r.downstream_deposition_unit,
        |r| r.dredged_spoil_unit,
        |r| r.disposed_spoil_unit,
        |r| r.habitat_disturbance_unit,
        |r| r.spoil_handling_cost_unit,
        |r| r.navigation_delay_tick,
        |r| r.dredging_fund_ratio,
        |r| r.median_recovery_tick,
        |r| r.levy_burden_index,
        |r| r.pair_flux_index,
    ];
    let mut const_cnt = 0usize;
    for f in extractors {
        let first = f(&rows[0]);
        let mut all_eq = true;
        for r in &rows[1..] {
            if (f(r) - first).abs() > 1e-12 {
                all_eq = false;
                break;
            }
        }
        if all_eq {
            const_cnt += 1;
        }
    }
    const_cnt
}

pub fn compute_policy_crn(rows: &[ScenarioRow]) -> Vec<PolicyCrnSummary> {
    let mut by_pol: Vec<Vec<&ScenarioRow>> = vec![Vec::new(); NUM_POLICIES];
    for r in rows {
        by_pol[r.policy].push(r);
    }
    let ctrl_flood: Vec<f64> = by_pol[0]
        .iter()
        .map(|r| r.flood_stage_exceedance_tick)
        .collect();

    let mut out = Vec::with_capacity(NUM_POLICIES);
    for pid in 0..NUM_POLICIES {
        let grp = &by_pol[pid];
        let n = grp.len().max(1) as f64;
        let mean_flood = grp.iter().map(|r| r.flood_stage_exceedance_tick).sum::<f64>() / n;
        let mean_depth = grp.iter().map(|r| r.channel_depth_deficit_unit).sum::<f64>() / n;
        let mean_dep = grp.iter().map(|r| r.deposited_load_unit).sum::<f64>() / n;
        let mean_exp = grp.iter().map(|r| r.exported_load_unit).sum::<f64>() / n;
        let mean_ds = grp.iter().map(|r| r.downstream_deposition_unit).sum::<f64>() / n;
        let mean_dr = grp.iter().map(|r| r.dredged_spoil_unit).sum::<f64>() / n;
        let mean_disp = grp.iter().map(|r| r.disposed_spoil_unit).sum::<f64>() / n;
        let mean_hab = grp.iter().map(|r| r.habitat_disturbance_unit).sum::<f64>() / n;
        let mean_cost = grp.iter().map(|r| r.spoil_handling_cost_unit).sum::<f64>() / n;
        let mean_nav = grp.iter().map(|r| r.navigation_delay_tick).sum::<f64>() / n;
        let mean_fr = grp.iter().map(|r| r.dredging_fund_ratio).sum::<f64>() / n;
        let mean_rec = grp.iter().map(|r| r.median_recovery_tick).sum::<f64>() / n;
        let mean_levy = grp.iter().map(|r| r.levy_burden_index).sum::<f64>() / n;

        let flood_vals: Vec<f64> = grp.iter().map(|r| r.flood_stage_exceedance_tick).collect();
        let (_, se, t, d) = if pid == 0 {
            (0.0, 1e-6, 0.0, 0.0)
        } else {
            paired_stats(&ctrl_flood, &flood_vals)
        };
        let vacuous = t.abs() > 1e3 || d.abs() > 50.0;
        out.push(PolicyCrnSummary {
            policy_id: pid,
            policy_name: POLICY_NAMES[pid],
            n: grp.len(),
            mean_flood_exceedance: mean_flood,
            mean_depth_deficit: mean_depth,
            mean_deposited_load: mean_dep,
            mean_exported_load: mean_exp,
            mean_downstream_dep: mean_ds,
            mean_dredged_spoil: mean_dr,
            mean_disposed_spoil: mean_disp,
            mean_habitat_disturbance: mean_hab,
            mean_spoil_handling_cost: mean_cost,
            mean_navigation_delay: mean_nav,
            mean_dredging_fund_ratio: mean_fr,
            mean_median_recovery_tick: mean_rec,
            mean_levy_burden: mean_levy,
            se_flood: se,
            ci95_low: mean_flood - 1.96 * se,
            ci95_high: mean_flood + 1.96 * se,
            t_stat_vs_control: t,
            cohens_d_vs_control: d,
            vacuous,
        });
    }
    out
}

pub fn evaluate_hypotheses(rows: &[ScenarioRow]) -> (Vec<HypothesisCheck>, InteractionCheck, Vec<String>) {
    let mut vacuous_flags = Vec::new();

    // H1: On D1, POL_2 lowers flood_stage_exceedance_tick >= 5% and raises habitat_disturbance_unit >= 3%
    let d1_p0: Vec<&ScenarioRow> = rows.iter().filter(|r| r.disruption == 1 && r.policy == 0).collect();
    let d1_p2: Vec<&ScenarioRow> = rows.iter().filter(|r| r.disruption == 1 && r.policy == 2).collect();
    let h1_a0: Vec<f64> = d1_p0.iter().map(|r| r.flood_stage_exceedance_tick).collect();
    let h1_a2: Vec<f64> = d1_p2.iter().map(|r| r.flood_stage_exceedance_tick).collect();
    let h1_b0: Vec<f64> = d1_p0.iter().map(|r| r.habitat_disturbance_unit).collect();
    let h1_b2: Vec<f64> = d1_p2.iter().map(|r| r.habitat_disturbance_unit).collect();
    let (m_a0, _) = mean_std(&h1_a0);
    let (m_a2, _) = mean_std(&h1_a2);
    let (m_b0, _) = mean_std(&h1_b0);
    let (m_b2, _) = mean_std(&h1_b2);
    let (_, _, ta1, da1) = paired_stats(&h1_a0, &h1_a2);
    let (_, _, tb1, db1) = paired_stats(&h1_b0, &h1_b2);
    let pct_a1 = if m_a0.abs() > 1e-9 { (m_a2 - m_a0) / m_a0 * 100.0 } else { 0.0 };
    let pct_b1 = if m_b0.abs() > 1e-9 { (m_b2 - m_b0) / m_b0 * 100.0 } else { 0.0 };
    let vac1 = ta1.abs() > 1e3 || da1.abs() > 50.0 || tb1.abs() > 1e3 || db1.abs() > 50.0;
    if vac1 {
        vacuous_flags.push(format!("H1_POL2_DredgingDisturbance: ta={:.2}, tb={:.2}", ta1, tb1));
    }
    let h1 = HypothesisCheck {
        id: "H1_POL2_DredgingDisturbance",
        description: "On D1, POL_2 lowers flood_stage_exceedance_tick >= 5% and raises habitat_disturbance_unit >= 3%",
        passed: pct_a1 <= -5.0 && pct_b1 >= 3.0 && ta1.abs() >= 3.0 && tb1.abs() >= 3.0,
        metric_a_pct_change: pct_a1,
        metric_b_pct_change: pct_b1,
        t_a: ta1,
        t_b: tb1,
        d_a: da1,
        d_b: db1,
        falsifier: "flood_pct > -5.0 or habitat_pct < 3.0 or |t| < 3.0",
        vacuous: vac1,
    };

    // H2: All scenarios, POL_5 lowers channel_depth_deficit_unit >= 5% and raises downstream_deposition_unit >= 3%
    let p0: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 0).collect();
    let p5: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 5).collect();
    let h2_a0: Vec<f64> = p0.iter().map(|r| r.channel_depth_deficit_unit).collect();
    let h2_a5: Vec<f64> = p5.iter().map(|r| r.channel_depth_deficit_unit).collect();
    let h2_b0: Vec<f64> = p0.iter().map(|r| r.downstream_deposition_unit).collect();
    let h2_b5: Vec<f64> = p5.iter().map(|r| r.downstream_deposition_unit).collect();
    let (m2_a0, _) = mean_std(&h2_a0);
    let (m2_a5, _) = mean_std(&h2_a5);
    let (m2_b0, _) = mean_std(&h2_b0);
    let (m2_b5, _) = mean_std(&h2_b5);
    let (_, _, ta2, da2) = paired_stats(&h2_a0, &h2_a5);
    let (_, _, tb2, db2) = paired_stats(&h2_b0, &h2_b5);
    let pct_a2 = if m2_a0.abs() > 1e-9 { (m2_a5 - m2_a0) / m2_a0 * 100.0 } else { 0.0 };
    let pct_b2 = if m2_b0.abs() > 1e-9 { (m2_b5 - m2_b0) / m2_b0 * 100.0 } else { 0.0 };
    let vac2 = ta2.abs() > 1e3 || da2.abs() > 50.0 || tb2.abs() > 1e3 || db2.abs() > 50.0;
    if vac2 {
        vacuous_flags.push(format!("H2_POL5_FlushShift: ta={:.2}, tb={:.2}", ta2, tb2));
    }
    let h2 = HypothesisCheck {
        id: "H2_POL5_FlushShift",
        description: "POL_5 lowers channel_depth_deficit_unit >= 5% and raises downstream_deposition_unit >= 3%",
        passed: pct_a2 <= -5.0 && pct_b2 >= 3.0 && ta2.abs() >= 3.0 && tb2.abs() >= 3.0,
        metric_a_pct_change: pct_a2,
        metric_b_pct_change: pct_b2,
        t_a: ta2,
        t_b: tb2,
        d_a: da2,
        d_b: db2,
        falsifier: "deficit_pct > -5.0 or downstream_pct < 3.0 or |t| < 3.0",
        vacuous: vac2,
    };

    // H3: All scenarios, POL_4 lowers disposed_spoil_unit >= 5% and raises spoil_handling_cost_unit >= 3%
    let p4: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 4).collect();
    let h3_a0: Vec<f64> = p0.iter().map(|r| r.disposed_spoil_unit).collect();
    let h3_a4: Vec<f64> = p4.iter().map(|r| r.disposed_spoil_unit).collect();
    let h3_b0: Vec<f64> = p0.iter().map(|r| r.spoil_handling_cost_unit).collect();
    let h3_b4: Vec<f64> = p4.iter().map(|r| r.spoil_handling_cost_unit).collect();
    let (m3_a0, _) = mean_std(&h3_a0);
    let (m3_a4, _) = mean_std(&h3_a4);
    let (m3_b0, _) = mean_std(&h3_b0);
    let (m3_b4, _) = mean_std(&h3_b4);
    let (_, _, ta3, da3) = paired_stats(&h3_a0, &h3_a4);
    let (_, _, tb3, db3) = paired_stats(&h3_b0, &h3_b4);
    let pct_a3 = if m3_a0.abs() > 1e-9 { (m3_a4 - m3_a0) / m3_a0 * 100.0 } else { 0.0 };
    let pct_b3 = if m3_b0.abs() > 1e-9 { (m3_b4 - m3_b0) / m3_b0 * 100.0 } else { 0.0 };
    let vac3 = ta3.abs() > 1e3 || da3.abs() > 50.0 || tb3.abs() > 1e3 || db3.abs() > 50.0;
    if vac3 {
        vacuous_flags.push(format!("H3_POL4_ReuseHandling: ta={:.2}, tb={:.2}", ta3, tb3));
    }
    let h3 = HypothesisCheck {
        id: "H3_POL4_ReuseHandling",
        description: "POL_4 lowers disposed_spoil_unit >= 5% and raises spoil_handling_cost_unit >= 3%",
        passed: pct_a3 <= -5.0 && pct_b3 >= 3.0 && ta3.abs() >= 3.0 && tb3.abs() >= 3.0,
        metric_a_pct_change: pct_a3,
        metric_b_pct_change: pct_b3,
        t_a: ta3,
        t_b: tb3,
        d_a: da3,
        d_b: db3,
        falsifier: "disposed_pct > -5.0 or handling_cost_pct < 3.0 or |t| < 3.0",
        vacuous: vac3,
    };

    // Interaction POL_1 x POL_2 (substitutability via POL_8 vs POL_1 + POL_3/2)
    let p1: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 1).collect();
    let p2: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 2).collect();
    let p8: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 8).collect();
    let c_mean = p0.iter().map(|r| r.flood_stage_exceedance_tick).sum::<f64>() / (p0.len().max(1) as f64);
    let p1_mean = p1.iter().map(|r| r.flood_stage_exceedance_tick).sum::<f64>() / (p1.len().max(1) as f64);
    let p2_mean = p2.iter().map(|r| r.flood_stage_exceedance_tick).sum::<f64>() / (p2.len().max(1) as f64);
    let p8_mean = p8.iter().map(|r| r.flood_stage_exceedance_tick).sum::<f64>() / (p8.len().max(1) as f64);
    let pol1_eff = p1_mean - c_mean;
    let pol2_eff = p2_mean - c_mean;
    let pol8_eff = p8_mean - c_mean;
    let expected_add = pol1_eff + pol2_eff;
    let inter = InteractionCheck {
        name: "POL_1_x_POL_2_Substitutability",
        pol1_effect: pol1_eff,
        pol2_effect: pol2_eff,
        pol8_effect: pol8_eff,
        expected_additive: expected_add,
        interaction_gap: pol8_eff - expected_add,
    };

    (vec![h1, h2, h3], inter, vacuous_flags)
}
