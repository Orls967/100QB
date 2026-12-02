"""Deterministic JSON (results.json) and CSV (grid_results.csv) output writers."""

from __future__ import annotations

import csv
import json
from pathlib import Path
from typing import Any


def compute_criteria_summary(criteria: list[dict[str, Any]]) -> dict[str, int]:
    summary = {
        "total": len(criteria),
        "tercapai": 0,
        "sebagian": 0,
        "belum_tercapai": 0,
        "hampa": 0,
        "belum_diketahui": 0,
    }
    for c in criteria:
        st = c["status"]
        if st == "tercapai":
            summary["tercapai"] += 1
        elif st == "sebagian":
            summary["sebagian"] += 1
        elif st == "belum tercapai":
            summary["belum_tercapai"] += 1
        elif st == "hampa":
            summary["hampa"] += 1
        else:
            summary["belum_diketahui"] += 1
    return summary


def write_grid_csv(path: Path, rows: list[dict[str, Any]]) -> None:
    if not rows:
        return
    fieldnames = list(rows[0].keys())
    with path.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=fieldnames)
        w.writeheader()
        w.writerows(rows)


def write_results_json(path: Path, doc: dict[str, Any]) -> None:
    path.write_text(json.dumps(doc, indent=2) + "\n", encoding="utf-8")
