//! Scenario audit: all-pairs coverage verification, exact integer conservation,
//! finite/bounds checks, constant-column detection, and anti-vacuous flags.

use crate::pairs::ScenarioResult;
use crate::registry::{EXPECTED_DIRECTED_PAIRS, NUM_ECOSYSTEMS};

#[derive(Clone, Debug)]
pub struct AuditReport {
    pub total_checked: usize,
    pub pair_mismatches: usize,
    pub unbalanced_scenarios: usize,
    pub eco_unbalanced: usize,
    pub non_finite_count: usize,
    pub oob_count: usize,
    pub constant_columns: usize,
    pub constant_col_names: Vec<String>,
    pub vacuous_flags: Vec<String>,
}

pub fn audit_all_scenarios(results: &[ScenarioResult]) -> AuditReport {
    let mut pair_mismatches = 0usize;
    let mut unbalanced_scenarios = 0usize;
    let mut eco_unbalanced = 0usize;
    let mut non_finite_count = 0usize;
    let mut oob_count = 0usize;

    let col_names = [
        "dis_id",
        "reg_id",
        "cost_id",
        "cap_id",
        "cont_id",
        "pol_id",
        "hours_offered",
        "hours_placed",
        "hours_reskilled",
        "hours_rejected",
        "hours_decayed",
        "hours_queued",
        "productive_ratio",
        "reject_ratio",
        "decay_loss_ratio",
        "total_cost_k",
        "seat_util_ratio",
        "overtime_impact",
        "avg_placement_steps",
        "equity_gini",
        "accepted_pairs",
        "rejected_pairs",
        "queued_pairs",
    ];
    let mut mins = [f64::INFINITY; 23];
    let mut maxs = [f64::NEG_INFINITY; 23];

    for r in results {
        if r.observed_pairs as usize != EXPECTED_DIRECTED_PAIRS
            || r.missing_pairs != 0
            || r.self_pairs != 0
        {
            pair_mismatches += 1;
        }
        if r.balance_residual != 0 {
            unbalanced_scenarios += 1;
        }
        for e in 0..NUM_ECOSYSTEMS {
            let sum_e = r.eco_placed[e]
                + r.eco_reskilled[e]
                + r.eco_rejected[e]
                + r.eco_decayed[e]
                + r.eco_queued[e];
            if sum_e != r.eco_offered[e] {
                eco_unbalanced += 1;
            }
        }

        let vals = [
            r.dis_id as f64,
            r.reg_id as f64,
            r.cost_id as f64,
            r.cap_id as f64,
            r.cont_id as f64,
            r.pol_id as f64,
            r.hours_offered as f64,
            r.hours_placed as f64,
            r.hours_reskilled as f64,
            r.hours_rejected as f64,
            r.hours_decayed as f64,
            r.hours_queued as f64,
            r.productive_ratio,
            r.reject_ratio,
            r.decay_loss_ratio,
            r.total_cost_k,
            r.seat_util_ratio,
            r.overtime_impact,
            r.avg_placement_steps,
            r.equity_gini,
            r.accepted_pairs as f64,
            r.rejected_pairs as f64,
            r.queued_pairs as f64,
        ];

        for (idx, &v) in vals.iter().enumerate() {
            if !v.is_finite() {
                non_finite_count += 1;
            }
            if v < mins[idx] {
                mins[idx] = v;
            }
            if v > maxs[idx] {
                maxs[idx] = v;
            }
        }

        if !(0.0..=1.0).contains(&r.productive_ratio)
            || !(0.0..=1.0).contains(&r.reject_ratio)
            || !(0.0..=1.0).contains(&r.decay_loss_ratio)
            || !(0.0..=1.0).contains(&r.equity_gini)
            || r.total_cost_k < 0.0
            || r.overtime_impact < 0.0
        {
            oob_count += 1;
        }
    }

    let mut constant_col_names = Vec::new();
    let mut vacuous_flags = Vec::new();
    if results.len() > 1 {
        for (idx, &name) in col_names.iter().enumerate() {
            if (maxs[idx] - mins[idx]).abs() <= 1e-12 {
                constant_col_names.push(name.to_string());
                vacuous_flags.push(format!("constant_column:{}", name));
            }
        }
    }

    AuditReport {
        total_checked: results.len(),
        pair_mismatches,
        unbalanced_scenarios,
        eco_unbalanced,
        non_finite_count,
        oob_count,
        constant_columns: constant_col_names.len(),
        constant_col_names,
        vacuous_flags,
    }
}
