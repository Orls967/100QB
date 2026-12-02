//! Full factorial Monte Carlo grid + sentinel paired hypothesis tests (H1, H2, H3, Negative Control).

use crate::bs::{solve_obpi_params, MarketParams};
use crate::cppi::eval_cppi_discrete;
use crate::jump::generate_discrete_asset_path;
use crate::mc::BLOCK_SIZE;
use crate::obpi::eval_obpi_path;
use crate::rng::{path_seed, Xoshiro256Pp};
use crate::stats::{paired_t_test, summarize_outcomes, PairedTestResult, SummaryMetrics};
use crate::tipp::eval_tipp_discrete;

pub const M_VALS: [f64; 8] = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 8.0, 10.0];
pub const LAMBDA_VALS: [f64; 5] = [0.0, 0.5, 1.0, 2.0, 4.0];
pub const DELTA_STEPS_PER_YEAR: [(&str, usize); 3] = [("daily", 252), ("weekly", 52), ("monthly", 12)];
pub const LEV_CAPS: [(&str, f64); 3] = [("inf", f64::INFINITY), ("3", 3.0), ("5", 5.0)];
pub const T_VALS: [f64; 3] = [1.0, 3.0, 5.0];

#[derive(Clone, Debug)]
pub struct GridRow {
    pub strategy: &'static str, // "CPPI" | "TIPP" | "OBPI"
    pub m: f64,
    pub lambda: f64,
    pub delta_label: &'static str,
    pub steps_per_year: usize,
    pub lev_label: &'static str,
    pub lev_cap: f64,
    pub t_horizon: f64,
    pub metrics: SummaryMetrics,
}

pub fn run_full_grid(
    base_seed: u64,
    base_params: &MarketParams,
    n_paths: usize,
    workers: usize,
) -> Vec<GridRow> {
    let mut rows = Vec::with_capacity(1080 * 2 + 45);
    let w = workers.max(1);
    let n_blocks = n_paths.div_ceil(BLOCK_SIZE);

    let mut scenario_idx: u64 = 0;
    for &lambda in &LAMBDA_VALS {
        for &(delta_label, steps_per_yr) in &DELTA_STEPS_PER_YEAR {
            for &t_horizon in &T_VALS {
                scenario_idx += 1;
                let mut p = *base_params;
                p.lambda = lambda;
                let n_steps = ((steps_per_yr as f64) * t_horizon).round() as usize;
                let obpi_params = solve_obpi_params(p.v0, p.f0, p.r, t_horizon, p.s0, p.sigma);

                // 24 CPPI + 24 TIPP + 1 OBPI = 49 strategy slots per path
                const N_STRAT: usize = 49;
                // Per-block vectors concatenated, then merged in fixed block order
                #[derive(Clone, Default)]
                struct BlockData {
                    v_t: Vec<f64>,
                    c_unabs: Vec<f64>,
                    gapped: Vec<bool>,
                    sev: Vec<f64>,
                    dd: Vec<f64>,
                }

                let mut blocks: Vec<BlockData> = (0..n_blocks)
                    .map(|b_idx| {
                        let p_start = b_idx * BLOCK_SIZE;
                        let p_end = (p_start + BLOCK_SIZE).min(n_paths);
                        let cnt = (p_end - p_start) * N_STRAT;
                        BlockData {
                            v_t: vec![0.0; cnt],
                            c_unabs: vec![0.0; cnt],
                            gapped: vec![false; cnt],
                            sev: vec![0.0; cnt],
                            dd: vec![0.0; cnt],
                        }
                    })
                    .collect();

                let tag = 10_000 + scenario_idx;
                std::thread::scope(|scope| {
                    let chunk_len = n_blocks.div_ceil(w);
                    for (worker_id, chunk) in blocks.chunks_mut(chunk_len).enumerate() {
                        let start_block = worker_id * chunk_len;
                        scope.spawn(move || {
                            let mut s_path = vec![0.0; n_steps + 1];
                            for (local_idx, blk) in chunk.iter_mut().enumerate() {
                                let b_idx = start_block + local_idx;
                                let p_start = b_idx * BLOCK_SIZE;
                                let p_end = (p_start + BLOCK_SIZE).min(n_paths);
                                for (local_p, path_idx) in (p_start..p_end).enumerate() {
                                    let mut rng = Xoshiro256Pp::from_seed(path_seed(base_seed, tag, path_idx));
                                    generate_discrete_asset_path(&mut rng, &p, t_horizon, n_steps, &mut s_path);

                                    let base = local_p * N_STRAT;
                                    let mut slot = 0;
                                    for &m in &M_VALS {
                                        for &(_ll, lev_cap) in &LEV_CAPS {
                                            let out = eval_cppi_discrete(&s_path, &p, m, lev_cap, t_horizon);
                                            let idx = base + slot;
                                            blk.v_t[idx] = out.v_t;
                                            blk.c_unabs[idx] = out.c_t_unabsorbed;
                                            blk.gapped[idx] = out.gapped;
                                            blk.sev[idx] = out.gap_severity;
                                            blk.dd[idx] = out.max_drawdown;
                                            slot += 1;
                                        }
                                    }
                                    for &m in &M_VALS {
                                        for &(_ll, lev_cap) in &LEV_CAPS {
                                            let out = eval_tipp_discrete(&s_path, &p, m, lev_cap, 0.90, t_horizon);
                                            let idx = base + slot;
                                            blk.v_t[idx] = out.v_t;
                                            blk.c_unabs[idx] = out.c_t_unabsorbed;
                                            blk.gapped[idx] = out.gapped;
                                            blk.sev[idx] = out.gap_severity;
                                            blk.dd[idx] = out.max_drawdown;
                                            slot += 1;
                                        }
                                    }
                                    let out_obpi = eval_obpi_path(&s_path, &p, &obpi_params, t_horizon, false);
                                    let idx = base + slot;
                                    blk.v_t[idx] = out_obpi.v_t;
                                    blk.c_unabs[idx] = out_obpi.c_t_unabsorbed;
                                    blk.gapped[idx] = out_obpi.gapped;
                                    blk.sev[idx] = out_obpi.gap_severity;
                                    blk.dd[idx] = out_obpi.max_drawdown;
                                }
                            }
                        });
                    }
                });

                // Transpose per-slot arrays in deterministic path order
                let mut slot_v = vec![vec![0.0; n_paths]; N_STRAT];
                let mut slot_c = vec![vec![0.0; n_paths]; N_STRAT];
                let mut slot_g = vec![vec![false; n_paths]; N_STRAT];
                let mut slot_s = vec![vec![0.0; n_paths]; N_STRAT];
                let mut slot_d = vec![vec![0.0; n_paths]; N_STRAT];

                for (b_idx, blk) in blocks.iter().enumerate() {
                    let p_start = b_idx * BLOCK_SIZE;
                    let p_end = (p_start + BLOCK_SIZE).min(n_paths);
                    for (local_p, path_idx) in (p_start..p_end).enumerate() {
                        let base = local_p * N_STRAT;
                        for s_idx in 0..N_STRAT {
                            slot_v[s_idx][path_idx] = blk.v_t[base + s_idx];
                            slot_c[s_idx][path_idx] = blk.c_unabs[base + s_idx];
                            slot_g[s_idx][path_idx] = blk.gapped[base + s_idx];
                            slot_s[s_idx][path_idx] = blk.sev[base + s_idx];
                            slot_d[s_idx][path_idx] = blk.dd[base + s_idx];
                        }
                    }
                }

                let mut slot = 0;
                for &m in &M_VALS {
                    for &(lev_label, lev_cap) in &LEV_CAPS {
                        let metrics = summarize_outcomes(
                            &slot_v[slot],
                            &slot_c[slot],
                            &slot_g[slot],
                            &slot_s[slot],
                            &slot_d[slot],
                            p.v0,
                            true,
                        );
                        rows.push(GridRow {
                            strategy: "CPPI",
                            m,
                            lambda,
                            delta_label,
                            steps_per_year: steps_per_yr,
                            lev_label,
                            lev_cap,
                            t_horizon,
                            metrics,
                        });
                        slot += 1;
                    }
                }
                for &m in &M_VALS {
                    for &(lev_label, lev_cap) in &LEV_CAPS {
                        let metrics = summarize_outcomes(
                            &slot_v[slot],
                            &slot_c[slot],
                            &slot_g[slot],
                            &slot_s[slot],
                            &slot_d[slot],
                            p.v0,
                            true,
                        );
                        rows.push(GridRow {
                            strategy: "TIPP",
                            m,
                            lambda,
                            delta_label,
                            steps_per_year: steps_per_yr,
                            lev_label,
                            lev_cap,
                            t_horizon,
                            metrics,
                        });
                        slot += 1;
                    }
                }
                let metrics = summarize_outcomes(
                    &slot_v[slot],
                    &slot_c[slot],
                    &slot_g[slot],
                    &slot_s[slot],
                    &slot_d[slot],
                    p.v0,
                    true,
                );
                rows.push(GridRow {
                    strategy: "OBPI",
                    m: 0.0,
                    lambda,
                    delta_label,
                    steps_per_year: steps_per_yr,
                    lev_label: "na",
                    lev_cap: f64::INFINITY,
                    t_horizon,
                    metrics,
                });
            }
        }
    }
    rows
}

#[derive(Clone, Debug)]
pub struct SentinelHypotheses {
    // H1: daily vs weekly vs monthly gap probability at (lam=1, T=1, m=4, L=inf) on lcm(252,52,12)=3276 fine grid
    pub h1_p_daily: f64,
    pub h1_p_weekly: f64,
    pub h1_p_monthly: f64,
    pub h1_weekly_minus_daily: PairedTestResult,
    pub h1_monthly_minus_weekly: PairedTestResult,
    // H2: TIPP vs CPPI at (lam=1, T=3, daily, m=4, L=inf)
    pub h2_dd_tipp_minus_cppi: PairedTestResult,
    pub h2_vt_tipp_minus_cppi: PairedTestResult,
    // H3: L=3 vs L=inf variance reduction at (lam=1, T=1, daily, m=6)
    pub h3_var_l3: f64,
    pub h3_var_linf: f64,
    pub h3_sqdev_l3_minus_linf: PairedTestResult,
    // Negative control: lam=0, T=1, daily, m=1, L=inf => V_T - (F_T + C_0*S_T/S_0) == 0
    pub neg_ctrl_max_abs_err: f64,
    pub neg_ctrl_mean_abs_err: f64,
    pub neg_ctrl_gaps: usize,
}

pub fn run_sentinel_hypotheses(
    base_seed: u64,
    base_params: &MarketParams,
    n_sentinel: usize,
    workers: usize,
) -> SentinelHypotheses {
    let w = workers.max(1);
    let n_blocks = n_sentinel.div_ceil(BLOCK_SIZE);

    // H1: 3276 substeps/year (13=daily, 63=weekly, 273=monthly)
    let mut h1_wd = vec![0.0; n_sentinel];
    let mut h1_mw = vec![0.0; n_sentinel];
    let mut h1_d = vec![0.0; n_sentinel];
    let mut h1_w = vec![0.0; n_sentinel];
    let mut h1_m = vec![0.0; n_sentinel];

    {
        let mut p = *base_params;
        p.lambda = 1.0;
        const FINE_STEPS: usize = 3276;
        let mut blk_d = vec![Vec::new(); n_blocks];
        let mut blk_w = vec![Vec::new(); n_blocks];
        let mut blk_m = vec![Vec::new(); n_blocks];

        std::thread::scope(|scope| {
            let chunk_len = n_blocks.div_ceil(w);
            let mut d_chunks = blk_d.chunks_mut(chunk_len);
            let mut w_chunks = blk_w.chunks_mut(chunk_len);
            let mut m_chunks = blk_m.chunks_mut(chunk_len);
            for worker_id in 0..w {
                let dc = match d_chunks.next() {
                    Some(c) => c,
                    None => break,
                };
                let wc = w_chunks.next().unwrap();
                let mc = m_chunks.next().unwrap();
                let start_block = worker_id * chunk_len;
                scope.spawn(move || {
                    let mut fine = vec![0.0; FINE_STEPS + 1];
                    let mut s_daily = vec![0.0; 253];
                    let mut s_weekly = vec![0.0; 53];
                    let mut s_monthly = vec![0.0; 13];
                    for local_idx in 0..dc.len() {
                        let b_idx = start_block + local_idx;
                        let p_start = b_idx * BLOCK_SIZE;
                        let p_end = (p_start + BLOCK_SIZE).min(n_sentinel);
                        let cnt = p_end - p_start;
                        dc[local_idx] = vec![0.0; cnt];
                        wc[local_idx] = vec![0.0; cnt];
                        mc[local_idx] = vec![0.0; cnt];
                        for (lp, path_idx) in (p_start..p_end).enumerate() {
                            let mut rng = Xoshiro256Pp::from_seed(path_seed(base_seed, 90_001, path_idx));
                            generate_discrete_asset_path(&mut rng, &p, 1.0, FINE_STEPS, &mut fine);
                            for i in 0..=252 {
                                s_daily[i] = fine[i * 13];
                            }
                            for i in 0..=52 {
                                s_weekly[i] = fine[i * 63];
                            }
                            for i in 0..=12 {
                                s_monthly[i] = fine[i * 273];
                            }
                            let od = eval_cppi_discrete(&s_daily, &p, 4.0, f64::INFINITY, 1.0);
                            let ow = eval_cppi_discrete(&s_weekly, &p, 4.0, f64::INFINITY, 1.0);
                            let om = eval_cppi_discrete(&s_monthly, &p, 4.0, f64::INFINITY, 1.0);
                            dc[local_idx][lp] = if od.gapped { 1.0 } else { 0.0 };
                            wc[local_idx][lp] = if ow.gapped { 1.0 } else { 0.0 };
                            mc[local_idx][lp] = if om.gapped { 1.0 } else { 0.0 };
                        }
                    }
                });
            }
        });

        for b_idx in 0..n_blocks {
            let p_start = b_idx * BLOCK_SIZE;
            let p_end = (p_start + BLOCK_SIZE).min(n_sentinel);
            for (lp, path_idx) in (p_start..p_end).enumerate() {
                h1_d[path_idx] = blk_d[b_idx][lp];
                h1_w[path_idx] = blk_w[b_idx][lp];
                h1_m[path_idx] = blk_m[b_idx][lp];
                h1_wd[path_idx] = h1_w[path_idx] - h1_d[path_idx];
                h1_mw[path_idx] = h1_m[path_idx] - h1_w[path_idx];
            }
        }
    }

    let nf = n_sentinel as f64;
    let h1_p_daily = h1_d.iter().sum::<f64>() / nf;
    let h1_p_weekly = h1_w.iter().sum::<f64>() / nf;
    let h1_p_monthly = h1_m.iter().sum::<f64>() / nf;
    let h1_weekly_minus_daily = paired_t_test(&h1_wd);
    let h1_monthly_minus_weekly = paired_t_test(&h1_mw);

    // H2: lam=1, T=3, daily (756 steps), m=4, L=inf -> TIPP vs CPPI
    let mut h2_dd_diff = vec![0.0; n_sentinel];
    let mut h2_vt_diff = vec![0.0; n_sentinel];
    {
        let mut p = *base_params;
        p.lambda = 1.0;
        let n_steps = 252 * 3;
        let mut blk_dd = vec![Vec::new(); n_blocks];
        let mut blk_vt = vec![Vec::new(); n_blocks];
        std::thread::scope(|scope| {
            let chunk_len = n_blocks.div_ceil(w);
            let mut dd_chunks = blk_dd.chunks_mut(chunk_len);
            let mut vt_chunks = blk_vt.chunks_mut(chunk_len);
            for worker_id in 0..w {
                let ddc = match dd_chunks.next() {
                    Some(c) => c,
                    None => break,
                };
                let vtc = vt_chunks.next().unwrap();
                let start_block = worker_id * chunk_len;
                scope.spawn(move || {
                    let mut s_path = vec![0.0; n_steps + 1];
                    for local_idx in 0..ddc.len() {
                        let b_idx = start_block + local_idx;
                        let p_start = b_idx * BLOCK_SIZE;
                        let p_end = (p_start + BLOCK_SIZE).min(n_sentinel);
                        let cnt = p_end - p_start;
                        ddc[local_idx] = vec![0.0; cnt];
                        vtc[local_idx] = vec![0.0; cnt];
                        for (lp, path_idx) in (p_start..p_end).enumerate() {
                            let mut rng = Xoshiro256Pp::from_seed(path_seed(base_seed, 90_002, path_idx));
                            generate_discrete_asset_path(&mut rng, &p, 3.0, n_steps, &mut s_path);
                            let oc = eval_cppi_discrete(&s_path, &p, 4.0, f64::INFINITY, 3.0);
                            let ot = eval_tipp_discrete(&s_path, &p, 4.0, f64::INFINITY, 0.90, 3.0);
                            ddc[local_idx][lp] = ot.max_drawdown - oc.max_drawdown;
                            vtc[local_idx][lp] = ot.v_t - oc.v_t;
                        }
                    }
                });
            }
        });
        for b_idx in 0..n_blocks {
            let p_start = b_idx * BLOCK_SIZE;
            let p_end = (p_start + BLOCK_SIZE).min(n_sentinel);
            for (lp, path_idx) in (p_start..p_end).enumerate() {
                h2_dd_diff[path_idx] = blk_dd[b_idx][lp];
                h2_vt_diff[path_idx] = blk_vt[b_idx][lp];
            }
        }
    }
    let h2_dd_tipp_minus_cppi = paired_t_test(&h2_dd_diff);
    let h2_vt_tipp_minus_cppi = paired_t_test(&h2_vt_diff);

    // H3 & Negative Control: T=1, daily (252 steps)
    let mut h3_v3 = vec![0.0; n_sentinel];
    let mut h3_vinf = vec![0.0; n_sentinel];
    let mut neg_errs = vec![0.0; n_sentinel];
    let mut neg_gaps = 0usize;
    {
        let mut p1 = *base_params;
        p1.lambda = 1.0;
        let mut p0 = *base_params;
        p0.lambda = 0.0;
        let n_steps = 252;
        let mut blk_v3 = vec![Vec::new(); n_blocks];
        let mut blk_vi = vec![Vec::new(); n_blocks];
        let mut blk_ne = vec![Vec::new(); n_blocks];
        let mut blk_ng = vec![0usize; n_blocks];

        std::thread::scope(|scope| {
            let chunk_len = n_blocks.div_ceil(w);
            let mut c3 = blk_v3.chunks_mut(chunk_len);
            let mut ci = blk_vi.chunks_mut(chunk_len);
            let mut cn = blk_ne.chunks_mut(chunk_len);
            let mut cg = blk_ng.chunks_mut(chunk_len);
            for worker_id in 0..w {
                let v3c = match c3.next() {
                    Some(c) => c,
                    None => break,
                };
                let vic = ci.next().unwrap();
                let nec = cn.next().unwrap();
                let ngc = cg.next().unwrap();
                let start_block = worker_id * chunk_len;
                scope.spawn(move || {
                    let mut s_path = vec![0.0; n_steps + 1];
                    let f_t = p0.f0 * (p0.r * 1.0).exp();
                    let c0 = p0.v0 - p0.f0;
                    for local_idx in 0..v3c.len() {
                        let b_idx = start_block + local_idx;
                        let p_start = b_idx * BLOCK_SIZE;
                        let p_end = (p_start + BLOCK_SIZE).min(n_sentinel);
                        let cnt = p_end - p_start;
                        v3c[local_idx] = vec![0.0; cnt];
                        vic[local_idx] = vec![0.0; cnt];
                        nec[local_idx] = vec![0.0; cnt];
                        let mut g_cnt = 0usize;
                        for (lp, path_idx) in (p_start..p_end).enumerate() {
                            let mut rng1 = Xoshiro256Pp::from_seed(path_seed(base_seed, 90_003, path_idx));
                            generate_discrete_asset_path(&mut rng1, &p1, 1.0, n_steps, &mut s_path);
                            let o3 = eval_cppi_discrete(&s_path, &p1, 6.0, 3.0, 1.0);
                            let oi = eval_cppi_discrete(&s_path, &p1, 6.0, f64::INFINITY, 1.0);
                            v3c[local_idx][lp] = o3.v_t;
                            vic[local_idx][lp] = oi.v_t;

                            let mut rng0 = Xoshiro256Pp::from_seed(path_seed(base_seed, 90_004, path_idx));
                            generate_discrete_asset_path(&mut rng0, &p0, 1.0, n_steps, &mut s_path);
                            let on = eval_cppi_discrete(&s_path, &p0, 1.0, f64::INFINITY, 1.0);
                            let exact_vt = f_t + c0 * (s_path[n_steps] / p0.s0);
                            nec[local_idx][lp] = (on.v_t - exact_vt).abs() / exact_vt;
                            if on.gapped {
                                g_cnt += 1;
                            }
                        }
                        ngc[local_idx] = g_cnt;
                    }
                });
            }
        });
        for b_idx in 0..n_blocks {
            let p_start = b_idx * BLOCK_SIZE;
            let p_end = (p_start + BLOCK_SIZE).min(n_sentinel);
            for (lp, path_idx) in (p_start..p_end).enumerate() {
                h3_v3[path_idx] = blk_v3[b_idx][lp];
                h3_vinf[path_idx] = blk_vi[b_idx][lp];
                neg_errs[path_idx] = blk_ne[b_idx][lp];
            }
            neg_gaps += blk_ng[b_idx];
        }
    }

    let mean_v3 = h3_v3.iter().sum::<f64>() / nf;
    let mean_vi = h3_vinf.iter().sum::<f64>() / nf;
    let h3_var_l3 = h3_v3.iter().map(|&v| (v - mean_v3) * (v - mean_v3)).sum::<f64>() / (nf - 1.0);
    let h3_var_linf = h3_vinf.iter().map(|&v| (v - mean_vi) * (v - mean_vi)).sum::<f64>() / (nf - 1.0);
    let sqdev_diff: Vec<f64> = h3_v3
        .iter()
        .zip(h3_vinf.iter())
        .map(|(&v3, &vi)| (v3 - mean_v3).powi(2) - (vi - mean_vi).powi(2))
        .collect();
    let h3_sqdev_l3_minus_linf = paired_t_test(&sqdev_diff);

    let neg_ctrl_max_abs_err = neg_errs.iter().copied().fold(0.0_f64, f64::max);
    let neg_ctrl_mean_abs_err = neg_errs.iter().sum::<f64>() / nf;

    SentinelHypotheses {
        h1_p_daily,
        h1_p_weekly,
        h1_p_monthly,
        h1_weekly_minus_daily,
        h1_monthly_minus_weekly,
        h2_dd_tipp_minus_cppi,
        h2_vt_tipp_minus_cppi,
        h3_var_l3,
        h3_var_linf,
        h3_sqdev_l3_minus_linf,
        neg_ctrl_max_abs_err,
        neg_ctrl_mean_abs_err,
        neg_ctrl_gaps: neg_gaps,
    }
}
