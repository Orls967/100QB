//! Self-test suite and unit tests for day010j (Rust).

use crate::config::{
    N_BASELINE, N_ECOS, N_ENTITIES, N_ROLES, ROLES, ROLE_PREDATOR, ROLE_PREY, STRATEGIES,
};
use crate::entities_registry::{entities_10j, EntityStatus};
use crate::fixtures::verify_all_bio_fixtures;
use crate::model::{run_biosecurity_sim, SimParams10j};
use crate::rng::{fnv1a_bytes, sample_crn_shock, Xoshiro256pp, FNV_OFFSET, MASTER_SEED};
use crate::scenario::{build_factorial_jobs, run_factorial};
use crate::stats::{fmt_fp4, jain_equity_fp, max64};
use crate::svg::{render_bar_svg, validate_svg_xml};

#[derive(Clone)]
pub struct SelftestOutcome10j {
    pub rng_ref_u64: u64,
    pub zero_intro_inv_fp: i64,
    pub chronic_b0_inv_fp: i64,
    pub chronic_b7_inv_fp: i64,
    pub budget_units_fp: i64,
    pub jain_bal_fp: i64,
    pub jain_skew_fp: i64,
    pub all_ok: bool,
}

pub fn run_selftest() -> Result<SelftestOutcome10j, String> {
    let mut rng = Xoshiro256pp::new(MASTER_SEED);
    let u1 = rng.next_u64();
    let u2 = rng.next_u64();
    if u1 == 0 || u2 == 0 || u1 == u2 {
        return Err("rng degenerate".into());
    }

    let ents = entities_10j();
    if ents.len() != N_ENTITIES {
        return Err(format!("expected 192 entities, got {}", ents.len()));
    }
    let mut eco_counts = [0usize; N_ECOS];
    let mut base_count = 0usize;
    let mut used_roles = 0u16;
    for (id, ent) in ents.iter().enumerate() {
        if ent.id != id || ent.home_eco >= N_ECOS || ent.role_id >= N_ROLES {
            return Err(format!("invalid entity {id}"));
        }
        eco_counts[ent.home_eco] += 1;
        used_roles |= 1u16 << ent.role_id;
        if id < N_BASELINE {
            if !ent.is_baseline_10i || ent.status != EntityStatus::Native {
                return Err(format!("baseline entity {id} altered"));
            }
            base_count += 1;
        }
    }
    if base_count != 128 || used_roles != 0xFFFF || eco_counts != [48, 48, 48, 48] {
        return Err("registry invariant failed".into());
    }
    if ROLES[ROLE_PREY].code != "PREY"
        || !ROLES[ROLE_PREY].is_wator_baseline
        || ROLES[ROLE_PREDATOR].code != "PREDATOR"
        || !ROLES[ROLE_PREDATOR].is_wator_baseline
    {
        return Err("wator baseline mismatch".into());
    }

    // Zero introduction control -> 0 invasion
    let r_zero = run_biosecurity_sim(SimParams10j::default_for(0, 0, 2, 2, 1, 0));
    if r_zero.total_invader_fp != 0 || r_zero.ecos_affected != 0 || r_zero.negative_states > 0 {
        return Err("zero intro control failed".into());
    }

    // Chronic invasion B0 vs B7
    let r_b0 = run_biosecurity_sim(SimParams10j::default_for(7, 1, 3, 2, 1, 0));
    let r_b7 = run_biosecurity_sim(SimParams10j::default_for(7, 1, 3, 2, 1, 7));
    if r_b7.total_invader_fp >= r_b0.total_invader_fp
        || r_b0.negative_states > 0
        || r_b7.negative_states > 0
    {
        return Err("integrated strategy failed to reduce invader biomass".into());
    }

    // Equal budget parity (B1..B7 == 120.0000)
    for b in 1..8 {
        if STRATEGIES[b].budget_cost_fp != 1_200_000 {
            return Err("budget mismatch".into());
        }
    }

    let (_, fix_err) = verify_all_bio_fixtures()?;
    if fix_err != 0 {
        return Err("biosecurity fixtures err != 0".into());
    }

    if fmt_fp4(-12345) != "-1.2345" || fmt_fp4(50) != "0.0050" {
        return Err("fmt_fp4 mismatch".into());
    }
    let svg = render_bar_svg("Test", "Sub", &["A", "B"], &[5000, 8000], "u");
    if !validate_svg_xml(&svg) {
        return Err("svg validation failed".into());
    }

    let j_bal = jain_equity_fp(&[10000, 10000, 10000, 10000]);
    let j_skew = jain_equity_fp(&[10000, 4000, 4000, 4000]);
    if j_bal <= j_skew {
        return Err("jain ordering failed".into());
    }
    let _ = max64(0, 1);

    Ok(SelftestOutcome10j {
        rng_ref_u64: u1,
        zero_intro_inv_fp: r_zero.total_invader_fp,
        chronic_b0_inv_fp: r_b0.total_invader_fp,
        chronic_b7_inv_fp: r_b7.total_invader_fp,
        budget_units_fp: 1_200_000,
        jain_bal_fp: j_bal,
        jain_skew_fp: j_skew,
        all_ok: true,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_selftest() {
        let st = run_selftest().expect("selftest");
        assert!(st.all_ok);
    }

    #[test]
    fn test_worker_parity_small() {
        let jobs = build_factorial_jobs(true);
        let hash_for = |w: usize| {
            let recs = run_factorial(&jobs, w);
            let mut h = FNV_OFFSET;
            for r in recs {
                let line = format!(
                    "{}:{}:{}",
                    fmt_fp4(r.est_prob_fp),
                    fmt_fp4(r.mangrove_spread),
                    fmt_fp4(r.coral_est)
                );
                h = fnv1a_bytes(line.as_bytes(), h);
            }
            h
        };
        let h1 = hash_for(1);
        let h2 = hash_for(2);
        let h4 = hash_for(4);
        assert_eq!(h1, h2);
        assert_eq!(h2, h4);
    }

    #[test]
    fn test_crn_deterministic() {
        assert_eq!(sample_crn_shock(3, 19), sample_crn_shock(3, 19));
    }
}
