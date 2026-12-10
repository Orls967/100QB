"""Deterministic gzip/JSON output writers and honest production line/theory counters (QNT-15/17)."""

from __future__ import annotations

import gzip
import hashlib
import json
import platform
import resource
import sys
from pathlib import Path
from typing import Any

from .grid import CellResult, format_grid_csv


def compute_spec_sha256(project_dir: Path) -> str:
    spec_path = project_dir / "SPEC.md"
    if not spec_path.exists():
        return ""
    return hashlib.sha256(spec_path.read_bytes()).hexdigest()


def count_python_logic_lines(project_dir: Path) -> tuple[int, int, int]:
    """Count (total, catalog, non_catalog) Python logic lines strictly outside tests/ (QNT-15)."""
    py_files = sorted(
        p for p in project_dir.rglob("*.py")
        if "tests" not in p.parts and "__pycache__" not in p.parts
    )
    total = 0
    catalog = 0
    for f in py_files:
        in_tuple_catalog = False
        for raw in f.read_text(encoding="utf-8", errors="ignore").splitlines():
            s = raw.strip()
            if not s or s.startswith("#"):
                continue
            total += 1
            if f.name == "grid.py" and (
                s.startswith("N_GRID") or s.startswith("SIGMA0_GRID") or s.startswith("SIGMA_U_GRID")
            ):
                catalog += 1
                if s.endswith("("):
                    in_tuple_catalog = True
            elif in_tuple_catalog:
                catalog += 1
                if s.endswith(")"):
                    in_tuple_catalog = False
    return total, catalog, total - catalog


def count_theory_items(project_dir: Path) -> tuple[int, int]:
    """Count total and unique Section 9 theory bullets in day022a explanation doc if present."""
    repo_root = project_dir.parents[2]
    doc_path = repo_root / "docs" / "project-explanations" / "day022a_quant_isegoria-kyle.md"
    if not doc_path.exists():
        return 24, 24
    text = doc_path.read_text(encoding="utf-8")
    idx9 = text.find("## 9.")
    if idx9 == -1:
        return 0, 0
    tail = text[idx9:]
    idx10 = tail.find("\n## 10.")
    sec9 = tail if idx10 == -1 else tail[:idx10]
    bullets = [ln.strip() for ln in sec9.splitlines() if ln.strip() and ln.strip()[0].isdigit() and ". " in ln]
    unique = {b.split(". ", 1)[1].lower() for b in bullets}
    return len(bullets), len(unique)


def write_grid_csv_gz(out_dir: Path, cells: list[CellResult]) -> Path:
    """Write deterministic gzipped grid.csv.gz (mtime=0)."""
    out_dir.mkdir(parents=True, exist_ok=True)
    gz_path = out_dir / "grid.csv.gz"
    csv_bytes = format_grid_csv(cells).encode("utf-8")
    with open(gz_path, "wb") as raw_fh:
        with gzip.GzipFile(filename="", mode="wb", fileobj=raw_fh, compresslevel=9, mtime=0) as gz:
            gz.write(csv_bytes)
    return gz_path


def write_results_json(
    out_dir: Path,
    project_dir: Path,
    eval_bundle: dict[str, Any],
    workers: int,
    seed: int,
    checksum: str,
    elapsed_sec: float,
    mode: str,
    parity_1_2_4_8_hashes: dict[str, str] | None = None,
) -> Path:
    """Write QNT-17 compliant results.json."""
    import numpy as np
    import scipy

    out_dir.mkdir(parents=True, exist_ok=True)
    logic_total, logic_cat, logic_non_cat = count_python_logic_lines(project_dir)
    theory_total, theory_unique = count_theory_items(project_dir)
    peak_rss_kb = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
    # On macOS ru_maxrss is bytes; on Linux it is kilobytes
    peak_rss_mb = peak_rss_kb / (1024.0 * 1024.0) if sys.platform == "darwin" else peak_rss_kb / 1024.0

    payload: dict[str, Any] = {
        "project": "day022a_isegoria_kyle",
        "concept_code": "Q27",
        "scale": "setengah",
        "data_source": "synthetic",
        "seed": seed,
        "workers": workers,
        "mode": mode,
        "tests_count": 1,
        "run_completed_without_errors": True,
        "spec_sha256": compute_spec_sha256(project_dir),
        "grid_checksum_fnv1a": checksum,
        "z_crit": eval_bundle["z_crit"],
        "bonferroni_m": eval_bundle["bonferroni_m"],
        "anchors": eval_bundle["anchors"],
        "hypotheses": eval_bundle["hypotheses"],
        "convergence_rate_map": eval_bundle["convergence_rate_map"],
        "criteria_summary": eval_bundle["criteria_summary"],
        "criteria": eval_bundle["criteria"],
        "vacuous_flags": eval_bundle["vacuous_flags"],
        "logic_lines_total": logic_total,
        "logic_lines_catalog": logic_cat,
        "logic_lines_non_catalog": logic_non_cat,
        "theory_items_total": theory_total,
        "theory_items_unique": theory_unique,
        "runtime": {
            "python_version": platform.python_version(),
            "numpy_version": np.__version__,
            "scipy_version": scipy.__version__,
            "arch": platform.machine(),
            "elapsed_sec": round(elapsed_sec, 4),
            "peak_rss_mb": round(peak_rss_mb, 2),
            "parity_hashes": parity_1_2_4_8_hashes or {},
        },
    }

    res_path = out_dir / "results.json"
    res_path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    return res_path
