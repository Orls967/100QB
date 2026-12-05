# Mezzadria (`day017b_mezzadria_rs`)

Simulasi federasi **siklus hara tanah antarpertanian sintetis** (Konsep **S14**, Skala **11e15**, Rust 2021 tanpa crate eksternal, `#![forbid(unsafe_code)]`).

> **Lingkup Sintetis**: Seluruh entitas (`1.020`), peran (`330`), ekosistem (`30`), distrik pertanian (`10`), skenario (`97.200`), satuan (`nutrient-unit`, `amendment-unit`, `carbon-unit`, `tick`), distribusi, dan keluaran adalah asumsi model sintetis, bukan rekomendasi pemupukan atau panduan pertanian dunia nyata.

## Target `Makefile`

- `make` — membangun `target/release/mezzadria` (`cargo build --release`)
- `make selftest` — menjalankan tepat 1 fungsi `#[test]` di `tests/selftest.rs`
- `make small` — menjalankan mode ringkas ke `OUT_DIR ?= out`
- `make run` — menjalankan `97.200` skenario penuh ke `RUN_DIR` (`../../../outputs/day017b`)
- `make workers` — menguji paritas deterministik `1/2/4/8` worker pada mode `small`
- `make verify` — memverifikasi arsip SVG dan CSV lalu menulis `results.json`
- `make lint` — `cargo clippy --all-targets -- -D warnings`
