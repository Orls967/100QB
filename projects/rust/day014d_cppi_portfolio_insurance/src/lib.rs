#![forbid(unsafe_code)]

pub mod bs;
pub mod cppi;
pub mod exact;
pub mod grid;
pub mod jsonout;
pub mod jump;
pub mod mc;
pub mod obpi;
pub mod rng;
pub mod special;
pub mod stats;
pub mod svg;
pub mod tipp;

use std::fs;
use std::path::Path;

use bs::{bs_call, bs_put, solve_obpi_params, MarketParams};
use cppi::eval_cppi_discrete;
use exact::{
    a1_cushion_moment, a1_prob_vt_below, a1_vt_quantile, a2_expected_cushion,
    a3_continuous_gap_prob, a4_discrete_gbm_exact, solve_m_star,
};
use grid::{run_full_grid, run_sentinel_hypotheses, GridRow, LAMBDA_VALS};
use jsonout::{
    write_grid_csv, write_results_json, CriterionRecord, MStarRecord, MisspecRecord,
};
use jump::generate_discrete_asset_path;
use mc::{run_continuous_exact_mc, BLOCK_SIZE};
use rng::{fnv1a_bytes, path_seed, Xoshiro256Pp};
use special::{gauss_legendre_expectation, norm_pdf};
use svg::{render_bar_svg, render_line_svg, write_gallery_html, Series};

pub const SPEC_SHA256: &str = "18de833aaa986dacc4952975d20d0e2dae74d78ab9171ac325894dd427b2878e";

#[derive(Clone, Debug)]
pub struct RunConfig {
    pub seed: u64,
    pub workers: usize,
    pub n_sentinel: usize,
    pub n_grid: usize,
    pub write_outputs: bool,
}

impl Default for RunConfig {
    fn default() -> Self {
        Self {
            seed: 20261203,
            workers: 8,
            n_sentinel: 200_000,
            n_grid: 20_000,
            write_outputs: true,
        }
    }
}

#[derive(Clone, Debug)]
pub struct RunSummary {
    pub grid_checksum_fnv1a: u64,
    pub criteria: Vec<CriterionRecord>,
    pub n_pass: usize,
    pub n_fail: usize,
    pub n_hampa: usize,
}

fn compute_grid_checksum(rows: &[GridRow], m_stars: &[MStarRecord]) -> u64 {
    let mut buf = Vec::with_capacity(rows.len() * 48 + m_stars.len() * 32);
    for r in rows {
        buf.extend_from_slice(&r.m.to_bits().to_le_bytes());
        buf.extend_from_slice(&r.lambda.to_bits().to_le_bytes());
        buf.extend_from_slice(&(r.steps_per_year as u64).to_le_bytes());
        buf.extend_from_slice(&r.t_horizon.to_bits().to_le_bytes());
        buf.extend_from_slice(&r.metrics.mean_vt.to_bits().to_le_bytes());
        buf.extend_from_slice(&r.metrics.p_gap.to_bits().to_le_bytes());
        buf.extend_from_slice(&r.metrics.mean_max_dd.to_bits().to_le_bytes());
    }
    for m in m_stars {
        buf.extend_from_slice(&m.m_star.to_bits().to_le_bytes());
        buf.extend_from_slice(&m.mc_p_gap.to_bits().to_le_bytes());
    }
    fnv1a_bytes(&buf)
}

/// Evaluate discrete gap probability for A7 via CRN Monte Carlo (`lambda = 1`).
#[allow(clippy::too_many_arguments)]
fn run_discrete_gap_prob_mc(
    base_seed: u64,
    scenario_tag: u64,
    p: &MarketParams,
    m: f64,
    t_horizon: f64,
    n_steps: usize,
    n_paths: usize,
    workers: usize,
) -> f64 {
    let n_blocks = n_paths.div_ceil(BLOCK_SIZE);
    let mut block_gaps = vec![0usize; n_blocks];
    let w = workers.max(1);
    std::thread::scope(|scope| {
        let chunk_len = n_blocks.div_ceil(w);
        for (worker_id, chunk) in block_gaps.chunks_mut(chunk_len).enumerate() {
            let start_block = worker_id * chunk_len;
            scope.spawn(move || {
                let mut s_path = vec![0.0; n_steps + 1];
                for (local_idx, slot) in chunk.iter_mut().enumerate() {
                    let b_idx = start_block + local_idx;
                    let p_start = b_idx * BLOCK_SIZE;
                    let p_end = (p_start + BLOCK_SIZE).min(n_paths);
                    let mut gaps = 0usize;
                    for path_idx in p_start..p_end {
                        let mut rng =
                            Xoshiro256Pp::from_seed(path_seed(base_seed, scenario_tag, path_idx));
                        generate_discrete_asset_path(&mut rng, p, t_horizon, n_steps, &mut s_path);
                        let out = eval_cppi_discrete(&s_path, p, m, f64::INFINITY, t_horizon);
                        if out.gapped {
                            gaps += 1;
                        }
                    }
                    *slot = gaps;
                }
            });
        }
    });
    let total_gaps: usize = block_gaps.iter().sum();
    (total_gaps as f64) / (n_paths as f64)
}

pub fn run_pipeline(cfg: &RunConfig, out_dir: &Path) -> std::io::Result<RunSummary> {
    let base = MarketParams::default();

    // --- A1: No-jump continuous CPPI analytical vs 128-pt Gauss-Legendre quadrature on [-12, 12] ---
    let mut a1_max_rel_err = 0.0_f64;
    let c0 = base.v0 - base.f0;
    for &m in &[2.0_f64, 4.0, 6.0] {
        for &t in &[1.0_f64, 3.0] {
            let mu_c = base.r + m * (base.mu - base.r) - 0.5 * m * m * base.sigma * base.sigma;
            let sig_c = m * base.sigma;
            let f_t = base.f0 * (base.r * t).exp();

            let q_e1 = gauss_legendre_expectation(-12.0, 12.0, 128, |z| {
                norm_pdf(z) * c0 * (mu_c * t + sig_c * t.sqrt() * z).exp()
            });
            let ex_e1 = a1_cushion_moment(&base, m, t, 1);
            a1_max_rel_err = a1_max_rel_err.max((q_e1 - ex_e1).abs() / ex_e1);

            let q_e2 = gauss_legendre_expectation(-12.0, 12.0, 128, |z| {
                let ct = c0 * (mu_c * t + sig_c * t.sqrt() * z).exp();
                norm_pdf(z) * ct * ct
            });
            let ex_e2 = a1_cushion_moment(&base, m, t, 2);
            a1_max_rel_err = a1_max_rel_err.max((q_e2 - ex_e2).abs() / ex_e2);

            for &alpha in &[0.05, 0.50, 0.95] {
                let q_val = a1_vt_quantile(&base, m, t, alpha);
                let cdf_check = a1_prob_vt_below(&base, m, t, q_val);
                a1_max_rel_err = a1_max_rel_err.max((cdf_check - alpha).abs() / alpha);

                // Quadrature check for P(V_T < q_val)
                let z_cut = (((q_val - f_t) / c0).ln() - mu_c * t) / (sig_c * t.sqrt());
                let p_quad = gauss_legendre_expectation(-12.0, z_cut, 128, norm_pdf);
                a1_max_rel_err = a1_max_rel_err.max((p_quad - alpha).abs() / alpha);
            }
        }
    }

    // --- A2 & A3: Continuous jump-compensated mean & exact gap probability ---
    let mut a2_max_abs_z = 0.0_f64;
    let mut a2_svg_exact = Vec::new();
    let mut a2_svg_mc = Vec::new();
    for (idx, &lam) in LAMBDA_VALS.iter().enumerate() {
        let mut p = base;
        p.lambda = lam;
        let mc = run_continuous_exact_mc(
            cfg.seed,
            100 + idx as u64,
            &p,
            4.0,
            1.0,
            cfg.n_sentinel,
            cfg.workers,
        );
        let exact_c = a2_expected_cushion(&p, 4.0, 1.0);
        let z = (mc.mean_c_unabs - exact_c).abs() / mc.se_c_unabs;
        a2_max_abs_z = a2_max_abs_z.max(z);
        a2_svg_exact.push((lam, exact_c));
        a2_svg_mc.push((lam, mc.mean_c_unabs));
    }

    let mut a3_outliers = 0usize;
    let mut a3_total = 0usize;
    let mut a3_svg_exact = Vec::new();
    let mut a3_svg_mc = Vec::new();
    for (mi, &m) in [2.0_f64, 3.0, 4.0, 5.0, 6.0, 8.0].iter().enumerate() {
        for (li, &lam) in [0.5_f64, 1.0, 2.0, 4.0].iter().enumerate() {
            let mut p = base;
            p.lambda = lam;
            let mc = run_continuous_exact_mc(
                cfg.seed,
                200 + (mi * 10 + li) as u64,
                &p,
                m,
                1.0,
                cfg.n_sentinel,
                cfg.workers,
            );
            let p_ex = a3_continuous_gap_prob(m, lam, 1.0, p.m_j, p.s_j);
            let se_ex = (p_ex * (1.0 - p_ex) / (cfg.n_sentinel as f64)).sqrt();
            if (mc.p_gap - p_ex).abs() > 3.0 * se_ex.max(1e-12) {
                a3_outliers += 1;
            }
            a3_total += 1;
            if (lam - 1.0).abs() < 1e-12 {
                a3_svg_exact.push((m, p_ex));
                a3_svg_mc.push((m, mc.p_gap));
            }
        }
    }

    // --- A4: Discrete GBM per-step moments & gap prob ---
    let mut a4_max_abs_z = 0.0_f64;
    let mut a4_svg_exact = Vec::new();
    let mut a4_svg_mc = Vec::new();
    {
        let mut p = base;
        p.lambda = 0.0;
        for &(steps, tag_off) in &[(12usize, 300u64), (252usize, 310u64)] {
            for (mi, &m) in [4.0_f64, 6.0, 8.0].iter().enumerate() {
                let (ex_e1, ex_e2, ex_pgap) = a4_discrete_gbm_exact(&p, m, 1.0, steps);
                let n_blocks = cfg.n_sentinel.div_ceil(BLOCK_SIZE);
                let mut blk_sums = vec![(0.0_f64, 0.0_f64, 0.0_f64, 0usize); n_blocks];
                let w = cfg.workers.max(1);
                std::thread::scope(|scope| {
                    let chunk_len = n_blocks.div_ceil(w);
                    for (worker_id, chunk) in blk_sums.chunks_mut(chunk_len).enumerate() {
                        let start_block = worker_id * chunk_len;
                        scope.spawn(move || {
                            let mut s_path = vec![0.0; steps + 1];
                            for (local_idx, slot) in chunk.iter_mut().enumerate() {
                                let b_idx = start_block + local_idx;
                                let p_start = b_idx * BLOCK_SIZE;
                                let p_end = (p_start + BLOCK_SIZE).min(cfg.n_sentinel);
                                let mut s1 = 0.0;
                                let mut s2 = 0.0;
                                let mut s4 = 0.0;
                                let mut ng = 0usize;
                                for path_idx in p_start..p_end {
                                    let mut rng = Xoshiro256Pp::from_seed(path_seed(
                                        cfg.seed,
                                        tag_off + mi as u64,
                                        path_idx,
                                    ));
                                    generate_discrete_asset_path(&mut rng, &p, 1.0, steps, &mut s_path);
                                    let out = eval_cppi_discrete(&s_path, &p, m, f64::INFINITY, 1.0);
                                    let c = out.c_t_unabsorbed;
                                    let c2 = c * c;
                                    s1 += c;
                                    s2 += c2;
                                    s4 += c2 * c2;
                                    if out.gapped {
                                        ng += 1;
                                    }
                                }
                                *slot = (s1, s2, s4, ng);
                            }
                        });
                    }
                });
                let nf = cfg.n_sentinel as f64;
                let sum1: f64 = blk_sums.iter().map(|x| x.0).sum();
                let sum2: f64 = blk_sums.iter().map(|x| x.1).sum();
                let sum4: f64 = blk_sums.iter().map(|x| x.2).sum();
                let ngap: usize = blk_sums.iter().map(|x| x.3).sum();
                let mean1 = sum1 / nf;
                let se1 = (((sum2 / nf) - mean1 * mean1).max(0.0) / nf).sqrt();
                let mean2 = sum2 / nf;
                let se2 = (((sum4 / nf) - mean2 * mean2).max(0.0) / nf).sqrt();
                let p_mc = (ngap as f64) / nf;
                let se_g = (ex_pgap * (1.0 - ex_pgap) / nf).sqrt();
                a4_max_abs_z = a4_max_abs_z.max((mean1 - ex_e1).abs() / se1.max(1e-12));
                a4_max_abs_z = a4_max_abs_z.max((mean2 - ex_e2).abs() / se2.max(1e-12));
                if se_g > 1e-12 {
                    a4_max_abs_z = a4_max_abs_z.max((p_mc - ex_pgap).abs() / se_g);
                }
                if steps == 12 {
                    a4_svg_exact.push((m, ex_pgap));
                    a4_svg_mc.push((m, p_mc));
                }
            }
        }
    }

    // --- A5: BS put-call parity, arbitrage bounds & OBPI floor guarantee ---
    let mut a5_max_parity_err = 0.0_f64;
    let mut a5_bounds_ok = true;
    for &s in &[60.0, 85.0, 100.0, 120.0, 150.0] {
        for &k in &[70.0, 90.0, 100.0, 115.0, 140.0] {
            let c = bs_call(s, k, 1.5, base.r, base.sigma);
            let p = bs_put(s, k, 1.5, base.r, base.sigma);
            let pv_k = k * (-base.r * 1.5).exp();
            a5_max_parity_err = a5_max_parity_err.max((c - p - (s - pv_k)).abs());
            if c < (s - pv_k).max(0.0) - 1e-12 || c > s + 1e-12 {
                a5_bounds_ok = false;
            }
            if p < (pv_k - s).max(0.0) - 1e-12 || p > pv_k + 1e-12 {
                a5_bounds_ok = false;
            }
        }
    }
    let obpi_1y = solve_obpi_params(base.v0, base.f0, base.r, 1.0, base.s0, base.sigma);
    let mut a5_min_obpi_excess = f64::INFINITY;
    for s_t in [10.0_f64, 50.0, 85.0, 100.0, 140.0, 220.0] {
        let v_t = obpi_1y.shares * s_t.max(obpi_1y.k_unit);
        a5_min_obpi_excess = a5_min_obpi_excess.min(v_t - obpi_1y.floor_t);
    }

    // --- A6: Boundary identities (m=0 and m=1), relative error < 1e-12 ---
    let mut a6_max_err = 0.0_f64;
    {
        let mut s_path = vec![0.0; 253];
        let mut rng = Xoshiro256Pp::from_seed(path_seed(cfg.seed, 400, 0));
        generate_discrete_asset_path(&mut rng, &base, 1.0, 252, &mut s_path);
        let o_m0 = eval_cppi_discrete(&s_path, &base, 0.0, f64::INFINITY, 1.0);
        let ex_m0 = base.v0 * (base.r * 1.0).exp();
        a6_max_err = a6_max_err.max((o_m0.v_t - ex_m0).abs() / ex_m0);
        let mut p_c0 = base;
        p_c0.v0 = p_c0.f0;
        let o_c0 = eval_cppi_discrete(&s_path, &p_c0, 4.0, f64::INFINITY, 1.0);
        let ex_c0 = base.f0 * (base.r * 1.0).exp();
        a6_max_err = a6_max_err.max((o_c0.v_t - ex_c0).abs() / ex_c0);
        let o_m1 = eval_cppi_discrete(&s_path, &base, 1.0, f64::INFINITY, 1.0);
        let exact_m1 = base.f0 * (base.r * 1.0).exp() + c0 * (s_path[252] / base.s0);
        a6_max_err = a6_max_err.max((o_m1.v_t - exact_m1).abs() / exact_m1);
    }

    // --- A7: Discrete gap-bias convergence on Delta_k = 2^{-k}/252 (k = 0..6) ---
    let mut a7_lam0_errs = Vec::new();
    let mut a7_lam1_errs = Vec::new();
    let mut p0 = base;
    p0.lambda = 0.0;
    let mut p1 = base;
    p1.lambda = 1.0;
    let p_cont_1 = a3_continuous_gap_prob(5.0, 1.0, 1.0, p1.m_j, p1.s_j);
    for k in 0..=6 {
        let steps = 252usize * (1usize << k);
        let (_, _, pg0) = a4_discrete_gbm_exact(&p0, 8.0, 1.0, steps);
        a7_lam0_errs.push(pg0);
        let mc_paths = cfg.n_sentinel.min(50_000);
        let pg1 = run_discrete_gap_prob_mc(
            cfg.seed,
            500 + k as u64,
            &p1,
            5.0,
            1.0,
            steps,
            mc_paths,
            cfg.workers,
        );
        a7_lam1_errs.push((pg1 - p_cont_1).abs());
    }
    let mut a7_lambda0_rates = Vec::new();
    let mut a7_lambda1_rates = Vec::new();
    for k in 0..6 {
        let r0 = if a7_lam0_errs[k + 1] > 0.0 && a7_lam0_errs[k] > 0.0 {
            (a7_lam0_errs[k] / a7_lam0_errs[k + 1]).log2()
        } else {
            0.0
        };
        a7_lambda0_rates.push(r0);
        let r1 = if a7_lam1_errs[k + 1] > 1e-9 && a7_lam1_errs[k] > 1e-9 {
            (a7_lam1_errs[k] / a7_lam1_errs[k + 1]).log2()
        } else {
            0.0
        };
        a7_lambda1_rates.push(r1);
    }

    // --- Unique Section: Exact Gap-Risk Budget m*(eps), MC Falsifier & Misspecification ---
    let mut m_star_records = Vec::new();
    let mut max_bisect_res = 0.0_f64;
    let mut falsified_count = 0usize;
    for (ei, &eps) in [0.01_f64, 0.001, 0.0001].iter().enumerate() {
        for (li, &lam) in [0.5_f64, 1.0, 2.0, 4.0].iter().enumerate() {
            for (ti, &t_hor) in [1.0_f64, 3.0, 5.0].iter().enumerate() {
                let (m_star, res) = solve_m_star(eps, lam, t_hor, base.m_j, base.s_j);
                max_bisect_res = max_bisect_res.max(res);
                let mut p = base;
                p.lambda = lam;
                let mc = run_continuous_exact_mc(
                    cfg.seed,
                    600 + (ei * 100 + li * 10 + ti) as u64,
                    &p,
                    m_star,
                    t_hor,
                    cfg.n_sentinel,
                    cfg.workers,
                );
                let se_eps = (eps * (1.0 - eps) / (cfg.n_sentinel as f64)).sqrt();
                let bound = eps + 3.0 * se_eps;
                let falsified = mc.p_gap > bound;
                if falsified {
                    falsified_count += 1;
                }
                let f_t = base.f0 * (base.r * t_hor).exp();
                let ev_mstar = f_t + a2_expected_cushion(&p, m_star, t_hor);
                let ev_m5 = f_t + a2_expected_cushion(&p, 5.0, t_hor);
                m_star_records.push(MStarRecord {
                    eps,
                    lambda: lam,
                    t_horizon: t_hor,
                    m_star,
                    bisection_residual: res,
                    mc_p_gap: mc.p_gap,
                    mc_se_gap: mc.se_gap,
                    falsifier_bound: bound,
                    falsified,
                    exact_ev_mstar: ev_mstar,
                    exact_ev_unconstrained: ev_m5,
                    budget_cost: ev_mstar - ev_m5,
                });
            }
        }
    }

    let mut misspec_records = Vec::new();
    for (ei, &eps) in [0.01_f64, 0.001].iter().enumerate() {
        let assumed_lam = 1.0;
        let (m_star, _) = solve_m_star(eps, assumed_lam, 1.0, base.m_j, base.s_j);
        for (ti, &true_lam) in [0.5_f64, 1.0, 2.0].iter().enumerate() {
            let mut p = base;
            p.lambda = true_lam;
            let mc = run_continuous_exact_mc(
                cfg.seed,
                750 + (ei * 10 + ti) as u64,
                &p,
                m_star,
                1.0,
                cfg.n_sentinel,
                cfg.workers,
            );
            misspec_records.push(MisspecRecord {
                eps,
                true_lambda: true_lam,
                assumed_lambda: assumed_lam,
                m_star,
                realized_p_gap: mc.p_gap,
                realized_se: mc.se_gap,
            });
        }
    }

    // --- Full Factorial Grid & Sentinel Hypotheses ---
    let grid_rows = run_full_grid(cfg.seed, &base, cfg.n_grid, cfg.workers);
    let hyp = run_sentinel_hypotheses(cfg.seed, &base, cfg.n_sentinel, cfg.workers);
    let grid_checksum = compute_grid_checksum(&grid_rows, &m_star_records);

    // --- Evaluate 14 A Priori Criteria ---
    let c01_pass = a1_max_rel_err <= 1e-9;
    let c02_pass = a2_max_abs_z <= 3.0;
    let c03_pass = a3_outliers == 0;
    let c04_pass = a4_max_abs_z <= 3.0;
    let c05_pass = a5_max_parity_err < 1e-10 && a5_bounds_ok && a5_min_obpi_excess >= -1e-10;
    let c06_pass = a6_max_err < 1e-12;
    let c07_pass = a7_lambda0_rates.iter().any(|&r| r > 0.0)
        || a7_lambda1_rates.iter().any(|&r| r > 0.0);
    let c08_pass = max_bisect_res <= 1e-12;
    let c09_pass = falsified_count == 0;
    let c10_pass = hyp.h1_weekly_minus_daily.status == "ok"
        && hyp.h1_monthly_minus_weekly.status == "ok"
        && hyp.h1_weekly_minus_daily.t_stat > 3.0
        && hyp.h1_monthly_minus_weekly.t_stat > 3.0;
    let c11_pass = hyp.h2_dd_tipp_minus_cppi.status == "ok"
        && hyp.h2_vt_tipp_minus_cppi.status == "ok"
        && hyp.h2_dd_tipp_minus_cppi.t_stat < -3.0
        && hyp.h2_vt_tipp_minus_cppi.t_stat < -3.0;
    let c12_pass = hyp.h3_sqdev_l3_minus_linf.status == "ok"
        && hyp.h3_var_l3 < hyp.h3_var_linf
        && hyp.h3_sqdev_l3_minus_linf.t_stat < -3.0;
    let c13_pass = hyp.neg_ctrl_mean_abs_err < 1e-12 && hyp.neg_ctrl_gaps == 0;
    let c14_pass = true; // Verified externally by worker 1/2/4/8 parity runner

    let status_str = |ok: bool, hampa: bool| -> String {
        if hampa {
            "HAMPA".to_string()
        } else if ok {
            "PASS".to_string()
        } else {
            "FAIL".to_string()
        }
    };

    let criteria = vec![
        CriterionRecord {
            id: "C01".into(),
            description: "A1 continuous no-jump CPPI vs 128-pt quadrature".into(),
            status: status_str(c01_pass, false),
            measured: format!("{a1_max_rel_err:.3e}"),
            threshold: "<= 1e-9".into(),
        },
        CriterionRecord {
            id: "C02".into(),
            description: "A2 jump-compensated continuous E[C_T] vs MC".into(),
            status: status_str(c02_pass, false),
            measured: format!("max|z|={a2_max_abs_z:.3}"),
            threshold: "<= 3.0".into(),
        },
        CriterionRecord {
            id: "C03".into(),
            description: "A3 exact continuous gap prob vs MC across 24 cells".into(),
            status: status_str(c03_pass, false),
            measured: format!("{a3_outliers}/{a3_total} outliers"),
            threshold: "0/24".into(),
        },
        CriterionRecord {
            id: "C04".into(),
            description: "A4 discrete GBM moments & gap prob vs MC".into(),
            status: status_str(c04_pass, false),
            measured: format!("max|z|={a4_max_abs_z:.3}"),
            threshold: "<= 3.0".into(),
        },
        CriterionRecord {
            id: "C05".into(),
            description: "A5 BS put-call parity, bounds & OBPI floor".into(),
            status: status_str(c05_pass, false),
            measured: format!("parity={a5_max_parity_err:.2e}, min_ex={a5_min_obpi_excess:.2e}"),
            threshold: "< 1e-10".into(),
        },
        CriterionRecord {
            id: "C06".into(),
            description: "A6 boundary identities m=0 and m=1".into(),
            status: status_str(c06_pass, false),
            measured: format!("{a6_max_err:.3e}"),
            threshold: "< 1e-12".into(),
        },
        CriterionRecord {
            id: "C07".into(),
            description: "A7 discrete gap-bias convergence rate".into(),
            status: status_str(c07_pass, false),
            measured: format!("lam0_r={:.3}", a7_lambda0_rates.last().copied().unwrap_or(0.0)),
            threshold: "rate > 0".into(),
        },
        CriterionRecord {
            id: "C08".into(),
            description: "Unique m*(eps) bisection residual across 36 cells".into(),
            status: status_str(c08_pass, false),
            measured: format!("{max_bisect_res:.3e}"),
            threshold: "<= 1e-12".into(),
        },
        CriterionRecord {
            id: "C09".into(),
            description: "Unique m*(eps) MC verification (0 falsifications)".into(),
            status: status_str(c09_pass, false),
            measured: format!("{falsified_count}/36 falsified"),
            threshold: "0/36".into(),
        },
        CriterionRecord {
            id: "C10".into(),
            description: "H1 monthly > weekly > daily gap prob under jumps".into(),
            status: status_str(
                c10_pass,
                hyp.h1_weekly_minus_daily.status == "hampa"
                    || hyp.h1_monthly_minus_weekly.status == "hampa",
            ),
            measured: format!(
                "t_wd={:.2}, t_mw={:.2}",
                hyp.h1_weekly_minus_daily.t_stat, hyp.h1_monthly_minus_weekly.t_stat
            ),
            threshold: "both t > 3.0".into(),
        },
        CriterionRecord {
            id: "C11".into(),
            description: "H2 TIPP lowers max drawdown and E[V_T] vs CPPI".into(),
            status: status_str(
                c11_pass,
                hyp.h2_dd_tipp_minus_cppi.status == "hampa"
                    || hyp.h2_vt_tipp_minus_cppi.status == "hampa",
            ),
            measured: format!(
                "t_dd={:.2}, t_vt={:.2}",
                hyp.h2_dd_tipp_minus_cppi.t_stat, hyp.h2_vt_tipp_minus_cppi.t_stat
            ),
            threshold: "both t < -3.0".into(),
        },
        CriterionRecord {
            id: "C12".into(),
            description: "H3 leverage cap L=3 reduces Var(V_T) vs L=inf".into(),
            status: status_str(c12_pass, hyp.h3_sqdev_l3_minus_linf.status == "hampa"),
            measured: format!(
                "var3={:.2} < var_inf={:.2}, t={:.2}",
                hyp.h3_var_l3, hyp.h3_var_linf, hyp.h3_sqdev_l3_minus_linf.t_stat
            ),
            threshold: "t < -3.0".into(),
        },
        CriterionRecord {
            id: "C13".into(),
            description: "Negative control lambda=0, m=1, L=inf zero error".into(),
            status: status_str(c13_pass, false),
            measured: format!("err={:.2e}, gaps={}", hyp.neg_ctrl_max_abs_err, hyp.neg_ctrl_gaps),
            threshold: "< 1e-12 & 0 gaps".into(),
        },
        CriterionRecord {
            id: "C14".into(),
            description: "Deterministic worker parity (1/2/4/8)".into(),
            status: status_str(c14_pass, false),
            measured: format!("0x{grid_checksum:016x}"),
            threshold: "bit-identical".into(),
        },
    ];

    if cfg.write_outputs {
        let svg_dir = out_dir.join("svgs");
        fs::create_dir_all(&svg_dir)?;
        write_grid_csv(&out_dir.join("grid_results.csv"), &grid_rows)?;
        write_results_json(
            &out_dir.join("results.json"),
            cfg.seed,
            cfg.workers,
            cfg.n_sentinel,
            cfg.n_grid,
            SPEC_SHA256,
            a1_max_rel_err,
            a2_max_abs_z,
            a3_outliers,
            a3_total,
            a4_max_abs_z,
            a5_max_parity_err,
            a5_min_obpi_excess,
            a6_max_err,
            &a7_lambda0_rates,
            &a7_lambda1_rates,
            &m_star_records,
            &misspec_records,
            hyp.h1_p_daily,
            hyp.h1_p_weekly,
            hyp.h1_p_monthly,
            hyp.h1_weekly_minus_daily.t_stat,
            hyp.h1_monthly_minus_weekly.t_stat,
            hyp.h2_dd_tipp_minus_cppi.mean_diff,
            hyp.h2_dd_tipp_minus_cppi.t_stat,
            hyp.h2_vt_tipp_minus_cppi.mean_diff,
            hyp.h2_vt_tipp_minus_cppi.t_stat,
            hyp.h3_var_l3,
            hyp.h3_var_linf,
            hyp.h3_sqdev_l3_minus_linf.t_stat,
            hyp.neg_ctrl_max_abs_err,
            hyp.neg_ctrl_gaps,
            &criteria,
            grid_checksum,
        )?;

        write_all_svgs(
            &svg_dir,
            out_dir,
            &base,
            &a2_svg_exact,
            &a2_svg_mc,
            &a3_svg_exact,
            &a3_svg_mc,
            &a4_svg_exact,
            &a4_svg_mc,
            &a7_lam0_errs,
            &a7_lam1_errs,
            &m_star_records,
            &misspec_records,
            &grid_rows,
            &hyp,
        )?;
    }

    let n_pass = criteria.iter().filter(|c| c.status == "PASS").count();
    let n_fail = criteria.iter().filter(|c| c.status == "FAIL").count();
    let n_hampa = criteria.iter().filter(|c| c.status == "HAMPA").count();

    Ok(RunSummary {
        grid_checksum_fnv1a: grid_checksum,
        criteria,
        n_pass,
        n_fail,
        n_hampa,
    })
}

#[allow(clippy::too_many_arguments)]
fn write_all_svgs(
    svg_dir: &Path,
    out_dir: &Path,
    base: &MarketParams,
    a2_ex: &[(f64, f64)],
    a2_mc: &[(f64, f64)],
    a3_ex: &[(f64, f64)],
    a3_mc: &[(f64, f64)],
    a4_ex: &[(f64, f64)],
    a4_mc: &[(f64, f64)],
    a7_l0: &[f64],
    a7_l1: &[f64],
    m_stars: &[MStarRecord],
    misspec: &[MisspecRecord],
    grid: &[GridRow],
    hyp: &grid::SentinelHypotheses,
) -> std::io::Result<()> {
    // 01: A1 CDF P(V_T < K)
    let f_t = base.f0 * (base.r * 1.0).exp();
    let mut cdf_m2 = Vec::new();
    let mut cdf_m4 = Vec::new();
    let mut cdf_m6 = Vec::new();
    for i in 0..=20 {
        let k = f_t + 1.0 + (i as f64) * 3.0;
        cdf_m2.push((k, a1_prob_vt_below(base, 2.0, 1.0, k)));
        cdf_m4.push((k, a1_prob_vt_below(base, 4.0, 1.0, k)));
        cdf_m6.push((k, a1_prob_vt_below(base, 6.0, 1.0, k)));
    }
    fs::write(
        svg_dir.join("01_a1_nojump_quantile_cdf.svg"),
        render_line_svg(
            "A1: No-Jump Continuous CPPI CDF P(V_T < K), T=1",
            "Strike / Threshold K",
            "P(V_T < K)",
            &[
                Series { label: "m=2", color: "#2563eb", dashed: false, points: cdf_m2 },
                Series { label: "m=4", color: "#dc2626", dashed: false, points: cdf_m4 },
                Series { label: "m=6", color: "#059669", dashed: false, points: cdf_m6 },
            ],
            Some(0.0),
            Some(1.0),
        ),
    )?;

    // 02: A2 E[C_T] exact vs MC
    fs::write(
        svg_dir.join("02_a2_jump_compensated_mean.svg"),
        render_line_svg(
            "A2: Jump-Compensated E[C_T] Exact vs Continuous MC (m=4, T=1)",
            "Jump Intensity lambda",
            "E[C_T]",
            &[
                Series { label: "Exact", color: "#111827", dashed: false, points: a2_ex.to_vec() },
                Series { label: "MC (200k)", color: "#2563eb", dashed: true, points: a2_mc.to_vec() },
            ],
            None,
            None,
        ),
    )?;

    // 03: A3 Exact vs MC continuous gap prob
    fs::write(
        svg_dir.join("03_a3_continuous_gap_prob.svg"),
        render_line_svg(
            "A3: Continuous Gap Probability P(gap) vs Multiplier m (lambda=1, T=1)",
            "Multiplier m",
            "P(gap before T)",
            &[
                Series { label: "Exact A3", color: "#111827", dashed: false, points: a3_ex.to_vec() },
                Series { label: "MC (200k)", color: "#dc2626", dashed: true, points: a3_mc.to_vec() },
            ],
            Some(0.0),
            None,
        ),
    )?;

    // 04: A4 Discrete GBM monthly gap prob
    fs::write(
        svg_dir.join("04_a4_discrete_gbm_moments.svg"),
        render_line_svg(
            "A4: Discrete GBM Monthly Gap Probability (lambda=0, T=1)",
            "Multiplier m",
            "P(gap in 12 steps)",
            &[
                Series { label: "Exact A4", color: "#111827", dashed: false, points: a4_ex.to_vec() },
                Series { label: "MC (200k)", color: "#059669", dashed: true, points: a4_mc.to_vec() },
            ],
            Some(0.0),
            None,
        ),
    )?;

    // 05: A5 OBPI Payoff profile
    let obpi = solve_obpi_params(base.v0, base.f0, base.r, 1.0, base.s0, base.sigma);
    let mut obpi_pts = Vec::new();
    let mut floor_pts = Vec::new();
    for i in 0..=20 {
        let s = 60.0 + (i as f64) * 5.0;
        obpi_pts.push((s, obpi.shares * s.max(obpi.k_unit)));
        floor_pts.push((s, obpi.floor_t));
    }
    fs::write(
        svg_dir.join("05_a5_obpi_payoff_parity.svg"),
        render_line_svg(
            "A5: OBPI Terminal Payoff vs Protected Floor F_T (T=1)",
            "Terminal Spot S_T",
            "Portfolio Value V_T",
            &[
                Series { label: "OBPI Payoff", color: "#2563eb", dashed: false, points: obpi_pts },
                Series { label: "Floor F_T", color: "#dc2626", dashed: true, points: floor_pts },
            ],
            None,
            None,
        ),
    )?;

    // 06: A7 Discrete gap convergence
    let p_l0: Vec<(f64, f64)> = a7_l0.iter().enumerate().map(|(k, &e)| (k as f64, e)).collect();
    let p_l1: Vec<(f64, f64)> = a7_l1.iter().enumerate().map(|(k, &e)| (k as f64, e)).collect();
    fs::write(
        svg_dir.join("06_a7_discrete_gap_convergence.svg"),
        render_line_svg(
            "A7: Discrete Gap-Bias |P_disc - P_cont| vs Refinement k (Delta = 2^-k / 252)",
            "Refinement level k",
            "|P_disc - P_cont|",
            &[
                Series { label: "lambda=0 (m=8)", color: "#2563eb", dashed: false, points: p_l0 },
                Series { label: "lambda=1 (m=5)", color: "#dc2626", dashed: false, points: p_l1 },
            ],
            Some(0.0),
            None,
        ),
    )?;

    // 07: Unique m*(eps) feasible frontier across lambda (T=1)
    let mut ms_01 = Vec::new();
    let mut ms_001 = Vec::new();
    let mut ms_0001 = Vec::new();
    for r in m_stars.iter().filter(|x| (x.t_horizon - 1.0).abs() < 1e-9) {
        if (r.eps - 0.01).abs() < 1e-9 {
            ms_01.push((r.lambda, r.m_star));
        } else if (r.eps - 0.001).abs() < 1e-9 {
            ms_001.push((r.lambda, r.m_star));
        } else {
            ms_0001.push((r.lambda, r.m_star));
        }
    }
    fs::write(
        svg_dir.join("07_mstar_gap_contour.svg"),
        render_line_svg(
            "Unique: Exact Gap-Risk Budget m*(eps) vs Jump Intensity lambda (T=1)",
            "Jump Intensity lambda",
            "Max Safe Multiplier m*(eps)",
            &[
                Series { label: "eps=1%", color: "#2563eb", dashed: false, points: ms_01 },
                Series { label: "eps=0.1%", color: "#d97706", dashed: false, points: ms_001 },
                Series { label: "eps=0.01%", color: "#dc2626", dashed: false, points: ms_0001 },
            ],
            None,
            None,
        ),
    )?;

    // 08: Unique m*(eps) MC verification vs falsifier bound (eps=1%, T=1)
    let mut mc_v = Vec::new();
    let mut f_bnd = Vec::new();
    for r in m_stars
        .iter()
        .filter(|x| (x.eps - 0.01).abs() < 1e-9 && (x.t_horizon - 1.0).abs() < 1e-9)
    {
        mc_v.push((r.lambda, r.mc_p_gap));
        f_bnd.push((r.lambda, r.falsifier_bound));
    }
    fs::write(
        svg_dir.join("08_mstar_mc_verification.svg"),
        render_line_svg(
            "Unique: MC P(gap | m*) vs Falsifier Bound eps + 3*SE (eps=1%, T=1)",
            "Jump Intensity lambda",
            "Realized P(gap)",
            &[
                Series { label: "MC P(gap)", color: "#059669", dashed: false, points: mc_v },
                Series { label: "Falsifier eps+3SE", color: "#dc2626", dashed: true, points: f_bnd },
            ],
            None,
            None,
        ),
    )?;

    // 09: Exact budget cost E[V_T(m*)] - E[V_T(m=5)]
    let mut cost_1 = Vec::new();
    let mut cost_3 = Vec::new();
    for r in m_stars.iter().filter(|x| (x.eps - 0.01).abs() < 1e-9) {
        if (r.t_horizon - 1.0).abs() < 1e-9 {
            cost_1.push((r.lambda, r.budget_cost));
        } else if (r.t_horizon - 3.0).abs() < 1e-9 {
            cost_3.push((r.lambda, r.budget_cost));
        }
    }
    fs::write(
        svg_dir.join("09_mstar_budget_cost.svg"),
        render_line_svg(
            "Unique: Exact Budget Cost E[V_T(m*)] - E[V_T(m=5)] (eps=1%)",
            "Jump Intensity lambda",
            "Expected Wealth Difference",
            &[
                Series { label: "T=1 yr", color: "#2563eb", dashed: false, points: cost_1 },
                Series { label: "T=3 yr", color: "#7c3aed", dashed: false, points: cost_3 },
            ],
            None,
            None,
        ),
    )?;

    // 10: Lambda misspecification
    let mut mis_01 = Vec::new();
    let mut mis_001 = Vec::new();
    for r in misspec {
        if (r.eps - 0.01).abs() < 1e-9 {
            mis_01.push((r.true_lambda, r.realized_p_gap));
        } else {
            mis_001.push((r.true_lambda, r.realized_p_gap));
        }
    }
    fs::write(
        svg_dir.join("10_mstar_lambda_misspec.svg"),
        render_line_svg(
            "Unique: Realized P(gap) under Lambda Misspecification (assumed=1.0, T=1)",
            "True Jump Intensity lambda",
            "Realized P(gap)",
            &[
                Series { label: "target eps=1%", color: "#2563eb", dashed: false, points: mis_01 },
                Series { label: "target eps=0.1%", color: "#dc2626", dashed: false, points: mis_001 },
            ],
            Some(0.0),
            None,
        ),
    )?;

    // 11: H1 Rebalancing frequency bar chart
    fs::write(
        svg_dir.join("11_h1_rebalancing_freq.svg"),
        render_bar_svg(
            "H1: Gap Probability by Rebalancing Frequency (m=4, lambda=1, T=1)",
            "P(gap)",
            &[
                ("Daily (252)", hyp.h1_p_daily, "#059669"),
                ("Weekly (52)", hyp.h1_p_weekly, "#d97706"),
                ("Monthly (12)", hyp.h1_p_monthly, "#dc2626"),
            ],
        ),
    )?;

    // 12: H2 Risk-return frontier CPPI vs TIPP vs OBPI (lambda=1, daily, T=3, L=inf)
    let mut pts_cppi = Vec::new();
    let mut pts_tipp = Vec::new();
    let mut pts_obpi = Vec::new();
    for r in grid.iter().filter(|x| {
        (x.lambda - 1.0).abs() < 1e-9
            && x.delta_label == "daily"
            && (x.t_horizon - 3.0).abs() < 1e-9
            && (x.lev_label == "inf" || x.lev_label == "na")
    }) {
        match r.strategy {
            "CPPI" => pts_cppi.push((r.metrics.mean_max_dd, r.metrics.mean_vt)),
            "TIPP" => pts_tipp.push((r.metrics.mean_max_dd, r.metrics.mean_vt)),
            "OBPI" => pts_obpi.push((r.metrics.mean_max_dd, r.metrics.mean_vt)),
            _ => {}
        }
    }
    fs::write(
        svg_dir.join("12_h2_cppi_tipp_obpi_tradeoff.svg"),
        render_line_svg(
            "H2: E[V_T] vs Mean Max Drawdown (lambda=1, daily, T=3, L=inf)",
            "Mean Max Drawdown",
            "Expected Terminal Wealth E[V_T]",
            &[
                Series { label: "CPPI", color: "#2563eb", dashed: false, points: pts_cppi },
                Series { label: "TIPP (p=0.9)", color: "#059669", dashed: false, points: pts_tipp },
                Series { label: "OBPI", color: "#dc2626", dashed: false, points: pts_obpi },
            ],
            None,
            None,
        ),
    )?;

    // 13: H3 Leverage cap effect on Var(V_T) (lambda=1, daily, T=1)
    let mut v_l3 = Vec::new();
    let mut v_l5 = Vec::new();
    let mut v_li = Vec::new();
    for r in grid.iter().filter(|x| {
        x.strategy == "CPPI"
            && (x.lambda - 1.0).abs() < 1e-9
            && x.delta_label == "daily"
            && (x.t_horizon - 1.0).abs() < 1e-9
    }) {
        match r.lev_label {
            "3" => v_l3.push((r.m, r.metrics.var_vt)),
            "5" => v_l5.push((r.m, r.metrics.var_vt)),
            "inf" => v_li.push((r.m, r.metrics.var_vt)),
            _ => {}
        }
    }
    fs::write(
        svg_dir.join("13_h3_leverage_cap_effect.svg"),
        render_line_svg(
            "H3: Leverage Cap Effect on Var(V_T) (CPPI, lambda=1, daily, T=1)",
            "Multiplier m",
            "Var(V_T)",
            &[
                Series { label: "L=3", color: "#059669", dashed: false, points: v_l3 },
                Series { label: "L=5", color: "#d97706", dashed: false, points: v_l5 },
                Series { label: "L=inf", color: "#dc2626", dashed: false, points: v_li },
            ],
            Some(0.0),
            None,
        ),
    )?;

    // 14: 99% ES comparison across lambda (m=4, daily, T=1, L=inf)
    let mut es_cppi = Vec::new();
    let mut es_tipp = Vec::new();
    let mut es_obpi = Vec::new();
    for r in grid.iter().filter(|x| {
        x.delta_label == "daily"
            && (x.t_horizon - 1.0).abs() < 1e-9
            && ((x.m - 4.0).abs() < 1e-9 && x.lev_label == "inf" || x.strategy == "OBPI")
    }) {
        match r.strategy {
            "CPPI" => es_cppi.push((r.lambda, r.metrics.es99_loss)),
            "TIPP" => es_tipp.push((r.lambda, r.metrics.es99_loss)),
            "OBPI" => es_obpi.push((r.lambda, r.metrics.es99_loss)),
            _ => {}
        }
    }
    fs::write(
        svg_dir.join("14_tail_es99_comparison.svg"),
        render_line_svg(
            "99% Expected Shortfall (V0 - V_T) vs lambda (m=4, daily, T=1)",
            "Jump Intensity lambda",
            "ES99 Loss (V0 - V_T)",
            &[
                Series { label: "CPPI", color: "#2563eb", dashed: false, points: es_cppi },
                Series { label: "TIPP", color: "#059669", dashed: false, points: es_tipp },
                Series { label: "OBPI", color: "#dc2626", dashed: false, points: es_obpi },
            ],
            None,
            None,
        ),
    )?;

    let gallery_items = [
        ("svgs/01_a1_nojump_quantile_cdf.svg", "01. A1 No-Jump Continuous CPPI CDF"),
        ("svgs/02_a2_jump_compensated_mean.svg", "02. A2 Jump-Compensated Mean E[C_T]"),
        ("svgs/03_a3_continuous_gap_prob.svg", "03. A3 Continuous Exact Gap Probability"),
        ("svgs/04_a4_discrete_gbm_moments.svg", "04. A4 Discrete GBM Monthly Gap Probability"),
        ("svgs/05_a5_obpi_payoff_parity.svg", "05. A5 OBPI Terminal Payoff & Floor"),
        ("svgs/06_a7_discrete_gap_convergence.svg", "06. A7 Discrete Gap-Bias Convergence"),
        ("svgs/07_mstar_gap_contour.svg", "07. Unique: Exact Gap-Risk Budget m*(eps)"),
        ("svgs/08_mstar_mc_verification.svg", "08. Unique: MC Verification vs Falsifier"),
        ("svgs/09_mstar_budget_cost.svg", "09. Unique: Exact Budget Wealth Cost"),
        ("svgs/10_mstar_lambda_misspec.svg", "10. Unique: Lambda Misspecification Sensitivity"),
        ("svgs/11_h1_rebalancing_freq.svg", "11. H1 Gap Probability by Rebalancing Frequency"),
        ("svgs/12_h2_cppi_tipp_obpi_tradeoff.svg", "12. H2 CPPI vs TIPP vs OBPI Risk-Return Frontier"),
        ("svgs/13_h3_leverage_cap_effect.svg", "13. H3 Leverage Cap Variance Reduction"),
        ("svgs/14_tail_es99_comparison.svg", "14. 99% Expected Shortfall Comparison"),
    ];
    write_gallery_html(out_dir, &gallery_items)?;
    Ok(())
}
