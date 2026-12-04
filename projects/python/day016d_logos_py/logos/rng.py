"""Deterministic PRNG (PCG64), vectorized uint64 pair hashing, and FNV-1a 64-bit."""

from __future__ import annotations

import numpy as np

FNV_OFFSET_64 = 14695981039346656037
FNV_PRIME_64 = 1099511628211
MASK_64 = 0xFFFFFFFFFFFFFFFF


def splitmix64(x: int) -> int:
    """Advance a 64-bit SplitMix64 mixing step."""
    z = (x + 0x9E3779B97F4A7C15) & MASK_64
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK_64
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK_64
    return (z ^ (z >> 31)) & MASK_64


def derive_seed(master: int, sc_id: int) -> int:
    """Derive a deterministic 64-bit seed from master and scenario/cell ID."""
    x = (master ^ (((sc_id + 1) * 0xD6E8FEB86659FD93) & MASK_64)) & MASK_64
    return splitmix64(x)


def make_generator(seed: int) -> np.random.Generator:
    """Construct a numpy Generator backed by PCG64."""
    return np.random.Generator(np.random.PCG64(int(seed)))


def fnv1a_bytes(data: bytes, h: int = FNV_OFFSET_64) -> int:
    """Compute FNV-1a 64-bit hash identical to the C/Go reference definition."""
    for b in data:
        h ^= b
        h = (h * FNV_PRIME_64) & MASK_64
    return h


def vectorized_pair_noise(sc_id: int, i_idx: np.ndarray, j_idx: np.ndarray) -> np.ndarray:
    """Compute deterministic uint64-hashed pair noise in [0, 1) for all (i, j) pairs."""
    sc_mix = np.uint64((sc_id + 1) * 0x9E3779B97F4A7C15 & MASK_64)
    c1 = np.uint64(0xBF58476D1CE4E5B9)
    c2 = np.uint64(0x94D049BB133111EB)
    h = sc_mix ^ ((i_idx + np.uint64(1)) * c1) ^ ((j_idx + np.uint64(1)) * c2)
    h ^= h >> np.uint64(30)
    h = h * c1
    h ^= h >> np.uint64(27)
    h = h * c2
    h ^= h >> np.uint64(31)
    return (h & np.uint64(0xFFFF)).astype(np.float64) * (1.0 / 65536.0)
