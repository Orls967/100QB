"""Factorial 9,720-scenario runner with multiprocessing 'spawn' and 30-ecosystem benchmarks."""

from __future__ import annotations

from dataclasses import dataclass
import multiprocessing as mp
import numpy as np

from .capability import TRAINING_REGIMES, UpdateSaturatingCompetency, init_competencies
from .model import (
    CAPACITY_LEVELS,
    DISRUPTIONS,
    POLICIES,
    BuildDirectedLanguagePairGraph,
    RequestLedger,
    generate_language_pair_demands,
)
from .pairs import EvaluateAllPairsVectorized, PairsWorkspace
from .quality_queue import ProcessBlindReviewQueue, ReviewLedger
from .registry import (
    NUM_ECOSYSTEMS,
    NUM_ENTITIES,
    NUM_LANG_PAIRS,
    NUM_STEPS,
    Registry,
    build_registry,
)
from .rng import derive_seed, make_generator

MASTER_SEED = 0x4C4F474F53313644  # "LOGOS16D"
TOTAL_SCENARIOS = 10 * 6 * 3 * 2 * 3 * 9  # 9,720
SMALL_SCENARIOS = 270  # 10 disruptions * 3 demand patterns * 9 policies


@dataclass(frozen=True)
class ScenarioParams:
    sc_id: int
    dis_idx: int
    tr_idx: int
    dem_idx: int
    cap_idx: int
    rule_idx: int
    pol_idx: int
    seed_offset: int = 0
    is_placebo: bool = False


@dataclass
class ScenarioResult:
    sc_id: int
    dis_code: str
    tr_code: str
    dem_code: str
    cap_level: float
    rule_code: str
    pol_code: str
    observed_pairs: int
    missing_pairs: int
    self_pairs: int
    requests_opened: int
    requests_completed: int
    requests_model_rejected: int
    requests_model_cancelled: int
    requests_backlog_end: int
    request_residual: int
    reviews_flagged: int
    reviews_completed: int
    reviews_unresolved: int
    reviews_expired: int
    review_residual: int
    first_pass_quality_rate: float
    postreview_defect_rate: float
    requests_completed_per_tick: float
    request_wait_median_tick: float
    request_wait_p95_tick: float
    review_wait_p95_tick: float
    training_units_per_100_requests: float
    backlog_requests: int
    pair_score_index: float


def decode_scenario_params(sc_id: int) -> ScenarioParams:
    x = sc_id
    pol_idx = x % 9
    x //= 9
    rule_idx = x % 3
    x //= 3
    cap_idx = x % 2
    x //= 2
    dem_idx = x % 3
    x //= 3
    tr_idx = x % 6
    x //= 6
    dis_idx = x % 10
    return ScenarioParams(
        sc_id=sc_id,
        dis_idx=dis_idx,
        tr_idx=tr_idx,
        dem_idx=dem_idx,
        cap_idx=cap_idx,
        rule_idx=rule_idx,
        pol_idx=pol_idx,
    )


def run_one(
    ws: PairsWorkspace,
    reg: Registry,
    p: ScenarioParams,
    inject_hole: tuple[int, int] | None = None,
) -> ScenarioResult:
    dis = DISRUPTIONS[p.dis_idx]
    tr = TRAINING_REGIMES[p.tr_idx]
    cap_mult = CAPACITY_LEVELS[p.cap_idx]
    pol_code = POLICIES[p.pol_idx].code
    pol = POLICIES[0] if p.is_placebo else POLICIES[p.pol_idx]

    env_cell = p.sc_id // 9
    seed = derive_seed(MASTER_SEED ^ p.seed_offset, env_cell)
    rng = make_generator(seed)

    comp = init_competencies(rng, reg.ent_beta_a, reg.ent_beta_b)
    rare_mask = reg.ent_lang_pair >= 8

    req_ledger = RequestLedger()
    rev_ledger = ReviewLedger()

    backlog_by_pair = np.zeros(NUM_LANG_PAIRS, dtype=np.int32)
    review_pending = 0
    total_training_units = 0.0
    fp_q_sum = 0.0
    defect_sum = 0.0
    req_waits = np.zeros(NUM_STEPS, dtype=np.float64)
    rev_waits = np.zeros(NUM_STEPS, dtype=np.float64)

    base_rate = 34.0
    base_svc_cap = 30.0 * cap_mult
    base_rev_cap = int(round(12.0 * cap_mult)) + pol.reviewer_reserve_add

    for step in range(NUM_STEPS):
        in_dis = dis.duration > 0 and dis.start_step <= step < dis.start_step + dis.duration
        train_win = dis.train_win_mult if in_dis else 1.0
        svc_mult = dis.svc_cap_mult if in_dis else 1.0
        rev_mult = dis.rev_cap_mult if in_dis else 1.0
        r_delay = dis.routing_delay if in_dis else 0.0
        doc_comp = 0.34 + (dis.complexity_ramp * ((step - dis.start_step) / max(1, dis.duration)) if in_dis else 0.0)

        effort = tr.effort + pol.extra_train_effort
        if pol.shared_cap_ceiling < 1.5:
            effort *= 0.88
        comp, t_units, cap_shrink = UpdateSaturatingCompetency(
            comp,
            effort,
            tr.eta,
            tr.cap_penalty,
            rare_mask,
            pol.rare_train_boost,
            train_win,
        )
        total_training_units += t_units

        # Aggregate per-pair translator competency & capacity
        pair_comps = np.bincount(reg.ent_lang_pair, weights=comp, minlength=NUM_LANG_PAIRS) / np.maximum(
            1, np.bincount(reg.ent_lang_pair, minlength=NUM_LANG_PAIRS)
        )
        eff_svc_total = base_svc_cap * svc_mult * (1.0 - cap_shrink)
        pair_caps = np.full(NUM_LANG_PAIRS, eff_svc_total / NUM_LANG_PAIRS, dtype=np.float64)

        demands = generate_language_pair_demands(rng, base_rate, p.dem_idx, step, dis, in_dis)
        backlog_by_pair, comp_now, fp_q, flagged, req_w = BuildDirectedLanguagePairGraph(
            demands, backlog_by_pair, pair_caps, pair_comps, pol, p.rule_idx, doc_comp, req_ledger
        )

        rev_cap = int(round(base_rev_cap * rev_mult))
        if pol.shared_cap_ceiling < 1.5:
            rev_cap = int(round(rev_cap * 0.90))
        review_pending, _, post_def, rev_w = ProcessBlindReviewQueue(
            flagged, review_pending, rev_cap, fp_q, pol.blind_review_boost, r_delay, rev_ledger
        )

        fp_q_sum += fp_q
        defect_sum += post_def
        req_waits[step] = req_w
        rev_waits[step] = rev_w

    req_ledger.backlog_end = int(np.sum(backlog_by_pair))
    rev_ledger.unresolved = review_pending

    ws.ent_comp[:] = comp
    ws.ent_avail_cap[:] = np.where(cap_shrink > 0.45, 0, reg.ent_base_cap)
    ws.ent_in_train[:] = ((effort > 0.15) & rare_mask).astype(np.uint8)
    pair_res = EvaluateAllPairsVectorized(ws, p.sc_id, pol, review_pending > 15, inject_hole)

    opened_safe = max(1, req_ledger.opened)
    return ScenarioResult(
        sc_id=p.sc_id,
        dis_code=dis.code,
        tr_code=tr.code,
        dem_code=("DEM_0_Balanced", "DEM_1_TruncatedZipfPareto", "DEM_2_DeterministicBurst")[p.dem_idx],
        cap_level=cap_mult,
        rule_code=("RULE_0_FIFO", "RULE_1_HighestCompetency", "RULE_2_CapacityBoundedEscalation")[p.rule_idx],
        pol_code=pol_code,
        observed_pairs=pair_res.observed_pairs,
        missing_pairs=pair_res.missing_pairs,
        self_pairs=pair_res.self_pairs,
        requests_opened=req_ledger.opened,
        requests_completed=req_ledger.completed,
        requests_model_rejected=req_ledger.model_rejected,
        requests_model_cancelled=req_ledger.model_cancelled,
        requests_backlog_end=req_ledger.backlog_end,
        request_residual=req_ledger.residual(),
        reviews_flagged=rev_ledger.flagged,
        reviews_completed=rev_ledger.completed,
        reviews_unresolved=rev_ledger.unresolved,
        reviews_expired=rev_ledger.expired,
        review_residual=rev_ledger.residual(),
        first_pass_quality_rate=fp_q_sum / NUM_STEPS,
        postreview_defect_rate=defect_sum / NUM_STEPS,
        requests_completed_per_tick=req_ledger.completed / NUM_STEPS,
        request_wait_median_tick=float(np.median(req_waits)),
        request_wait_p95_tick=float(np.percentile(req_waits, 95)),
        review_wait_p95_tick=float(np.percentile(rev_waits, 95)),
        training_units_per_100_requests=100.0 * total_training_units / opened_safe,
        backlog_requests=req_ledger.backlog_end,
        pair_score_index=pair_res.pair_score_index,
    )


def _worker_chunk(args: tuple[list[ScenarioParams], int]) -> list[ScenarioResult]:
    params_chunk, _ = args
    reg = build_registry()
    ws = PairsWorkspace(reg)
    return [run_one(ws, reg, p) for p in params_chunk]


def run_batch(params: list[ScenarioParams], num_workers: int) -> list[ScenarioResult]:
    """Execute scenarios using multiprocessing 'spawn' context and ordered merge by scenario ID."""
    if num_workers <= 1 or len(params) <= 36:
        reg = build_registry()
        ws = PairsWorkspace(reg)
        out = [run_one(ws, reg, p) for p in params]
        out.sort(key=lambda r: r.sc_id)
        return out

    n_workers = min(num_workers, len(params))
    chunk = (len(params) + n_workers - 1) // n_workers
    tasks = [(params[i : i + chunk], w) for w, i in enumerate(range(0, len(params), chunk))]
    ctx = mp.get_context("spawn")
    with ctx.Pool(processes=n_workers) as pool:
        chunks_out = pool.map(_worker_chunk, tasks)
    merged: list[ScenarioResult] = []
    for ch in chunks_out:
        merged.extend(ch)
    merged.sort(key=lambda r: r.sc_id)
    return merged


def build_full_grid() -> list[ScenarioParams]:
    return [decode_scenario_params(i) for i in range(TOTAL_SCENARIOS)]


def build_small_grid() -> list[ScenarioParams]:
    out: list[ScenarioParams] = []
    for d in range(10):
        for dem in range(3):
            for pol in range(9):
                tr = (d + dem) % 6
                cap = (d + dem) % 2
                rule = (d + dem) % 3
                sc_id = ((((d * 6 + tr) * 3 + dem) * 2 + cap) * 3 + rule) * 9 + pol
                out.append(ScenarioParams(sc_id, d, tr, dem, cap, rule, pol))
    return out


def run_ecosystem_benchmarks(reg: Registry) -> list[dict[str, float | str | int]]:
    """Compute distinct control benchmarks for all 30 ecosystems."""
    out: list[dict[str, float | str | int]] = []
    dis = DISRUPTIONS[2]
    pol = POLICIES[0]
    for e in range(NUM_ECOSYSTEMS):
        eco = reg.ecosystems[e]
        rng = make_generator(derive_seed(MASTER_SEED ^ 0xBEEF, e))
        mask = reg.ent_eco_id == e
        comp = init_competencies(rng, reg.ent_beta_a[mask], reg.ent_beta_b[mask])
        req_l = RequestLedger()
        rev_l = ReviewLedger()
        backlog = np.zeros(NUM_LANG_PAIRS, dtype=np.int32)
        rev_pend = 0
        fp_sum = 0.0
        for step in range(NUM_STEPS):
            dem = generate_language_pair_demands(rng, eco.base_arrival * 4.0, e % 3, step, dis, 100 <= step < 220)
            p_caps = np.full(NUM_LANG_PAIRS, eco.service_cap_base * 0.45, dtype=np.float64)
            p_comps = np.full(NUM_LANG_PAIRS, float(np.mean(comp)), dtype=np.float64)
            backlog, _, fp_q, flagged, _ = BuildDirectedLanguagePairGraph(
                dem, backlog, p_caps, p_comps, pol, e % 3, eco.doc_complexity_mean, req_l
            )
            rev_pend, _, _, _ = ProcessBlindReviewQueue(flagged, rev_pend, eco.review_cap_base * 3, fp_q, 0.0, 0.0, rev_l)
            fp_sum += fp_q
        out.append(
            {
                "eco_id": e,
                "name": eco.name,
                "completed_per_tick": round(req_l.completed / NUM_STEPS, 4),
                "first_pass_q": round(fp_sum / NUM_STEPS, 4),
                "backlog_end": int(np.sum(backlog)),
            }
        )
    return out
