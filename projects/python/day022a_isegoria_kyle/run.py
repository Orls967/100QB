"""CLI runner for Isegoria (day022a, Q27 Kyle 1985 equilibrium)."""

from __future__ import annotations

import os

os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"

import argparse
import subprocess
import time
from pathlib import Path

from isegoria.eval import SE_FLOOR, evaluate_all, evaluate_criterion
from isegoria.grid import DEFAULT_SEED, compute_grid_checksum, run_grid
from isegoria.ioout import compute_spec_sha256, write_grid_csv_gz, write_results_json


def _count_tracked_files(project_dir: Path) -> int:
    proc = subprocess.run(
        ["git", "ls-files", "."],
        cwd=project_dir,
        capture_output=True,
        text=True,
        check=False,
    )
    lines = [ln.strip() for ln in (proc.stdout or "").splitlines() if ln.strip()]
    if lines:
        return len(lines)
    # Pre-commit fallback: count project source/config files excluding caches
    return sum(
        1
        for p in project_dir.rglob("*")
        if p.is_file() and "__pycache__" not in p.parts and ".pytest_cache" not in p.parts and "out" not in p.parts
    )


def main() -> int:
    parser = argparse.ArgumentParser(description="Isegoria Kyle (1985) Equilibrium (day022a, Q27)")
    parser.add_argument("--mode", choices=["small", "full"], default="full")
    parser.add_argument("--workers", type=int, default=8)
    parser.add_argument("--out", type=str, default="out")
    parser.add_argument("--check-parity", action="store_true")
    args = parser.parse_args()

    project_dir = Path(__file__).resolve().parent
    seed = DEFAULT_SEED

    if args.check_parity:
        ref = None
        for w in (1, 2, 4, 8):
            cells = run_grid(small_mode=True, workers=w, seed=seed)
            ck = compute_grid_checksum(cells)
            print(f"workers={w} checksum={ck}")
            if ref is None:
                ref = ck
            elif ck != ref:
                raise SystemExit(f"PARITY MISMATCH on workers={w}: {ck} != {ref}")
        print("PARITY OK: bit-identical across 1/2/4/8 workers")
        return 0

    t0 = time.perf_counter()
    cells = run_grid(small_mode=(args.mode == "small"), workers=args.workers, seed=seed)
    checksum = compute_grid_checksum(cells)
    elapsed = time.perf_counter() - t0

    out_dir = Path(args.out)
    gz_path = write_grid_csv_gz(out_dir, cells)
    grid_gz_ok = gz_path.is_file() and gz_path.stat().st_size > 0

    # Real runtime checks (QNT-18): 1 vs 4 worker parity on small grid + 3-trigger vacuous detector probe
    ck_w1 = compute_grid_checksum(run_grid(small_mode=True, workers=1, seed=seed))
    ck_w4 = compute_grid_checksum(run_grid(small_mode=True, workers=4, seed=seed))
    parity_1_vs_4_ok = bool(ck_w1) and (ck_w1 == ck_w4)

    probe_flags: list[dict[str, str]] = []
    v1 = evaluate_criterion(True, False, True, 1e-13, SE_FLOOR, 2.0, 0.5, "P1", probe_flags)
    v2 = evaluate_criterion(True, False, True, 1e-3, SE_FLOOR, 1500.0, 0.5, "P2", probe_flags)
    v3 = evaluate_criterion(True, False, True, 1e-3, SE_FLOOR, 2.0, 60.0, "P3", probe_flags)
    vacuous_detector_ok = v1 == "hampa" and v2 == "hampa" and v3 == "hampa" and len(probe_flags) == 3

    spec_sha = compute_spec_sha256(project_dir)
    tracked_count = _count_tracked_files(project_dir)

    eval_bundle = evaluate_all(
        cells=cells,
        parity_1_vs_4_ok=parity_1_vs_4_ok,
        vacuous_detector_ok=vacuous_detector_ok,
        spec_sha256=spec_sha,
        tracked_files_count=tracked_count,
        test_count=1,
        grid_gz_ok=grid_gz_ok,
    )

    write_results_json(
        out_dir=out_dir,
        project_dir=project_dir,
        eval_bundle=eval_bundle,
        workers=args.workers,
        seed=seed,
        checksum=checksum,
        elapsed_sec=elapsed,
        mode=args.mode,
        parity_1_2_4_8_hashes={"small_w1": ck_w1, "small_w4": ck_w4},
    )

    sm = eval_bundle["criteria_summary"]
    print(
        f"Isegoria ({args.mode}, workers={args.workers}) done in {elapsed:.3f}s | "
        f"checksum={checksum} | tercapai={sm['tercapai']}/10 belum={sm['belum_tercapai']} hampa={sm['hampa']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
