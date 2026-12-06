use crate::registry::{Registry, ENTITIES_PER_ECO, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES, NUM_TIME_STEPS};

#[derive(Clone, Debug)]
pub struct RegistryAudit {
    pub entities: usize,
    pub roles: usize,
    pub ecosystems: usize,
    pub unused_roles: usize,
    pub min_role_usage: usize,
    pub invalid_entities: usize,
    pub ok: bool,
}

pub fn check_registry(reg: &Registry) -> RegistryAudit {
    let mut unused_roles = 0usize;
    let mut min_role_usage = NUM_ENTITIES;
    for &c in &reg.role_counts {
        if c == 0 {
            unused_roles += 1;
        }
        if c < min_role_usage {
            min_role_usage = c;
        }
    }
    let mut invalid_entities = 0usize;
    for &c in &reg.eco_counts {
        if c != ENTITIES_PER_ECO {
            invalid_entities += 1;
        }
    }
    for ent in &reg.entities {
        if ent.role_id >= NUM_ROLES || ent.ecosystem_id >= NUM_ECOSYSTEMS {
            invalid_entities += 1;
        }
    }
    let ok = unused_roles == 0 && min_role_usage >= 3 && invalid_entities == 0;
    RegistryAudit {
        entities: reg.entities.len(),
        roles: reg.roles.len(),
        ecosystems: reg.ecosystems.len(),
        unused_roles,
        min_role_usage,
        invalid_entities,
        ok,
    }
}

pub fn verify_reference_trace(
    scenarios: &[&str],
    ticks: &[usize],
    events: &[&str],
) -> Result<(), String> {
    if ticks.is_empty() || ticks.len() != events.len() || ticks.len() != scenarios.len() {
        return Err("invalid trace lengths".to_string());
    }
    let mut prev_sc = "";
    let mut prev_tick: isize = -1;
    for (i, &tk) in ticks.iter().enumerate() {
        if scenarios[i] != prev_sc {
            prev_sc = scenarios[i];
            prev_tick = -1;
        }
        if (tk as isize) < prev_tick || tk >= NUM_TIME_STEPS {
            return Err(format!("invalid trace tick at {i}: {tk}"));
        }
        if events[i].is_empty() {
            return Err(format!("empty event at {i}"));
        }
        prev_tick = tk as isize;
    }
    Ok(())
}
