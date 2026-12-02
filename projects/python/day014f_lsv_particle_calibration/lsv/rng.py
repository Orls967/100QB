"""Deterministic PRNG (PCG64) and FNV-1a hashing utilities."""

from __future__ import annotations

import hashlib
import numpy as np


def derive_seed(base_seed: int, *tags: int | str) -> int:
    """Derive a deterministic 64-bit integer seed from base_seed and tags via SHA-256."""
    h = hashlib.sha256()
    h.update(str(base_seed).encode("utf-8"))
    for t in tags:
        h.update(b":")
        h.update(str(t).encode("utf-8"))
    return int.from_bytes(h.digest()[:8], "little")


def make_rng(base_seed: int, *tags: int | str) -> np.random.Generator:
    """Create a numpy.random.Generator(PCG64) seeded deterministically."""
    return np.random.Generator(np.random.PCG64(derive_seed(base_seed, *tags)))


def fnv1a_bytes(data: bytes) -> int:
    """Compute 64-bit FNV-1a checksum."""
    h = 0xCBF29CE484222325
    for b in data:
        h ^= b
        h = (h * 0x0100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h
