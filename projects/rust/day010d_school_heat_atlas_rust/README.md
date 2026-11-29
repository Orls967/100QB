# SchoolHeatAtlas — Kampus Arunika (Day 10 Session d)

Pure-Rust (`edition = "2021"`, `std` library only, zero external crates, offline build) thermal resilience study for the synthetic school campus **Kampus Arunika** (`12` zones across `3` buildings over a `7`-day event at `15`-minute steps = `672` steps).

> **Synthetic scope disclaimer**: All buildings, weather profiles, thermal parameters, occupancy schedules, and comfort thresholds (`T_thresh = 28.0 °C` study parameter) are purely conceptual synthetic model settings. Exposure hours and degree-hours are model metrics only — not medical diagnoses or universal building/safety standards.

## Commands

```bash
cd projects/rust/day010d_school_heat_atlas_rust

# 1. Unit tests & self-test
cargo test
cargo run --release -- selftest

# 2. Fast smoke run into out_small/ & tmp/
SCALE=small cargo run --release -- run

# 3. Full 64-stage run (10,240 scenarios + 32x64 CRN + >=700 SVGs)
cargo run --release -- run

# 4. Deterministic worker parity (1, 2, 4 std::thread workers)
WORKERS=1 cargo run --release -- run
WORKERS=2 cargo run --release -- run
WORKERS=4 cargo run --release -- run
cargo run --release -- workers 4
```

## Outputs

- `out/s01_*..s64_*.csv` — Energy balance fixtures, weather/retrofit/HVAC tables, CRN contrasts, and audit summaries
- `out/scenarios/sc_00001.csv..sc_10240.csv` — 10,240 factorial scenario CSVs
- `out/traces/trace_01.csv..trace_32.csv` — 32 deterministic sentinel 672-step traces
- `../../../outputs/figures/day010d_*.svg` — Hand-written XML-validated SVGs (<= 30 KB each)
- `../../../outputs/day010d/atlas_index.html` & `results.json` — Static gallery & criteria manifest
- `out/s65_c11_mitigation_audit.csv` — Separate follow-up passive mitigation audit for the 12 `c11` cases (`R2` shading `61.04 °C`, night-flush `76.16 °C`)
- `benchmark_baseline.json` & `benchmark_optimized.json` — 5-run `WORKERS=4` audit (`1.8900 s` → `1.5198 s` median, `-19.59%`, all 11,097 scientific files 100% byte-identical)
