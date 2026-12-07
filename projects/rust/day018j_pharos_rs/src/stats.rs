use crate::model::ScenarioRow;
use crate::scenarios::{NUM_POLICIES, POLICY_NAMES};

#[derive(Clone, Debug)]
pub struct PolicyCrnSummary {
    pub policy_id: usize,
    pub policy_name: &'static str,
    pub n: usize,
    pub mean_assimilated: f64,
    pub mean_rejected: f64,
    pub mean_spurious_assim: f64,
    pub mean_rej_valid_ext: f64,
    pub mean_forecast_error: f64,
    pub mean_forecast_delay: f64,
    pub mean_missed_event: f64,
    pub mean_sensor_downtime: f64,
    pub mean_coverage_ratio: f64,
    pub mean_transmitted_bw: f64,
    pub mean_warning_lead: f64,
    pub mean_median_recovery: f64,
    pub se_forecast_error: f64,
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

fn mean_std(vals: &[f64]) -> (f64, f64) {
    if vals.is_empty() {
        return (0.0, 0.0);
    }
    let n = vals.len() as f64;
    let m = vals.iter().sum::<f64>() / n;
    if vals.len() < 2 {
        return (m, 0.0);
    }
    let var = vals.iter().map(|v| (v - m) * (v - m)).sum::<f64>() / (n - 1.0);
    (m, var.sqrt())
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
    (md, se, t, md / pooled)
}

pub fn count_constant_columns(rows: &[ScenarioRow]) -> usize {
    if rows.len() < 2 {
        return 0;
    }
    let ext: [fn(&ScenarioRow) -> f64; 13] = [
        |r| r.assimilated_obs_unit,
        |r| r.rejected_obs_unit,
        |r| r.spurious_assimilated_obs_unit,
        |r| r.rejected_valid_extreme_unit,
        |r| r.forecast_error_unit,
        |r| r.forecast_delay_tick,
        |r| r.missed_event_unit,
        |r| r.sensor_downtime_tick,
        |r| r.coverage_ratio,
        |r| r.transmitted_bandwidth_unit,
        |r| r.warning_lead_tick,
        |r| r.median_recovery_tick,
        |r| r.pair_flux_index,
    ];
    let mut cnt = 0usize;
    for f in ext {
        let f0 = f(&rows[0]);
        if rows[1..].iter().all(|r| (f(r) - f0).abs() <= 1e-12) {
            cnt += 1;
        }
    }
    cnt
}

pub fn compute_policy_crn(rows: &[ScenarioRow]) -> Vec<PolicyCrnSummary> {
    let mut by_pol: Vec<Vec<&ScenarioRow>> = vec![Vec::new(); NUM_POLICIES];
    for r in rows {
        by_pol[r.policy].push(r);
    }
    let ctrl_err: Vec<f64> = by_pol[0].iter().map(|r| r.forecast_error_unit).collect();
    let mut out = Vec::with_capacity(NUM_POLICIES);
    for pid in 0..NUM_POLICIES {
        let grp = &by_pol[pid];
        let n = grp.len().max(1) as f64;
        let m_ass = grp.iter().map(|r| r.assimilated_obs_unit).sum::<f64>() / n;
        let m_rej = grp.iter().map(|r| r.rejected_obs_unit).sum::<f64>() / n;
        let m_sp = grp.iter().map(|r| r.spurious_assimilated_obs_unit).sum::<f64>() / n;
        let m_rv = grp.iter().map(|r| r.rejected_valid_extreme_unit).sum::<f64>() / n;
        let m_fe = grp.iter().map(|r| r.forecast_error_unit).sum::<f64>() / n;
        let m_fd = grp.iter().map(|r| r.forecast_delay_tick).sum::<f64>() / n;
        let m_me = grp.iter().map(|r| r.missed_event_unit).sum::<f64>() / n;
        let m_sd = grp.iter().map(|r| r.sensor_downtime_tick).sum::<f64>() / n;
        let m_cv = grp.iter().map(|r| r.coverage_ratio).sum::<f64>() / n;
        let m_bw = grp.iter().map(|r| r.transmitted_bandwidth_unit).sum::<f64>() / n;
        let m_wl = grp.iter().map(|r| r.warning_lead_tick).sum::<f64>() / n;
        let m_mr = grp.iter().map(|r| r.median_recovery_tick).sum::<f64>() / n;

        let errs: Vec<f64> = grp.iter().map(|r| r.forecast_error_unit).collect();
        let (_, se, t, d) = if pid == 0 {
            (0.0, 1e-6, 0.0, 0.0)
        } else {
            paired_stats(&ctrl_err, &errs)
        };
        let vac = t.abs() > 1e3 || d.abs() > 50.0;
        out.push(PolicyCrnSummary {
            policy_id: pid,
            policy_name: POLICY_NAMES[pid],
            n: grp.len(),
            mean_assimilated: m_ass,
            mean_rejected: m_rej,
            mean_spurious_assim: m_sp,
            mean_rej_valid_ext: m_rv,
            mean_forecast_error: m_fe,
            mean_forecast_delay: m_fd,
            mean_missed_event: m_me,
            mean_sensor_downtime: m_sd,
            mean_coverage_ratio: m_cv,
            mean_transmitted_bw: m_bw,
            mean_warning_lead: m_wl,
            mean_median_recovery: m_mr,
            se_forecast_error: se,
            ci95_low: m_fe - 1.96 * se,
            ci95_high: m_fe + 1.96 * se,
            t_stat_vs_control: t,
            cohens_d_vs_control: d,
            vacuous: vac,
        });
    }
    out
}

pub fn evaluate_hypotheses(rows: &[ScenarioRow]) -> (Vec<HypothesisCheck>, InteractionCheck, Vec<String>) {
    let mut vac_flags = Vec::new();

    // H1_POL4_QCExtremes: On D1, POL_4 lowers spurious_assimilated_obs_unit >= 5% and raises rejected_valid_extreme_unit >= 3%
    let d1_p0: Vec<&ScenarioRow> = rows.iter().filter(|r| r.disruption == 1 && r.policy == 0).collect();
    let d1_p4: Vec<&ScenarioRow> = rows.iter().filter(|r| r.disruption == 1 && r.policy == 4).collect();
    let a0: Vec<f64> = d1_p0.iter().map(|r| r.spurious_assimilated_obs_unit).collect();
    let a4: Vec<f64> = d1_p4.iter().map(|r| r.spurious_assimilated_obs_unit).collect();
    let b0: Vec<f64> = d1_p0.iter().map(|r| r.rejected_valid_extreme_unit).collect();
    let b4: Vec<f64> = d1_p4.iter().map(|r| r.rejected_valid_extreme_unit).collect();
    let (ma0, _) = mean_std(&a0);
    let (ma4, _) = mean_std(&a4);
    let (mb0, _) = mean_std(&b0);
    let (mb4, _) = mean_std(&b4);
    let (_, _, ta1, da1) = paired_stats(&a0, &a4);
    let (_, _, tb1, db1) = paired_stats(&b0, &b4);
    let pct_a1 = if ma0 > 1e-9 { (ma4 - ma0) / ma0 * 100.0 } else { 0.0 };
    let pct_b1 = if mb0 > 1e-9 { (mb4 - mb0) / mb0 * 100.0 } else { 0.0 };
    let vac1 = ta1.abs() > 1e3 || da1.abs() > 50.0 || tb1.abs() > 1e3 || db1.abs() > 50.0;
    if vac1 {
        vac_flags.push(format!("H1_POL4_QCExtremes: ta={:.2} tb={:.2}", ta1, tb1));
    }
    let h1 = HypothesisCheck {
        id: "H1_POL4_QCExtremes",
        description: "On D1, POL_4 lowers spurious_assimilated_obs_unit >= 5% and raises rejected_valid_extreme_unit >= 3%",
        passed: !vac1 && pct_a1 <= -5.0 && pct_b1 >= 3.0 && ta1.abs() >= 3.0 && tb1.abs() >= 3.0,
        metric_a_pct_change: pct_a1,
        metric_b_pct_change: pct_b1,
        t_a: ta1,
        t_b: tb1,
        d_a: da1,
        d_b: db1,
        vacuous: vac1,
    };

    // H2_POL3_AdaptiveMiss: All scenarios, POL_3 lowers transmitted_bandwidth_unit >= 5% and raises missed_event_unit >= 3%
    let p0: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 0).collect();
    let p3: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 3).collect();
    let h2_a0: Vec<f64> = p0.iter().map(|r| r.transmitted_bandwidth_unit).collect();
    let h2_a3: Vec<f64> = p3.iter().map(|r| r.transmitted_bandwidth_unit).collect();
    let h2_b0: Vec<f64> = p0.iter().map(|r| r.missed_event_unit).collect();
    let h2_b3: Vec<f64> = p3.iter().map(|r| r.missed_event_unit).collect();
    let (m2a0, _) = mean_std(&h2_a0);
    let (m2a3, _) = mean_std(&h2_a3);
    let (m2b0, _) = mean_std(&h2_b0);
    let (m2b3, _) = mean_std(&h2_b3);
    let (_, _, ta2, da2) = paired_stats(&h2_a0, &h2_a3);
    let (_, _, tb2, db2) = paired_stats(&h2_b0, &h2_b3);
    let pct_a2 = if m2a0 > 1e-9 { (m2a3 - m2a0) / m2a0 * 100.0 } else { 0.0 };
    let pct_b2 = if m2b0 > 1e-9 { (m2b3 - m2b0) / m2b0 * 100.0 } else { 100.0 };
    let vac2 = ta2.abs() > 1e3 || da2.abs() > 50.0 || tb2.abs() > 1e3 || db2.abs() > 50.0;
    if vac2 {
        vac_flags.push(format!("H2_POL3_AdaptiveMiss: ta={:.2} tb={:.2}", ta2, tb2));
    }
    let h2 = HypothesisCheck {
        id: "H2_POL3_AdaptiveMiss",
        description: "POL_3 lowers transmitted_bandwidth_unit >= 5% and raises missed_event_unit >= 3%",
        passed: !vac2 && pct_a2 <= -5.0 && pct_b2 >= 3.0 && ta2.abs() >= 3.0 && tb2.abs() >= 3.0,
        metric_a_pct_change: pct_a2,
        metric_b_pct_change: pct_b2,
        t_a: ta2,
        t_b: tb2,
        d_a: da2,
        d_b: db2,
        vacuous: vac2,
    };

    // H3_POL5_EnsembleDelay: All scenarios, POL_5 lowers forecast_error_unit >= 5% and raises forecast_delay_tick >= 3%
    let p5: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 5).collect();
    let h3_a0: Vec<f64> = p0.iter().map(|r| r.forecast_error_unit).collect();
    let h3_a5: Vec<f64> = p5.iter().map(|r| r.forecast_error_unit).collect();
    let h3_b0: Vec<f64> = p0.iter().map(|r| r.forecast_delay_tick).collect();
    let h3_b5: Vec<f64> = p5.iter().map(|r| r.forecast_delay_tick).collect();
    let (m3a0, _) = mean_std(&h3_a0);
    let (m3a5, _) = mean_std(&h3_a5);
    let (m3b0, _) = mean_std(&h3_b0);
    let (m3b5, _) = mean_std(&h3_b5);
    let (_, _, ta3, da3) = paired_stats(&h3_a0, &h3_a5);
    let (_, _, tb3, db3) = paired_stats(&h3_b0, &h3_b5);
    let pct_a3 = if m3a0 > 1e-9 { (m3a5 - m3a0) / m3a0 * 100.0 } else { 0.0 };
    let pct_b3 = if m3b0 > 1e-9 { (m3b5 - m3b0) / m3b0 * 100.0 } else { 0.0 };
    let vac3 = ta3.abs() > 1e3 || da3.abs() > 50.0 || tb3.abs() > 1e3 || db3.abs() > 50.0;
    if vac3 {
        vac_flags.push(format!("H3_POL5_EnsembleDelay: ta={:.2} tb={:.2}", ta3, tb3));
    }
    let h3 = HypothesisCheck {
        id: "H3_POL5_EnsembleDelay",
        description: "POL_5 lowers forecast_error_unit >= 5% and raises forecast_delay_tick >= 3%",
        passed: !vac3 && pct_a3 <= -5.0 && pct_b3 >= 3.0 && ta3.abs() >= 3.0 && tb3.abs() >= 3.0,
        metric_a_pct_change: pct_a3,
        metric_b_pct_change: pct_b3,
        t_a: ta3,
        t_b: tb3,
        d_a: da3,
        d_b: db3,
        vacuous: vac3,
    };

    // Interaction POL_1 x POL_2 on sensor_downtime_tick (via POL_8)
    let p1: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 1).collect();
    let p2: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 2).collect();
    let p8: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 8).collect();
    let c_m = p0.iter().map(|r| r.sensor_downtime_tick).sum::<f64>() / (p0.len().max(1) as f64);
    let p1_m = p1.iter().map(|r| r.sensor_downtime_tick).sum::<f64>() / (p1.len().max(1) as f64);
    let p2_m = p2.iter().map(|r| r.sensor_downtime_tick).sum::<f64>() / (p2.len().max(1) as f64);
    let p8_m = p8.iter().map(|r| r.sensor_downtime_tick).sum::<f64>() / (p8.len().max(1) as f64);
    let e1 = p1_m - c_m;
    let e2 = p2_m - c_m;
    let e8 = p8_m - c_m;
    let inter = InteractionCheck {
        name: "POL_1_x_POL_2_SensorSubstitutability",
        pol1_effect: e1,
        pol2_effect: e2,
        pol8_effect: e8,
        expected_additive: e1 + e2,
        interaction_gap: e8 - (e1 + e2),
    };

    (vec![h1, h2, h3], inter, vac_flags)
}
