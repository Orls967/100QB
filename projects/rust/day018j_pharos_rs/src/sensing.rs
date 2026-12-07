use crate::catalogs::role_calibration_gain;
use crate::ecosystems::EcosystemBenchmark;
use crate::registry::{Registry, NUM_CLUSTERS, NUM_ECOSYSTEMS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{capacity_spec, ScenarioParams};

#[derive(Clone, Debug)]
pub struct NetworkState {
    pub pending_obs: [i64; NUM_ECOSYSTEMS],
    pub operational_sensors: [i64; NUM_ECOSYSTEMS],
    pub failed_sensors: [i64; NUM_ECOSYSTEMS],
    pub bandwidth_budget: [i64; NUM_ECOSYSTEMS],
    pub field_coverage: [f64; NUM_ECOSYSTEMS],
    pub downtime_start: [i32; NUM_ECOSYSTEMS],
    pub recovery_sum_ticks: i64,
    pub recovery_events: i64,
}

impl NetworkState {
    pub fn new() -> Self {
        Self {
            pending_obs: [0; NUM_ECOSYSTEMS],
            operational_sensors: [34; NUM_ECOSYSTEMS],
            failed_sensors: [0; NUM_ECOSYSTEMS],
            bandwidth_budget: [120; NUM_ECOSYSTEMS],
            field_coverage: [1.0; NUM_ECOSYSTEMS],
            downtime_start: [-1; NUM_ECOSYSTEMS],
            recovery_sum_ticks: 0,
            recovery_events: 0,
        }
    }

    pub fn reset(&mut self, init_sensors_total: i64, init_bw: i64) {
        self.pending_obs.fill(4);
        let per_eco = init_sensors_total / (NUM_ECOSYSTEMS as i64);
        let rem = init_sensors_total % (NUM_ECOSYSTEMS as i64);
        for eco in 0..NUM_ECOSYSTEMS {
            self.operational_sensors[eco] = per_eco + if (eco as i64) < rem { 1 } else { 0 };
        }
        self.failed_sensors.fill(0);
        self.bandwidth_budget.fill(0);
        self.bandwidth_budget[9] = init_bw;
        self.field_coverage.fill(0.85);
        self.downtime_start.fill(-1);
        self.recovery_sum_ticks = 0;
        self.recovery_events = 0;
    }
}

impl Default for NetworkState {
    fn default() -> Self {
        Self::new()
    }
}

pub struct SensingStepOut {
    pub collected_obs: i64,
    pub transmitted_bw: i64,
    pub dropped_bw: i64,
    pub replenished_bw: i64,
    pub valid_extreme_obs: i64,
    pub spurious_obs: i64,
    pub missed_event_obs: i64,
    pub wx_intensity: f64,
}

pub fn collect_and_transmit_observations(
    tick: usize,
    sc: &ScenarioParams,
    reg: &Registry,
    eco_profiles: &[EcosystemBenchmark],
    cluster_wx_shock: &[f64; NUM_CLUSTERS],
    rng: &mut Xoshiro256Pp,
    state: &mut NetworkState,
) -> SensingStepOut {
    let cap = capacity_spec(sc.cap_level);
    let phase = (tick as f64) * 2.0 * std::f64::consts::PI / 210.0;

    let wx_mult = match sc.wx_regime {
        0 => 0.72 * (rng.gamma(4.0, 1.0) / 4.0),
        1 => (1.0 + 0.35 * phase.sin()).max(0.45) * (rng.gamma(3.5, 1.0) / 3.5),
        2 => (if tick % 80 < 15 { 1.75 } else { 0.85 }) * rng.lognormal(0.0, 0.14),
        3 => (if tick % 60 < 8 { 2.25 } else { 0.80 }) * rng.lognormal(0.0, 0.18),
        4 => 0.92 * rng.lognormal(0.0, 0.45),
        5 => (if (tick % 210) < 70 { 1.25 } else { 0.85 }) * (rng.gamma(3.0, 1.0) / 3.0),
        6 => 1.15 * (rng.gamma(3.2, 1.0) / 3.2),
        7 => (if tick >= 315 { 1.38 } else { 0.82 }) * (rng.gamma(3.5, 1.0) / 3.5),
        _ => 1.02 * cluster_wx_shock[reg.eco_clusters[0]],
    };

    let mut bw_repl = cap.bw_per_tick;
    if (sc.disruption == 2 || sc.disruption == 9) && (230..270).contains(&tick) {
        bw_repl = (bw_repl as f64 * 0.50).round() as i64;
    }
    if sc.disruption == 9 && (155..195).contains(&tick) {
        bw_repl = (bw_repl as f64 * 0.50).round() as i64;
    }
    if sc.policy == 6 {
        bw_repl = (bw_repl as f64 * 1.25).round() as i64; // MeshRelay
    }

    state.bandwidth_budget[9] += bw_repl;

    // AdaptiveSampling (POL_3) throttles transmission during calm ticks, risking missed sudden events
    let is_storm = (sc.disruption == 1 || sc.disruption == 9) && (140..190).contains(&tick);
    let mut adaptive_throttle = 1.0;
    let mut missed_event_obs = 0i64;
    if sc.policy == 3 {
        if wx_mult < 1.25 {
            adaptive_throttle = 0.72;
        }
        if is_storm || wx_mult > 1.35 {
            missed_event_obs += 3 + (rng.next_u64() % 4) as i64;
        }
    }

    let mut collected_total = 0i64;
    let mut valid_extreme_obs = 0i64;
    let mut spurious_obs = 0i64;

    for (eco_id, prof) in eco_profiles.iter().enumerate().take(NUM_ECOSYSTEMS) {
        let cl = reg.eco_clusters[eco_id];
        let op = state.operational_sensors[eco_id].max(0);
        if op == 0 {
            continue;
        }
        let mut local_wx = wx_mult * prof.obs_mult * role_calibration_gain(eco_id);
        if (sc.disruption == 1 || sc.disruption == 9) && (140..190).contains(&tick) && cl <= 2 {
            local_wx *= 2.20;
        }
        if sc.policy == 7 {
            local_wx *= 1.18; // CommunitySensors expand coverage
        }

        let obs_raw = ((op as f64) * 0.24 * local_wx * adaptive_throttle).round() as i64;
        let obs = obs_raw.max(1);
        collected_total += obs;
        state.pending_obs[eco_id] += obs;

        // Valid extreme observations during high wx or storm
        if local_wx > 1.35 || is_storm {
            valid_extreme_obs += (obs / 4).max(1);
        }

        // Spurious observations (D5_CalibrationDrift, D8_SpuriousData, POL_7 noise)
        let mut spur_rate = 0.04;
        if sc.disruption == 5 && (100..300).contains(&tick) {
            spur_rate += 0.14;
        }
        if sc.disruption == 8 && (360..420).contains(&tick) {
            spur_rate += 0.18;
        }
        if sc.policy == 7 {
            spur_rate += 0.08;
        }
        spurious_obs += ((obs as f64) * spur_rate).round() as i64;
    }

    // Bandwidth transmission budget conservation
    let total_pending: i64 = state.pending_obs.iter().sum();
    let bw_avail = state.bandwidth_budget[9];
    let transmitted_bw = total_pending.min(bw_avail).max(0);
    state.bandwidth_budget[9] -= transmitted_bw;

    // Excess bandwidth above cap/2 is dropped (or kept up to 50 reserve)
    let reserve_cap = cap.bw_per_tick / 3;
    let mut dropped_bw = 0i64;
    if state.bandwidth_budget[9] > reserve_cap {
        dropped_bw = state.bandwidth_budget[9] - reserve_cap;
        state.bandwidth_budget[9] = reserve_cap;
    }

    if sc.policy == 3 && (is_storm || wx_mult > 1.25) {
        missed_event_obs += ((collected_total - transmitted_bw).max(0) / 10).max(1);
    }

    SensingStepOut {
        collected_obs: collected_total,
        transmitted_bw,
        dropped_bw,
        replenished_bw: bw_repl,
        valid_extreme_obs,
        spurious_obs,
        missed_event_obs,
        wx_intensity: wx_mult,
    }
}
