# day013c — Nagare: Federasi Likuiditas, Agunan, dan Kliring Antar-Lembaga Sintetis (C11)

> **Cakupan Sintetis**: Seluruh lembaga (`ENT_0000`–`ENT_2159`), instrumen, harga, parameter agunan/haircut, limit eksposur, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan data pasar, bukan model risiko yang dapat dipakai, dan bukan saran keuangan**; tidak menyebut bank, bursa, instrumen, atau regulator sungguhan.

## Spesifikasi Utama

- **Entitas & Peran**: `2.160` entitas unik (`36` per ekosistem) dan `720` peran kanonis (`60` keluarga × `12` peran), seluruh `720` peran dipakai minimal `3` entitas.
- **60 Ekosistem Segmen**: `OvernightRepo` hingga `ResolutionAuthorities` (`E00`–`E59`), masing-masing dengan aturan tenor, haircut, limit, kehilangan, dan benchmark kontrol sendiri.
- **Interaksi All-Pairs & Horison**: `4.663.440` pasangan berarah per skenario (`2160 × 2159`, `missing_pairs=0`, `self_pairs=0` dihitung dari bitmap) pada `1.290` langkah waktu.
- **Grid Faktorial & Tahapan**: `10 × 20 × 5 × 5 × 5 × 9 = 225.000` skenario (`sc_00000`–`sc_224999`) dan `343` tahap (`S001`–`S343`).
- **Output RAMPING**: `scenarios_all.csv.gz` (`225.000` baris), `30` sampel `samples/sc_00000.csv`..`sc_00029.csv`, `svgs_all.tar.gz` (`19.000` SVG valid XML ≤ `15 KB`), `traces/trace_all_013c.csv.gz`, `ecosystems.csv`, `audits.json`, `results.json` (`< 200 KB`), dan `244.439` entri manifest logis.

## Perintah Makefile

```bash
make format      # Format kode sumber jika clang-format tersedia
make selftest    # Uji PRNG, 720 peran, 2160 entitas, fixture, kontrol negatif (termasuk SE-lantai), bitmap 4.663.440
make workers     # Uji paritas FNV-1a across WORKERS=1, 2, 4, 8
make small       # Mode kecil (180 skenario awal = sc_00000..sc_00179)
make bench       # Benchmark 3x (median & MAD)
make run         # Full run 225.000 skenario + gzip scenarios_all.csv.gz & trace_all_013c.csv.gz
make verify      # Verifikasi arsip .tar.gz & .csv.gz lalu sinkronkan results.json
make lines       # Hitung baris logika C
make clean       # Hapus build/
```
