"""Statistical summary, paired CRN t-tests with SE floor & hampa guard, and correlation."""

from __future__ import annotations

import math
import numpy as np


def summarize_samples(vals: np.ndarray) -> dict[str, float | bool]:
    n = len(vals)
    all_finite = bool(np.all(np.isfinite(vals)))
    mean = float(np.mean(vals))
    var = float(np.var(vals, ddof=1)) if n > 1 else 0.0
    se = math.sqrt(var / n) if n > 0 else 0.0
    return {
        "n": n,
        "mean": mean,
        "var": var,
        "se": se,
        "all_finite": all_finite,
        "has_variance": se > 1e-15,
    }


def paired_t_test(diffs: np.ndarray) -> dict[str, float | str]:
    n = len(diffs)
    if n < 2:
        return {"mean": 0.0, "se": 0.0, "t": 0.0, "d": 0.0, "status": "hampa"}
    mean = float(np.mean(diffs))
    sd = float(np.std(diffs, ddof=1))
    se = sd / math.sqrt(n)
    if se < 1e-15:
        return {"mean": mean, "se": se, "t": 0.0, "d": 0.0, "status": "hampa"}
    t_val = mean / se
    d_val = mean / sd if sd > 1e-15 else 0.0
    status = "hampa" if (abs(t_val) > 1e3 or abs(d_val) > 50.0) else "ok"
    return {"mean": mean, "se": se, "t": t_val, "d": d_val, "status": status}


def pearson_corr(x: np.ndarray, y: np.ndarray) -> tuple[float, float]:
    """Return Pearson correlation r and Fisher-z approximate SE."""
    if len(x) < 3 or np.std(x) < 1e-15 or np.std(y) < 1e-15:
        return 0.0, 1.0
    r = float(np.corrcoef(x, y)[0, 1])
    se = (1.0 - r * r) / math.sqrt(max(len(x) - 2, 1))
    return r, se
