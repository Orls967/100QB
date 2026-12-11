"""Vectorized Fernholz market dynamics and portfolio relative growth simulation."""

from __future__ import annotations

import numpy as np

from lagom.rng import make_rng
from lagom.weights import (
    build_cov_matrix,
    diversity_p,
    excess_growth_rate,
    initial_zipf_weights,
    normalize_log_weights,
    portfolio_weights,
    volatility_vector,
)

PORTFOLIO_NAMES = ("M", "EW", "DW25", "DW50", "DW75")
DW_PS = {"DW25": 0.25, "DW50": 0.50, "DW75": 0.75}


def simulate_cell_paths(
    n_stocks: int,
    rho: float,
    kappa: float,
    heterogeneous: bool,
    horizon_years: int,
    n_paths: int,
    path_seed: int,
    design_seed: int,
    n_steps_override: int | None = None,
    perm: np.ndarray | None = None,
) -> dict[str, dict[str, np.ndarray | float]]:
    """Simulate R paths of N stocks over T years and evaluate M, EW, DW(0.25/0.50/0.75)."""
    n_steps = n_steps_override if n_steps_override is not None else 52 * horizon_years
    dt = float(horizon_years) / float(n_steps)
    sqrt_dt = float(np.sqrt(dt))

    mu0 = initial_zipf_weights(n_stocks)
    sigma = volatility_vector(n_stocks, heterogeneous, design_seed)
    if perm is not None:
        mu0 = mu0[perm]
        sigma = sigma[perm]

    a_mat = build_cov_matrix(sigma, rho)
    half_sig2 = 0.5 * (sigma * sigma)

    rng = make_rng(path_seed)
    x = np.broadcast_to(np.log(mu0), (n_paths, n_stocks)).copy()

    log_v = {name: np.zeros(n_paths, dtype=np.float64) for name in PORTFOLIO_NAMES}
    int_gamma = {name: np.zeros(n_paths, dtype=np.float64) for name in PORTFOLIO_NAMES}
    turnover_sum = {name: np.zeros(n_paths, dtype=np.float64) for name in PORTFOLIO_NAMES}
    prev_post_w = {name: None for name in PORTFOLIO_NAMES}
    wealth_step_res_max = 0.0

    sqrt_rho = float(np.sqrt(rho))
    sqrt_1m_rho = float(np.sqrt(1.0 - rho))

    mu = normalize_log_weights(x)
    mu_init = mu.copy()

    for step in range(n_steps):
        # Target weights at start of step
        w_map = {
            "M": mu,
            "EW": portfolio_weights(mu, "EW"),
            "DW25": portfolio_weights(mu, "DW", 0.25),
            "DW50": portfolio_weights(mu, "DW", 0.50),
            "DW75": portfolio_weights(mu, "DW", 0.75),
        }

        if step > 0:
            for name in PORTFOLIO_NAMES:
                turnover_sum[name] += 0.5 * np.sum(np.abs(w_map[name] - prev_post_w[name]), axis=1)

        # Excess growth rate integration
        for name in PORTFOLIO_NAMES:
            int_gamma[name] += excess_growth_rate(w_map[name], a_mat) * dt

        # Correlated normal shocks
        w0 = rng.standard_normal((n_paths, 1))
        wi = rng.standard_normal((n_paths, n_stocks))
        eps = sqrt_rho * w0 + sqrt_1m_rho * wi
        if perm is not None:
            eps = eps[:, perm]

        log_mu = np.log(np.maximum(mu, 1e-300))
        mean_log_mu = np.mean(log_mu, axis=1, keepdims=True)
        drift = (-kappa * (log_mu - mean_log_mu) - half_sig2) * dt
        dx = drift + (sigma * sqrt_dt) * eps

        g = np.exp(dx)
        x = x + dx
        mu = normalize_log_weights(x)

        for name in PORTFOLIO_NAMES:
            w = w_map[name]
            port_g = np.sum(w * g, axis=1)
            step_log_r = np.log(port_g)
            log_v_next = log_v[name] + step_log_r
            wealth_step_res_max = max(wealth_step_res_max, float(np.max(np.abs((log_v_next - log_v[name]) - step_log_r))))
            log_v[name] = log_v_next
            prev_post_w[name] = (w * g) / port_g[:, None]

    # Final market diagnostics
    hhi_final = np.sum(mu * mu, axis=1)
    log_mu_f = np.log(np.maximum(mu, 1e-300))
    cross_var_final = np.var(log_mu_f, axis=1)
    max_w_final = np.max(mu, axis=1)
    log_v_m = log_v["M"]

    out: dict[str, dict[str, np.ndarray | float]] = {
        "_diag": {
            "hhi_final": hhi_final,
            "cross_var_final": cross_var_final,
            "max_w_final": max_w_final,
            "wealth_step_res_max": wealth_step_res_max,
            "cross_var_x_final": np.var(x, axis=1),
            "min_wealth": min(float(np.min(np.exp(np.clip(log_v[k], -500, 500)))) for k in PORTFOLIO_NAMES),
        }
    }

    for name in PORTFOLIO_NAMES:
        rel_g = log_v[name] - log_v_m
        if name == "M":
            div_chg = np.zeros(n_paths, dtype=np.float64)
            rhs = np.zeros(n_paths, dtype=np.float64)
        elif name == "EW":
            div_chg = np.mean(np.log(np.maximum(mu, 1e-300)) - np.log(np.maximum(mu_init, 1e-300)), axis=1)
            rhs = div_chg + int_gamma[name]
        else:
            p = DW_PS[name]
            div_chg = np.log(diversity_p(mu, p) / diversity_p(mu_init, p))
            rhs = div_chg + (1.0 - p) * int_gamma[name]

        out[name] = {
            "rel_growth": rel_g,
            "div_chg": div_chg,
            "int_gamma": int_gamma[name],
            "identity_residual": np.abs(rel_g - rhs),
            "turnover_weekly": turnover_sum[name] / max(1, n_steps - 1),
        }

    return out
