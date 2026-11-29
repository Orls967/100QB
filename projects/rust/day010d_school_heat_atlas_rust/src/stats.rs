pub const FNV_OFFSET: u64 = 0xcbf2_9ce4_8422_2325;
pub const FNV_PRIME: u64 = 0x0000_0100_0000_01b3;

#[inline]
pub fn fnv1a_bytes(bytes: &[u8], seed: u64) -> u64 {
    let mut h = seed;
    for &b in bytes {
        h ^= b as u64;
        h = h.wrapping_mul(FNV_PRIME);
    }
    h
}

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
    let var = xs.iter().map(|&x| (x - m) * (x - m)).sum::<f64>() / ((xs.len() - 1) as f64);
    var.sqrt()
}

pub fn se_iid(xs: &[f64]) -> f64 {
    if xs.len() < 2 {
        return 0.0;
    }
    sd(xs) / (xs.len() as f64).sqrt()
}

pub fn ci95(xs: &[f64]) -> (f64, f64, f64) {
    let m = mean(xs);
    let hw = 1.96 * se_iid(xs);
    (m, m - hw, m + hw)
}

pub fn quantile(sorted: &[f64], p: f64) -> f64 {
    if sorted.is_empty() {
        return 0.0;
    }
    let idx = p.clamp(0.0, 1.0) * ((sorted.len() - 1) as f64);
    let lo = idx.floor() as usize;
    let hi = idx.ceil() as usize;
    if lo == hi {
        sorted[lo]
    } else {
        sorted[lo] * (1.0 - (idx - lo as f64)) + sorted[hi] * (idx - lo as f64)
    }
}

pub fn median_iqr(xs: &[f64]) -> (f64, f64) {
    if xs.is_empty() {
        return (0.0, 0.0);
    }
    let mut s = xs.to_vec();
    s.sort_by(|a, b| a.total_cmp(b));
    let med = quantile(&s, 0.5);
    let iqr = quantile(&s, 0.75) - quantile(&s, 0.25);
    (med, iqr)
}

pub fn jain_equity(xs: &[f64]) -> f64 {
    if xs.is_empty() {
        return 1.0;
    }
    let sum: f64 = xs.iter().sum();
    let sum2: f64 = xs.iter().map(|&x| x * x).sum();
    if sum2 <= 1e-18 {
        return 1.0;
    }
    (sum * sum) / ((xs.len() as f64) * sum2)
}

pub fn gini_coeff(xs: &[f64]) -> f64 {
    let n = xs.len();
    if n == 0 {
        return 0.0;
    }
    let sum: f64 = xs.iter().sum();
    if sum <= 1e-18 {
        return 0.0;
    }
    let mut s = xs.to_vec();
    s.sort_by(|a, b| a.total_cmp(b));
    let mut acc = 0.0;
    for (i, &v) in s.iter().enumerate() {
        acc += (2.0 * ((i + 1) as f64) - (n as f64) - 1.0) * v;
    }
    acc / ((n as f64) * sum)
}

pub fn escape_xml(s: &str) -> String {
    let mut out = String::with_capacity(s.len());
    for c in s.chars() {
        match c {
            '&' => out.push_str("&amp;"),
            '<' => out.push_str("&lt;"),
            '>' => out.push_str("&gt;"),
            '"' => out.push_str("&quot;"),
            '\'' => out.push_str("&apos;"),
            _ => out.push(c),
        }
    }
    out
}

pub fn escape_json(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 4);
    for c in s.chars() {
        match c {
            '"' => out.push_str("\\\""),
            '\\' => out.push_str("\\\\"),
            '\n' => out.push_str("\\n"),
            '\r' => out.push_str("\\r"),
            '\t' => out.push_str("\\t"),
            c if (c as u32) < 0x20 => {
                out.push_str(&format!("\\u{:04x}", c as u32));
            }
            _ => out.push(c),
        }
    }
    out
}

pub fn rle_roundtrip_check(vals: &[i64]) -> (usize, usize, bool) {
    if vals.is_empty() {
        return (0, 0, true);
    }
    let mut encoded: Vec<(i64, usize)> = Vec::new();
    let mut prev = vals[0];
    let mut run = 1usize;
    for &v in &vals[1..] {
        if v == prev {
            run += 1;
        } else {
            encoded.push((prev, run));
            prev = v;
            run = 1;
        }
    }
    encoded.push((prev, run));

    let mut decoded = Vec::with_capacity(vals.len());
    for &(v, cnt) in &encoded {
        for _ in 0..cnt {
            decoded.push(v);
        }
    }
    let raw_bytes = vals.len() * std::mem::size_of::<i64>();
    let comp_bytes = encoded.len() * (std::mem::size_of::<i64>() + 4);
    (raw_bytes, comp_bytes, decoded == vals)
}
