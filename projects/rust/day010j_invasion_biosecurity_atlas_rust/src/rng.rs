//! Deterministic SplitMix64 + Xoshiro256++ RNG, FNV-1a hashing, and thread pool.

pub const MASTER_SEED: u64 = 2026112902;
pub const FNV_OFFSET: u64 = 14695981039346656037;
pub const FNV_PRIME: u64 = 1099511628211;

pub fn splitmix64(mut z: u64) -> u64 {
    z = (z ^ (z >> 30)).wrapping_mul(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)).wrapping_mul(0x94D049BB133111EB);
    z ^ (z >> 31)
}

#[derive(Clone, Copy)]
pub struct Xoshiro256pp {
    pub s: [u64; 4],
}

impl Xoshiro256pp {
    pub fn new(seed: u64) -> Self {
        let mut s = [0u64; 4];
        let mut st = seed;
        for slot in &mut s {
            st = st.wrapping_add(0x9E3779B97F4A7C15);
            *slot = splitmix64(st);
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

    pub fn next_bp(&mut self) -> i64 {
        ((self.next_u64() >> 11) % 10000) as i64
    }

    pub fn next_range(&mut self, lo: i64, hi: i64) -> i64 {
        if hi <= lo {
            return lo;
        }
        let span = (hi - lo + 1) as u64;
        lo + ((self.next_u64() >> 11) % span) as i64
    }
}

pub fn fnv1a_bytes(data: &[u8], mut h: u64) -> u64 {
    for &b in data {
        h ^= b as u64;
        h = h.wrapping_mul(FNV_PRIME);
    }
    h
}

pub fn fnv1a_u32pair(a: u32, b: u32) -> u64 {
    let buf = [
        a as u8,
        (a >> 8) as u8,
        (a >> 16) as u8,
        (a >> 24) as u8,
        b as u8,
        (b >> 8) as u8,
        (b >> 16) as u8,
        (b >> 24) as u8,
    ];
    fnv1a_bytes(&buf, FNV_OFFSET)
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct CRNShock {
    pub intro_mult_fp: i64,
    pub spread_mult_fp: i64,
    pub detect_shift_fp: i64,
    pub seed: u64,
}

pub fn sample_crn_shock(sentinel_id: usize, rep: usize) -> CRNShock {
    let seed = splitmix64(MASTER_SEED ^ fnv1a_u32pair(sentinel_id as u32, rep as u32));
    let mut rng = Xoshiro256pp::new(seed);
    let intro_mult_fp = 8000 + rng.next_range(0, 4000);
    let spread_mult_fp = 8500 + rng.next_range(0, 3000);
    let detect_shift_fp = -1000 + rng.next_range(0, 2000);
    CRNShock {
        intro_mult_fp,
        spread_mult_fp,
        detect_shift_fp,
        seed,
    }
}

pub fn parallel_map<T, R, F>(items: &[T], workers: usize, f: F) -> Vec<R>
where
    T: Sync,
    R: Send,
    F: Fn(&T) -> R + Sync,
{
    let n = items.len();
    if n == 0 {
        return Vec::new();
    }
    let w = workers.max(1).min(n);
    if w == 1 {
        return items.iter().map(&f).collect();
    }
    let mut chunks: Vec<Vec<R>> = Vec::with_capacity(w);
    std::thread::scope(|s| {
        let mut handles = Vec::with_capacity(w);
        for tid in 0..w {
            let start = tid * n / w;
            let end = (tid + 1) * n / w;
            let slice = &items[start..end];
            let f_ref = &f;
            handles.push(s.spawn(move || {
                let mut local = Vec::with_capacity(slice.len());
                for item in slice {
                    local.push(f_ref(item));
                }
                local
            }));
        }
        for h in handles {
            chunks.push(h.join().expect("worker panicked"));
        }
    });
    let mut out = Vec::with_capacity(n);
    for c in chunks {
        out.extend(c);
    }
    out
}
