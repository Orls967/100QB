//! Deterministic PRNG (SplitMix64 + xoshiro256++), FNV-1a 64-bit hashing,
//! and FMA-free floating-point multiplication for cross-architecture parity.

pub const FNV_OFFSET_64: u64 = 14695981039346656037;
const FNV_PRIME_64: u64 = 1099511628211;

/// SplitMix64 state transition (explicit wrapping arithmetic).
#[inline]
pub fn splitmix64_next(state: &mut u64) -> u64 {
    *state = state.wrapping_add(0x9E37_79B9_7F4A_7C15);
    let mut z = *state;
    z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
    z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
    z ^ (z >> 31)
}

/// xoshiro256++ PRNG seeded via SplitMix64.
#[derive(Clone, Debug)]
pub struct Xoshiro256 {
    s: [u64; 4],
}

impl Xoshiro256 {
    pub fn new(seed: u64) -> Self {
        let mut sm = seed;
        let s0 = splitmix64_next(&mut sm);
        let s1 = splitmix64_next(&mut sm);
        let s2 = splitmix64_next(&mut sm);
        let s3 = splitmix64_next(&mut sm);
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
    pub fn next_bounded(&mut self, bound: u64) -> u64 {
        if bound <= 1 {
            return 0;
        }
        self.next_u64() % bound
    }

    #[inline]
    pub fn next_unit_f64(&mut self) -> f64 {
        let top53 = self.next_u64() >> 11;
        (top53 as f64) * (1.0 / ((1u64 << 53) as f64))
    }
}

/// Derive a deterministic 64-bit scenario seed from master seed and scenario ID.
#[inline]
pub fn derive_scenario_seed(master_seed: u64, sc_id: u32) -> u64 {
    let mut s = master_seed ^ ((sc_id as u64).wrapping_mul(0xD6E8_FEB8_6659_FD93));
    splitmix64_next(&mut s)
}

/// Derive a deterministic 64-bit entity seed from master seed and entity ID.
#[inline]
pub fn derive_entity_seed(master_seed: u64, ent_id: usize) -> u64 {
    let mut s = master_seed ^ ((ent_id as u64).wrapping_mul(0xA076_1D64_78BD_642F));
    splitmix64_next(&mut s)
}

/// FNV-1a 64-bit incremental hash over a byte slice.
#[inline]
pub fn fnv1a_bytes(data: &[u8], mut h: u64) -> u64 {
    for &b in data {
        h ^= b as u64;
        h = h.wrapping_mul(FNV_PRIME_64);
    }
    h
}

/// Hash a slice of strings deterministically using FNV-1a 64-bit.
pub fn fnv1a_lines<'a, I>(lines: I) -> u64
where
    I: IntoIterator<Item = &'a str>,
{
    let mut h = FNV_OFFSET_64;
    for ln in lines {
        h = fnv1a_bytes(ln.as_bytes(), h);
        h = fnv1a_bytes(b"\n", h);
    }
    h
}

/// Prevent FMA contraction on `a * b + c` across architectures (arm64 vs x86_64).
#[inline(never)]
pub fn mul_add_no_fma(a: f64, b: f64, c: f64) -> f64 {
    let prod = std::hint::black_box(a * b);
    prod + c
}

/// Prevent FMA contraction on `a * b`.
#[inline(never)]
pub fn mul_no_fma(a: f64, b: f64) -> f64 {
    std::hint::black_box(a * b)
}

/// Format a 64-bit hash as 16 lowercase hex chars.
pub fn hex64(v: u64) -> String {
    format!("{:016x}", v)
}
