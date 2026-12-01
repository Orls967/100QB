//! Factorial analytics: factor sweeps, policy Pareto frontier, and
//! cross-ecosystem dispersion across the 32 sector ecosystems.

use crate::pairs::ScenarioResult;
use crate::registry::{
    ECOSYSTEMS, NUM_CAP, NUM_CONTRACT, NUM_COST, NUM_DISRUPTION, NUM_ECOSYSTEMS, NUM_POLICY,
    NUM_REGIME, POLICIES,
};

#[derive(Clone, Debug)]
pub struct FactorSweepSummary {
    pub factor: &'static str,
    pub level: usize,
    pub count: usize,
    pub mean_productive: f64,
    pub mean_reject: f64,
    pub mean_cost_k: f64,
    pub mean_overtime: f64,
}

#[derive(Clone, Debug)]
pub struct PolicyParetoPoint {
    pub pol_id: usize,
    pub policy: &'static str,
    pub mean_productive: f64,
    pub mean_cost_k: f64,
    pub mean_gini: f64,
    pub non_dominated: bool,
}

#[derive(Clone, Debug)]
pub struct EcosystemDispersion {
    pub eco_id: usize,
    pub eco_code: &'static str,
    pub mean_productive: f64,
    pub mean_reject: f64,
    pub mean_decay_loss: f64,
    pub total_cross_pairs: i64,
}

pub fn compute_factor_sweep(results: &[ScenarioResult]) -> Vec<FactorSweepSummary> {
    let dims: [(&'static str, usize); 6] = [
        ("disruption", NUM_DISRUPTION),
        ("regime", NUM_REGIME),
        ("cost", NUM_COST),
        ("capacity", NUM_CAP),
        ("contract", NUM_CONTRACT),
        ("policy", NUM_POLICY),
    ];

    let mut out = Vec::new();
    for (dim_idx, &(name, levels)) in dims.iter().enumerate() {
        let mut counts = vec![0usize; levels];
        let mut sum_p = vec![0.0f64; levels];
        let mut sum_r = vec![0.0f64; levels];
        let mut sum_c = vec![0.0f64; levels];
        let mut sum_o = vec![0.0f64; levels];

        for r in results {
            let lv = match dim_idx {
                0 => r.dis_id,
                1 => r.reg_id,
                2 => r.cost_id,
                3 => r.cap_id,
                4 => r.cont_id,
                _ => r.pol_id,
            };
            counts[lv] += 1;
            sum_p[lv] += r.productive_ratio;
            sum_r[lv] += r.reject_ratio;
            sum_c[lv] += r.total_cost_k;
            sum_o[lv] += r.overtime_impact;
        }

        for lv in 0..levels {
            let c = counts[lv].max(1) as f64;
            out.push(FactorSweepSummary {
                factor: name,
                level: lv,
                count: counts[lv],
                mean_productive: sum_p[lv] / c,
                mean_reject: sum_r[lv] / c,
                mean_cost_k: sum_c[lv] / c,
                mean_overtime: sum_o[lv] / c,
            });
        }
    }
    out
}

pub fn compute_policy_pareto(results: &[ScenarioResult]) -> Vec<PolicyParetoPoint> {
    let mut counts = [0usize; NUM_POLICY];
    let mut sum_p = [0.0f64; NUM_POLICY];
    let mut sum_c = [0.0f64; NUM_POLICY];
    let mut sum_g = [0.0f64; NUM_POLICY];

    for r in results {
        counts[r.pol_id] += 1;
        sum_p[r.pol_id] += r.productive_ratio;
        sum_c[r.pol_id] += r.total_cost_k;
        sum_g[r.pol_id] += r.equity_gini;
    }

    let mut pts: Vec<PolicyParetoPoint> = (0..NUM_POLICY)
        .map(|p| {
            let c = counts[p].max(1) as f64;
            PolicyParetoPoint {
                pol_id: p,
                policy: POLICIES[p].code,
                mean_productive: sum_p[p] / c,
                mean_cost_k: sum_c[p] / c,
                mean_gini: sum_g[p] / c,
                non_dominated: true,
            }
        })
        .collect();

    for i in 0..NUM_POLICY {
        for j in 0..NUM_POLICY {
            if i == j {
                continue;
            }
            if pts[j].mean_productive >= pts[i].mean_productive
                && pts[j].mean_cost_k <= pts[i].mean_cost_k
                && (pts[j].mean_productive > pts[i].mean_productive
                    || pts[j].mean_cost_k < pts[i].mean_cost_k)
            {
                pts[i].non_dominated = false;
                break;
            }
        }
    }
    pts
}

pub fn compute_ecosystem_dispersion(results: &[ScenarioResult]) -> Vec<EcosystemDispersion> {
    let mut off = [0i64; NUM_ECOSYSTEMS];
    let mut plc = [0i64; NUM_ECOSYSTEMS];
    let mut rsk = [0i64; NUM_ECOSYSTEMS];
    let mut rej = [0i64; NUM_ECOSYSTEMS];
    let mut dec = [0i64; NUM_ECOSYSTEMS];
    let mut crs = [0i64; NUM_ECOSYSTEMS];

    for r in results {
        for e in 0..NUM_ECOSYSTEMS {
            off[e] += r.eco_offered[e];
            plc[e] += r.eco_placed[e];
            rsk[e] += r.eco_reskilled[e];
            rej[e] += r.eco_rejected[e];
            dec[e] += r.eco_decayed[e];
            crs[e] += r.eco_cross_cnt[e];
        }
    }

    (0..NUM_ECOSYSTEMS)
        .map(|e| {
            let den = (off[e].max(1)) as f64;
            EcosystemDispersion {
                eco_id: e,
                eco_code: ECOSYSTEMS[e].code,
                mean_productive: (plc[e] + rsk[e]) as f64 / den,
                mean_reject: rej[e] as f64 / den,
                mean_decay_loss: dec[e] as f64 / den,
                total_cross_pairs: crs[e],
            }
        })
        .collect()
}
