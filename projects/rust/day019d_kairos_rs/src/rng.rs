//! PRNG deterministik (`SplitMix64` -> `Xoshiro256Pp`), hash FNV-1a 64-bit, dan distribusi sintetis S33.
//! Seluruh aritmetika ditulis tanpa kontraksi FMA agar portabel lintas arsitektur.

#[derive(Clone, Copy, Debug)]
pub struct KairosSplitMix {
    acc: u64,
}

impl KairosSplitMix {
    pub fn seed_with(val: u64) -> Self {
        Self { acc: val }
    }

    pub fn step(&mut self) -> u64 {
        self.acc = self.acc.wrapping_add(0x9e37_79b9_7f4a_7c15);
        let mut x = self.acc;
        x = (x ^ (x >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
        x = (x ^ (x >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
        x ^ (x >> 31)
    }
}

#[derive(Clone, Debug)]
pub struct KairosRng {
    lane: [u64; 4],
}

impl KairosRng {
    pub fn from_seed(seed: u64) -> Self {
        let mut sm = KairosSplitMix::seed_with(seed ^ 0x4b41_4952_4f53_3333);
        let a = sm.step();
        let b = sm.step();
        let c = sm.step();
        let d = sm.step();
        Self { lane: [a, b, c, d] }
    }

    #[inline]
    pub fn draw_u64(&mut self) -> u64 {
        let out = (self.lane[0].wrapping_add(self.lane[3]))
            .rotate_left(23)
            .wrapping_add(self.lane[0]);
        let shift = self.lane[1] << 17;
        self.lane[2] ^= self.lane[0];
        self.lane[3] ^= self.lane[1];
        self.lane[1] ^= self.lane[2];
        self.lane[0] ^= self.lane[3];
        self.lane[2] ^= shift;
        self.lane[3] = self.lane[3].rotate_left(45);
        out
    }

    #[inline]
    pub fn unit_f64(&mut self) -> f64 {
        ((self.draw_u64() >> 11) as f64) * (1.0 / 9007199254740992.0)
    }

    pub fn std_normal(&mut self) -> f64 {
        let u = self.unit_f64().clamp(1e-12, 1.0 - 1e-12);
        let v = self.unit_f64();
        let mag = (-2.0 * u.ln()).sqrt();
        mag * (2.0 * core::f64::consts::PI * v).cos()
    }

    pub fn poisson(&mut self, rate: f64) -> u32 {
        if rate <= 0.0 {
            return 0;
        }
        if rate < 25.0 {
            let cutoff = (-rate).exp();
            let mut count: u32 = 0;
            let mut prod = 1.0;
            loop {
                count += 1;
                prod *= self.unit_f64().max(1e-15);
                if prod <= cutoff {
                    return count - 1;
                }
            }
        }
        let approx = (rate + rate.sqrt() * self.std_normal() + 0.5).floor();
        if approx < 0.0 { 0 } else { approx as u32 }
    }

    pub fn gamma(&mut self, shape: f64, scale: f64) -> f64 {
        if shape <= 0.0 || scale <= 0.0 {
            return 0.0;
        }
        if shape < 1.0 {
            let u = self.unit_f64().clamp(1e-12, 1.0 - 1e-12);
            return self.gamma(shape + 1.0, scale) * u.powf(1.0 / shape);
        }
        let d = shape - 1.0 / 3.0;
        let c = 1.0 / (9.0 * d).sqrt();
        loop {
            let z = self.std_normal();
            let b = 1.0 + c * z;
            if b <= 0.0 {
                continue;
            }
            let v = b * b * b;
            let u = self.unit_f64().clamp(1e-12, 1.0 - 1e-12);
            let z2 = z * z;
            if u < 1.0 - 0.0331 * z2 * z2 || u.ln() < 0.5 * z2 + d * (1.0 - v + v.ln()) {
                return d * v * scale;
            }
        }
    }

    pub fn beta(&mut self, alpha: f64, beta_p: f64) -> f64 {
        let x = self.gamma(alpha, 1.0);
        let y = self.gamma(beta_p, 1.0);
        if x + y <= 0.0 { 0.5 } else { (x / (x + y)).clamp(0.0, 1.0) }
    }

    pub fn weibull(&mut self, k: f64, lambda: f64) -> f64 {
        let u = self.unit_f64().clamp(1e-12, 1.0 - 1e-12);
        lambda * (-u.ln()).powf(1.0 / k.max(0.1))
    }

    pub fn categorical(&mut self, probs: &[f64]) -> usize {
        let sum: f64 = probs.iter().copied().sum();
        if sum <= 0.0 {
            return 0;
        }
        let mut cursor = self.unit_f64() * sum;
        for (idx, &p) in probs.iter().enumerate() {
            if cursor <= p {
                return idx;
            }
            cursor -= p;
        }
        probs.len().saturating_sub(1)
    }
}

#[inline]
pub fn fnv1a_bytes(buf: &[u8]) -> u64 {
    let mut state: u64 = 0xcbf2_9ce4_8422_2325;
    for &byte in buf {
        state ^= byte as u64;
        state = state.wrapping_mul(0x0100_0000_01b3);
    }
    state
}

#[inline]
pub fn pair_noise_u64(src: u32, dst: u32, sc_id: u32) -> u64 {
    let mut mix = ((src as u64) << 32) ^ (dst as u64);
    mix ^= (sc_id as u64).wrapping_mul(0x9e37_79b9_7f4a_7c15);
    mix = (mix ^ (mix >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
    mix = (mix ^ (mix >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
    mix ^ (mix >> 31)
}

pub fn format_f6(val: f64) -> String {
    let clean = if val.abs() < 5e-7 { 0.0 } else { val };
    format!("{clean:.6}")
}
