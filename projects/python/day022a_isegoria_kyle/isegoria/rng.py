"""Deterministic PCG64 PRNG and FNV-1a 64-bit / fixed-format helpers (PY-05)."""

from __future__ import annotations

import hashlib
import math
import numpy as np


def derive_seed(base_seed: int, cell_id: int, block_id: int = 0, tag: str = "") -> int:
    """Derive a deterministic 128-bit integer seed from (base_seed, cell_id, block_id, tag)."""
    payload = f"{base_seed}:{cell_id}:{block_id}:{tag}".encode("utf-8")
    digest = hashlib.sha256(payload).digest()
    return int.from_bytes(digest[:16], "big")


def make_rng(base_seed: int, cell_id: int, block_id: int = 0, tag: str = "") -> np.random.Generator:
    """Create a deterministic numpy Generator backed by PCG64."""
    return np.random.Generator(np.random.PCG64(derive_seed(base_seed, cell_id, block_id, tag)))


def fnv1a_64_bytes(data: bytes) -> str:
    """Compute C-identical 64-bit FNV-1a hex digest over raw bytes."""
    h = 14695981039346656037
    prime = 1099511628211
    mask = 0xFFFFFFFFFFFFFFFF
    for b in data:
        h ^= b
        h = (h * prime) & mask
    return f"{h:016x}"


def fmt_float(value: float, decimals: int = 10) -> str:
    """Deterministic locale-independent float formatter rejecting NaN/Inf."""
    if not math.isfinite(value):
        raise ValueError(f"Non-finite float in deterministic formatter: {value!r}")
    if abs(value) == 0.0:
        return "0." + ("0" * decimals) if decimals > 0 else "0"
    return f"{value:.{decimals}f}"
