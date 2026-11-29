//! Per-ecosystem biosecurity diagnostics: roles, 8-strategy comparison, intro & surv*resp matrices.

use crate::config::{
    ECOSYSTEMS, INTRO_PATTERNS, N_ECOS, RESPONSE_TIMES, ROLES, STRATEGIES, SURVEILLANCES,
};
use crate::entities_registry::entities_10j;
use crate::io::RunContext;
use crate::model::{run_biosecurity_sim, SimParams10j};
use crate::stats::fmt_fp4;

pub fn write_per_eco_biosecurity_audits(ctx: &mut RunContext) -> usize {
    let mut files_written = 0usize;
    let ents = entities_10j();

    for e in 0..N_ECOS {
        let eco = &ECOSYSTEMS[e];
        // 1. Per-ecosystem 48-entity inventory (32 baseline + 16 extra)
        let mut ent_rows = Vec::new();
        for ent in ents.iter() {
            if ent.home_eco == e {
                ent_rows.push(vec![
                    ent.code.clone(),
                    ROLES[ent.role_id].code.to_string(),
                    ent.status.as_str().to_string(),
                    format!("{}", ent.is_baseline_10i),
                    fmt_fp4(ent.init_biomass_fp),
                    fmt_fp4(ent.vulnerability_fp),
                    fmt_fp4(ent.detection_rate_fp),
                ]);
            }
        }
        ctx.write_csv(
            "S30",
            &format!("ecosystems/{}/entities_{}.csv", eco.slug, eco.slug),
            &[
                "entity_id",
                "role_code",
                "status",
                "is_baseline_10i",
                "init_bio",
                "vulnerability",
                "detect_rate",
            ],
            &ent_rows,
            "eco_csv",
        );
        files_written += 1;

        // 2. Per-ecosystem 8-strategy response under ecosystem-targeted introduction
        let pi = e + 1;
        let mut strat_rows = Vec::new();
        for bi in 0..8 {
            let r = run_biosecurity_sim(SimParams10j::default_for(pi, 1, 2, 2, 1, bi));
            strat_rows.push(vec![
                STRATEGIES[bi].code.to_string(),
                fmt_fp4(r.action_cost_fp),
                fmt_fp4(r.eco[e].native_final_fp),
                fmt_fp4(r.eco[e].invader_peak_fp),
                format!("{}", r.eco[e].detected_step),
                format!("{}", r.eco[e].recovery_steps),
                fmt_fp4(r.eco[e].primary_metric_fp),
                fmt_fp4(r.eco[e].second_metric_fp),
                fmt_fp4(r.eco[e].third_metric_fp),
            ]);
        }
        ctx.write_csv(
            "S30",
            &format!("ecosystems/{}/strategies_{}.csv", eco.slug, eco.slug),
            &[
                "strat_id",
                "action_cost",
                "native_final",
                "invader_peak",
                "detect_step",
                "recov_steps",
                "primary",
                "secondary",
                "tertiary",
            ],
            &strat_rows,
            "eco_csv",
        );
        files_written += 1;

        // 3. 8 introduction patterns (B0 vs B7)
        let mut intro_rows = Vec::new();
        for p_idx in 0..8 {
            let r0 = run_biosecurity_sim(SimParams10j::default_for(p_idx, 1, 2, 2, 1, 0));
            let r7 = run_biosecurity_sim(SimParams10j::default_for(p_idx, 1, 2, 2, 1, 7));
            intro_rows.push(vec![
                INTRO_PATTERNS[p_idx].code.to_string(),
                fmt_fp4(r0.eco[e].invader_peak_fp),
                fmt_fp4(r7.eco[e].invader_peak_fp),
                fmt_fp4(r0.eco[e].primary_metric_fp),
                fmt_fp4(r7.eco[e].primary_metric_fp),
            ]);
        }
        ctx.write_csv(
            "S38",
            &format!("ecosystems/{}/intro_matrix_{}.csv", eco.slug, eco.slug),
            &[
                "intro_id",
                "b0_inv_peak",
                "b7_inv_peak",
                "b0_primary",
                "b7_primary",
            ],
            &intro_rows,
            "eco_csv",
        );
        files_written += 1;

        // 4. 4 surveillance x 4 response lag matrix
        let mut sr_rows = Vec::new();
        for ui in 0..4 {
            for li in 0..4 {
                let r = run_biosecurity_sim(SimParams10j::default_for(6, 1, 2, ui, li, 3));
                sr_rows.push(vec![
                    SURVEILLANCES[ui].code.to_string(),
                    RESPONSE_TIMES[li].code.to_string(),
                    format!("{}", r.eco[e].detected_step),
                    fmt_fp4(r.eco[e].invader_peak_fp),
                    fmt_fp4(r.eco[e].primary_metric_fp),
                ]);
            }
        }
        ctx.write_csv(
            "S38",
            &format!("ecosystems/{}/surv_resp_matrix_{}.csv", eco.slug, eco.slug),
            &[
                "surv_id",
                "resp_id",
                "detect_step",
                "inv_peak",
                "primary_metric",
            ],
            &sr_rows,
            "eco_csv",
        );
        files_written += 1;
    }
    files_written
}
