/// Exact DP for repeated peeking (naive z=1.96, Pocock, O'Brien-Fleming)
pub fn peeking_dp(n_total: usize, k_peeks: usize, p: f64, thresholds: &[f64]) -> f64 {
    assert_eq!(thresholds.len(), k_peeks);
    let mut peek_map = vec![None; n_total + 1];
    for j in 1..=k_peeks {
        let nj = (j * n_total) / k_peeks;
        peek_map[nj] = Some(thresholds[j - 1]);
    }

    let q = 1.0 - p;
    let mut cur = vec![1.0_f64];
    let mut p_reject = 0.0;

    for n in 0..n_total {
        let mut nxt = vec![0.0_f64; n + 2];
        let step = n + 1;
        let sqrt_n = (step as f64).sqrt();
        for k in 0..=n {
            let prob = cur[k];
            if prob == 0.0 {
                continue;
            }
            nxt[k + 1] += prob * p;
            nxt[k] += prob * q;
        }
        if let Some(c_thr) = peek_map[step] {
            for k in 0..=step {
                let s_val = (2 * (k as i64) - (step as i64)) as f64;
                let z = (s_val / sqrt_n).abs();
                if z >= c_thr - 1e-12 {
                    p_reject += nxt[k];
                    nxt[k] = 0.0;
                }
            }
        }
        cur = nxt;
    }
    p_reject
}

pub fn calibrate_pocock(n_total: usize, k_peeks: usize, alpha: f64, p0: f64) -> (f64, f64) {
    let mut lo = 1.5_f64;
    let mut hi = 4.5_f64;
    for _ in 0..70 {
        let mid = 0.5 * (lo + hi);
        let thrs = vec![mid; k_peeks];
        let err = peeking_dp(n_total, k_peeks, p0, &thrs);
        if err > alpha {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    let thrs = vec![hi; k_peeks];
    (hi, peeking_dp(n_total, k_peeks, p0, &thrs))
}

pub fn calibrate_obrien_fleming(n_total: usize, k_peeks: usize, alpha: f64, p0: f64) -> (f64, f64) {
    let mut lo = 1.5_f64;
    let mut hi = 4.5_f64;
    let kf = k_peeks as f64;
    for _ in 0..70 {
        let mid = 0.5 * (lo + hi);
        let thrs: Vec<f64> = (1..=k_peeks)
            .map(|j| mid * (kf / (j as f64)).sqrt())
            .collect();
        let err = peeking_dp(n_total, k_peeks, p0, &thrs);
        if err > alpha {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    let thrs: Vec<f64> = (1..=k_peeks)
        .map(|j| hi * (kf / (j as f64)).sqrt())
        .collect();
    (hi, peeking_dp(n_total, k_peeks, p0, &thrs))
}
