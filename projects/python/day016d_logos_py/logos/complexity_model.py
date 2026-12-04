"""Discrete document complexity categories and D7_ComplexitySpike ramp model."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

COMPLEXITY_CATEGORIES = (
    ("CAT_0_Routine", 0.15, 0.45),
    ("CAT_1_Standard", 0.32, 0.30),
    ("CAT_2_Technical", 0.58, 0.17),
    ("CAT_3_Critical", 0.82, 0.08),
)


@dataclass
class ComplexityMix:
    mean_complexity: float
    high_complexity_share: float
    adjusted_review_thresh: float


def sample_complexity_mix(
    rng: np.random.Generator,
    n_docs: int,
    ramp_add: float,
    base_thresh: float = 0.72,
) -> ComplexityMix:
    """Sample discrete document complexity categories and apply slow spike ramp."""
    if n_docs <= 0:
        return ComplexityMix(0.30 + ramp_add, 0.08, base_thresh)
    probs = np.array([c[2] for c in COMPLEXITY_CATEGORIES], dtype=np.float64)
    vals = np.array([c[1] for c in COMPLEXITY_CATEGORIES], dtype=np.float64)
    counts = rng.multinomial(n_docs, probs)
    mean_c = float(np.sum(counts * vals) / n_docs) + ramp_add
    mean_c = min(0.95, max(0.05, mean_c))
    high_share = float((counts[2] + counts[3]) / n_docs)
    adj_thresh = min(0.90, base_thresh + 0.12 * ramp_add)
    return ComplexityMix(
        mean_complexity=mean_c,
        high_complexity_share=high_share,
        adjusted_review_thresh=adj_thresh,
    )


def verify_complexity_fixtures() -> bool:
    """Verify complexity ramp increases mean complexity and review threshold."""
    g1 = np.random.Generator(np.random.PCG64(999))
    g2 = np.random.Generator(np.random.PCG64(999))
    m0 = sample_complexity_mix(g1, 100, ramp_add=0.0)
    m1 = sample_complexity_mix(g2, 100, ramp_add=0.35)
    return (
        math.isfinite(m0.mean_complexity)
        and m1.mean_complexity > m0.mean_complexity
        and m1.adjusted_review_thresh > m0.adjusted_review_thresh
    )
