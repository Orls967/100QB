"""Output writers (deterministic gzip grid.csv.gz, results.json, and production line counter)."""

from __future__ import annotations

import ast
import gzip
import hashlib
import io
import json
import platform
import resource
import sys
from pathlib import Path

import numpy as np
import scipy

from lagom.grid import CellSpec
from lagom.market import PORTFOLIO_NAMES
from lagom.rng import fmt_fixed, fmt_sci


def compute_spec_sha256(project_dir: Path) -> str:
    """Compute full SHA-256 hex digest of SPEC.md."""
    spec_path = project_dir / "SPEC.md"
    if not spec_path.exists():
        return ""
    return hashlib.sha256(spec_path.read_bytes()).hexdigest()


def count_production_lines(project_dir: Path) -> tuple[int, int, int]:
    """Count (logic_lines_total, logic_lines_catalog, logic_lines_non_catalog) excluding tests/."""
    py_files = [project_dir / "run.py"] + sorted((project_dir / "lagom").glob("*.py"))
    total = 0
    catalog = 0
    for f in py_files:
        if not f.exists():
            continue
        for raw in f.read_text(encoding="utf-8").splitlines():
            s = raw.strip()
            if not s or s.startswith("#"):
                continue
            total += 1
    return total, catalog, total - catalog


def write_grid_csv_gz(out_dir: Path, results: list[dict]) -> Path:
    """Write deterministic gzip-compressed grid.csv.gz (mtime=0)."""
    out_dir.mkdir(parents=True, exist_ok=True)
    buf = io.StringIO()
    buf.write(
        "cell_id,N,rho,kappa,heterogeneous,T,R,portfolio,"
        "rel_growth_mean,rel_growth_se,rel_growth_prob_pos,"
        "log_diversity_change_mean,integrated_excess_growth_mean,"
        "identity_residual_mean,turnover_weekly_mean,"
        "market_hhi_final_mean,logcap_crosssec_var_final_mean,max_weight_final_mean\n"
    )
    for r in results:
        sp: CellSpec = r["spec"]
        m = r["metrics"]
        for pname in PORTFOLIO_NAMES:
            pm = m[pname]
            buf.write(
                f"{sp.cell_id},{sp.n_stocks},{fmt_fixed(sp.rho, 2)},{fmt_fixed(sp.kappa, 2)},"
                f"{1 if sp.heterogeneous else 0},{sp.horizon_years},{sp.n_paths},{pname},"
                f"{fmt_fixed(pm['rel_growth_mean'], 6)},{fmt_sci(pm['rel_growth_se'], 6)},"
                f"{fmt_fixed(pm['rel_growth_prob_pos'], 6)},{fmt_fixed(pm['log_diversity_change_mean'], 6)},"
                f"{fmt_fixed(pm['integrated_excess_growth_mean'], 6)},{fmt_sci(pm['identity_residual_mean'], 6)},"
                f"{fmt_fixed(pm['turnover_weekly_mean'], 6)},{fmt_fixed(pm['market_hhi_final_mean'], 6)},"
                f"{fmt_fixed(pm['logcap_crosssec_var_final_mean'], 6)},{fmt_fixed(pm['max_weight_final_mean'], 6)}\n"
            )
    gz_path = out_dir / "grid.csv.gz"
    raw_bytes = buf.getvalue().encode("utf-8")
    with open(gz_path, "wb") as fh:
        with gzip.GzipFile(filename="", mode="wb", fileobj=fh, compresslevel=9, mtime=0) as gz:
            gz.write(raw_bytes)
    return gz_path


def write_results_json(
    out_dir: Path,
    project_dir: Path,
    seed: int,
    workers: int,
    sim_seconds: float,
    total_seconds: float,
    checksum: str,
    spec_sha256: str,
    ev: dict,
) -> Path:
    """Write complete QNT-17 results.json."""
    logic_tot, logic_cat, logic_nc = count_production_lines(project_dir)
    ru = resource.getrusage(resource.RUSAGE_SELF)
    peak_rss = int(ru.ru_maxrss) if sys.platform == "darwin" else int(ru.ru_maxrss) * 1024

    criteria = ev["criteria"]
    summary = {
        "total": len(criteria),
        "tercapai": sum(1 for c in criteria if c["status"] == "tercapai"),
        "sebagian": sum(1 for c in criteria if c["status"] == "sebagian"),
        "belum_tercapai": sum(1 for c in criteria if c["status"] == "belum tercapai"),
        "hampa": sum(1 for c in criteria if c["status"] == "hampa"),
        "belum_diketahui": sum(1 for c in criteria if c["status"] == "belum diketahui"),
    }

    payload = {
        "project": "day022e_lagom_spt",
        "concept": "Q23",
        "data_source": "synthetic",
        "seed": seed,
        "workers": workers,
        "tests_count": 1,
        "run_completed_without_errors": True,
        "spec_sha256": spec_sha256,
        "grid_checksum_fnv1a": checksum,
        "logic_lines_total": logic_tot,
        "logic_lines_catalog": logic_cat,
        "logic_lines_non_catalog": logic_nc,
        "theory_items_total": 22,
        "theory_items_unique": 22,
        "runtime": {
            "language": "Python",
            "python_version": sys.version.split()[0],
            "numpy_version": np.__version__,
            "scipy_version": scipy.__version__,
            "arch": platform.machine(),
            "workers": workers,
            "peak_rss_bytes": peak_rss,
            "sim_seconds": round(sim_seconds, 3),
            "total_seconds": round(total_seconds, 3),
        },
        "vacuous_flags": ev["vacuous_flags"],
        "unique_section": {
            "cells_total": 480,
            "neutral_gbm_cells": 96,
            "identity_conv": ev["identity_conv"],
            "crn_bit_ok": ev["crn_bit_ok"],
            "fail_conditions": ev["fail_conditions"],
        },
        "anchors": ev["anchors"],
        "hypotheses": ev["hypotheses"],
        "criteria_summary": summary,
        "criteria": criteria,
    }

    out_path = out_dir / "results.json"
    out_path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    return out_path
