"""Fixed-point arithmetic (FP_SCALE = 10_000), integer sqrt, formatting, and statistics."""

from __future__ import annotations

from typing import List, Sequence, Tuple

FP_SCALE: int = 10_000


def abs64(x: int) -> int:
    return -x if x < 0 else x


def clamp64(x: int, lo: int, hi: int) -> int:
    if x < lo:
        return lo
    if x > hi:
        return hi
    return x


def min64(a: int, b: int) -> int:
    return a if a < b else b


def max64(a: int, b: int) -> int:
    return a if a > b else b


def trunc_div(num: int, den: int) -> int:
    if den == 0 or num == 0:
        return 0
    q = abs(num) // abs(den)
    return -q if (num < 0) != (den < 0) else q


def fp_mul_div(a: int, b: int, denom: int) -> int:
    if denom == 0 or a == 0 or b == 0:
        return 0
    prod = a * b
    if prod >= 0 and denom > 0:
        return prod // denom
    return trunc_div(prod, denom)


def fp_mul(a: int, b: int) -> int:
    if a == 0 or b == 0:
        return 0
    prod = a * b
    if prod >= 0:
        return prod // FP_SCALE
    return -((-prod) // FP_SCALE)


def fp_div(a: int, b: int) -> int:
    if b == 0 or a == 0:
        return 0
    return fp_mul_div(a, FP_SCALE, b)


def isqrt_u64(n: int) -> int:
    if n <= 0:
        return 0
    x = 1 << ((n.bit_length() + 1) // 2)
    while True:
        y = (x + n // x) >> 1
        if y >= x:
            return x
        x = y


def fmt_fp4(v: int) -> str:
    neg = v < 0
    uv = -v if neg else v
    whole = uv // FP_SCALE
    frac = uv % FP_SCALE
    if neg:
        return f"-{whole}.{frac:04d}"
    return f"{whole}.{frac:04d}"


def fmt_fp2(v: int) -> str:
    uv = -v if v < 0 else v
    rounded = (uv + 50) // 100
    whole = rounded // 100
    frac = rounded % 100
    if v < 0 and rounded > 0:
        return f"-{whole}.{frac:02d}"
    return f"{whole}.{frac:02d}"


def mean_fp(xs: Sequence[int]) -> int:
    if not xs:
        return 0
    return trunc_div(sum(xs), len(xs))


def ci95_fp(xs: Sequence[int]) -> Tuple[int, int, int]:
    n = len(xs)
    if n == 0:
        return (0, 0, 0)
    mu = mean_fp(xs)
    if n == 1:
        return (mu, mu, mu)
    var_sum = 0
    for x in xs:
        d = abs64(x - mu)
        var_sum += d * d
    s2 = var_sum // (n - 1)
    se = isqrt_u64(s2 // n)
    half = fp_mul(19600, se)
    return (mu, mu - half, mu + half)


def median_iqr_fp(xs: Sequence[int]) -> Tuple[int, int]:
    if not xs:
        return (0, 0)
    cp = sorted(xs)
    n = len(cp)
    med = cp[n // 2] if n % 2 == 1 else trunc_div(cp[n // 2 - 1] + cp[n // 2], 2)
    return (med, cp[(3 * n) // 4] - cp[n // 4])


def jain_equity_fp(xs: Sequence[int]) -> int:
    n = len(xs)
    if n == 0:
        return FP_SCALE
    s = sum(xs)
    sum_sq = sum(x * x for x in xs)
    if sum_sq == 0:
        return FP_SCALE
    num = (abs64(s) ** 2) * FP_SCALE
    den = n * sum_sq
    if num >= den * FP_SCALE:
        return FP_SCALE
    return num // den


def gini_coeff_fp(xs: Sequence[int]) -> int:
    n = len(xs)
    if n == 0:
        return 0
    s = sum(xs)
    if s <= 0:
        return 0
    diff_sum = 0
    for i in range(n):
        xi = xs[i]
        for j in range(n):
            diff_sum += abs64(xi - xs[j])
    return fp_mul_div(diff_sum, FP_SCALE, 2 * n * s)
