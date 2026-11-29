"""Factorial job generator (51,840 scenarios), parallel worker pool, CRN, and sensitivity."""

from __future__ import annotations

from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass
import math
import os
from typing import Dict, List, Sequence, Tuple
import numpy as np

from config import (
    CONTRACT_RULES,
    DISRUPTION_PROFILES,
    NUM_CONTRACT_RULE,
    NUM_DISRUPTION,
    NUM_ECOSYSTEMS,
    NUM_POLICIES,
    NUM_QUALITY_REGIME,
    NUM_RLOG_CAP,
    NUM_SENTINELS,
    NUM_VIRGIN_PRICE,
    QUALITY_REGIMES,
    RLOG_CAPACITIES,
    SENTINEL_REPS,
    SMALL_SCENARIOS,
    TOTAL_SCENARIOS,
    VIRGIN_PRICE_REGIMES,
)
from entities_registry import build_entities_registry
from interactions import AllPairsTables, ScenarioEvalResult, build_all_pairs_tables, evaluate_scenario
from policies import POLICY_SPECS
from rng import FNV_OFFSET, fnv1a_bytes
from roles_catalog import build_role_compat_matrix, build_roles_catalog


@dataclass(frozen=True)
class ScenarioJob:
    sc_id: int
    dis_id: int
    qual_id: int
    vpr_id: int
    rlog_id: int
    cont_id: int
    pol_id: int


def build_factorial_jobs(small: bool = False) -> List[ScenarioJob]:
    """Generate all 51,840 factorial jobs (or 144 in small mode)."""
    jobs: List[ScenarioJob] = []
    sc_id = 0
    for d in range(NUM_DISRUPTION):
        for q in range(NUM_QUALITY_REGIME):
            for v in range(NUM_VIRGIN_PRICE):
                for r in range(NUM_RLOG_CAP):
                    for c in range(NUM_CONTRACT_RULE):
                        for p in range(NUM_POLICIES):
                            jobs.append(ScenarioJob(sc_id, d, q, v, r, c, p))
                            sc_id += 1
    assert len(jobs) == TOTAL_SCENARIOS
    if small:
        # Prime stride 359 (coprime to 51840) for stratified coverage of all 9 policies & factors
        return [jobs[(i * 359) % TOTAL_SCENARIOS] for i in range(SMALL_SCENARIOS)]
    return jobs


# Global worker state initialized once per process
_WORKER_TABLES: AllPairsTables | None = None


def _init_worker() -> None:
    global _WORKER_TABLES
    roles = build_roles_catalog()
    entities = build_entities_registry(roles)
    compat = build_role_compat_matrix(roles)
    _WORKER_TABLES = build_all_pairs_tables(entities, roles, compat)


def _format_scenario_csv(res: ScenarioEvalResult) -> str:
    """Format compact deterministic CSV for one scenario."""
    lines = [
        "sc_id,dis_id,qual_id,vpr_id,rlog_id,cont_id,pol_id,expected_pairs,observed_pairs,missing_pairs,self_pairs,"
        "mat_in_kg,reused_kg,recovered_kg,rejected_kg,rule_lost_kg,stored_kg,balance_residual_kg,"
        "virgin_displaced_kg,recovery_ratio,reject_ratio,quality_loss_ratio,total_cost_k,cap_util_ratio,"
        "synth_emission_t,virgin_emission_saved_t,avg_match_steps,equity_gini,accepted_pairs,rejected_pairs,stored_pairs",
        (
            f"{res.sc_id},{res.dis_id},{res.qual_id},{res.vpr_id},{res.rlog_id},{res.cont_id},{res.pol_id},"
            f"{res.expected_pairs},{res.observed_pairs},{res.missing_pairs},{res.self_pairs},"
            f"{res.mat_in_kg},{res.reused_kg},{res.recovered_kg},{res.rejected_kg},{res.rule_lost_kg},{res.stored_kg},"
            f"{res.balance_residual_kg},{res.virgin_displaced_kg},{res.recovery_ratio:.6f},{res.reject_ratio:.6f},"
            f"{res.quality_loss_ratio:.6f},{res.total_cost_k:.3f},{res.cap_util_ratio:.6f},"
            f"{res.synth_emission_t:.3f},{res.virgin_emission_saved_t:.3f},{res.avg_match_steps:.3f},"
            f"{res.equity_gini:.6f},{res.accepted_pairs},{res.rejected_pairs},{res.stored_pairs}"
        ),
    ]
    return "\n".join(lines) + "\n"


def _run_chunk(args: Tuple[List[ScenarioJob], str | None]) -> List[Tuple[ScenarioEvalResult, int]]:
    jobs, csv_dir = args
    assert _WORKER_TABLES is not None
    out: List[Tuple[ScenarioEvalResult, int]] = []
    for job in jobs:
        res = evaluate_scenario(
            _WORKER_TABLES,
            job.sc_id,
            job.dis_id,
            job.qual_id,
            job.vpr_id,
            job.rlog_id,
            job.cont_id,
            job.pol_id,
        )
        csv_text = _format_scenario_csv(res)
        csv_bytes = csv_text.encode("utf-8")
        h = fnv1a_bytes(csv_bytes)
        if csv_dir is not None:
            path = os.path.join(csv_dir, f"sc_{job.sc_id:05d}.csv")
            with open(path, "wb") as f:
                f.write(csv_bytes)
        out.append((res, h))
    return out


def run_factorial(
    jobs: Sequence[ScenarioJob],
    workers: int,
    tables: AllPairsTables | None = None,
    csv_dir: str | None = None,
) -> Tuple[List[ScenarioEvalResult], List[int]]:
    """Run all factorial jobs deterministically across 1/2/4/8 workers."""
    if csv_dir is not None:
        os.makedirs(csv_dir, exist_ok=True)

    if workers <= 1:
        if tables is None:
            roles = build_roles_catalog()
            entities = build_entities_registry(roles)
            compat = build_role_compat_matrix(roles)
            tables = build_all_pairs_tables(entities, roles, compat)
        results: List[ScenarioEvalResult] = []
        hashes: List[int] = []
        for job in jobs:
            res = evaluate_scenario(
                tables,
                job.sc_id,
                job.dis_id,
                job.qual_id,
                job.vpr_id,
                job.rlog_id,
                job.cont_id,
                job.pol_id,
            )
            csv_bytes = _format_scenario_csv(res).encode("utf-8")
            hashes.append(fnv1a_bytes(csv_bytes))
            if csv_dir is not None:
                with open(os.path.join(csv_dir, f"sc_{job.sc_id:05d}.csv"), "wb") as f:
                    f.write(csv_bytes)
            results.append(res)
        return results, hashes

    chunk_size = max(1, (len(jobs) + workers * 4 - 1) // (workers * 4))
    chunks = [(list(jobs[i : i + chunk_size]), csv_dir) for i in range(0, len(jobs), chunk_size)]
    results = []
    hashes = []
    with ProcessPoolExecutor(max_workers=workers, initializer=_init_worker) as pool:
        for chunk_res in pool.map(_run_chunk, chunks):
            for res, h in chunk_res:
                results.append(res)
                hashes.append(h)

    # Sort by sc_id for strict deterministic order regardless of worker count
    paired = sorted(zip(results, hashes), key=lambda x: x[0].sc_id)
    return [p[0] for p in paired], [p[1] for p in paired]


def run_crn_sentinel_study(tables: AllPairsTables, workers: int = 8) -> Dict[str, object]:
    """Run paired CRN sentinel replications (48 sentinels x 16 reps x 9 policies) and 95% CI."""
    sentinel_jobs: List[ScenarioJob] = []
    for s in range(NUM_SENTINELS):
        dis_id = s % NUM_DISRUPTION
        qual_id = (s * 3) % NUM_QUALITY_REGIME
        vpr_id = (s * 2) % NUM_VIRGIN_PRICE
        rlog_id = s % NUM_RLOG_CAP
        cont_id = (s // 2) % NUM_CONTRACT_RULE
        for rep in range(SENTINEL_REPS):
            base_sc = 60_000 + s * SENTINEL_REPS + rep
            for pol_id in range(NUM_POLICIES):
                sentinel_jobs.append(ScenarioJob(base_sc * 10 + pol_id, dis_id, qual_id, vpr_id, rlog_id, cont_id, pol_id))

    sentinel_results, _ = run_factorial(sentinel_jobs, workers=workers, tables=tables, csv_dir=None)

    pol_rec: Dict[int, List[float]] = {p: [] for p in range(NUM_POLICIES)}
    pol_diffs_vs_ctrl: Dict[int, List[float]] = {p: [] for p in range(1, NUM_POLICIES)}

    # Group by (sentinel, rep) for paired CRN comparison (results are sorted by sc_id)
    idx = 0
    for s in range(NUM_SENTINELS):
        for rep in range(SENTINEL_REPS):
            ctrl_rec = 0.0
            for pol_id in range(NUM_POLICIES):
                res = sentinel_results[idx]
                idx += 1
                pol_rec[pol_id].append(res.recovery_ratio)
                if pol_id == 0:
                    ctrl_rec = res.recovery_ratio
                else:
                    pol_diffs_vs_ctrl[pol_id].append(res.recovery_ratio - ctrl_rec)

    ci_summary: List[Dict[str, object]] = []
    for pol_id in range(NUM_POLICIES):
        arr = np.array(pol_rec[pol_id], dtype=np.float64)
        mean_val = float(arr.mean())
        std_val = float(arr.std(ddof=1))
        se = std_val / math.sqrt(len(arr))
        ci95 = 1.96 * se
        diff_mean = 0.0
        diff_ci95 = 0.0
        if pol_id > 0:
            d_arr = np.array(pol_diffs_vs_ctrl[pol_id], dtype=np.float64)
            diff_mean = float(d_arr.mean())
            diff_ci95 = 1.96 * float(d_arr.std(ddof=1)) / math.sqrt(len(d_arr))
        ci_summary.append({
            "policy_id": pol_id,
            "policy_code": POLICY_SPECS[pol_id].code,
            "n_evals": len(arr),
            "mean_recovery_ratio": round(mean_val, 6),
            "ci95_half_width": round(ci95, 6),
            "crn_diff_vs_ctrl": round(diff_mean, 6),
            "crn_diff_ci95": round(diff_ci95, 6),
        })

    return {
        "num_sentinels": NUM_SENTINELS,
        "replications": SENTINEL_REPS,
        "total_crn_evals": len(sentinel_jobs),
        "policy_ci_summary": ci_summary,
    }
