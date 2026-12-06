use crate::registry::{ECOSYSTEM_NAMES, NUM_ECOSYSTEMS};

#[derive(Clone, Debug)]
pub struct EcosystemBenchmark {
    pub eco_id: usize,
    pub name: &'static str,
    pub erosion_mult: f64,
    pub capacity_mult: f64,
    pub trap_eff_base: f64,
    pub flood_margin_m: f64,
    pub dredge_priority_bias: f64,
    pub control_load_score: f64,
    pub control_flood_risk: f64,
    pub primary_objective: &'static str,
}

pub fn ecosystem_profiles() -> Vec<EcosystemBenchmark> {
    let mut out = Vec::with_capacity(NUM_ECOSYSTEMS);
    for (eco_id, &eco_name) in ECOSYSTEM_NAMES.iter().enumerate().take(NUM_ECOSYSTEMS) {
        let f = eco_id as f64;
        let erosion_mult = 0.65 + 0.045 * ((eco_id * 7 + 3) % 19) as f64;
        let capacity_mult = 0.72 + 0.042 * ((eco_id * 5 + 1) % 17) as f64;
        let trap_eff_base = 0.06 + 0.025 * ((eco_id * 3 + 2) % 11) as f64;
        let flood_margin_m = 1.10 + 0.07 * ((eco_id * 11 + 4) % 13) as f64;
        let dredge_priority_bias = 0.80 + 0.05 * ((eco_id * 13 + 1) % 15) as f64;
        let control_load_score = (erosion_mult * 110.0) / capacity_mult + 1.5 * f;
        let control_flood_risk = (erosion_mult / (capacity_mult * flood_margin_m)) * 100.0 + 0.8 * f;
        let primary_objective = match eco_id % 5 {
            0 => "minimize_erosion_pulse",
            1 => "prevent_delta_aggradation",
            2 => "maintain_harbor_draft",
            3 => "protect_canal_intake",
            _ => "balance_spoil_and_habitat",
        };
        out.push(EcosystemBenchmark {
            eco_id,
            name: eco_name,
            erosion_mult,
            capacity_mult,
            trap_eff_base,
            flood_margin_m,
            dredge_priority_bias,
            control_load_score,
            control_flood_risk,
            primary_objective,
        });
    }
    out
}

pub fn evaluate_ecosystem_benchmarks() -> Vec<EcosystemBenchmark> {
    ecosystem_profiles()
}

pub fn verify_ecosystem_distinctness(profiles: &[EcosystemBenchmark]) -> usize {
    let mut distinct = 0usize;
    for i in 0..profiles.len() {
        let mut unique = true;
        for j in 0..i {
            let dl = (profiles[i].control_load_score - profiles[j].control_load_score).abs();
            let df = (profiles[i].control_flood_risk - profiles[j].control_flood_risk).abs();
            if dl < 0.25 && df < 0.25 {
                unique = false;
                break;
            }
        }
        if unique {
            distinct += 1;
        }
    }
    distinct
}
