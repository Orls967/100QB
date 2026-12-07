use crate::model::TraceEntry;
use crate::pairs::{evaluate_all_pairs, WorkerScratch};
use crate::registry::{
    Registry, DIRECTED_PAIRS, ENTITIES_PER_ECO, NUM_CLUSTERS, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES,
    NUM_TIME_STEPS,
};

pub fn check_registry(reg: &Registry) -> (usize, usize) {
    if reg.entities.len() != NUM_ENTITIES || reg.roles.len() != NUM_ROLES {
        return (NUM_ROLES, 0);
    }
    let mut r_cnt = [0usize; NUM_ROLES];
    let mut e_cnt = [0usize; NUM_ECOSYSTEMS];
    for e in &reg.entities {
        if e.role_id >= NUM_ROLES || e.ecosystem_id >= NUM_ECOSYSTEMS {
            return (NUM_ROLES, 0);
        }
        r_cnt[e.role_id] += 1;
        e_cnt[e.ecosystem_id] += 1;
    }
    for &ec in &e_cnt {
        if ec != ENTITIES_PER_ECO {
            return (NUM_ROLES, 0);
        }
    }
    let unused = r_cnt.iter().filter(|&&c| c == 0).count();
    let min_c = r_cnt.iter().copied().min().unwrap_or(0);
    (unused, min_c)
}

pub fn verify_reference_trace(traces: &[TraceEntry]) -> bool {
    if traces.is_empty() {
        return false;
    }
    for t in traces {
        if t.tick >= NUM_TIME_STEPS || t.cluster_id >= NUM_CLUSTERS {
            return false;
        }
        if t.waiting_cases < 0 || t.referral_queue < 0 || t.avail_amb_hours < 0 {
            return false;
        }
        if !matches!(
            t.event_tag,
            "case_abandoned" | "referral_expired" | "teleconsult_transfer"
        ) {
            return false;
        }
    }
    true
}

pub fn verify_hand_fixtures(reg: &Registry) -> bool {
    let mut scratch = WorkerScratch::new();
    let full = evaluate_all_pairs(reg, 0, &mut scratch, None);
    if full.observed_pairs != DIRECTED_PAIRS || full.missing_pairs != 0 || full.self_pairs != 0 {
        return false;
    }
    let hole = evaluate_all_pairs(reg, 0, &mut scratch, Some((3, 17)));
    if hole.observed_pairs != DIRECTED_PAIRS - 1 || hole.missing_pairs != 1 || hole.self_pairs != 0 {
        return false;
    }
    // Sensitivity fixture: modified entity attribute changes pair_flux_index
    let mut mod_reg = Registry::build();
    mod_reg.entities[0].base_capacity += 5.0;
    let sens = evaluate_all_pairs(&mod_reg, 0, &mut scratch, None);
    (sens.pair_flux_index - full.pair_flux_index).abs() > 1e-9
}
