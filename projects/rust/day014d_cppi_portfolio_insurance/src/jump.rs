//! Double lognormal jump-diffusion path generator (discrete & exact continuous CPPI).

use crate::bs::MarketParams;
use crate::rng::Xoshiro256Pp;

#[inline]
pub fn jump_kappa(m_j: f64, s_j: f64) -> f64 {
    (m_j + 0.5 * s_j * s_j).exp() - 1.0
}

/// Fill `s_path` (length `n_steps + 1`) with a discrete jump-diffusion path `S_0 .. S_N`.
/// Total expected return of `S` is `mu`, compensated by `-lambda * kappa`.
pub fn generate_discrete_asset_path(
    rng: &mut Xoshiro256Pp,
    p: &MarketParams,
    t_horizon: f64,
    n_steps: usize,
    s_path: &mut [f64],
) {
    let dt = t_horizon / (n_steps as f64);
    let kap = jump_kappa(p.m_j, p.s_j);
    let drift_dt = (p.mu - p.lambda * kap - 0.5 * p.sigma * p.sigma) * dt;
    let vol_sqrt_dt = p.sigma * dt.sqrt();
    let lam_dt = p.lambda * dt;

    let mut s = p.s0;
    s_path[0] = s;
    for slot in s_path.iter_mut().skip(1) {
        let z = rng.next_normal();
        let mut log_ret = drift_dt + vol_sqrt_dt * z;
        if lam_dt > 0.0 {
            let n_jumps = rng.next_poisson(lam_dt);
            for _ in 0..n_jumps {
                let j = p.m_j + p.s_j * rng.next_normal();
                log_ret += j;
            }
        }
        s *= log_ret.exp();
        *slot = s;
    }
}

/// Exact event-driven continuous-time CPPI path under jump-diffusion (`L = infinity`).
/// Returns `(c_t_unabsorbed, v_t_absorbed, gapped_before_t)`.
/// - `c_t_unabsorbed`: uncapped linear cushion (with no absorption at 0) for A2 verification.
/// - `gapped_before_t`: true if any jump caused `1 + m*(e^J - 1) <= 0`.
pub fn simulate_continuous_exact_cppi(
    rng: &mut Xoshiro256Pp,
    p: &MarketParams,
    m: f64,
    t_horizon: f64,
) -> (f64, f64, bool) {
    let c0 = p.v0 - p.f0;
    let f_t = p.f0 * (p.r * t_horizon).exp();
    let kap = jump_kappa(p.m_j, p.s_j);

    // Number of Poisson jumps on [0, T]
    let n_jumps = if p.lambda > 0.0 {
        rng.next_poisson(p.lambda * t_horizon)
    } else {
        0
    };

    // Total diffusion factor over [0, T]: exact GBM for C_t between jumps has drift r + m*(mu - lambda*kappa - r)
    // and vol m*sigma. Since diffusion increments are independent of jump count & sizes, we can sample
    // the total Brownian increment W_T ~ N(0, T) once!
    let w_t = t_horizon.sqrt() * rng.next_normal();
    let mu_c_diff = p.r + m * (p.mu - p.lambda * kap - p.r) - 0.5 * m * m * p.sigma * p.sigma;
    let mut c_unabsorbed = c0 * (mu_c_diff * t_horizon + m * p.sigma * w_t).exp();

    let mut gapped = false;
    for _ in 0..n_jumps {
        let j = p.m_j + p.s_j * rng.next_normal();
        let factor = 1.0 + m * (j.exp() - 1.0);
        if factor <= 0.0 {
            gapped = true;
        }
        c_unabsorbed *= factor;
    }

    let v_t_absorbed = if gapped {
        f_t
    } else {
        f_t + c_unabsorbed.max(0.0)
    };
    (c_unabsorbed, v_t_absorbed, gapped)
}
