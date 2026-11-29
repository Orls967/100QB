use std::thread;

pub const MASTER_SEED: u64 = 2026112904;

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
        self.state = self.state.wrapping_add(0x9E37_79B9_7F4A_7C15);
        let mut z = self.state;
        z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
        z ^ (z >> 31)
    }

    #[inline]
    pub fn next_f64(&mut self) -> f64 {
        let v = self.next_u64() >> 11;
        (v as f64) * (1.0 / ((1u64 << 53) as f64))
    }

    #[inline]
    pub fn rand_normal(&mut self) -> f64 {
        let u1 = self.next_f64().max(1e-15);
        let u2 = self.next_f64();
        (-2.0 * u1.ln()).sqrt() * (2.0 * std::f64::consts::PI * u2).cos()
    }
}

#[inline]
pub fn mix64(mut x: u64) -> u64 {
    x ^= x >> 30;
    x = x.wrapping_mul(0xBF58_476D_1CE4_E5B9);
    x ^= x >> 27;
    x = x.wrapping_mul(0x94D0_49BB_1331_11EB);
    x ^ (x >> 31)
}

#[inline]
pub fn derive_seed(stage_num: u64, task_id: u64) -> u64 {
    mix64(
        MASTER_SEED
            ^ stage_num.wrapping_mul(0x9E37_79B9_7F4A_7C15)
            ^ task_id.wrapping_mul(0xBF58_476D_1CE4_E5B9),
    )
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
    let w = workers.clamp(1, 16).min(n);
    if w <= 1 {
        return items.iter().map(f).collect();
    }

    let chunk = (n + w - 1) / w;
    let f_ref = &f;
    let mut chunk_results: Vec<(usize, Vec<R>)> = thread::scope(|s| {
        let mut handles = Vec::with_capacity(w);
        for (cid, slice) in items.chunks(chunk).enumerate() {
            handles.push(s.spawn(move || {
                let mut out = Vec::with_capacity(slice.len());
                for item in slice {
                    out.push(f_ref(item));
                }
                (cid, out)
            }));
        }
        handles
            .into_iter()
            .map(|h| h.join().expect("worker thread panicked"))
            .collect()
    });
    chunk_results.sort_by_key(|(cid, _)| *cid);
    let mut flat = Vec::with_capacity(n);
    for (_, mut part) in chunk_results {
        flat.append(&mut part);
    }
    flat
}
