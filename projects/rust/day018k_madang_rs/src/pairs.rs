use crate::registry::{Registry, NUM_CLUSTERS, NUM_ENTITIES};
use crate::rng::pair_hash_noise;

pub struct WorkerScratch {
    pub pair_bitmap: Vec<u64>,
    pub waiting_cases: [i64; NUM_CLUSTERS],
    pub ref_queue_sev: [i64; NUM_CLUSTERS],
    pub ref_queue_mild: [i64; NUM_CLUSTERS],
}

impl Default for WorkerScratch {
    fn default() -> Self {
        Self::new()
    }
}

impl WorkerScratch {
    pub fn new() -> Self {
        let total_bits = NUM_ENTITIES * NUM_ENTITIES;
        let words = total_bits.div_ceil(64);
        Self {
            pair_bitmap: vec![0u64; words],
            waiting_cases: [0; NUM_CLUSTERS],
            ref_queue_sev: [0; NUM_CLUSTERS],
            ref_queue_mild: [0; NUM_CLUSTERS],
        }
    }

    pub fn clear_bitmap(&mut self) {
        self.pair_bitmap.fill(0);
    }

    pub fn mark_pair(&mut self, i: usize, j: usize) {
        let bit_idx = i * NUM_ENTITIES + j;
        self.pair_bitmap[bit_idx >> 6] |= 1u64 << (bit_idx & 63);
    }

    pub fn is_marked(&self, i: usize, j: usize) -> bool {
        let bit_idx = i * NUM_ENTITIES + j;
        (self.pair_bitmap[bit_idx >> 6] & (1u64 << (bit_idx & 63))) != 0
    }
}

#[derive(Clone, Debug)]
pub struct AllPairsResult {
    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
    pub pair_flux_index: f64,
    pub no_route_count: usize,
    pub shared_link_count: usize,
    pub referral_route_count: usize,
}

pub fn evaluate_all_pairs(
    reg: &Registry,
    scenario_id: usize,
    scratch: &mut WorkerScratch,
    skip_hole: Option<(usize, usize)>,
) -> AllPairsResult {
    scratch.clear_bitmap();
    let n = reg.entities.len();
    let mut observed = 0usize;
    let mut flux_acc = 0.0_f64;
    let mut no_route = 0usize;
    let mut shared_link = 0usize;
    let mut referral_route = 0usize;

    for i in 0..n {
        let ei = &reg.entities[i];
        for j in 0..n {
            if i == j {
                continue;
            }
            if let Some((hi, hj)) = skip_hole {
                if i == hi && j == hj {
                    continue;
                }
            }
            let ej = &reg.entities[j];
            observed += 1;
            scratch.mark_pair(i, j);

            let same_cluster = ei.cluster_id == ej.cluster_id;
            let is_ref = ei.service_tier == 0 && ej.service_tier == 2;
            if same_cluster {
                shared_link += 1;
            } else if is_ref {
                referral_route += 1;
            } else {
                no_route += 1;
            }

            let noise = pair_hash_noise(i, j, scenario_id);
            let w = (ei.base_capacity + ej.base_capacity) * 0.5
                - (ei.latency_penalty + ej.road_exposure) * 0.25
                + 0.05 * noise;
            flux_acc += w;
        }
    }

    let mut missing = 0usize;
    let mut self_p = 0usize;
    for i in 0..n {
        if scratch.is_marked(i, i) {
            self_p += 1;
        }
        for j in 0..n {
            if i != j && !scratch.is_marked(i, j) {
                missing += 1;
            }
        }
    }

    AllPairsResult {
        observed_pairs: observed,
        missing_pairs: missing,
        self_pairs: self_p,
        pair_flux_index: flux_acc / (observed.max(1) as f64),
        no_route_count: no_route,
        shared_link_count: shared_link,
        referral_route_count: referral_route,
    }
}
