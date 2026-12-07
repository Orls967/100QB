use crate::catalogs::STATION_SPECS;
use crate::registry::NUM_ECOSYSTEMS;
use crate::scenarios::{capacity_spec, ScenarioParams};
use crate::sensing::{NetworkState, SensingStepOut};

pub struct AssimilationStepOut {
    pub assimilated_obs: i64,
    pub rejected_obs: i64,
    pub spurious_assimilated: i64,
    pub rejected_valid_extreme: i64,
    pub coverage_ratio: f64,
}

pub fn interpolate_and_assimilate_fields(
    sc: &ScenarioParams,
    sens: &SensingStepOut,
    state: &mut NetworkState,
) -> AssimilationStepOut {
    let cap = capacity_spec(sc.cap_level);
    let mut assim_budget = (cap.assim_compute_cap as f64 * 1.15).round() as i64;
    if sc.policy == 5 {
        assim_budget = (assim_budget as f64 * 0.92).round() as i64; // Ensemble compute overhead
    }

    let total_pending: i64 = state.pending_obs.iter().sum();
    let processable = total_pending.min(assim_budget).min(sens.transmitted_bw + 40).max(0);

    // Quality Control (POL_4 StrictQC rejects more spurious data, but also rejects more valid extremes)
    let rej_rate = if sc.policy == 4 { 0.24 } else { 0.10 };
    let mut rejected_obs = ((processable as f64) * rej_rate).round() as i64;
    let assimilated_obs = (processable - rejected_obs).max(0);
    rejected_obs = processable - assimilated_obs;

    // Deduct processed observations from pending_obs across ecosystems
    let mut rem = processable;
    for eco_id in 0..NUM_ECOSYSTEMS {
        let take = rem.min(state.pending_obs[eco_id]);
        state.pending_obs[eco_id] -= take;
        rem -= take;
        if rem == 0 {
            break;
        }
    }

    let spurious_pass_frac = if sc.policy == 4 { 0.22 } else { 0.65 };
    let valid_ext_rej_frac = if sc.policy == 4 { 0.42 } else { 0.14 };

    let spurious_assimilated = ((sens.spurious_obs as f64) * spurious_pass_frac).round() as i64;
    let rejected_valid_extreme = ((sens.valid_extreme_obs as f64) * valid_ext_rej_frac).round() as i64;

    let mut cov_sum = 0.0_f64;
    for (eco_id, spec) in STATION_SPECS.iter().enumerate() {
        cov_sum += state.field_coverage[eco_id] * spec.interp_weight;
    }
    let coverage_ratio = (cov_sum / 22.0).clamp(0.0, 1.0);

    AssimilationStepOut {
        assimilated_obs,
        rejected_obs,
        spurious_assimilated,
        rejected_valid_extreme,
        coverage_ratio,
    }
}
