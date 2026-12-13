# Taxis (`day017e`, S18)

Simulasi federasi jadwal kereta, rotasi rangkaian dan kru, serta penularan keterlambatan sintetis skala `11e15` dalam C++20 murni (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`).

## Target Makefile

- `make` — build binary `build/taxis`
- `make selftest` — build dan jalankan `./build/selftest`
- `make small` — jalankan subset mode `small` ke `out/`
- `make run` — jalankan 97.200 skenario penuh + arsip `.csv.gz` ke `../../../outputs/day017e`
- `make workers` — verifikasi paritas worker `1/2/4/8`
- `make verify` — bundel/verifikasi arsip SVG & CSV lalu tulis `results.json`

## Status Kriteria & Catatan Audit

- **Kriteria**: `13/15` `tercapai`, `1/15` `sebagian` (`C13_CRNAndHypotheses`), `1/15` `belum tercapai` (`C15_ScopePortabilityDocs`: `logical_lines=2676 < 2775` setelah `tests/selftest.cpp` dikecualikan sesuai `SIM-10`; tanpa kode pengisi).
- **Errata 2026-12-13 (`F-05` retroaktif)**: `Makefile` tidak lagi memindai `tests/*.cpp` untuk `LOGICAL_LINES`/`TOTAL_LINES`, dan `finalize_results_json` memakai hitungan saat build (bukan `run_meta.txt`); `results.json` dibangkitkan ulang lewat `finalize --peak-rss-mb 62` (hash, runtime, dan RSS tidak berubah).
