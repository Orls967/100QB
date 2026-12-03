use crate::rng::Rng;
use crate::stats::{summarize_bernoulli, SampleStats};

pub const M_VALUES: [usize; 4] = [1, 5, 20, 100];
pub const RHO_VALUES: [f64; 3] = [0.0, 0.3, 0.6];

#[derive(Clone, Debug)]
pub struct MultiStrategyCell {
    pub cell_index: usize,
    pub m_strategies: usize,
    pub rho: f64,
    pub reps: usize,
    pub indep_formula: f64,
    pub mc_stats: SampleStats,
}

/// Deterministic parallel execution via std::thread::scope, ordered by item index
pub fn parallel_count<F>(n_items: usize, workers: usize, f: F) -> Vec<usize>
where
    F: Fn(usize) -> usize + Sync,
{
    let w = workers.max(1).min(n_items.max(1));
    if w == 1 {
        return (0..n_items).map(f).collect();
    }
    let mut results = vec![0usize; n_items];
    let chunk_size = (n_items + w - 1) / w;
    std::thread::scope(|s| {
        let mut handles = Vec::new();
        for (tid, chunk) in results.chunks_mut(chunk_size).enumerate() {
            let start = tid * chunk_size;
            let f_ref = &f;
            handles.push(s.spawn(move || {
                for (offset, slot) in chunk.iter_mut().enumerate() {
                    *slot = f_ref(start + offset);
                }
            }));
        }
        for h in handles {
            h.join().expect("worker thread panicked");
        }
    });
    results
}

pub fn eval_multi_strategy_cell(
    cell_index: usize,
    m_strategies: usize,
    rho: f64,
    reps: usize,
    workers: usize,
    base_seed: u64,
    p0: f64,
    p1: f64,
    a_bound: f64,
    b_bound: f64,
    alpha_eff_iid: f64,
) -> MultiStrategyCell {
    let l_win = (p1 / p0).ln();
    let l_loss = ((1.0 - p1) / (1.0 - p0)).ln();
    let s_rho = rho.sqrt();
    let s_1m = (1.0 - rho).sqrt();
    let n_cap = 2000usize;

    let hits_vec = parallel_count(reps, workers, |rep| {
        let seed = Rng::seed_for(base_seed, cell_index as u64, rep as u64);
        let mut rng = Rng::new(seed);
        let mut llrs = vec![0.0_f64; m_strategies];
        let mut active = vec![true; m_strategies];
        let mut n_active = m_strategies;

        for _ in 0..n_cap {
            if n_active == 0 {
                break;
            }
            let z0 = rng.normal();
            for idx in 0..m_strategies {
                if !active[idx] {
                    continue;
                }
                let y = s_rho * z0 + s_1m * rng.normal();
                let step_llr = if y > 0.0 { l_win } else { l_loss };
                llrs[idx] += step_llr;
                if llrs[idx] >= a_bound - 1e-14 {
                    return 1; // At least one strategy falsely rejected H0
                } else if llrs[idx] <= b_bound + 1e-14 {
                    active[idx] = false;
                    n_active -= 1;
                }
            }
        }
        0
    });

    let total_hits: usize = hits_vec.iter().sum();
    let indep = 1.0 - (1.0 - alpha_eff_iid).powi(m_strategies as i32);
    let mc_stats = summarize_bernoulli(total_hits, reps, indep, 1e-12);

    MultiStrategyCell {
        cell_index,
        m_strategies,
        rho,
        reps,
        indep_formula: indep,
        mc_stats,
    }
}
