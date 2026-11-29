"""RunContext, stage manifest, effective source line counter, and results.json writer."""

from __future__ import annotations

from dataclasses import dataclass, field
import json
import os
import time
from typing import Any, Dict, List

from config import (
    APRIORI_CRITERIA,
    MIN_EFFECTIVE_LINES,
    MIN_SCENARIO_CSVS,
    MIN_SVGS,
    MIN_TOTAL_FILES,
    NUM_STAGES,
    PROJECT_ID,
    PROJECT_TITLE,
    SESSION_DAY,
    SESSION_LETTER,
)
from rng import FNV_OFFSET, fnv1a_bytes, fnv1a_text, sha256_bytes


def count_effective_python_lines(project_root: str | None = None) -> int:
    """Count non-empty, non-comment Python lines across src/ and tests/."""
    if project_root is None:
        project_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    total = 0
    for sub in ("src", "tests"):
        folder = os.path.join(project_root, sub)
        if not os.path.isdir(folder):
            continue
        for fname in sorted(os.listdir(folder)):
            if not fname.endswith(".py"):
                continue
            fpath = os.path.join(folder, fname)
            with open(fpath, "r", encoding="utf-8") as f:
                for line in f:
                    s = line.strip()
                    if s and not s.startswith("#"):
                        total += 1
    return total


@dataclass
class StageRecord:
    stage_id: str
    group: str
    name: str
    artifact_path: str
    summary: str
    elapsed_ms: float


@dataclass
class RunContext:
    out_dir: str
    small: bool
    workers: int
    effective_lines: int
    runtime_name: str
    python_version: str
    numpy_version: str
    arch: str
    cpus: int
    stages: List[StageRecord] = field(default_factory=list)
    csv_hashes: List[int] = field(default_factory=list)
    svg_hashes: List[int] = field(default_factory=list)
    svg_paths: List[str] = field(default_factory=list)
    other_files: List[str] = field(default_factory=list)
    csv_count: int = 0
    vacuous_flags: List[str] = field(default_factory=list)
    criteria_status: Dict[str, str] = field(default_factory=dict)
    total_elapsed_sec: float = 0.0
    extra_metrics: Dict[str, Any] = field(default_factory=dict)

    def ensure_dirs(self) -> None:
        for sub in ("", "stages", "scenarios", "ecosystems", "traces", "svgs", "audits"):
            os.makedirs(os.path.join(self.out_dir, sub) if sub else self.out_dir, exist_ok=True)

    def record_stage(self, stage_id: str, group: str, name: str, rel_path: str, content: str, summary: str, t0: float) -> str:
        full_path = os.path.join(self.out_dir, rel_path)
        os.makedirs(os.path.dirname(full_path), exist_ok=True)
        with open(full_path, "w", encoding="utf-8") as f:
            f.write(content)
        self.other_files.append(rel_path)
        elapsed_ms = (time.monotonic() - t0) * 1000.0
        self.stages.append(StageRecord(stage_id, group, name, rel_path, summary, round(elapsed_ms, 3)))
        return full_path

    def combined_csv_hash_hex(self) -> str:
        h = FNV_OFFSET
        for v in self.csv_hashes:
            h = fnv1a_bytes(f"{v:016x}".encode("utf-8"), h)
        return f"{h:016x}"

    def combined_svg_hash_hex(self) -> str:
        h = FNV_OFFSET
        for v in self.svg_hashes:
            h = fnv1a_bytes(f"{v:016x}".encode("utf-8"), h)
        return f"{h:016x}"

    def total_output_files(self) -> int:
        return self.csv_count + len(self.svg_paths) + len(set(self.other_files)) + 1  # +1 for results.json

    def write_results_json(self) -> str:
        payload = {
            "project_id": PROJECT_ID,
            "project_title": PROJECT_TITLE,
            "day": SESSION_DAY,
            "session": SESSION_LETTER,
            "synthetic_scope_disclaimer": (
                "All entities, prices, quality parameters, process profiles, synthetic emissions, "
                "and benchmarks are 100% synthetic. Not real-world operational or LCA data."
            ),
            "runtime": {
                "python_version": self.python_version,
                "numpy_version": self.numpy_version,
                "arch": self.arch,
                "cpus": self.cpus,
                "workers": self.workers,
                "small_mode": self.small,
                "elapsed_sec": round(self.total_elapsed_sec, 4),
            },
            "counts": {
                "stages_completed": len(self.stages),
                "expected_stages": NUM_STAGES,
                "scenario_csvs": self.csv_count,
                "svg_files": len(self.svg_paths),
                "other_files": len(set(self.other_files)) + 1,
                "total_output_files": self.total_output_files(),
                "effective_python_lines": self.effective_lines,
            },
            "determinism": {
                "det_csv_fnv1a": self.combined_csv_hash_hex(),
                "det_svg_fnv1a": self.combined_svg_hash_hex(),
            },
            "criteria": [
                {"id": cid, "description": desc, "status": self.criteria_status.get(cid, "belum diketahui")}
                for cid, desc in APRIORI_CRITERIA
            ],
            "vacuous_flags": self.vacuous_flags,
            "metrics": self.extra_metrics,
        }
        out_path = os.path.join(self.out_dir, "results.json")
        raw = json.dumps(payload, indent=2)
        with open(out_path, "w", encoding="utf-8") as f:
            f.write(raw + "\n")
        return sha256_bytes(raw.encode("utf-8"))
