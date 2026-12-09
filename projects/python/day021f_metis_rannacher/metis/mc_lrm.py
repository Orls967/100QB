"""Independent Monte Carlo + Likelihood Ratio Method (LRM) benchmark for DIG_CALL."""

from __future__ import annotations

import math
import numpy as np

from .rng import make_rng


def mc_lrm_digital_call(
    S0: float,
    K: float,
    r: float,
    sigma: float,
    T: float,
    n_paths: int = 200_000,
    n_batches: int = 16,
    seed_tag: str = "lrm_anchor",
) -> dict[str, float]:
    """Estimate DIG_CALL price and Delta via antithetic MC + LRM using isolated PCG64 streams."""
    sqrtT = math.sqrt(T)
    sig_sqrtT = sigma * sqrtT
    drift = (r - 0.5 * sigma * sigma) * T
    disc = math.exp(-r * T)
    per_batch = n_paths // (2 * n_batches)

    price_batches = np.empty(n_batches, dtype=np.float64)
    delta_batches = np.empty(n_batches, dtype=np.float64)

    for b in range(n_batches):
        rng = make_rng(seed_tag, S0, K, r, sigma, T, b)
        z = rng.standard_normal(per_batch)
        z_all = np.concatenate([z, -z])
        ST = S0 * np.exp(drift + sig_sqrtT * z_all)
        payoff = disc * (ST > K).astype(np.float64)
        score = z_all / (S0 * sig_sqrtT)
        price_batches[b] = float(np.mean(payoff))
        delta_batches[b] = float(np.mean(payoff * score))

    p_mean = float(np.mean(price_batches))
    p_se = float(np.std(price_batches, ddof=1) / math.sqrt(n_batches))
    d_mean = float(np.mean(delta_batches))
    d_se = float(np.std(delta_batches, ddof=1) / math.sqrt(n_batches))
    return {
        "price": p_mean,
        "price_se": p_se,
        "delta": d_mean,
        "delta_se": d_se,
        "n_paths_used": 2 * per_batch * n_batches,
    }
