"""Deterministic SplitMix64 PRNG, FNV-1a 64-bit, and SHA-256 helpers."""

from __future__ import annotations

import hashlib

MASK64 = 0xFFFFFFFFFFFFFFFF
FNV_OFFSET = 14695981039346656037
FNV_PRIME = 1099511628211


def splitmix64_next(state: int) -> tuple[int, int]:
    """Advance SplitMix64 state and return (value_u64, next_state)."""
    s = (state + 0x9E3779B97F4A7C15) & MASK64
    z = s
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
    z = z ^ (z >> 31)
    return z, s


class DeterministicRNG:
    """Fast, pure-Python deterministic SplitMix64 PRNG."""

    __slots__ = ("state",)

    def __init__(self, seed: int) -> None:
        self.state = seed & MASK64

    def next_u64(self) -> int:
        val, self.state = splitmix64_next(self.state)
        return val

    def next_int(self, lo: int, hi: int) -> int:
        """Return deterministic integer in [lo, hi] inclusive."""
        if hi <= lo:
            return lo
        span = hi - lo + 1
        return lo + (self.next_u64() % span)

    def next_float01(self) -> float:
        """Return deterministic float in [0.0, 1.0)."""
        return (self.next_u64() >> 11) * (1.0 / (1 << 53))

    def next_bp(self, lo_bp: int, hi_bp: int) -> int:
        """Return deterministic basis points in [lo_bp, hi_bp]."""
        return self.next_int(lo_bp, hi_bp)


def scenario_seed(master_seed: int, sc_id: int) -> int:
    """Derive deterministic per-scenario seed."""
    val, _ = splitmix64_next(master_seed ^ ((sc_id + 1) * 0xD6E8FEB86659FD93))
    return val


def entity_seed(master_seed: int, ent_id: int) -> int:
    """Derive deterministic per-entity seed."""
    val, _ = splitmix64_next(master_seed ^ ((ent_id + 101) * 0xA5A3564E27F8862D))
    return val


def fnv1a_bytes(data: bytes, h: int = FNV_OFFSET) -> int:
    """Compute FNV-1a 64-bit hash over bytes."""
    for b in data:
        h ^= b
        h = (h * FNV_PRIME) & MASK64
    return h


def fnv1a_text(text: str, h: int = FNV_OFFSET) -> int:
    """Compute FNV-1a 64-bit hash over UTF-8 text."""
    return fnv1a_bytes(text.encode("utf-8"), h)


def sha256_bytes(data: bytes) -> str:
    """Return hex SHA-256 digest."""
    return hashlib.sha256(data).hexdigest()
