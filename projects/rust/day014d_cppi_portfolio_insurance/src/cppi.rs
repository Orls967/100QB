//! Discrete-rebalancing CPPI strategy evaluation.

use crate::bs::MarketParams;

#[derive(Clone, Copy, Debug, Default)]
pub struct PathOutcome {
    pub v_t: f64,
    pub f_t: f64,
    pub c_t_unabsorbed: f64,
    pub gapped: bool,
    pub gap_severity: f64,
    pub max_drawdown: f64,
}

/// Evaluate discrete-rebalancing CPPI along a pre-generated asset path `s_path` (`N + 1` points).
/// `lev_cap` may be `f64::INFINITY` for uncapped leverage.
pub fn eval_cppi_discrete(
    s_path: &[f64],
    p: &MarketParams,
    m: f64,
    lev_cap: f64,
    t_horizon: f64,
) -> PathOutcome {
    let n_steps = s_path.len() - 1;
    let dt = t_horizon / (n_steps as f64);
    let rf = (p.r * dt).exp();

    let mut v = p.v0;
    let mut f = p.f0;
    let mut c_unabsorbed = p.v0 - p.f0;
    let mut gapped = false;
    let mut gap_severity = 0.0_f64;
    let mut peak = v;
    let mut max_dd = 0.0_f64;

    for k in 0..n_steps {
        let ratio = s_path[k + 1] / s_path[k];
        // Unabsorbed linear cushion (for A4 moment checks when uncapped)
        c_unabsorbed *= rf + m * (ratio - rf);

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
        f *= rf;

        if v <= f {
            gapped = true;
            let sev = (f - v) / f;
            if sev > gap_severity {
                gap_severity = sev;
            }
        }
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
        c_t_unabsorbed: c_unabsorbed,
        gapped,
        gap_severity,
        max_drawdown: max_dd,
    }
}
