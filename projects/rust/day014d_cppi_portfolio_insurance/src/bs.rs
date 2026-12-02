//! Black-Scholes European option pricing, put-call parity, and OBPI calibration.

use crate::special::{bisect_root, norm_cdf};

#[derive(Clone, Copy, Debug)]
pub struct MarketParams {
    pub s0: f64,
    pub v0: f64,
    pub f0: f64,
    pub r: f64,
    pub mu: f64,
    pub sigma: f64,
    pub lambda: f64,
    pub m_j: f64,
    pub s_j: f64,
}

impl Default for MarketParams {
    fn default() -> Self {
        Self {
            s0: 100.0,
            v0: 100.0,
            f0: 85.0,
            r: 0.04,
            mu: 0.08,
            sigma: 0.18,
            lambda: 1.0,
            m_j: -0.12,
            s_j: 0.15,
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ObpiParams {
    pub k_unit: f64,
    pub shares: f64,
    pub floor_t: f64,
}

#[inline]
pub fn bs_call(s: f64, k: f64, t: f64, r: f64, sigma: f64) -> f64 {
    if t <= 0.0 {
        return (s - k).max(0.0);
    }
    if sigma <= 0.0 {
        return (s - k * (-r * t).exp()).max(0.0);
    }
    let sqrt_t = t.sqrt();
    let vol_sqrt_t = sigma * sqrt_t;
    let d1 = ((s / k).ln() + (r + 0.5 * sigma * sigma) * t) / vol_sqrt_t;
    let d2 = d1 - vol_sqrt_t;
    s * norm_cdf(d1) - k * (-r * t).exp() * norm_cdf(d2)
}

#[inline]
pub fn bs_put(s: f64, k: f64, t: f64, r: f64, sigma: f64) -> f64 {
    if t <= 0.0 {
        return (k - s).max(0.0);
    }
    if sigma <= 0.0 {
        return (k * (-r * t).exp() - s).max(0.0);
    }
    let sqrt_t = t.sqrt();
    let vol_sqrt_t = sigma * sqrt_t;
    let d1 = ((s / k).ln() + (r + 0.5 * sigma * sigma) * t) / vol_sqrt_t;
    let d2 = d1 - vol_sqrt_t;
    k * (-r * t).exp() * norm_cdf(-d2) - s * norm_cdf(-d1)
}

/// Calibrate OBPI protective put strike `k_unit` and risky shares `shares` so that:
/// `shares * k_unit == f0 * exp(r * T)` and `shares * (s0 + Put(s0, k_unit, T)) == v0`.
pub fn solve_obpi_params(v0: f64, f0: f64, r: f64, t: f64, s0: f64, sigma: f64) -> ObpiParams {
    let floor_t = f0 * (r * t).exp();
    let c0 = v0 - f0;
    let f = |k: f64| -> f64 { floor_t * (bs_call(s0, k, t, r, sigma) / k) - c0 };
    let mut hi = s0 * 2.0;
    while f(hi) > 0.0 && hi < 1e9 {
        hi *= 2.0;
    }
    let k_unit = bisect_root(f, 1e-6, hi, 1e-13, 200);
    let shares = floor_t / k_unit;
    ObpiParams {
        k_unit,
        shares,
        floor_t,
    }
}
