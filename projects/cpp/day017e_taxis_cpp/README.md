# Taxis (`day017e`, S18)

Simulasi federasi jadwal kereta, rotasi rangkaian dan kru, serta penularan keterlambatan sintetis skala `11e15` dalam C++20 murni (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`).

## Target Makefile

- `make` — build binary `build/taxis`
- `make selftest` — build dan jalankan `./build/selftest`
- `make small` — jalankan subset mode `small` ke `out/`
- `make run` — jalankan 97.200 skenario penuh + arsip `.csv.gz` ke `../../../outputs/day017e`
- `make workers` — verifikasi paritas worker `1/2/4/8`
- `make verify` — bundel/verifikasi arsip SVG & CSV lalu tulis `results.json`
