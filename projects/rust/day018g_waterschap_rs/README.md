# Waterschap (`day018g_waterschap_rs`)

Simulasi federasi sintetis skala `11e15` untuk pengangkutan sedimen sungai, pengendapan, kenaikan muka banjir, dan penjadwalan kampanye pengerukan (konsep **S25**), diimplementasikan dalam Rust 2021 tanpa crate eksternal (`#![forbid(unsafe_code)]`).

## Lingkup Sintetis

Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis; bukan data hidrologi nyata, nasihat teknik sungai, atau panduan pengerukan dunia nyata.

## Perintah

```bash
make            # build release (target/release/waterschap)
make selftest   # jalankan tepat 1 fungsi #[test] di tests/selftest.rs
make small      # jalankan grid kecil ke out/
make run        # jalankan 97.200 skenario penuh ke ../../../outputs/day018g
make workers    # uji paritas worker 1, 2, 4, 8
make verify     # bundel & verifikasi 40 arsip SVG + CSV, lalu tulis results.json
make lint       # cargo clippy --all-targets -- -D warnings
```
