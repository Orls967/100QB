# day010j — Atlas Biosekuriti Invasi Kepulauan Nawasagara (Python)

Implementasi independen **Python (standard library saja, `.venv/bin/python`)** untuk simulasi sintetis biosekuriti invasi lintas 4 ekosistem Kepulauan Nawasagara (`MANGROVE`, `SEAGRASS`, `CORAL`, `COASTAL_FOREST`), menghasilkan keluaran ilmiah dan visual yang identik byte demi byte dengan implementasi Rust (`projects/rust/day010j_invasion_biosecurity_atlas_rust/`).

## Spesifikasi Utama
- **Baseline & Upscale**: 16 peran kanonis (`R00`–`R15`), 128 entitas-kohort baseline (`ENT_000`–`ENT_127`) dari `day010i`, ditambah 64 entitas-kohort baru (`ENT_128`–`ENT_191`) → **192 entitas unik** (48 per ekosistem).
- **Horison & Skenario**: `128` langkah waktu, `8` strategi biosekuriti (`B0_NoAction` .. `B7_Integrated`), `16.384` skenario faktorial, dan ensemble CRN `32 × 128 × 8 = 32.768` evaluasi.
- **Keluaran Kanonis**: `17.718` berkas (`16.384` CSV skenario, `64` trace sentinel, `84` CSV tahap/ekosistem, `1.184` SVG ≤ 15 KB, `atlas_index.html`, `results.json`).

## Perintah Uji dan Eksekusi

```bash
# Unit test & selftest
../../../.venv/bin/python -m unittest test_day010j.py
../../../.venv/bin/python main.py selftest

# Paritas worker 1 / 2 / 4 (skala kecil)
SCALE=small ../../../.venv/bin/python main.py workers 1
SCALE=small ../../../.venv/bin/python main.py workers 2
SCALE=small ../../../.venv/bin/python main.py workers 4

# Full run
WORKERS=4 OUT_DIR=/tmp/day010j_full_py ../../../.venv/bin/python main.py run
```

## Benchmark & Paritas (3× Full Run, `WORKERS=4`, 10 CPU Apple M-series)
- **Median waktu penuh Python**: `300,0628 s` (`MAD = 0,0413 s`; run: `300,02 s`, `300,06 s`, `300,64 s`; tersimpan di `benchmark_python.json`).
- **Paritas worker (`1/2/4`)**: `worker_parity_hex = 234f0ecefd9b6689` (`SCALE=small`: `9105f715a6199a76`).
- **Paritas byte-identik Python vs Rust**: `17.717` berkas non-metadata identik 100% (`det_csv_fnv1a = 7f0d76720821ef65`, `det_svg_fnv1a = 987709ef2c7b66e2`, `tree_manifest_sha256 = 8c973aefc19ae416aaa89f453a8dc6134b91aebdf0b6adc7c193a17cdec62274`).
