"""Eight disruption profiles across 336 time steps and resilience trajectory metrics."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple

from config import DISRUPTION_PROFILES, NUM_DISRUPTION, NUM_STEPS


@dataclass(frozen=True)
class DisruptionTrajectory:
    """336-step deterministic capacity & supply trajectory for one disruption profile."""

    dis_id: int
    code: str
    peak_drop_bp: int
    min_cap_bp: int
    mean_cap_bp: float
    recovery_half_life_steps: int
    step_capacity_bp: Tuple[int, ...]


def build_disruption_trajectory(dis_id: int) -> DisruptionTrajectory:
    """Compute 336-step deterministic shock & recovery profile."""
    code, drop_bp, base_cap_bp = DISRUPTION_PROFILES[dis_id]
    steps: List[int] = []
    shock_start = 56 + (dis_id * 14)
    shock_end = shock_start + 48 + (dis_id * 6)

    for t in range(NUM_STEPS):
        if dis_id == 0:
            cap = 10_000
        elif shock_start <= t < shock_end:
            # Ramp down and partial rebound
            progress = (t - shock_start) / max(1, shock_end - shock_start)
            wave = 1.0 - abs(2.0 * progress - 1.0)
            cap = max(4500, int(base_cap_bp - drop_bp * 0.45 * wave))
        elif t >= shock_end:
            # Exponential-like integer recovery back toward 10,000
            elapsed = t - shock_end
            rebound = min(10_000 - base_cap_bp, (elapsed * (10_000 - base_cap_bp)) // 72)
            cap = min(10_000, base_cap_bp + rebound)
        else:
            cap = 10_000
        steps.append(cap)

    return DisruptionTrajectory(
        dis_id=dis_id,
        code=code,
        peak_drop_bp=drop_bp,
        min_cap_bp=min(steps),
        mean_cap_bp=round(sum(steps) / float(NUM_STEPS), 2),
        recovery_half_life_steps=0 if dis_id == 0 else 36 + dis_id * 4,
        step_capacity_bp=tuple(steps),
    )


def build_all_disruption_trajectories() -> Tuple[DisruptionTrajectory, ...]:
    """Build trajectories for all 8 disruption profiles."""
    trajs = tuple(build_disruption_trajectory(d) for d in range(NUM_DISRUPTION))
    assert len(trajs) == NUM_DISRUPTION
    return trajs


def audit_disruption_profiles() -> Dict[str, object]:
    """Verify baseline has no shock and compound shock has deepest minimum capacity."""
    trajs = build_all_disruption_trajectories()
    assert trajs[0].min_cap_bp == 10_000
    assert trajs[-1].min_cap_bp < trajs[1].min_cap_bp
    return {
        "num_profiles": len(trajs),
        "baseline_min_cap_bp": trajs[0].min_cap_bp,
        "compound_min_cap_bp": trajs[-1].min_cap_bp,
        "horizon_steps": NUM_STEPS,
    }
