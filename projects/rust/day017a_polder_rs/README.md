# Polder (`day017a_polder_rs`)

Simulasi federasi **rawa dan mangrove penyangga pesisir sintetis** (Konsep **S13**, Skala **11e15**, Rust 2021 tanpa crate eksternal, `#![forbid(unsafe_code)]`).

> **Lingkup Sintetis**: Seluruh entitas (`1.020`), peran (`330`), ekosistem (`30`), klaster (`10`), skenario (`97.200`), satuan (`sediment-unit`, `cover-unit`, `water-unit`, `tick`), distribusi, dan keluaran adalah asumsi model sintetis, bukan data atau panduan pengelolaan pesisir dunia nyata.

## Target `Makefile`

- `make` — membangun `target/release/polder` (`cargo build --release`)
- `make selftest` — menjalankan tepat 1 fungsi `#[test]` di `tests/selftest.rs`
- `make small` — menjalankan mode ringkas ke `OUT_DIR ?= out`
- `make run` — menjalankan `97.200` skenario penuh ke `RUN_DIR` (`../../../outputs/day017a`)
- `make workers` — menguji paritas deterministik `1/2/4/8` worker pada mode `small`
- `make verify` — memverifikasi arsip SVG dan CSV lalu menulis `results.json`
- `make lint` — `cargo clippy --all-targets -- -D warnings`
