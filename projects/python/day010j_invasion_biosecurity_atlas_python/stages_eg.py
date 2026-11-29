"""Stages S39..S64: 8 strategies, 16,384 factorial grid, CRN 32x128, 1,184 SVGs, gallery, and audit."""

from __future__ import annotations

import time
from typing import List, Tuple

from config import (
    CONNECTIVITIES,
    ECOSYSTEMS,
    ENV_REGIMES,
    INTRO_PATTERNS,
    N_ECOS,
    N_STEPS,
    RESPONSE_TIMES,
    SENTINELS_10J,
    STRATEGIES,
    SURVEILLANCES,
)
from io_ctx import RunContext, SharedMetrics10j
from model import SimParams10j, run_biosecurity_sim
from rng import parallel_map, sample_crn_shock
from scenario import build_factorial_jobs, run_factorial, write_scenario_batch
from stats import ci95_fp, fmt_fp4, max64, trunc_div
from svg import render_bar_svg, render_heatmap_svg, render_series_svg


def _crn_worker(task: Tuple[int, int]) -> Tuple[int, int, List[int], List[List[int]]]:
    sid, rep = task
    tup = SENTINELS_10J[sid]
    sh = sample_crn_shock(sid, rep)
    inv_tot = [0] * 8
    eco_inv = [[0] * N_ECOS for _ in range(8)]
    for bi in range(8):
        p = SimParams10j(
            tup[0], tup[1], tup[2], tup[3], tup[4], bi,
            intro_mult_fp=sh.intro_mult_fp,
            spread_mult_fp=sh.spread_mult_fp,
            detect_shift_fp=sh.detect_shift_fp,
        )
        r = run_biosecurity_sim(p)
        inv_tot[bi] = r.total_invader_fp
        for e in range(N_ECOS):
            eco_inv[bi][e] = r.eco[e].invader_peak_fp
    return (sid, rep, inv_tot, eco_inv)


def _e12_worker(t: Tuple[bool, int, int, int]) -> Tuple[str, str, str, str]:
    is_e1, ei, vi, ci = t
    if is_e1:
        vals = [run_biosecurity_sim(SimParams10j.default_for(ei + 1, vi, 2, 2, 1, bi)).eco[ei].invader_peak_fp for bi in range(8)]
        title = f"E1 {ECOSYSTEMS[ei].code} {ENV_REGIMES[vi].code}"
        return ("E1", f"day010j_E1_path_{ECOSYSTEMS[ei].code}_{ENV_REGIMES[vi].code}.svg", title,
                render_bar_svg(title, "Invader peak B0..B7", ["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"], vals, "fp"))
    vals = [run_biosecurity_sim(SimParams10j.default_for(ei + 1, vi, ci, ui, 1, 7)).spread_rate_fp for ui in range(4)]
    title = f"E2 Spread {ECOSYSTEMS[ei].code} {ENV_REGIMES[vi].code} {CONNECTIVITIES[ci].code}"
    return ("E2", f"day010j_E2_spr_{ECOSYSTEMS[ei].code}_{ENV_REGIMES[vi].code}_{CONNECTIVITIES[ci].code}.svg", title,
            render_bar_svg(title, "Spread rate U0..U3", ["U0", "U1", "U2", "U3"], vals, "fp"))


def _e3_worker(t: Tuple[int, int, int]) -> Tuple[str, str, str, str]:
    pi, vi, ui = t
    vals = [run_biosecurity_sim(SimParams10j.default_for(pi, vi, 2, ui, li, 3)).total_invader_fp for li in range(4)]
    title = f"E3 Detect {INTRO_PATTERNS[pi].code} {ENV_REGIMES[vi].code} {SURVEILLANCES[ui].code}"
    return ("E3", f"day010j_E3_det_{INTRO_PATTERNS[pi].code}_{ENV_REGIMES[vi].code}_{SURVEILLANCES[ui].code}.svg", title,
            render_bar_svg(title, "Total invader by lag L0..L3", ["L0", "L1", "L2", "L3"], vals, "fp"))


def _e4_worker(t: Tuple[int, int, int]) -> Tuple[str, str, str, str]:
    ei, pi, bi = t
    p = SimParams10j.default_for(pi, 1, 2, 2, 1, bi)
    p_rec = SimParams10j(p.intro_idx, p.env_idx, p.conn_idx, p.surv_idx, p.resp_idx, p.strat_idx, record_trace=True)
    r = run_biosecurity_sim(p_rec)
    title = f"E4 {ECOSYSTEMS[ei].code} {INTRO_PATTERNS[pi].code} {STRATEGIES[bi].code}"
    return ("E4", f"day010j_E4_tr_{ECOSYSTEMS[ei].code}_{INTRO_PATTERNS[pi].code}_{STRATEGIES[bi].code}.svg", title,
            render_series_svg(title, "128-step invader trajectory", [r.trace.eco_invader_fp[ei]], [ECOSYSTEMS[ei].code]))


def _e5_worker(t: Tuple[int, int, int]) -> List[Tuple[str, str, str, str]]:
    pi, vi, ci = t
    vb = [0] * 8
    vn = [0] * 8
    for bi in range(8):
        r = run_biosecurity_sim(SimParams10j.default_for(pi, vi, ci, 2, 1, bi))
        vb[bi] = r.total_invader_fp
        vn[bi] = r.nontarget_impact_fp
    suf = f"{INTRO_PATTERNS[pi].code}_{ENV_REGIMES[vi].code}_{CONNECTIVITIES[ci].code}"
    t1 = f"E5 Inv {suf}"
    t2 = f"E5 NonTgt {suf}"
    return [
        ("E5", f"day010j_E5_inv_{suf}.svg", t1, render_bar_svg(t1, "Total invader B0..B7", ["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"], vb, "fp")),
        ("E5", f"day010j_E5_nontgt_{suf}.svg", t2, render_bar_svg(t2, "Non-target collateral B0..B7", ["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"], vn, "fp")),
    ]


def _e6_worker(t: Tuple[int, int, int, int]) -> Tuple[str, str, str, str]:
    vi, ci, ei, ui = t
    p_ids = (1, 3, 6, 7)
    grid = [[run_biosecurity_sim(SimParams10j.default_for(pi, vi, ci, ui, 1, bi)).eco[ei].invader_peak_fp // 100 for bi in range(8)] for pi in p_ids]
    title = f"E6 {ECOSYSTEMS[ei].code} {ENV_REGIMES[vi].code} {CONNECTIVITIES[ci].code} {SURVEILLANCES[ui].code}"
    return ("E6", f"day010j_E6_mat_{ECOSYSTEMS[ei].code}_{ENV_REGIMES[vi].code}_{CONNECTIVITIES[ci].code}_{SURVEILLANCES[ui].code}.svg", title,
            render_heatmap_svg(title, "Invader peak (x100) Intro x Strat", ["P1", "P3", "P6", "P7"], ["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"], grid, 0, 5000))


def _e8_worker(t: Tuple[int, int, int, int]) -> Tuple[str, str, str, str]:
    pi, ci, li, bi = t
    r = run_biosecurity_sim(SimParams10j.default_for(pi, 1, ci, 2, li, bi))
    vals = [r.eco[0].primary_metric_fp, r.eco[1].primary_metric_fp, r.eco[2].primary_metric_fp, r.eco[3].primary_metric_fp]
    title = f"E8 EcoMet {INTRO_PATTERNS[pi].code} {CONNECTIVITIES[ci].code} {RESPONSE_TIMES[li].code} {STRATEGIES[bi].code}"
    return ("E8", f"day010j_E8_met_{INTRO_PATTERNS[pi].code}_{CONNECTIVITIES[ci].code}_{RESPONSE_TIMES[li].code}_{STRATEGIES[bi].code}.svg", title,
            render_bar_svg(title, "Per-ecosystem primary metric", ["MANG", "SEAG", "CORAL", "FOR"], vals, "fp"))


def run_groups_eg(ctx: RunContext, m: SharedMetrics10j, worker_hashes: List[int], repeat_identical: bool) -> None:
    # S39: 8 strategies
    t0 = time.monotonic()
    s39_rows = [
        [
            s.code, s.name, fmt_fp4(s.budget_cost_fp), fmt_fp4(s.pathway_block_fp),
            fmt_fp4(s.quarantine_fp), fmt_fp4(s.removal_eff_fp), fmt_fp4(s.corridor_clamp_fp),
            fmt_fp4(s.habitat_resist_fp), fmt_fp4(s.surv_boost_fp), fmt_fp4(s.nontarget_risk_fp),
        ]
        for s in STRATEGIES
    ]
    ctx.write_csv(
        "S39",
        "s39_strategies_8.csv",
        ["strat_id", "name", "budget", "pathway_block", "quarantine", "removal", "corridor_clamp", "habitat_resist", "surv_boost", "nontarget_risk"],
        s39_rows,
        "stage_csv",
    )
    ctx.record_stage("S39", "strategies_8", time.monotonic() - t0, 1)

    # S40: Budget audit
    t0 = time.monotonic()
    s40_rows = [[s.code, fmt_fp4(s.budget_cost_fp), "true" if s.budget_cost_fp == 1_200_000 else "false"] for s in STRATEGIES[1:]]
    ctx.write_csv("S40", "s40_budget_audit.csv", ["strat_id", "budget", "eq_120"], s40_rows, "stage_csv")
    ctx.record_stage("S40", "budget_audit", time.monotonic() - t0, 1)

    # S41 & S42
    t0 = time.monotonic()
    jobs = build_factorial_jobs(ctx.small)
    ctx.write_csv("S41", "s41_job_generator.csv", ["scale", "total_jobs"], [["small" if ctx.small else "full", str(len(jobs))]], "stage_csv")
    ctx.record_stage("S41", "job_generator", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    expected = (4 * 2 * 2 * 2 * 2 * 8) if ctx.small else 16384
    ctx.write_csv("S42", "s42_job_count_check.csv", ["expected", "actual", "match"], [[str(expected), str(len(jobs)), "true" if len(jobs) == expected else "false"]], "stage_csv")
    ctx.record_stage("S42", "job_count_check", time.monotonic() - t0, 1)

    # S43: Parallel deterministic execution
    t0 = time.monotonic()
    recs = run_factorial(jobs, ctx.workers)
    m.total_scenarios = len(recs)
    n_recs = max64(1, len(recs))
    m.mean_est_prob_fp = sum(r.est_prob_fp for r in recs) // n_recs
    m.mean_det_step_fp = sum(r.det_step_fp for r in recs) // n_recs
    m.mean_native_impact_fp = sum(r.native_impact_fp for r in recs) // n_recs
    ctx.write_csv(
        "S43",
        "s43_parallel_exec.csv",
        ["scenarios", "mean_est_prob", "mean_detect_step", "mean_native_impact"],
        [[str(len(recs)), fmt_fp4(m.mean_est_prob_fp), fmt_fp4(m.mean_det_step_fp), fmt_fp4(m.mean_native_impact_fp)]],
        "stage_csv",
    )
    ctx.record_stage("S43", "parallel_exec", time.monotonic() - t0, 1)

    # S44: Write 16,384 scenario CSVs
    t0 = time.monotonic()
    write_scenario_batch(ctx, recs)
    ctx.record_stage("S44", "write_scenario_csvs", time.monotonic() - t0, len(recs))

    # S45: Aggregates
    t0 = time.monotonic()
    intro_est = [0] * 8
    intro_cnt = [0] * 8
    for r in recs:
        intro_est[r.pi] += r.est_prob_fp
        intro_cnt[r.pi] += 1
    s45_rows = [[INTRO_PATTERNS[pi].code, str(intro_cnt[pi]), fmt_fp4(intro_est[pi] // max64(1, intro_cnt[pi]))] for pi in range(8)]
    ctx.write_csv("S45", "s45_intro_aggregates.csv", ["intro_id", "count", "mean_est_prob"], s45_rows, "stage_csv")
    ctx.record_stage("S45", "intro_aggregates", time.monotonic() - t0, 1)

    # S46: Strategy comparison
    t0 = time.monotonic()
    s_est, s_det, s_imp, s_non, s_cost, s_cnt = [0]*8, [0]*8, [0]*8, [0]*8, [0]*8, [0]*8
    for r in recs:
        s_est[r.bi] += r.est_prob_fp
        s_det[r.bi] += r.det_step_fp
        s_imp[r.bi] += r.native_impact_fp
        s_non[r.bi] += r.nontarget_impact_fp
        s_cost[r.bi] += r.action_cost_fp
        s_cnt[r.bi] += 1
    s46_rows = []
    for bi in range(8):
        c = max64(1, s_cnt[bi])
        s46_rows.append([
            STRATEGIES[bi].code, fmt_fp4(s_est[bi] // c), fmt_fp4(s_det[bi] // c),
            fmt_fp4(s_imp[bi] // c), fmt_fp4(s_non[bi] // c), fmt_fp4(s_cost[bi] // c),
        ])
    ctx.write_csv("S46", "s46_strategy_comparison.csv", ["strat_id", "mean_est_prob", "mean_detect_step", "mean_native_impact", "mean_nontarget", "mean_cost"], s46_rows, "stage_csv")
    ctx.record_stage("S46", "strategy_comparison", time.monotonic() - t0, 1)

    # S47: Ecosystem trade-offs
    t0 = time.monotonic()
    eco_nat_sum = [0] * N_ECOS
    eco_inv_sum = [0] * N_ECOS
    for r in recs:
        for e in range(N_ECOS):
            eco_nat_sum[e] += r.eco_native_final[e]
            eco_inv_sum[e] += r.eco_inv_peak[e]
    s47_rows = []
    for e in range(N_ECOS):
        mn = eco_nat_sum[e] // n_recs
        mi = eco_inv_sum[e] // n_recs
        s47_rows.append([ECOSYSTEMS[e].code, ECOSYSTEMS[e].target_name, fmt_fp4(mn), fmt_fp4(mi)])
        ctx.write_csv(
            "S47",
            f"ecosystems/{ECOSYSTEMS[e].slug}/summary_{ECOSYSTEMS[e].slug}.csv",
            ["eco", "scenarios", "mean_native_final", "mean_inv_peak", "target_metric"],
            [[ECOSYSTEMS[e].code, str(len(recs)), fmt_fp4(mn), fmt_fp4(mi), ECOSYSTEMS[e].target_name]],
            "eco_csv",
        )
    ctx.write_csv("S47", "s47_ecosystem_tradeoffs.csv", ["eco", "target_metric", "mean_native_final", "mean_inv_peak"], s47_rows, "stage_csv")
    ctx.record_stage("S47", "ecosystem_tradeoffs", time.monotonic() - t0, 1 + N_ECOS)

    # S48: Manifest
    t0 = time.monotonic()
    ctx.write_csv("S48", "s48_factorial_manifest.csv", ["total_scenarios", "master_csv", "mean_est_prob"], [[str(len(recs)), "large_s48_all_16384.csv", fmt_fp4(m.mean_est_prob_fp)]], "stage_csv")
    ctx.record_stage("S48", "factorial_manifest", time.monotonic() - t0, 1)

    # S49: 32 sentinels x 2 traces
    t0 = time.monotonic()
    sn_rows = []
    for sid, tup in enumerate(SENTINELS_10J):
        for bi in (0, 7):
            p = SimParams10j(tup[0], tup[1], tup[2], tup[3], tup[4], bi, record_trace=True)
            r = run_biosecurity_sim(p)
            tr = r.trace
            t_rows = [
                [
                    str(step), fmt_fp4(tr.total_native_fp[step]), fmt_fp4(tr.total_invader_fp[step]),
                    fmt_fp4(tr.eco_invader_fp[0][step]), fmt_fp4(tr.eco_invader_fp[1][step]),
                    fmt_fp4(tr.eco_invader_fp[2][step]), fmt_fp4(tr.eco_invader_fp[3][step]),
                ]
                for step in range(N_STEPS)
            ]
            ctx.write_csv(
                "S49",
                f"traces/tr_sn{sid+1:02d}_{STRATEGIES[bi].code}.csv",
                ["step", "total_native", "total_invader", "mangrove_inv", "seagrass_inv", "coral_inv", "forest_inv"],
                t_rows,
                "trace_csv",
            )
            if bi == 0:
                sn_rows.append([f"SN{sid+1:02d}", INTRO_PATTERNS[tup[0]].code, fmt_fp4(r.total_invader_fp)])
    ctx.write_csv("S49", "s49_sentinels_overview.csv", ["sentinel", "intro_id", "b0_total_inv"], sn_rows, "stage_csv")
    ctx.record_stage("S49", "sentinels_and_traces", time.monotonic() - t0, 65)

    # S50: CRN Ensemble
    t0 = time.monotonic()
    n_reps = 32 if ctx.small else 128
    m.crn_reps = n_reps
    crn_tasks = [(sid, rep) for sid in range(len(SENTINELS_10J)) for rep in range(n_reps)]
    crn_outs = parallel_map(crn_tasks, ctx.workers, _crn_worker)
    ctx.write_csv("S50", "s50_crn_ensemble.csv", ["sentinels", "strategies", "reps", "total_evals"], [[str(len(SENTINELS_10J)), "8", str(n_reps), str(len(crn_outs) * 8)]], "stage_csv")
    ctx.record_stage("S50", "crn_ensemble", time.monotonic() - t0, 1)

    # S51: CRN CI95
    t0 = time.monotonic()
    grid_inv = [[[0] * n_reps for _ in range(8)] for _ in range(len(SENTINELS_10J))]
    grid_eco = [[[[0] * n_reps for _ in range(N_ECOS)] for _ in range(8)] for _ in range(len(SENTINELS_10J))]
    for sid, rep, inv_tot, eco_inv in crn_outs:
        for bi in range(8):
            grid_inv[sid][bi][rep] = inv_tot[bi]
            for e in range(N_ECOS):
                grid_eco[sid][bi][e][rep] = eco_inv[bi][e]
    s51_rows = []
    for sid in range(len(SENTINELS_10J)):
        for bi in range(8):
            mu, lo, hi = ci95_fp(grid_inv[sid][bi])
            s51_rows.append([f"SN{sid+1:02d}", STRATEGIES[bi].code, fmt_fp4(mu), fmt_fp4(lo), fmt_fp4(hi)])
    ctx.write_csv("S51", "s51_crn_ci95.csv", ["sentinel", "strat_id", "mean_inv", "ci95_lo", "ci95_hi"], s51_rows, "stage_csv")
    ctx.record_stage("S51", "crn_ci95", time.monotonic() - t0, 1)

    # S52: Paired contrasts
    t0 = time.monotonic()
    s52_rows = []
    sum_diff = 0
    for sid in range(len(SENTINELS_10J)):
        for bi in range(1, 8):
            diffs = [grid_inv[sid][bi][rep] - grid_inv[sid][0][rep] for rep in range(n_reps)]
            mu, lo, hi = ci95_fp(diffs)
            if bi == 7:
                sum_diff += mu
            s52_rows.append([f"SN{sid+1:02d}", STRATEGIES[bi].code, fmt_fp4(mu), fmt_fp4(lo), fmt_fp4(hi)])
    m.crn_paired_diff_fp = trunc_div(sum_diff, len(SENTINELS_10J))
    ctx.write_csv("S52", "s52_crn_paired_contrasts.csv", ["sentinel", "strat_vs_b0", "mean_diff", "ci95_lo", "ci95_hi"], s52_rows, "stage_csv")
    ctx.record_stage("S52", "crn_paired_contrasts", time.monotonic() - t0, 1)

    # S53..S56
    t0 = time.monotonic()
    s53_rows = [[c.code, fmt_fp4(r.spread_rate_fp), fmt_fp4(r.total_invader_fp)] for c in CONNECTIVITIES for r in [run_biosecurity_sim(SimParams10j.default_for(6, 1, c.id, 2, 1, 7))]]
    ctx.write_csv("S53", "s53_connectivity_sens.csv", ["conn_id", "spread_rate", "total_inv"], s53_rows, "stage_csv")
    ctx.record_stage("S53", "connectivity_sens", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    s54_rows = [[u.code, fmt_fp4(r.mean_detection_step_fp), fmt_fp4(r.total_invader_fp)] for u in SURVEILLANCES for r in [run_biosecurity_sim(SimParams10j.default_for(6, 1, 2, u.id, 1, 3))]]
    ctx.write_csv("S54", "s54_surveillance_sens.csv", ["surv_id", "mean_detect_step", "total_inv"], s54_rows, "stage_csv")
    ctx.record_stage("S54", "surveillance_sens", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    s55_rows = [[l.code, str(l.lag_steps), fmt_fp4(r.total_invader_fp)] for l in RESPONSE_TIMES for r in [run_biosecurity_sim(SimParams10j.default_for(6, 1, 2, 2, l.id, 3))]]
    ctx.write_csv("S55", "s55_response_time_sens.csv", ["resp_id", "lag_steps", "total_inv"], s55_rows, "stage_csv")
    ctx.record_stage("S55", "response_time_sens", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    s56_rows = []
    for ns in (16, 32, 64, 128):
        k = min(ns, n_reps)
        _, lo, hi = ci95_fp(grid_inv[7][7][:k])
        s56_rows.append([str(k), fmt_fp4(hi - lo)])
    ctx.write_csv("S56", "s56_convergence.csv", ["n_reps", "ci95_width"], s56_rows, "stage_csv")
    ctx.record_stage("S56", "convergence", time.monotonic() - t0, 1)

    # S57..S61: 1,184 SVGs
    t0 = time.monotonic()
    e12_tasks = []
    for ei in range(N_ECOS):
        for vi in range(4):
            e12_tasks.append((True, ei, vi, 0))
            for ci in range(4):
                e12_tasks.append((False, ei, vi, ci))
    for fam, file, title, body in parallel_map(e12_tasks, ctx.workers, _e12_worker):
        ctx.write_svg(fam, file, title, body)
    ctx.record_stage("S57", "svg_pathways_and_spread", time.monotonic() - t0, 80)

    t0 = time.monotonic()
    e3_tasks = [(pi, vi, ui) for pi in range(8) for vi in range(4) for ui in range(4)]
    for fam, file, title, body in parallel_map(e3_tasks, ctx.workers, _e3_worker):
        ctx.write_svg(fam, file, title, body)
    ctx.record_stage("S58", "svg_detection_and_response", time.monotonic() - t0, 128)

    t0 = time.monotonic()
    e4_tasks = [(ei, pi, bi) for ei in range(N_ECOS) for pi in range(8) for bi in range(8)]
    for fam, file, title, body in parallel_map(e4_tasks, ctx.workers, _e4_worker):
        ctx.write_svg(fam, file, title, body)
    ctx.record_stage("S59", "svg_native_impact_traces", time.monotonic() - t0, 256)

    t0 = time.monotonic()
    e5_tasks = [(pi, vi, ci) for pi in range(8) for vi in range(4) for ci in (0, 2, 3)]
    for pair in parallel_map(e5_tasks, ctx.workers, _e5_worker):
        for fam, file, title, body in pair:
            ctx.write_svg(fam, file, title, body)
    e6_tasks = [(vi, ci, ei, ui) for vi in range(4) for ci in range(4) for ei in range(N_ECOS) for ui in range(4)]
    for fam, file, title, body in parallel_map(e6_tasks, ctx.workers, _e6_worker):
        ctx.write_svg(fam, file, title, body)
    ctx.record_stage("S60", "svg_strategy_matrices", time.monotonic() - t0, 448)

    t0 = time.monotonic()
    cnt61 = 0
    for sid in range(len(SENTINELS_10J)):
        for e in range(N_ECOS):
            means = [ci95_fp(grid_eco[sid][bi][e])[0] for bi in range(8)]
            title = f"E7 CRN SN{sid+1:02d} {ECOSYSTEMS[e].code}"
            file = f"day010j_E7_crn_sn{sid+1:02d}_{ECOSYSTEMS[e].code}.svg"
            ctx.write_svg("E7", file, title, render_bar_svg(title, f"CRN mean ({n_reps} reps) B0..B7", ["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"], means, "fp"))
            cnt61 += 1
    e8_tasks = [(pi, ci, li, bi) for pi in range(8) for ci in range(3) for li in range(3) for bi in (0, 7)]
    for fam, file, title, body in parallel_map(e8_tasks, ctx.workers, _e8_worker):
        ctx.write_svg(fam, file, title, body)
        cnt61 += 1
    ctx.record_stage("S61", "svg_ensemble_and_ecomet", time.monotonic() - t0, cnt61)

    # S62..S64
    t0 = time.monotonic()
    m.bad_xml_count = ctx.bad_xml_count
    m.max_svg_bytes = ctx.max_svg_bytes
    m.broken_links = ctx.build_gallery_html()
    ctx.write_csv("S62", "s62_gallery_audit.csv", ["svg_count", "bad_xml", "max_svg_bytes", "broken_links"], [[
        str(len(ctx.svg_catalog)), str(m.bad_xml_count), str(m.max_svg_bytes), str(m.broken_links),
    ]], "stage_csv")
    ctx.record_stage("S62", "gallery_and_audit", time.monotonic() - t0, 2)

    t0 = time.monotonic()
    ctx.write_csv("S63", "s63_workers_parity.csv", ["h1", "h2", "h4", "parity_ok", "repeat_ok"], [[
        f"{worker_hashes[0]:016x}", f"{worker_hashes[1]:016x}", f"{worker_hashes[2]:016x}",
        "true" if (worker_hashes[0] == worker_hashes[1] == worker_hashes[2]) else "false",
        "true" if repeat_identical else "false",
    ]], "stage_csv")
    ctx.record_stage("S63", "workers_parity", time.monotonic() - t0, 1)

    t0 = time.monotonic()
    if m.negative_states > 0 or m.range_viol > 0:
        ctx.vacuous_flags.append("non_finite_or_negative_state")
    if m.broken_links > 0 or m.bad_xml_count > 0:
        ctx.vacuous_flags.append("broken_gallery_or_bad_xml")
    if m.total_scenarios == 0:
        ctx.vacuous_flags.append("empty_scenarios")
    flags_str = ";".join(ctx.vacuous_flags) if ctx.vacuous_flags else "none"
    ctx.write_csv("S64", "s64_criteria_summary.csv", ["total_scenarios", "svg_files", "csv_files", "vacuous_flags", "det_csv_fnv1a", "det_svg_fnv1a"], [[
        str(m.total_scenarios), str(len(ctx.svg_catalog)), str(ctx.csv_count + 1),
        flags_str, ctx.combined_csv_hash_hex(), ctx.combined_svg_hash_hex(),
    ]], "stage_csv")
    ctx.record_stage("S64", "criteria_and_vacuous", time.monotonic() - t0, 2)
