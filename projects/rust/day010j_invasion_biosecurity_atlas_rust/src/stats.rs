//! Fixed-point arithmetic (FP_SCALE = 10_000), integer sqrt, formatting, and statistics.

pub const FP_SCALE: i64 = 10_000;

#[inline]
pub fn abs64(x: i64) -> i64 {
    if x < 0 {
        -x
    } else {
        x
    }
}

#[inline]
pub fn clamp64(x: i64, lo: i64, hi: i64) -> i64 {
    if x < lo {
        lo
    } else if x > hi {
        hi
    } else {
        x
    }
}

#[inline]
pub fn min64(a: i64, b: i64) -> i64 {
    if a < b {
        a
    } else {
        b
    }
}

#[inline]
pub fn max64(a: i64, b: i64) -> i64 {
    if a > b {
        a
    } else {
        b
    }
}

#[inline]
pub fn fp_mul_div(a: i64, b: i64, denom: i64) -> i64 {
    if denom == 0 || a == 0 || b == 0 {
        return 0;
    }
    if a > -1_000_000_000 && a < 1_000_000_000 && b > -1_000_000_000 && b < 1_000_000_000 {
        return (a * b) / denom;
    }
    let prod = (a as i128) * (b as i128);
    (prod / (denom as i128)) as i64
}

#[inline]
pub fn fp_mul(a: i64, b: i64) -> i64 {
    fp_mul_div(a, b, FP_SCALE)
}

#[inline]
pub fn fp_div(a: i64, b: i64) -> i64 {
    if b == 0 {
        return 0;
    }
    fp_mul_div(a, FP_SCALE, b)
}

pub fn isqrt_u64(n: u64) -> u64 {
    if n == 0 {
        return 0;
    }
    let bits = 64 - n.leading_zeros();
    let mut x = 1u64 << ((bits + 1) / 2);
    loop {
        let y = (x + n / x) >> 1;
        if y >= x {
            return x;
        }
        x = y;
    }
}

pub fn fmt_fp4(v: i64) -> String {
    let neg = v < 0;
    let uv = abs64(v) as u64;
    let whole = uv / (FP_SCALE as u64);
    let frac = uv % (FP_SCALE as u64);
    if neg {
        format!("-{whole}.{frac:04}")
    } else {
        format!("{whole}.{frac:04}")
    }
}

pub fn fmt_fp2(v: i64) -> String {
    let uv = abs64(v) as u64;
    let rounded = (uv + 50) / 100;
    let whole = rounded / 100;
    let frac = rounded % 100;
    if v < 0 && rounded > 0 {
        format!("-{whole}.{frac:02}")
    } else {
        format!("{whole}.{frac:02}")
    }
}

pub fn mean_fp(xs: &[i64]) -> i64 {
    if xs.is_empty() {
        return 0;
    }
    let sum: i64 = xs.iter().sum();
    sum / (xs.len() as i64)
}

pub fn ci95_fp(xs: &[i64]) -> (i64, i64, i64) {
    let n = xs.len();
    if n == 0 {
        return (0, 0, 0);
    }
    let mu = mean_fp(xs);
    if n == 1 {
        return (mu, mu, mu);
    }
    let mut var_sum: u128 = 0;
    for &x in xs {
        let d = abs64(x - mu) as u128;
        var_sum += d * d;
    }
    let s2 = (var_sum / ((n - 1) as u128)) as u64;
    let se = isqrt_u64(s2 / (n as u64)) as i64;
    let half = fp_mul(19600, se);
    (mu, mu - half, mu + half)
}

pub fn median_iqr_fp(xs: &[i64]) -> (i64, i64) {
    if xs.is_empty() {
        return (0, 0);
    }
    let mut cp = xs.to_vec();
    cp.sort_unstable();
    let n = cp.len();
    let med = if n % 2 == 1 {
        cp[n / 2]
    } else {
        (cp[n / 2 - 1] + cp[n / 2]) / 2
    };
    (med, cp[(3 * n) / 4] - cp[n / 4])
}

pub fn jain_equity_fp(xs: &[i64]) -> i64 {
    let n = xs.len();
    if n == 0 {
        return FP_SCALE;
    }
    let sum: i64 = xs.iter().sum();
    let mut sum_sq: u128 = 0;
    for &x in xs {
        let ux = abs64(x) as u128;
        sum_sq += ux * ux;
    }
    if sum_sq == 0 {
        return FP_SCALE;
    }
    let us = abs64(sum) as u128;
    let num = us * us * (FP_SCALE as u128);
    let den = (n as u128) * sum_sq;
    if num >= den * (FP_SCALE as u128) {
        FP_SCALE
    } else {
        (num / den) as i64
    }
}

pub fn gini_coeff_fp(xs: &[i64]) -> i64 {
    let n = xs.len();
    if n == 0 {
        return 0;
    }
    let sum: i64 = xs.iter().sum();
    if sum <= 0 {
        return 0;
    }
    let mut diff_sum: i64 = 0;
    for i in 0..n {
        for j in 0..n {
            diff_sum += abs64(xs[i] - xs[j]);
        }
    }
    fp_mul_div(diff_sum, FP_SCALE, 2 * (n as i64) * sum)
}
