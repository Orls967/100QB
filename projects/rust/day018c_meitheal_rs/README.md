# Meitheal (day018c) — Simulasi Federasi Stok Obat Esensial dan Kekosongan Apotek Sintetis

Proyek Rust 2021 murni (`#![forbid(unsafe_code)]`, nol *crate* eksternal) untuk simulasi federasi stok obat esensial dan kekosongan apotek skala `11e15` (konsep S21, dengan batas keluaran, manifest, baris logika, dan teori 1,5×):
- **1.020 entitas** (`ENT_0000`–`ENT_1019`), **330 peran kanonis** (22 keluarga × 15), **30 ekosistem** (34 entitas/ekosistem).
- **97.200 skenario** (`10` gangguan × `9` rezim permintaan × `5` rezim keandalan pasokan × `4` level kapasitas × `6` aturan operasi × `9` kebijakan).
- **1.039.380 pasangan berarah** per skenario, **630 tick**, **165 tahap** (`S001`–`S165`).
- **>= 9.840 SVG valid** (6 tipe grafik), **>= 158.205 entri manifest logis**, **>= 4.170 baris logika Rust**.

## Lingkup Sintetis

Seluruh entitas, parameter, distribusi, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data medis atau farmasi, penilaian kebutuhan obat, atau panduan operasi apotek dunia nyata.

## Perintah Utama

```bash
make            # membangun target/release/meitheal
make selftest   # menjalankan cargo test --release (1 fungsi uji)
make small      # menjalankan mode small ke out/
make run        # menjalankan small + full run (97.200 skenario) ke ../../../outputs/day018c
make workers    # uji paritas worker 1/2/4/8
make verify     # verifikasi arsip SVG/CSV dan menulis results.json
make lint       # cargo clippy --all-targets -- -D warnings
```
