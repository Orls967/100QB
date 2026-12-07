# Xenia (`day019a_xenia_rs`)

Federasi Penerimaan Pengungsi dan Sponsor Komunitas Sintetis (Konsep S30, Skala `11e15`, Rust 2021 tanpa crate eksternal).

## Lingkup Sintetis

Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah model sintetis abstrak (`household-unit`, `housing-place-unit`, `job-place-unit`, kelompok bahasa `L0`–`L5`, dan `tick` abstrak); bukan data empiris, bukan kebijakan suaka, dan bukan nasihat hukum atau imigrasi.

## Perintah

```bash
make            # bangun biner target/release/xenia
make selftest   # jalankan tepat 1 tes integrasi di tests/selftest.rs
make small      # jalankan mode small ke out/
make run        # jalankan simulasi penuh 97.200 skenario ke ../../../outputs/day019a
make workers    # uji paritas worker 1, 2, 4, 8
make verify     # verifikasi arsip SVG & CSV lalu tulis results.json final
make lint       # cargo clippy --all-targets -- -D warnings
```
