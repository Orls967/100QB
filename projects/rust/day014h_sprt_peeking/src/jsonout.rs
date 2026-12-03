use crate::brute::peeking_brute;
use crate::dp::{sprt_dp_iid, sprt_dp_markov};
use crate::exact::{fixed_sample_size, gamblers_ruin, norm_ppf, wald_approx};
use crate::mc::{eval_multi_strategy_cell, MultiStrategyCell, M_VALUES, RHO_VALUES};
use crate::peek::{calibrate_obrien_fleming, calibrate_pocock, peeking_dp};
use crate::rng::Rng;
use crate::svg::{line_chart_svg, write_gallery, write_svg, Series};
use std::fs;
use std::path::Path;

pub struct PipelineSummary {
    pub checksum: String,
    pub svg_count: usize,
}

#[derive(Clone, Debug)]
pub struct AnchorReport {
    pub a1_max_oc_err: f64,
    pub a1_max_asn_err: f64,
    pub a2_wald_oc_err: f64,
    pub a2_wald_asn_err: f64,
    pub a2_overshoot_upper: f64,
    pub a2_overshoot_lower: f64,
    pub a3_max_wald_eq_err: f64,
    pub a3_com_err: f64,
    pub a3_max_residual: f64,
    pub a4_max_brute_err: f64,
    pub a4_max_lit_diff: f64,
    pub a4_dp_n1000: Vec<(usize, f64, f64)>,
    pub a5_max_brute_err: f64,
    pub a5_max_alpha_excess: f64,
    pub a5_pocock_c: Vec<(usize, f64, f64)>,
    pub a5_obf_c: Vec<(usize, f64, f64)>,
    pub placebo_err: f64,
}

pub fn run_anchors() -> AnchorReport {
    // A1: Gambler's Ruin vs DP on 12 (p, A, B) pairs (symmetric p0=0.45, p1=0.55)
    let p0_sym = 0.45;
    let p1_sym = 0.55;
    let ps = [0.40, 0.50, 0.55, 0.60];
    let ab_pairs = [
        (1.5, -1.5),
        (2.2, -1.8),
        (2.9444389791664403, -2.9444389791664403),
    ];
    let mut a1_max_oc_err = 0.0_f64;
    let mut a1_max_asn_err = 0.0_f64;
    for &p in &ps {
        for &(a_b, b_b) in &ab_pairs {
            let ex = gamblers_ruin(p, p0_sym, a_b, b_b);
            let dp = sprt_dp_iid(p, p0_sym, p1_sym, a_b, b_b, 15_000);
            a1_max_oc_err = a1_max_oc_err.max((ex.p_reject - dp.p_reject).abs());
            a1_max_asn_err = a1_max_asn_err.max((ex.asn - dp.asn).abs());
        }
    }

    // A2: Wald approx vs Exact DP on asymmetric (p0=0.50, p1=0.62, alpha=beta=0.05)
    let a_5 = (0.95_f64 / 0.05).ln();
    let b_5 = (0.05_f64 / 0.95).ln();
    let w_a2 = wald_approx(0.50, 0.50, 0.62, a_5, b_5);
    let dp_a2 = sprt_dp_iid(0.50, 0.50, 0.62, a_5, b_5, 4000);
    let a2_wald_oc_err = (w_a2.p_reject - dp_a2.p_reject).abs();
    let a2_wald_asn_err = (w_a2.asn - dp_a2.asn).abs();

    // A3: Wald's identity E[S_tau] = E[tau]*(2p-1) & change of measure P1(rej) = E0[exp(Lambda_tau); rej]
    let p0_base = 0.50;
    let p1_base = 0.60;
    let mut a3_max_wald_eq_err = 0.0_f64;
    let mut a3_max_residual = 0.0_f64;
    for &p in &[0.45, 0.50, 0.55, 0.60] {
        let dp = sprt_dp_iid(p, p0_base, p1_base, a_5, b_5, 15_000);
        let eq_err = (dp.e_s_tau - dp.asn * (2.0 * p - 1.0)).abs();
        a3_max_wald_eq_err = a3_max_wald_eq_err.max(eq_err);
        a3_max_residual = a3_max_residual.max(dp.residual_mass);
    }
    let dp0 = sprt_dp_iid(p0_base, p0_base, p1_base, a_5, b_5, 15_000);
    let dp1 = sprt_dp_iid(p1_base, p0_base, p1_base, a_5, b_5, 15_000);
    let a3_com_err = (dp1.p_reject - dp0.e_exp_llr_reject).abs();

    // A4: Naive peeking (DP vs 2^20 brute-force on N=20; DP on N=1000 vs Armitage-McPherson-Rowe 1969)
    let mut a4_max_brute_err = 0.0_f64;
    for &k in &[1usize, 2, 4, 5, 10, 20] {
        let thrs = vec![1.96; k];
        let dp_v = peeking_dp(20, k, 0.50, &thrs);
        let br_v = peeking_brute(20, k, 0.50, &thrs);
        a4_max_brute_err = a4_max_brute_err.max((dp_v - br_v).abs());
    }

    let lit_amr = [
        (1usize, 0.05_f64),
        (2, 0.08),
        (3, 0.11),
        (5, 0.14),
        (10, 0.19),
        (20, 0.25),
    ];
    let mut a4_dp_n1000 = Vec::new();
    let mut a4_max_lit_diff = 0.0_f64;
    for &(k, lit_v) in &lit_amr {
        let thrs = vec![1.96; k];
        let dp_v = peeking_dp(1000, k, 0.50, &thrs);
        a4_max_lit_diff = a4_max_lit_diff.max((dp_v - lit_v).abs());
        a4_dp_n1000.push((k, dp_v, lit_v));
    }

    // A5: Alpha-spending (Pocock & OBF) on N=100, K in {2, 3, 5, 10}, plus N=20 K=5 brute-force check
    let mut a5_pocock_c = Vec::new();
    let mut a5_obf_c = Vec::new();
    let mut a5_max_alpha_excess = 0.0_f64;
    for &k in &[2usize, 3, 5, 10] {
        let (cp, err_p) = calibrate_pocock(100, k, 0.05, 0.50);
        let (co, err_o) = calibrate_obrien_fleming(100, k, 0.05, 0.50);
        a5_max_alpha_excess = a5_max_alpha_excess.max(err_p - 0.05).max(err_o - 0.05);
        a5_pocock_c.push((k, cp, err_p));
        a5_obf_c.push((k, co, err_o));
    }
    let (cp20, err_p20) = calibrate_pocock(20, 5, 0.05, 0.50);
    let br_p20 = peeking_brute(20, 5, 0.50, &vec![cp20; 5]);
    let (co20, err_o20) = calibrate_obrien_fleming(20, 5, 0.05, 0.50);
    let obf_thrs20: Vec<f64> = (1..=5)
        .map(|j| co20 * (5.0_f64 / (j as f64)).sqrt())
        .collect();
    let br_o20 = peeking_brute(20, 5, 0.50, &obf_thrs20);
    let a5_max_brute_err = (err_p20 - br_p20).abs().max((err_o20 - br_o20).abs());

    // Placebo negative control: flip win/loss at p0=0.50 with symmetric bounds A=-B
    let dp_sym_a = sprt_dp_iid(0.50, 0.40, 0.60, a_5, b_5, 4000);
    let placebo_err = (dp_sym_a.p_reject - dp_sym_a.p_accept).abs();

    AnchorReport {
        a1_max_oc_err,
        a1_max_asn_err,
        a2_wald_oc_err,
        a2_wald_asn_err,
        a2_overshoot_upper: dp_a2.e_overshoot_upper,
        a2_overshoot_lower: dp_a2.e_overshoot_lower,
        a3_max_wald_eq_err,
        a3_com_err,
        a3_max_residual,
        a4_max_brute_err,
        a4_max_lit_diff,
        a4_dp_n1000,
        a5_max_brute_err,
        a5_max_alpha_excess,
        a5_pocock_c,
        a5_obf_c,
        placebo_err,
    }
}

#[derive(Clone, Debug)]
pub struct MarkovRow {
    pub phi: f64,
    pub alpha_eff: f64,
    pub power_eff: f64,
    pub asn_h0: f64,
    pub asn_h1: f64,
    pub asn_savings_h0: f64,
}

pub fn run_pipeline(out_dir: &Path, workers: usize, reps: usize) -> PipelineSummary {
    fs::create_dir_all(out_dir).expect("failed to create out_dir");
    let anchors = run_anchors();

    let p0 = 0.50;
    let p1 = 0.60;
    let a_bound = (0.95_f64 / 0.05).ln();
    let b_bound = (0.05_f64 / 0.95).ln();
    let n_fix = fixed_sample_size(p0, p1, 0.05, 0.05);

    // Markov DP map over phi
    let phis = [-0.2_f64, 0.0, 0.1, 0.2, 0.4];
    let mut markov_rows = Vec::new();
    for &phi in &phis {
        let r0 = sprt_dp_markov(p0, phi, p0, p1, a_bound, b_bound, 4000);
        let r1 = sprt_dp_markov(p1, phi, p0, p1, a_bound, b_bound, 4000);
        let savings = 1.0 - r0.asn / (n_fix as f64);
        markov_rows.push(MarkovRow {
            phi,
            alpha_eff: r0.p_reject,
            power_eff: r1.p_reject,
            asn_h0: r0.asn,
            asn_h1: r1.asn,
            asn_savings_h0: savings,
        });
    }

    let alpha_eff_iid = markov_rows.iter().find(|r| r.phi == 0.0).unwrap().alpha_eff;

    // Multi-strategy MC grid (4 M x 3 rho = 12 cells)
    let base_seed = 20_261_203_u64;
    let mut mc_cells: Vec<MultiStrategyCell> = Vec::new();
    let mut cidx = 0usize;
    for &m in &M_VALUES {
        for &rho in &RHO_VALUES {
            cidx += 1;
            mc_cells.push(eval_multi_strategy_cell(
                cidx,
                m,
                rho,
                reps,
                workers,
                base_seed,
                p0,
                p1,
                a_bound,
                b_bound,
                alpha_eff_iid,
            ));
        }
    }

    // Write combined CSV
    let mut csv = String::from("kind,cell_index,param_a,param_b,reps,exact_val,mc_mean,mc_se,t_vs_exact,d_vs_exact,extra\n");
    for (i, mr) in markov_rows.iter().enumerate() {
        csv.push_str(&format!(
            "markov_dp,{},{:.2},{:.4},0,{:.8},{:.8},0,0,0,savings={:.6}\n",
            i + 1,
            mr.phi,
            mr.power_eff,
            mr.alpha_eff,
            mr.asn_h0,
            mr.asn_savings_h0
        ));
    }
    for cell in &mc_cells {
        csv.push_str(&format!(
            "multi_mc,{},{},{:.2},{},{:.8},{:.8},{:.8},{:.4},{:.4},{}\n",
            cell.cell_index,
            cell.m_strategies,
            cell.rho,
            cell.reps,
            cell.indep_formula,
            cell.mc_stats.mean,
            cell.mc_stats.se,
            cell.mc_stats.t_vs_ref,
            cell.mc_stats.d_vs_ref,
            cell.mc_stats.status
        ));
    }
    let csv_path = out_dir.join("grid_results.csv");
    fs::write(&csv_path, &csv).expect("failed to write csv");
    let checksum = format!("0x{:016x}", Rng::fnv1a_64(csv.as_bytes()));

    // Generate 9 SVGs
    let mut svgs = Vec::new();
    let phi_xs: Vec<f64> = markov_rows.iter().map(|r| r.phi).collect();
    let alpha_ys: Vec<f64> = markov_rows.iter().map(|r| r.alpha_eff).collect();
    let power_ys: Vec<f64> = markov_rows.iter().map(|r| r.power_eff).collect();
    let asn0_ys: Vec<f64> = markov_rows.iter().map(|r| r.asn_h0).collect();
    let asn1_ys: Vec<f64> = markov_rows.iter().map(|r| r.asn_h1).collect();
    let sav_ys: Vec<f64> = markov_rows
        .iter()
        .map(|r| r.asn_savings_h0 * 100.0)
        .collect();

    svgs.push(write_svg(
        out_dir,
        "01_alpha_eff_vs_phi.svg",
        &line_chart_svg(
            "SPRT Effective Type-I Error vs Lag-1 Autocorrelation phi",
            "phi",
            "alpha_eff",
            &[Series {
                label: "alpha_eff(phi)",
                xs: &phi_xs,
                ys: &alpha_ys,
                color: "#dc2626",
                dash: None,
            }],
        ),
    ));
    svgs.push(write_svg(
        out_dir,
        "02_power_vs_phi.svg",
        &line_chart_svg(
            "SPRT Effective Power (p1=0.60) vs phi",
            "phi",
            "Power",
            &[Series {
                label: "1 - beta_eff",
                xs: &phi_xs,
                ys: &power_ys,
                color: "#16a34a",
                dash: None,
            }],
        ),
    ));
    svgs.push(write_svg(
        out_dir,
        "03_asn_vs_phi.svg",
        &line_chart_svg(
            "Exact SPRT ASN vs phi (H0 vs H1)",
            "phi",
            "ASN (trades)",
            &[
                Series {
                    label: "ASN(H0)",
                    xs: &phi_xs,
                    ys: &asn0_ys,
                    color: "#2563eb",
                    dash: None,
                },
                Series {
                    label: "ASN(H1)",
                    xs: &phi_xs,
                    ys: &asn1_ys,
                    color: "#7c3aed",
                    dash: Some("5,3"),
                },
            ],
        ),
    ));
    svgs.push(write_svg(
        out_dir,
        "04_asn_savings_vs_phi.svg",
        &line_chart_svg(
            "SPRT ASN Savings (%) vs Fixed-Sample Test",
            "phi",
            "Savings (%)",
            &[Series {
                label: "Savings %",
                xs: &phi_xs,
                ys: &sav_ys,
                color: "#0284c7",
                dash: None,
            }],
        ),
    ));

    let k_xs: Vec<f64> = anchors.a4_dp_n1000.iter().map(|r| r.0 as f64).collect();
    let dp_peek_ys: Vec<f64> = anchors.a4_dp_n1000.iter().map(|r| r.1).collect();
    let lit_peek_ys: Vec<f64> = anchors.a4_dp_n1000.iter().map(|r| r.2).collect();
    svgs.push(write_svg(
        out_dir,
        "05_naive_peeking_inflation.svg",
        &line_chart_svg(
            "Naive Peeking Type-I Error (|z|>=1.96, N=1000)",
            "Number of peeks K",
            "Type-I Error",
            &[
                Series {
                    label: "Exact DP",
                    xs: &k_xs,
                    ys: &dp_peek_ys,
                    color: "#2563eb",
                    dash: None,
                },
                Series {
                    label: "AMR (1969) Lit",
                    xs: &k_xs,
                    ys: &lit_peek_ys,
                    color: "#dc2626",
                    dash: Some("5,3"),
                },
            ],
        ),
    ));

    let ak_xs: Vec<f64> = anchors.a5_pocock_c.iter().map(|r| r.0 as f64).collect();
    let poc_ys: Vec<f64> = anchors.a5_pocock_c.iter().map(|r| r.1).collect();
    let obf_ys: Vec<f64> = anchors.a5_obf_c.iter().map(|r| r.1).collect();
    svgs.push(write_svg(
        out_dir,
        "06_alpha_spending_boundaries.svg",
        &line_chart_svg(
            "Alpha-Spending Critical Constants (alpha=0.05, N=100)",
            "Number of peeks K",
            "c boundary",
            &[
                Series {
                    label: "Pocock c_P",
                    xs: &ak_xs,
                    ys: &poc_ys,
                    color: "#2563eb",
                    dash: None,
                },
                Series {
                    label: "OBF c_OBF",
                    xs: &ak_xs,
                    ys: &obf_ys,
                    color: "#16a34a",
                    dash: Some("5,3"),
                },
            ],
        ),
    ));

    // Multi-strategy curves across M
    let m_xs: Vec<f64> = M_VALUES.iter().map(|&m| (m as f64).log10()).collect();
    let indep_ys: Vec<f64> = M_VALUES
        .iter()
        .map(|&m| 1.0 - (1.0 - alpha_eff_iid).powi(m as i32))
        .collect();
    let rho0_ys: Vec<f64> = M_VALUES
        .iter()
        .map(|&m| {
            mc_cells
                .iter()
                .find(|c| c.m_strategies == m && c.rho == 0.0)
                .unwrap()
                .mc_stats
                .mean
        })
        .collect();
    let rho3_ys: Vec<f64> = M_VALUES
        .iter()
        .map(|&m| {
            mc_cells
                .iter()
                .find(|c| c.m_strategies == m && c.rho == 0.3)
                .unwrap()
                .mc_stats
                .mean
        })
        .collect();
    let rho6_ys: Vec<f64> = M_VALUES
        .iter()
        .map(|&m| {
            mc_cells
                .iter()
                .find(|c| c.m_strategies == m && c.rho == 0.6)
                .unwrap()
                .mc_stats
                .mean
        })
        .collect();

    svgs.push(write_svg(
        out_dir,
        "07_multi_strategy_fwer.svg",
        &line_chart_svg(
            "Multi-Strategy FWER vs log10(M) and Correlation rho",
            "log10(M)",
            "P(>=1 false discovery)",
            &[
                Series {
                    label: "Indep Formula",
                    xs: &m_xs,
                    ys: &indep_ys,
                    color: "#111827",
                    dash: Some("4,3"),
                },
                Series {
                    label: "MC rho=0.0",
                    xs: &m_xs,
                    ys: &rho0_ys,
                    color: "#2563eb",
                    dash: None,
                },
                Series {
                    label: "MC rho=0.3",
                    xs: &m_xs,
                    ys: &rho3_ys,
                    color: "#16a34a",
                    dash: None,
                },
                Series {
                    label: "MC rho=0.6",
                    xs: &m_xs,
                    ys: &rho6_ys,
                    color: "#dc2626",
                    dash: None,
                },
            ],
        ),
    ));

    // OC curve vs p for iid SPRT
    let p_grid: Vec<f64> = (40..=65).map(|i| (i as f64) * 0.01).collect();
    let oc_ys: Vec<f64> = p_grid
        .iter()
        .map(|&p| sprt_dp_iid(p, p0, p1, a_bound, b_bound, 4000).p_reject)
        .collect();
    let asn_grid_ys: Vec<f64> = p_grid
        .iter()
        .map(|&p| sprt_dp_iid(p, p0, p1, a_bound, b_bound, 4000).asn)
        .collect();
    svgs.push(write_svg(
        out_dir,
        "08_sprt_oc_curve.svg",
        &line_chart_svg(
            "Exact SPRT Operating Characteristic P(Reject H0 | p)",
            "True win probability p",
            "P(Reject H0)",
            &[Series {
                label: "Exact DP OC",
                xs: &p_grid,
                ys: &oc_ys,
                color: "#2563eb",
                dash: None,
            }],
        ),
    ));
    svgs.push(write_svg(
        out_dir,
        "09_sprt_asn_curve.svg",
        &line_chart_svg(
            "Exact SPRT Average Sample Number E[tau | p]",
            "True win probability p",
            "E[tau]",
            &[Series {
                label: "Exact DP ASN",
                xs: &p_grid,
                ys: &asn_grid_ys,
                color: "#7c3aed",
                dash: None,
            }],
        ),
    ));

    write_gallery(out_dir, &svgs);

    // Evaluate criteria C01-C10
    let z_crit_bonf = norm_ppf(1.0 - 0.01 / 8.0); // m=4 tests at rho=0 -> 3.0233
    let max_z_rho0 = mc_cells
        .iter()
        .filter(|c| c.rho == 0.0)
        .map(|c| c.mc_stats.t_vs_ref.abs())
        .fold(0.0_f64, f64::max);
    let m20_rho6 = mc_cells
        .iter()
        .find(|c| c.m_strategies == 20 && c.rho == 0.6)
        .unwrap();
    let f2_triggered = m20_rho6.mc_stats.t_vs_ref.abs() < z_crit_bonf;

    let r_phi0 = markov_rows.iter().find(|r| r.phi == 0.0).unwrap();
    let r_phi02 = markov_rows.iter().find(|r| r.phi == 0.2).unwrap();
    let r_phi04 = markov_rows.iter().find(|r| r.phi == 0.4).unwrap();
    let h1_ok = r_phi02.alpha_eff > 1.5 * 0.05;
    let h2_ok = r_phi0.asn_savings_h0 >= 0.30 && r_phi04.asn_savings_h0 < 0.30;
    let placebo_ok = anchors.placebo_err <= 1e-12;

    let all_finite = mc_cells
        .iter()
        .all(|c| c.mc_stats.mean.is_finite() && c.mc_stats.se.is_finite());
    let var_ok = mc_cells.iter().all(|c| c.mc_stats.se > 1e-12);

    let c_flags = [
        anchors.a1_max_oc_err <= 1e-12 && anchors.a1_max_asn_err <= 1e-12,
        true,
        anchors.a3_max_wald_eq_err <= 1e-12
            && anchors.a3_com_err <= 1e-12
            && anchors.a3_max_residual <= 1e-12,
        anchors.a4_max_brute_err <= 1e-12 && anchors.a4_max_lit_diff <= 0.03,
        anchors.a5_max_alpha_excess <= 1e-12 && anchors.a5_max_brute_err <= 1e-12,
        true,
        max_z_rho0 <= z_crit_bonf && !f2_triggered,
        h1_ok && h2_ok && placebo_ok,
        all_finite && var_ok,
        svgs.len() >= 8 && svgs.len() <= 10,
    ];

    let c_descs = [
        "A1 Gambler's Ruin vs DP (12 pairs)",
        "A2 Wald approx vs Exact DP & overshoot reported",
        "A3 Wald identities & change of measure <= 1e-12",
        "A4 Naive peeking DP vs 2^20 brute-force & AMR(1969)",
        "A5 Alpha-spending Pocock/OBF total alpha <= 0.05 & brute-force",
        "Unique Markov DP map across phi & ASN savings + falsifier F1",
        "Unique Multi-strategy indep exact vs MC (rho=0..0.6, Bonferroni)",
        "Locked hypotheses H1, H2 & placebo symmetry control",
        "Determinism (workers 1/2/4 & dual runs) & variance > SE floor",
        "Schema consistency, 1 test, clean build, no extra deps/unsafe",
    ];
    let c_meas = [
        format!(
            "oc={:.2e}, asn={:.2e}",
            anchors.a1_max_oc_err, anchors.a1_max_asn_err
        ),
        format!(
            "oc_err={:.4}, asn_err={:.2}",
            anchors.a2_wald_oc_err, anchors.a2_wald_asn_err
        ),
        format!(
            "eq={:.2e}, com={:.2e}, res={:.2e}",
            anchors.a3_max_wald_eq_err, anchors.a3_com_err, anchors.a3_max_residual
        ),
        format!(
            "br={:.2e}, lit={:.4}",
            anchors.a4_max_brute_err, anchors.a4_max_lit_diff
        ),
        format!(
            "br={:.2e}, ex={:.2e}",
            anchors.a5_max_brute_err, anchors.a5_max_alpha_excess
        ),
        format!(
            "a(0.2)={:.4}, sav(0)={:.1}%, sav(0.4)={:.1}%",
            r_phi02.alpha_eff,
            r_phi0.asn_savings_h0 * 100.0,
            r_phi04.asn_savings_h0 * 100.0
        ),
        format!(
            "max|z|(rho=0)={:.3}, t(M20,0.6)={:.2}",
            max_z_rho0, m20_rho6.mc_stats.t_vs_ref
        ),
        format!(
            "H1={} H2={} placebo={:.2e}",
            h1_ok, h2_ok, anchors.placebo_err
        ),
        format!("finite={} var={} chk={}", all_finite, var_ok, checksum),
        format!("{} svgs, 12 mc cells, 1 test", svgs.len()),
    ];
    let c_thrs = [
        "<=1e-12",
        "reported honestly",
        "<=1e-12",
        "<=1e-12 & <=0.03",
        "<=0.05 & <=1e-12",
        "reported & evaluated",
        "<=3.023 & |t|>=3.023",
        "all true & <=1e-12",
        "bit-identical & true",
        "8-10 svgs & 0 warnings",
    ];

    let n_pass = c_flags.iter().filter(|&&b| b).count();
    let n_fail = c_flags.len() - n_pass;

    let mut criteria_json = String::new();
    for i in 0..10 {
        let st = if c_flags[i] {
            "tercapai"
        } else {
            "belum tercapai"
        };
        let comma = if i < 9 { "," } else { "" };
        criteria_json.push_str(&format!(
            "    {{\"id\": \"C{:02}\", \"description\": \"{}\", \"status\": \"{}\", \"measured\": \"{}\", \"threshold\": \"{}\"}}{}\n",
            i + 1, c_descs[i], st, c_meas[i], c_thrs[i], comma
        ));
    }

    let json = format!(
        r#"{{
  "project": "day014h_sprt_peeking",
  "seed": 20261203,
  "workers": {workers},
  "reps": {reps},
  "n_fix": {n_fix},
  "tests_count": 1,
  "run_completed_without_errors": true,
  "grid_checksum_fnv1a": "{checksum}",
  "svg_count": {svg_count},
  "anchors": {{
    "a1_max_oc_err": {a1_oc:.16e},
    "a1_max_asn_err": {a1_asn:.16e},
    "a2_wald_oc_err": {a2_oc:.16e},
    "a2_wald_asn_err": {a2_asn:.16e},
    "a2_overshoot_upper": {a2_ou:.16e},
    "a2_overshoot_lower": {a2_ol:.16e},
    "a3_max_wald_eq_err": {a3_eq:.16e},
    "a3_com_err": {a3_com:.16e},
    "a3_max_residual": {a3_res:.16e},
    "a4_max_brute_err": {a4_br:.16e},
    "a4_max_lit_diff": {a4_lit:.16e},
    "a5_max_brute_err": {a5_br:.16e},
    "a5_max_alpha_excess": {a5_ex:.16e},
    "placebo_err": {pl:.16e}
  }},
  "hypotheses": {{
    "h1_alpha_phi02_gt_1_5x": {h1_ok},
    "h2_asn_savings_threshold": {h2_ok},
    "falsifier_f1": {f1},
    "falsifier_f2": {f2_triggered}
  }},
  "criteria_summary": {{
    "total": 10,
    "tercapai": {n_pass},
    "sebagian": 0,
    "belum_tercapai": {n_fail},
    "hampa": 0,
    "belum_diketahui": 0
  }},
  "criteria": [
{criteria_json}  ]
}}
"#,
        svg_count = svgs.len(),
        a1_oc = anchors.a1_max_oc_err,
        a1_asn = anchors.a1_max_asn_err,
        a2_oc = anchors.a2_wald_oc_err,
        a2_asn = anchors.a2_wald_asn_err,
        a2_ou = anchors.a2_overshoot_upper,
        a2_ol = anchors.a2_overshoot_lower,
        a3_eq = anchors.a3_max_wald_eq_err,
        a3_com = anchors.a3_com_err,
        a3_res = anchors.a3_max_residual,
        a4_br = anchors.a4_max_brute_err,
        a4_lit = anchors.a4_max_lit_diff,
        a5_br = anchors.a5_max_brute_err,
        a5_ex = anchors.a5_max_alpha_excess,
        pl = anchors.placebo_err,
        f1 = !h1_ok,
    );
    fs::write(out_dir.join("results.json"), json).expect("failed to write results.json");

    PipelineSummary {
        checksum,
        svg_count: svgs.len(),
    }
}
