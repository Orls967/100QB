use crate::catalogs::reach_spec_for;
use crate::ecosystems::EcosystemBenchmark;
use crate::registry::{Registry, NUM_CLUSTERS, NUM_ECOSYSTEMS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::ScenarioParams;

#[derive(Clone, Debug)]
pub struct ReachState {
    pub suspended: [i64; NUM_ECOSYSTEMS],
    pub bed_deposit: [i64; NUM_ECOSYSTEMS],
    pub capacity: [f64; NUM_ECOSYSTEMS],
    pub flow_ratio: [f64; NUM_ECOSYSTEMS],
    pub trap_fill: [f64; NUM_ECOSYSTEMS],
    pub flood_exceeded_ticks: [u32; NUM_ECOSYSTEMS],
    pub active_recovery_start: [i32; NUM_ECOSYSTEMS],
    pub recovery_sum_ticks: i64,
    pub recovery_events: i64,
    pub permit_wait_remaining: [u16; NUM_ECOSYSTEMS],
    pub next_suspended: [i64; NUM_ECOSYSTEMS],
}

impl ReachState {
    pub fn new(init_load_per_eco: i64) -> Self {
        Self {
            suspended: [init_load_per_eco; NUM_ECOSYSTEMS],
            bed_deposit: [240; NUM_ECOSYSTEMS],
            capacity: [200.0; NUM_ECOSYSTEMS],
            flow_ratio: [1.0; NUM_ECOSYSTEMS],
            trap_fill: [0.0; NUM_ECOSYSTEMS],
            flood_exceeded_ticks: [0; NUM_ECOSYSTEMS],
            active_recovery_start: [-1; NUM_ECOSYSTEMS],
            recovery_sum_ticks: 0,
            recovery_events: 0,
            permit_wait_remaining: [0; NUM_ECOSYSTEMS],
            next_suspended: [0; NUM_ECOSYSTEMS],
        }
    }

    pub fn reset(&mut self, init_load_per_eco: i64) {
        self.suspended.fill(init_load_per_eco);
        self.bed_deposit.fill(240);
        self.capacity.fill(200.0);
        self.flow_ratio.fill(1.0);
        self.trap_fill.fill(0.0);
        self.flood_exceeded_ticks.fill(0);
        self.active_recovery_start.fill(-1);
        self.recovery_sum_ticks = 0;
        self.recovery_events = 0;
        self.permit_wait_remaining.fill(0);
        self.next_suspended.fill(0);
    }
}

pub struct TransportStepOut {
    pub eroded_tick: i64,
    pub upstream_inflow_tick: i64,
    pub exported_tick: i64,
    pub trap_deposited_tick: i64,
}

pub struct ClusterShocks {
    pub sed: [f64; NUM_CLUSTERS],
    pub flow: [f64; NUM_CLUSTERS],
}

pub fn erode_and_transport_sediment(
    tick: usize,
    sc: &ScenarioParams,
    reg: &Registry,
    eco_profiles: &[EcosystemBenchmark],
    rng: &mut Xoshiro256Pp,
    state: &mut ReachState,
    shocks: &ClusterShocks,
) -> TransportStepOut {
    let season_phase = (tick as f64) * (2.0 * std::f64::consts::PI / 210.0);
    let seasonal_sin = season_phase.sin();

    let sed_mult_base = match sc.sed_regime {
        0 => 0.65 * rng.lognormal(0.0, 0.08),
        1 => 1.00 * rng.lognormal(0.0, 0.12),
        2 => (1.0 + 0.45 * seasonal_sin).max(0.35) * (rng.gamma(3.0, 1.0) / 3.0),
        3 => {
            let pulse = if tick % 90 < 12 { 2.30 } else { 0.85 };
            pulse * rng.lognormal(0.0, 0.14)
        }
        4 => 0.90 * rng.lognormal(0.0, 0.52),
        5 => 1.15 * (rng.gamma(2.5, 1.0) / 2.5),
        6 => 0.95 * rng.lognormal(0.0, 0.15),
        7 => {
            let delay_f = if (tick % 210) >= 105 { 1.45 } else { 0.60 };
            delay_f * rng.lognormal(0.0, 0.14)
        }
        _ => 1.02 * rng.lognormal(0.0, 0.16),
    };

    let flow_mult_base = match sc.flow_regime {
        0 => 0.72 * rng.lognormal(0.0, 0.08),
        1 => (1.0 + 0.30 * seasonal_sin).max(0.45) * rng.lognormal(0.0, 0.12),
        2 => 1.35 * rng.lognormal(0.0, 0.10),
        3 => 0.96 * rng.lognormal(0.0, 0.46),
        _ => 1.00 * rng.lognormal(0.0, 0.15),
    };

    let mut eroded_tick = 0i64;
    let mut upstream_inflow_tick = 0i64;
    let mut trap_deposited_tick = 0i64;

    for (eco_id, prof) in eco_profiles.iter().enumerate().take(NUM_ECOSYSTEMS) {
        let cl = reg.eco_clusters[eco_id];
        let spec = reach_spec_for(eco_id * 34 + (tick % 34), sc.sed_regime + tick);

        let mut local_sed_mult = sed_mult_base * prof.erosion_mult * spec.erod_factor;
        if sc.sed_regime == 5 && eco_id == 5 {
            local_sed_mult *= 1.45;
        }
        if sc.sed_regime == 6 && eco_id == 4 {
            local_sed_mult *= 2.15;
        }
        if sc.sed_regime == 8 && cl <= 2 {
            local_sed_mult *= shocks.sed[cl];
        }

        // Disruptions affecting sediment supply
        if (sc.disruption == 1 || sc.disruption == 9) && (120..160).contains(&tick) && cl <= 2 {
            local_sed_mult *= 2.80;
        }
        let mut collapse_add = 0i64;
        if sc.disruption == 3 && (180..195).contains(&tick) && eco_id == 5 {
            collapse_add = 160;
        }

        // POL_3 or POL_8: bank stabilization reduces erosion by 38% after 60-tick lag
        if (sc.policy == 3 || sc.policy == 8) && tick >= 60 {
            local_sed_mult *= 0.62;
        }

        let mut local_flow_mult = flow_mult_base * prof.capacity_mult * spec.cap_factor;
        if sc.flow_regime == 4 && (3..=5).contains(&cl) {
            local_flow_mult *= shocks.flow[cl];
        }
        if sc.disruption == 2 && (240..270).contains(&tick) {
            local_flow_mult *= 2.40;
        }
        if sc.disruption == 6 && (420..630).contains(&tick) {
            local_flow_mult *= 0.58;
        }
        // POL_5 controlled flushing boosts flow capacity in navigation & harbor reaches
        if sc.policy == 5 && (eco_id == 1 || eco_id == 2 || eco_id == 11) && tick % 15 < 5 {
            local_flow_mult *= 1.55;
        }

        state.flow_ratio[eco_id] = local_flow_mult;
        state.capacity[eco_id] = (145.0 * local_flow_mult).max(25.0);

        let eroded_raw = (26.0 * local_sed_mult).round() as i64 + collapse_add;
        let eroded_val = eroded_raw.max(1);
        eroded_tick += eroded_val;

        let ext_inflow = if eco_id == 0 || eco_id == 4 {
            let base_in = (18.0 * local_sed_mult).round() as i64;
            base_in.max(1)
        } else {
            0
        };
        upstream_inflow_tick += ext_inflow;

        // POL_1 or POL_8: upstream sediment traps capture load before transport (with fill & maintenance)
        let mut trap_capture = 0i64;
        if (sc.policy == 1 || sc.policy == 8) && cl <= 1 {
            if state.trap_fill[eco_id] < 1.0 {
                let eff = (0.34 * (1.0 - 0.35 * state.trap_fill[eco_id]) + spec.trap_beta * 0.15).clamp(0.05, 0.45);
                trap_capture = ((eroded_val as f64) * eff).round() as i64;
                state.trap_fill[eco_id] = (state.trap_fill[eco_id] + 0.008).min(1.0);
            } else if tick.is_multiple_of(25) {
                // Maintenance clears trap
                state.trap_fill[eco_id] = 0.15;
            }
        }
        state.bed_deposit[eco_id] += trap_capture;
        trap_deposited_tick += trap_capture;
        let net_eroded_to_water = eroded_val - trap_capture;
        state.suspended[eco_id] += net_eroded_to_water + ext_inflow;
    }

    // Explicit downstream river graph transport (internal transfers conserve total mass)
    state.next_suspended.copy_from_slice(&state.suspended);
    let mut exported_tick = 0i64;

    for edge in &reg.river_edges {
        let avail = state.suspended[edge.from_eco];
        if avail <= 0 {
            continue;
        }
        let move_frac = if edge.is_diversion {
            0.22 * edge.flow_share
        } else {
            0.52 * edge.flow_share
        };
        let cap_bound = (state.capacity[edge.from_eco] * 0.85).round() as i64;
        let amount = ((avail as f64 * move_frac).round() as i64)
            .min(cap_bound)
            .min(state.next_suspended[edge.from_eco])
            .max(0);
        if amount > 0 {
            state.next_suspended[edge.from_eco] -= amount;
            state.next_suspended[edge.to_eco] += amount;
        }
    }

    // System export at CoastalMouths (eco 15) and downstream outlet
    let mouth_avail = state.next_suspended[15];
    let mouth_export = ((mouth_avail as f64) * 0.68).round() as i64;
    let clamped_export = mouth_export.min(mouth_avail).max(0);
    state.next_suspended[15] -= clamped_export;
    exported_tick += clamped_export;

    state.suspended.copy_from_slice(&state.next_suspended);

    TransportStepOut {
        eroded_tick,
        upstream_inflow_tick,
        exported_tick,
        trap_deposited_tick,
    }
}
