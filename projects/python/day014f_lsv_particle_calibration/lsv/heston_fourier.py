"""Heston (1993) semi-analytical European option pricing via two independent formulations:
1. Gil-Pelaez with Albrecher et al. (2007) 'little trap' characteristic function
2. Lewis (2001) fundamental transform
"""

from __future__ import annotations

import cmath
import math
from scipy.integrate import quad


def heston_cf_little_trap(
    u: complex,
    t: float,
    v0: float,
    theta: float,
    kappa: float,
    xi: float,
    rho: float,
    r: float,
    q: float,
    s0: float,
) -> complex:
    """Characteristic function of ln(S_T) under Heston using 'little trap' branch."""
    if xi <= 1e-12:
        # Deterministic variance limit
        int_v = theta * t + (v0 - theta) * (1.0 - math.exp(-kappa * t)) / kappa
        drift = math.log(s0) + (r - q) * t - 0.5 * int_v
        return cmath.exp(1j * u * drift - 0.5 * u * u * int_v)

    iu = 1j * u
    a = kappa * theta
    b = kappa - rho * xi * iu
    d = cmath.sqrt(b * b + xi * xi * (iu + u * u))
    # Rationalized (b - d) avoids catastrophic cancellation when xi is small
    b_minus_d_over_xi2 = -(iu + u * u) / (b + d)
    b_minus_d = (xi * xi) * b_minus_d_over_xi2
    g = b_minus_d / (b + d)
    exp_dt = cmath.exp(-d * t)
    one_minus_g_exp = 1.0 - g * exp_dt
    one_minus_g = 1.0 - g

    def _clog1p(z: complex) -> complex:
        if abs(z) < 1e-3:
            return z * (1.0 - z * (0.5 - z / 3.0))
        return cmath.log(1.0 + z)

    c_term = (r - q) * iu * t + a * (
        b_minus_d_over_xi2 * t - 2.0 * _clog1p(-g * exp_dt) / (xi * xi) + 2.0 * _clog1p(-g) / (xi * xi)
    )
    d_term = b_minus_d_over_xi2 * ((1.0 - exp_dt) / one_minus_g_exp)
    return cmath.exp(c_term + d_term * v0 + iu * math.log(s0))


def heston_call_gil_pelaez(
    s0: float,
    k: float,
    t: float,
    r: float,
    q: float,
    v0: float,
    theta: float,
    kappa: float,
    xi: float,
    rho: float,
) -> float:
    """Heston European call via Gil-Pelaez inversion (P1, P2)."""
    ln_k = math.log(k)
    cf_minus_i = heston_cf_little_trap(-1j, t, v0, theta, kappa, xi, rho, r, q, s0)

    def integrand_p1(u: float) -> float:
        cf = heston_cf_little_trap(u - 1j, t, v0, theta, kappa, xi, rho, r, q, s0)
        val = cmath.exp(-1j * u * ln_k) * cf / (1j * u * cf_minus_i)
        return val.real

    def integrand_p2(u: float) -> float:
        cf = heston_cf_little_trap(u, t, v0, theta, kappa, xi, rho, r, q, s0)
        val = cmath.exp(-1j * u * ln_k) * cf / (1j * u)
        return val.real

    int1, _ = quad(integrand_p1, 0.0, 400.0, epsabs=1e-12, epsrel=1e-11, limit=500)
    int2, _ = quad(integrand_p2, 0.0, 400.0, epsabs=1e-12, epsrel=1e-11, limit=500)
    p1 = 0.5 + int1 / math.pi
    p2 = 0.5 + int2 / math.pi
    return s0 * math.exp(-q * t) * p1 - k * math.exp(-r * t) * p2


def heston_call_lewis(
    s0: float,
    k: float,
    t: float,
    r: float,
    q: float,
    v0: float,
    theta: float,
    kappa: float,
    xi: float,
    rho: float,
) -> float:
    """Heston European call via Lewis (2001) damped-contour integral."""
    x_fwd = math.log(s0 / k) + (r - q) * t

    def integrand(u: float) -> float:
        # Evaluate log-spot CF normalized by S0 at z = u - 0.5j
        z = u - 0.5j
        cf = heston_cf_little_trap(z, t, v0, theta, kappa, xi, rho, 0.0, 0.0, 1.0)
        val = cmath.exp(1j * u * x_fwd) * cf / (u * u + 0.25)
        return val.real

    integral, _ = quad(integrand, 0.0, 400.0, epsabs=1e-12, epsrel=1e-11, limit=500)
    return s0 * math.exp(-q * t) - math.sqrt(s0 * k) * math.exp(-0.5 * (r + q) * t) * integral / math.pi


def heston_put_from_call(
    call_price: float, s0: float, k: float, t: float, r: float, q: float
) -> float:
    return call_price - s0 * math.exp(-q * t) + k * math.exp(-r * t)
