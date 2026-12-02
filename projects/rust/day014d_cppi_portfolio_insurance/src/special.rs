//! Special mathematical functions implemented from scratch:
//! - Standard normal PDF, CDF (`erfc` Cody rational approximation), inverse CDF (Acklam + Halley)
//! - 128-point Gauss-Hermite quadrature nodes & weights for independent numerical verification
//! - 1D bisection root finder

use std::f64::consts::{FRAC_1_SQRT_2, PI};

#[inline]
pub fn norm_pdf(x: f64) -> f64 {
    const INV_SQRT_2PI: f64 = 0.39894228040143267793994605993438;
    INV_SQRT_2PI * (-0.5 * x * x).exp()
}

/// High-precision complementary error function `erfc(x)` using Cody's rational Chebyshev approximation.
#[allow(clippy::excessive_precision)]
pub fn erfc_cody(x: f64) -> f64 {
    let y = x.abs();
    if y <= 0.46875 {
        let z = y * y;
        let num = (((1.85777706184603153e-01 * z + 3.16112374387056560e00) * z
            + 1.13864154151050156e02)
            * z
            + 3.77485237685302021e02)
            * z
            + 3.20937758913846947e03;
        let den = (((z + 2.36012909523441209e01) * z + 2.44024637934444173e02) * z
            + 1.28261652607737228e03)
            * z
            + 2.84423683343917062e03;
        let erf_val = x * (num / den);
        1.0 - erf_val
    } else if y <= 4.0 {
        let num = (((((((2.15311535474403846e-08 * y + 5.64188496988670089e-01) * y
            + 8.88314979438837594e00)
            * y
            + 6.61191906371416295e01)
            * y
            + 2.98635138197400131e02)
            * y
            + 8.81952221241769090e02)
            * y
            + 1.71204761263407058e03)
            * y
            + 2.05107837782607147e03)
            * y
            + 1.23033935479799725e03;
        let den = (((((((y + 1.57449261107098347e01) * y + 1.17693950891312499e02) * y
            + 5.37181101862009858e02)
            * y
            + 1.62138957456669019e03)
            * y
            + 3.29079923573345963e03)
            * y
            + 4.36261909014324716e03)
            * y
            + 3.43936767414372164e03)
            * y
            + 1.23033935480374942e03;
        let res = (num / den) * (-y * y).exp();
        if x < 0.0 {
            2.0 - res
        } else {
            res
        }
    } else {
        let z = 1.0 / (y * y);
        let num = ((((1.63153871373020978e-02 * z + 3.05326634961232344e-01) * z
            + 3.60344899949804439e-01)
            * z
            + 1.25781726111229246e-01)
            * z
            + 1.60837851487422766e-02)
            * z
            + 6.58749161529837803e-04;
        let den = ((((z + 2.56852019228982231e00) * z + 1.87295284992346047e00) * z
            + 5.27905102951428412e-01)
            * z
            + 6.05183413124413191e-02)
            * z
            + 2.33520497626869185e-03;
        let res = (0.56418958354775628695 - z * num / den) / y * (-y * y).exp();
        if x < 0.0 {
            2.0 - res
        } else {
            res
        }
    }
}

#[inline]
pub fn norm_cdf(x: f64) -> f64 {
    0.5 * erfc_cody(-x * FRAC_1_SQRT_2)
}

/// Acklam's inverse normal CDF + 2 Halley refinement steps for ~1e-15 accuracy.
#[allow(clippy::excessive_precision)]
pub fn norm_inv(p: f64) -> f64 {
    if p <= 0.0 {
        return f64::NEG_INFINITY;
    }
    if p >= 1.0 {
        return f64::INFINITY;
    }
    const A: [f64; 6] = [
        -3.969683028665376e+01,
        2.209460984245205e+02,
        -2.759285104469687e+02,
        1.383577518672690e+02,
        -3.066479806614716e+01,
        2.506628277459239e+00,
    ];
    const B: [f64; 5] = [
        -5.447609879822406e+01,
        1.615858368580409e+02,
        -1.556989798598866e+02,
        6.680131188771972e+01,
        -1.328068155288572e+01,
    ];
    const C: [f64; 6] = [
        -7.784894002430293e-03,
        -3.223964580411365e-01,
        -2.400758277161838e+00,
        -2.549732539343734e+00,
        4.374664141464968e+00,
        2.938163982698783e+00,
    ];
    const D: [f64; 4] = [
        7.784695709041462e-03,
        3.224671290700398e-01,
        2.445134137142996e+00,
        3.754408661907416e+00,
    ];
    const P_LOW: f64 = 0.02425;
    const P_HIGH: f64 = 1.0 - P_LOW;

    let mut x = if p < P_LOW {
        let q = (-2.0 * p.ln()).sqrt();
        (((((C[0] * q + C[1]) * q + C[2]) * q + C[3]) * q + C[4]) * q + C[5])
            / ((((D[0] * q + D[1]) * q + D[2]) * q + D[3]) * q + 1.0)
    } else if p <= P_HIGH {
        let q = p - 0.5;
        let r = q * q;
        (((((A[0] * r + A[1]) * r + A[2]) * r + A[3]) * r + A[4]) * r + A[5]) * q
            / (((((B[0] * r + B[1]) * r + B[2]) * r + B[3]) * r + B[4]) * r + 1.0)
    } else {
        let q = (-2.0 * (1.0 - p).ln()).sqrt();
        -(((((C[0] * q + C[1]) * q + C[2]) * q + C[3]) * q + C[4]) * q + C[5])
            / ((((D[0] * q + D[1]) * q + D[2]) * q + D[3]) * q + 1.0)
    };

    // Two Halley refinement steps
    for _ in 0..2 {
        let err = norm_cdf(x) - p;
        let u = err / norm_pdf(x);
        x -= u / (1.0 + 0.5 * x * u);
    }
    x
}

/// Bisection root finder on [lo, hi] where f(lo) * f(hi) <= 0.
pub fn bisect_root<F>(mut f: F, mut lo: f64, mut hi: f64, tol: f64, max_iter: usize) -> f64
where
    F: FnMut(f64) -> f64,
{
    let mut f_lo = f(lo);
    let f_hi = f(hi);
    if f_lo.abs() <= tol {
        return lo;
    }
    if f_hi.abs() <= tol {
        return hi;
    }
    for _ in 0..max_iter {
        let mid = 0.5 * (lo + hi);
        let f_mid = f(mid);
        if f_mid.abs() <= tol || (hi - lo) <= tol {
            return mid;
        }
        if (f_lo < 0.0 && f_mid < 0.0) || (f_lo > 0.0 && f_mid > 0.0) {
            lo = mid;
            f_lo = f_mid;
        } else {
            hi = mid;
        }
    }
    0.5 * (lo + hi)
}

/// 128-point Gauss-Legendre quadrature on [a, b], used over [-12, 12] with `norm_pdf(z)`
/// for independent ~1e-15 verification of continuous expectations & tail probabilities.
pub fn gauss_legendre_expectation<F>(a: f64, b: f64, n: usize, mut integrand: F) -> f64
where
    F: FnMut(f64) -> f64,
{
    let m = n.div_ceil(2);
    let xm = 0.5 * (b + a);
    let xl = 0.5 * (b - a);
    let mut sum = 0.0;
    for i in 1..=m {
        let mut z = (PI * (i as f64 - 0.25) / (n as f64 + 0.5)).cos();
        let mut pp = 0.0;
        for _ in 0..32 {
            let mut p1 = 1.0;
            let mut p2 = 0.0;
            for j in 1..=n {
                let p3 = p2;
                p2 = p1;
                p1 = ((2 * j - 1) as f64 * z * p2 - (j - 1) as f64 * p3) / (j as f64);
            }
            pp = (n as f64) * (z * p1 - p2) / (z * z - 1.0);
            let z1 = z;
            z = z1 - p1 / pp;
            if (z - z1).abs() < 1e-15 {
                break;
            }
        }
        let w = 2.0 / ((1.0 - z * z) * pp * pp);
        let x1 = xm - xl * z;
        let x2 = xm + xl * z;
        if (x1 - x2).abs() < 1e-15 {
            sum += w * integrand(x1);
        } else {
            sum += w * (integrand(x1) + integrand(x2));
        }
    }
    xl * sum
}
