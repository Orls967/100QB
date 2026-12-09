"""Runner CLI for Metis (day021f): Crank-Nicolson oscillations & Rannacher startup."""

from __future__ import annotations

import os

# PY-05 / PY-06: pin BLAS/OMP threads BEFORE importing numpy or scipy
os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"

import argparse
from pathlib import Path

from metis.grid import default_config, run_pipeline, small_config


def main() -> None:
    parser = argparse.ArgumentParser(description="Metis (day021f) PDE Rannacher runner")
    parser.add_argument("--mode", choices=("full", "small"), default="full")
    parser.add_argument("--workers", type=int, default=4)
    parser.add_argument("--out", type=str, default="out")
    parser.add_argument("--seed", type=int, default=0)
    parser.add_argument("--check-parity", action="store_true")
    args = parser.parse_args()

    proj_dir = Path(__file__).resolve().parent

    if args.check_parity:
        checksums: dict[int, str] = {}
        for w in (1, 2, 4, 8):
            cfg = small_config()
            cfg.workers = w
            cfg.project_dir = proj_dir
            cfg.spec_path = proj_dir / "SPEC.md"
            cfg.doc_path = proj_dir.parents[2] / "docs" / "project-explanations" / "day021f_quant_metis-rannacher.md"
            cfg.write_outputs = False
            rep = run_pipeline(cfg)
            checksums[w] = rep["grid_checksum_fnv1a"]
            print(f"workers={w} checksum={checksums[w]} time={rep['runtime']['seconds']:.3f}s")
        uniq = set(checksums.values())
        if len(uniq) != 1:
            raise SystemExit(f"PARITY FAILURE: {checksums}")
        print(f"PARITY PASS: all workers (1,2,4,8) identical {next(iter(uniq))}")
        return

    cfg = small_config() if args.mode == "small" else default_config()
    cfg.workers = args.workers
    cfg.out_dir = Path(args.out)
    if args.seed != 0:
        cfg.seed = args.seed
    cfg.project_dir = proj_dir
    cfg.spec_path = proj_dir / "SPEC.md"
    cfg.doc_path = proj_dir.parents[2] / "docs" / "project-explanations" / "day021f_quant_metis-rannacher.md"

    rep = run_pipeline(cfg)
    cs = rep["criteria_summary"]
    print(
        f"Metis ({cfg.mode}) completed in {rep['runtime']['seconds']:.3f}s | "
        f"workers={rep['workers']} | checksum={rep['grid_checksum_fnv1a']}"
    )
    print(
        f"Criteria summary: total={cs['total']} tercapai={cs['tercapai']} "
        f"sebagian={cs['sebagian']} belum_tercapai={cs['belum_tercapai']} "
        f"hampa={cs['hampa']} belum_diketahui={cs['belum_diketahui']}"
    )


if __name__ == "__main__":
    main()
