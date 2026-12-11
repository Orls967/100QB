"""Deterministic PCG64 RNG, FNV-1a 64-bit checksum, and fixed numeric formatters."""

from __future__ import annotations

import numpy as np

FNV1A_OFFSET = 14695981039346656037
FNV1A_PRIME = 1099511628211
MASK64 = 0xFFFFFFFFFFFFFFFF


def derive_seed(base_seed: int, cell_id: int, tag: int = 0) -> int:
    """Derive a deterministic 64-bit seed from base_seed, cell_id, and tag via SplitMix64 mixing."""
    z = (int(base_seed) + (int(cell_id) + 1) * 0x9E3779B97F4A7C15 + int(tag) * 0xBF58476D1CE4E5B9) & MASK64
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
    return (z ^ (z >> 31)) & MASK64


def make_rng(seed: int) -> np.random.Generator:
    """Create an isolated numpy PCG64 Generator."""
    return np.random.Generator(np.random.PCG64(int(seed)))


def fnv1a64_bytes(data: bytes, init_h: int = FNV1A_OFFSET) -> int:
    """Compute FNV-1a 64-bit hash over raw bytes."""
    h = init_h
    for b in data:
        h = ((h ^ b) * FNV1A_PRIME) & MASK64
    return h


def fmt_fixed(val: float, decimals: int = 6) -> str:
    """Deterministic fixed-point formatter with -0 normalization."""
    if not np.isfinite(val):
        return "0"
    s = f"{float(val):.{decimals}f}"
    if s.startswith("-") and all(ch in "0." for ch in s[1:]):
        return s[1:]
    return s


def fmt_sci(val: float, sig: int = 12) -> str:
    """Deterministic scientific-notation formatter."""
    if not np.isfinite(val):
        return "0.000000000000e+00"
    return f"{float(val):.{sig}e}"
