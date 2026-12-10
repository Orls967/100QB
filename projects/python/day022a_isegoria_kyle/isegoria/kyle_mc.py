"""Monte Carlo N-auction path simulator for Kyle (1985) and zero-edge placebo."""

from __future__ import annotations

import math
from dataclasses import dataclass
import numpy as np

from .rng import make_rng


@dataclass(frozen=True)
class KyleMcSummary:
    n_replications: int
    mean_insider_profit: float
    se_insider_profit: float
    mean_mm_profit: float
    se_mm_profit: float
    mean_noise_loss: float
    se_noise_loss: float
    var_p_final: float
    se_var_p_final: float
    var_residual_final: float


def simulate_kyle_mc(
    n_auctions: int,
    sigma0: float,
    sigma_u: float,
    lambdas: np.ndarray,
    betas: np.ndarray,
    n_reps: int,
    base_seed: int,
    cell_id: int,
    placebo: bool = False,
    zero_signal_identical: bool = False,
) -> KyleMcSummary:
    """Simulate R independent N-auction Kyle paths using block-derived PCG64 streams.

    PRNG draw order is strictly identical between control and placebo (QNT-05 / SIM-13):
      1. v ~ N(0, sigma0)
      2. v_prime ~ N(0, sigma0)
      3. u ~ N(0, sigma_u^2 * dt) of shape (R, N)
    For control (or zero_signal_identical=True), the insider observes v.
    For placebo, the insider observes independent signal v_prime.
    """
    dt = 1.0 / float(n_auctions)
    sd_v = math.sqrt(sigma0)
    sd_u = sigma_u * math.sqrt(dt)

    # Split into fixed blocks of 50 replications so seeding by (seed, cell_id, block_id) is worker-invariant
    block_size = 50
    ins_profits = np.empty(n_reps, dtype=np.float64)
    mm_profits = np.empty(n_reps, dtype=np.float64)
    noise_losses = np.empty(n_reps, dtype=np.float64)
    p_finals = np.empty(n_reps, dtype=np.float64)
    resid_finals = np.empty(n_reps, dtype=np.float64)

    cursor = 0
    block_id = 0
    while cursor < n_reps:
        cnt = min(block_size, n_reps - cursor)
        rng = make_rng(base_seed, cell_id, block_id, "kyle_block")
        v = rng.normal(0.0, sd_v, size=cnt)
        v_prime = rng.normal(0.0, sd_v, size=cnt)
        u = rng.normal(0.0, sd_u, size=(cnt, n_auctions))

        signal = v_prime if (placebo and not zero_signal_identical) else v

        p = np.zeros(cnt, dtype=np.float64)
        ins_p = np.zeros(cnt, dtype=np.float64)
        mm_p = np.zeros(cnt, dtype=np.float64)
        noi_l = np.zeros(cnt, dtype=np.float64)

        for k in range(n_auctions):
            x_k = betas[k] * dt * (signal - p)
            u_k = u[:, k]
            y_k = x_k + u_k
            p_new = p + lambdas[k] * y_k

            ins_p += (v - p_new) * x_k
            # Market maker clears y_k at price p_new, earning (p_new - v) * y_k = -(v - p_new) * y_k
            mm_p += (p_new - v) * y_k
            # Noise traders trade u_k at price p_new, losing (v - p_new) * (-u_k) = (p_new - v) * u_k
            # Note: ins_p + mm_p + (-noi_l) == 0 pathwise!
            noi_l += (p_new - v) * u_k
            p = p_new

        ins_profits[cursor : cursor + cnt] = ins_p
        mm_profits[cursor : cursor + cnt] = mm_p
        noise_losses[cursor : cursor + cnt] = noi_l
        p_finals[cursor : cursor + cnt] = p
        resid_finals[cursor : cursor + cnt] = v - p
        cursor += cnt
        block_id += 1

    mean_ins = float(np.mean(ins_profits))
    se_ins = float(np.std(ins_profits, ddof=1) / math.sqrt(n_reps))
    mean_mm = float(np.mean(mm_profits))
    se_mm = float(np.std(mm_profits, ddof=1) / math.sqrt(n_reps))
    mean_noi = float(np.mean(noise_losses))
    se_noi = float(np.std(noise_losses, ddof=1) / math.sqrt(n_reps))

    # Sample variance of p_N (since E[p_N] = 0 theoretically; use centered sample variance and its SE)
    p_sq = (p_finals - float(np.mean(p_finals))) ** 2
    var_p = float(np.sum(p_sq) / (n_reps - 1))
    se_var_p = float(np.std(p_sq, ddof=1) / math.sqrt(n_reps))

    var_resid = float(np.var(resid_finals, ddof=1))

    return KyleMcSummary(
        n_replications=n_reps,
        mean_insider_profit=mean_ins,
        se_insider_profit=se_ins,
        mean_mm_profit=mean_mm,
        se_mm_profit=se_mm,
        mean_noise_loss=mean_noi,
        se_noise_loss=se_noi,
        var_p_final=var_p,
        se_var_p_final=se_var_p,
        var_residual_final=var_resid,
    )
