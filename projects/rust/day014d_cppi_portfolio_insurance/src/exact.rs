//! Closed-form analytical formulas for exact anchors A1..A7 and exact gap-risk budget m*(eps).

use crate::bs::MarketParams;
use crate::special::{bisect_root, norm_cdf, norm_inv};

/// A1: Continuous no-jump CPPI cushion moment E[C_T^k] (k = 1 or 2).
pub fn a1_cushion_moment(p: &MarketParams, m: f64, t: f64, k: usize) -> f64 {
    let c0 = p.v0 - p.f0;
    let kf = k as f64;
    let rate = kf * (p.r + m * (p.mu - p.r)) + 0.5 * kf * (kf - 1.0) * m * m * p.sigma * p.sigma;
    c0.powi(k as i32) * (rate * t).exp()
}

/// A1: Continuous no-jump CPPI quantile Q_alpha(V_T).
pub fn a1_vt_quantile(p: &MarketParams, m: f64, t: f64, alpha: f64) -> f64 {
    let c0 = p.v0 - p.f0;
    let f_t = p.f0 * (p.r * t).exp();
    let mu_c = p.r + m * (p.mu - p.r) - 0.5 * m * m * p.sigma * p.sigma;
    let sig_c = m * p.sigma;
    f_t + c0 * (mu_c * t + sig_c * t.sqrt() * norm_inv(alpha)).exp()
}

/// A1: Continuous no-jump CPPI tail probability P(V_T < K).
pub fn a1_prob_vt_below(p: &MarketParams, m: f64, t: f64, k_strike: f64) -> f64 {
    let c0 = p.v0 - p.f0;
    let f_t = p.f0 * (p.r * t).exp();
    if k_strike <= f_t {
        return 0.0;
    }
    let mu_c = p.r + m * (p.mu - p.r) - 0.5 * m * m * p.sigma * p.sigma;
    let sig_c = m * p.sigma;
    let z = (((k_strike - f_t) / c0).ln() - mu_c * t) / (sig_c * t.sqrt());
    norm_cdf(z)
}

/// A2: Exact jump-compensated continuous cushion expectation E[C_T] = C_0 * exp((r + m*(mu - r)) * T).
#[inline]
pub fn a2_expected_cushion(p: &MarketParams, m: f64, t: f64) -> f64 {
    let c0 = p.v0 - p.f0;
    c0 * ((p.r + m * (p.mu - p.r)) * t).exp()
}

/// A3: Single-jump gap probability q(m) = P(e^J <= 1 - 1/m) for m > 1.
#[inline]
pub fn a3_single_jump_gap_prob(m: f64, m_j: f64, s_j: f64) -> f64 {
    if m <= 1.0 {
        return 0.0;
    }
    let threshold = (1.0 - 1.0 / m).ln();
    norm_cdf((threshold - m_j) / s_j)
}

/// A3: Exact continuous gap probability before horizon T: 1 - exp(-lambda * T * q(m)).
#[inline]
pub fn a3_continuous_gap_prob(m: f64, lambda: f64, t: f64, m_j: f64, s_j: f64) -> f64 {
    if m <= 1.0 || lambda <= 0.0 || t <= 0.0 {
        return 0.0;
    }
    let q = a3_single_jump_gap_prob(m, m_j, s_j);
    1.0 - (-lambda * t * q).exp()
}

/// A4: Discrete GBM per-step cushion factor moments (E[G], E[G^2]) and exact N-step gap prob.
pub fn a4_discrete_gbm_exact(
    p: &MarketParams,
    m: f64,
    t: f64,
    n_steps: usize,
) -> (f64, f64, f64) {
    let dt = t / (n_steps as f64);
    let rf = (p.r * dt).exp();
    let ex = (p.mu * dt).exp();
    let ex2 = ((2.0 * p.mu + p.sigma * p.sigma) * dt).exp();

    let eg = rf + m * (ex - rf);
    let eg2 = (1.0 - m) * (1.0 - m) * rf * rf
        + 2.0 * m * (1.0 - m) * rf * ex
        + m * m * ex2;

    let c0 = p.v0 - p.f0;
    let nf = n_steps as f64;
    let e_ct = c0 * eg.powf(nf);
    let e_ct2 = c0 * c0 * eg2.powf(nf);

    let p_gap = if m <= 1.0 {
        0.0
    } else {
        let z = ((1.0 - 1.0 / m).ln() + (p.r - p.mu + 0.5 * p.sigma * p.sigma) * dt)
            / (p.sigma * dt.sqrt());
        let p_step = norm_cdf(z);
        1.0 - (1.0 - p_step).powf(nf)
    };

    (e_ct, e_ct2, p_gap)
}

/// Unique section: Solve exact gap-risk budget `m*(eps)` = largest multiplier with
/// `a3_continuous_gap_prob(m, lambda, t, m_j, s_j) <= eps` via 1D bisection (`tol <= 1e-12`).
pub fn solve_m_star(eps: f64, lambda: f64, t: f64, m_j: f64, s_j: f64) -> (f64, f64) {
    let f = |m: f64| -> f64 { a3_continuous_gap_prob(m, lambda, t, m_j, s_j) - eps };
    let lo = 1.0 + 1e-9;
    let mut hi = 2.0;
    while f(hi) < 0.0 && hi < 500.0 {
        hi *= 2.0;
    }
    let m_star = bisect_root(f, lo, hi, 1e-13, 200);
    let residual = (a3_continuous_gap_prob(m_star, lambda, t, m_j, s_j) - eps).abs();
    (m_star, residual)
}
