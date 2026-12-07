# Pharos (`day018j_pharos_rs`)

Simulasi federasi sintetis skala `11e15` untuk jaringan stasiun cuaca, kegagalan/perbaikan sensor, kontrol mutu, interpolasi, dan asimilasi data (konsep **S27**), diimplementasikan dalam Rust 2021 tanpa crate eksternal (`#![forbid(unsafe_code)]`).

## Lingkup Sintetis

Seluruh entitas, parameter, distribusi, kebijakan, dan hasil adalah asumsi model sintetis; bukan data cuaca nyata, prakiraan operasional, atau panduan jaringan observasi dunia nyata.

## Perintah

```bash
make            # build release (target/release/pharos)
make selftest   # jalankan tepat 1 fungsi #[test] di tests/selftest.rs
make small      # jalankan mode kecil ke out/
make run        # jalankan 97.200 skenario penuh ke ../../../outputs/day018j
make workers    # uji paritas worker 1, 2, 4, 8
make verify     # bundel & verifikasi arsip SVG + CSV, lalu tulis results.json
make lint       # cargo clippy --all-targets -- -D warnings
```
