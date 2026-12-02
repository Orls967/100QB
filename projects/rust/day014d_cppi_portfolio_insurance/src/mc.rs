//! Parallel Monte Carlo engine with deterministic fixed-block reduction (`BLOCK_SIZE = 1024`).
//! Guarantees bit-identical outputs across `workers ∈ {1, 2, 4, 8}`.

use crate::bs::MarketParams;
use crate::jump::simulate_continuous_exact_cppi;
use crate::rng::{path_seed, Xoshiro256Pp};
use crate::stats::wilson_ci_95;

pub const BLOCK_SIZE: usize = 1024;

#[derive(Clone, Debug, Default)]
pub struct ContinuousMcResult {
    pub n: usize,
    pub mean_c_unabs: f64,
    pub se_c_unabs: f64,
    pub mean_v_abs: f64,
    pub se_v_abs: f64,
    pub n_gap: usize,
    pub p_gap: f64,
    pub se_gap: f64,
    pub wilson_lo: f64,
    pub wilson_hi: f64,
}

#[derive(Clone, Copy, Default)]
struct ContBlock {
    sum_c: f64,
    sum_c2: f64,
    sum_v: f64,
    sum_v2: f64,
    n_gap: usize,
    count: usize,
}

pub fn run_continuous_exact_mc(
    base_seed: u64,
    scenario_tag: u64,
    p: &MarketParams,
    m: f64,
    t_horizon: f64,
    n_paths: usize,
    workers: usize,
) -> ContinuousMcResult {
    let n_blocks = n_paths.div_ceil(BLOCK_SIZE);
    let mut blocks = vec![ContBlock::default(); n_blocks];
    let w = workers.max(1);

    std::thread::scope(|scope| {
        let chunk_len = n_blocks.div_ceil(w);
        for (worker_id, chunk) in blocks.chunks_mut(chunk_len).enumerate() {
            let start_block = worker_id * chunk_len;
            scope.spawn(move || {
                for (local_idx, blk) in chunk.iter_mut().enumerate() {
                    let b_idx = start_block + local_idx;
                    let p_start = b_idx * BLOCK_SIZE;
                    let p_end = (p_start + BLOCK_SIZE).min(n_paths);
                    let mut acc = ContBlock::default();
                    for path_idx in p_start..p_end {
                        let mut rng = Xoshiro256Pp::from_seed(path_seed(base_seed, scenario_tag, path_idx));
                        let (c_u, v_a, gapped) = simulate_continuous_exact_cppi(&mut rng, p, m, t_horizon);
                        acc.sum_c += c_u;
                        acc.sum_c2 += c_u * c_u;
                        acc.sum_v += v_a;
                        acc.sum_v2 += v_a * v_a;
                        if gapped {
                            acc.n_gap += 1;
                        }
                        acc.count += 1;
                    }
                    *blk = acc;
                }
            });
        }
    });

    let mut total_c = 0.0;
    let mut total_c2 = 0.0;
    let mut total_v = 0.0;
    let mut total_v2 = 0.0;
    let mut total_gap = 0usize;
    let mut total_n = 0usize;
    for blk in &blocks {
        total_c += blk.sum_c;
        total_c2 += blk.sum_c2;
        total_v += blk.sum_v;
        total_v2 += blk.sum_v2;
        total_gap += blk.n_gap;
        total_n += blk.count;
    }

    let nf = total_n as f64;
    let mean_c = total_c / nf;
    let var_c = ((total_c2 / nf) - mean_c * mean_c).max(0.0) * (nf / (nf - 1.0).max(1.0));
    let se_c = (var_c / nf).sqrt();

    let mean_v = total_v / nf;
    let var_v = ((total_v2 / nf) - mean_v * mean_v).max(0.0) * (nf / (nf - 1.0).max(1.0));
    let se_v = (var_v / nf).sqrt();

    let p_gap = (total_gap as f64) / nf;
    let se_gap = (p_gap * (1.0 - p_gap) / nf).sqrt();
    let (wilson_lo, wilson_hi) = wilson_ci_95(total_gap, total_n);

    ContinuousMcResult {
        n: total_n,
        mean_c_unabs: mean_c,
        se_c_unabs: se_c,
        mean_v_abs: mean_v,
        se_v_abs: se_v,
        n_gap: total_gap,
        p_gap,
        se_gap,
        wilson_lo,
        wilson_hi,
    }
}
