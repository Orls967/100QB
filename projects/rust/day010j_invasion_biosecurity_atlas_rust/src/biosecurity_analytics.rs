//! Additional biosecurity analytics: role vulnerability matrix, pathway risk, and collateral frontier.

use crate::config::{
    ECOSYSTEMS, INTRO_PATTERNS, N_ECOS, N_ROLES, ROLES, STRATEGIES, SURVEILLANCES,
};
use crate::entities_registry::{entities_10j, EntityStatus};
use crate::io::RunContext;
use crate::model::{run_biosecurity_sim, SimParams10j};
use crate::stats::{fmt_fp4, fp_div, max64};

pub fn write_biosecurity_analytics(ctx: &mut RunContext) -> usize {
    let mut files = 0usize;
    let ents = entities_10j();

    // 1. Role x Ecosystem vulnerability & count matrix (16 roles x 4 ecosystems)
    let mut role_rows = Vec::with_capacity(N_ROLES * N_ECOS);
    for r in 0..N_ROLES {
        for e in 0..N_ECOS {
            let mut cnt = 0i64;
            let mut vuln_sum = 0i64;
            let mut intro_cnt = 0i64;
            for ent in ents.iter() {
                if ent.role_id == r && ent.home_eco == e {
                    cnt += 1;
                    vuln_sum += ent.vulnerability_fp;
                    if ent.status == EntityStatus::Introduced {
                        intro_cnt += 1;
                    }
                }
            }
            let mean_v = if cnt > 0 { vuln_sum / cnt } else { 0 };
            role_rows.push(vec![
                ROLES[r].code.to_string(),
                ECOSYSTEMS[e].code.to_string(),
                format!("{cnt}"),
                format!("{intro_cnt}"),
                fmt_fp4(mean_v),
            ]);
        }
    }
    ctx.write_csv(
        "S28",
        "s28_role_eco_vulnerability.csv",
        &[
            "role_code",
            "eco_code",
            "cohort_count",
            "introduced_count",
            "mean_vulnerability",
        ],
        &role_rows,
        "stage_csv",
    );
    files += 1;

    // 2. Non-target collateral vs invader suppression frontier across 8 strategies
    let mut front_rows = Vec::with_capacity(8);
    let r_base = run_biosecurity_sim(SimParams10j::default_for(6, 1, 2, 2, 1, 0));
    for bi in 0..8 {
        let r = run_biosecurity_sim(SimParams10j::default_for(6, 1, 2, 2, 1, bi));
        let suppr = max64(0, r_base.total_invader_fp - r.total_invader_fp);
        let eff_ratio = fp_div(suppr, max64(1, r.nontarget_impact_fp + 10000));
        front_rows.push(vec![
            STRATEGIES[bi].code.to_string(),
            fmt_fp4(suppr),
            fmt_fp4(r.nontarget_impact_fp),
            fmt_fp4(eff_ratio),
            fmt_fp4(r.action_cost_fp),
        ]);
    }
    ctx.write_csv(
        "S38",
        "s38_nontarget_frontier.csv",
        &[
            "strat_id",
            "invader_suppressed",
            "nontarget_collateral",
            "suppression_per_collateral",
            "action_cost",
        ],
        &front_rows,
        "stage_csv",
    );
    files += 1;

    // 3. Pathway x Surveillance detection matrix
    let mut ps_rows = Vec::with_capacity(32);
    for pi in 0..8 {
        for ui in 0..4 {
            let r = run_biosecurity_sim(SimParams10j::default_for(pi, 1, 2, ui, 1, 3));
            ps_rows.push(vec![
                INTRO_PATTERNS[pi].code.to_string(),
                SURVEILLANCES[ui].code.to_string(),
                fmt_fp4(r.mean_detection_step_fp),
                fmt_fp4(r.total_invader_fp),
                format!("{}", r.ecos_affected),
            ]);
        }
    }
    ctx.write_csv(
        "S38",
        "s38_pathway_surveillance_matrix.csv",
        &[
            "intro_id",
            "surv_id",
            "mean_detect_step",
            "total_invader",
            "ecos_affected",
        ],
        &ps_rows,
        "stage_csv",
    );
    files += 1;

    files
}
