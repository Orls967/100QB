# Day 10h — Atlas Rantai Dingin Hasil Laut Teluk Nirmala (`CoastalFishColdChainAtlas`, Rust Stdlib)

Simulasi Rust 2021 stdlib murni (0 crate eksternal, build offline) untuk **Teluk Nirmala**, kota pesisir sintetis dengan `4` titik pendaratan ikan, `3` hub penyimpanan dingin, `16` pasar di `4` distrik, dan horizon `72` langkah per jam. Semua lokasi, tangkapan, suhu, laju penurunan mutu, dan batas mutu bersifat **sintetis** (bukan standar keamanan pangan atau prediksi dunia nyata).

## Cara Menjalankan

```bash
cd projects/rust/day010h_coastal_fish_cold_chain_atlas_rust
cargo fmt --check
cargo test --offline
cargo build --release --offline
./target/release/coastal_fish_cold_chain_atlas selftest
./target/release/coastal_fish_cold_chain_atlas lines
./target/release/coastal_fish_cold_chain_atlas workers 1
./target/release/coastal_fish_cold_chain_atlas workers 2
./target/release/coastal_fish_cold_chain_atlas workers 4
SCALE=small ./target/release/coastal_fish_cold_chain_atlas run
WORKERS=4 ./target/release/coastal_fish_cold_chain_atlas run
```

## Ringkasan Teknis & Hasil

- **Bahasa & Ukuran**: Rust `1.93.1` (`edition = "2021"`, stdlib saja), **`4.152` baris Rust efektif**, `64` tahap (`S01`–`S64`).
- **Grid Faktorial & Ensemble**: `8 × 4 × 5 × 4 × 3 × 8 = 15.360` skenario (`out/scenarios/sc_00001.csv..sc_15360.csv`), `64` trace `72`-jam (`32` sentinel + `32` baseline `K0`), serta ensemble CRN `32 × 128 = 4.096` set × 5 paket rantai dingin.
- **Keluaran & Validasi**: **`16.574` berkas keluaran** (`15.484` CSV + `1.088` SVG valid XML maks `7.212 B <= 15.360 B` + `outputs/day010h/atlas_index.html` ber-`2.176` tautan utuh + `outputs/day010h/results.json`), ukuran commit `9.17 MiB <= 30 MB`, **`16/16` kriteria `tercapai`**, `vacuous_flags = []`.
- **Determinisme & Paritas**: `Det-CSV-FNV1a = 0f11893dfabc5ae2` identik pada 2× eksekusi penuh (`15.50 s` dan `15.24 s`); paritas `workers 1/2/4 = 623374bf91732aa3`.
