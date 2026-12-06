use crate::catalogs::verify_all_catalogs;
use crate::model::TraceEntry;
use crate::pairs::{evaluate_all_pairs, WorkerScratch};
use crate::registry::{
    Registry, DIRECTED_PAIRS, ENTITIES_PER_ECO, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES,
    NUM_TIME_STEPS,
};

pub fn check_registry(reg: &Registry) -> (usize, usize) {
    if reg.entities.len() != NUM_ENTITIES || reg.roles.len() != NUM_ROLES {
        return (NUM_ROLES, 0);
    }
    let mut role_counts = [0usize; NUM_ROLES];
    let mut eco_counts = [0usize; NUM_ECOSYSTEMS];
    for e in &reg.entities {
        if e.role_id >= NUM_ROLES || e.ecosystem_id >= NUM_ECOSYSTEMS {
            return (NUM_ROLES, 0);
        }
        role_counts[e.role_id] += 1;
        eco_counts[e.ecosystem_id] += 1;
    }
    for &ec in &eco_counts {
        if ec != ENTITIES_PER_ECO {
            return (NUM_ROLES, 0);
        }
    }
    let unused = role_counts.iter().filter(|&&c| c == 0).count();
    let min_c = role_counts.iter().copied().min().unwrap_or(0);
    (unused, min_c)
}

pub fn verify_reference_trace(traces: &[TraceEntry]) -> bool {
    if traces.is_empty() {
        return false;
    }
    for t in traces {
        if t.tick >= NUM_TIME_STEPS || t.eco_id >= NUM_ECOSYSTEMS {
            return false;
        }
        if t.suspended_load < 0 || t.bed_deposit < 0 || t.dredged_spoil < 0 || t.fund_balance < 0 {
            return false;
        }
        if !matches!(
            t.event_tag,
            "transport_tick" | "flood_exceedance" | "dredge_campaign"
        ) {
            return false;
        }
    }
    true
}

pub fn verify_hand_fixtures(reg: &Registry) -> bool {
    if !verify_all_catalogs() {
        return false;
    }
    let mut scratch = WorkerScratch::new();
    let hole = evaluate_all_pairs(&reg.entities, reg, 0, &mut scratch, Some((10, 20)));
    if hole.observed_pairs != DIRECTED_PAIRS - 1 || hole.missing_pairs != 1 || hole.self_pairs != 0 {
        return false;
    }
    let full = evaluate_all_pairs(&reg.entities, reg, 0, &mut scratch, None);
    if full.observed_pairs != DIRECTED_PAIRS || full.missing_pairs != 0 || full.self_pairs != 0 {
        return false;
    }
    let mut perturbed = reg.entities.clone();
    perturbed[0].base_erodibility += 1.5;
    let pert_res = evaluate_all_pairs(&perturbed, reg, 0, &mut scratch, None);
    (pert_res.total_flux_index - full.total_flux_index).abs() > 1e-6
}
