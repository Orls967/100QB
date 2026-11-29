# Day 10g — Atlas Ketahanan Gempa & Pemulihan Jaringan Infrastruktur (`LifelineResilienceAtlas`, Kota Wanasagara, Rust Stdlib)

Simulasi Rust 2021 stdlib murni (0 crate eksternal, build offline) untuk **Kota Wanasagara**, kota sintetis `[0, 2400 m] × [0, 2400 m]` beranggotakan `60` simpul & `84` sisi lintas jaringan jalan, listrik, air, serta `12` fasilitas kritis di `4` distrik. Semua geometri, intensitas guncangan, kurva kerentanan, dependensi, dan durasi perbaikan bersifat **sintetis** (bukan peta risiko gempa atau standar teknik sipil dunia nyata).

## Cara Menjalankan

```bash
cd projects/rust/day010g_lifeline_resilience_atlas_rust
cargo fmt --check
cargo test --offline
cargo build --release --offline
./target/release/lifeline_resilience_atlas selftest
./target/release/lifeline_resilience_atlas lines
./target/release/lifeline_resilience_atlas workers 1
./target/release/lifeline_resilience_atlas workers 2
./target/release/lifeline_resilience_atlas workers 4
SCALE=small ./target/release/lifeline_resilience_atlas run
WORKERS=4 ./target/release/lifeline_resilience_atlas run
```

## Ringkasan Teknis & Hasil

- **Bahasa & Ukuran**: Rust `1.93.1` (`edition = "2021"`, stdlib saja), **`4.565` baris Rust efektif**, `64` tahap (`S01`–`S64`).
- **Grid Faktorial & Ensemble**: `8 × 4 × 5 × 4 × 3 × 8 = 15.360` skenario (`out/scenarios/sc_00001.csv..sc_15360.csv`), `64` trace pemulihan `48`-langkah (`32` sentinel + `32` baseline `R0`), serta ensemble CRN `32 × 128 = 4.096` evaluasi × 5 strategi retrofit.
- **Keluaran & Validasi**: **`16.579` berkas keluaran** (`15.489` CSV + `1.088` SVG valid XML maks `10.542 B <= 15.360 B` + `outputs/day010g/atlas_index.html` ber-`2.176` tautan utuh + `outputs/day010g/results.json`), ukuran commit `9.91 MiB <= 30 MB`, **`16/16` kriteria `tercapai`**, `vacuous_flags = []`.
- **Determinisme & Paritas**: `Det-CSV-FNV1a = 738a56040617c310` identik pada eksekusi ulang (`2.24 s`–`2.72 s`); paritas `workers 1/2/4 = b06d2071e2153e9f`.
