"""CLI runner for Day 014f LSV particle calibration & exotic model risk."""

from __future__ import annotations

import argparse
import os
import platform
import time
from pathlib import Path

os.environ.setdefault("OMP_NUM_THREADS", "1")
os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")

from lsv.grid import RunConfig, run_pipeline


def main() -> None:
    parser = argparse.ArgumentParser(description="Day 014f LSV particle calibration runner")
    parser.add_argument("--small", action="store_true", help="Fast smoke mode")
    parser.add_argument("--selftest", action="store_true", help="Run selftest verification")
    parser.add_argument("--check-parity", action="store_true", help="Check worker 1/2/4 parity")
    parser.add_argument("--no-outputs", action="store_true", help="Skip writing outputs")
    parser.add_argument("--workers", type=int, default=4, help="Multiprocessing worker count")
    parser.add_argument("--seed", type=int, default=20261203, help="Base PRNG seed")
    parser.add_argument("--out-dir", type=str, default="outputs/day014f", help="Output directory")
    args = parser.parse_args()

    cfg = RunConfig(seed=args.seed, workers=args.workers, write_outputs=not args.no_outputs)
    if args.small or args.selftest:
        cfg.n_particles_sentinel = 1 << 14
        cfg.n_particles_grid = 1 << 13
        cfg.n_reps_sentinel = 4
        cfg.n_reps_grid = 2

    out_dir = Path(args.out_dir)

    if args.selftest:
        cfg.write_outputs = False
        cfg.workers = 1
        r1 = run_pipeline(cfg, out_dir)
        cfg.workers = 2
        r2 = run_pipeline(cfg, out_dir)
        assert r1["grid_checksum"] == r2["grid_checksum"], "Worker parity mismatch"
        for c in r1["criteria"]:
            if c["id"] in ("C01", "C03", "C06", "C07", "C11", "C12", "C13"):
                assert c["status"] == "tercapai", f"Criterion {c['id']} failed: {c}"
        print(f"SELFTEST OK ({platform.machine()}): checksum=0x{r1['grid_checksum']:016x}")
        return

    if args.check_parity:
        checksums = []
        for w in (1, 2, 4):
            p_cfg = RunConfig(
                seed=cfg.seed,
                workers=w,
                n_particles_sentinel=cfg.n_particles_sentinel,
                n_particles_grid=cfg.n_particles_grid,
                n_reps_sentinel=cfg.n_reps_sentinel,
                n_reps_grid=cfg.n_reps_grid,
                write_outputs=False,
            )
            res = run_pipeline(p_cfg, out_dir)
            print(f"workers={w} checksum=0x{res['grid_checksum']:016x} tercapai={res['summary']['tercapai']}/{res['summary']['total']}")
            checksums.append(res["grid_checksum"])
        assert all(c == checksums[0] for c in checksums), f"Parity mismatch: {checksums}"
        print(f"PARITY OK ({platform.machine()}): 0x{checksums[0]:016x}")
        return

    t0 = time.perf_counter()
    res = run_pipeline(cfg, out_dir)
    elapsed = time.perf_counter() - t0
    sm = res["summary"]
    print(
        f"day014f done in {elapsed:.3f}s ({platform.machine()}, workers={cfg.workers}) | "
        f"checksum=0x{res['grid_checksum']:016x} | tercapai={sm['tercapai']}/{sm['total']} "
        f"belum_tercapai={sm['belum_tercapai']} hampa={sm['hampa']}"
    )
    for c in res["criteria"]:
        print(f"  [{c['status']}] {c['id']}: {c['measured']} (thr: {c['threshold']})")


if __name__ == "__main__":
    main()
