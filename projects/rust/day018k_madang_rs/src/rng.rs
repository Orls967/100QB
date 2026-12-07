pub const FNV_OFFSET_BASIS: u64 = 14695981039346656037;
pub const FNV_PRIME: u64 = 1099511628211;

#[derive(Clone, Debug)]
pub struct Fnv1a {
    hash: u64,
}

impl Default for Fnv1a {
    fn default() -> Self {
        Self::new()
    }
}

impl Fnv1a {
    pub fn new() -> Self {
        Self {
            hash: FNV_OFFSET_BASIS,
        }
    }

    pub fn update_bytes(&mut self, bytes: &[u8]) {
        for &b in bytes {
            self.hash ^= u64::from(b);
            self.hash = self.hash.wrapping_mul(FNV_PRIME);
        }
    }

    pub fn update_u64(&mut self, val: u64) {
        self.update_bytes(&val.to_le_bytes());
    }

    pub fn finish(self) -> u64 {
        self.hash
    }

    pub fn hex(self) -> String {
        format!("{:016x}", self.hash)
    }
}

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
        let mut sm = SplitMix64::new(seed ^ 0x51a9_d04e_77c3_18b5);
        Self {
            s: [sm.next_u64(), sm.next_u64(), sm.next_u64(), sm.next_u64()],
        }
    }

    pub fn next_u64(&mut self) -> u64 {
        let res = (self.s[0].wrapping_add(self.s[3]))
            .rotate_left(23)
            .wrapping_add(self.s[0]);
        let t = self.s[1] << 17;
        self.s[2] ^= self.s[0];
        self.s[3] ^= self.s[1];
        self.s[1] ^= self.s[2];
        self.s[0] ^= self.s[3];
        self.s[2] ^= t;
        self.s[3] = self.s[3].rotate_left(45);
        res
    }

    pub fn next_f64(&mut self) -> f64 {
        let v = self.next_u64() >> 11;
        (v as f64) * (1.0 / ((1u64 << 53) as f64))
    }

    pub fn next_normal(&mut self) -> f64 {
        let u1 = self.next_f64().clamp(1e-12, 1.0 - 1e-12);
        let u2 = self.next_f64();
        let r = (-2.0 * u1.ln()).sqrt();
        r * (2.0 * std::f64::consts::PI * u2).cos()
    }

    pub fn sample_poisson(&mut self, lambda: f64) -> i64 {
        if lambda <= 0.0 {
            return 0;
        }
        if lambda < 24.0 {
            let l = (-lambda).exp();
            let mut k = 0i64;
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
            (lambda + lambda.sqrt() * z).round().max(0.0) as i64
        }
    }

    pub fn sample_lognormal(&mut self, mu: f64, sigma: f64) -> f64 {
        (mu + sigma * self.next_normal()).exp()
    }

    pub fn sample_beta_approx(&mut self, alpha: f64, beta: f64) -> f64 {
        let mean = alpha / (alpha + beta);
        let var = (alpha * beta) / ((alpha + beta) * (alpha + beta) * (alpha + beta + 1.0));
        let z = self.next_normal();
        (mean + var.sqrt() * z).clamp(0.01, 0.99)
    }

    pub fn sample_categorical(&mut self, p0: f64, p1: f64) -> usize {
        let u = self.next_f64();
        if u < p0 {
            0
        } else if u < p0 + p1 {
            1
        } else {
            2
        }
    }
}

pub fn pair_hash_noise(i: usize, j: usize, scenario_id: usize) -> f64 {
    let mut x = (i as u64).wrapping_mul(0x9e37_79b9_7f4a_7c15)
        ^ (j as u64).wrapping_mul(0xbf58_476d_1ce4_e5b9)
        ^ (scenario_id as u64).wrapping_mul(0x94d0_49bb_1331_11eb);
    x ^= x >> 30;
    x = x.wrapping_mul(0xbf58_476d_1ce4_e5b9);
    x ^= x >> 27;
    x = x.wrapping_mul(0x94d0_49bb_1331_11eb);
    x ^= x >> 31;
    let unit = ((x >> 11) as f64) * (1.0 / ((1u64 << 53) as f64));
    unit * 2.0 - 1.0
}

pub fn fmt_f64(val: f64, decimals: usize, out: &mut String) {
    let clean = if val.abs() < 1e-12 { 0.0 } else { val };
    let formatted = format!("{:.*}", decimals, clean);
    out.push_str(&formatted);
}
