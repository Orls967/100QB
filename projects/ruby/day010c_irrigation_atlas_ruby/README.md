# IrrigationAtlas — Lembah Sagara (Day 10 Session c)

Pure-Ruby (`stdlib` only) coupled reservoir, 3-branch canal, and daily root-zone water balance study for the synthetic agricultural valley **Lembah Sagara** (`12` equal-area `10 ha` fields across branches `B0`, `B1`, `B2` over a `120`-day season).

> **Scope disclaimer**: Lembah Sagara and all weather, soil, and crop coefficients are synthetic conceptual parameters designed to evaluate conservation, equal-budget irrigation allocation under growth-stage stress sensitivity (`P2` critical phase), and Common Random Numbers (CRN) comparisons. Yield indices are synthetic model metrics only — not agronomic recommendations or real crop yield forecasts.

## Architecture & Commands

- `bin/irrigation_atlas` — CLI supporting `selftest`, `all`, `group <A..G>`, and `workers <1|2|4>`
- `lib/irrigation_atlas/` — Modular pure-Ruby codebase (`valley.rb`, `weather.rb`, `engine.rb`, `rng.rb`, `stats.rb`, `svg.rb`, `io.rb`, `selftest.rb`, `cli.rb`, `stages_a.rb`..`stages_g.rb`)

```bash
rake selftest              # Run integrated self-test suite
rake lines                 # Count effective Ruby lines in [2500, 4500]
SCALE=small rake run       # Fast smoke run into out_small/ & tmp/
rake run WORKERS=4         # Full 64-stage run (10,240 scenarios + 40x128 CRN + 768 SVGs)
```

## Outputs

- `out/s01_*..s64_*.csv` — Balance fixtures, matched-total rain pairs, phase sensitivity, ranking, equity, and CRN tables
- `out/scenarios/sc_00001.csv..sc_10240.csv` — 10,240 factorial scenario CSVs
- `out/traces/trace_01.csv..trace_40.csv` — 40 sentinel 120-day daily water balance traces
- `../../../outputs/figures/day010c_*.svg` — 768 REXML-validated SVGs (<= 30 KB each)
- `../../../outputs/day010c/atlas_index.html` & `results.json` — Static gallery & criteria summary
- `benchmark_baseline.json` & `benchmark_optimized.json` — 5-run `WORKERS=4` optimization audit (`7.9655 s` → `6.2683 s` median, `-21.31%`, all scientific CSVs/traces/SVGs 100% byte-identical)
