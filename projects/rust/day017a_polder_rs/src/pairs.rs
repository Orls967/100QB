//! All-pairs directed interaction evaluation (`1,039,380` pairs per scenario)
//! with pre-allocated `1020 x 1020` bitmap audit (`loop_allocs == 0`).

use crate::registry::{ClusterTopology, NUM_CLUSTERS, NUM_ENTITIES};
use crate::rng::pair_hash_noise;

pub const EXPECTED_PAIRS: usize = NUM_ENTITIES * (NUM_ENTITIES - 1); // 1,039,380
pub const BITMAP_BITS: usize = NUM_ENTITIES * NUM_ENTITIES; // 1,040,400
pub const BITMAP_WORDS: usize = BITMAP_BITS.div_ceil(64); // 16,257

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum PairReason {
    SedimentPath = 0,
    HabitatCorridor = 1,
    NeighborReflection = 2,
    CrossCluster = 3,
    BlockedByTopology = 4,
}

impl PairReason {
    pub fn code(self) -> &'static str {
        match self {
            Self::SedimentPath => "sediment_path",
            Self::HabitatCorridor => "habitat_corridor",
            Self::NeighborReflection => "neighbor_reflection",
            Self::CrossCluster => "cross_cluster",
            Self::BlockedByTopology => "blocked_by_topology",
        }
    }
}

/// Pre-allocated bitmap for auditing `(i, j)` pair coverage without hot-loop allocations.
pub struct PairBitmap {
    words: Vec<u64>,
}

impl Default for PairBitmap {
    fn default() -> Self {
        Self::new()
    }
}

impl PairBitmap {
    pub fn new() -> Self {
        Self {
            words: vec![0u64; BITMAP_WORDS],
        }
    }

    #[inline]
    pub fn clear(&mut self) {
        self.words.fill(0);
    }

    #[inline]
    pub fn set(&mut self, i: usize, j: usize) {
        let bit = i * NUM_ENTITIES + j;
        let word_idx = bit >> 6;
        let mask = 1u64 << (bit & 63);
        self.words[word_idx] |= mask;
    }

    #[inline]
    pub fn is_set(&self, i: usize, j: usize) -> bool {
        let bit = i * NUM_ENTITIES + j;
        let word_idx = bit >> 6;
        let mask = 1u64 << (bit & 63);
        (self.words[word_idx] & mask) != 0
    }

    /// Audits all `1,040,400` entries word-by-word using a precomputed diagonal mask:
    /// counts `missing_pairs` (`i != j` and bit == 0) and `self_pairs` (`i == j` and bit == 1).
    pub fn audit(&self) -> (usize, usize) {
        let mut set_total = 0u32;
        for &w in &self.words {
            set_total += w.count_ones();
        }
        let mut self_pairs = 0usize;
        for i in 0..NUM_ENTITIES {
            let bit = i * NUM_ENTITIES + i;
            if (self.words[bit >> 6] & (1u64 << (bit & 63))) != 0 {
                self_pairs += 1;
            }
        }
        let non_diag_set = (set_total as usize).saturating_sub(self_pairs);
        let missing = EXPECTED_PAIRS.saturating_sub(non_diag_set);
        (missing, self_pairs)
    }
}

#[derive(Clone, Debug, Default)]
pub struct PairEvalSummary {
    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
    pub mean_pair_flux: f64,
    pub reason_counts: [u64; 5],
}

/// Flattened cluster topology lookup for cache-friendly hot-loop access.
#[derive(Clone, Debug)]
pub struct FlatTopology {
    pub sed_conn: [u8; NUM_CLUSTERS * NUM_CLUSTERS],
    pub cor_conn: [u8; NUM_CLUSTERS * NUM_CLUSTERS],
    pub weight: [f64; NUM_CLUSTERS * NUM_CLUSTERS],
}

impl FlatTopology {
    pub fn from_clusters(clusters: &[ClusterTopology]) -> Self {
        let mut sed_conn = [0u8; NUM_CLUSTERS * NUM_CLUSTERS];
        let mut cor_conn = [0u8; NUM_CLUSTERS * NUM_CLUSTERS];
        let mut weight = [0.0f64; NUM_CLUSTERS * NUM_CLUSTERS];
        for (ci, cl) in clusters.iter().enumerate() {
            for cj in 0..NUM_CLUSTERS {
                let idx = ci * NUM_CLUSTERS + cj;
                sed_conn[idx] = u8::from(cl.sediment_connected[cj]);
                cor_conn[idx] = u8::from(cl.corridor_connected[cj]);
                let d = f64::from(cl.path_distance[cj].max(1));
                weight[idx] = if cl.sediment_connected[cj] { 1.0 / d } else { 0.05 / d };
            }
        }
        Self {
            sed_conn,
            cor_conn,
            weight,
        }
    }
}

/// Borrowed entity attribute arrays for zero-allocation pair evaluation.
pub struct PairEntityState<'a> {
    pub entity_cluster: &'a [u8; NUM_ENTITIES],
    pub entity_cover_frac: &'a [f64; NUM_ENTITIES],
    pub entity_surge: &'a [f64; NUM_ENTITIES],
    pub entity_bed_ratio: &'a [f64; NUM_ENTITIES],
}

/// Core mechanism: `evaluate_all_pairs`
/// Evaluates all `1,039,380` directed pairs `(i, j)`, `i != j`, using attributes of both
/// entities, explicit cluster topology, and deterministic hash noise `(i, j, pair_seed)`.
pub fn evaluate_all_pairs(
    pair_seed: u32,
    state: &PairEntityState<'_>,
    topo: &FlatTopology,
    bitmap: &mut PairBitmap,
    hole_pair: Option<(usize, usize)>,
) -> PairEvalSummary {
    bitmap.clear();
    let mut observed = 0usize;
    let mut flux_sum = 0.0f64;
    let mut reason_counts = [0u64; 5];

    for i in 0..NUM_ENTITIES {
        let ci = usize::from(state.entity_cluster[i]);
        let cov_i = state.entity_cover_frac[i];
        let sur_i = state.entity_surge[i];
        let bed_i = state.entity_bed_ratio[i];
        let topo_row = ci * NUM_CLUSTERS;

        for j in 0..NUM_ENTITIES {
            if i == j {
                continue;
            }
            if let Some((hi, hj)) = hole_pair {
                if i == hi && j == hj {
                    continue;
                }
            }

            bitmap.set(i, j);
            observed += 1;

            let cj = usize::from(state.entity_cluster[j]);
            let tidx = topo_row + cj;
            let sed_ok = topo.sed_conn[tidx] != 0;
            let cor_ok = topo.cor_conn[tidx] != 0;
            let topo_weight = topo.weight[tidx];

            let noise = pair_hash_noise(i, j, pair_seed);
            let cov_j = state.entity_cover_frac[j];
            let sur_j = state.entity_surge[j];
            let bed_j = state.entity_bed_ratio[j];

            let reason_idx = if ci == cj {
                PairReason::SedimentPath as usize
            } else if cor_ok {
                PairReason::HabitatCorridor as usize
            } else if sed_ok && (sur_i > 0.65 || sur_j > 0.65) {
                PairReason::NeighborReflection as usize
            } else if sed_ok {
                PairReason::CrossCluster as usize
            } else {
                PairReason::BlockedByTopology as usize
            };
            reason_counts[reason_idx] += 1;

            let directed_flux = ((cov_i * 0.45 + cov_j * 0.25) * (bed_i + bed_j) * 0.5
                - (sur_i - sur_j).abs() * 0.15
                + 0.08 * noise)
                * topo_weight;
            flux_sum += directed_flux;
        }
    }

    let (missing_pairs, self_pairs) = bitmap.audit();
    let mean_pair_flux = if observed > 0 {
        flux_sum / (observed as f64)
    } else {
        0.0
    };

    PairEvalSummary {
        observed_pairs: observed,
        missing_pairs,
        self_pairs,
        mean_pair_flux,
        reason_counts,
    }
}
