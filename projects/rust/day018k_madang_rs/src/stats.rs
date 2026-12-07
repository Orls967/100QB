use crate::model::ScenarioRow;
use crate::scenarios::{NUM_POLICIES, POLICY_NAMES};

#[derive(Clone, Debug)]
pub struct PolicyCrnSummary {
    pub policy_id: usize,
    pub policy_name: &'static str,
    pub n: usize,
    pub mean_resolved_local: f64,
    pub mean_escalated: f64,
    pub mean_abandoned: f64,
    pub mean_admitted_ref: f64,
    pub mean_expired_ref: f64,
    pub mean_severe_wait: f64,
    pub mean_mild_wait: f64,
    pub mean_transfer_delay: f64,
    pub mean_connectivity_load: f64,
    pub mean_idle_lost_amb: f64,
    pub mean_equity_gap: f64,
    pub mean_median_recovery: f64,
    pub se_escalated: f64,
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
    pub expected_additive: f64,
    pub substitution_ratio: f64,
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
    let diffs: Vec<f64> = ctrl.iter().zip(treat.iter()).map(|(c, t)| t - c).collect();
    let (md, sd) = mean_std(&diffs);
    let se = (sd / (n as f64).sqrt()).max(1e-6);
    let t_stat = md / se;
    let d = if sd > 1e-9 { md / sd } else { 0.0 };
    (md, se, t_stat, d)
}

pub fn count_constant_columns(rows: &[ScenarioRow]) -> usize {
    if rows.len() < 2 {
        return 0;
    }
    let extractors: [fn(&ScenarioRow) -> f64; 12] = [
        |r| r.resolved_local_case_unit,
        |r| r.escalated_case_unit,
        |r| r.abandoned_case_unit,
        |r| r.admitted_referral_unit,
        |r| r.expired_referral_unit,
        |r| r.severe_wait_tick,
        |r| r.mild_wait_tick,
        |r| r.transfer_delay_tick,
        |r| r.connectivity_load_unit,
        |r| r.idle_lost_ambulance_hour_unit,
        |r| r.equity_gap_ratio,
        |r| r.median_recovery_tick,
    ];
    let mut const_cnt = 0usize;
    for ex in extractors {
        let first = ex(&rows[0]);
        if rows.iter().all(|r| (ex(r) - first).abs() < 1e-12) {
            const_cnt += 1;
        }
    }
    const_cnt
}

pub fn compute_policy_crn(rows: &[ScenarioRow]) -> Vec<PolicyCrnSummary> {
    let ctrl_rows: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 0).collect();
    let ctrl_esc: Vec<f64> = ctrl_rows.iter().map(|r| r.escalated_case_unit).collect();

    let mut out = Vec::with_capacity(NUM_POLICIES);
    for (pid, &pol_name) in POLICY_NAMES.iter().enumerate().take(NUM_POLICIES) {
        let pr: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == pid).collect();
        let n = pr.len();
        let nf = n.max(1) as f64;
        let esc_v: Vec<f64> = pr.iter().map(|r| r.escalated_case_unit).collect();
        let (m_esc, sd_esc) = mean_std(&esc_v);
        let se_esc = (sd_esc / nf.sqrt()).max(1e-6);
        let (_md, _se, t_stat, d) = if pid == 0 {
            (0.0, se_esc, 0.0, 0.0)
        } else {
            paired_stats(&ctrl_esc, &esc_v)
        };
        let vac = t_stat.abs() > 1e3 || d.abs() > 50.0;
        out.push(PolicyCrnSummary {
            policy_id: pid,
            policy_name: pol_name,
            n,
            mean_resolved_local: pr.iter().map(|r| r.resolved_local_case_unit).sum::<f64>() / nf,
            mean_escalated: m_esc,
            mean_abandoned: pr.iter().map(|r| r.abandoned_case_unit).sum::<f64>() / nf,
            mean_admitted_ref: pr.iter().map(|r| r.admitted_referral_unit).sum::<f64>() / nf,
            mean_expired_ref: pr.iter().map(|r| r.expired_referral_unit).sum::<f64>() / nf,
            mean_severe_wait: pr.iter().map(|r| r.severe_wait_tick).sum::<f64>() / nf,
            mean_mild_wait: pr.iter().map(|r| r.mild_wait_tick).sum::<f64>() / nf,
            mean_transfer_delay: pr.iter().map(|r| r.transfer_delay_tick).sum::<f64>() / nf,
            mean_connectivity_load: pr.iter().map(|r| r.connectivity_load_unit).sum::<f64>() / nf,
            mean_idle_lost_amb: pr.iter().map(|r| r.idle_lost_ambulance_hour_unit).sum::<f64>() / nf,
            mean_equity_gap: pr.iter().map(|r| r.equity_gap_ratio).sum::<f64>() / nf,
            mean_median_recovery: pr.iter().map(|r| r.median_recovery_tick).sum::<f64>() / nf,
            se_escalated: se_esc,
            ci95_low: m_esc - 1.96 * se_esc,
            ci95_high: m_esc + 1.96 * se_esc,
            t_stat_vs_control: t_stat,
            cohens_d_vs_control: d,
            vacuous: vac,
        });
    }
    out
}

pub fn evaluate_hypotheses(rows: &[ScenarioRow]) -> (Vec<HypothesisCheck>, InteractionCheck, Vec<String>) {
    let mut vac_flags = Vec::new();
    let p0: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 0).collect();

    // H1_POL1_TeleReferralLoad: on D1_OutbreakSurge (disruption == 1), POL_1 cuts escalated_case_unit >= 5% and raises connectivity_load_unit >= 3%
    let h1_a0: Vec<f64> = rows
        .iter()
        .filter(|r| r.policy == 0 && r.disruption == 1)
        .map(|r| r.escalated_case_unit)
        .collect();
    let h1_a1: Vec<f64> = rows
        .iter()
        .filter(|r| r.policy == 1 && r.disruption == 1)
        .map(|r| r.escalated_case_unit)
        .collect();
    let h1_b0: Vec<f64> = rows
        .iter()
        .filter(|r| r.policy == 0 && r.disruption == 1)
        .map(|r| r.connectivity_load_unit)
        .collect();
    let h1_b1: Vec<f64> = rows
        .iter()
        .filter(|r| r.policy == 1 && r.disruption == 1)
        .map(|r| r.connectivity_load_unit)
        .collect();
    let (m1a0, _) = mean_std(&h1_a0);
    let (m1a1, _) = mean_std(&h1_a1);
    let (m1b0, _) = mean_std(&h1_b0);
    let (m1b1, _) = mean_std(&h1_b1);
    let (_, _, ta1, da1) = paired_stats(&h1_a0, &h1_a1);
    let (_, _, tb1, db1) = paired_stats(&h1_b0, &h1_b1);
    let pct_a1 = if m1a0 > 1e-9 { (m1a1 - m1a0) / m1a0 * 100.0 } else { 0.0 };
    let pct_b1 = if m1b0 > 1e-9 { (m1b1 - m1b0) / m1b0 * 100.0 } else { 0.0 };
    let vac1 = ta1.abs() > 1e3 || da1.abs() > 50.0 || tb1.abs() > 1e3 || db1.abs() > 50.0;
    if vac1 {
        vac_flags.push(format!("H1_POL1_TeleReferralLoad: ta={:.2} tb={:.2}", ta1, tb1));
    }
    let h1 = HypothesisCheck {
        id: "H1_POL1_TeleReferralLoad",
        description: "On D1, POL_1 cuts escalated_case_unit >= 5% and raises connectivity_load_unit >= 3%",
        passed: !vac1 && pct_a1 <= -5.0 && pct_b1 >= 3.0 && ta1.abs() >= 3.0 && tb1.abs() >= 3.0,
        metric_a_pct_change: pct_a1,
        metric_b_pct_change: pct_b1,
        t_a: ta1,
        t_b: tb1,
        d_a: da1,
        d_b: db1,
        vacuous: vac1,
    };

    // H2_POL4_SeverityWait: POL_4 cuts severe_wait_tick >= 5% and raises mild_wait_tick >= 3%
    let p4: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 4).collect();
    let h2_a0: Vec<f64> = p0.iter().map(|r| r.severe_wait_tick).collect();
    let h2_a4: Vec<f64> = p4.iter().map(|r| r.severe_wait_tick).collect();
    let h2_b0: Vec<f64> = p0.iter().map(|r| r.mild_wait_tick).collect();
    let h2_b4: Vec<f64> = p4.iter().map(|r| r.mild_wait_tick).collect();
    let (m2a0, _) = mean_std(&h2_a0);
    let (m2a4, _) = mean_std(&h2_a4);
    let (m2b0, _) = mean_std(&h2_b0);
    let (m2b4, _) = mean_std(&h2_b4);
    let (_, _, ta2, da2) = paired_stats(&h2_a0, &h2_a4);
    let (_, _, tb2, db2) = paired_stats(&h2_b0, &h2_b4);
    let pct_a2 = if m2a0 > 1e-9 { (m2a4 - m2a0) / m2a0 * 100.0 } else { 0.0 };
    let pct_b2 = if m2b0 > 1e-9 { (m2b4 - m2b0) / m2b0 * 100.0 } else { 0.0 };
    let vac2 = ta2.abs() > 1e3 || da2.abs() > 50.0 || tb2.abs() > 1e3 || db2.abs() > 50.0;
    if vac2 {
        vac_flags.push(format!("H2_POL4_SeverityWait: ta={:.2} tb={:.2}", ta2, tb2));
    }
    let h2 = HypothesisCheck {
        id: "H2_POL4_SeverityWait",
        description: "POL_4 cuts severe_wait_tick >= 5% and raises mild_wait_tick >= 3%",
        passed: !vac2 && pct_a2 <= -5.0 && pct_b2 >= 3.0 && ta2.abs() >= 3.0 && tb2.abs() >= 3.0,
        metric_a_pct_change: pct_a2,
        metric_b_pct_change: pct_b2,
        t_a: ta2,
        t_b: tb2,
        d_a: da2,
        d_b: db2,
        vacuous: vac2,
    };

    // H3_POL3_PrepositionIdle: POL_3 cuts transfer_delay_tick >= 5% and raises idle_lost_ambulance_hour_unit >= 3%
    let p3: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 3).collect();
    let h3_a0: Vec<f64> = p0.iter().map(|r| r.transfer_delay_tick).collect();
    let h3_a3: Vec<f64> = p3.iter().map(|r| r.transfer_delay_tick).collect();
    let h3_b0: Vec<f64> = p0.iter().map(|r| r.idle_lost_ambulance_hour_unit).collect();
    let h3_b3: Vec<f64> = p3.iter().map(|r| r.idle_lost_ambulance_hour_unit).collect();
    let (m3a0, _) = mean_std(&h3_a0);
    let (m3a3, _) = mean_std(&h3_a3);
    let (m3b0, _) = mean_std(&h3_b0);
    let (m3b3, _) = mean_std(&h3_b3);
    let (_, _, ta3, da3) = paired_stats(&h3_a0, &h3_a3);
    let (_, _, tb3, db3) = paired_stats(&h3_b0, &h3_b3);
    let pct_a3 = if m3a0 > 1e-9 { (m3a3 - m3a0) / m3a0 * 100.0 } else { 0.0 };
    let pct_b3 = if m3b0 > 1e-9 { (m3b3 - m3b0) / m3b0 * 100.0 } else { 0.0 };
    let vac3 = ta3.abs() > 1e3 || da3.abs() > 50.0 || tb3.abs() > 1e3 || db3.abs() > 50.0;
    if vac3 {
        vac_flags.push(format!("H3_POL3_PrepositionIdle: ta={:.2} tb={:.2}", ta3, tb3));
    }
    let h3 = HypothesisCheck {
        id: "H3_POL3_PrepositionIdle",
        description: "POL_3 cuts transfer_delay_tick >= 5% and raises idle_lost_ambulance_hour_unit >= 3%",
        passed: !vac3 && pct_a3 <= -5.0 && pct_b3 >= 3.0 && ta3.abs() >= 3.0 && tb3.abs() >= 3.0,
        metric_a_pct_change: pct_a3,
        metric_b_pct_change: pct_b3,
        t_a: ta3,
        t_b: tb3,
        d_a: da3,
        d_b: db3,
        vacuous: vac3,
    };

    // Interaction POL_1 x POL_2 on escalated_case_unit
    let p1: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 1).collect();
    let p2: Vec<&ScenarioRow> = rows.iter().filter(|r| r.policy == 2).collect();
    let c_m = p0.iter().map(|r| r.escalated_case_unit).sum::<f64>() / (p0.len().max(1) as f64);
    let p1_m = p1.iter().map(|r| r.escalated_case_unit).sum::<f64>() / (p1.len().max(1) as f64);
    let p2_m = p2.iter().map(|r| r.escalated_case_unit).sum::<f64>() / (p2.len().max(1) as f64);
    let e1 = p1_m - c_m;
    let e2 = p2_m - c_m;
    let sub_ratio = if (e1 + e2).abs() > 1e-9 {
        e1.min(e2) / (e1 + e2)
    } else {
        0.0
    };
    let inter = InteractionCheck {
        name: "POL_1_x_POL_2_EscalationSubstitutability",
        pol1_effect: e1,
        pol2_effect: e2,
        expected_additive: e1 + e2,
        substitution_ratio: sub_ratio,
    };

    (vec![h1, h2, h3], inter, vac_flags)
}
