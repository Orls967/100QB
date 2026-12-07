//! Mekanisme penumpukan dampak hotspot/sekunder dan pemulihan habitat (`accumulate_and_recover_impact`)
//! serta neraca independen kondisi habitat (`habitat-unit`).

use crate::catalogs::{ENTITY_ROUTE_PROFILES, SEASON_CLUSTER_CURVES};
use crate::scenarios::{Disruption, ScenarioParams};

#[derive(Clone, Copy, Debug, Default)]
pub struct HabitatLedger {
    pub initial_habitat_condition_unit: i64,
    pub recovered_habitat_unit: i64,
    pub degraded_habitat_unit: i64,
    pub final_habitat_condition_unit: i64,
}

impl HabitatLedger {
    pub fn residual(&self) -> i64 {
        (self.initial_habitat_condition_unit + self.recovered_habitat_unit)
            - (self.degraded_habitat_unit + self.final_habitat_condition_unit)
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ImpactState {
    pub condition_units: i64,
    pub hotspot_impact_unit: f64,
    pub secondary_impact_unit: f64,
    pub ledger: HabitatLedger,
}

impl ImpactState {
    pub fn new(initial_condition: i64) -> Self {
        Self {
            condition_units: initial_condition,
            hotspot_impact_unit: 0.0,
            secondary_impact_unit: 0.0,
            ledger: HabitatLedger {
                initial_habitat_condition_unit: initial_condition,
                final_habitat_condition_unit: initial_condition,
                ..Default::default()
            },
        }
    }
}

pub fn accumulate_and_recover_impact(
    state: &mut ImpactState,
    params: &ScenarioParams,
    tick: usize,
    season: usize,
    hotspot_visitors: f64,
    secondary_visitors: f64,
    noise_factor: f64,
) {
    let prof = &ENTITY_ROUTE_PROFILES[(params.scenario_id as usize) % ENTITY_ROUTE_PROFILES.len()];
    let curve = &SEASON_CLUSTER_CURVES[((season % 3) * 10 + (params.env_regime as usize % 10)) % SEASON_CLUSTER_CURVES.len()];

    let frag = params.env_fragility_factor(tick) * prof.fragility_mult;
    let hs_deg = hotspot_visitors * 0.14 * frag * noise_factor;
    let sec_deg = secondary_visitors * 0.11 * frag * noise_factor;

    state.hotspot_impact_unit += hs_deg;
    state.secondary_impact_unit += sec_deg;

    let degraded_disc = ((hs_deg + sec_deg).round() as i64).clamp(0, state.condition_units);
    state.condition_units -= degraded_disc;
    state.ledger.degraded_habitat_unit += degraded_disc;

    // Pemulihan habitat: POL_5 penutupan bergilir & POL_8 menaikkan laju pemulihan
    // D8_FundingCut menurunkan kapasitas restorasi selama 1 musim
    let funding_mult = if matches!(params.disruption, Disruption::D8FundingCut if (210..420).contains(&tick)) {
        0.65
    } else {
        1.00
    };
    let pol_rec_mult = match params.policy {
        5 => 1.48,
        8 => 1.38,
        3 => 1.06,
        _ => 1.00,
    };
    let raw_rec = (3.8 * params.capacity_multiplier() * curve.recovery_factor * funding_mult * pol_rec_mult * noise_factor).round() as i64;
    let recovered = raw_rec.max(0);
    state.condition_units += recovered;
    state.ledger.recovered_habitat_unit += recovered;
    state.ledger.final_habitat_condition_unit = state.condition_units;
}
