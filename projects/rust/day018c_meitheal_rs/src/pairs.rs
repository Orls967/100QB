use crate::registry::{Registry, DIRECTED_PAIRS, NUM_ENTITIES};

pub const BITMAP_WORDS: usize = (NUM_ENTITIES * NUM_ENTITIES).div_ceil(64);

pub struct WorkerScratch {
    pub visited: Vec<u64>,
    pub supplier_dep: Vec<f64>,
    pub cold_sens: Vec<f64>,
    pub demand_w: Vec<f64>,
    pub eco_id: Vec<usize>,
}

#[derive(Clone, Debug, Default)]
pub struct PairSummary {
    pub expected_pairs: usize,
    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
    pub score_sum: f64,
    pub route_counts: [usize; 6],
}

impl WorkerScratch {
    pub fn new(reg: &Registry) -> Self {
        let mut supplier_dep = Vec::with_capacity(NUM_ENTITIES);
        let mut cold_sens = Vec::with_capacity(NUM_ENTITIES);
        let mut demand_w = Vec::with_capacity(NUM_ENTITIES);
        let mut eco_id = Vec::with_capacity(NUM_ENTITIES);
        for ent in &reg.entities {
            supplier_dep.push(ent.supplier_dep);
            cold_sens.push(ent.cold_sensitivity);
            demand_w.push(ent.demand_weight);
            eco_id.push(ent.ecosystem_id);
        }
        Self {
            visited: vec![0u64; BITMAP_WORDS],
            supplier_dep,
            cold_sens,
            demand_w,
            eco_id,
        }
    }
}

/// Implements SIM-14 core mechanism `evaluate_all_pairs` with zero heap allocations.
pub fn evaluate_all_pairs(
    reg: &Registry,
    ws: &mut WorkerScratch,
    scenario_id: usize,
    hole: Option<(usize, usize)>,
) -> PairSummary {
    ws.visited.fill(0);

    let mut res = PairSummary {
        expected_pairs: DIRECTED_PAIRS,
        ..PairSummary::default()
    };
    let sc_salt = ((scenario_id as u64) + 1).wrapping_mul(0x94d0_49bb_1331_11eb);

    for i in 0..NUM_ENTITIES {
        let ei_dep = ws.supplier_dep[i];
        let ei_cold = ws.cold_sens[i];
        let ei_dw = ws.demand_w[i];
        let ei_eco = ws.eco_id[i];
        let eco_row = &reg.eco_graph[ei_eco];
        let i_salt = ((i as u64) + 1).wrapping_mul(0x9e37_79b9_7f4a_7c15);
        let row_base = i * NUM_ENTITIES;

        for j in 0..NUM_ENTITIES {
            if i == j {
                continue;
            }
            if let Some((hi, hj)) = hole {
                if i == hi && j == hj {
                    continue;
                }
            }

            let idx = row_base + j;
            ws.visited[idx >> 6] |= 1u64 << (idx & 63);
            res.observed_pairs += 1;

            let rel = eco_row[ws.eco_id[j]];
            res.route_counts[rel as usize] += 1;

            let mut z = i_salt
                ^ ((j as u64) + 1).wrapping_mul(0xbf58_476d_1ce4_e5b9)
                ^ sc_salt;
            z = (z ^ (z >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
            z = (z ^ (z >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
            z ^= z >> 31;
            let noise = (((z >> 11) as i64 - 4_503_599_627_370_496) as f64)
                * (1.0 / 4_503_599_627_370_496.0);

            let dep_risk = (ei_dep + ws.supplier_dep[j]) * 0.25;
            let cold_delta = (ei_cold - ws.cold_sens[j]) * 0.14;
            let rel_w = 0.16 + ((rel as u8) as f64) * 0.11;
            let score = (ei_dw * ws.demand_w[j]) * (rel_w + dep_risk + cold_delta) + noise * 0.05;
            res.score_sum += score;
        }
    }

    for i in 0..NUM_ENTITIES {
        let diag = i * NUM_ENTITIES + i;
        if (ws.visited[diag >> 6] & (1u64 << (diag & 63))) != 0 {
            res.self_pairs += 1;
        }
        let row_base = i * NUM_ENTITIES;
        for j in 0..NUM_ENTITIES {
            if i == j {
                continue;
            }
            let idx = row_base + j;
            if (ws.visited[idx >> 6] & (1u64 << (idx & 63))) == 0 {
                res.missing_pairs += 1;
            }
        }
    }

    res
}
