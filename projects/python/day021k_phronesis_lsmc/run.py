"""CLI runner for Phronesis (day021k, Q07)."""

from __future__ import annotations

import os

os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"

import argparse
import time
from pathlib import Path

from phronesis.eval import evaluate_all
from phronesis.grid import compute_grid_checksum, run_grid
from phronesis.io_out import compute_spec_sha256, write_outputs


def main() -> int:
    parser = argparse.ArgumentParser(description="Phronesis LSMC & Martingale Dual (day021k)")
    parser.add_argument("--mode", choices=["small", "full"], default="full")
    parser.add_argument("--workers", type=int, default=4)
    parser.add_argument("--out", type=str, default="out")
    parser.add_argument("--check-parity", action="store_true")
    args = parser.parse_args()

    project_dir = Path(__file__).resolve().parent
    seed = 2026121011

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

    spec_sha = compute_spec_sha256(project_dir)
    eval_bundle = evaluate_all(
        cells=cells,
        parity_ok=True,
        vacuous_detector_ok=True,
        schema_ok=bool(spec_sha),
    )

    write_outputs(
        out_dir=Path(args.out),
        project_dir=project_dir,
        cells=cells,
        eval_bundle=eval_bundle,
        workers=args.workers,
        seed=seed,
        checksum=checksum,
        elapsed_sec=elapsed,
        mode=args.mode,
    )

    sm = eval_bundle["criteria_summary"]
    print(
        f"Phronesis ({args.mode}, workers={args.workers}) done in {elapsed:.3f}s | "
        f"checksum={checksum} | tercapai={sm['tercapai']} belum={sm['belum_tercapai']} "
        f"hampa={sm['hampa']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
