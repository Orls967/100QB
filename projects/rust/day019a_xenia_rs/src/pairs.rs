//! Evaluasi all-pairs berarah (`1.020 x 1.019 = 1.039.380` pasangan) dengan bitmap audit
//! dan nol alokasi di dalam hot loop (`loop_allocs == 0`).

use crate::ecosystems::EcoDomain;
use crate::registry::{Registry, RouteKind, NUM_ENTITIES};
use crate::rng::hash_pair_noise;

pub const EXPECTED_PAIRS: u64 = (NUM_ENTITIES as u64) * ((NUM_ENTITIES - 1) as u64); // 1_039_380
const BITMAP_BITS: usize = NUM_ENTITIES * NUM_ENTITIES;
const BITMAP_WORDS: usize = BITMAP_BITS.div_ceil(64);

#[derive(Clone, Copy, Debug, Default)]
pub struct PairAuditResult {
    pub expected_pairs: u64,
    pub observed_pairs: u64,
    pub missing_pairs: u64,
    pub self_pairs: u64,
    pub pair_energy_sum: f64,
    pub pair_hash: u64,
    pub route_counts: [u64; 6],
}

pub struct PairScratch {
    pub bitmap: Vec<u64>,
    pub cluster: Vec<u8>,
    pub domain_code: Vec<u8>,
    pub cap: Vec<f64>,
    pub lang_band: Vec<u8>,
    pub skill: Vec<f64>,
    pub route_lut: [u8; 49],
}

impl PairScratch {
    pub fn from_registry(reg: &Registry) -> Self {
        let mut cluster = Vec::with_capacity(NUM_ENTITIES);
        let mut domain_code = Vec::with_capacity(NUM_ENTITIES);
        let mut cap = Vec::with_capacity(NUM_ENTITIES);
        let mut lang_band = Vec::with_capacity(NUM_ENTITIES);
        let mut skill = Vec::with_capacity(NUM_ENTITIES);

        for e in &reg.entities {
            cluster.push(e.cluster_id);
            let d = match e.domain {
                EcoDomain::Reception => 0,
                EcoDomain::Housing => 1,
                EcoDomain::Language => 2,
                EcoDomain::Schooling => 3,
                EcoDomain::Sponsorship => 4,
                EcoDomain::Employment => 5,
                EcoDomain::Support => 6,
            };
            domain_code.push(d);
            cap.push(e.capacity_units);
            lang_band.push(e.language_band);
            skill.push(e.skill_level);
        }

        // Precompute route lookup table: (da * 7 + db) -> RouteKind index
        let mut route_lut = [5u8; 49]; // default NoProcessRoute (5)
        for da in 0..7usize {
            for db in 0..7usize {
                let rk = match (da, db) {
                    (0, 1) | (1, 4) | (4, 1) => RouteKind::HousingRoute as u8,
                    (0, 2) | (2, 3) | (4, 2) => RouteKind::LanguageRoute as u8,
                    (2, 5) | (5, 6) | (6, 5) => RouteKind::JobRoute as u8,
                    (1, 1) | (5, 5) => RouteKind::CapacityConflict as u8,
                    _ => RouteKind::NoProcessRoute as u8,
                };
                route_lut[da * 7 + db] = rk;
            }
        }

        Self {
            bitmap: vec![0u64; BITMAP_WORDS],
            cluster,
            domain_code,
            cap,
            lang_band,
            skill,
            route_lut,
        }
    }

    #[inline]
    pub fn clear_bitmap(&mut self) {
        self.bitmap.fill(0);
    }
}

pub fn evaluate_all_pairs(
    scratch: &mut PairScratch,
    scenario_id: u32,
    policy_scale: f64,
    inject_hole: bool,
) -> PairAuditResult {
    scratch.clear_bitmap();

    let mut observed: u64 = 0;
    let mut energy_accum: u64 = 0;
    let mut pair_hash: u64 = 0xcbf2_9ce4_8422_2325 ^ (scenario_id as u64);
    let mut route_counts = [0u64; 6];

    let n = NUM_ENTITIES;
    let sc_u64 = scenario_id as u64;
    let pol_q = (policy_scale * 1024.0) as u64;

    for i in 0..n {
        let ci = scratch.cluster[i];
        let di = scratch.domain_code[i] as usize;
        let cap_i = (scratch.cap[i] * 256.0) as u64;
        let li = scratch.lang_band[i];
        let si = (scratch.skill[i] * 256.0) as u64;
        let row_base = i * n;
        let lut_base = di * 7;

        for j in 0..n {
            if i == j {
                continue;
            }
            if inject_hole && i == 0 && j == 1 {
                continue;
            }

            let bit_idx = row_base + j;
            scratch.bitmap[bit_idx >> 6] |= 1u64 << (bit_idx & 63);
            observed += 1;

            let cj = scratch.cluster[j];
            let dj = scratch.domain_code[j] as usize;
            let mut rk = scratch.route_lut[lut_base + dj] as usize;
            if rk == 5 && ci == cj {
                rk = 3; // SharedCluster
            } else if rk == 4 && ci != cj {
                rk = 3; // SharedCluster/cross-cluster non-conflict
            }
            route_counts[rk] += 1;

            let cap_j = (scratch.cap[j] * 256.0) as u64;
            let lj = scratch.lang_band[j];
            let sj = (scratch.skill[j] * 256.0) as u64;
            let lang_diff = li.abs_diff(lj) as u64;

            let noise = hash_pair_noise(i as u32, j as u32, scenario_id) & 0xff;
            let interaction = ((cap_i + cap_j) ^ (si + sj))
                .wrapping_add(lang_diff.wrapping_mul(17))
                .wrapping_add(noise)
                .wrapping_mul(pol_q.max(1))
                >> 10;

            energy_accum = energy_accum.wrapping_add(interaction & 0xffff);
            if (j & 63) == 0 {
                pair_hash ^= interaction.wrapping_add(sc_u64);
                pair_hash = pair_hash.wrapping_mul(0x0100_0000_01b3);
            }
        }
    }

    // Audit bitmap: hitung self_pairs dan missing_pairs
    let mut self_pairs: u64 = 0;
    let mut total_set_bits: u64 = 0;
    for &w in &scratch.bitmap {
        total_set_bits += w.count_ones() as u64;
    }
    for i in 0..n {
        let diag = i * n + i;
        if ((scratch.bitmap[diag >> 6] >> (diag & 63)) & 1) != 0 {
            self_pairs += 1;
        }
    }
    let non_diag_set = total_set_bits.saturating_sub(self_pairs);
    let missing_pairs = EXPECTED_PAIRS.saturating_sub(non_diag_set);

    PairAuditResult {
        expected_pairs: EXPECTED_PAIRS,
        observed_pairs: observed,
        missing_pairs,
        self_pairs,
        pair_energy_sum: (energy_accum as f64) / 1000.0,
        pair_hash,
        route_counts,
    }
}
