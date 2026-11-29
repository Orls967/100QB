"""Helper simulasi: seed handling, random walk, dan Monte Carlo generik."""

from __future__ import annotations

import os
from statistics import NormalDist
from typing import Callable

import numpy as np

DEFAULT_SEED = 42


def get_rng(seed: int | None | np.random.Generator = None) -> np.random.Generator:
    """Kembalikan ``numpy.random.Generator`` yang reproducible.

    - ``Generator`` → dikembalikan apa adanya.
    - ``int``       → generator dengan seed tersebut.
    - ``None``      → pakai env ``QB100_SEED`` bila ada, kalau tidak ``DEFAULT_SEED``.
    """
    if isinstance(seed, np.random.Generator):
        return seed
    if seed is None:
        env = os.environ.get("QB100_SEED", "").strip()
        seed = int(env) if env else DEFAULT_SEED
    return np.random.default_rng(seed)


def random_walk(
    n_steps: int,
    n_paths: int = 1,
    step_std: float = 1.0,
    drift: float = 0.0,
    start: float = 0.0,
    seed: int | None | np.random.Generator = None,
) -> np.ndarray:
    """Random walk Gaussian.

    Returns
    -------
    Array bentuk ``(n_steps + 1, n_paths)``; baris pertama = ``start``.
    """
    if n_steps < 0 or n_paths < 1:
        raise ValueError("n_steps harus >= 0 dan n_paths harus >= 1")
    rng = get_rng(seed)
    steps = rng.normal(loc=drift, scale=step_std, size=(n_steps, n_paths))
    paths = np.empty((n_steps + 1, n_paths))
    paths[0] = start
    paths[1:] = start + np.cumsum(steps, axis=0)
    return paths


def monte_carlo(
    func: Callable[[np.random.Generator], float],
    n_sims: int,
    seed: int | None | np.random.Generator = None,
) -> np.ndarray:
    """Monte Carlo generik: jalankan ``func(rng)`` sebanyak ``n_sims`` kali.

    ``func`` menerima satu argumen ``Generator`` dan mengembalikan satu angka
    (atau array). Hasil dikumpulkan dalam satu ``np.ndarray``.
    """
    if n_sims < 1:
        raise ValueError("n_sims harus >= 1")
    rng = get_rng(seed)
    return np.array([func(rng) for _ in range(n_sims)])


def mc_summary(samples: np.ndarray, ci: float = 0.95) -> dict[str, float]:
    """Ringkasan Monte Carlo dengan interval normal-approximation untuk mean."""
    x = np.asarray(samples, dtype=float).ravel()
    if x.size < 2:
        raise ValueError("butuh minimal 2 sampel")
    if not 0.0 < ci < 1.0:
        raise ValueError("ci harus di antara 0 dan 1")
    mean = float(x.mean())
    std = float(x.std(ddof=1))
    se = std / np.sqrt(x.size)
    alpha = (1 - ci) / 2
    z = NormalDist().inv_cdf(1 - alpha)
    return {
        "mean": mean,
        "std": std,
        "se": float(se),
        "ci_low": float(mean - z * se),
        "ci_high": float(mean + z * se),
    }


def running_mean(samples: np.ndarray) -> np.ndarray:
    """Rata-rata kumulatif dari indeks 1..N untuk melihat konvergensi Monte Carlo."""
    x = np.asarray(samples, dtype=float).ravel()
    if x.size == 0:
        raise ValueError("samples tidak boleh kosong")
    return np.cumsum(x) / np.arange(1, x.size + 1, dtype=float)


def running_se(samples: np.ndarray) -> np.ndarray:
    """Standard error kumulatif dari indeks 1..N (indeks pertama bernilai nan)."""
    x = np.asarray(samples, dtype=float).ravel()
    if x.size == 0:
        raise ValueError("samples tidak boleh kosong")
    n = np.arange(1, x.size + 1, dtype=float)
    mean = np.cumsum(x) / n
    var_pop = np.maximum(0.0, np.cumsum(x * x) / n - mean * mean)
    se = np.full_like(n, np.nan)
    if x.size > 1:
        se[1:] = np.sqrt(var_pop[1:] / (n[1:] - 1.0))
    return se
