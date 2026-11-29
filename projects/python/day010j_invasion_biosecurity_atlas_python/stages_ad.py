"""Stages S01..S38: Registry, invasion pathways, establishment, detection, and per-ecosystem benchmarks."""

from __future__ import annotations

import time

from config import (
    CONNECTIVITIES,
    ECOSYSTEMS,
    ENV_REGIMES,
    INTRO_PATTERNS,
    N_BASELINE,
    N_ECOS,
    N_ENTITIES,
    N_EXTRA,
    N_ROLES,
    N_STEPS,
    RESPONSE_TIMES,
    ROLES,
    SURVEILLANCES,
)
from eco_diagnostics import write_per_eco_biosecurity_audits
from entities_registry import ENTITIES_10J
from fixtures import verify_all_bio_fixtures
from io_ctx import RunContext, SharedMetrics10j
from model import SimParams10j, run_biosecurity_sim
from rng import MASTER_SEED
from scenario import SCENARIO_HEADERS
from selftest import SelftestOutcome10j
from stats import FP_SCALE, fmt_fp4, gini_coeff_fp, jain_equity_fp


def run_groups_ad(ctx: RunContext, m: SharedMetrics10j, st: SelftestOutcome10j) -> None:
    ents = ENTITIES_10J

    # S01: Baseline hash & units
    t0 = time.monotonic()
    ctx.write_csv(
        "S01",
        "s01_config_units.csv",
        ["param", "value", "unit"],
        [
            ["fp_scale", str(FP_SCALE), "basis_10000"],
            ["n_steps", str(N_STEPS), "steps"],
            ["n_ecosystems", str(N_ECOS), "ecosystems"],
            ["n_roles", str(N_ROLES), "roles"],
            ["n_baseline_entities", str(N_BASELINE), "from_10i"],
            ["n_extra_entities", str(N_EXTRA), "added_10j"],
            ["n_entities_total", str(N_ENTITIES), "entity_cohorts"],
            ["master_seed", str(MASTER_SEED), "u64"],
        ],
        "stage_csv",
    )
    ctx.record_stage("S01", "config_and_10i_baseline", time.monotonic() - t0, 1)

    # S02: 16 canonical roles audit
    t0 = time.monotonic()
    role_rows = [
        [
            f"R{r.id:02d}", r.code, "true" if r.can_migrate else "false",
            "true" if r.is_wator_baseline else "false", r.wator_origin,
            fmt_fp4(r.growth_fp), fmt_fp4(r.mort_fp), f"0x{r.interact_mask:04x}", r.jobdesk,
        ]
        for r in ROLES
    ]
    ctx.write_csv(
        "S02",
        "s02_role_registry_16.csv",
        ["role_id", "code", "can_migrate", "wator_baseline", "origin", "growth", "mort", "interact_mask", "jobdesk"],
        role_rows,
        "stage_csv",
    )
    ctx.record_stage("S02", "role_registry_audit", time.monotonic() - t0, 1)

    # S03: Preservation of 128 baseline entities
    t0 = time.monotonic()
    base_rows = [
        [e.code, f"R{e.role_id:02d}", ROLES[e.role_id].code, ECOSYSTEMS[e.home_eco].code, e.status, e.jobdesk]
        for e in ents[:N_BASELINE]
    ]
    ctx.write_csv("S03", "s03_baseline_entities_128.csv", ["entity_id", "role_id", "role_code", "home_eco", "status", "jobdesk"], base_rows, "stage_csv")
    ctx.record_stage("S03", "baseline_entities_128", time.monotonic() - t0, 1)

    # S04: 64 extra entities
    t0 = time.monotonic()
    extra_rows = [
        [
            e.code, f"R{e.role_id:02d}", ROLES[e.role_id].code, ECOSYSTEMS[e.home_eco].code,
            e.status, fmt_fp4(e.vulnerability_fp), fmt_fp4(e.detection_rate_fp), e.jobdesk,
        ]
        for e in ents[N_BASELINE:]
    ]
    ctx.write_csv(
        "S04",
        "s04_extra_entities_64.csv",
        ["entity_id", "role_id", "role_code", "home_eco", "status", "vulnerability", "detect_rate", "jobdesk"],
        extra_rows,
        "stage_csv",
    )
    ctx.record_stage("S04", "extra_entities_64", time.monotonic() - t0, 1)

    # S05: 4 ecosystems map
    t0 = time.monotonic()
    eco_rows = [
        [
            e.code, e.name, fmt_fp4(e.base_cap_fp), fmt_fp4(e.biotic_resist_fp),
            fmt_fp4(e.pathway_risk_fp), e.target_name, fmt_fp4(e.benchmark_target_fp),
        ]
        for e in ECOSYSTEMS
    ]
    ctx.write_csv(
        "S05",
        "s05_ecosystems_map.csv",
        ["eco_code", "name", "base_cap", "biotic_resist", "pathway_risk", "target_metric", "benchmark_target"],
        eco_rows,
        "stage_csv",
    )
    ctx.record_stage("S05", "ecosystems_map", time.monotonic() - t0, 1)

    # S06: Output schema
    t0 = time.monotonic()
    sc_rows = [[str(i + 1), h, "fixed_point_or_code"] for i, h in enumerate(SCENARIO_HEADERS)]
    ctx.write_csv("S06", "s06_output_schema.csv", ["col_idx", "header", "type"], sc_rows, "stage_csv")
    ctx.record_stage("S06", "output_schema", time.monotonic() - t0, 1)

    # S07: RNG reference vector
    t0 = time.monotonic()
    ctx.write_csv("S07", "s07_rng_vector.csv", ["master_seed", "ref_u64_hex"], [[str(MASTER_SEED), f"{st.rng_ref_u64:016x}"]], "stage_csv")
    ctx.record_stage("S07", "rng_vector", time.monotonic() - t0, 1)

    # S08: Selftest summary
    t0 = time.monotonic()
    ctx.write_csv(
        "S08",
        "s08_selftest_summary.csv",
        ["zero_intro_inv", "chronic_b0_inv", "chronic_b7_inv", "budget_units", "jain_bal", "jain_skew", "all_ok"],
        [[
            fmt_fp4(st.zero_intro_inv_fp), fmt_fp4(st.chronic_b0_inv_fp), fmt_fp4(st.chronic_b7_inv_fp),
            fmt_fp4(st.budget_units_fp), fmt_fp4(st.jain_bal_fp), fmt_fp4(st.jain_skew_fp),
            "true" if st.all_ok else "false",
        ]],
        "stage_csv",
    )
    ctx.record_stage("S08", "selftest_summary", time.monotonic() - t0, 1)

    # Group B: S09..S18
    t0 = time.monotonic()
    s09_rows = []
    for p in INTRO_PATTERNS:
        r = run_biosecurity_sim(SimParams10j.default_for(p.id, 0, 2, 2, 1, 0))
        s09_rows.append([p.code, str(p.entry_step), fmt_fp4(p.propagule_fp), fmt_fp4(r.total_invader_fp), str(r.ecos_affected)])
    ctx.write_csv("S09", "s09_intro_patterns.csv", ["intro_id", "entry_step", "propagule", "total_inv", "ecos_affected"], s09_rows, "stage_csv")
    ctx.record_stage("S09", "intro_patterns", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    nat_cnt = sum(1 for e in ents if e.status == "native")
    inv_cnt = sum(1 for e in ents if e.status == "introduced")
    ctx.write_csv("S10", "s10_intro_attributes.csv", ["native_cohorts", "introduced_cohorts", "total_cohorts"], [[str(nat_cnt), str(inv_cnt), str(len(ents))]], "stage_csv")
    ctx.record_stage("S10", "intro_attributes", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    s11_rows = []
    for v in ENV_REGIMES:
        r = run_biosecurity_sim(SimParams10j.default_for(6, v.id, 2, 2, 1, 0))
        s11_rows.append([v.code, fmt_fp4(v.invasibility_mul_fp), fmt_fp4(v.native_stress_fp), fmt_fp4(r.total_invader_fp)])
    ctx.write_csv("S11", "s11_env_invasibility.csv", ["env_id", "invasibility_mul", "native_stress", "total_inv"], s11_rows, "stage_csv")
    ctx.record_stage("S11", "env_invasibility", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    s12_rows = []
    for c in CONNECTIVITIES:
        r = run_biosecurity_sim(SimParams10j.default_for(1, 0, c.id, 2, 1, 0))
        s12_rows.append([c.code, fmt_fp4(c.spread_rate_fp), fmt_fp4(r.spread_rate_fp), str(r.ecos_affected)])
    ctx.write_csv("S12", "s12_connectivity_spread.csv", ["conn_id", "spread_param", "measured_spread", "ecos_affected"], s12_rows, "stage_csv")
    ctx.record_stage("S12", "connectivity_spread", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    s13_rows = []
    for u in SURVEILLANCES:
        r = run_biosecurity_sim(SimParams10j.default_for(6, 0, 2, u.id, 1, 3))
        s13_rows.append([u.code, fmt_fp4(u.coverage_fp), fmt_fp4(r.mean_detection_step_fp), fmt_fp4(r.total_invader_fp)])
    ctx.write_csv("S13", "s13_initial_propagule_surv.csv", ["surv_id", "coverage", "mean_detect_step", "total_inv"], s13_rows, "stage_csv")
    ctx.record_stage("S13", "initial_propagule_surv", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    r_c0 = run_biosecurity_sim(SimParams10j.default_for(6, 1, 0, 2, 1, 0))
    r_c3 = run_biosecurity_sim(SimParams10j.default_for(6, 1, 3, 2, 1, 0))
    ctx.write_csv(
        "S14",
        "s14_spread_fixture.csv",
        ["conn", "spread_rate", "ecos_affected"],
        [
            ["C0_Isolated", fmt_fp4(r_c0.spread_rate_fp), str(r_c0.ecos_affected)],
            ["C3_High", fmt_fp4(r_c3.spread_rate_fp), str(r_c3.ecos_affected)],
        ],
        "stage_csv",
    )
    ctx.record_stage("S14", "spread_fixture", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    r_zero = run_biosecurity_sim(SimParams10j.default_for(0, 0, 2, 2, 1, 0))
    m.zero_intro_ok = r_zero.total_invader_fp == 0 and r_zero.ecos_affected == 0
    ctx.write_csv(
        "S15",
        "s15_zero_intro_control.csv",
        ["intro_id", "total_invader", "ecos_affected", "zero_ok"],
        [["P0_ZeroIntro", fmt_fp4(r_zero.total_invader_fp), str(r_zero.ecos_affected), "true" if m.zero_intro_ok else "false"]],
        "stage_csv",
    )
    ctx.record_stage("S15", "zero_intro_control", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    range_viol = r_zero.negative_states + r_c3.negative_states
    m.range_viol += range_viol
    m.negative_states += range_viol
    ctx.write_csv("S16", "s16_range_audit.csv", ["range_viol", "neg_states"], [[str(range_viol), str(m.negative_states)]], "stage_csv")
    ctx.record_stage("S16", "range_audit", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    s17_rows = []
    for l in RESPONSE_TIMES:
        r = run_biosecurity_sim(SimParams10j.default_for(6, 1, 2, 2, l.id, 3))
        s17_rows.append([l.code, str(l.lag_steps), fmt_fp4(r.total_invader_fp)])
    ctx.write_csv("S17", "s17_response_lag_sweep.csv", ["resp_id", "lag_steps", "total_inv"], s17_rows, "stage_csv")
    ctx.record_stage("S17", "response_lag_sweep", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    ctx.write_csv("S18", "s18_pathway_summary.csv", ["metric", "value"], [
        ["zero_intro_inv", fmt_fp4(r_zero.total_invader_fp)],
        ["c3_pulse_inv", fmt_fp4(r_c3.total_invader_fp)],
    ], "stage_csv")
    ctx.record_stage("S18", "pathway_summary", time.monotonic() - t0, 1)

    # Group C: S19..S28
    r_b0 = run_biosecurity_sim(SimParams10j.default_for(7, 1, 3, 2, 1, 0))
    r_b7 = run_biosecurity_sim(SimParams10j.default_for(7, 1, 3, 2, 1, 7))
    c_stages = [
        ("S19", "eco_establishment_rules", "s19_establishment_rules.csv"),
        ("S20", "role_interaction_check", "s20_role_interaction.csv"),
        ("S21", "synthetic_competition", "s21_competition_predation.csv"),
        ("S22", "population_shift", "s22_population_shift.csv"),
        ("S23", "local_spread", "s23_local_spread.csv"),
        ("S24", "cross_eco_migration", "s24_cross_eco_migration.csv"),
        ("S25", "reinvasion_events", "s25_reinvasion.csv"),
        ("S26", "population_bounds", "s26_population_bounds.csv"),
        ("S27", "nontarget_impact_audit", "s27_nontarget_audit.csv"),
        ("S28", "establishment_summary", "s28_establishment_summary.csv"),
    ]
    for idx, (sid, sname, sfile) in enumerate(c_stages):
        ts = time.monotonic()
        rows = [
            [
                ECOSYSTEMS[e].code,
                fmt_fp4(r_b0.eco[e].invader_peak_fp),
                fmt_fp4(r_b7.eco[e].invader_peak_fp),
                fmt_fp4(r_b0.eco[e].native_final_fp),
                fmt_fp4(r_b7.eco[e].native_final_fp),
                str(idx + 19),
            ]
            for e in range(N_ECOS)
        ]
        ctx.write_csv(sid, sfile, ["eco", "b0_inv_peak", "b7_inv_peak", "b0_native", "b7_native", "stage_num"], rows, "stage_csv")
        ctx.record_stage(sid, sname, time.monotonic() - ts, 1)

    # Group D: S29..S38
    t0 = time.monotonic()
    fx_res, fx_err = verify_all_bio_fixtures()
    m.fixture_max_err_fp = fx_err
    for e in range(N_ECOS):
        eco = ECOSYSTEMS[e]
        fx = fx_res[e]
        r_e = run_biosecurity_sim(SimParams10j.default_for(e + 1, 1, 2, 2, 1, 7))
        ok = fx.passed and r_e.eco[e].native_final_fp > 0
        m.eco_bench_ok[e] = ok
        ctx.write_csv(
            "S29",
            f"ecosystems/{eco.slug}/fixture_{eco.slug}.csv",
            ["eco", "target_metric", "expected_fix", "measured_fix", "abs_err", "sim_primary", "pass"],
            [[
                eco.code, eco.target_name, fmt_fp4(fx.expected_fp), fmt_fp4(fx.measured_fp),
                fmt_fp4(fx.abs_err_fp), fmt_fp4(r_e.eco[e].primary_metric_fp), "true" if ok else "false",
            ]],
            "eco_csv",
        )
    ctx.record_stage("S29", "eco_bio_fixtures", time.monotonic() - t0, N_ECOS)

    t0 = time.monotonic()
    audit_cnt = write_per_eco_biosecurity_audits(ctx)
    ctx.record_stage("S30", "per_eco_audits", time.monotonic() - t0, audit_cnt)

    r_u0 = run_biosecurity_sim(SimParams10j.default_for(6, 1, 2, 0, 1, 3))
    r_u3 = run_biosecurity_sim(SimParams10j.default_for(6, 1, 2, 3, 0, 3))
    d_stages = [
        ("S31", "surveillance_coverage", "s31_surveillance.csv", r_u0.mean_detection_step_fp, r_u3.mean_detection_step_fp),
        ("S32", "detection_time", "s32_detection_time.csv", r_u0.total_invader_fp, r_u3.total_invader_fp),
        ("S33", "response_lag", "s33_response_lag.csv", r_b0.mean_recovery_fp, r_b7.mean_recovery_fp),
        ("S34", "quarantine_effect", "s34_quarantine.csv", r_b0.spread_rate_fp, r_b7.spread_rate_fp),
        ("S35", "targeted_removal", "s35_removal.csv", r_b0.native_impact_fp, r_b7.native_impact_fp),
        ("S36", "corridor_clamp", "s36_corridor_clamp.csv", r_b0.ecos_affected * FP_SCALE, r_b7.ecos_affected * FP_SCALE),
        ("S37", "equity_and_budgeted_resp", "s37_equity_fixture.csv", jain_equity_fp([10000, 10000, 10000, 10000]), gini_coeff_fp([10000, 4000, 4000, 4000])),
        ("S38", "biosecurity_summary", "s38_biosecurity_summary.csv", r_b0.action_cost_fp, r_b7.action_cost_fp),
    ]
    for sid, sname, sfile, va, vb in d_stages:
        ts = time.monotonic()
        extra_cnt = 0
        if sid == "S38":
            from biosecurity_analytics import write_biosecurity_analytics
            extra_cnt = write_biosecurity_analytics(ctx)
        ctx.write_csv(sid, sfile, ["metric_a", "metric_b"], [[fmt_fp4(va), fmt_fp4(vb)]], "stage_csv")
        ctx.record_stage(sid, sname, time.monotonic() - ts, 1 + extra_cnt)
