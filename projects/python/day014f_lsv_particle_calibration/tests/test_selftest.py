"""Single integration test for Day 014f LSV particle calibration."""

from __future__ import annotations

from pathlib import Path
from lsv.grid import RunConfig, run_pipeline


def test_selftest() -> None:
    cfg1 = RunConfig(
        seed=20261203,
        workers=1,
        n_particles_sentinel=1 << 14,
        n_particles_grid=1 << 13,
        n_reps_sentinel=6,
        n_reps_grid=6,
        write_outputs=False,
    )
    cfg2 = RunConfig(
        seed=20261203,
        workers=2,
        n_particles_sentinel=1 << 14,
        n_particles_grid=1 << 13,
        n_reps_sentinel=6,
        n_reps_grid=6,
        write_outputs=False,
    )
    r1 = run_pipeline(cfg1, Path("/tmp/day014f_pytest"))
    r2 = run_pipeline(cfg2, Path("/tmp/day014f_pytest"))
    assert r1["grid_checksum"] == r2["grid_checksum"], "Worker parity mismatch"
    for c in r1["criteria"]:
        if c["id"] in ("C01", "C03", "C06", "C07", "C11", "C12", "C13"):
            assert c["status"] == "tercapai", f"Criterion {c['id']} failed: {c}"
