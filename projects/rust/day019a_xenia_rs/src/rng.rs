//! PRNG deterministik (`SplitMix64` -> `Xoshiro256Pp`), hash FNV-1a 64-bit, dan distribusi sintetis.
//! Perkalian dan penjumlahan ditulis terpisah untuk menjaga portabilitas FMA lintas arsitektur.

#[derive(Clone, Debug)]
pub struct SplitMix64 {
    state: u64,
}

impl SplitMix64 {
    pub fn new(seed: u64) -> Self {
        Self { state: seed }
    }

    pub fn next_u64(&mut self) -> u64 {
        self.state = self.state.wrapping_add(0x9e37_79b9_7f4a_7c15);
        let mut z = self.state;
        z = (z ^ (z >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
        z ^ (z >> 31)
    }
}

#[derive(Clone, Debug)]
pub struct Xoshiro256Pp {
    s: [u64; 4],
}

impl Xoshiro256Pp {
    pub fn from_seed(seed: u64) -> Self {
        let mut sm = SplitMix64::new(seed ^ 0x5845_4e49_415f_3330);
        let s0 = sm.next_u64();
        let s1 = sm.next_u64();
        let s2 = sm.next_u64();
        let s3 = sm.next_u64();
        Self {
            s: [s0, s1, s2, s3],
        }
    }

    #[inline]
    pub fn next_u64(&mut self) -> u64 {
        let result = (self.s[0].wrapping_add(self.s[3]))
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

    #[inline]
    pub fn next_f64(&mut self) -> f64 {
        let v = self.next_u64() >> 11;
        (v as f64) * (1.0 / 9007199254740992.0)
    }

    pub fn next_normal(&mut self) -> f64 {
        let u1 = self.next_f64().clamp(1e-12, 1.0 - 1e-12);
        let u2 = self.next_f64();
        let r = (-2.0 * u1.ln()).sqrt();
        let theta = 2.0 * core::f64::consts::PI * u2;
        r * theta.cos()
    }

    pub fn sample_poisson(&mut self, lambda: f64) -> u32 {
        if lambda <= 0.0 {
            return 0;
        }
        if lambda < 25.0 {
            let l = (-lambda).exp();
            let mut k: u32 = 0;
            let mut p = 1.0;
            loop {
                k += 1;
                p *= self.next_f64().max(1e-15);
                if p <= l {
                    return k - 1;
                }
            }
        } else {
            let z = self.next_normal();
            let val = (lambda + lambda.sqrt() * z + 0.5).floor();
            if val < 0.0 {
                0
            } else {
                val as u32
            }
        }
    }

    pub fn sample_gamma(&mut self, shape: f64, scale: f64) -> f64 {
        if shape <= 0.0 || scale <= 0.0 {
            return 0.0;
        }
        if shape < 1.0 {
            let u = self.next_f64().clamp(1e-12, 1.0 - 1e-12);
            return self.sample_gamma(shape + 1.0, scale) * u.powf(1.0 / shape);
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
            let u = self.next_f64().clamp(1e-12, 1.0 - 1e-12);
            let x2 = x * x;
            if u < 1.0 - 0.0331 * x2 * x2 {
                return d * v * scale;
            }
            if u.ln() < 0.5 * x2 + d * (1.0 - v + v.ln()) {
                return d * v * scale;
            }
        }
    }

    pub fn sample_beta(&mut self, alpha: f64, beta: f64) -> f64 {
        let ga = self.sample_gamma(alpha, 1.0);
        let gb = self.sample_gamma(beta, 1.0);
        let sum = ga + gb;
        if sum <= 0.0 {
            0.5
        } else {
            (ga / sum).clamp(0.0, 1.0)
        }
    }

    pub fn sample_weibull(&mut self, shape: f64, scale: f64) -> f64 {
        let u = self.next_f64().clamp(1e-12, 1.0 - 1e-12);
        scale * (-u.ln()).powf(1.0 / shape.max(0.1))
    }

    pub fn sample_categorical(&mut self, weights: &[f64]) -> usize {
        let total: f64 = weights.iter().copied().sum();
        if total <= 0.0 {
            return 0;
        }
        let mut r = self.next_f64() * total;
        for (idx, &w) in weights.iter().enumerate() {
            if r <= w {
                return idx;
            }
            r -= w;
        }
        weights.len().saturating_sub(1)
    }
}

#[inline]
pub fn fnv1a_64(bytes: &[u8]) -> u64 {
    let mut h: u64 = 0xcbf2_9ce4_8422_2325;
    for &b in bytes {
        h ^= b as u64;
        h = h.wrapping_mul(0x0100_0000_01b3);
    }
    h
}

#[inline]
pub fn fnv1a_hex(bytes: &[u8]) -> String {
    format!("{:016x}", fnv1a_64(bytes))
}

#[inline]
pub fn hash_pair_noise(i: u32, j: u32, scenario_id: u32) -> u64 {
    let mut x = ((i as u64) << 32) ^ (j as u64);
    x ^= (scenario_id as u64).wrapping_mul(0x9e37_79b9_7f4a_7c15);
    x = (x ^ (x >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
    x = (x ^ (x >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
    x ^ (x >> 31)
}

pub fn fmt_f64_6(v: f64) -> String {
    let clean = if v.abs() < 5e-7 { 0.0 } else { v };
    format!("{clean:.6}")
}

pub fn fmt_f64_4(v: f64) -> String {
    let clean = if v.abs() < 5e-5 { 0.0 } else { v };
    format!("{clean:.4}")
}
