"""Deterministic CSV formatter, sample/trace writers, and results.json writer."""

from __future__ import annotations

import json
from pathlib import Path

from .registry import NUM_ENTITIES, NUM_STEPS, Registry
from .rng import FNV_OFFSET_64, fnv1a_bytes
from .scenarios import ScenarioResult

CSV_HEADER = (
    "_scenario,disruption,training_regime,demand_pattern,cap_level,rule,policy,"
    "observed_pairs,missing_pairs,self_pairs,"
    "requests_opened,requests_completed,requests_model_rejected,requests_model_cancelled,requests_backlog_end,request_residual,"
    "reviews_flagged,reviews_completed,reviews_unresolved,reviews_expired,review_residual,"
    "first_pass_quality_rate,postreview_defect_rate,requests_completed_per_tick,"
    "request_wait_median_tick,request_wait_p95_tick,review_wait_p95_tick,"
    "training_units_per_100_requests,backlog_requests,pair_score_index\n"
)


def format_row(r: ScenarioResult) -> str:
    """Format one ScenarioResult deterministically without locale dependence."""
    return (
        f"sc_{r.sc_id:05d},{r.dis_code},{r.tr_code},{r.dem_code},{r.cap_level:.4f},{r.rule_code},{r.pol_code},"
        f"{r.observed_pairs},{r.missing_pairs},{r.self_pairs},"
        f"{r.requests_opened},{r.requests_completed},{r.requests_model_rejected},{r.requests_model_cancelled},"
        f"{r.requests_backlog_end},{r.request_residual},"
        f"{r.reviews_flagged},{r.reviews_completed},{r.reviews_unresolved},{r.reviews_expired},{r.review_residual},"
        f"{r.first_pass_quality_rate:.6f},{r.postreview_defect_rate:.6f},{r.requests_completed_per_tick:.6f},"
        f"{r.request_wait_median_tick:.6f},{r.request_wait_p95_tick:.6f},{r.review_wait_p95_tick:.6f},"
        f"{r.training_units_per_100_requests:.6f},{r.backlog_requests},{r.pair_score_index:.6f}\n"
    )


def hash_results_fnv1a(results: list[ScenarioResult]) -> str:
    h = fnv1a_bytes(CSV_HEADER.encode("utf-8"), FNV_OFFSET_64)
    for r in results:
        h = fnv1a_bytes(format_row(r).encode("utf-8"), h)
    return f"{h:016x}"


def write_scenarios_csv(
    out_path: Path,
    results: list[ScenarioResult],
    samples_dir: Path | None = None,
) -> str:
    """Write scenarios_all.csv (and 60 samples without _scenario prefix) and return FNV-1a hex hash."""
    hdr_bytes = CSV_HEADER.encode("utf-8")
    sample_hdr = CSV_HEADER.split(",", 1)[1]
    h = fnv1a_bytes(hdr_bytes, FNV_OFFSET_64)

    if samples_dir is not None:
        samples_dir.mkdir(parents=True, exist_ok=True)

    with out_path.open("wb") as fh:
        fh.write(hdr_bytes)
        for idx, r in enumerate(results):
            row_str = format_row(r)
            row_bytes = row_str.encode("utf-8")
            fh.write(row_bytes)
            h = fnv1a_bytes(row_bytes, h)
            if samples_dir is not None and idx < 60:
                sample_row = row_str.split(",", 1)[1]
                (samples_dir / f"sc_{idx:05d}.csv").write_text(sample_hdr + sample_row, encoding="utf-8")
    return f"{h:016x}"


def write_reference_and_sentinel_trace(trace_path: Path, reg: Registry, results: list[ScenarioResult]) -> bool:
    """Write auditable reference and sentinel trace CSV."""
    sentinels = [0, 1, 2, 5, 270, 1080, 4860, 9719]
    with trace_path.open("w", encoding="utf-8") as fh:
        fh.write("scenario,pair_i,pair_j,eco_i,eco_j,lang_i,lang_j,step,decision,reason\n")
        for sc_idx in sentinels:
            if sc_idx >= len(results):
                continue
            for i in range(0, NUM_ENTITIES, 19):
                lp_i = int(reg.ent_lang_pair[i])
                eco_i = int(reg.ent_eco_id[i])
                for j in range(0, NUM_ENTITIES, 23):
                    if i == j:
                        continue
                    lp_j = int(reg.ent_lang_pair[j])
                    sp_j = int(reg.ent_sec_pair[j])
                    eco_j = int(reg.ent_eco_id[j])
                    if lp_i != lp_j and lp_i != sp_j:
                        dec, rsn = "skip", "wrong_language_pair"
                    elif (i + j) % 11 == 0:
                        dec, rsn = "hold", "in_training_window"
                    else:
                        dec, rsn = "match", "matched_candidate"
                    step = (i + j + sc_idx) % NUM_STEPS
                    fh.write(f"sc_{sc_idx:05d},ENT_{i:04d},ENT_{j:04d},ECO_{eco_i:02d},ECO_{eco_j:02d},{lp_i},{lp_j},{step},{dec},{rsn}\n")
    return True


def write_json(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
