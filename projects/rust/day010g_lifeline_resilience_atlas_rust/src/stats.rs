//! Summary statistics, confidence intervals, and district equity indices.

pub fn mean(xs: &[f64]) -> f64 {
    if xs.is_empty() {
        return 0.0;
    }
    xs.iter().sum::<f64>() / (xs.len() as f64)
}

pub fn sd(xs: &[f64]) -> f64 {
    if xs.len() < 2 {
        return 0.0;
    }
    let m = mean(xs);
    let ss: f64 = xs.iter().map(|x| (x - m) * (x - m)).sum();
    (ss / ((xs.len() - 1) as f64)).sqrt()
}

pub fn se(xs: &[f64]) -> f64 {
    if xs.is_empty() {
        return 0.0;
    }
    sd(xs) / (xs.len() as f64).sqrt()
}

pub fn ci95(xs: &[f64]) -> (f64, f64, f64) {
    let m = mean(xs);
    let s = se(xs);
    (m, m - 1.96 * s, m + 1.96 * s)
}

pub fn quantile(sorted: &[f64], q: f64) -> f64 {
    if sorted.is_empty() {
        return 0.0;
    }
    if q <= 0.0 {
        return sorted[0];
    }
    if q >= 1.0 {
        return sorted[sorted.len() - 1];
    }
    let pos = q * ((sorted.len() - 1) as f64);
    let lo = pos.floor() as usize;
    let hi = pos.ceil() as usize;
    if lo == hi {
        return sorted[lo];
    }
    let frac = pos - (lo as f64);
    sorted[lo] * (1.0 - frac) + sorted[hi] * frac
}

pub fn median_iqr(xs: &[f64]) -> (f64, f64) {
    if xs.is_empty() {
        return (0.0, 0.0);
    }
    let mut cp = xs.to_vec();
    cp.sort_by(|a, b| a.partial_cmp(b).unwrap());
    let med = quantile(&cp, 0.5);
    let iqr = quantile(&cp, 0.75) - quantile(&cp, 0.25);
    (med, iqr)
}

/// Jain's equity index in [1/n, 1.0].
pub fn jain_equity(xs: &[f64]) -> f64 {
    if xs.is_empty() {
        return 1.0;
    }
    let s: f64 = xs.iter().sum();
    let s2: f64 = xs.iter().map(|x| x * x).sum();
    if s2 <= 0.0 {
        return 1.0;
    }
    (s * s) / ((xs.len() as f64) * s2)
}

/// Gini inequality coefficient in [0, 1).
pub fn gini_coeff(xs: &[f64]) -> f64 {
    let n = xs.len();
    if n == 0 {
        return 0.0;
    }
    let mut cp = xs.to_vec();
    cp.sort_by(|a, b| a.partial_cmp(b).unwrap());
    let sum: f64 = cp.iter().sum();
    if sum <= 0.0 {
        return 0.0;
    }
    let mut weighted = 0.0;
    for (i, &v) in cp.iter().enumerate() {
        let coef = (2 * (i + 1)) as f64 - (n as f64) - 1.0;
        weighted += coef * v;
    }
    weighted / ((n as f64) * sum)
}
