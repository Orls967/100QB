# day013a — Dujiangyan: Federasi Alokasi dan Hak Air Irigasi Sintetis (C11)

> **Cakupan Sintetis**: Seluruh pengguna, entitas (`ENT_0000`–`ENT_1359`), saluran, waduk, pompa, parameter salinitas/kekeruhan, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau analisis hidrologi/tata air dunia nyata, dan tidak menyebut lembaga, sungai, atau wilayah sungguhan.

## Spesifikasi Utama

- **Entitas & Peran**: `1.360` entitas unik (`34` per ekosistem) dan `440` peran kanonis (`40` keluarga × `11` peran), seluruh `440` peran dipakai minimal `3` entitas.
- **40 Ekosistem Cekungan Irigasi**: `PaddyLowland` hingga `SedimentManagement` (`E00`–`E39`), masing-masing dengan aturan kebutuhan/kualitas, kehilangan rembesan-penguapan, kapasitas, dan benchmark kontrol sendiri.
- **Interaksi All-Pairs & Horison**: `1.848.240` pasangan berarah per skenario (`1360 × 1359`, `missing_pairs=0`, `self_pairs=0` dihitung dari bitmap) pada `825` langkah waktu.
- **Grid Faktorial & Tahapan**: `10 × 12 × 5 × 5 × 5 × 9 = 135.000` skenario (`sc_00000`–`sc_134999`) dan `219` tahap (`S001`–`S219`).
- **Output RAMPING**: `scenarios_all.csv.gz` (`135.000` baris), `60` sampel `samples/sc_00000.csv`..`sc_00059.csv`, `svgs_all.tar.gz` (`≥ 8.700` SVG valid XML ≤ `15 KB`), `traces/trace_all_013a.csv.gz`, `results.json` (`< 200 KB`), dan `≥ 137.500` entri manifest logis.

## Perintah Makefile

```bash
make format      # Format kode sumber jika clang-format tersedia
make selftest    # Uji PRNG, 440 peran, 1360 entitas, fixture, kontrol negatif, bitmap 1.848.240 & paritas
make workers     # Uji paritas FNV-1a across WORKERS=1, 2, 4, 8
make small       # Mode kecil (180 skenario)
make bench       # Benchmark 3x (median & MAD)
make run         # Full run 135.000 skenario + gzip scenarios_all.csv.gz & trace_all_013a.csv.gz
make verify      # Verifikasi arsip .tar.gz & .csv.gz lalu sinkronkan results.json
make lines       # Hitung baris logika C
make clean       # Hapus build/
```
