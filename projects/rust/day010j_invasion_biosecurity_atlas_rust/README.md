# day010j — Atlas Biosekuriti Invasi Kepulauan Nawasagara (Rust)

Implementasi **Rust (edition 2021, standard library saja)** untuk simulasi sintetis biosekuriti invasi lintas 4 ekosistem Kepulauan Nawasagara (`MANGROVE`, `SEAGRASS`, `CORAL`, `COASTAL_FOREST`), dengan paritas byte-identik terhadap implementasi independen Python (`projects/python/day010j_invasion_biosecurity_atlas_python/`).

## Spesifikasi Utama
- **Baseline & Upscale**: Mempertahankan 16 peran kanonis (`R00`–`R15`) dan 128 entitas-kohort baseline (`ENT_000`–`ENT_127`) dari `day010i`, ditambah 64 entitas-kohort baru (`ENT_128`–`ENT_191`) sehingga total **192 entitas unik** (48 per ekosistem).
- **Horison & Skenario**: `128` langkah waktu, `8` strategi biosekuriti (`B0_NoAction` .. `B7_Integrated`), `16.384` skenario faktorial (`8` pola introduksi × `4` invasibilitas lingkungan × `4` konektivitas koridor × `4` cakupan surveilans × `4` latensi respons × `8` strategi), serta ensemble CRN `32 × 128 × 8 = 32.768` evaluasi.
- **Keluaran Kanonis**: `17.718` berkas total (`16.384` CSV skenario, `64` trace sentinel, `84` CSV agregat/audit tahap, `1.184` grafik SVG valid ≤ 15 KB, `atlas_index.html`, dan `results.json`).

## Perintah Build, Uji, dan Eksekusi

```bash
cargo fmt --check
cargo test --offline
cargo build --release --offline

# Selftest & determinisme
./target/release/invasion_biosecurity_atlas selftest

# Paritas worker 1 / 2 / 4 (skala kecil)
SCALE=small ./target/release/invasion_biosecurity_atlas workers 1
SCALE=small ./target/release/invasion_biosecurity_atlas workers 2
SCALE=small ./target/release/invasion_biosecurity_atlas workers 4

# Full run
WORKERS=4 OUT_DIR=../../../outputs/day010j ./target/release/invasion_biosecurity_atlas run
```

## Benchmark & Paritas (3× Full Run, `WORKERS=4`, 10 CPU Apple M-series)
- **Median waktu penuh Rust**: `10,1880 s` (`MAD = 0,0110 s`; run: `10,87 s`, `10,18 s`, `10,19 s`; tersimpan di `benchmark_rust.json`).
- **Paritas worker (`1/2/4`)**: `worker_parity_hex = 234f0ecefd9b6689` (`SCALE=small`: `9105f715a6199a76`).
- **Paritas byte-identik Rust vs Python**: `17.717` berkas non-metadata identik 100% byte demi byte (`det_csv_fnv1a = 7f0d76720821ef65`, `det_svg_fnv1a = 987709ef2c7b66e2`, `tree_manifest_sha256 = 8c973aefc19ae416aaa89f453a8dc6134b91aebdf0b6adc7c193a17cdec62274`).
