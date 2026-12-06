use crate::catalogs::dredge_spec_for;
use crate::ecosystems::EcosystemBenchmark;
use crate::registry::{Registry, NUM_ECOSYSTEMS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{capacity_spec, ScenarioParams};
use crate::transport::ReachState;

pub struct DredgingStepOut {
    pub dredged_spoil: i64,
    pub disposed_spoil: i64,
    pub reused_spoil: i64,
    pub levy_income: i64,
    pub dredging_cost: i64,
    pub monitoring_cost: i64,
    pub habitat_disturbance: f64,
    pub spoil_handling_cost: f64,
    pub levy_burden: f64,
}

pub struct LedgerStock {
    pub fund_balance: i64,
    pub spoil_stock: i64,
}

pub fn schedule_dredging_campaigns(
    tick: usize,
    sc: &ScenarioParams,
    reg: &Registry,
    eco_profiles: &[EcosystemBenchmark],
    rng: &mut Xoshiro256Pp,
    state: &mut ReachState,
    stock: &mut LedgerStock,
) -> DredgingStepOut {
    let fund_balance = &mut stock.fund_balance;
    let spoil_stock = &mut stock.spoil_stock;
    let cap = capacity_spec(sc.cap_level);

    // 1. Levy income (affected by D8_LevyShortfall and POL_7_LevyIncrease)
    let mut levy_income = cap.levy_per_tick;
    if sc.disruption == 8 && (210..420).contains(&tick) {
        levy_income = ((levy_income as f64) * 0.55).round() as i64;
    }
    let mut levy_burden = (levy_income as f64) * 0.012;
    if sc.policy == 7 {
        levy_income = ((levy_income as f64) * 1.40).round() as i64;
        levy_burden *= 1.85;
    }

    // Monitoring cost (always active, modest fixed + stochastic)
    let monitoring_cost = 18 + (rng.next_u64() % 5) as i64;

    // POL_3 / POL_8 capital outlay during stabilization construction (ticks 0..60)
    let mut dredging_cost = 0i64;
    if (sc.policy == 3 || sc.policy == 8) && tick < 60 && *fund_balance > 80 {
        dredging_cost += 45;
    }

    *fund_balance += levy_income;
    if *fund_balance >= monitoring_cost + dredging_cost {
        *fund_balance -= monitoring_cost + dredging_cost;
    } else {
        // Clamp monitoring cost to available fund to preserve exact ledger conservation
        let avail = (*fund_balance).max(0);
        let actual_mon = avail.min(monitoring_cost);
        *fund_balance -= actual_mon;
        return DredgingStepOut {
            dredged_spoil: 0,
            disposed_spoil: 0,
            reused_spoil: 0,
            levy_income,
            dredging_cost: 0,
            monitoring_cost: actual_mon,
            habitat_disturbance: 0.0,
            spoil_handling_cost: 0.0,
            levy_burden,
        };
    }

    // 2. Fleet capacity (affected by D4, D9, POL_2, POL_6)
    let mut fleet_cap_units = cap.fleet_units * 36;
    if sc.disruption == 4 && (210..420).contains(&tick) {
        fleet_cap_units = (fleet_cap_units as f64 * 0.50).round() as i64;
    }
    if sc.disruption == 9 && (110..320).contains(&tick) {
        fleet_cap_units = (fleet_cap_units as f64 * 0.50).round() as i64;
    }
    if sc.policy == 2 && tick.is_multiple_of(3) {
        fleet_cap_units = (fleet_cap_units as f64 * 1.65).round() as i64;
    }

    let mut emergency_active = false;
    if sc.policy == 6 {
        let total_bed: i64 = state.bed_deposit.iter().sum();
        if total_bed > 7800 {
            emergency_active = true;
            fleet_cap_units = (fleet_cap_units as f64 * 1.45).round() as i64;
        }
    }

    // 3. Permit delay (D7_PermitDelay on cluster 4..6)
    if sc.disruption == 7 && tick == 90 {
        for eco_id in 0..NUM_ECOSYSTEMS {
            let cl = reg.eco_clusters[eco_id];
            if (4..=6).contains(&cl) {
                state.permit_wait_remaining[eco_id] = 40;
            }
        }
    }

    // 4. Select top priority reach according to RULE_0..RULE_5
    let mut best_eco = 0usize;
    let mut best_score = -1.0_f64;

    for (eco_id, prof) in eco_profiles.iter().enumerate().take(NUM_ECOSYSTEMS) {
        if state.permit_wait_remaining[eco_id] > 0 {
            state.permit_wait_remaining[eco_id] -= 1;
            continue;
        }
        let bed = (state.bed_deposit[eco_id] as f64 - 160.0).max(0.0);
        if bed <= 1.0 {
            continue;
        }
        let dspec = dredge_spec_for(eco_id * 34 + (tick % 34), sc.cap_level + tick);
        let flood_excess = ((state.bed_deposit[eco_id] as f64 * 0.0045 + state.flow_ratio[eco_id] * 0.85)
            - (prof.flood_margin_m + 0.95))
            .max(0.0);
        let nav_w = if eco_id == 1 || eco_id == 2 || eco_id == 11 { 2.4 } else { 0.8 };

        let score = match sc.rule {
            0 => bed.powf(1.35) * prof.dredge_priority_bias,
            1 => flood_excess * 140.0 + bed / (state.capacity[eco_id] + 1.0),
            2 => (bed + flood_excess * 80.0) / (dspec.dredge_cost_unit + 1.0),
            3 => nav_w * bed.powf(1.15),
            4 => (bed * (1.0 - dspec.habitat_impact * 0.5)) / (1.0 + dspec.habitat_impact),
            _ => {
                let w_t = 0.5 + 0.35 * ((tick as f64) * 2.0 * std::f64::consts::PI / 210.0).sin();
                w_t * (flood_excess * 110.0) + (1.0 - w_t) * bed
            }
        };

        if score > best_score {
            best_score = score;
            best_eco = eco_id;
        }
    }

    let mut dredged_spoil = 0i64;
    let mut habitat_disturbance = 0.0_f64;

    if best_score > 0.0 {
        let dspec = dredge_spec_for(best_eco * 34 + (tick % 34), sc.cap_level + tick);
        let avail_bed = (state.bed_deposit[best_eco] - 120).max(0);
        let unit_cost_f = if emergency_active {
            (dspec.dredge_cost_unit * 0.25).max(1.0) * dspec.emergency_surcharge
        } else if sc.policy == 2 {
            // Scheduled maintenance contract lowers unit cost per spoil-unit
            (dspec.dredge_cost_unit * 0.14).max(0.8)
        } else {
            (dspec.dredge_cost_unit * 0.22).max(1.0)
        };
        let max_by_fund = ((*fund_balance as f64) / unit_cost_f).floor() as i64;
        let qty = avail_bed.min(fleet_cap_units).min(max_by_fund).max(0);
        if qty > 0 {
            let cost = ((qty as f64) * unit_cost_f).round() as i64;
            let actual_cost = cost.min(*fund_balance);
            state.bed_deposit[best_eco] -= qty;
            *fund_balance -= actual_cost;
            *spoil_stock += qty;
            dredging_cost += actual_cost;
            dredged_spoil = qty;

            let hab_mult = if sc.policy == 2 { 1.38 } else { 1.0 };
            habitat_disturbance = (qty as f64) * dspec.habitat_impact * 0.14 * hab_mult;
        }
    }

    // 5. Spoil disposal & beneficial reuse
    let mut disp_cap = cap.disposal_cap_per_tick;
    if sc.disruption == 5 && (150..330).contains(&tick) {
        disp_cap = ((disp_cap as f64) * 0.35).round() as i64;
    }
    let mut reuse_cap = cap.reuse_cap_per_tick;
    let reuse_target_frac = if sc.policy == 4 {
        reuse_cap = ((reuse_cap as f64) * 2.10).round() as i64;
        0.65
    } else {
        0.22
    };

    let mut reused_spoil = 0i64;
    let mut disposed_spoil = 0i64;
    if *spoil_stock > 0 {
        let desired_reuse = ((*spoil_stock as f64) * reuse_target_frac).round() as i64;
        reused_spoil = desired_reuse.min(reuse_cap).min(*spoil_stock).max(0);
        *spoil_stock -= reused_spoil;

        disposed_spoil = (*spoil_stock).min(disp_cap).max(0);
        *spoil_stock -= disposed_spoil;
    }

    let dspec_disp = dredge_spec_for((tick * 7) % 1020, sc.cap_level);
    let reuse_unit_cost = if sc.policy == 4 { 2.45 } else { 1.35 };
    let spoil_handling_cost = (disposed_spoil as f64) * dspec_disp.disposal_tariff * 0.55
        + (reused_spoil as f64) * reuse_unit_cost;

    DredgingStepOut {
        dredged_spoil,
        disposed_spoil,
        reused_spoil,
        levy_income,
        dredging_cost,
        monitoring_cost,
        habitat_disturbance,
        spoil_handling_cost,
        levy_burden,
    }
}
