"""Deterministic SplitMix64 + Xoshiro256++ RNG, FNV-1a hashing, and parallel_map."""

from __future__ import annotations

import multiprocessing as mp
from dataclasses import dataclass
from typing import Callable, Iterable, List, Sequence, TypeVar

MASTER_SEED: int = 2026112902
FNV_OFFSET: int = 14695981039346656037
FNV_PRIME: int = 1099511628211
MASK64: int = 0xFFFFFFFFFFFFFFFF

T = TypeVar("T")
R = TypeVar("R")


def splitmix64(z: int) -> int:
    z &= MASK64
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
    return (z ^ (z >> 31)) & MASK64


def _rotl64(x: int, k: int) -> int:
    return ((x << k) | (x >> (64 - k))) & MASK64


class Xoshiro256pp:
    def __init__(self, seed: int = MASTER_SEED) -> None:
        self.s = [0, 0, 0, 0]
        st = seed & MASK64
        for i in range(4):
            st = (st + 0x9E3779B97F4A7C15) & MASK64
            self.s[i] = splitmix64(st)

    def next_u64(self) -> int:
        s = self.s
        res = (_rotl64((s[0] + s[3]) & MASK64, 23) + s[0]) & MASK64
        t = (s[1] << 17) & MASK64
        s[2] ^= s[0]
        s[3] ^= s[1]
        s[1] ^= s[2]
        s[0] ^= s[3]
        s[2] ^= t
        s[3] = _rotl64(s[3], 45)
        return res

    def next_bp(self) -> int:
        return (self.next_u64() >> 11) % 10000

    def next_range(self, lo: int, hi: int) -> int:
        if hi <= lo:
            return lo
        span = hi - lo + 1
        return lo + ((self.next_u64() >> 11) % span)


def fnv1a_bytes(data: bytes, h: int = FNV_OFFSET) -> int:
    for b in data:
        h ^= b
        h = (h * FNV_PRIME) & MASK64
    return h


def fnv1a_u32pair(a: int, b: int) -> int:
    buf = bytes([
        a & 0xFF, (a >> 8) & 0xFF, (a >> 16) & 0xFF, (a >> 24) & 0xFF,
        b & 0xFF, (b >> 8) & 0xFF, (b >> 16) & 0xFF, (b >> 24) & 0xFF,
    ])
    return fnv1a_bytes(buf, FNV_OFFSET)


@dataclass(frozen=True)
class CRNShock:
    intro_mult_fp: int
    spread_mult_fp: int
    detect_shift_fp: int
    seed: int


def sample_crn_shock(sentinel_id: int, rep: int) -> CRNShock:
    seed = splitmix64(MASTER_SEED ^ fnv1a_u32pair(sentinel_id, rep))
    rng = Xoshiro256pp(seed)
    intro_mult_fp = 8000 + rng.next_range(0, 4000)
    spread_mult_fp = 8500 + rng.next_range(0, 3000)
    detect_shift_fp = -1000 + rng.next_range(0, 2000)
    return CRNShock(intro_mult_fp, spread_mult_fp, detect_shift_fp, seed)


def parallel_map(items: Sequence[T], workers: int, fn: Callable[[T], R]) -> List[R]:
    n = len(items)
    if n == 0:
        return []
    w = max(1, min(workers, n))
    if w == 1:
        return [fn(x) for x in items]
    ctx = mp.get_context("fork")
    chunk = max(1, (n + w - 1) // (w * 4))
    with ctx.Pool(processes=w) as pool:
        return pool.map(fn, items, chunksize=chunk)
