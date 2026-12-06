use std::f64::consts::PI;

pub const FNV1A_OFFSET_BASIS: u64 = 14_695_981_039_346_656_037;
pub const FNV1A_PRIME: u64 = 1_099_511_628_211;

#[derive(Clone, Debug)]
pub struct Fnv1a {
    state: u64,
}

impl Default for Fnv1a {
    fn default() -> Self {
        Self::new()
    }
}

impl Fnv1a {
    pub fn new() -> Self {
        Self {
            state: FNV1A_OFFSET_BASIS,
        }
    }

    pub fn write_bytes(&mut self, bytes: &[u8]) {
        let mut h = self.state;
        for &b in bytes {
            h ^= u64::from(b);
            h = h.wrapping_mul(FNV1A_PRIME);
        }
        self.state = h;
    }

    pub fn write_str(&mut self, s: &str) {
        self.write_bytes(s.as_bytes());
    }

    pub fn finish(&self) -> u64 {
        self.state
    }

    pub fn hex(&self) -> String {
        format!("{:016x}", self.state)
    }
}

pub fn hash_bytes(bytes: &[u8]) -> u64 {
    let mut h = Fnv1a::new();
    h.write_bytes(bytes);
    h.finish()
}

pub fn splitmix64_step(state: &mut u64) -> u64 {
    *state = state.wrapping_add(0x9e37_79b9_7f4a_7c15);
    let mut z = *state;
    z = (z ^ (z >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
    z = (z ^ (z >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
    z ^ (z >> 31)
}

pub fn splitmix64_hash(x: u64) -> u64 {
    let mut s = x;
    splitmix64_step(&mut s)
}

pub fn pair_noise(i: usize, j: usize, scenario: usize) -> f64 {
    let key = ((i as u64) + 1).wrapping_mul(0x9e37_79b9_7f4a_7c15)
        ^ ((j as u64) + 1).wrapping_mul(0xbf58_476d_1ce4_e5b9)
        ^ ((scenario as u64) + 1).wrapping_mul(0x94d0_49bb_1331_11eb);
    let h = splitmix64_hash(key);
    let u = ((h >> 11) as f64) * (1.0 / 9_007_199_254_740_992.0);
    (u * 2.0) - 1.0
}

#[derive(Clone, Debug)]
pub struct Xoshiro256Pp {
    s: [u64; 4],
}

impl Xoshiro256Pp {
    pub fn new(seed: u64) -> Self {
        let mut sm = seed ^ 0x736f_6d65_7073_6575;
        let mut s = [0u64; 4];
        for slot in &mut s {
            *slot = splitmix64_step(&mut sm);
        }
        if (s[0] | s[1] | s[2] | s[3]) == 0 {
            s[0] = 0x9e37_79b9_7f4a_7c15;
        }
        Self { s }
    }

    pub fn next_u64(&mut self) -> u64 {
        let res = self.s[0]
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
        res
    }

    pub fn next_f64(&mut self) -> f64 {
        ((self.next_u64() >> 11) as f64) * (1.0 / 9_007_199_254_740_992.0)
    }

    pub fn next_normal(&mut self) -> f64 {
        let u1 = self.next_f64().max(1e-12);
        let u2 = self.next_f64();
        (-2.0 * u1.ln()).sqrt() * (2.0 * PI * u2).cos()
    }

    pub fn next_log_normal(&mut self, mu: f64, sigma: f64) -> f64 {
        let z = self.next_normal();
        (mu + sigma * z).exp()
    }

    pub fn next_weibull(&mut self, shape: f64, scale: f64) -> f64 {
        let u = self.next_f64().max(1e-12);
        let k = if shape <= 0.0 { 1.0 } else { shape };
        scale * (-(1.0 - u).ln()).powf(1.0 / k)
    }

    pub fn next_poisson(&mut self, lambda: f64) -> i64 {
        if lambda <= 0.0 {
            return 0;
        }
        if lambda > 30.0 {
            let z = self.next_normal();
            let v = (lambda + lambda.sqrt() * z).round();
            return if v < 0.0 { 0 } else { v as i64 };
        }
        let limit = (-lambda).exp();
        let mut k = 0i64;
        let mut p = 1.0;
        while p > limit {
            k += 1;
            p *= self.next_f64();
        }
        k - 1
    }

    pub fn next_gamma(&mut self, alpha: f64) -> f64 {
        if alpha <= 0.0 {
            return 0.0;
        }
        if alpha < 1.0 {
            let u = self.next_f64().max(1e-12);
            return self.next_gamma(alpha + 1.0) * u.powf(1.0 / alpha);
        }
        let d = alpha - 1.0 / 3.0;
        let c = 1.0 / (9.0 * d).sqrt();
        loop {
            let x = self.next_normal();
            let v_base = 1.0 + c * x;
            if v_base <= 0.0 {
                continue;
            }
            let v = v_base * v_base * v_base;
            let u = self.next_f64();
            if u < 1.0 - 0.0331 * (x * x) * (x * x) {
                return d * v;
            }
            if u.ln() < 0.5 * x * x + d * (1.0 - v + v.ln()) {
                return d * v;
            }
        }
    }

    pub fn next_beta(&mut self, alpha: f64, beta: f64) -> f64 {
        let x = self.next_gamma(alpha);
        let y = self.next_gamma(beta);
        if x + y <= 0.0 {
            0.5
        } else {
            x / (x + y)
        }
    }

    pub fn next_categorical(&mut self, probs: &[f64]) -> usize {
        let u = self.next_f64();
        let mut cum = 0.0;
        for (i, &p) in probs.iter().enumerate() {
            cum += p;
            if u <= cum {
                return i;
            }
        }
        probs.len().saturating_sub(1)
    }
}
