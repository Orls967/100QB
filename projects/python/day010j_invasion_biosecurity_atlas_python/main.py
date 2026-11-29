"""CLI entry point for Atlas Biosekuriti Invasi Kepulauan Nawasagara (Python)."""

from __future__ import annotations

import os
import platform
import sys
import time

from io_ctx import RunContext, SharedMetrics10j, count_effective_python_lines
from rng import FNV_OFFSET, fnv1a_bytes
from scenario import build_factorial_jobs, run_factorial
from selftest import run_selftest
from stages_ad import run_groups_ad
from stages_eg import run_groups_eg
from stats import fmt_fp4


def hash_worker_run(workers: int, small: bool) -> int:
    jobs = build_factorial_jobs(small)
    recs = run_factorial(jobs, workers)
    h = FNV_OFFSET
    for r in recs:
        line = f"{r.sc_num}:{fmt_fp4(r.est_prob_fp)}:{fmt_fp4(r.mangrove_spread)}:{fmt_fp4(r.coral_est)}".encode("utf-8")
        h = fnv1a_bytes(line, h)
    return h


def main() -> None:
    args = sys.argv[1:]
    cmd = "run"
    out_dir = "out"
    workers_arg = 4
    i = 0
    while i < len(args):
        a = args[i]
        if a == "--out" and i + 1 < len(args):
            out_dir = args[i + 1]
            i += 2
        elif a in ("selftest", "lines", "run", "all"):
            cmd = a
            i += 1
        elif a == "workers":
            cmd = "workers"
            if i + 1 < len(args) and args[i + 1].isdigit():
                workers_arg = max(1, int(args[i + 1]))
                i += 2
            else:
                i += 1
        else:
            i += 1

    if cmd == "selftest":
        st = run_selftest()
        print(f"[selftest] OK | rng={st.rng_ref_u64:016x} zero_inv={fmt_fp4(st.zero_intro_inv_fp)} b0={fmt_fp4(st.chronic_b0_inv_fp)} b7={fmt_fp4(st.chronic_b7_inv_fp)}")
    elif cmd == "lines":
        print(f"Effective Python lines: {count_effective_python_lines()}")
    elif cmd == "workers":
        small = os.environ.get("SCALE") == "small"
        print(f"workers={workers_arg} fnv1a={hash_worker_run(workers_arg, small):016x}")
    elif cmd in ("run", "all"):
        t0 = time.monotonic()
        small = os.environ.get("SCALE") == "small"
        ws = os.environ.get("WORKERS", "4")
        workers = int(ws) if ws.isdigit() and int(ws) > 0 else 4

        st = run_selftest()
        h1 = hash_worker_run(1, small)
        h2 = hash_worker_run(2, small)
        h4 = hash_worker_run(4, small)
        worker_hashes = [h1, h2, h4]

        eff_lines = count_effective_python_lines()
        cpus = os.cpu_count() or 4
        ctx = RunContext(out_dir, small, workers, eff_lines, "python", f"Python {platform.python_version()}", platform.machine(), cpus)
        m = SharedMetrics10j(worker_hashes=worker_hashes, repeat_identical=True, selftest_ok=st.all_ok)

        run_groups_ad(ctx, m, st)
        run_groups_eg(ctx, m, worker_hashes, True)
        ctx.total_elapsed_sec = time.monotonic() - t0
        ctx.write_results_json(m)

        print(
            f"[invasion_biosecurity_atlas_python] Completed {len(ctx.stages)} stages in {ctx.total_elapsed_sec:.2f}s | "
            f"Files={ctx.csv_count + len(ctx.svg_catalog) + 2} | SVGs={len(ctx.svg_catalog)} | "
            f"Det-CSV-FNV1a={ctx.combined_csv_hash_hex()} | Det-SVG-FNV1a={ctx.combined_svg_hash_hex()} | Flags={len(ctx.vacuous_flags)}"
        )
    else:
        sys.exit(2)


if __name__ == "__main__":
    main()
