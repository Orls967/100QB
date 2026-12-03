/// Closed-form Gambler's Ruin, Wald approximations, and inverse normal CDF
#[derive(Clone, Copy, Debug)]
pub struct ExactResult {
    pub p_reject: f64,
    pub asn: f64,
}

pub fn norm_ppf(p: f64) -> f64 {
    let a = [
        -3.969683028665376e+01,
        2.209460984245205e+02,
        -2.759285104469687e+02,
        1.383577518672690e+02,
        -3.066479806614716e+01,
        2.506628277459239e+00,
    ];
    let b = [
        -5.447609879822406e+01,
        1.615858368580409e+02,
        -1.556989798598866e+02,
        6.680131188771972e+01,
        -1.328068155288572e+01,
    ];
    let c = [
        -7.784894002430293e-03,
        -3.223964580411365e-01,
        -2.400758277161838e+00,
        -2.549732539343734e+00,
        4.374664141464968e+00,
        2.938163982698783e+00,
    ];
    let d = [
        7.784695709041462e-03,
        3.224671290700398e-01,
        2.445134137142996e+00,
        3.754408661907416e+00,
    ];
    let plow = 0.02425;
    let phigh = 1.0 - plow;
    if p < plow {
        let q = (-2.0 * p.ln()).sqrt();
        (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5])
            / ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0)
    } else if p <= phigh {
        let q = p - 0.5;
        let r = q * q;
        (((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q
            / (((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1.0)
    } else {
        let q = (-2.0 * (1.0 - p).ln()).sqrt();
        -(((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5])
            / ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0)
    }
}

/// Exact Gambler's Ruin for symmetric LLR steps +-delta (p1 = 1 - p0).
/// Integer barriers a_steps = ceil(a / delta), b_steps = ceil(-b / delta) (with <= / >= stopping).
pub fn gamblers_ruin(p: f64, p0: f64, a_bound: f64, b_bound: f64) -> ExactResult {
    let p1 = 1.0 - p0;
    let delta = (p1 / p0).ln();
    let a_steps = (a_bound / delta).ceil() as usize;
    let b_steps = (-b_bound / delta).ceil() as usize;
    let total = (a_steps + b_steps) as f64;
    if (p - 0.5).abs() < 1e-14 {
        let pr = (b_steps as f64) / total;
        let asn = (a_steps * b_steps) as f64;
        ExactResult { p_reject: pr, asn }
    } else {
        let r = (1.0 - p) / p;
        let rb = r.powi(b_steps as i32);
        let rab = r.powi((a_steps + b_steps) as i32);
        let pr = (1.0 - rb) / (1.0 - rab);
        let asn = (total * pr - (b_steps as f64)) / (2.0 * p - 1.0);
        ExactResult { p_reject: pr, asn }
    }
}

/// Wald's no-overshoot approximations for OC and ASN
pub fn wald_approx(p: f64, p0: f64, p1: f64, a_bound: f64, b_bound: f64) -> ExactResult {
    let l1 = (p1 / p0).ln();
    let l0 = ((1.0 - p1) / (1.0 - p0)).ln();
    let mu_l = p * l1 + (1.0 - p) * l0;

    // Solve E[e^(h * L)] = 1 -> p * (p1/p0)^h + (1-p) * ((1-p1)/(1-p0))^h = 1
    let p_reject = if (p - p0).abs() < 1e-12 {
        (1.0 - b_bound.exp()) / (a_bound.exp() - b_bound.exp())
    } else if (p - p1).abs() < 1e-12 {
        (1.0 - (-b_bound).exp()) / ((-a_bound).exp() - (-b_bound).exp())
    } else {
        // Bisection for h != 0
        let f = |h: f64| -> f64 { p * (h * l1).exp() + (1.0 - p) * (h * l0).exp() - 1.0 };
        let (mut lo, mut hi) = if mu_l < 0.0 {
            (1e-6, 10.0)
        } else {
            (-10.0, -1e-6)
        };
        while f(lo) * f(hi) > 0.0 {
            if mu_l < 0.0 {
                hi *= 2.0;
            } else {
                lo *= 2.0;
            }
        }
        for _ in 0..80 {
            let mid = 0.5 * (lo + hi);
            if f(mid) * f(lo) <= 0.0 {
                hi = mid;
            } else {
                lo = mid;
            }
        }
        let h = 0.5 * (lo + hi);
        (1.0 - (h * b_bound).exp()) / ((h * a_bound).exp() - (h * b_bound).exp())
    };

    let asn = (p_reject * a_bound + (1.0 - p_reject) * b_bound) / mu_l;
    ExactResult { p_reject, asn }
}

/// Exact fixed-sample binomial test sample size for H0: p0 vs H1: p1 (two-sided/one-sided normal/exact)
pub fn fixed_sample_size(p0: f64, p1: f64, alpha: f64, beta: f64) -> usize {
    let za = norm_ppf(1.0 - alpha);
    let zb = norm_ppf(1.0 - beta);
    let num = za * (p0 * (1.0 - p0)).sqrt() + zb * (p1 * (1.0 - p1)).sqrt();
    let den = p1 - p0;
    (num / den).powi(2).ceil() as usize
}
