use crate::registry::{ECOSYSTEM_NAMES, NUM_ECOSYSTEMS};

#[derive(Clone, Debug)]
pub struct EcosystemBenchmark {
    pub eco_id: usize,
    pub name: &'static str,
    pub obs_mult: f64,
    pub hazard_mult: f64,
    pub repair_priority: f64,
    pub bw_mult: f64,
    pub control_obs_score: f64,
    pub control_skill_score: f64,
    pub primary_objective: &'static str,
}

pub fn evaluate_ecosystem_benchmarks() -> Vec<EcosystemBenchmark> {
    let mut out = Vec::with_capacity(NUM_ECOSYSTEMS);
    for (eco_id, &eco_name) in ECOSYSTEM_NAMES.iter().enumerate().take(NUM_ECOSYSTEMS) {
        let f = eco_id as f64;
        let obs_mult = 0.72 + 0.045 * ((eco_id * 7 + 3) % 19) as f64;
        let hazard_mult = 0.78 + 0.038 * ((eco_id * 5 + 1) % 17) as f64;
        let repair_priority = 0.70 + 0.042 * ((eco_id * 3 + 2) % 13) as f64;
        let bw_mult = 0.80 + 0.035 * ((eco_id * 11 + 4) % 15) as f64;
        let co = (obs_mult * 105.0) / bw_mult + 1.4 * f;
        let cs = (repair_priority / hazard_mult) * 85.0 + 0.9 * f;
        let obj = match eco_id % 5 {
            0 => "maximize_station_coverage",
            1 => "minimize_forecast_rmse",
            2 => "preserve_extreme_events",
            3 => "sustain_relay_bandwidth",
            _ => "reduce_sensor_downtime",
        };
        out.push(EcosystemBenchmark {
            eco_id,
            name: eco_name,
            obs_mult,
            hazard_mult,
            repair_priority,
            bw_mult,
            control_obs_score: co,
            control_skill_score: cs,
            primary_objective: obj,
        });
    }
    out
}

pub fn verify_ecosystem_distinctness(profiles: &[EcosystemBenchmark]) -> usize {
    let mut distinct = 0usize;
    for i in 0..profiles.len() {
        let mut uniq = true;
        for j in 0..i {
            if (profiles[i].control_obs_score - profiles[j].control_obs_score).abs() < 0.2
                && (profiles[i].control_skill_score - profiles[j].control_skill_score).abs() < 0.2
            {
                uniq = false;
                break;
            }
        }
        if uniq {
            distinct += 1;
        }
    }
    distinct
}
