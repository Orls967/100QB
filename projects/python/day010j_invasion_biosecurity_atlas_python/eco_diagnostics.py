"""Per-ecosystem biosecurity diagnostics: entities, 8-strategy comparison, intro & surv*resp matrices."""

from __future__ import annotations

from config import ECOSYSTEMS, INTRO_PATTERNS, N_ECOS, RESPONSE_TIMES, ROLES, STRATEGIES, SURVEILLANCES
from entities_registry import ENTITIES_10J
from io_ctx import RunContext
from model import SimParams10j, run_biosecurity_sim
from stats import fmt_fp4


def write_per_eco_biosecurity_audits(ctx: RunContext) -> int:
    files_written = 0
    for e in range(N_ECOS):
        eco = ECOSYSTEMS[e]
        ent_rows = []
        for ent in ENTITIES_10J:
            if ent.home_eco == e:
                ent_rows.append([
                    ent.code,
                    ROLES[ent.role_id].code,
                    ent.status,
                    "true" if ent.is_baseline_10i else "false",
                    fmt_fp4(ent.init_biomass_fp),
                    fmt_fp4(ent.vulnerability_fp),
                    fmt_fp4(ent.detection_rate_fp),
                ])
        ctx.write_csv(
            "S30",
            f"ecosystems/{eco.slug}/entities_{eco.slug}.csv",
            ["entity_id", "role_code", "status", "is_baseline_10i", "init_bio", "vulnerability", "detect_rate"],
            ent_rows,
            "eco_csv",
        )
        files_written += 1

        pi = e + 1
        strat_rows = []
        for bi in range(8):
            r = run_biosecurity_sim(SimParams10j.default_for(pi, 1, 2, 2, 1, bi))
            strat_rows.append([
                STRATEGIES[bi].code,
                fmt_fp4(r.action_cost_fp),
                fmt_fp4(r.eco[e].native_final_fp),
                fmt_fp4(r.eco[e].invader_peak_fp),
                str(r.eco[e].detected_step),
                str(r.eco[e].recovery_steps),
                fmt_fp4(r.eco[e].primary_metric_fp),
                fmt_fp4(r.eco[e].second_metric_fp),
                fmt_fp4(r.eco[e].third_metric_fp),
            ])
        ctx.write_csv(
            "S30",
            f"ecosystems/{eco.slug}/strategies_{eco.slug}.csv",
            ["strat_id", "action_cost", "native_final", "invader_peak", "detect_step", "recov_steps", "primary", "secondary", "tertiary"],
            strat_rows,
            "eco_csv",
        )
        files_written += 1

        intro_rows = []
        for p_idx in range(8):
            r0 = run_biosecurity_sim(SimParams10j.default_for(p_idx, 1, 2, 2, 1, 0))
            r7 = run_biosecurity_sim(SimParams10j.default_for(p_idx, 1, 2, 2, 1, 7))
            intro_rows.append([
                INTRO_PATTERNS[p_idx].code,
                fmt_fp4(r0.eco[e].invader_peak_fp),
                fmt_fp4(r7.eco[e].invader_peak_fp),
                fmt_fp4(r0.eco[e].primary_metric_fp),
                fmt_fp4(r7.eco[e].primary_metric_fp),
            ])
        ctx.write_csv(
            "S38",
            f"ecosystems/{eco.slug}/intro_matrix_{eco.slug}.csv",
            ["intro_id", "b0_inv_peak", "b7_inv_peak", "b0_primary", "b7_primary"],
            intro_rows,
            "eco_csv",
        )
        files_written += 1

        sr_rows = []
        for ui in range(4):
            for li in range(4):
                r = run_biosecurity_sim(SimParams10j.default_for(6, 1, 2, ui, li, 3))
                sr_rows.append([
                    SURVEILLANCES[ui].code,
                    RESPONSE_TIMES[li].code,
                    str(r.eco[e].detected_step),
                    fmt_fp4(r.eco[e].invader_peak_fp),
                    fmt_fp4(r.eco[e].primary_metric_fp),
                ])
        ctx.write_csv(
            "S38",
            f"ecosystems/{eco.slug}/surv_resp_matrix_{eco.slug}.csv",
            ["surv_id", "resp_id", "detect_step", "inv_peak", "primary_metric"],
            sr_rows,
            "eco_csv",
        )
        files_written += 1
    return files_written
