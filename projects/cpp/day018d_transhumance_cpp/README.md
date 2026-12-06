# Transhumance (day018d) — Simulasi Federasi Koridor Satwa dan Perlintasan Jalan Sintetis

Proyek C++20 murni (*standard library* + `std::thread`, tanpa dependensi eksternal) untuk simulasi federasi koridor satwa dan perlintasan jalan skala `11e15` (konsep S22, batas keluaran/manifest/baris logika/teori 1,5×):
- **1.020 entitas** (`ENT_0000`–`ENT_1019`), **330 peran kanonis** (22 keluarga × 15), **30 ekosistem** (34 entitas/ekosistem).
- **97.200 skenario** (`10` gangguan × `9` rezim migrasi × `5` rezim lalu lintas × `4` level kapasitas × `6` aturan operasi × `9` kebijakan).
- **1.039.380 pasangan berarah** per skenario, **630 tick**, **165 tahap** (`S001`–`S165`).
- **>= 9.840 SVG valid** (6 tipe grafik), **>= 158.205 entri manifest logis**, **>= 4.170 baris logika C++**.

## Lingkup Sintetis

Seluruh entitas, parameter, distribusi, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data ekologi, nasihat konservasi, atau panduan rekayasa jalan dunia nyata.

## Perintah Utama

```bash
make            # membangun build/transhumance (-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off)
make selftest   # membangun dan menjalankan ./build/selftest (1 int main)
make small      # menjalankan mode small ke out/
make run        # menjalankan small + full run (97.200 skenario) ke ../../../outputs/day018d
make workers    # uji paritas worker 1/2/4/8
make verify     # verifikasi arsip SVG/CSV dan menulis results.json
```
