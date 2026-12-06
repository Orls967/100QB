use crate::catalogs::reach_spec_for;
use crate::registry::NUM_ECOSYSTEMS;
use crate::scenarios::ScenarioParams;
use crate::transport::ReachState;

pub struct DepositionStepOut {
    pub deposited_net_tick: i64,
    pub downstream_dep_tick: i64,
    pub depth_deficit_tick: f64,
}

pub fn deposit_and_raise_flood_stage(
    tick: usize,
    sc: &ScenarioParams,
    state: &mut ReachState,
) -> DepositionStepOut {
    let mut deposited_net_tick = 0i64;
    let mut downstream_dep_tick = 0i64;
    let mut depth_deficit_tick = 0.0_f64;

    // 1. Excess suspended load above transport capacity deposits onto bed
    for eco_id in 0..NUM_ECOSYSTEMS {
        let susp = state.suspended[eco_id];
        let cap = state.capacity[eco_id].round() as i64;
        if susp > cap {
            let excess = susp - cap;
            let dep = ((excess as f64) * 0.58).round() as i64;
            let dep_clamped = dep.min(susp).max(0);
            state.suspended[eco_id] -= dep_clamped;
            state.bed_deposit[eco_id] += dep_clamped;
            deposited_net_tick += dep_clamped;
            if eco_id == 1 || eco_id == 2 || eco_id == 11 || eco_id == 15 {
                downstream_dep_tick += dep_clamped;
            }
        }
    }

    // 2. Peak flood (D2) or controlled flushing (POL_5) scours bed deposit downstream
    let is_flood_peak = sc.disruption == 2 && (240..270).contains(&tick);
    let is_flush_pulse = sc.policy == 5 && (tick % 15 < 5);

    if is_flood_peak || is_flush_pulse {
        for eco_id in [0usize, 5, 8, 9, 10, 1, 11, 2] {
            let spec = reach_spec_for(eco_id * 34 + (tick % 34), sc.flow_regime + tick);
            let bed = state.bed_deposit[eco_id];
            if bed > 60 {
                let scour_rate = if is_flush_pulse {
                    0.22 + 0.08 * spec.flush_suscept
                } else {
                    0.12 + 0.05 * spec.flush_suscept
                };
                let scoured = ((bed as f64) * scour_rate).round() as i64;
                let scoured_c = scoured.min(bed - 20).max(0);
                if scoured_c > 0 {
                    state.bed_deposit[eco_id] -= scoured_c;
                    // Flush moves sediment into downstream coastal mouth (eco 15)
                    state.bed_deposit[15] += scoured_c;
                    downstream_dep_tick += scoured_c;
                }
            }
        }
    }

    // 3. Compute channel depth deficit in navigation/harbor/delta reaches (1, 2, 11, 3)
    for eco_id in [1usize, 2, 11, 3] {
        let bed = state.bed_deposit[eco_id] as f64;
        let baseline_bed = 180.0;
        if bed > baseline_bed {
            depth_deficit_tick += (bed - baseline_bed) * 0.012;
        }
    }

    DepositionStepOut {
        deposited_net_tick,
        downstream_dep_tick,
        depth_deficit_tick,
    }
}
