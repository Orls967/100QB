/// Exact 2^n brute-force enumeration for peeking & alpha-spending verification (n <= 20)
pub fn peeking_brute(n_total: usize, k_peeks: usize, p: f64, thresholds: &[f64]) -> f64 {
    assert!(n_total <= 20);
    assert_eq!(thresholds.len(), k_peeks);
    let mut peek_map = vec![None; n_total + 1];
    for j in 1..=k_peeks {
        let nj = (j * n_total) / k_peeks;
        peek_map[nj] = Some(thresholds[j - 1]);
    }

    let q = 1.0 - p;
    let total_paths = 1usize << n_total;
    let mut p_reject = 0.0;

    for mask in 0..total_paths {
        let mut s = 0i64;
        let mut wins = 0usize;
        let mut rejected = false;
        for step in 1..=n_total {
            let bit = (mask >> (step - 1)) & 1;
            if bit == 1 {
                s += 1;
                wins += 1;
            } else {
                s -= 1;
            }
            if let Some(c_thr) = peek_map[step] {
                let z = (s as f64).abs() / (step as f64).sqrt();
                if z >= c_thr - 1e-12 {
                    rejected = true;
                    break;
                }
            }
        }
        if rejected {
            p_reject += p.powi(wins as i32) * q.powi((n_total - wins) as i32);
        }
    }
    p_reject
}
