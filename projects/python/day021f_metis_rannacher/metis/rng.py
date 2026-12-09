"""Deterministic RNG utilities using numpy.random.PCG64 (PY-05)."""

from __future__ import annotations

import hashlib
import numpy as np


def derive_seed(*parts: object) -> int:
    """Derive a deterministic 64-bit integer seed from arbitrary hashable parts."""
    h = hashlib.sha256()
    for p in parts:
        h.update(str(p).encode("utf-8"))
        h.update(b"|")
    return int.from_bytes(h.digest()[:8], "little")


def make_rng(*parts: object) -> np.random.Generator:
    """Create an isolated PCG64 Generator seeded deterministically."""
    return np.random.Generator(np.random.PCG64(derive_seed(*parts)))
