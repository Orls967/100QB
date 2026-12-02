//! Deterministic pseudo-random number generators (`SplitMix64` -> `xoshiro256++`),
//! standard normal variates (Box-Muller), and exact Poisson variates (Knuth / Ahrens-Dieter).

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
    cached_normal: Option<f64>,
}

impl Xoshiro256Pp {
    pub fn from_seed(seed: u64) -> Self {
        let mut sm = SplitMix64::new(seed);
        let s = [sm.next_u64(), sm.next_u64(), sm.next_u64(), sm.next_u64()];
        Self {
            s,
            cached_normal: None,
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

    /// Uniform in (0, 1), strictly avoiding 0.0 and 1.0 for safe logarithms.
    #[inline]
    pub fn next_f64_open(&mut self) -> f64 {
        let u = (self.next_u64() >> 11) as f64 * (1.0 / ((1u64 << 53) as f64));
        if u <= 0.0 {
            0.5 * (1.0 / ((1u64 << 53) as f64))
        } else if u >= 1.0 {
            1.0 - 0.5 * (1.0 / ((1u64 << 53) as f64))
        } else {
            u
        }
    }

    /// Standard normal N(0, 1) via Box-Muller with cached pair.
    #[inline]
    pub fn next_normal(&mut self) -> f64 {
        if let Some(z) = self.cached_normal.take() {
            return z;
        }
        let u1 = self.next_f64_open();
        let u2 = self.next_f64_open();
        let r = (-2.0 * u1.ln()).sqrt();
        let theta = 2.0 * std::f64::consts::PI * u2;
        let z0 = r * theta.cos();
        let z1 = r * theta.sin();
        self.cached_normal = Some(z1);
        z0
    }

    /// Exact Poisson(mean) variate. Uses Knuth's algorithm for mean <= 30,
    /// and sum-of-exponentials / rejection for larger means.
    #[inline]
    pub fn next_poisson(&mut self, mean: f64) -> u32 {
        if mean <= 0.0 {
            return 0;
        }
        if mean <= 30.0 {
            let l = (-mean).exp();
            let mut k: u32 = 0;
            let mut p = 1.0;
            loop {
                k += 1;
                p *= self.next_f64_open();
                if p <= l {
                    return k - 1;
                }
            }
        } else {
            // Exact exponential inter-arrival times up to mean
            let mut sum_exp = 0.0;
            let mut k: u32 = 0;
            loop {
                sum_exp += -self.next_f64_open().ln();
                if sum_exp > mean {
                    return k;
                }
                k += 1;
            }
        }
    }
}

/// Deterministic per-path seed independent of thread count.
#[inline]
pub fn path_seed(base_seed: u64, scenario_tag: u64, path_idx: usize) -> u64 {
    let mut sm = SplitMix64::new(
        base_seed
            ^ scenario_tag.wrapping_mul(0x9e37_79b9_7f4a_7c15)
            ^ (path_idx as u64).wrapping_mul(0xbf58_476d_1ce4_e5b9),
    );
    sm.next_u64()
}

/// FNV-1a 64-bit hash for deterministic reproducibility checksums.
pub fn fnv1a_bytes(bytes: &[u8]) -> u64 {
    let mut h: u64 = 0xcbf2_9ce4_8422_2325;
    for &b in bytes {
        h ^= b as u64;
        h = h.wrapping_mul(0x0100_0000_01b3);
    }
    h
}
