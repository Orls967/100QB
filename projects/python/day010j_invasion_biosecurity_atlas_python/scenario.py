"""Factorial grid (16,384 scenarios), deterministic parallel runner, and CSV batch writer."""

from __future__ import annotations

import multiprocessing as mp
from dataclasses import dataclass
from typing import List, Sequence, Tuple

from config import (
    CONNECTIVITIES,
    ECO_CORAL,
    ECO_FOREST,
    ECO_MANGROVE,
    ECO_SEAGRASS,
    ENV_REGIMES,
    INTRO_PATTERNS,
    RESPONSE_TIMES,
    STRATEGIES,
    SURVEILLANCES,
)
from io_ctx import RunContext
from model import SimParams10j, run_biosecurity_sim
from rng import FNV_OFFSET, fnv1a_bytes, parallel_map
from stats import fmt_fp4

SCENARIO_HEADERS: Tuple[str, ...] = (
    "scenario_id", "intro_id", "env_id", "conn_id", "surv_id", "resp_id", "strat_id",
    "est_prob", "mean_detect_step", "ecos_affected", "spread_rate", "native_impact",
    "nontarget_impact", "reinvasion_count", "action_cost", "mean_recovery_steps",
    "mangrove_invasion_spread", "seagrass_surviving_cover", "coral_invader_est", "forest_invaded_area",
)


@dataclass(frozen=True)
class FactorialJob10j:
    sc_num: int
    pi: int
    vi: int
    ci: int
    ui: int
    li: int
    bi: int


@dataclass(frozen=True)
class ScenarioRecord10j:
    sc_num: int
    pi: int
    vi: int
    ci: int
    ui: int
    li: int
    bi: int
    est_prob_fp: int
    det_step_fp: int
    ecos_affected: int
    spread_rate_fp: int
    native_impact_fp: int
    nontarget_impact_fp: int
    reinv_count: int
    action_cost_fp: int
    mean_recov_fp: int
    mangrove_spread: int
    seagrass_cover: int
    coral_est: int
    forest_area: int
    eco_native_final: Tuple[int, int, int, int]
    eco_inv_peak: Tuple[int, int, int, int]


def build_factorial_jobs(small: bool) -> List[FactorialJob10j]:
    p_ids = (0, 2, 5, 7) if small else tuple(range(8))
    v_ids = (0, 2) if small else tuple(range(4))
    c_ids = (0, 3) if small else tuple(range(4))
    u_ids = (0, 3) if small else tuple(range(4))
    l_ids = (0, 3) if small else tuple(range(4))
    b_ids = tuple(range(8))
    jobs: List[FactorialJob10j] = []
    sc = 1
    for pi in p_ids:
        for vi in v_ids:
            for ci in c_ids:
                for ui in u_ids:
                    for li in l_ids:
                        for bi in b_ids:
                            jobs.append(FactorialJob10j(sc, pi, vi, ci, ui, li, bi))
                            sc += 1
    return jobs


def _run_one_job(j: FactorialJob10j) -> ScenarioRecord10j:
    res = run_biosecurity_sim(SimParams10j.default_for(j.pi, j.vi, j.ci, j.ui, j.li, j.bi))
    return ScenarioRecord10j(
        sc_num=j.sc_num,
        pi=j.pi,
        vi=j.vi,
        ci=j.ci,
        ui=j.ui,
        li=j.li,
        bi=j.bi,
        est_prob_fp=res.establishment_prob_fp,
        det_step_fp=res.mean_detection_step_fp,
        ecos_affected=res.ecos_affected,
        spread_rate_fp=res.spread_rate_fp,
        native_impact_fp=res.native_impact_fp,
        nontarget_impact_fp=res.nontarget_impact_fp,
        reinv_count=res.reinvasion_count,
        action_cost_fp=res.action_cost_fp,
        mean_recov_fp=res.mean_recovery_fp,
        mangrove_spread=res.eco[ECO_MANGROVE].primary_metric_fp,
        seagrass_cover=res.eco[ECO_SEAGRASS].primary_metric_fp,
        coral_est=res.eco[ECO_CORAL].primary_metric_fp,
        forest_area=res.eco[ECO_FOREST].primary_metric_fp,
        eco_native_final=(res.eco[0].native_final_fp, res.eco[1].native_final_fp, res.eco[2].native_final_fp, res.eco[3].native_final_fp),
        eco_inv_peak=(res.eco[0].invader_peak_fp, res.eco[1].invader_peak_fp, res.eco[2].invader_peak_fp, res.eco[3].invader_peak_fp),
    )


def run_factorial(jobs: Sequence[FactorialJob10j], workers: int) -> List[ScenarioRecord10j]:
    return parallel_map(jobs, workers, _run_one_job)


def _format_row(r: ScenarioRecord10j) -> str:
    return (
        f"SC_{r.sc_num:05d},{INTRO_PATTERNS[r.pi].code},{ENV_REGIMES[r.vi].code},"
        f"{CONNECTIVITIES[r.ci].code},{SURVEILLANCES[r.ui].code},{RESPONSE_TIMES[r.li].code},"
        f"{STRATEGIES[r.bi].code},{fmt_fp4(r.est_prob_fp)},{fmt_fp4(r.det_step_fp)},"
        f"{r.ecos_affected},{fmt_fp4(r.spread_rate_fp)},{fmt_fp4(r.native_impact_fp)},"
        f"{fmt_fp4(r.nontarget_impact_fp)},{r.reinv_count},{fmt_fp4(r.action_cost_fp)},"
        f"{fmt_fp4(r.mean_recov_fp)},{fmt_fp4(r.mangrove_spread)},{fmt_fp4(r.seagrass_cover)},"
        f"{fmt_fp4(r.coral_est)},{fmt_fp4(r.forest_area)}\n"
    )


def _write_chunk(args: Tuple[str, str, Sequence[ScenarioRecord10j]]) -> List[Tuple[str, int, int]]:
    out_dir_str, hdr, chunk = args
    from pathlib import Path
    out_dir = Path(out_dir_str)
    metas: List[Tuple[str, int, int]] = []
    for r in chunk:
        body = (hdr + _format_row(r)).encode("utf-8")
        rel = f"scenarios/sc_{r.sc_num:05d}.csv"
        (out_dir / rel).write_bytes(body)
        h = fnv1a_bytes(body, FNV_OFFSET)
        metas.append((rel, len(body), h))
    return metas


def write_scenario_batch(ctx: RunContext, recs: Sequence[ScenarioRecord10j]) -> None:
    sc_dir = ctx.out_path("scenarios")
    sc_dir.mkdir(parents=True, exist_ok=True)
    hdr = ",".join(SCENARIO_HEADERS) + "\n"
    w = max(1, min(ctx.workers, max(1, len(recs))))
    if w == 1 or len(recs) < 64:
        metas = _write_chunk((str(ctx.out_dir), hdr, recs))
    else:
        tasks = []
        for tid in range(w):
            s = (tid * len(recs)) // w
            e = ((tid + 1) * len(recs)) // w
            tasks.append((str(ctx.out_dir), hdr, recs[s:e]))
        mp_ctx = mp.get_context("fork")
        with mp_ctx.Pool(processes=w) as pool:
            chunks = pool.map(_write_chunk, tasks)
        metas = [m for c in chunks for m in c]

    for rel, size, h in metas:
        ctx.record_file("S44", rel, size, h, True, "scenario_csv")

    master_lines = [hdr]
    for r in recs:
        master_lines.append(_format_row(r))
    ctx.write_raw_file("S48", "large_s48_all_16384.csv", "".join(master_lines), True, "large_master_csv")
