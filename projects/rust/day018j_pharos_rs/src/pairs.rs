use crate::registry::{EntitySpec, Registry, DIRECTED_PAIRS, NUM_ENTITIES};
use crate::rng::pair_hash_noise;
use crate::sensing::NetworkState;

pub const BITMAP_WORDS: usize = (NUM_ENTITIES * NUM_ENTITIES).div_ceil(64);

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum PairRouteReason {
    SharedRelay = 0,
    InterpolationNeighbor = 1,
    AssimilationLink = 2,
    RepairRoute = 3,
    WarningDependency = 4,
    NoProcessRoute = 5,
}

impl PairRouteReason {
    pub fn as_str(self) -> &'static str {
        match self {
            Self::SharedRelay => "shared_relay",
            Self::InterpolationNeighbor => "interpolation_neighbor",
            Self::AssimilationLink => "assimilation_link",
            Self::RepairRoute => "repair_route",
            Self::WarningDependency => "warning_dependency",
            Self::NoProcessRoute => "no_process_route",
        }
    }
}

pub struct WorkerScratch {
    pub bitmap: Vec<u64>,
    pub net_state: NetworkState,
}

impl WorkerScratch {
    pub fn new() -> Self {
        Self {
            bitmap: vec![0u64; BITMAP_WORDS],
            net_state: NetworkState::new(),
        }
    }

    pub fn clear_bitmap(&mut self) {
        self.bitmap.fill(0);
    }

    #[inline]
    pub fn set_pair(&mut self, i: usize, j: usize) {
        let idx = i * NUM_ENTITIES + j;
        self.bitmap[idx >> 6] |= 1u64 << (idx & 63);
    }

    #[inline]
    pub fn has_pair(&self, i: usize, j: usize) -> bool {
        let idx = i * NUM_ENTITIES + j;
        (self.bitmap[idx >> 6] & (1u64 << (idx & 63))) != 0
    }
}

impl Default for WorkerScratch {
    fn default() -> Self {
        Self::new()
    }
}

pub struct AllPairsResult {
    pub expected_pairs: usize,
    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
    pub total_flux_index: f64,
    pub route_counts: [usize; 6],
}

pub fn classify_pair_route(a: &EntitySpec, b: &EntitySpec) -> PairRouteReason {
    if a.ecosystem_id == b.ecosystem_id {
        PairRouteReason::SharedRelay
    } else if a.neighbor_eco == b.ecosystem_id || a.cluster_id == b.cluster_id {
        PairRouteReason::InterpolationNeighbor
    } else if a.downstream_eco == b.ecosystem_id {
        PairRouteReason::AssimilationLink
    } else if a.ecosystem_id == 13 || b.ecosystem_id == 13 {
        PairRouteReason::RepairRoute
    } else if a.ecosystem_id == 20 || b.ecosystem_id == 20 {
        PairRouteReason::WarningDependency
    } else {
        PairRouteReason::NoProcessRoute
    }
}

#[inline]
pub fn pair_interaction_score(
    a: &EntitySpec,
    b: &EntitySpec,
    reason: PairRouteReason,
    scenario_id: usize,
) -> f64 {
    let base = a.obs_rate_mult * 0.42
        + b.skill_weight * 0.36
        + (a.noise_sigma - b.noise_sigma).abs() * 0.25
        + b.bw_cost_per_obs * 0.12;
    let rw = match reason {
        PairRouteReason::SharedRelay => 1.25,
        PairRouteReason::InterpolationNeighbor => 1.35,
        PairRouteReason::AssimilationLink => 1.15,
        PairRouteReason::RepairRoute => 0.95,
        PairRouteReason::WarningDependency => 0.85,
        PairRouteReason::NoProcessRoute => 0.15,
    };
    let noise = pair_hash_noise(a.id, b.id, scenario_id) * 0.08;
    base * rw + noise
}

pub fn evaluate_all_pairs(
    entities: &[EntitySpec],
    _reg: &Registry,
    scenario_id: usize,
    scratch: &mut WorkerScratch,
    inject_hole: Option<(usize, usize)>,
) -> AllPairsResult {
    scratch.clear_bitmap();
    let mut observed_pairs = 0usize;
    let mut total_flux_index = 0.0_f64;
    let mut route_counts = [0usize; 6];

    for i in 0..NUM_ENTITIES {
        let a = &entities[i];
        for (j, b) in entities.iter().enumerate().take(NUM_ENTITIES) {
            if i == j {
                continue;
            }
            if let Some((hi, hj)) = inject_hole {
                if i == hi && j == hj {
                    continue;
                }
            }
            let reason = classify_pair_route(a, b);
            let score = pair_interaction_score(a, b, reason, scenario_id);
            total_flux_index += score;
            route_counts[reason as usize] += 1;
            scratch.set_pair(i, j);
            observed_pairs += 1;
        }
    }

    let mut missing_pairs = 0usize;
    let mut self_pairs = 0usize;
    for i in 0..NUM_ENTITIES {
        if scratch.has_pair(i, i) {
            self_pairs += 1;
        }
        for j in 0..NUM_ENTITIES {
            if i != j && !scratch.has_pair(i, j) {
                missing_pairs += 1;
            }
        }
    }

    AllPairsResult {
        expected_pairs: DIRECTED_PAIRS,
        observed_pairs,
        missing_pairs,
        self_pairs,
        total_flux_index,
        route_counts,
    }
}
