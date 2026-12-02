//! Discrete-rebalancing TIPP (Time-Invariant Portfolio Protection) with ratcheting floor.

use crate::bs::MarketParams;
use crate::cppi::PathOutcome;

/// Evaluate discrete-rebalancing TIPP (`F_t = max(F_{t-} * e^{r*dt}, p_ratchet * V_t)`).
pub fn eval_tipp_discrete(
    s_path: &[f64],
    p: &MarketParams,
    m: f64,
    lev_cap: f64,
    p_ratchet: f64,
    t_horizon: f64,
) -> PathOutcome {
    let n_steps = s_path.len() - 1;
    let dt = t_horizon / (n_steps as f64);
    let rf = (p.r * dt).exp();

    let mut v = p.v0;
    let mut f = p.f0.max(p_ratchet * v);
    let mut gapped = false;
    let mut gap_severity = 0.0_f64;
    let mut peak = v;
    let mut max_dd = 0.0_f64;

    for k in 0..n_steps {
        let ratio = s_path[k + 1] / s_path[k];
        let exposure = if gapped || v <= f {
            0.0
        } else {
            let raw = m * (v - f);
            if lev_cap.is_finite() {
                raw.min(lev_cap * v)
            } else {
                raw
            }
        };
        let cash = v - exposure;
        v = cash * rf + exposure * ratio;
        let f_accrued = f * rf;

        if v <= f_accrued {
            gapped = true;
            let sev = (f_accrued - v) / f_accrued;
            if sev > gap_severity {
                gap_severity = sev;
            }
        }
        f = f_accrued.max(p_ratchet * v);

        if v > peak {
            peak = v;
        }
        let dd = 1.0 - v / peak;
        if dd > max_dd {
            max_dd = dd;
        }
    }

    PathOutcome {
        v_t: v,
        f_t: f,
        c_t_unabsorbed: v - f,
        gapped,
        gap_severity,
        max_drawdown: max_dd,
    }
}
