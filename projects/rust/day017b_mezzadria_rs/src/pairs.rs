//! All-pairs directed interaction evaluation (`1,039,380` pairs per scenario)
//! across the 10-district agricultural graph with pre-allocated `1020 x 1020` bitmap.

use crate::registry::{DistrictTopology, NUM_DISTRICTS, NUM_ENTITIES};
use crate::rng::pair_hash_noise;

pub const EXPECTED_PAIRS: usize = NUM_ENTITIES * (NUM_ENTITIES - 1); // 1,039,380
pub const BITMAP_BITS: usize = NUM_ENTITIES * NUM_ENTITIES; // 1,040,400
pub const BITMAP_WORDS: usize = BITMAP_BITS.div_ceil(64); // 16,257

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum AgriPairReason {
    SharedAmendmentRoute = 0,
    RotationComplement = 1,
    DownslopeLeachate = 2,
    CrossDistrict = 3,
    BlockedByHaulDistance = 4,
}

impl AgriPairReason {
    pub fn code(self) -> &'static str {
        match self {
            Self::SharedAmendmentRoute => "shared_amendment_route",
            Self::RotationComplement => "rotation_complement",
            Self::DownslopeLeachate => "downslope_leachate",
            Self::CrossDistrict => "cross_district",
            Self::BlockedByHaulDistance => "blocked_by_haul_distance",
        }
    }
}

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
        self.words[bit >> 6] |= 1u64 << (bit & 63);
    }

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
        let non_diag = (set_total as usize).saturating_sub(self_pairs);
        let missing = EXPECTED_PAIRS.saturating_sub(non_diag);
        (missing, self_pairs)
    }
}

#[derive(Clone, Debug)]
pub struct FlatDistrictGraph {
    pub base_reason: [u8; NUM_DISTRICTS * NUM_DISTRICTS],
    pub weight: [f64; NUM_DISTRICTS * NUM_DISTRICTS],
}

impl FlatDistrictGraph {
    pub fn from_districts(districts: &[DistrictTopology]) -> Self {
        let mut base_reason = [0u8; NUM_DISTRICTS * NUM_DISTRICTS];
        let mut weight = [0.0f64; NUM_DISTRICTS * NUM_DISTRICTS];
        for (di, d) in districts.iter().enumerate() {
            for dj in 0..NUM_DISTRICTS {
                let idx = di * NUM_DISTRICTS + dj;
                let dist = f64::from(d.haul_distance[dj].max(1));
                weight[idx] = if d.haul_connected[dj] {
                    1.0 / dist
                } else {
                    0.04 / dist
                };
                base_reason[idx] = if di == dj {
                    AgriPairReason::SharedAmendmentRoute as u8
                } else if d.downslope_connected[dj] {
                    AgriPairReason::DownslopeLeachate as u8
                } else if d.haul_connected[dj] {
                    AgriPairReason::CrossDistrict as u8
                } else {
                    AgriPairReason::BlockedByHaulDistance as u8
                };
            }
        }
        Self {
            base_reason,
            weight,
        }
    }
}

pub struct AgriPairState<'a> {
    pub entity_district: &'a [u8; NUM_ENTITIES],
    pub entity_soil_n_ratio: &'a [f64; NUM_ENTITIES],
    pub entity_soc_ratio: &'a [f64; NUM_ENTITIES],
    pub entity_leach_exp: &'a [f64; NUM_ENTITIES],
}

#[derive(Clone, Debug, Default)]
pub struct PairAuditResult {
    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
    pub mean_pair_flux: f64,
    pub reason_counts: [u64; 5],
}

/// Core mechanism: `evaluate_all_pairs`
pub fn evaluate_all_pairs(
    pair_seed: u32,
    state: &AgriPairState<'_>,
    graph: &FlatDistrictGraph,
    bitmap: &mut PairBitmap,
    hole_pair: Option<(usize, usize)>,
) -> PairAuditResult {
    bitmap.clear();
    let mut observed = 0usize;
    let mut flux_sum = 0.0f64;
    let mut reason_counts = [0u64; 5];

    for i in 0..NUM_ENTITIES {
        let di = usize::from(state.entity_district[i]);
        let sn_i = state.entity_soil_n_ratio[i];
        let soc_i = state.entity_soc_ratio[i];
        let lch_i = state.entity_leach_exp[i];
        let row_base = di * NUM_DISTRICTS;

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

            let dj = usize::from(state.entity_district[j]);
            let tidx = row_base + dj;
            let w = graph.weight[tidx];
            let r_idx = usize::from(graph.base_reason[tidx]);
            reason_counts[r_idx] += 1;

            let noise = pair_hash_noise(i, j, pair_seed);
            let sn_j = state.entity_soil_n_ratio[j];
            let soc_j = state.entity_soc_ratio[j];
            let lch_j = state.entity_leach_exp[j];

            let flux = ((sn_i * 0.40 + sn_j * 0.25) * (soc_i + soc_j) * 0.5
                - (lch_i - lch_j).abs() * 0.14
                + 0.08 * noise)
                * w;
            flux_sum += flux;
        }
    }

    let (missing_pairs, self_pairs) = bitmap.audit();
    let mean_pair_flux = if observed > 0 {
        flux_sum / (observed as f64)
    } else {
        0.0
    };

    PairAuditResult {
        observed_pairs: observed,
        missing_pairs,
        self_pairs,
        mean_pair_flux,
        reason_counts,
    }
}
