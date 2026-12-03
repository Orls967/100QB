/// Deterministic 64-bit PRNG: SplitMix64 seeding -> xoshiro256++
#[derive(Clone, Debug)]
pub struct Rng {
    s: [u64; 4],
    has_spare: bool,
    spare: f64,
}

impl Rng {
    pub fn splitmix64(state: &mut u64) -> u64 {
        *state = state.wrapping_add(0x9E37_79B9_7F4A_7C15);
        let mut z = *state;
        z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
        z ^ (z >> 31)
    }

    pub fn fnv1a_64(bytes: &[u8]) -> u64 {
        let mut h: u64 = 0xCBF2_9CE4_8422_2325;
        for &b in bytes {
            h ^= b as u64;
            h = h.wrapping_mul(0x0100_0000_01B3);
        }
        h
    }

    pub fn seed_for(base_seed: u64, cell_index: u64, rep: u64) -> u64 {
        let mut buf = [0u8; 24];
        buf[0..8].copy_from_slice(&base_seed.to_le_bytes());
        buf[8..16].copy_from_slice(&cell_index.to_le_bytes());
        buf[16..24].copy_from_slice(&rep.to_le_bytes());
        Self::fnv1a_64(&buf)
    }

    pub fn new(seed: u64) -> Self {
        let mut sm = seed;
        let mut s = [0u64; 4];
        for item in &mut s {
            *item = Self::splitmix64(&mut sm);
        }
        if s == [0, 0, 0, 0] {
            s[0] = 1;
        }
        Self {
            s,
            has_spare: false,
            spare: 0.0,
        }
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

    #[inline]
    pub fn uniform01(&mut self) -> f64 {
        ((self.next_u64() >> 11) as f64) * (1.0 / ((1u64 << 53) as f64))
    }

    #[inline]
    pub fn normal(&mut self) -> f64 {
        if self.has_spare {
            self.has_spare = false;
            return self.spare;
        }
        let mut u1 = self.uniform01();
        if u1 <= 0.0 {
            u1 = 1.0 / ((1u64 << 53) as f64);
        }
        let u2 = self.uniform01();
        let r = (-2.0 * u1.ln()).sqrt();
        let theta = 2.0 * std::f64::consts::PI * u2;
        self.spare = r * theta.sin();
        self.has_spare = true;
        r * theta.cos()
    }
}
