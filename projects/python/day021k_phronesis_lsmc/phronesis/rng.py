"""Deterministic PCG64 RNG helpers."""

from __future__ import annotations

import hashlib
import numpy as np


def derive_seed(base_seed: int, *parts: object) -> int:
    """Derive a deterministic 64-bit integer seed via SHA-256."""
    payload = "|".join([str(base_seed), *[str(p) for p in parts]]).encode("utf-8")
    digest = hashlib.sha256(payload).digest()
    return int.from_bytes(digest[:8], "little")


def make_rng(base_seed: int, *parts: object) -> np.random.Generator:
    """Create an isolated numpy Generator backed by PCG64."""
    return np.random.Generator(np.random.PCG64(derive_seed(base_seed, *parts)))
