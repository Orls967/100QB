# Kōryū (`day012a_koryu_rust`)

**Federasi Pertukaran Talenta & Kapabilitas Keterampilan Sintetis** dalam **Rust** (`edition = 2021`, hanya `std`, `#![forbid(unsafe_code)]`, tanpa crate eksternal).

> **Cakupan Sintetis**: Seluruh entitas (`ENT_0000`–`ENT_1087`), peran (`ROL_000`–`ROL_351`), jam-kompetensi, parameter peluruhan, dan hasil simulasi bersifat 100% sintetis.

## Perintah

```bash
make build      # Kompilasi release (opt-level=3, lto=fat, codegen-units=1)
make format     # Format kode dengan cargo fmt
make lint       # cargo fmt --check && cargo clippy --all-targets -- -D warnings
make selftest   # Jalankan cargo test --test selftest + ./target/release/koryu selftest
make small      # Mode uji cepat (360 skenario)
make run        # Full run 101.250 skenario + gzip deterministik
make bench      # Benchmark 3x pada 1.000 skenario
make workers    # Uji paritas worker 1/2/4/8 thread
make verify     # Verifikasi arsip .csv.gz & .tar.gz lalu sinkronkan results.json
make lines      # Hitung baris logika Rust
```
