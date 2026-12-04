"""Saturating competency curve asymptotics, catch-up horizon, and training efficiency."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .capability import TRAINING_REGIMES, UpdateSaturatingCompetency


@dataclass
class CompetencyTrajectoryStats:
    initial_mean: float
    final_mean: float
    steady_state_bound: float
    marginal_gain_first_step: float
    marginal_gain_last_step: float
    catchup_ticks_to_75: int


def simulate_competency_trajectory(
    init_comp: float,
    regime_idx: int,
    steps: int = 120,
    is_rare: bool = True,
    rare_boost: float = 1.6,
) -> CompetencyTrajectoryStats:
    """Simulate a single-pair saturating competency trajectory under TR_0-TR_5."""
    tr = TRAINING_REGIMES[regime_idx]
    c_arr = np.array([init_comp], dtype=np.float64)
    rare_mask = np.array([is_rare], dtype=bool)
    first_gain = 0.0
    last_gain = 0.0
    catchup = -1

    for t in range(steps):
        prev = float(c_arr[0])
        c_arr, _, _ = UpdateSaturatingCompetency(
            c_arr,
            effort=tr.effort,
            eta=tr.eta,
            cap_penalty=tr.cap_penalty,
            rare_mask=rare_mask,
            rare_boost=rare_boost,
            training_window_mult=1.0,
        )
        curr = float(c_arr[0])
        if t == 0:
            first_gain = curr - prev
        last_gain = curr - prev
        if catchup < 0 and curr >= 0.75:
            catchup = t + 1

    eff = tr.effort * (rare_boost if is_rare else 0.70)
    a = tr.eta * eff
    d = 0.0012 * (0.4 if tr.effort > 0 else 1.0)
    steady = a / (a + d) if (a + d) > 0 else 0.05
    steady = max(0.05, min(0.99, steady))

    return CompetencyTrajectoryStats(
        initial_mean=init_comp,
        final_mean=float(c_arr[0]),
        steady_state_bound=steady,
        marginal_gain_first_step=first_gain,
        marginal_gain_last_step=last_gain,
        catchup_ticks_to_75=catchup,
    )


def verify_competency_trajectory_invariants() -> bool:
    """Verify saturating diminishing marginal gains and higher steady-state under targeted training."""
    t_none = simulate_competency_trajectory(0.45, 0, steps=90)
    t_rare = simulate_competency_trajectory(0.45, 3, steps=90)
    if t_none.final_mean >= t_none.initial_mean:
        return False
    if t_rare.final_mean <= t_rare.initial_mean:
        return False
    if t_rare.marginal_gain_first_step <= t_rare.marginal_gain_last_step:
        return False
    if not (math.isfinite(t_rare.steady_state_bound) and t_rare.steady_state_bound > t_none.steady_state_bound):
        return False
    return True
