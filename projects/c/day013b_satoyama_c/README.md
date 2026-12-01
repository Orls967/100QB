# day013b — Satoyama: Federasi Daya Dukung Wisata dan Kuota Kunjungan Sintetis (C11)

> **Cakupan Sintetis**: Seluruh destinasi (`ENT_0000`–`ENT_1699`), penyedia layanan, kuota kunjungan (orang-jam sintetis), parameter kepadatan/mutu pengalaman, tarif, izin, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau analisis pariwisata dunia nyata, dan tidak menyebut tempat, merek, atau lembaga sungguhan.

## Spesifikasi Utama

- **Entitas & Peran**: `1.700` entitas unik (`34` per ekosistem) dan `550` peran kanonis (`50` keluarga × `11` peran), seluruh `550` peran dipakai minimal `3` entitas.
- **50 Ekosistem Destinasi & Layanan**: `BeachCoast` hingga `WasteSanitationServices` (`E00`–`E49`), masing-masing dengan aturan daya dukung, kepadatan-mutu, musiman, no-show, dan benchmark kontrol sendiri.
- **Interaksi All-Pairs & Horison**: `2.888.300` pasangan berarah per skenario (`1700 × 1699`, `missing_pairs=0`, `self_pairs=0` dihitung dari bitmap) pada `1.032` langkah waktu.
- **Grid Faktorial & Tahapan**: `10 × 15 × 5 × 5 × 5 × 9 = 168.750` skenario (`sc_00000`–`sc_168749`) dan `274` tahap (`S001`–`S274`).
- **Output RAMPING**: `scenarios_all.csv.gz` (`168.750` baris), `30` sampel `samples/sc_00000.csv`..`sc_00029.csv`, `svgs_all.tar.gz` (`14.800` SVG valid XML ≤ `15 KB`), `traces/trace_all_013b.csv.gz`, `ecosystems.csv`, `audits.json`, `results.json` (`< 200 KB`), dan `183.914` entri manifest logis.

## Perintah Makefile

```bash
make format      # Format kode sumber jika clang-format tersedia
make selftest    # Uji PRNG, 550 peran, 1700 entitas, fixture, kontrol negatif, bitmap 2.888.300 & paritas
make workers     # Uji paritas FNV-1a across WORKERS=1, 2, 4, 8
make small       # Mode kecil (180 skenario awal = sc_00000..sc_00179)
make bench       # Benchmark 3x (median & MAD)
make run         # Full run 168.750 skenario + gzip scenarios_all.csv.gz & trace_all_013b.csv.gz
make verify      # Verifikasi arsip .tar.gz & .csv.gz lalu sinkronkan results.json
make lines       # Hitung baris logika C
make clean       # Hapus build/
```
