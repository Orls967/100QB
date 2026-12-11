"""CLI runner for Lagom (day022e, Q23 Fernholz Stochastic Portfolio Theory)."""

from __future__ import annotations

import os

os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"

import argparse
import subprocess
import time
from pathlib import Path

from lagom.eval import evaluate_all
from lagom.grid import DEFAULT_SEED, PILOT_SEED, compute_grid_checksum, run_grid
from lagom.identity import verify_master_identity_convergence
from lagom.ioout import compute_spec_sha256, write_grid_csv_gz, write_results_json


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
    return sum(
        1
        for p in project_dir.rglob("*")
        if p.is_file() and "__pycache__" not in p.parts and ".pytest_cache" not in p.parts and "out" not in p.parts
    )


def main() -> int:
    parser = argparse.ArgumentParser(description="Lagom Fernholz SPT (day022e, Q23)")
    parser.add_argument("--mode", choices=["pilot", "small", "full"], default="full")
    parser.add_argument("--workers", type=int, default=8)
    parser.add_argument("--out", type=str, default="out")
    parser.add_argument("--check-parity", action="store_true")
    args = parser.parse_args()

    project_dir = Path(__file__).resolve().parent
    out_dir = Path(args.out)

    if args.check_parity:
        ref = None
        for w in (1, 2, 4, 8):
            cells = run_grid(small_mode=True, workers=w, seed=DEFAULT_SEED)
            ck = compute_grid_checksum(cells)
            print(f"workers={w} checksum={ck}")
            if ref is None:
                ref = ck
            elif ck != ref:
                raise SystemExit(f"PARITY MISMATCH on workers={w}: {ck} != {ref}")
        print(f"PARITY OK: 1/2/4/8 bit-identical ({ref})")
        return 0

    if args.mode == "pilot":
        t0 = time.perf_counter()
        id_res = verify_master_identity_convergence(PILOT_SEED)
        cells = run_grid(small_mode=False, workers=args.workers, seed=PILOT_SEED, n_paths_override=40)
        dt = time.perf_counter() - t0
        ck = compute_grid_checksum(cells)
        print(f"pilot cells={len(cells)} sec={dt:.3f} est_full_sec={dt * 12.5:.2f} id_fine={id_res['err_fine']:.2e} order={id_res['emp_order']:.2f} checksum={ck}")
        return 0

    if args.mode == "small":
        t0 = time.perf_counter()
        cells = run_grid(small_mode=True, workers=args.workers, seed=DEFAULT_SEED)
        ck = compute_grid_checksum(cells)
        write_grid_csv_gz(out_dir, cells)
        dt = time.perf_counter() - t0
        print(f"small cells={len(cells)} workers={args.workers} checksum={ck} sec={dt:.3f}")
        return 0

    # full mode
    wall0 = time.perf_counter()
    sim0 = time.perf_counter()
    results = run_grid(small_mode=False, workers=args.workers, seed=DEFAULT_SEED)
    sim_sec = time.perf_counter() - sim0
    ck = compute_grid_checksum(results)
    out_dir.mkdir(parents=True, exist_ok=True)
    write_grid_csv_gz(out_dir, results)

    r1_file = out_dir / "run1_hash.txt"
    if not r1_file.exists():
        r1_file.write_text(ck + "\n", encoding="utf-8")
        runs_equal = True
    else:
        prev = r1_file.read_text(encoding="utf-8").strip()
        (out_dir / "run2_hash.txt").write_text(ck + "\n", encoding="utf-8")
        runs_equal = (prev == ck)

    # Real in-run parity check on small grid (worker 1 vs 4)
    g1 = run_grid(small_mode=True, workers=1, seed=DEFAULT_SEED)
    g4 = run_grid(small_mode=True, workers=4, seed=DEFAULT_SEED)
    parity_1v4 = (compute_grid_checksum(g1) == compute_grid_checksum(g4))

    spec_sha = compute_spec_sha256(project_dir)
    n_tracked = _count_tracked_files(project_dir)
    ev = evaluate_all(results, DEFAULT_SEED, parity_1v4, runs_equal, spec_sha, n_tracked)
    total_sec = time.perf_counter() - wall0

    write_results_json(out_dir, project_dir, DEFAULT_SEED, args.workers, sim_sec, total_sec, ck, spec_sha, ev)
    print(f"full cells={len(results)} checksum={ck} sim_sec={sim_sec:.3f} total_sec={total_sec:.3f}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
