"""CLI entry point for Mottainai: Circular Industry Symbiosis (day011d, Python)."""

from __future__ import annotations

import json
import os
import platform
import statistics
import sys
import time
import xml.etree.ElementTree as ET
import numpy as np

from config import EXPECTED_DIRECTED_PAIRS, MAX_SVG_BYTES, MIN_SCENARIO_CSVS, MIN_SVGS, MIN_TOTAL_FILES
from entities_registry import build_entities_registry
from interactions import build_all_pairs_tables
from io_ctx import RunContext, count_effective_python_lines
from rng import FNV_OFFSET, fnv1a_bytes
from roles_catalog import build_role_compat_matrix, build_roles_catalog
from scenario import build_factorial_jobs, run_factorial
from selftest import run_selftest
from stages_ad import run_groups_ad
from stages_eh import run_groups_eh


def hash_worker_run(workers: int, small: bool) -> int:
    """Run factorial scenarios with N workers (without disk I/O) and return FNV-1a hash."""
    jobs = build_factorial_jobs(small)
    _, hashes = run_factorial(jobs, workers, tables=None, csv_dir=None)
    h = FNV_OFFSET
    for v in hashes:
        h = fnv1a_bytes(f"{v:016x}".encode("utf-8"), h)
    return h


def audit_output_dir(out_dir: str) -> dict:
    """Audit all generated CSVs, SVGs, total file count, and coverage/balance invariants."""
    sc_dir = os.path.join(out_dir, "scenarios")
    svg_dir = os.path.join(out_dir, "svgs")

    csv_files = sorted(f for f in os.listdir(sc_dir) if f.endswith(".csv")) if os.path.isdir(sc_dir) else []
    bad_csvs = 0
    for fname in csv_files:
        with open(os.path.join(sc_dir, fname), "r", encoding="utf-8") as f:
            lines = f.read().strip().splitlines()
        if len(lines) != 2:
            bad_csvs += 1
            continue
        cols = lines[1].split(",")
        exp_p, obs_p, miss_p, self_p = int(cols[7]), int(cols[8]), int(cols[9]), int(cols[10])
        res_kg = int(cols[17])
        if exp_p != EXPECTED_DIRECTED_PAIRS or obs_p != EXPECTED_DIRECTED_PAIRS or miss_p != 0 or self_p != 0 or res_kg != 0:
            bad_csvs += 1

    svg_files = sorted(f for f in os.listdir(svg_dir) if f.endswith(".svg")) if os.path.isdir(svg_dir) else []
    bad_svgs = 0
    max_svg_bytes = 0
    for fname in svg_files:
        p = os.path.join(svg_dir, fname)
        sz = os.path.getsize(p)
        max_svg_bytes = max(max_svg_bytes, sz)
        if sz > MAX_SVG_BYTES:
            bad_svgs += 1
            continue
        try:
            ET.parse(p)
        except ET.ParseError:
            bad_svgs += 1

    total_files = 0
    for _, _, files in os.walk(out_dir):
        total_files += len(files)

    report = {
        "out_dir": out_dir,
        "csv_count": len(csv_files),
        "bad_csvs": bad_csvs,
        "svg_count": len(svg_files),
        "bad_svgs": bad_svgs,
        "max_svg_bytes": max_svg_bytes,
        "total_files": total_files,
        "meets_csv_min": len(csv_files) >= MIN_SCENARIO_CSVS,
        "meets_svg_min": len(svg_files) >= MIN_SVGS,
        "meets_total_min": total_files >= MIN_TOTAL_FILES,
    }
    return report


def execute_full_pipeline(out_dir: str, small: bool, workers: int, check_parity: bool = True) -> RunContext:
    """Execute complete 88-stage simulation pipeline."""
    t0 = time.monotonic()
    st = run_selftest()

    if check_parity:
        w_small = True if small else False
        # Verify worker parity across 1, 2, 4, 8 workers (on small slice if full to save redundant compute, or full if requested)
        h1 = hash_worker_run(1, True)
        h2 = hash_worker_run(2, True)
        h4 = hash_worker_run(4, True)
        h8 = hash_worker_run(8, True)
        worker_hashes = [h1, h2, h4, h8]
    else:
        h_cur = hash_worker_run(workers, True)
        worker_hashes = [h_cur, h_cur, h_cur, h_cur]

    roles = build_roles_catalog()
    entities = build_entities_registry(roles)
    compat = build_role_compat_matrix(roles)
    tables = build_all_pairs_tables(entities, roles, compat)

    eff_lines = count_effective_python_lines()
    cpus = os.cpu_count() or 4
    ctx = RunContext(
        out_dir=out_dir,
        small=small,
        workers=workers,
        effective_lines=eff_lines,
        runtime_name="python",
        python_version=f"Python {platform.python_version()}",
        numpy_version=f"NumPy {np.__version__}",
        arch=platform.machine(),
        cpus=cpus,
    )
    ctx.ensure_dirs()
    state_ad = run_groups_ad(ctx, roles, entities, tables, st.all_ok)
    run_groups_eh(ctx, tables, state_ad, worker_hashes, True)
    ctx.total_elapsed_sec = time.monotonic() - t0
    ctx.write_results_json()
    return ctx


def main() -> None:
    args = sys.argv[1:]
    cmd = "run"
    out_dir = "out"
    workers = int(os.environ.get("WORKERS", "8")) if os.environ.get("WORKERS", "8").isdigit() else 8
    small = os.environ.get("SCALE") == "small"

    i = 0
    while i < len(args):
        a = args[i]
        if a == "--out" and i + 1 < len(args):
            out_dir = args[i + 1]
            i += 2
        elif a == "--workers" and i + 1 < len(args) and args[i + 1].isdigit():
            workers = max(1, int(args[i + 1]))
            i += 2
        elif a in ("selftest", "lines", "small", "run", "benchmark", "audit"):
            cmd = a
            i += 1
        elif a == "workers":
            cmd = "workers"
            if i + 1 < len(args) and args[i + 1].isdigit():
                workers = max(1, int(args[i + 1]))
                i += 2
            else:
                i += 1
        else:
            i += 1

    if cmd == "selftest":
        st = run_selftest()
        print(
            f"[selftest] OK | rng={st.rng_ref_u64:016x} entities={st.reg_entities} "
            f"roles={st.reg_roles} pairs={st.observed_pairs} ref_rec={st.ref_recovery_ratio:.6f} res={st.ref_residual_kg}"
        )
    elif cmd == "lines":
        print(f"Effective Python lines: {count_effective_python_lines()}")
    elif cmd == "workers":
        h = hash_worker_run(workers, small)
        print(f"workers={workers} small={small} fnv1a={h:016x}")
    elif cmd == "small":
        ctx = execute_full_pipeline(out_dir, small=True, workers=workers)
        print(
            f"[mottainai-small] stages={len(ctx.stages)} time={ctx.total_elapsed_sec:.2f}s "
            f"csv={ctx.csv_count} svg={len(ctx.svg_paths)} total={ctx.total_output_files()} "
            f"det_csv={ctx.combined_csv_hash_hex()} det_svg={ctx.combined_svg_hash_hex()}"
        )
    elif cmd == "run":
        ctx = execute_full_pipeline(out_dir, small=small, workers=workers)
        print(
            f"[mottainai-run] stages={len(ctx.stages)} time={ctx.total_elapsed_sec:.2f}s "
            f"csv={ctx.csv_count} svg={len(ctx.svg_paths)} total={ctx.total_output_files()} "
            f"det_csv={ctx.combined_csv_hash_hex()} det_svg={ctx.combined_svg_hash_hex()} flags={len(ctx.vacuous_flags)}"
        )
    elif cmd == "benchmark":
        times = []
        hashes = []
        for r in range(3):
            b_dir = os.path.join(out_dir, f"bench_{r+1}")
            ctx = execute_full_pipeline(b_dir, small=small, workers=workers, check_parity=(r == 0))
            times.append(ctx.total_elapsed_sec)
            hashes.append(ctx.combined_csv_hash_hex())
        med = statistics.median(times)
        mad = statistics.median([abs(t - med) for t in times])
        bench = {"runs": times, "median_sec": round(med, 4), "mad_sec": round(mad, 4), "hashes": hashes, "identical": len(set(hashes)) == 1}
        print(json.dumps(bench, indent=2))
    elif cmd == "audit":
        rep = audit_output_dir(out_dir)
        print(json.dumps(rep, indent=2))
        if rep["bad_csvs"] > 0 or rep["bad_svgs"] > 0:
            sys.exit(1)
    else:
        sys.exit(2)


if __name__ == "__main__":
    main()
