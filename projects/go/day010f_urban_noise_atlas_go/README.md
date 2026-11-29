# Day 10f — Atlas Paparan Kebisingan Perkotaan (`UrbanNoiseAtlas`, Kota Senandika, Go Stdlib)

Simulasi Go stdlib murni (0 modul eksternal) untuk **Kota Senandika**, kota sintetis `[0, 2400 m] × [0, 2400 m]` beranggotakan `24` segmen jalan, `8` sumber tetap, `64` titik penerima pada `4` distrik, dan `8` blok waktu harian × 3 jam. Semua geometri, volume lalu lintas, level sumber, populasi, angin, dan biaya bersifat **sintetis** (bukan peta kebisingan atau klaim kesehatan dunia nyata).

## Cara Menjalankan

```bash
cd projects/go/day010f_urban_noise_atlas_go
go test ./...
go vet ./...
go run . selftest
go run . lines
go run . workers 1
go run . workers 2
go run . workers 4
SCALE=small go run . run
WORKERS=4 go run . run
```

## Ringkasan Teknis & Hasil

- **Bahasa & Ukuran**: Go `go1.27.4` (stdlib saja), **`3.019` baris Go efektif**, `64` tahap (`S01`–`S64`).
- **Grid Faktorial & Ensemble**: `8 × 4 × 5 × 4 × 3 × 8 = 15.360` skenario (`out/scenarios/sc_00001.csv..sc_15360.csv`), `64` trace sentinel (`32` sentinel + `32` baseline berpasangan), serta ensemble CRN `32 × 128 = 4.096` evaluasi × 5 paket mitigasi.
- **Keluaran & Validasi**: **`16.578` berkas keluaran** (`15.488` CSV + `1.088` SVG valid XML maks `7.416 B <= 15.360 B` + `outputs/day010f/atlas_index.html` ber-`2.176` tautan utuh + `outputs/day010f/results.json`), ukuran commit `8.28 MiB <= 30 MB`, **`17/17` kriteria `tercapai`**, `vacuous_flags = []`.
- **Determinisme & Paritas**: `Det-CSV-FNV1a = 1b5e1e4c54e1d96b` identik pada 2× eksekusi penuh (`32.87 s` dan `31.73 s`); paritas `workers 1/2/4 = 1c17a2e53472875a`.
