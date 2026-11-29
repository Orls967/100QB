"""Stage-by-stage artifact and invariant validators for S01-S88."""

from __future__ import annotations

import json
import os
from typing import Dict, List, Tuple

from config import NUM_STAGES


EXPECTED_STAGE_GROUPS: Tuple[Tuple[str, int, int], ...] = (
    ("A", 1, 11),
    ("B", 12, 22),
    ("C", 23, 33),
    ("D", 34, 44),
    ("E", 45, 55),
    ("F", 56, 66),
    ("G", 67, 77),
    ("H", 78, 88),
)


def validate_stage_manifest(out_dir: str) -> Dict[str, object]:
    """Verify all 88 stage artifacts exist in out_dir/stages and are non-empty."""
    stages_dir = os.path.join(out_dir, "stages")
    if not os.path.isdir(stages_dir):
        return {"ok": False, "found": 0, "missing": [f"S{i:02d}" for i in range(1, NUM_STAGES + 1)]}

    files = os.listdir(stages_dir)
    found_ids = set()
    empty_files: List[str] = []
    for fn in files:
        if fn.startswith("S") and len(fn) >= 3 and fn[1:3].isdigit():
            sid = fn[:3]
            found_ids.add(sid)
            if os.path.getsize(os.path.join(stages_dir, fn)) == 0:
                empty_files.append(fn)

    missing = [f"S{i:02d}" for i in range(1, NUM_STAGES + 1) if f"S{i:02d}" not in found_ids]
    return {
        "ok": len(missing) == 0 and len(empty_files) == 0 and len(found_ids) >= NUM_STAGES,
        "found": len(found_ids),
        "missing": missing,
        "empty_files": empty_files,
    }


def validate_results_json_schema(results_path: str) -> Dict[str, object]:
    """Validate structure and required keys of results.json."""
    with open(results_path, "r", encoding="utf-8") as f:
        data = json.load(f)

    required_top = ("project_id", "day", "session", "synthetic_scope_disclaimer", "runtime", "counts", "determinism", "criteria", "vacuous_flags", "metrics")
    missing_keys = [k for k in required_top if k not in data]
    criteria_count = len(data.get("criteria", []))
    return {
        "ok": len(missing_keys) == 0 and criteria_count == 12,
        "missing_keys": missing_keys,
        "criteria_count": criteria_count,
        "stages_completed": data.get("counts", {}).get("stages_completed", 0),
    }
