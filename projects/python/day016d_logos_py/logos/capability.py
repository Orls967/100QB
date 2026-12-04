"""Saturating language-pair competency training and capacity trade-off model."""

from __future__ import annotations

from dataclasses import dataclass
import numpy as np


@dataclass(frozen=True)
class TrainingRegime:
    regime_id: int
    code: str
    effort: float
    eta: float
    cap_penalty: float
    rare_target_mult: float


TRAINING_REGIMES = (
    TrainingRegime(0, "TR_0_None", 0.00, 0.08, 0.00, 1.0),
    TrainingRegime(1, "TR_1_Low", 0.10, 0.10, 0.06, 1.1),
    TrainingRegime(2, "TR_2_MediumUniform", 0.22, 0.12, 0.12, 1.2),
    TrainingRegime(3, "TR_3_TargetedRare", 0.30, 0.15, 0.16, 1.7),
    TrainingRegime(4, "TR_4_Intensive", 0.45, 0.18, 0.24, 1.4),
    TrainingRegime(5, "TR_5_Overcommit", 0.65, 0.20, 0.42, 1.5),
)


def init_competencies(rng: np.random.Generator, beta_a: np.ndarray, beta_b: np.ndarray) -> np.ndarray:
    """Sample initial Beta-bounded language-pair competencies in [0.05, 0.98]."""
    comp = rng.beta(beta_a, beta_b)
    return np.clip(comp, 0.05, 0.98)


def UpdateSaturatingCompetency(
    comp: np.ndarray,
    effort: float,
    eta: float,
    cap_penalty: float,
    rare_mask: np.ndarray,
    rare_boost: float,
    training_window_mult: float,
    decay_rate: float = 0.0012,
) -> tuple[np.ndarray, float, float]:
    """Update saturating competency gain = eta * effort * (1 - comp) and return capacity shrink.

    Training consumes current-tick service capacity and raises future-tick competency.
    """
    if effort <= 0.0:
        updated = np.clip(comp - decay_rate * comp, 0.05, 0.99)
        return updated, 0.0, 0.0

    eff_arr = np.where(rare_mask, effort * rare_boost, effort * 0.70)
    gain = eta * eff_arr * training_window_mult * (1.0 - comp)
    updated = np.clip(comp + gain - decay_rate * 0.4 * comp, 0.05, 0.99)
    training_units = float(np.sum(eff_arr) * 0.02)
    cap_shrink_frac = min(0.55, float(np.mean(eff_arr)) * cap_penalty)
    return updated, training_units, cap_shrink_frac
