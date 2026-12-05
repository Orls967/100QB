# Tatara (`day017c_tatara_go`)

Simulasi federasi **penutupan tambang dan pengelolaan limbah tailing sintetis** (Konsep **S15**, Skala **11e15**, Go 1.22+ tanpa dependensi eksternal).

> **Lingkup Sintetis**: Seluruh entitas (`1.020`), peran (`330`), ekosistem (`30`), klaster (`10`), skenario (`97.200`), satuan (`tailings-unit`, `seepage-unit`, `credit-unit`, `tick`), distribusi, dan keluaran adalah asumsi model sintetis, bukan penilaian risiko atau panduan operasi tambang dunia nyata.

## Target `Makefile`

- `make` — membangun `build/tatara`
- `make selftest` — menjalankan tepat 1 fungsi `Test*` di `selftest_test.go`
- `make small` — menjalankan mode ringkas ke `OUT_DIR ?= out`
- `make run` — menjalankan `97.200` skenario penuh ke `RUN_DIR` (`../../../outputs/day017c`)
- `make workers` — menguji paritas deterministik `1/2/4/8` worker pada mode `small`
- `make verify` — memverifikasi arsip SVG dan CSV lalu menulis `results.json`
