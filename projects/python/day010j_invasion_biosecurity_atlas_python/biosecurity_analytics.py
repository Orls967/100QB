"""Additional biosecurity analytics: role vulnerability matrix, pathway risk, and collateral frontier."""

from __future__ import annotations

from config import ECOSYSTEMS, INTRO_PATTERNS, N_ECOS, N_ROLES, ROLES, STRATEGIES, SURVEILLANCES
from entities_registry import ENTITIES_10J
from io_ctx import RunContext
from model import SimParams10j, run_biosecurity_sim
from stats import fmt_fp4, fp_div, max64


def write_biosecurity_analytics(ctx: RunContext) -> int:
    files = 0
    ents = ENTITIES_10J

    # 1. Role x Ecosystem vulnerability & count matrix (16 roles x 4 ecosystems)
    role_rows = []
    for r in range(N_ROLES):
        for e in range(N_ECOS):
            cnt = 0
            vuln_sum = 0
            intro_cnt = 0
            for ent in ents:
                if ent.role_id == r and ent.home_eco == e:
                    cnt += 1
                    vuln_sum += ent.vulnerability_fp
                    if ent.status == "introduced":
                        intro_cnt += 1
            mean_v = vuln_sum // cnt if cnt > 0 else 0
            role_rows.append([
                ROLES[r].code,
                ECOSYSTEMS[e].code,
                str(cnt),
                str(intro_cnt),
                fmt_fp4(mean_v),
            ])
    ctx.write_csv(
        "S28",
        "s28_role_eco_vulnerability.csv",
        ["role_code", "eco_code", "cohort_count", "introduced_count", "mean_vulnerability"],
        role_rows,
        "stage_csv",
    )
    files += 1

    # 2. Non-target collateral vs invader suppression frontier across 8 strategies
    front_rows = []
    r_base = run_biosecurity_sim(SimParams10j.default_for(6, 1, 2, 2, 1, 0))
    for bi in range(8):
        r = run_biosecurity_sim(SimParams10j.default_for(6, 1, 2, 2, 1, bi))
        suppr = max64(0, r_base.total_invader_fp - r.total_invader_fp)
        eff_ratio = fp_div(suppr, max64(1, r.nontarget_impact_fp + 10000))
        front_rows.append([
            STRATEGIES[bi].code,
            fmt_fp4(suppr),
            fmt_fp4(r.nontarget_impact_fp),
            fmt_fp4(eff_ratio),
            fmt_fp4(r.action_cost_fp),
        ])
    ctx.write_csv(
        "S38",
        "s38_nontarget_frontier.csv",
        ["strat_id", "invader_suppressed", "nontarget_collateral", "suppression_per_collateral", "action_cost"],
        front_rows,
        "stage_csv",
    )
    files += 1

    # 3. Pathway x Surveillance detection matrix
    ps_rows = []
    for pi in range(8):
        for ui in range(4):
            r = run_biosecurity_sim(SimParams10j.default_for(pi, 1, 2, ui, 1, 3))
            ps_rows.append([
                INTRO_PATTERNS[pi].code,
                SURVEILLANCES[ui].code,
                fmt_fp4(r.mean_detection_step_fp),
                fmt_fp4(r.total_invader_fp),
                str(r.ecos_affected),
            ])
    ctx.write_csv(
        "S38",
        "s38_pathway_surveillance_matrix.csv",
        ["intro_id", "surv_id", "mean_detect_step", "total_invader", "ecos_affected"],
        ps_rows,
        "stage_csv",
    )
    files += 1

    return files
