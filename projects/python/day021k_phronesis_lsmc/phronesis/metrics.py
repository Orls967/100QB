"""Statistical helpers for paired and one-sample t-tests."""

from __future__ import annotations

import math
import numpy as np


def one_sample_stats(vals: np.ndarray, mu0: float = 0.0) -> dict[str, float]:
    diff = np.asarray(vals, dtype=np.float64) - mu0
    n = len(diff)
    mu = float(np.mean(diff))
    sd = float(np.std(diff, ddof=1)) if n > 1 else 0.0
    se = sd / math.sqrt(n) if n > 0 else 0.0
    t_stat = (mu / se) if se > 0.0 else 0.0
    cohen_d = (mu / sd) if sd > 0.0 else 0.0
    return {"mean_diff": mu, "se": se, "t_stat": t_stat, "cohen_d": cohen_d}


def paired_stats(a: np.ndarray, b: np.ndarray) -> dict[str, float]:
    return one_sample_stats(np.asarray(a, dtype=np.float64) - np.asarray(b, dtype=np.float64), 0.0)
