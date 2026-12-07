use crate::catalogs::STATION_SPECS;
use crate::ecosystems::EcosystemBenchmark;
use crate::registry::{Registry, NUM_CLUSTERS, NUM_ECOSYSTEMS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{capacity_spec, ScenarioParams};
use crate::sensing::NetworkState;

pub struct FailureStepOut {
    pub deployed_sensors: i64,
    pub repaired_sensors: i64,
    pub failed_sensors: i64,
    pub retired_sensors: i64,
    pub sensor_downtime_tick: i64,
}

pub fn fail_and_repair_sensors(
    tick: usize,
    sc: &ScenarioParams,
    reg: &Registry,
    eco_profiles: &[EcosystemBenchmark],
    cluster_wx_shock: &[f64; NUM_CLUSTERS],
    rng: &mut Xoshiro256Pp,
    state: &mut NetworkState,
) -> FailureStepOut {
    let cap = capacity_spec(sc.cap_level);

    // 1. Deploy redundant sensors (POL_1 or POL_8) at initial ticks
    let mut deployed_sensors = 0i64;
    if (sc.policy == 1 || sc.policy == 8) && tick < 20 && tick.is_multiple_of(2) {
        for eco_id in 0..NUM_ECOSYSTEMS {
            let add_s = if sc.policy == 8 && eco_id >= 15 { 0 } else { 1 };
            state.operational_sensors[eco_id] += add_s;
            deployed_sensors += add_s;
        }
    }

    // 2. Sensor failures (Weibull/Poisson hazard modulated by SENSOR_0..4, D1, D3, D4, POL_2, POL_8)
    let mut failed_sensors = 0i64;
    let mut retired_sensors = 0i64;

    let base_haz = match sc.sensor_regime {
        0 => 0.012,
        1 => 0.022,
        2 => 0.026,
        3 => 0.028,
        _ => 0.030,
    };

    for (eco_id, prof) in eco_profiles.iter().enumerate().take(NUM_ECOSYSTEMS) {
        let cl = reg.eco_clusters[eco_id];
        let op = state.operational_sensors[eco_id];
        if op <= 1 {
            continue;
        }
        let mut haz = base_haz * prof.hazard_mult * (STATION_SPECS[eco_id].weibull_shape / 1.8);
        if sc.sensor_regime == 3 && (tick % 45 < 10) {
            haz *= 1.65;
        }
        if sc.sensor_regime == 4 {
            haz *= cluster_wx_shock[cl];
        }
        if (sc.disruption == 1 || sc.disruption == 9) && (140..190).contains(&tick) && cl <= 2 {
            haz *= 1.60;
        }
        if sc.disruption == 4 && (210..420).contains(&tick) && (1..=3).contains(&cl) {
            haz *= 1.55;
        }
        if sc.policy == 2 || sc.policy == 8 {
            haz *= 0.65; // Preventive maintenance lowers hazard
        }

        let mut fail_cnt = rng.poisson((op as f64) * haz * 0.25);
        if sc.disruption == 3 && tick == 180 && eco_id < 15 {
            fail_cnt += 3; // Batch failure
        }
        let clamped_fail = fail_cnt.min(op - 1).max(0);
        if clamped_fail > 0 {
            state.operational_sensors[eco_id] -= clamped_fail;
            // Small fraction retired permanently, rest enter failed pool for repair
            let ret = if tick.is_multiple_of(19) { 1.min(clamped_fail) } else { 0 };
            retired_sensors += ret;
            state.failed_sensors[eco_id] += clamped_fail - ret;
            failed_sensors += clamped_fail - ret;
        }
    }

    // 3. Limited repair crews (D6_BudgetCut, D7_AccessBlocked, POL_2, RULE_0..5)
    let mut crew_cap = cap.repair_crews * 2;
    if sc.disruption == 6 && (420..630).contains(&tick) {
        crew_cap = (crew_cap as f64 * 0.55).round() as i64;
    }
    if sc.policy == 2 {
        crew_cap = (crew_cap as f64 * 0.85).round() as i64; // Preventive maintenance uses crew time
    }

    let mut repaired_sensors = 0i64;
    for _ in 0..crew_cap.max(0) {
        let mut best_eco: Option<usize> = None;
        let mut best_score = -1.0_f64;
        for (eco_id, prof) in eco_profiles.iter().enumerate().take(NUM_ECOSYSTEMS) {
            if state.failed_sensors[eco_id] <= 0 {
                continue;
            }
            if sc.disruption == 7 && (310..350).contains(&tick) && reg.eco_clusters[eco_id] == 0 {
                continue; // Access blocked to mountain cluster
            }
            let f_cnt = state.failed_sensors[eco_id] as f64;
            let op_cnt = state.operational_sensors[eco_id] as f64;
            let score = match sc.rule {
                0 => f_cnt / (op_cnt + 1.0),
                1 => f_cnt * prof.obs_mult,
                2 => f_cnt / STATION_SPECS[eco_id].repair_hours_base,
                3 => f_cnt * (1.0 + prof.repair_priority),
                4 => f_cnt * 2.0,
                _ => f_cnt * (0.8 + 0.4 * ((tick as f64) * 0.03).sin().abs()),
            };
            if score > best_score {
                best_score = score;
                best_eco = Some(eco_id);
            }
        }
        if let Some(eco) = best_eco {
            state.failed_sensors[eco] -= 1;
            state.operational_sensors[eco] += 1;
            repaired_sensors += 1;
        } else {
            break;
        }
    }

    let mut sensor_downtime_tick = 0i64;
    for eco_id in 0..NUM_ECOSYSTEMS {
        let tot = state.operational_sensors[eco_id] + state.failed_sensors[eco_id];
        state.field_coverage[eco_id] = if tot > 0 {
            (state.operational_sensors[eco_id] as f64) / (tot as f64)
        } else {
            0.0
        };
        if state.failed_sensors[eco_id] > 0 {
            sensor_downtime_tick += state.failed_sensors[eco_id];
            if state.downtime_start[eco_id] < 0 {
                state.downtime_start[eco_id] = tick as i32;
            }
        } else if state.downtime_start[eco_id] >= 0 {
            let dur = (tick as i64) - i64::from(state.downtime_start[eco_id]);
            if dur > 0 {
                state.recovery_sum_ticks += dur;
                state.recovery_events += 1;
            }
            state.downtime_start[eco_id] = -1;
        }
    }

    FailureStepOut {
        deployed_sensors,
        repaired_sensors,
        failed_sensors,
        retired_sensors,
        sensor_downtime_tick,
    }
}
