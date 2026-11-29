//! Deterministic SplitMix64 RNG, FNV-1a hashing, and scoped thread-pool map.

pub const FNV_OFFSET: u64 = 14695981039346656037;
pub const FNV_PRIME: u64 = 1099511628211;
pub const MASTER_SEED: u64 = 0x9C4E_28A1_5F73_B019;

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

pub fn normal01(seed: u64) -> f64 {
    let u1 = uniform01(seed).max(1e-12);
    let u2 = uniform01(seed ^ 0x517cc1b727220a95);
    (-2.0 * u1.ln()).sqrt() * (2.0 * std::f64::consts::PI * u2).cos()
}

#[derive(Clone, Copy)]
pub struct CRNShock10h {
    pub catch_mult: f64,
    pub temp_shift_c: f64,
    pub demand_mult: f64,
}

pub fn sample_crn_shock(sentinel_idx: usize, rep: usize) -> CRNShock10h {
    let base = derive_seed(53, (sentinel_idx as u64) * 10000 + (rep as u64));
    CRNShock10h {
        catch_mult: (1.0 + 0.14 * normal01(base + 1)).clamp(0.55, 1.65),
        temp_shift_c: (1.6 * normal01(base + 2)).clamp(-4.5, 4.5),
        demand_mult: (1.0 + 0.12 * normal01(base + 3)).clamp(0.60, 1.55),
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
