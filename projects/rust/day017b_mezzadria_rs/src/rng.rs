//! Deterministic PRNG (`SplitMix64` -> `Xoshiro256Pp`), FNV-1a 64-bit hash,
//! agricultural/nutrient distributions, and locale-independent formatters.

use std::fmt::Write as _;

pub const FNV1A_OFFSET_BASIS: u64 = 14_695_981_039_346_656_037;
pub const FNV1A_PRIME: u64 = 1_099_511_628_211;
const INV_2_53: f64 = 1.0 / 9_007_199_254_740_992.0;

#[inline]
fn splitmix_step(state: &mut u64) -> u64 {
    *state = state.wrapping_add(0x9E37_79B9_7F4A_7C15);
    let mut mixed = *state;
    mixed = (mixed ^ (mixed >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
    mixed = (mixed ^ (mixed >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
    mixed ^ (mixed >> 31)
}

#[derive(Clone, Debug)]
pub struct SplitMix64(u64);

impl SplitMix64 {
    pub fn new(seed: u64) -> Self {
        Self(seed)
    }

    #[inline]
    pub fn next_u64(&mut self) -> u64 {
        splitmix_step(&mut self.0)
    }
}

#[derive(Clone, Debug)]
pub struct Xoshiro256Pp {
    lanes: [u64; 4],
}

impl Xoshiro256Pp {
    pub fn from_seed(seed: u64) -> Self {
        let mut mixer = SplitMix64::new(seed);
        let lanes = [
            mixer.next_u64(),
            mixer.next_u64(),
            mixer.next_u64(),
            mixer.next_u64(),
        ];
        if lanes == [0, 0, 0, 0] {
            Self {
                lanes: [0xA5A5_5A5A_1234_5678, 1, 2, 3],
            }
        } else {
            Self { lanes }
        }
    }

    #[inline]
    pub fn next_u64(&mut self) -> u64 {
        let out = self.lanes[0]
            .wrapping_add(self.lanes[3])
            .rotate_left(23)
            .wrapping_add(self.lanes[0]);
        let shifted = self.lanes[1] << 17;
        self.lanes[2] ^= self.lanes[0];
        self.lanes[3] ^= self.lanes[1];
        self.lanes[1] ^= self.lanes[2];
        self.lanes[0] ^= self.lanes[3];
        self.lanes[2] ^= shifted;
        self.lanes[3] = self.lanes[3].rotate_left(45);
        out
    }

    #[inline]
    pub fn next_f64(&mut self) -> f64 {
        ((self.next_u64() >> 11) as f64) * INV_2_53
    }

    #[inline]
    pub fn next_open_f64(&mut self) -> f64 {
        self.next_f64().clamp(1.0e-12, 1.0 - 1.0e-12)
    }

    pub fn next_normal(&mut self) -> f64 {
        let radius = (-2.0 * self.next_open_f64().ln()).sqrt();
        let angle = std::f64::consts::TAU * self.next_f64();
        radius * angle.cos()
    }

    pub fn next_gamma(&mut self, shape: f64, scale: f64) -> f64 {
        if shape <= 0.0 || scale <= 0.0 {
            return 0.0;
        }
        if shape < 1.0 {
            let base = self.next_gamma(shape + 1.0, 1.0);
            return scale * base * self.next_open_f64().powf(1.0 / shape);
        }
        let d_val = shape - 1.0 / 3.0;
        let c_val = 1.0 / (9.0 * d_val).sqrt();
        loop {
            let z = self.next_normal();
            let root = 1.0 + c_val * z;
            if root <= 0.0 {
                continue;
            }
            let cube = root * root * root;
            let u = self.next_open_f64();
            let z2 = z * z;
            if u < 1.0 - 0.0331 * z2 * z2 || u.ln() < 0.5 * z2 + d_val * (1.0 - cube + cube.ln()) {
                return scale * d_val * cube;
            }
        }
    }

    pub fn next_beta(&mut self, alpha: f64, beta: f64) -> f64 {
        let g1 = self.next_gamma(alpha.max(0.05), 1.0);
        let g2 = self.next_gamma(beta.max(0.05), 1.0);
        let sum = g1 + g2;
        if sum > 0.0 {
            (g1 / sum).clamp(0.0, 1.0)
        } else {
            0.5
        }
    }

    pub fn next_lognormal(&mut self, mu: f64, sigma: f64) -> f64 {
        (mu + sigma * self.next_normal()).exp()
    }

    pub fn next_poisson(&mut self, lambda: f64) -> u32 {
        if lambda <= 0.0 {
            return 0;
        }
        if lambda > 25.0 {
            return (lambda + lambda.sqrt() * self.next_normal()).round().max(0.0) as u32;
        }
        let threshold = (-lambda).exp();
        let mut count = 0u32;
        let mut prod = 1.0f64;
        loop {
            count += 1;
            prod *= self.next_open_f64();
            if prod <= threshold {
                return count - 1;
            }
        }
    }

    pub fn next_categorical(&mut self, weights: &[f64]) -> usize {
        let sum_w: f64 = weights.iter().copied().filter(|&w| w > 0.0).sum();
        if sum_w <= 0.0 {
            return 0;
        }
        let pick = self.next_f64() * sum_w;
        let mut running = 0.0;
        for (idx, &w) in weights.iter().enumerate() {
            if w > 0.0 {
                running += w;
                if pick <= running {
                    return idx;
                }
            }
        }
        weights.len().saturating_sub(1)
    }
}

#[inline]
pub fn pair_hash_u64(i: usize, j: usize, pair_seed: u32) -> u64 {
    let mut mixed = ((i as u64).wrapping_mul(0x9E37_79B9_7F4A_7C15))
        ^ ((j as u64).wrapping_mul(0xBF58_476D_1CE4_E5B9))
        ^ ((pair_seed as u64).wrapping_mul(0x94D0_49BB_1331_11EB));
    mixed = (mixed ^ (mixed >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
    mixed = (mixed ^ (mixed >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
    mixed ^ (mixed >> 31)
}

#[inline]
pub fn pair_hash_noise(i: usize, j: usize, pair_seed: u32) -> f64 {
    ((pair_hash_u64(i, j, pair_seed) >> 11) as f64) * INV_2_53 - 0.5
}

#[derive(Clone, Debug)]
pub struct Fnv1a64(u64);

impl Default for Fnv1a64 {
    fn default() -> Self {
        Self::new()
    }
}

impl Fnv1a64 {
    pub fn new() -> Self {
        Self(FNV1A_OFFSET_BASIS)
    }

    #[inline]
    pub fn update(&mut self, bytes: &[u8]) {
        self.0 = bytes
            .iter()
            .fold(self.0, |acc, &b| (acc ^ u64::from(b)).wrapping_mul(FNV1A_PRIME));
    }

    #[inline]
    pub fn finish(&self) -> u64 {
        self.0
    }

    pub fn hex(&self) -> String {
        format!("{:016x}", self.0)
    }
}

pub fn fnv1a_bytes(bytes: &[u8]) -> u64 {
    let mut hasher = Fnv1a64::new();
    hasher.update(bytes);
    hasher.finish()
}

pub fn push_f64_fixed(out: &mut String, val: f64, decimals: usize) {
    if !val.is_finite() {
        out.push_str("0.0000");
        return;
    }
    let mult = 10_f64.powi(decimals as i32);
    let mut scaled = (val * mult).round() as i64;
    if scaled == 0 {
        scaled = 0;
    }
    if scaled < 0 {
        out.push('-');
        scaled = -scaled;
    }
    let div = mult as i64;
    let integer_part = scaled / div;
    let frac_part = scaled % div;
    if decimals == 0 {
        let _ = write!(out, "{integer_part}");
    } else {
        let _ = write!(out, "{integer_part}.{frac_part:0decimals$}");
    }
}

pub fn fmt_f64_4(val: f64) -> String {
    let mut buf = String::with_capacity(16);
    push_f64_fixed(&mut buf, val, 4);
    buf
}

pub fn fmt_f64_6(val: f64) -> String {
    let mut buf = String::with_capacity(18);
    push_f64_fixed(&mut buf, val, 6);
    buf
}

pub fn json_escape(s: &str) -> String {
    let mut escaped = String::with_capacity(s.len() + 4);
    for ch in s.chars() {
        match ch {
            '"' => escaped.push_str("\\\""),
            '\\' => escaped.push_str("\\\\"),
            '\n' => escaped.push_str("\\n"),
            '\r' => escaped.push_str("\\r"),
            '\t' => escaped.push_str("\\t"),
            c if (c as u32) < 0x20 => {
                let _ = write!(escaped, "\\u{:04x}", c as u32);
            }
            c => escaped.push(c),
        }
    }
    escaped
}
