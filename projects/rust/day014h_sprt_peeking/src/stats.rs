/// Summary statistics and hypothesis test helpers
#[derive(Clone, Debug)]
pub struct SampleStats {
    pub mean: f64,
    pub sd: f64,
    pub se: f64,
    pub t_vs_ref: f64,
    pub d_vs_ref: f64,
    pub status: &'static str,
}

pub fn summarize_bernoulli(hits: usize, n: usize, ref_val: f64, se_floor: f64) -> SampleStats {
    let nf = n as f64;
    let p = (hits as f64) / nf;
    let var = if n > 1 {
        (p * (1.0 - p)) * nf / (nf - 1.0)
    } else {
        0.0
    };
    let sd = var.sqrt();
    let se = sd / nf.sqrt();
    if se < se_floor {
        return SampleStats {
            mean: p,
            sd,
            se,
            t_vs_ref: 0.0,
            d_vs_ref: 0.0,
            status: "hampa",
        };
    }
    let t_val = (p - ref_val) / se;
    let d_val = (p - ref_val) / sd;
    let hampa = t_val.abs() > 1000.0 || d_val.abs() > 50.0;
    SampleStats {
        mean: p,
        sd,
        se,
        t_vs_ref: t_val,
        d_vs_ref: d_val,
        status: if hampa { "hampa" } else { "ok" },
    }
}
