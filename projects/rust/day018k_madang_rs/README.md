# Madang — Federasi Telemedisin Pedesaan dan Rujukan Sintetis (S28, Rust 2021)

Simulasi federasi sintetis skala `11e15` (`1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan berarah per skenario, `630` tick, `165` tahap) tanpa crate eksternal (`#![forbid(unsafe_code)]`).

## Perintah
- `make` — kompilasi biner rilis `target/release/madang`
- `make selftest` — jalankan tepat 1 tes integrasi di `tests/selftest.rs`
- `make small` — jalankan subset 90 skenario ke `out/`
- `make run` — jalankan seluruh 97.200 skenario ke `../../../outputs/day018k/`
- `make workers` — uji paritas 1/2/4/8 worker
- `make verify` — bundel & verifikasi arsip SVG serta CSV
- `make lint` — `cargo clippy --all-targets -- -D warnings`
