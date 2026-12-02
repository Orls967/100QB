"""Exotic option pricing from simulated daily LSV paths:
- Forward-start call (ATM & skew strikes over [T1, T2])
- Up-and-out barrier call (daily monitoring + Broadie-Glasserman-Kou info)
- Quarterly capped/floored cliquet
"""

from __future__ import annotations

import math
import numpy as np

from lsv.implied import implied_vol_call


def price_exotics_from_daily(
    s_daily: np.ndarray,
    r: float,
    q: float,
    s0: float,
    steps_per_year: int = 252,
) -> dict[str, float]:
    """Evaluate forward-start, up-and-out barrier, cliquet, and forward skew on `s_daily`."""
    idx_t1 = int(round(0.5 * steps_per_year))
    idx_t2 = int(round(1.5 * steps_per_year))
    idx_1y = steps_per_year

    s_t1 = s_daily[:, idx_t1]
    s_t2 = s_daily[:, idx_t2]
    rel_fwd = s_t2 / s_t1

    # Forward-start call (payoff at T2 scaled by S0): discounted to t=0
    disc_t2 = math.exp(-r * 1.5)
    fwd_90 = float(np.mean(np.maximum(rel_fwd - 0.90, 0.0))) * s0 * disc_t2
    fwd_atm = float(np.mean(np.maximum(rel_fwd - 1.00, 0.0))) * s0 * disc_t2
    fwd_110 = float(np.mean(np.maximum(rel_fwd - 1.10, 0.0))) * s0 * disc_t2

    # Forward implied vols on effective horizon T2 - T1 = 1.0 (present value at T1 = fwd / exp(-r*T1))
    # Note: E[e^{-r T2} S_0 max(S_{T2}/S_{T1} - k, 0)] == e^{-r T1} * BS_call(S_0, k*S_0, T2-T1, r, q, sigma_fwd)
    scale_t1 = math.exp(r * 0.5)
    iv_90 = implied_vol_call(fwd_90 * scale_t1, s0, 0.90 * s0, 1.0, r, q)
    iv_100 = implied_vol_call(fwd_atm * scale_t1, s0, 1.00 * s0, 1.0, r, q)
    iv_110 = implied_vol_call(fwd_110 * scale_t1, s0, 1.10 * s0, 1.0, r, q)
    fwd_skew = (iv_90 - iv_110) / 0.20

    # Up-and-out barrier call (K=100, B=125, T=1.0, daily monitoring)
    s_1y = s_daily[:, : idx_1y + 1]
    max_s = np.max(s_1y, axis=1)
    disc_1y = math.exp(-r * 1.0)
    uao_payoff = np.where(max_s < 125.0, np.maximum(s_1y[:, -1] - 100.0, 0.0), 0.0)
    uao_price = float(np.mean(uao_payoff)) * disc_1y

    # Broadie-Glasserman-Kou continuity-adjusted barrier (informational)
    b_bgk = 125.0 * math.exp(0.5826 * 0.20 * math.sqrt(1.0 / steps_per_year))
    uao_bgk = float(np.mean(np.where(max_s < b_bgk, np.maximum(s_1y[:, -1] - 100.0, 0.0), 0.0))) * disc_1y

    # Cliquet: 4 quarterly periods over T=1.0, cap=+6%, floor=-2%, global floor=0%
    q_steps = [0, steps_per_year // 4, steps_per_year // 2, (3 * steps_per_year) // 4, steps_per_year]
    sum_ret = np.zeros(s_daily.shape[0], dtype=np.float64)
    for j in range(4):
        ret_j = s_daily[:, q_steps[j + 1]] / s_daily[:, q_steps[j]] - 1.0
        sum_ret += np.clip(ret_j, -0.02, 0.06)
    cliquet_price = float(np.mean(np.maximum(sum_ret, 0.0))) * s0 * disc_1y

    return {
        "fwd_atm": fwd_atm,
        "fwd_iv_90": iv_90,
        "fwd_iv_100": iv_100,
        "fwd_iv_110": iv_110,
        "fwd_skew": fwd_skew,
        "barrier_uao": uao_price,
        "barrier_bgk_info": uao_bgk,
        "cliquet": cliquet_price,
    }
