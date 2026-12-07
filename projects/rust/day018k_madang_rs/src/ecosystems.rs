use crate::registry::{ECOSYSTEM_NAMES, NUM_ECOSYSTEMS};

#[derive(Clone, Debug)]
pub struct EcosystemBenchmark {
    pub eco_id: usize,
    pub name: &'static str,
    pub arrival_mult: f64,
    pub local_resolve_base: f64,
    pub road_fragility_mult: f64,
    pub amb_hour_mult: f64,
    pub control_local_score: f64,
    pub control_referral_score: f64,
    pub primary_objective: &'static str,
}

pub fn evaluate_ecosystem_benchmarks() -> Vec<EcosystemBenchmark> {
    let mut out = Vec::with_capacity(NUM_ECOSYSTEMS);
    for (eco_id, &name) in ECOSYSTEM_NAMES.iter().enumerate().take(NUM_ECOSYSTEMS) {
        let f = eco_id as f64;
        let arrival_mult = 0.76 + 0.042 * ((eco_id * 7 + 2) % 19) as f64;
        let local_resolve_base = 0.44 + 0.022 * ((eco_id * 5 + 3) % 15) as f64;
        let road_fragility_mult = 0.72 + 0.045 * ((eco_id * 11 + 1) % 17) as f64;
        let amb_hour_mult = 0.80 + 0.036 * ((eco_id * 3 + 4) % 13) as f64;
        let cls = (arrival_mult * local_resolve_base * 110.0) + 1.3 * f;
        let crs = (amb_hour_mult / road_fragility_mult) * 75.0 + 0.8 * f;
        let obj = match eco_id % 5 {
            0 => "maximize_local_teleconsult",
            1 => "minimize_severe_wait",
            2 => "reduce_referral_expiry",
            3 => "cut_transfer_delay",
            _ => "improve_cluster_equity",
        };
        out.push(EcosystemBenchmark {
            eco_id,
            name,
            arrival_mult,
            local_resolve_base,
            road_fragility_mult,
            amb_hour_mult,
            control_local_score: cls,
            control_referral_score: crs,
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
            let d1 = (profiles[i].control_local_score - profiles[j].control_local_score).abs();
            let d2 = (profiles[i].control_referral_score - profiles[j].control_referral_score).abs();
            if d1 < 1e-4 && d2 < 1e-4 {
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
