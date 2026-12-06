use crate::ecosystems::EcosystemBenchmark;
use crate::registry::NUM_ECOSYSTEMS;
use crate::transport::ReachState;

pub struct FloodNavStepOut {
    pub flood_exceedance_tick: i64,
    pub nav_delay_tick: f64,
}

pub fn update_flood_and_navigation(
    tick: usize,
    eco_profiles: &[EcosystemBenchmark],
    state: &mut ReachState,
) -> FloodNavStepOut {
    let mut flood_exceedance_tick = 0i64;
    let mut nav_delay_tick = 0.0_f64;

    for (eco_id, prof) in eco_profiles.iter().enumerate().take(NUM_ECOSYSTEMS) {
        let bed_m = (state.bed_deposit[eco_id] as f64) * 0.0045;
        let flow_m = state.flow_ratio[eco_id] * 0.85;
        let stage_m = bed_m + flow_m;
        let threshold_m = prof.flood_margin_m + 0.95;

        if stage_m > threshold_m {
            flood_exceedance_tick += 1;
            state.flood_exceeded_ticks[eco_id] += 1;
            if state.active_recovery_start[eco_id] < 0 {
                state.active_recovery_start[eco_id] = tick as i32;
            }
        } else if state.active_recovery_start[eco_id] >= 0 {
            let dur = (tick as i64) - i64::from(state.active_recovery_start[eco_id]);
            if dur > 0 {
                state.recovery_sum_ticks += dur;
                state.recovery_events += 1;
            }
            state.active_recovery_start[eco_id] = -1;
        }

        if eco_id == 1 || eco_id == 2 || eco_id == 11 {
            let draft_shortfall = ((state.bed_deposit[eco_id] as f64) - 210.0).max(0.0) * 0.015;
            nav_delay_tick += draft_shortfall;
        }
    }

    FloodNavStepOut {
        flood_exceedance_tick,
        nav_delay_tick,
    }
}
