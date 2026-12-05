//! Deterministic PRNG (`SplitMix64` -> `Xoshiro256Pp`), FNV-1a 64-bit hash,
//! statistical distributions, and locale-independent CSV/JSON formatters.

use std::fmt::Write as _;

pub const FNV1A_OFFSET_BASIS: u64 = 14_695_981_039_346_656_037;
pub const FNV1A_PRIME: u64 = 1_099_511_628_211;

/// SplitMix64 state used solely to seed `Xoshiro256Pp` and deterministic hashes.
#[derive(Clone, Debug)]
pub struct SplitMix64 {
    state: u64,
}

impl SplitMix64 {
    pub fn new(seed: u64) -> Self {
        Self { state: seed }
    }

    #[inline]
    pub fn next_u64(&mut self) -> u64 {
        self.state = self.state.wrapping_add(0x9E37_79B9_7F4A_7C15);
        let mut z = self.state;
        z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
        z ^ (z >> 31)
    }
}

/// Pure-Rust `xoshiro256++` generator seeded from `SplitMix64`.
#[derive(Clone, Debug)]
pub struct Xoshiro256Pp {
    s: [u64; 4],
}

impl Xoshiro256Pp {
    pub fn from_seed(seed: u64) -> Self {
        let mut sm = SplitMix64::new(seed);
        let s0 = sm.next_u64();
        let s1 = sm.next_u64();
        let s2 = sm.next_u64();
        let s3 = sm.next_u64();
        let mut out = Self {
            s: [s0, s1, s2, s3],
        };
        if out.s == [0, 0, 0, 0] {
            out.s[0] = 0x9E37_79B9_7F4A_7C15;
        }
        out
    }

    #[inline]
    pub fn next_u64(&mut self) -> u64 {
        let result = self.s[0]
            .wrapping_add(self.s[3])
            .rotate_left(23)
            .wrapping_add(self.s[0]);

        let t = self.s[1] << 17;
        self.s[2] ^= self.s[0];
        self.s[3] ^= self.s[1];
        self.s[1] ^= self.s[2];
        self.s[0] ^= self.s[3];
        self.s[2] ^= t;
        self.s[3] = self.s[3].rotate_left(45);
        result
    }

    /// Uniform float in `[0.0, 1.0)` using upper 53 bits.
    #[inline]
    pub fn next_f64(&mut self) -> f64 {
        let bits = self.next_u64() >> 11;
        (bits as f64) * (1.0 / 9_007_199_254_740_992.0)
    }

    /// Uniform float in `(0.0, 1.0)` strictly bounded away from 0 and 1.
    #[inline]
    pub fn next_open_f64(&mut self) -> f64 {
        let u = self.next_f64();
        u.clamp(1.0e-12, 1.0 - 1.0e-12)
    }

    /// Standard normal `N(0, 1)` via Box-Muller transform.
    pub fn next_normal(&mut self) -> f64 {
        let u1 = self.next_open_f64();
        let u2 = self.next_f64();
        let r = (-2.0 * u1.ln()).sqrt();
        let theta = 2.0 * std::f64::consts::PI * u2;
        r * theta.cos()
    }

    /// Exponential(`rate`) draw.
    pub fn next_exponential(&mut self, rate: f64) -> f64 {
        let u = self.next_open_f64();
        -u.ln() / rate.max(1.0e-9)
    }

    /// Gamma(`shape`, `scale`) via Marsaglia-Tsang (2000) with `shape < 1` boost.
    pub fn next_gamma(&mut self, shape: f64, scale: f64) -> f64 {
        if shape <= 0.0 || scale <= 0.0 {
            return 0.0;
        }
        if shape < 1.0 {
            let g = self.next_gamma(shape + 1.0, 1.0);
            let u = self.next_open_f64();
            return scale * g * u.powf(1.0 / shape);
        }
        let d = shape - 1.0 / 3.0;
        let c = 1.0 / (9.0 * d).sqrt();
        loop {
            let x = self.next_normal();
            let v_base = 1.0 + c * x;
            if v_base <= 0.0 {
                continue;
            }
            let v = v_base * v_base * v_base;
            let u = self.next_open_f64();
            let x2 = x * x;
            if u < 1.0 - 0.0331 * x2 * x2 {
                return scale * d * v;
            }
            if u.ln() < 0.5 * x2 + d * (1.0 - v + v.ln()) {
                return scale * d * v;
            }
        }
    }

    /// Beta(`alpha`, `beta`) via ratio of two independent Gamma draws.
    pub fn next_beta(&mut self, alpha: f64, beta: f64) -> f64 {
        let x = self.next_gamma(alpha.max(0.05), 1.0);
        let y = self.next_gamma(beta.max(0.05), 1.0);
        let denom = x + y;
        if denom <= 0.0 {
            0.5
        } else {
            (x / denom).clamp(0.0, 1.0)
        }
    }

    /// Lognormal(`mu`, `sigma`) draw.
    pub fn next_lognormal(&mut self, mu: f64, sigma: f64) -> f64 {
        let z = self.next_normal();
        (mu + sigma * z).exp()
    }

    /// Discrete categorical draw from unnormalized non-negative weights.
    pub fn next_categorical(&mut self, weights: &[f64]) -> usize {
        let mut total = 0.0;
        for &w in weights {
            if w > 0.0 {
                total += w;
            }
        }
        if total <= 0.0 {
            return 0;
        }
        let target = self.next_f64() * total;
        let mut acc = 0.0;
        for (idx, &w) in weights.iter().enumerate() {
            if w > 0.0 {
                acc += w;
                if target <= acc {
                    return idx;
                }
            }
        }
        weights.len().saturating_sub(1)
    }
}

/// Deterministic 64-bit mixing hash for `(i, j, scenario_id)` pair noise.
#[inline]
pub fn pair_hash_u64(i: usize, j: usize, scenario_id: u32) -> u64 {
    let mut x = ((i as u64).wrapping_mul(0x9E37_79B9_7F4A_7C15))
        ^ ((j as u64).wrapping_mul(0xBF58_476D_1CE4_E5B9))
        ^ ((scenario_id as u64).wrapping_mul(0x94D0_49BB_1331_11EB));
    x = (x ^ (x >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
    x = (x ^ (x >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
    x ^ (x >> 31)
}

/// Centered deterministic noise in `[-0.5, 0.5)` for directed pair `(i, j, scenario_id)`.
#[inline]
pub fn pair_hash_noise(i: usize, j: usize, scenario_id: u32) -> f64 {
    let h = pair_hash_u64(i, j, scenario_id) >> 11;
    let u = (h as f64) * (1.0 / 9_007_199_254_740_992.0);
    u - 0.5
}

/// Streaming FNV-1a 64-bit hasher matching C/C++/Go/TS reference definition.
#[derive(Clone, Debug)]
pub struct Fnv1a64 {
    hash: u64,
}

impl Default for Fnv1a64 {
    fn default() -> Self {
        Self::new()
    }
}

impl Fnv1a64 {
    pub fn new() -> Self {
        Self {
            hash: FNV1A_OFFSET_BASIS,
        }
    }

    #[inline]
    pub fn update(&mut self, bytes: &[u8]) {
        let mut h = self.hash;
        for &b in bytes {
            h ^= u64::from(b);
            h = h.wrapping_mul(FNV1A_PRIME);
        }
        self.hash = h;
    }

    #[inline]
    pub fn finish(&self) -> u64 {
        self.hash
    }

    pub fn hex(&self) -> String {
        format!("{:016x}", self.hash)
    }
}

pub fn fnv1a_bytes(bytes: &[u8]) -> u64 {
    let mut h = Fnv1a64::new();
    h.update(bytes);
    h.finish()
}

pub fn fnv1a_hex(bytes: &[u8]) -> String {
    format!("{:016x}", fnv1a_bytes(bytes))
}

/// Deterministic fixed-decimal formatter (no scientific notation, no `-0.0`).
pub fn push_f64_fixed(out: &mut String, val: f64, decimals: usize) {
    if !val.is_finite() {
        out.push_str("0.0000");
        return;
    }
    let scale = match decimals {
        0 => 1.0,
        1 => 10.0,
        2 => 100.0,
        3 => 1_000.0,
        4 => 10_000.0,
        5 => 100_000.0,
        6 => 1_000_000.0,
        _ => 10_f64.powi(decimals as i32),
    };
    let scaled = (val * scale).round();
    let mut int_val = scaled as i64;
    if int_val == 0 {
        int_val = 0;
    }
    if int_val < 0 {
        out.push('-');
        int_val = -int_val;
    }
    let divisor = scale as i64;
    let whole = int_val / divisor;
    let frac = int_val % divisor;
    let _ = write!(out, "{whole}");
    if decimals > 0 {
        out.push('.');
        let _ = write!(out, "{frac:0width$}", width = decimals);
    }
}

pub fn fmt_f64_4(val: f64) -> String {
    let mut s = String::with_capacity(16);
    push_f64_fixed(&mut s, val, 4);
    s
}

pub fn fmt_f64_6(val: f64) -> String {
    let mut s = String::with_capacity(18);
    push_f64_fixed(&mut s, val, 6);
    s
}

/// JSON string escaping without external crates.
pub fn json_escape(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 4);
    for ch in s.chars() {
        match ch {
            '"' => out.push_str("\\\""),
            '\\' => out.push_str("\\\\"),
            '\n' => out.push_str("\\n"),
            '\r' => out.push_str("\\r"),
            '\t' => out.push_str("\\t"),
            c if (c as u32) < 0x20 => {
                let _ = write!(out, "\\u{:04x}", c as u32);
            }
            c => out.push(c),
        }
    }
    out
}
