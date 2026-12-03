/// Exact DP for SPRT under iid and two-state Markov chain
#[derive(Clone, Debug)]
pub struct SprtDpResult {
    pub p_reject: f64,
    pub p_accept: f64,
    pub residual_mass: f64,
    pub asn: f64,
    pub e_s_tau: f64,
    pub e_llr_reject: f64,
    pub e_exp_llr_reject: f64,
    pub e_overshoot_upper: f64,
    pub e_overshoot_lower: f64,
}

pub fn sprt_dp_iid(
    p: f64,
    p0: f64,
    p1: f64,
    a_bound: f64,
    b_bound: f64,
    n_max: usize,
) -> SprtDpResult {
    let l_win = (p1 / p0).ln();
    let l_loss = ((1.0 - p1) / (1.0 - p0)).ln();
    let q = 1.0 - p;

    let mut cur = vec![1.0_f64];
    let mut p_reject = 0.0;
    let mut p_accept = 0.0;
    let mut asn = 0.0;
    let mut asn_c = 0.0;
    let mut e_s_tau = 0.0;
    let mut e_llr_reject = 0.0;
    let mut e_exp_llr_reject = 0.0;
    let mut e_over_u = 0.0;
    let mut e_over_l = 0.0;

    for n in 0..n_max {
        let mut nxt = vec![0.0_f64; n + 2];
        let step = (n + 1) as f64;
        for k in 0..=n {
            let prob = cur[k];
            if prob == 0.0 {
                continue;
            }
            // Win (+1): k+1 wins out of n+1
            let llr_w = ((k + 1) as f64) * l_win + ((n - k) as f64) * l_loss;
            let pw = prob * p;
            if llr_w >= a_bound - 1e-14 {
                p_reject += pw;
                let y = step * pw - asn_c;
                let t = asn + y;
                asn_c = (t - asn) - y;
                asn = t;
                e_s_tau += (2.0 * ((k + 1) as f64) - step) * pw;
                e_llr_reject += llr_w * pw;
                e_exp_llr_reject += llr_w.exp() * pw;
                e_over_u += (llr_w - a_bound) * pw;
            } else if llr_w <= b_bound + 1e-14 {
                p_accept += pw;
                let y = step * pw - asn_c;
                let t = asn + y;
                asn_c = (t - asn) - y;
                asn = t;
                e_s_tau += (2.0 * ((k + 1) as f64) - step) * pw;
                e_over_l += (b_bound - llr_w) * pw;
            } else {
                nxt[k + 1] += pw;
            }

            // Loss (-1): k wins out of n+1
            let llr_l = (k as f64) * l_win + ((n - k + 1) as f64) * l_loss;
            let pl = prob * q;
            if llr_l >= a_bound - 1e-14 {
                p_reject += pl;
                let y = step * pl - asn_c;
                let t = asn + y;
                asn_c = (t - asn) - y;
                asn = t;
                e_s_tau += (2.0 * (k as f64) - step) * pl;
                e_llr_reject += llr_l * pl;
                e_exp_llr_reject += llr_l.exp() * pl;
                e_over_u += (llr_l - a_bound) * pl;
            } else if llr_l <= b_bound + 1e-14 {
                p_accept += pl;
                let y = step * pl - asn_c;
                let t = asn + y;
                asn_c = (t - asn) - y;
                asn = t;
                e_s_tau += (2.0 * (k as f64) - step) * pl;
                e_over_l += (b_bound - llr_l) * pl;
            } else {
                nxt[k] += pl;
            }
        }
        cur = nxt;
        let rem: f64 = cur.iter().sum();
        if rem < 1e-17 {
            return SprtDpResult {
                p_reject,
                p_accept,
                residual_mass: rem,
                asn,
                e_s_tau,
                e_llr_reject,
                e_exp_llr_reject,
                e_overshoot_upper: if p_reject > 0.0 {
                    e_over_u / p_reject
                } else {
                    0.0
                },
                e_overshoot_lower: if p_accept > 0.0 {
                    e_over_l / p_accept
                } else {
                    0.0
                },
            };
        }
    }

    let rem: f64 = cur.iter().sum();
    SprtDpResult {
        p_reject,
        p_accept,
        residual_mass: rem,
        asn,
        e_s_tau,
        e_llr_reject,
        e_exp_llr_reject,
        e_overshoot_upper: if p_reject > 0.0 {
            e_over_u / p_reject
        } else {
            0.0
        },
        e_overshoot_lower: if p_accept > 0.0 {
            e_over_l / p_accept
        } else {
            0.0
        },
    }
}

/// Exact DP for SPRT under two-state Markov chain with stationary win prob p and lag-1 autocorr phi
pub fn sprt_dp_markov(
    p: f64,
    phi: f64,
    p0: f64,
    p1: f64,
    a_bound: f64,
    b_bound: f64,
    n_max: usize,
) -> SprtDpResult {
    let l_win = (p1 / p0).ln();
    let l_loss = ((1.0 - p1) / (1.0 - p0)).ln();

    let p_ww = p + phi * (1.0 - p);
    let p_wl = 1.0 - p_ww;
    let p_lw = (1.0 - phi) * p;
    let p_ll = 1.0 - p_lw;

    let mut cur_w = vec![0.0_f64; 2]; // k = 0, 1 after n = 1
    let mut cur_l = vec![0.0_f64; 2];

    let mut p_reject = 0.0;
    let mut p_accept = 0.0;
    let mut asn = 0.0;
    let mut e_s_tau = 0.0;
    let mut e_llr_reject = 0.0;
    let mut e_exp_llr_reject = 0.0;

    // Step n = 1 from stationary distribution
    if l_win >= a_bound - 1e-14 {
        p_reject += p;
        asn += p;
        e_s_tau += p;
        e_llr_reject += l_win * p;
        e_exp_llr_reject += l_win.exp() * p;
    } else if l_win <= b_bound + 1e-14 {
        p_accept += p;
        asn += p;
        e_s_tau += p;
    } else {
        cur_w[1] = p;
    }

    let q = 1.0 - p;
    if l_loss >= a_bound - 1e-14 {
        p_reject += q;
        asn += q;
        e_s_tau -= q;
        e_llr_reject += l_loss * q;
        e_exp_llr_reject += l_loss.exp() * q;
    } else if l_loss <= b_bound + 1e-14 {
        p_accept += q;
        asn += q;
        e_s_tau -= q;
    } else {
        cur_l[0] = q;
    }

    for n in 1..n_max {
        let mut nxt_w = vec![0.0_f64; n + 2];
        let mut nxt_l = vec![0.0_f64; n + 2];
        let step = (n + 1) as f64;

        for k in 0..=n {
            let pw_prev = cur_w[k];
            let pl_prev = cur_l[k];
            if pw_prev == 0.0 && pl_prev == 0.0 {
                continue;
            }

            // Transition to +1 (k+1 wins)
            let p_to_w = pw_prev * p_ww + pl_prev * p_lw;
            if p_to_w > 0.0 {
                let llr_w = ((k + 1) as f64) * l_win + ((n - k) as f64) * l_loss;
                if llr_w >= a_bound - 1e-14 {
                    p_reject += p_to_w;
                    asn += step * p_to_w;
                    e_s_tau += (2.0 * ((k + 1) as f64) - step) * p_to_w;
                    e_llr_reject += llr_w * p_to_w;
                    e_exp_llr_reject += llr_w.exp() * p_to_w;
                } else if llr_w <= b_bound + 1e-14 {
                    p_accept += p_to_w;
                    asn += step * p_to_w;
                    e_s_tau += (2.0 * ((k + 1) as f64) - step) * p_to_w;
                } else {
                    nxt_w[k + 1] += p_to_w;
                }
            }

            // Transition to -1 (k wins)
            let p_to_l = pw_prev * p_wl + pl_prev * p_ll;
            if p_to_l > 0.0 {
                let llr_l = (k as f64) * l_win + ((n - k + 1) as f64) * l_loss;
                if llr_l >= a_bound - 1e-14 {
                    p_reject += p_to_l;
                    asn += step * p_to_l;
                    e_s_tau += (2.0 * (k as f64) - step) * p_to_l;
                    e_llr_reject += llr_l * p_to_l;
                    e_exp_llr_reject += llr_l.exp() * p_to_l;
                } else if llr_l <= b_bound + 1e-14 {
                    p_accept += p_to_l;
                    asn += step * p_to_l;
                    e_s_tau += (2.0 * (k as f64) - step) * p_to_l;
                } else {
                    nxt_l[k] += p_to_l;
                }
            }
        }
        cur_w = nxt_w;
        cur_l = nxt_l;
        let rem: f64 = cur_w.iter().sum::<f64>() + cur_l.iter().sum::<f64>();
        if rem < 1e-17 {
            return SprtDpResult {
                p_reject,
                p_accept,
                residual_mass: rem,
                asn,
                e_s_tau,
                e_llr_reject,
                e_exp_llr_reject,
                e_overshoot_upper: 0.0,
                e_overshoot_lower: 0.0,
            };
        }
    }

    let rem: f64 = cur_w.iter().sum::<f64>() + cur_l.iter().sum::<f64>();
    SprtDpResult {
        p_reject,
        p_accept,
        residual_mass: rem,
        asn,
        e_s_tau,
        e_llr_reject,
        e_exp_llr_reject,
        e_overshoot_upper: 0.0,
        e_overshoot_lower: 0.0,
    }
}
