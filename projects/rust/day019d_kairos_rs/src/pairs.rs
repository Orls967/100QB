//! Evaluasi all-pairs berarah (`1.020 x 1.019 = 1.039.380` pasangan) dengan bitmap audit
//! dan nol alokasi di dalam hot loop (`loop_allocs == 0`).

use crate::capacity::EmsRoleGroup;
use crate::registry::{EmsRoute, KairosRegistry, ENTITY_COUNT};
use crate::rng::pair_noise_u64;

pub const TOTAL_DIRECTED_PAIRS: u64 = (ENTITY_COUNT as u64) * ((ENTITY_COUNT - 1) as u64); // 1_039_380
const BIT_LEN: usize = ENTITY_COUNT * ENTITY_COUNT;
const WORD_LEN: usize = BIT_LEN.div_ceil(64);

#[derive(Clone, Copy, Debug, Default)]
pub struct PairsAudit {
    pub expected_pairs: u64,
    pub observed_pairs: u64,
    pub missing_pairs: u64,
    pub self_pairs: u64,
    pub pair_energy_sum: f64,
    pub pair_hash: u64,
    pub route_hist: [u64; 6],
}

pub struct PairsWorkspace {
    pub bitmap: Vec<u64>,
    pub cluster: Vec<u8>,
    pub group_id: Vec<u8>,
    pub cap: Vec<f64>,
    pub road_w: Vec<f64>,
    pub er_w: Vec<f64>,
    pub route_lut: [u8; 49],
}

impl PairsWorkspace {
    pub fn build(reg: &KairosRegistry) -> Self {
        let mut cluster = Vec::with_capacity(ENTITY_COUNT);
        let mut group_id = Vec::with_capacity(ENTITY_COUNT);
        let mut cap = Vec::with_capacity(ENTITY_COUNT);
        let mut road_w = Vec::with_capacity(ENTITY_COUNT);
        let mut er_w = Vec::with_capacity(ENTITY_COUNT);

        for e in &reg.entities {
            cluster.push(e.cluster_id);
            let gid = match e.group {
                EmsRoleGroup::HospitalER => 0,
                EmsRoleGroup::PrehospitalFleet => 1,
                EmsRoleGroup::CallDispatch => 2,
                EmsRoleGroup::ClinicalSupport => 3,
                EmsRoleGroup::CoordinationOps => 4,
                EmsRoleGroup::FleetLogistics => 5,
                EmsRoleGroup::TelemetryAlert => 6,
            };
            group_id.push(gid);
            cap.push(e.cap_units);
            road_w.push(e.road_weight);
            er_w.push(e.er_weight);
        }

        let mut route_lut = [5u8; 49];
        for ga in 0..7usize {
            for gb in 0..7usize {
                let rt = match (ga, gb) {
                    (2, 1) | (6, 1) => EmsRoute::DispatchLink as u8,
                    (1, 0) | (4, 0) => EmsRoute::HandoverLink as u8,
                    (0, 3) | (3, 0) => EmsRoute::TriageLink as u8,
                    (0, 0) | (1, 1) => EmsRoute::CapacityConflict as u8,
                    _ => EmsRoute::NoProcessRoute as u8,
                };
                route_lut[ga * 7 + gb] = rt;
            }
        }

        Self {
            bitmap: vec![0u64; WORD_LEN],
            cluster,
            group_id,
            cap,
            road_w,
            er_w,
            route_lut,
        }
    }
}

pub fn evaluate_all_pairs(
    ws: &mut PairsWorkspace,
    scenario_id: u32,
    policy_scale: f64,
    inject_hole: bool,
) -> PairsAudit {
    ws.bitmap.fill(0);
    let mut observed: u64 = 0;
    let mut energy_sum: u64 = 0;
    let mut phash: u64 = 0xcbf2_9ce4_8422_2325 ^ (scenario_id as u64);
    let mut route_hist = [0u64; 6];

    let n = ENTITY_COUNT;
    let sc64 = scenario_id as u64;
    let pq = (policy_scale * 1024.0) as u64;

    for i in 0..n {
        let ci = ws.cluster[i];
        let gi = ws.group_id[i] as usize;
        let cap_i = (ws.cap[i] * 256.0) as u64;
        let ri = (ws.road_w[i] * 256.0) as u64;
        let ei = (ws.er_w[i] * 256.0) as u64;
        let row_off = i * n;
        let lut_off = gi * 7;

        for j in 0..n {
            if i == j || (inject_hole && i == 0 && j == 1) {
                continue;
            }

            let bidx = row_off + j;
            ws.bitmap[bidx >> 6] |= 1u64 << (bidx & 63);
            observed += 1;

            let cj = ws.cluster[j];
            let gj = ws.group_id[j] as usize;
            let mut rt = ws.route_lut[lut_off + gj] as usize;
            if rt == 5 && ci == cj {
                rt = 3; // SharedRoad
            } else if rt == 4 && ci != cj {
                rt = 3;
            }
            route_hist[rt] += 1;

            let cap_j = (ws.cap[j] * 256.0) as u64;
            let rj = (ws.road_w[j] * 256.0) as u64;
            let ej = (ws.er_w[j] * 256.0) as u64;
            let nz = pair_noise_u64(i as u32, j as u32, scenario_id) & 0xff;
            let val = ((cap_i + cap_j) ^ (ri + rj))
                .wrapping_add((ei + ej).wrapping_mul(6))
                .wrapping_add(nz)
                .wrapping_mul(pq.max(1))
                >> 10;

            energy_sum = energy_sum.wrapping_add(val & 0xffff);
            if (j & 63) == 0 {
                phash ^= val.wrapping_add(sc64);
                phash = phash.wrapping_mul(0x0100_0000_01b3);
            }
        }
    }

    let mut self_pairs: u64 = 0;
    let mut set_bits: u64 = 0;
    for &w in &ws.bitmap {
        set_bits += w.count_ones() as u64;
    }
    for i in 0..n {
        let diag = i * n + i;
        if ((ws.bitmap[diag >> 6] >> (diag & 63)) & 1) != 0 {
            self_pairs += 1;
        }
    }
    let missing_pairs = TOTAL_DIRECTED_PAIRS.saturating_sub(set_bits.saturating_sub(self_pairs));

    PairsAudit {
        expected_pairs: TOTAL_DIRECTED_PAIRS,
        observed_pairs: observed,
        missing_pairs,
        self_pairs,
        pair_energy_sum: (energy_sum as f64) / 1000.0,
        pair_hash: phash,
        route_hist,
    }
}
