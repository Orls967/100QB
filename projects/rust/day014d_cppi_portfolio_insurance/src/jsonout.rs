//! Deterministic JSON (`results.json`) and CSV (`grid_results.csv`) serialization.

use crate::grid::GridRow;
use std::fs::{self, File};
use std::io::{BufWriter, Write};
use std::path::Path;

#[derive(Clone, Debug)]
pub struct CriterionRecord {
    pub id: String,
    pub description: String,
    pub status: String, // "PASS" | "FAIL" | "HAMPA"
    pub measured: String,
    pub threshold: String,
}

#[derive(Clone, Debug)]
pub struct MStarRecord {
    pub eps: f64,
    pub lambda: f64,
    pub t_horizon: f64,
    pub m_star: f64,
    pub bisection_residual: f64,
    pub mc_p_gap: f64,
    pub mc_se_gap: f64,
    pub falsifier_bound: f64,
    pub falsified: bool,
    pub exact_ev_mstar: f64,
    pub exact_ev_unconstrained: f64,
    pub budget_cost: f64,
}

#[derive(Clone, Debug)]
pub struct MisspecRecord {
    pub eps: f64,
    pub true_lambda: f64,
    pub assumed_lambda: f64,
    pub m_star: f64,
    pub realized_p_gap: f64,
    pub realized_se: f64,
}

pub fn write_grid_csv(path: &Path, rows: &[GridRow]) -> std::io::Result<()> {
    let file = File::create(path)?;
    let mut w = BufWriter::new(file);
    writeln!(
        w,
        "strategy,m,lambda,delta,steps_per_year,lev_cap,T,n_paths,mean_vt,se_vt,var_vt,mean_ct,se_ct,p_gap,se_gap,wilson_lo,wilson_hi,mean_gap_severity,mean_max_dd,q05_vt,q50_vt,q95_vt,var99_loss,es99_loss"
    )?;
    for r in rows {
        let m = &r.metrics;
        writeln!(
            w,
            "{},{:.1},{:.2},{},{},{},{:.1},{},{:.6},{:.6},{:.6},{:.6},{:.6},{:.8},{:.8},{:.8},{:.8},{:.8},{:.8},{:.6},{:.6},{:.6},{:.6},{:.6}",
            r.strategy,
            r.m,
            r.lambda,
            r.delta_label,
            r.steps_per_year,
            r.lev_label,
            r.t_horizon,
            m.n,
            m.mean_vt,
            m.se_vt,
            m.var_vt,
            m.mean_ct,
            m.se_ct,
            m.p_gap,
            m.se_gap,
            m.wilson_lo,
            m.wilson_hi,
            m.mean_gap_severity,
            m.mean_max_dd,
            m.q05_vt,
            m.q50_vt,
            m.q95_vt,
            m.var99_loss,
            m.es99_loss
        )?;
    }
    w.flush()
}

pub fn json_escape(s: &str) -> String {
    s.replace('\\', "\\\\").replace('"', "\\\"")
}

#[allow(clippy::too_many_arguments)]
pub fn write_results_json(
    path: &Path,
    seed: u64,
    workers: usize,
    n_sentinel: usize,
    n_grid: usize,
    spec_sha256: &str,
    a1_max_rel_err: f64,
    a2_max_abs_z: f64,
    a3_outliers: usize,
    a3_total: usize,
    a4_max_abs_z: f64,
    a5_max_parity_err: f64,
    a5_min_obpi_excess: f64,
    a6_max_err: f64,
    a7_lambda0_rates: &[f64],
    a7_lambda1_rates: &[f64],
    m_star_records: &[MStarRecord],
    misspec_records: &[MisspecRecord],
    h1_p_daily: f64,
    h1_p_weekly: f64,
    h1_p_monthly: f64,
    h1_wd_t: f64,
    h1_mw_t: f64,
    h2_dd_diff: f64,
    h2_dd_t: f64,
    h2_vt_diff: f64,
    h2_vt_t: f64,
    h3_var_l3: f64,
    h3_var_linf: f64,
    h3_t: f64,
    neg_ctrl_max_err: f64,
    neg_ctrl_gaps: usize,
    criteria: &[CriterionRecord],
    grid_checksum_fnv1a: u64,
) -> std::io::Result<()> {
    let mut out = String::with_capacity(16384);
    out.push_str("{\n");
    out.push_str("  \"project\": \"day014d_cppi_portfolio_insurance\",\n");
    out.push_str(&format!("  \"seed\": {seed},\n"));
    out.push_str(&format!("  \"workers\": {workers},\n"));
    out.push_str(&format!("  \"n_sentinel\": {n_sentinel},\n"));
    out.push_str(&format!("  \"n_grid\": {n_grid},\n"));
    out.push_str(&format!("  \"spec_sha256\": \"{}\",\n", json_escape(spec_sha256)));
    out.push_str(&format!("  \"grid_checksum_fnv1a\": \"0x{grid_checksum_fnv1a:016x}\",\n"));

    out.push_str("  \"anchors\": {\n");
    out.push_str(&format!("    \"a1_max_rel_err\": {a1_max_rel_err:.6e},\n"));
    out.push_str(&format!("    \"a2_max_abs_z\": {a2_max_abs_z:.6},\n"));
    out.push_str(&format!("    \"a3_outliers_3se\": {a3_outliers},\n"));
    out.push_str(&format!("    \"a3_total_cells\": {a3_total},\n"));
    out.push_str(&format!("    \"a4_max_abs_z\": {a4_max_abs_z:.6},\n"));
    out.push_str(&format!("    \"a5_max_parity_err\": {a5_max_parity_err:.6e},\n"));
    out.push_str(&format!("    \"a5_min_obpi_excess\": {a5_min_obpi_excess:.6e},\n"));
    out.push_str(&format!("    \"a6_max_boundary_err\": {a6_max_err:.6e},\n"));
    out.push_str("    \"a7_lambda0_rates\": [");
    for (i, r) in a7_lambda0_rates.iter().enumerate() {
        if i > 0 {
            out.push_str(", ");
        }
        out.push_str(&format!("{r:.6}"));
    }
    out.push_str("],\n    \"a7_lambda1_rates\": [");
    for (i, r) in a7_lambda1_rates.iter().enumerate() {
        if i > 0 {
            out.push_str(", ");
        }
        out.push_str(&format!("{r:.6}"));
    }
    out.push_str("]\n  },\n");

    out.push_str("  \"hypotheses\": {\n");
    out.push_str(&format!(
        "    \"h1\": {{\"p_daily\": {h1_p_daily:.8}, \"p_weekly\": {h1_p_weekly:.8}, \"p_monthly\": {h1_p_monthly:.8}, \"t_weekly_minus_daily\": {h1_wd_t:.4}, \"t_monthly_minus_weekly\": {h1_mw_t:.4}}},\n"
    ));
    out.push_str(&format!(
        "    \"h2\": {{\"dd_diff_tipp_minus_cppi\": {h2_dd_diff:.8}, \"dd_t\": {h2_dd_t:.4}, \"vt_diff_tipp_minus_cppi\": {h2_vt_diff:.6}, \"vt_t\": {h2_vt_t:.4}}},\n"
    ));
    out.push_str(&format!(
        "    \"h3\": {{\"var_l3\": {h3_var_l3:.6}, \"var_linf\": {h3_var_linf:.6}, \"t_sqdev\": {h3_t:.4}}},\n"
    ));
    out.push_str(&format!(
        "    \"negative_control\": {{\"max_abs_err\": {neg_ctrl_max_err:.6e}, \"gaps\": {neg_ctrl_gaps}}}\n"
    ));
    out.push_str("  },\n");

    out.push_str("  \"m_star_budget\": [\n");
    for (i, rec) in m_star_records.iter().enumerate() {
        let comma = if i + 1 < m_star_records.len() { "," } else { "" };
        out.push_str(&format!(
            "    {{\"eps\": {:.6}, \"lambda\": {:.2}, \"T\": {:.1}, \"m_star\": {:.8}, \"residual\": {:.3e}, \"mc_p_gap\": {:.8}, \"mc_se\": {:.8}, \"falsifier_bound\": {:.8}, \"falsified\": {}, \"ev_mstar\": {:.6}, \"ev_m5\": {:.6}, \"budget_cost\": {:.6}}}{comma}\n",
            rec.eps,
            rec.lambda,
            rec.t_horizon,
            rec.m_star,
            rec.bisection_residual,
            rec.mc_p_gap,
            rec.mc_se_gap,
            rec.falsifier_bound,
            rec.falsified,
            rec.exact_ev_mstar,
            rec.exact_ev_unconstrained,
            rec.budget_cost
        ));
    }
    out.push_str("  ],\n");

    out.push_str("  \"lambda_misspecification\": [\n");
    for (i, rec) in misspec_records.iter().enumerate() {
        let comma = if i + 1 < misspec_records.len() { "," } else { "" };
        out.push_str(&format!(
            "    {{\"eps\": {:.6}, \"true_lambda\": {:.2}, \"assumed_lambda\": {:.2}, \"m_star\": {:.8}, \"realized_p_gap\": {:.8}, \"realized_se\": {:.8}}}{comma}\n",
            rec.eps, rec.true_lambda, rec.assumed_lambda, rec.m_star, rec.realized_p_gap, rec.realized_se
        ));
    }
    out.push_str("  ],\n");

    let n_pass = criteria.iter().filter(|c| c.status == "PASS").count();
    let n_fail = criteria.iter().filter(|c| c.status == "FAIL").count();
    let n_hampa = criteria.iter().filter(|c| c.status == "HAMPA").count();
    out.push_str(&format!(
        "  \"criteria_summary\": {{\"total\": {}, \"pass\": {n_pass}, \"fail\": {n_fail}, \"hampa\": {n_hampa}}},\n",
        criteria.len()
    ));
    out.push_str("  \"criteria\": [\n");
    for (i, c) in criteria.iter().enumerate() {
        let comma = if i + 1 < criteria.len() { "," } else { "" };
        out.push_str(&format!(
            "    {{\"id\": \"{}\", \"description\": \"{}\", \"status\": \"{}\", \"measured\": \"{}\", \"threshold\": \"{}\"}}{comma}\n",
            json_escape(&c.id),
            json_escape(&c.description),
            json_escape(&c.status),
            json_escape(&c.measured),
            json_escape(&c.threshold)
        ));
    }
    out.push_str("  ]\n}\n");

    fs::write(path, out)
}
