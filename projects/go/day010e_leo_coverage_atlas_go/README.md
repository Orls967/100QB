# LeoCoverageAtlas — Atlas Konektivitas Kepulauan Sagara (Day 10 Session e)

Pure-Go (`stdlib` only, zero external modules) synthetic LEO satellite constellation coverage and service-continuity study across **5 remote ground station sites** in the synthetic **Kepulauan Sagara** archipelago over a `24`-hour horizon at `5`-minute steps (`288` steps).

> **Synthetic scope disclaimer**: All orbital parameters (nominal circular orbits, spherical rotating Earth), ground station coordinates, failure profiles, and elevation/slant thresholds (`15.0°` nominal mask) are conceptual synthetic settings. Outputs are geometric model metrics only — not real-world satellite coverage predictions or SLA guarantees.

## Commands

```bash
cd projects/go/day010e_leo_coverage_atlas_go

# 1. Unit tests & self-test
go test ./...
go run . selftest

# 2. Fast smoke run into out_small/ & tmp/
SCALE=small go run . run

# 3. Full 64-stage run (10,240 scenarios + 32x64 CRN + 768 SVGs)
WORKERS=4 go run . run

# 4. Worker determinism parity & effective Go line count
WORKERS=1 go run . run
go run . workers 1
go run . workers 2
go run . workers 4
go run . lines
```

## Outputs

- `out/s01_*..s64_*.csv` — Orbital/geometry fixtures, visibility/handover/failure tables, CRN contrasts, and audit summaries
- `out/scenarios/sc_00001.csv..sc_10240.csv` — 10,240 factorial scenario CSVs (recording all 3 handover rules per scenario)
- `out/traces/trace_01.csv..trace_32.csv` — 32 deterministic sentinel 288-step coverage traces
- `../../../outputs/figures/day010e_*.svg` — 768 hand-written XML-validated SVGs (<= 30 KB each)
- `../../../outputs/day010e/atlas_index.html` & `results.json` — Static gallery & criteria manifest
