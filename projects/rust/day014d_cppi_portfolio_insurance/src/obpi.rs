//! OBPI (Option-Based Portfolio Insurance) evaluation along an asset path.

use crate::bs::{bs_put, MarketParams, ObpiParams};
use crate::cppi::PathOutcome;

/// Evaluate OBPI along `s_path`: static protective put + risky asset, marked-to-market using BS put
/// at each step for pathwise drawdown, with exact terminal payoff `shares * max(S_T, k_unit)`.
pub fn eval_obpi_path(
    s_path: &[f64],
    p: &MarketParams,
    obpi: &ObpiParams,
    t_horizon: f64,
    compute_drawdown: bool,
) -> PathOutcome {
    let n_steps = s_path.len() - 1;
    let s_t = s_path[n_steps];
    let v_t = obpi.shares * s_t.max(obpi.k_unit);

    let mut max_dd = 0.0_f64;
    if compute_drawdown {
        let dt = t_horizon / (n_steps as f64);
        let mut peak = p.v0;
        for (k, &s_k) in s_path.iter().enumerate().skip(1) {
            let rem_t = (t_horizon - (k as f64) * dt).max(0.0);
            let v_k = obpi.shares * (s_k + bs_put(s_k, obpi.k_unit, rem_t, p.r, p.sigma));
            if v_k > peak {
                peak = v_k;
            }
            let dd = 1.0 - v_k / peak;
            if dd > max_dd {
                max_dd = dd;
            }
        }
    }

    PathOutcome {
        v_t,
        f_t: obpi.floor_t,
        c_t_unabsorbed: v_t - obpi.floor_t,
        gapped: v_t < obpi.floor_t - 1e-10,
        gap_severity: ((obpi.floor_t - v_t) / obpi.floor_t).max(0.0),
        max_drawdown: max_dd,
    }
}
