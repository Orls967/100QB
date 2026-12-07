use std::f64::consts::PI;

pub const FNV1A_OFFSET: u64 = 14_695_981_039_346_656_037;
pub const FNV1A_PRIME: u64 = 1_099_511_628_211;

#[derive(Clone, Copy, Debug)]
pub struct Fnv1a {
    pub state: u64,
}

impl Default for Fnv1a {
    fn default() -> Self {
        Self::new()
    }
}

impl Fnv1a {
    pub fn new() -> Self {
        Self {
            state: FNV1A_OFFSET,
        }
    }

    pub fn update_bytes(&mut self, bytes: &[u8]) {
        for &b in bytes {
            self.state ^= u64::from(b);
            self.state = self.state.wrapping_mul(FNV1A_PRIME);
        }
    }

    pub fn update_u64(&mut self, v: u64) {
        self.update_bytes(&v.to_le_bytes());
    }

    pub fn finish(self) -> u64 {
        self.state
    }

    pub fn hex(self) -> String {
        format!("{:016x}", self.state)
    }
}

#[derive(Clone, Copy, Debug)]
pub struct SplitMix64 {
    state: u64,
}

impl SplitMix64 {
    pub fn new(seed: u64) -> Self {
        Self { state: seed }
    }

    pub fn next_u64(&mut self) -> u64 {
        self.state = self.state.wrapping_add(0x9E37_79B9_7F4A_7C15);
        let mut z = self.state;
        z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
        z ^ (z >> 31)
    }
}

#[derive(Clone, Copy, Debug)]
pub struct Xoshiro256Pp {
    s: [u64; 4],
}

impl Xoshiro256Pp {
    pub fn from_seed(seed: u64) -> Self {
        let mut sm = SplitMix64::new(seed ^ 0x5048_4152_4F53_3237);
        let s0 = sm.next_u64();
        let s1 = sm.next_u64();
        let s2 = sm.next_u64();
        let s3 = sm.next_u64();
        Self {
            s: [s0, s1, s2, s3],
        }
    }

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

    pub fn next_f64(&mut self) -> f64 {
        let v = self.next_u64() >> 11;
        (v as f64) * (1.0 / ((1u64 << 53) as f64))
    }

    pub fn next_open01(&mut self) -> f64 {
        let u = self.next_f64();
        if u < 1e-12 {
            1e-12
        } else if u > 1.0 - 1e-12 {
            1.0 - 1e-12
        } else {
            u
        }
    }

    pub fn normal(&mut self, mean: f64, std_dev: f64) -> f64 {
        let u1 = self.next_open01();
        let u2 = self.next_f64();
        let z = (-2.0 * u1.ln()).sqrt() * (2.0 * PI * u2).cos();
        mean + std_dev * z
    }

    pub fn lognormal(&mut self, mu: f64, sigma: f64) -> f64 {
        self.normal(mu, sigma).exp()
    }

    pub fn gamma(&mut self, shape: f64, scale: f64) -> f64 {
        if shape < 1.0 {
            let u = self.next_open01();
            return self.gamma(shape + 1.0, scale) * u.powf(1.0 / shape);
        }
        let d = shape - 1.0 / 3.0;
        let c = 1.0 / (9.0 * d).sqrt();
        for _ in 0..64 {
            let x = self.normal(0.0, 1.0);
            let vb = 1.0 + c * x;
            if vb <= 0.0 {
                continue;
            }
            let v = vb * vb * vb;
            let u = self.next_open01();
            let x2 = x * x;
            if u < 1.0 - 0.0331 * x2 * x2 {
                return d * v * scale;
            }
            if u.ln() < 0.5 * x2 + d * (1.0 - v + v.ln()) {
                return d * v * scale;
            }
        }
        d * scale
    }

    pub fn weibull(&mut self, shape: f64, scale: f64) -> f64 {
        let u = self.next_open01();
        scale * (-u.ln()).powf(1.0 / shape)
    }

    pub fn beta(&mut self, alpha: f64, beta_p: f64) -> f64 {
        let x = self.gamma(alpha, 1.0);
        let y = self.gamma(beta_p, 1.0);
        let sum = x + y;
        if sum <= 0.0 {
            0.5
        } else {
            x / sum
        }
    }

    pub fn poisson(&mut self, lambda: f64) -> i64 {
        if lambda <= 0.0 {
            return 0;
        }
        let l = (-lambda).exp();
        let mut k = 0i64;
        let mut p = 1.0_f64;
        while p > l && k < 2000 {
            k += 1;
            p *= self.next_f64();
        }
        k - 1
    }

    pub fn categorical(&mut self, weights: &[f64]) -> usize {
        let mut total = 0.0;
        for &w in weights {
            if w > 0.0 {
                total += w;
            }
        }
        if total <= 0.0 {
            return 0;
        }
        let mut r = self.next_f64() * total;
        for (idx, &w) in weights.iter().enumerate() {
            if w > 0.0 {
                if r <= w {
                    return idx;
                }
                r -= w;
            }
        }
        weights.len().saturating_sub(1)
    }
}

pub fn pair_hash_noise(i: usize, j: usize, scenario_id: usize) -> f64 {
    let mut x = (i as u64).wrapping_mul(0x9E37_79B9_7F4A_7C15)
        ^ (j as u64).wrapping_mul(0xBF58_476D_1CE4_E5B9)
        ^ (scenario_id as u64).wrapping_mul(0x94D0_49BB_1331_11EB);
    x = (x ^ (x >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
    x = (x ^ (x >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
    x ^= x >> 31;
    let unit = ((x >> 11) as f64) * (1.0 / ((1u64 << 53) as f64));
    (unit - 0.5) * 2.0
}

pub fn fmt_f64(val: f64, decimals: usize, out: &mut String) {
    let clean = if val.abs() < 0.5e-9 { 0.0 } else { val };
    let mut scale = 1.0_f64;
    for _ in 0..decimals {
        scale *= 10.0;
    }
    let rounded = (clean * scale).round();
    if rounded == 0.0 {
        out.push('0');
        if decimals > 0 {
            out.push('.');
            for _ in 0..decimals {
                out.push('0');
            }
        }
        return;
    }
    if rounded < 0.0 {
        out.push('-');
    }
    let abs_scaled = rounded.abs() as u64;
    let int_scale = scale as u64;
    let ip = abs_scaled / int_scale;
    let fp = abs_scaled % int_scale;
    use std::fmt::Write;
    let _ = write!(out, "{}", ip);
    if decimals > 0 {
        out.push('.');
        let _ = write!(out, "{:0width$}", fp, width = decimals);
    }
}
