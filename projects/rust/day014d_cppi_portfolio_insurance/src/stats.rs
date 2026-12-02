//! Statistical helpers: Wilson CI, quantiles/VaR/ES, paired t-test with SE floor & hampa guard.

#[derive(Clone, Debug)]
pub struct SummaryMetrics {
    pub n: usize,
    pub mean_vt: f64,
    pub se_vt: f64,
    pub var_vt: f64,
    pub mean_ct: f64,
    pub se_ct: f64,
    pub p_gap: f64,
    pub se_gap: f64,
    pub wilson_lo: f64,
    pub wilson_hi: f64,
    pub mean_gap_severity: f64,
    pub mean_max_dd: f64,
    pub q05_vt: f64,
    pub q50_vt: f64,
    pub q95_vt: f64,
    pub var99_loss: f64,
    pub es99_loss: f64,
}

pub fn wilson_ci_95(k_success: usize, n: usize) -> (f64, f64) {
    if n == 0 {
        return (0.0, 1.0);
    }
    let nf = n as f64;
    let p = (k_success as f64) / nf;
    let z = 1.959963984540054;
    let z2 = z * z;
    let denom = 1.0 + z2 / nf;
    let center = (p + z2 / (2.0 * nf)) / denom;
    let half = (z / denom) * ((p * (1.0 - p) / nf) + z2 / (4.0 * nf * nf)).sqrt();
    ((center - half).max(0.0), (center + half).min(1.0))
}

#[derive(Clone, Debug)]
pub struct PairedTestResult {
    pub n: usize,
    pub mean_diff: f64,
    pub se_diff: f64,
    pub t_stat: f64,
    pub cohens_d: f64,
    pub status: &'static str, // "ok" | "hampa"
}

pub fn paired_t_test(diffs: &[f64]) -> PairedTestResult {
    let n = diffs.len();
    if n < 2 {
        return PairedTestResult {
            n,
            mean_diff: 0.0,
            se_diff: 0.0,
            t_stat: 0.0,
            cohens_d: 0.0,
            status: "hampa",
        };
    }
    let nf = n as f64;
    let sum: f64 = diffs.iter().sum();
    let mean = sum / nf;
    let ss: f64 = diffs.iter().map(|&x| (x - mean) * (x - mean)).sum();
    let sd = (ss / ((n - 1) as f64)).sqrt();
    let se = sd / nf.sqrt();
    if se < 1e-12 {
        return PairedTestResult {
            n,
            mean_diff: mean,
            se_diff: se,
            t_stat: 0.0,
            cohens_d: 0.0,
            status: "hampa",
        };
    }
    let t_stat = mean / se;
    let cohens_d = if sd > 1e-15 { mean / sd } else { 0.0 };
    let status = if t_stat.abs() > 1e3 || cohens_d.abs() > 50.0 {
        "hampa"
    } else {
        "ok"
    };
    PairedTestResult {
        n,
        mean_diff: mean,
        se_diff: se,
        t_stat,
        cohens_d,
        status,
    }
}

pub fn summarize_outcomes(
    v_ts: &[f64],
    c_unabs: &[f64],
    gapped: &[bool],
    severities: &[f64],
    max_dds: &[f64],
    v0: f64,
    compute_tail: bool,
) -> SummaryMetrics {
    let n = v_ts.len();
    let nf = n as f64;
    let sum_v: f64 = v_ts.iter().sum();
    let mean_vt = sum_v / nf;
    let var_vt = v_ts
        .iter()
        .map(|&v| (v - mean_vt) * (v - mean_vt))
        .sum::<f64>()
        / ((n - 1).max(1) as f64);
    let se_vt = (var_vt / nf).sqrt();

    let sum_c: f64 = c_unabs.iter().sum();
    let mean_ct = sum_c / nf;
    let var_c = c_unabs
        .iter()
        .map(|&c| (c - mean_ct) * (c - mean_ct))
        .sum::<f64>()
        / ((n - 1).max(1) as f64);
    let se_ct = (var_c / nf).sqrt();

    let n_gap = gapped.iter().filter(|&&g| g).count();
    let p_gap = (n_gap as f64) / nf;
    let se_gap = (p_gap * (1.0 - p_gap) / nf).sqrt();
    let (wilson_lo, wilson_hi) = wilson_ci_95(n_gap, n);

    let mean_gap_severity = if n_gap > 0 {
        severities.iter().sum::<f64>() / (n_gap as f64)
    } else {
        0.0
    };
    let mean_max_dd = max_dds.iter().sum::<f64>() / nf;

    let (q05_vt, q50_vt, q95_vt, var99_loss, es99_loss) = if compute_tail && n >= 100 {
        let mut sorted = v_ts.to_vec();
        sorted.sort_by(|a, b| a.total_cmp(b));
        let q05 = sorted[(0.05 * nf) as usize];
        let q50 = sorted[(0.50 * nf) as usize];
        let q95 = sorted[((0.95 * nf) as usize).min(n - 1)];
        let idx_01 = ((0.01 * nf) as usize).max(1);
        let var99 = v0 - sorted[idx_01];
        let tail_mean: f64 = sorted[..idx_01].iter().sum::<f64>() / (idx_01 as f64);
        let es99 = v0 - tail_mean;
        (q05, q50, q95, var99, es99)
    } else {
        (0.0, 0.0, 0.0, 0.0, 0.0)
    };

    SummaryMetrics {
        n,
        mean_vt,
        se_vt,
        var_vt,
        mean_ct,
        se_ct,
        p_gap,
        se_gap,
        wilson_lo,
        wilson_hi,
        mean_gap_severity,
        mean_max_dd,
        q05_vt,
        q50_vt,
        q95_vt,
        var99_loss,
        es99_loss,
    }
}
