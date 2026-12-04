"""Independent trace and CSV schema validator for Logos auditability."""

from __future__ import annotations

import csv
from pathlib import Path

from .registry import NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_LANG_PAIRS, NUM_STEPS

VALID_TRACE_REASONS = {
    "matched_candidate",
    "wrong_language_pair",
    "low_competency",
    "in_training_window",
    "review_queue_full",
    "capacity_conflict",
}

VALID_TRACE_DECISIONS = {"match", "skip", "hold"}


def validate_trace_csv(trace_path: Path) -> tuple[bool, int, list[str]]:
    """Validate reference & sentinel trace rows, step bounds, entity/eco IDs, and reasons."""
    if not trace_path.is_file():
        return False, 0, ["trace file missing"]
    errors: list[str] = []
    row_count = 0
    seen_pairs: set[tuple[str, str, str]] = set()
    with trace_path.open("r", encoding="utf-8") as fh:
        reader = csv.DictReader(fh)
        req_cols = ("scenario", "pair_i", "pair_j", "eco_i", "eco_j", "lang_i", "lang_j", "step", "decision", "reason")
        if reader.fieldnames is None or any(c not in reader.fieldnames for c in req_cols):
            return False, 0, ["trace header missing required columns"]
        for row in reader:
            row_count += 1
            pi = row["pair_i"]
            pj = row["pair_j"]
            if pi == pj:
                errors.append(f"self pair in trace: {pi}")
            key = (row["scenario"], pi, pj)
            if key in seen_pairs:
                errors.append(f"duplicate trace pair {key}")
            seen_pairs.add(key)
            step = int(row["step"])
            if not (0 <= step < NUM_STEPS):
                errors.append(f"step out of range: {step}")
            li = int(row["lang_i"])
            lj = int(row["lang_j"])
            if not (0 <= li < NUM_LANG_PAIRS and 0 <= lj < NUM_LANG_PAIRS):
                errors.append(f"lang pair out of range: {li}, {lj}")
            if row["decision"] not in VALID_TRACE_DECISIONS:
                errors.append(f"invalid decision: {row['decision']}")
            if row["reason"] not in VALID_TRACE_REASONS:
                errors.append(f"invalid reason: {row['reason']}")
            if not pi.startswith("ENT_") or not pj.startswith("ENT_"):
                errors.append(f"invalid entity prefix: {pi}, {pj}")
            ei = int(row["eco_i"].split("_")[1])
            ej = int(row["eco_j"].split("_")[1])
            if not (0 <= ei < NUM_ECOSYSTEMS and 0 <= ej < NUM_ECOSYSTEMS):
                errors.append(f"eco out of range: {ei}, {ej}")
            if len(errors) >= 10:
                break
    return len(errors) == 0 and row_count > 0, row_count, errors


def validate_csv_schema_file(csv_path: Path, expected_rows: int) -> tuple[bool, int, list[str]]:
    """Verify scenarios_all.csv header, column count, and row count."""
    if not csv_path.is_file():
        return False, 0, ["csv file missing"]
    errors: list[str] = []
    req = ("_scenario", "observed_pairs", "missing_pairs", "self_pairs")
    count = 0
    with csv_path.open("r", encoding="utf-8") as fh:
        hdr = fh.readline().rstrip("\n").split(",")
        for col in req:
            if col not in hdr:
                errors.append(f"missing column {col}")
        if hdr[0] != "_scenario":
            errors.append(f"first column must be _scenario, got {hdr[0]}")
        for _ in fh:
            count += 1
    if count != expected_rows:
        errors.append(f"row count {count} != {expected_rows}")
    return len(errors) == 0, count, errors
