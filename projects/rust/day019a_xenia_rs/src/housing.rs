//! Mekanisme hunian & penerimaan (`match_households_to_housing`) serta neraca independen
//! untuk rumah tangga (`household-unit`) dan tempat hunian (`housing-place-unit`).

use crate::scenarios::{Disruption, ScenarioParams};

#[derive(Clone, Copy, Debug, Default)]
pub struct HouseholdLedger {
    pub initial_waiting_household_unit: i64,
    pub arriving_household_unit: i64,
    pub placed_household_unit: i64,
    pub withdrawn_household_unit: i64,
    pub final_waiting_household_unit: i64,
    pub internal_transfer_household_unit: i64,
}

impl HouseholdLedger {
    pub fn residual(&self) -> i64 {
        (self.initial_waiting_household_unit + self.arriving_household_unit)
            - (self.placed_household_unit
                + self.withdrawn_household_unit
                + self.final_waiting_household_unit)
    }
}

#[derive(Clone, Copy, Debug, Default)]
pub struct HousingLedger {
    pub initial_vacant_housing_place_unit: i64,
    pub released_housing_place_unit: i64,
    pub occupied_housing_place_unit: i64,
    pub closed_housing_place_unit: i64,
    pub final_vacant_housing_place_unit: i64,
}

impl HousingLedger {
    pub fn residual(&self) -> i64 {
        (self.initial_vacant_housing_place_unit + self.released_housing_place_unit)
            - (self.occupied_housing_place_unit
                + self.closed_housing_place_unit
                + self.final_vacant_housing_place_unit)
    }
}

#[derive(Clone, Copy, Debug)]
pub struct HousingStepInput {
    pub tick: usize,
    pub arrivals_high_need: i64,
    pub arrivals_low_need: i64,
    pub sponsor_match_boost: f64,
    pub release_units: i64,
    pub closure_units: i64,
    pub temp_shelter_expansion: i64,
}

#[derive(Clone, Copy, Debug)]
pub struct HousingState {
    pub waiting_high_need: i64,
    pub waiting_low_need: i64,
    pub vacant_places: i64,
    pub occupied_places: i64,
    pub high_need_wait_sum: f64,
    pub low_need_wait_sum: f64,
    pub total_wait_sum: f64,
    pub access_gap_accum: f64,
    pub permanent_lease_units: i64,
    pub hh_ledger: HouseholdLedger,
    pub place_ledger: HousingLedger,
}

impl HousingState {
    pub fn new(initial_waiting_hh: i64, initial_vacant_places: i64) -> Self {
        let high = initial_waiting_hh / 3;
        let low = initial_waiting_hh - high;
        Self {
            waiting_high_need: high,
            waiting_low_need: low,
            vacant_places: initial_vacant_places,
            occupied_places: 0,
            high_need_wait_sum: 0.0,
            low_need_wait_sum: 0.0,
            total_wait_sum: 0.0,
            access_gap_accum: 0.0,
            permanent_lease_units: 0,
            hh_ledger: HouseholdLedger {
                initial_waiting_household_unit: initial_waiting_hh,
                final_waiting_household_unit: initial_waiting_hh,
                ..Default::default()
            },
            place_ledger: HousingLedger {
                initial_vacant_housing_place_unit: initial_vacant_places,
                final_vacant_housing_place_unit: initial_vacant_places,
                ..Default::default()
            },
        }
    }
}

pub fn match_households_to_housing(
    state: &mut HousingState,
    params: &ScenarioParams,
    input: HousingStepInput,
) {
    let total_arrivals = input.arrivals_high_need.max(0) + input.arrivals_low_need.max(0);
    state.waiting_high_need += input.arrivals_high_need.max(0);
    state.waiting_low_need += input.arrivals_low_need.max(0);
    state.hh_ledger.arriving_household_unit += total_arrivals;

    // Tambahan kapasitas hunian sementara (POL_6) atau pelepasan hunian
    let shelter_add = if params.policy == 6 {
        input.temp_shelter_expansion.max(0)
    } else {
        0
    };
    let released = input.release_units.max(0) + shelter_add;
    state.vacant_places += released;
    state.place_ledger.released_housing_place_unit += released;

    // Penutupan hunian akibat gangguan D3/D9 atau penuaan unit
    let closure_cap = state.vacant_places.min(input.closure_units.max(0));
    state.vacant_places -= closure_cap;
    state.place_ledger.closed_housing_place_unit += closure_cap;

    // Transfer internal antar-lokasi tidak menambah arrived/placed sistem
    let internal_transfers = (state.occupied_places / 40).min(2);
    state.hh_ledger.internal_transfer_household_unit += internal_transfers;

    // Kebijakan POL_3 memperluas penempatan ke klaster perifer (memperpendek tunggu, memperlebar kesenjangan akses)
    let dispersal_bonus = if params.policy == 3 { 1.18 } else { 1.0 };
    let rule_bias = params.rule.priority_score(
        0.7,
        0.5,
        0.6,
        0.5,
        0.6,
        (state.occupied_places as f64) / ((state.occupied_places + state.vacant_places).max(1) as f64),
    );
    let max_match_rate = ((state.vacant_places as f64) * 0.42 * dispersal_bonus * input.sponsor_match_boost * (0.85 + 0.08 * rule_bias))
        .round() as i64;
    let placeable = max_match_rate.clamp(0, state.vacant_places);

    // Prioritas rumah tangga kebutuhan tinggi vs rendah
    let high_share = match params.policy {
        4 => 0.86, // POL_4 memprioritaskan kebutuhan tinggi -> tunggu rendah naik
        3 => 0.56,
        _ => 0.58,
    };
    let want_high = ((placeable as f64) * high_share).round() as i64;
    let placed_high = want_high.min(state.waiting_high_need).min(placeable);
    let rem_cap = placeable - placed_high;
    let placed_low = rem_cap.min(state.waiting_low_need);

    // Jika masih ada sisa tempat dan sisa high-need (kecuali dibatasi oleh skema antrean POL_4 hanya menahan low-need)
    let extra_high = (placeable - placed_high - placed_low).min(state.waiting_high_need - placed_high);
    let total_placed_high = placed_high + extra_high;
    let total_placed = total_placed_high + placed_low;

    state.waiting_high_need -= total_placed_high;
    state.waiting_low_need -= placed_low;
    state.hh_ledger.placed_household_unit += total_placed;

    state.vacant_places -= total_placed;
    state.occupied_places += total_placed;
    state.place_ledger.occupied_housing_place_unit += total_placed;

    // Transisi ke hunian tetap (POL_6 memperlambat transisi sewa tetap)
    let perm_rate = if params.policy == 6 { 0.45 } else { 0.72 };
    state.permanent_lease_units += ((total_placed as f64) * perm_rate).round() as i64;

    // Rumah tangga menarik diri (withdrawn) bila antrean terlalu lama
    let w_high = (state.waiting_high_need / 35).min(state.waiting_high_need);
    let w_low = (state.waiting_low_need / 28).min(state.waiting_low_need);
    state.waiting_high_need -= w_high;
    state.waiting_low_need -= w_low;
    state.hh_ledger.withdrawn_household_unit += w_high + w_low;

    state.hh_ledger.final_waiting_household_unit = state.waiting_high_need + state.waiting_low_need;
    state.place_ledger.final_vacant_housing_place_unit = state.vacant_places;

    state.high_need_wait_sum += state.waiting_high_need as f64;
    state.low_need_wait_sum += state.waiting_low_need as f64;
    state.total_wait_sum += (state.waiting_high_need + state.waiting_low_need) as f64;

    // Kesenjangan akses layanan (POL_3 memperlebar kesenjangan klaster perifer)
    let base_gap: f64 = match params.disruption {
        Disruption::D8TransportDisruption if (360..390).contains(&input.tick) => 0.24,
        _ => 0.14,
    };
    let pol_gap = if params.policy == 3 {
        base_gap + 0.085
    } else if params.policy == 7 {
        (base_gap - 0.015).max(0.05)
    } else {
        base_gap
    };
    state.access_gap_accum += pol_gap;
}
