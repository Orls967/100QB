//! Deterministic SplitMix64 RNG, FNV-1a hashing, and scoped thread-pool map.

pub const FNV_OFFSET: u64 = 14695981039346656037;
pub const FNV_PRIME: u64 = 1099511628211;
pub const MASTER_SEED: u64 = 0x7A2F_91D4_C3B8_5E07;

pub fn fnv1a_bytes(bytes: &[u8], mut h: u64) -> u64 {
    for &b in bytes {
        h ^= b as u64;
        h = h.wrapping_mul(FNV_PRIME);
    }
    h
}

pub fn splitmix64(x: u64) -> u64 {
    let mut z = x.wrapping_add(0x9e3779b97f4a7c15);
    z = (z ^ (z >> 30)).wrapping_mul(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)).wrapping_mul(0x94d049bb133111eb);
    z ^ (z >> 31)
}

pub fn derive_seed(stage_id: u64, item_id: u64) -> u64 {
    splitmix64(MASTER_SEED ^ stage_id.wrapping_mul(0x9e3779b97f4a7c15) ^ item_id)
}

pub fn uniform01(seed: u64) -> f64 {
    ((splitmix64(seed) >> 11) as f64) / ((1u64 << 53) as f64)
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
    if workers <= 1 || n == 1 {
        return items.iter().map(&f).collect();
    }
    let w = workers.min(n);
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
