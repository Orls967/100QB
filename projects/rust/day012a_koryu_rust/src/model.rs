//! Core Koryu competency-hour conservation ledger, hand-calculated fixtures,
//! negative controls, and 32 sector-specific ecosystem benchmarks.

use crate::registry::{CONTRACTS, DISRUPTIONS, ECOSYSTEMS, NUM_ECOSYSTEMS, POLICIES, REGIMES};
use crate::rng::mul_no_fma;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct HoursLedger {
    pub offered: i64,
    pub placed: i64,
    pub reskilled: i64,
    pub rejected: i64,
    pub decayed: i64,
    pub queued: i64,
}

impl HoursLedger {
    #[inline]
    pub fn residual(&self) -> i64 {
        self.offered - (self.placed + self.reskilled + self.rejected + self.decayed + self.queued)
    }

    #[inline]
    pub fn is_balanced(&self) -> bool {
        self.residual() == 0
    }
}

#[derive(Clone, Copy, Debug)]
pub struct LotInput {
    pub offered: i32,
    pub compat_bp: i32,
    pub decay_ppm: i32,
    pub tol_ppm: i32,
    pub prof_bp: i32,
    pub decay_pen_bp: i32,
    pub seat_cap: i32,
    pub direct_place_bp: i32,
    pub trans_cost: i32,
    pub ref_cost: i32,
}

#[derive(Clone, Copy, Debug)]
pub struct LotOutput {
    pub ledger: HoursLedger,
    pub accepted: bool,
    pub cost_total: i64,
}

/// Evaluate a single competency-hour batch with exact i64 conservation:
/// offered == placed + reskilled + rejected + decayed + queued.
#[inline]
pub fn evaluate_hours_lot(inp: &LotInput) -> LotOutput {
    let m_in = inp.offered.max(0) as i64;
    if m_in == 0 {
        return LotOutput {
            ledger: HoursLedger::default(),
            accepted: false,
            cost_total: 0,
        };
    }

    let accepted =
        inp.compat_bp >= 5000 && inp.decay_ppm <= inp.tol_ppm && inp.trans_cost <= inp.ref_cost;
    if !accepted {
        return LotOutput {
            ledger: HoursLedger {
                offered: m_in,
                rejected: m_in,
                ..Default::default()
            },
            accepted: false,
            cost_total: (m_in * 4) / 100,
        };
    }

    let cap = inp.seat_cap.max(0) as i64;
    let fit = m_in.min(cap);
    let queued = m_in - fit;

    let tol_den = inp.tol_ppm.max(1) as i64;
    let pen_bp = ((inp.decay_ppm as i64) * 1150) / tol_den;
    let ey = (inp.prof_bp as i64 - pen_bp - (inp.decay_pen_bp as i64 / 3)).clamp(2400, 9900);

    let usable = (fit * ey) / 10000;
    let decayed = fit - usable;
    let dp = inp.direct_place_bp.clamp(500, 8500) as i64;
    let placed = (usable * dp) / 10000;
    let reskilled = usable - placed;

    let cost_total = fit * (inp.trans_cost.max(0) as i64) + reskilled * 6 + queued * 2;
    let ledger = HoursLedger {
        offered: m_in,
        placed,
        reskilled,
        rejected: 0,
        decayed,
        queued,
    };

    LotOutput {
        ledger,
        accepted: true,
        cost_total,
    }
}

/// Verify hand-calculated fixtures and negative controls (zero-offer, zero-cap, high-decay).
pub fn verify_model_fixtures_and_negatives() -> bool {
    // 1. Hand-calculated accepted fixture:
    // offered=1000, compat=7500>=5000, decay=1000<=2000, trans=50<=80 -> accepted
    // cap=800 -> fit=800, queued=200
    // pen_bp = (1000*1150)/2000 = 575
    // ey = 8000 - 575 - 300/3 = 7325
    // usable = (800*7325)/10000 = 586, decayed = 800 - 586 = 214
    // placed = (586*4000)/10000 = 234, reskilled = 586 - 234 = 352
    let f1 = evaluate_hours_lot(&LotInput {
        offered: 1000,
        compat_bp: 7500,
        decay_ppm: 1000,
        tol_ppm: 2000,
        prof_bp: 8000,
        decay_pen_bp: 300,
        seat_cap: 800,
        direct_place_bp: 4000,
        trans_cost: 50,
        ref_cost: 80,
    });
    if !f1.accepted
        || !f1.ledger.is_balanced()
        || f1.ledger.placed != 234
        || f1.ledger.reskilled != 352
        || f1.ledger.decayed != 214
        || f1.ledger.queued != 200
    {
        return false;
    }

    // 2. Negative control: zero offer -> all zeros
    let neg_zero_offer = evaluate_hours_lot(&LotInput {
        offered: 0,
        compat_bp: 8000,
        decay_ppm: 500,
        tol_ppm: 2000,
        prof_bp: 8000,
        decay_pen_bp: 200,
        seat_cap: 500,
        direct_place_bp: 4000,
        trans_cost: 40,
        ref_cost: 80,
    });
    if neg_zero_offer.accepted
        || neg_zero_offer.ledger.offered != 0
        || !neg_zero_offer.ledger.is_balanced()
    {
        return false;
    }

    // 3. Negative control: zero capacity -> all queued
    let neg_zero_cap = evaluate_hours_lot(&LotInput {
        offered: 500,
        compat_bp: 8000,
        decay_ppm: 500,
        tol_ppm: 2000,
        prof_bp: 8000,
        decay_pen_bp: 200,
        seat_cap: 0,
        direct_place_bp: 4000,
        trans_cost: 40,
        ref_cost: 80,
    });
    if !neg_zero_cap.accepted
        || neg_zero_cap.ledger.queued != 500
        || neg_zero_cap.ledger.placed != 0
        || !neg_zero_cap.ledger.is_balanced()
    {
        return false;
    }

    // 4. Negative control: excessive skill decay -> all rejected
    let neg_high_decay = evaluate_hours_lot(&LotInput {
        offered: 500,
        compat_bp: 8000,
        decay_ppm: 3200,
        tol_ppm: 2000,
        prof_bp: 8000,
        decay_pen_bp: 200,
        seat_cap: 500,
        direct_place_bp: 4000,
        trans_cost: 40,
        ref_cost: 80,
    });
    if neg_high_decay.accepted
        || neg_high_decay.ledger.rejected != 500
        || !neg_high_decay.ledger.is_balanced()
    {
        return false;
    }

    true
}

/// Compute sector-specific benchmark metric for each of the 32 ecosystems.
#[allow(clippy::too_many_arguments)]
pub fn compute_ecosystem_metrics(
    eco_id: usize,
    offered: i64,
    placed: i64,
    reskilled: i64,
    rejected: i64,
    decayed: i64,
    queued: i64,
    avg_decay_ppm: f64,
    cross_ratio: f64,
) -> (f64, &'static str) {
    let den = (offered.max(1)) as f64;
    let prod_r = (placed + reskilled) as f64 / den;
    let place_r = placed as f64 / den;
    let reskill_r = reskilled as f64 / den;
    let rej_r = rejected as f64 / den;
    let dec_r = decayed as f64 / den;
    let q_r = queued as f64 / den;
    let decay_norm = avg_decay_ppm / 3000.0;

    match eco_id {
        0 => (
            mul_no_fma(prod_r, 0.72) + mul_no_fma(place_r, 0.28) - mul_no_fma(q_r, 0.14),
            "seasonal_ag_readiness",
        ),
        1 => (
            mul_no_fma(prod_r, 0.68) + mul_no_fma(1.0 - rej_r, 0.22) - mul_no_fma(decay_norm, 0.12),
            "food_hygiene_cert_rate",
        ),
        2 => (
            mul_no_fma(prod_r, 0.65) + mul_no_fma(cross_ratio, 0.20) - mul_no_fma(dec_r, 0.18),
            "maritime_catch_skill_fit",
        ),
        3 => (
            mul_no_fma(prod_r, 0.70) + mul_no_fma(reskill_r, 0.18) - mul_no_fma(q_r, 0.12),
            "forestry_steward_index",
        ),
        4 => (
            mul_no_fma(place_r, 0.58) + mul_no_fma(prod_r, 0.42) - mul_no_fma(rej_r, 0.20),
            "mine_safety_cert_coverage",
        ),
        5 => (
            mul_no_fma(prod_r, 0.76) + mul_no_fma(1.0 - decay_norm, 0.16) - mul_no_fma(q_r, 0.15),
            "grid_ops_qualification",
        ),
        6 => (
            mul_no_fma(prod_r, 0.74) + mul_no_fma(cross_ratio, 0.15) - mul_no_fma(dec_r, 0.14),
            "water_treatment_readiness",
        ),
        7 => (
            mul_no_fma(prod_r, 0.66) + mul_no_fma(reskill_r, 0.24) - mul_no_fma(rej_r, 0.16),
            "site_crew_cross_cert",
        ),
        8 => (
            mul_no_fma(prod_r, 0.78) + mul_no_fma(place_r, 0.18) - mul_no_fma(dec_r, 0.12),
            "lean_cell_skill_uptime",
        ),
        9 => (
            mul_no_fma(prod_r, 0.71) + mul_no_fma(reskill_r, 0.22) - mul_no_fma(decay_norm, 0.10),
            "ev_powertrain_reskill",
        ),
        10 => (
            mul_no_fma(place_r, 0.62) + mul_no_fma(prod_r, 0.38) - mul_no_fma(rej_r, 0.24),
            "airworthiness_signoff",
        ),
        11 => (
            mul_no_fma(prod_r, 0.69) + mul_no_fma(cross_ratio, 0.18) - mul_no_fma(q_r, 0.16),
            "hull_weld_guild_index",
        ),
        12 => (
            mul_no_fma(prod_r, 0.75) + mul_no_fma(reskill_r, 0.20) - mul_no_fma(decay_norm, 0.13),
            "fab_cleanroom_currency",
        ),
        13 => (
            mul_no_fma(prod_r, 0.80) + mul_no_fma(cross_ratio, 0.22) - mul_no_fma(dec_r, 0.11),
            "stack_mobility_velocity",
        ),
        14 => (
            mul_no_fma(prod_r, 0.77) + mul_no_fma(reskill_r, 0.25) - mul_no_fma(decay_norm, 0.14),
            "ml_pipeline_refresh",
        ),
        15 => (
            mul_no_fma(place_r, 0.55) + mul_no_fma(prod_r, 0.45) - mul_no_fma(rej_r, 0.22),
            "soc_incident_currency",
        ),
        16 => (
            mul_no_fma(prod_r, 0.73) + mul_no_fma(cross_ratio, 0.19) - mul_no_fma(q_r, 0.13),
            "ran_field_cert_parity",
        ),
        17 => (
            mul_no_fma(prod_r, 0.79) + mul_no_fma(place_r, 0.21) - mul_no_fma(q_r, 0.10),
            "fleet_dispatch_coverage",
        ),
        18 => (
            mul_no_fma(place_r, 0.60) + mul_no_fma(prod_r, 0.40) - mul_no_fma(rej_r, 0.23),
            "flight_crew_recency",
        ),
        19 => (
            mul_no_fma(prod_r, 0.67) + mul_no_fma(cross_ratio, 0.21) - mul_no_fma(dec_r, 0.15),
            "port_pilot_endorsement",
        ),
        20 => (
            mul_no_fma(prod_r, 0.82) + mul_no_fma(place_r, 0.18) - mul_no_fma(q_r, 0.09),
            "omnichannel_floor_fit",
        ),
        21 => (
            mul_no_fma(prod_r, 0.79) + mul_no_fma(cross_ratio, 0.16) - mul_no_fma(dec_r, 0.12),
            "guest_service_rotation",
        ),
        22 => (
            mul_no_fma(place_r, 0.64) + mul_no_fma(prod_r, 0.36) - mul_no_fma(rej_r, 0.25),
            "clinical_license_parity",
        ),
        23 => (
            mul_no_fma(prod_r, 0.74) + mul_no_fma(cross_ratio, 0.20) - mul_no_fma(q_r, 0.14),
            "epidemic_surge_roster",
        ),
        24 => (
            mul_no_fma(prod_r, 0.78) + mul_no_fma(reskill_r, 0.24) - mul_no_fma(dec_r, 0.10),
            "faculty_pedagogy_share",
        ),
        25 => (
            mul_no_fma(prod_r, 0.75) + mul_no_fma(1.0 - rej_r, 0.18) - mul_no_fma(decay_norm, 0.12),
            "fintech_risk_charter",
        ),
        26 => (
            mul_no_fma(prod_r, 0.73) + mul_no_fma(place_r, 0.20) - mul_no_fma(dec_r, 0.13),
            "actuarial_underwrite_fit",
        ),
        27 => (
            mul_no_fma(place_r, 0.59) + mul_no_fma(prod_r, 0.41) - mul_no_fma(rej_r, 0.19),
            "regulatory_bar_reciprocity",
        ),
        28 => (
            mul_no_fma(prod_r, 0.72) + mul_no_fma(cross_ratio, 0.19) - mul_no_fma(q_r, 0.12),
            "civic_service_secondment",
        ),
        29 => (
            mul_no_fma(prod_r, 0.76) + mul_no_fma(reskill_r, 0.21) - mul_no_fma(decay_norm, 0.11),
            "studio_pipeline_versatility",
        ),
        30 => (
            mul_no_fma(prod_r, 0.74) + mul_no_fma(cross_ratio, 0.26) - mul_no_fma(decay_norm, 0.13),
            "cross_lab_fellowship",
        ),
        _ => (
            mul_no_fma(place_r, 0.61) + mul_no_fma(prod_r, 0.39) - mul_no_fma(q_r, 0.20),
            "first_responder_mutual_aid",
        ),
    }
}

#[derive(Clone, Debug)]
pub struct EcoBenchmarkResult {
    pub eco_id: usize,
    pub eco_code: &'static str,
    pub metric_name: &'static str,
    pub measured_score: f64,
    pub ctrl_benchmark: f64,
    pub ledger_balanced: bool,
}

pub fn run_ecosystem_control_benchmarks() -> (Vec<EcoBenchmarkResult>, usize) {
    let mut out = Vec::with_capacity(NUM_ECOSYSTEMS);
    let dis = &DISRUPTIONS[0];
    let reg = &REGIMES[2];
    let cont = &CONTRACTS[1];
    let pol = &POLICIES[0];

    for eco in ECOSYSTEMS.iter() {
        let mut ledger = HoursLedger::default();
        let mut decay_sum = 0i64;
        for rep in 0..12i32 {
            let offered = 260 + rep * 25 + (eco.id as i32) * 3;
            let decay_ppm = (eco.reject_thresh_ppm / 3) + reg.decay_add_ppm + (rep * 35)
                - dis.offer_drop_bp / 20;
            let lot = evaluate_hours_lot(&LotInput {
                offered,
                compat_bp: 5600
                    + ((eco.synergy_mask.count_ones() as i32) * 140)
                    + (cont.match_bonus_bp - 10000),
                decay_ppm: decay_ppm.max(100),
                tol_ppm: eco.reject_thresh_ppm,
                prof_bp: (eco.base_prof_bp * reg.prof_bp) / 10000,
                decay_pen_bp: eco.base_decay_bp,
                seat_cap: (eco.base_seat_cap * dis.cap_bp) / 10000,
                direct_place_bp: 3400 + pol.direct_place_bp,
                trans_cost: eco.base_trans_cost + cont.friction_cost,
                ref_cost: eco.base_trans_cost + 90,
            });
            ledger.offered += lot.ledger.offered;
            ledger.placed += lot.ledger.placed;
            ledger.reskilled += lot.ledger.reskilled;
            ledger.rejected += lot.ledger.rejected;
            ledger.decayed += lot.ledger.decayed;
            ledger.queued += lot.ledger.queued;
            decay_sum += decay_ppm.max(100) as i64;
        }
        let cross_ratio = (eco.synergy_mask.count_ones() as f64) / 32.0;
        let (score, mname) = compute_ecosystem_metrics(
            eco.id,
            ledger.offered,
            ledger.placed,
            ledger.reskilled,
            ledger.rejected,
            ledger.decayed,
            ledger.queued,
            (decay_sum as f64) / 12.0,
            cross_ratio,
        );
        out.push(EcoBenchmarkResult {
            eco_id: eco.id,
            eco_code: eco.code,
            metric_name: mname,
            measured_score: score,
            ctrl_benchmark: eco.ctrl_benchmark,
            ledger_balanced: ledger.is_balanced(),
        });
    }

    let mut distinct = 0usize;
    for i in 0..out.len() {
        let mut unique = true;
        for j in 0..i {
            if (out[i].measured_score - out[j].measured_score).abs() < 1e-4 {
                unique = false;
                break;
            }
        }
        if unique {
            distinct += 1;
        }
    }

    (out, distinct)
}

/// Verify 96 ecosystem-level deterministic fixtures (3 per ecosystem x 32 ecosystems).
pub fn verify_96_ecosystem_fixtures() -> bool {
    for eco in ECOSYSTEMS.iter() {
        for mode in 0..3 {
            let (offered, decay_ppm, seat_cap, expect_acc) = match mode {
                0 => (
                    400,
                    (eco.reject_thresh_ppm / 2).max(100),
                    eco.base_seat_cap,
                    true,
                ),
                1 => (400, eco.reject_thresh_ppm + 500, eco.base_seat_cap, false),
                _ => (400, (eco.reject_thresh_ppm / 2).max(100), 0, true),
            };
            let res = evaluate_hours_lot(&LotInput {
                offered,
                compat_bp: 7200,
                decay_ppm,
                tol_ppm: eco.reject_thresh_ppm,
                prof_bp: eco.base_prof_bp,
                decay_pen_bp: eco.base_decay_bp,
                seat_cap,
                direct_place_bp: 3500,
                trans_cost: eco.base_trans_cost,
                ref_cost: eco.base_trans_cost + 60,
            });
            if !res.ledger.is_balanced() || res.accepted != expect_acc {
                return false;
            }
            if mode == 1 && res.ledger.rejected != offered as i64 {
                return false;
            }
            if mode == 2 && res.ledger.queued != offered as i64 {
                return false;
            }
        }
    }
    true
}
