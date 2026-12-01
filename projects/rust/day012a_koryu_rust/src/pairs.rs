//! All-pairs directed interaction table (1,088 x 1,087 = 1,182,656 pairs),
//! per-scenario bitmap coverage auditing, negative hole-control, and inner loop.

use crate::registry::{
    EntitySpec, CAPACITIES, CONTRACTS, COSTS, DISRUPTIONS, ECOSYSTEMS, EXPECTED_DIRECTED_PAIRS,
    MASTER_SEED, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_STEPS, POLICIES, REGIMES,
};
use crate::rng::{derive_scenario_seed, mul_no_fma};

pub const BITMAP_WORDS: usize = (NUM_ENTITIES * NUM_ENTITIES).div_ceil(64); // 18,496 u64s

#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct PairEntry {
    pub pair_from: u16,
    pub pair_to: u16,
    pub pair_step: u16,
    pub eco_from: u8,
    pub eco_to: u8,
    pub same_eco: u8,
    pub compat_bp: i32,
    pub base_offer: i32,
    pub base_decay_ppm: i32,
    pub tol_ppm: i32,
    pub prof_bp: i32,
    pub decay_pen_bp: i32,
    pub cap_hours: i32,
    pub direct_place_bp: i32,
    pub trans_cost: i32,
    pub risk_per_k: i32,
    pub pair_jitter_bp: i32,
}

#[derive(Clone, Debug)]
pub struct PairsTable {
    pub entries: Vec<PairEntry>,
}

#[derive(Clone, Debug)]
pub struct ScenarioResult {
    pub sc_id: u32,
    pub dis_id: usize,
    pub reg_id: usize,
    pub cost_id: usize,
    pub cap_id: usize,
    pub cont_id: usize,
    pub pol_id: usize,
    pub expected_pairs: i32,
    pub observed_pairs: i32,
    pub missing_pairs: i32,
    pub self_pairs: i32,
    pub hours_offered: i64,
    pub hours_placed: i64,
    pub hours_reskilled: i64,
    pub hours_rejected: i64,
    pub hours_decayed: i64,
    pub hours_queued: i64,
    pub balance_residual: i64,
    pub productive_ratio: f64,
    pub reject_ratio: f64,
    pub decay_loss_ratio: f64,
    pub total_cost_k: f64,
    pub seat_util_ratio: f64,
    pub overtime_impact: f64,
    pub avg_placement_steps: f64,
    pub equity_gini: f64,
    pub accepted_pairs: i32,
    pub rejected_pairs: i32,
    pub queued_pairs: i32,
    pub eco_offered: [i64; NUM_ECOSYSTEMS],
    pub eco_placed: [i64; NUM_ECOSYSTEMS],
    pub eco_reskilled: [i64; NUM_ECOSYSTEMS],
    pub eco_rejected: [i64; NUM_ECOSYSTEMS],
    pub eco_decayed: [i64; NUM_ECOSYSTEMS],
    pub eco_queued: [i64; NUM_ECOSYSTEMS],
    pub eco_decay_sum: [i64; NUM_ECOSYSTEMS],
    pub eco_cross_cnt: [i64; NUM_ECOSYSTEMS],
}

pub fn build_pairs_table(entities: &[EntitySpec], role_compat: &[Vec<i32>]) -> PairsTable {
    let mut entries = Vec::with_capacity(EXPECTED_DIRECTED_PAIRS);
    let mut idx = 0usize;
    for (i, ei) in entities.iter().enumerate().take(NUM_ENTITIES) {
        for (j, ej) in entities.iter().enumerate().take(NUM_ENTITIES) {
            if i == j {
                continue;
            }
            let ef = ei.eco_id;
            let et = ej.eco_id;
            let same = if ef == et { 1u8 } else { 0u8 };

            let mut c = role_compat[ei.role_idx][ej.role_idx];
            let syn = ((ECOSYSTEMS[ef].synergy_mask >> et) & 1) == 1;
            if same == 1 {
                c += 1200;
            } else if syn {
                c += 480;
            } else {
                c -= 1550;
            }
            c = c.clamp(1500, 9950);

            let mut h = ((i as u64).wrapping_mul(0x9E37_79B9_7F4A_7C15))
                ^ ((j as u64).wrapping_mul(0xBF58_476D_1CE4_E5B9));
            h ^= h >> 29;

            let pair_jitter_bp = ((h % 1401) as i32) - 700;
            let base_offer = 210 + (((h >> 12) % 420) as i32);
            let base_decay_ppm = (((ECOSYSTEMS[ef].reject_thresh_ppm as f64) * 0.36) as i32
                + (((h >> 20) % 820) as i32)
                - 300)
                .max(100);
            let cap_hours = 185 + (ej.seat_capacity / 6) + (((h >> 28) % 205) as i32);

            let mut da = if same == 1 { 3950 } else { 2350 };
            da += ((ej.role_idx % 11) as i32) * 145;
            if da > 7500 {
                da = 7500;
            }

            let diff_eco = (ef as i32 - et as i32).abs();
            let dist_pen = if same == 1 { 16 } else { 44 + diff_eco * 3 };
            let trans_cost = (ei.unit_cost + ej.unit_cost) / 2 + dist_pen;

            entries.push(PairEntry {
                pair_from: i as u16,
                pair_to: j as u16,
                pair_step: ((i * 43 + j * 19 + idx) % NUM_STEPS) as u16,
                eco_from: ef as u8,
                eco_to: et as u8,
                same_eco: same,
                compat_bp: c,
                base_offer,
                base_decay_ppm,
                tol_ppm: ej.decay_tol_ppm,
                prof_bp: ECOSYSTEMS[ef].base_prof_bp,
                decay_pen_bp: ECOSYSTEMS[ef].base_decay_bp,
                cap_hours,
                direct_place_bp: da,
                trans_cost,
                risk_per_k: ECOSYSTEMS[ef].overtime_risk_bp,
                pair_jitter_bp,
            });
            idx += 1;
        }
    }
    PairsTable { entries }
}

/// Compute observed_pairs, missing_pairs, and self_pairs from a scenario bitmap.
#[inline]
pub fn audit_bitmap_counts(bitmap: &[u64; BITMAP_WORDS], self_hits: i32) -> (i32, i32, i32) {
    let mut obs = 0i32;
    for &w in bitmap.iter() {
        obs += w.count_ones() as i32;
    }
    (obs, (EXPECTED_DIRECTED_PAIRS as i32) - obs, self_hits)
}

/// Negative control: punching a 1-pair hole in the pair table must yield missing_pairs == 1.
pub fn test_holed_pair_table_negative_control(table: &PairsTable) -> bool {
    let mut bmp = vec![0u64; BITMAP_WORDS];
    let mut self_hits = 0i32;
    let hole_idx = table.entries.len() / 2;
    for (idx, p) in table.entries.iter().enumerate() {
        if idx == hole_idx {
            continue;
        }
        let pi = p.pair_from as usize;
        let pj = p.pair_to as usize;
        if pi == pj {
            self_hits += 1;
        }
        let flat = pi * NUM_ENTITIES + pj;
        bmp[flat >> 6] |= 1u64 << (flat & 63);
    }
    let arr: &[u64; BITMAP_WORDS] = bmp.as_slice().try_into().unwrap();
    let (obs, miss, self_p) = audit_bitmap_counts(arr, self_hits);
    obs == (EXPECTED_DIRECTED_PAIRS as i32 - 1) && miss == 1 && self_p == 0
}

/// Compute Gini coefficient across 32 ecosystem productive ratios.
pub fn equity_gini(vals: &[f64; NUM_ECOSYSTEMS]) -> f64 {
    let mut sum = 0.0;
    for &v in vals.iter() {
        sum += v;
    }
    if sum <= 0.0 {
        return 0.0;
    }
    let mut diff_sum = 0.0;
    for i in 0..NUM_ECOSYSTEMS {
        for j in 0..NUM_ECOSYSTEMS {
            diff_sum += (vals[i] - vals[j]).abs();
        }
    }
    diff_sum / (2.0 * (NUM_ECOSYSTEMS as f64) * sum)
}

/// Evaluate all 1,182,656 directed pairs for a single scenario without heap allocations.
#[allow(clippy::too_many_arguments)]
pub fn evaluate_scenario_pairs(
    table: &PairsTable,
    bitmap: &mut [u64; BITMAP_WORDS],
    sc_id: u32,
    dis_id: usize,
    reg_id: usize,
    cost_id: usize,
    cap_id: usize,
    cont_id: usize,
    pol_id: usize,
) -> ScenarioResult {
    bitmap.fill(0);

    let dis = &DISRUPTIONS[dis_id];
    let reg = &REGIMES[reg_id];
    let cost = &COSTS[cost_id];
    let cap = &CAPACITIES[cap_id];
    let cont = &CONTRACTS[cont_id];
    let pol = &POLICIES[pol_id];

    let s_seed = derive_scenario_seed(MASTER_SEED, sc_id);
    let sc_shift_bp = ((s_seed % 301) as i32) - 150;
    let offer_scale_bp = (10000 - (dis.offer_drop_bp / 2) + sc_shift_bp).max(5500);
    let cap_scale_bp =
        ((dis.cap_bp as i64 * (cap.cap_mult_bp + pol.seat_coord_bp) as i64) / 10000) as i32;
    let fric_eff =
        ((cont.friction_cost as i64 * (10000 - pol.contract_red_bp) as i64) / 10000) as i32;

    let mut cost_sum = 0i64;
    let mut risk_sum = 0i64;
    let mut cap_fit_sum = 0i64;
    let mut cap_tot_sum = 0i64;
    let mut step_acc_sum = 0i64;
    let mut self_hits = 0i32;

    let mut hours_offered = 0i64;
    let mut hours_placed = 0i64;
    let mut hours_reskilled = 0i64;
    let mut hours_rejected = 0i64;
    let mut hours_decayed = 0i64;
    let mut hours_queued = 0i64;
    let mut accepted_pairs = 0i32;
    let mut rejected_pairs = 0i32;
    let mut queued_pairs = 0i32;

    let mut eco_offered = [0i64; NUM_ECOSYSTEMS];
    let mut eco_placed = [0i64; NUM_ECOSYSTEMS];
    let mut eco_reskilled = [0i64; NUM_ECOSYSTEMS];
    let mut eco_rejected = [0i64; NUM_ECOSYSTEMS];
    let mut eco_decayed = [0i64; NUM_ECOSYSTEMS];
    let mut eco_queued = [0i64; NUM_ECOSYSTEMS];
    let mut eco_decay_sum = [0i64; NUM_ECOSYSTEMS];
    let mut eco_cross_cnt = [0i64; NUM_ECOSYSTEMS];

    for p in table.entries.iter() {
        let pi = p.pair_from as usize;
        let pj = p.pair_to as usize;
        if pi == pj {
            self_hits += 1;
        }
        let flat = pi * NUM_ENTITIES + pj;
        bitmap[flat >> 6] |= 1u64 << (flat & 63);

        let ef = p.eco_from as usize;
        let m_in = ((p.base_offer as i64 * offer_scale_bp as i64) / 10000).max(50) as i32;
        let eff_decay = (p.base_decay_ppm + reg.decay_add_ppm - pol.decay_mitigate_bp
            + (dis.offer_drop_bp / 3))
            .max(50);
        let eff_compat = p.compat_bp
            + pol.match_boost_bp
            + (cont.match_bonus_bp - 10000)
            + (p.pair_jitter_bp / 2);
        let eff_cap = ((p.cap_hours as i64 * cap_scale_bp as i64) / 10000).max(0) as i32;
        let ref_cost = (((p.trans_cost + 145) as i64 * cost.cost_mult_bp as i64) / 10000) as i32;
        let net_cost = p.trans_cost + fric_eff - pol.training_subsidy - (pol.overtime_penalty / 2);

        let accepted = eff_compat >= 5100 && eff_decay <= p.tol_ppm && net_cost <= ref_cost + 60;
        let fit = m_in.min(eff_cap);
        cap_tot_sum += eff_cap as i64;

        let (st, rej, u, dec, pl, resk): (i32, i32, i32, i32, i32, i32);
        if accepted {
            accepted_pairs += 1;
            cap_fit_sum += fit as i64;
            step_acc_sum += p.pair_step as i64;
            if p.same_eco == 0 {
                eco_cross_cnt[ef] += 1;
            }
            st = m_in - fit;
            if st > 0 {
                queued_pairs += 1;
            }
            let tol_den = p.tol_ppm.max(1) as i64;
            let pen = ((eff_decay as i64 * 1150) / tol_den) as i32;
            let ey = (((p.prof_bp as i64 * reg.prof_bp as i64) / 10000) as i32
                - pen
                - (p.decay_pen_bp / 3)
                + (pol.decay_mitigate_bp / 4))
                .clamp(2500, 9900);
            u = ((fit as i64 * ey as i64) / 10000) as i32;
            dec = fit - u;

            let ds = (p.direct_place_bp + pol.direct_place_bp).clamp(500, 8500);
            pl = ((u as i64 * ds as i64) / 10000) as i32;
            resk = u - pl;
            rej = 0;

            cost_sum +=
                (fit as i64) * (net_cost.max(5) as i64) + (resk as i64) * 5 + (st as i64) * 2;
            risk_sum += (dec as i64 + st as i64) * (p.risk_per_k as i64);
        } else {
            rejected_pairs += 1;
            rej = m_in;
            st = 0;
            u = 0;
            dec = 0;
            pl = 0;
            resk = 0;
            cost_sum += ((m_in as i64) * 4) / 100;
            risk_sum += (rej as i64) * (p.risk_per_k as i64);
        }

        let _ = u;
        let m_in64 = m_in as i64;
        let pl64 = pl as i64;
        let resk64 = resk as i64;
        let rej64 = rej as i64;
        let dec64 = dec as i64;
        let st64 = st as i64;

        hours_offered += m_in64;
        hours_placed += pl64;
        hours_reskilled += resk64;
        hours_rejected += rej64;
        hours_decayed += dec64;
        hours_queued += st64;

        eco_offered[ef] += m_in64;
        eco_placed[ef] += pl64;
        eco_reskilled[ef] += resk64;
        eco_rejected[ef] += rej64;
        eco_decayed[ef] += dec64;
        eco_queued[ef] += st64;
        eco_decay_sum[ef] += eff_decay as i64;
    }

    let (observed_pairs, missing_pairs, self_pairs) = audit_bitmap_counts(bitmap, self_hits);
    let balance_residual = hours_offered
        - (hours_placed + hours_reskilled + hours_rejected + hours_decayed + hours_queued);
    let f_in = (hours_offered.max(1)) as f64;
    let productive_ratio = (hours_placed + hours_reskilled) as f64 / f_in;
    let reject_ratio = hours_rejected as f64 / f_in;
    let decay_loss_ratio = hours_decayed as f64 / f_in;
    let total_cost_k = (cost_sum as f64) / 1000.0;
    let seat_util_ratio = if cap_tot_sum > 0 {
        (cap_fit_sum as f64) / (cap_tot_sum as f64)
    } else {
        0.0
    };
    let overtime_impact = (risk_sum as f64) / 1000.0;
    let avg_placement_steps = if accepted_pairs > 0 {
        (step_acc_sum as f64) / (accepted_pairs as f64)
    } else {
        0.0
    };

    let mut eco_ratios = [0.0f64; NUM_ECOSYSTEMS];
    for e in 0..NUM_ECOSYSTEMS {
        if eco_offered[e] > 0 {
            eco_ratios[e] = ((eco_placed[e] + eco_reskilled[e]) as f64) / (eco_offered[e] as f64);
        }
    }
    let equity_gini_val = equity_gini(&eco_ratios);
    let _ = mul_no_fma(productive_ratio, 1.0);

    ScenarioResult {
        sc_id,
        dis_id,
        reg_id,
        cost_id,
        cap_id,
        cont_id,
        pol_id,
        expected_pairs: EXPECTED_DIRECTED_PAIRS as i32,
        observed_pairs,
        missing_pairs,
        self_pairs,
        hours_offered,
        hours_placed,
        hours_reskilled,
        hours_rejected,
        hours_decayed,
        hours_queued,
        balance_residual,
        productive_ratio,
        reject_ratio,
        decay_loss_ratio,
        total_cost_k,
        seat_util_ratio,
        overtime_impact,
        avg_placement_steps,
        equity_gini: equity_gini_val,
        accepted_pairs,
        rejected_pairs,
        queued_pairs,
        eco_offered,
        eco_placed,
        eco_reskilled,
        eco_rejected,
        eco_decayed,
        eco_queued,
        eco_decay_sum,
        eco_cross_cnt,
    }
}
