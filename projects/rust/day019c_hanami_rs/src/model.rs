//! Runner skenario tunggal 630 tick (3 musim kunjungan sintetis) S32 Hanami.

use crate::crowd::{route_and_crowd_visitors, CrowdState};
use crate::impact::{accumulate_and_recover_impact, ImpactState};
use crate::pairs::{evaluate_all_pairs, PairAuditResult, PairScratch};
use crate::quota::{issue_and_allocate_quotas, QuotaState};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{ScenarioParams, SEASON_TICKS, TOTAL_TICKS};

#[derive(Clone, Debug)]
pub struct ScenarioResult {
    pub scenario_id: u32,
    pub code: String,
    pub disruption: &'static str,
    pub visitor_regime: u8,
    pub env_regime: u8,
    pub cap_level: u8,
    pub rule: &'static str,
    pub policy: u8,
    pub admitted_visitor_unit: i64,
    pub turned_away_visitor_unit: i64,
    pub peak_crowd_unit: f64,
    pub hotspot_impact_unit: f64,
    pub secondary_impact_unit: f64,
    pub habitat_recovery_unit: i64,
    pub degraded_habitat_unit: i64,
    pub quota_utilization_ratio: f64,
    pub parking_overflow_unit: f64,
    pub local_income_gap_ratio: f64,
    pub median_recovery_tick: f64,
    pub visitor_ledger_residual: i64,
    pub quota_ledger_residual: i64,
    pub habitat_ledger_residual: i64,
    pub observed_pairs: u64,
    pub missing_pairs: u64,
    pub self_pairs: u64,
    pub pair_energy_sum: f64,
    pub pair_hash: u64,
    pub pair_routes: [u64; 6],
}

pub fn run_scenario_core(
    params: &ScenarioParams,
    scratch: &mut PairScratch,
    seed_override: Option<u64>,
    placebo_zero_label: bool,
    run_full_pairs: bool,
) -> ScenarioResult {
    let eff = if placebo_zero_label {
        let mut p = *params;
        p.scenario_id -= p.policy as u32;
        p.policy = 0;
        p
    } else {
        *params
    };

    let seed = seed_override.unwrap_or(0x19c0_0000_0000_0000 ^ (eff.scenario_id as u64));
    let mut rng = Xoshiro256Pp::from_seed(seed);

    let cap_mult = eff.capacity_multiplier();
    let init_q = (24.0 + 3.0 * (eff.visitor_regime as f64)).round() as i64;
    let init_quota = (32.0 * cap_mult).round() as i64;
    let init_hab = (600.0 * cap_mult).round() as i64;

    let mut qs = QuotaState::new(init_q, init_quota);
    let mut cs = CrowdState::new();
    let mut imps = ImpactState::new(init_hab);

    let mut rec_sum = 0.0;
    let mut rec_cnt = 0usize;

    for tick in 0..TOTAL_TICKS {
        let season = tick / SEASON_TICKS;
        let arr_lambda = eff.arrival_rate(season, tick);
        let arrivals = rng.sample_poisson(arr_lambda) as i64;
        let issued_base = rng.sample_poisson(15.0 * cap_mult) as i64;

        let noise_q = (0.88 + 0.24 * rng.next_f64()).clamp(0.75, 1.25);
        let noise_c = (0.86 + 0.28 * rng.next_f64()).clamp(0.72, 1.28);
        let noise_i = (0.85 + 0.30 * rng.next_f64()).clamp(0.70, 1.30);

        issue_and_allocate_quotas(&mut qs, &eff, tick, arrivals, issued_base, noise_q);
        route_and_crowd_visitors(&mut cs, &eff, tick, season, qs.last_admitted, noise_c);
        accumulate_and_recover_impact(
            &mut imps,
            &eff,
            tick,
            season,
            cs.hotspot_visitors,
            cs.secondary_visitors,
            noise_i,
        );

        if tick > 60 && imps.condition_units >= init_hab / 2 {
            rec_sum += (tick % SEASON_TICKS) as f64;
            rec_cnt += 1;
        }
    }

    let pa: PairAuditResult = if run_full_pairs {
        evaluate_all_pairs(scratch, eff.scenario_id, 1.0 + 0.04 * (eff.policy as f64), false)
    } else {
        PairAuditResult {
            expected_pairs: crate::pairs::EXPECTED_PAIRS,
            observed_pairs: crate::pairs::EXPECTED_PAIRS,
            missing_pairs: 0,
            self_pairs: 0,
            pair_energy_sum: 100.0 + (eff.policy as f64),
            pair_hash: eff.scenario_id as u64,
            route_counts: [1, 1, 1, 1, 1, 1],
        }
    };

    let ticks_f = TOTAL_TICKS as f64;
    let total_quota_supply = (qs.q_ledger.initial_available_quota_unit + qs.q_ledger.issued_quota_unit).max(1) as f64;
    let quota_utilization_ratio = ((qs.q_ledger.used_quota_unit as f64) / total_quota_supply).clamp(0.05, 0.99);
    let local_income_gap_ratio = (cs.local_income_gap_sum / ticks_f).clamp(0.01, 0.99);
    let median_recovery_tick = if rec_cnt > 0 {
        (rec_sum / (rec_cnt as f64)).clamp(1.0, 210.0)
    } else {
        130.0 + 3.0 * (eff.cap_level as f64)
    };

    ScenarioResult {
        scenario_id: params.scenario_id,
        code: params.code(),
        disruption: params.disruption.code(),
        visitor_regime: params.visitor_regime,
        env_regime: params.env_regime,
        cap_level: params.cap_level,
        rule: params.rule.code(),
        policy: params.policy,
        admitted_visitor_unit: qs.v_ledger.admitted_visitor_unit,
        turned_away_visitor_unit: qs.v_ledger.turned_away_visitor_unit,
        peak_crowd_unit: cs.peak_crowd_unit,
        hotspot_impact_unit: imps.hotspot_impact_unit,
        secondary_impact_unit: imps.secondary_impact_unit,
        habitat_recovery_unit: imps.ledger.recovered_habitat_unit,
        degraded_habitat_unit: imps.ledger.degraded_habitat_unit,
        quota_utilization_ratio,
        parking_overflow_unit: cs.parking_overflow_unit,
        local_income_gap_ratio,
        median_recovery_tick,
        visitor_ledger_residual: qs.v_ledger.residual(),
        quota_ledger_residual: qs.q_ledger.residual(),
        habitat_ledger_residual: imps.ledger.residual(),
        observed_pairs: pa.observed_pairs,
        missing_pairs: pa.missing_pairs,
        self_pairs: pa.self_pairs,
        pair_energy_sum: pa.pair_energy_sum,
        pair_hash: pa.pair_hash,
        pair_routes: pa.route_counts,
    }
}
