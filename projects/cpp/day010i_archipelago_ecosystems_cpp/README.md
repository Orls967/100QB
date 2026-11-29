# Day 10i — Atlas Ekosistem Kepulauan Nawasagara (C++20 Stdlib)

Implementasi **C++20** independen (`-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror -pedantic`, standard library saja) untuk simulasi beragen **Kepulauan Nawasagara**: `4` ekosistem sintetis terhubung (`MANGROVE`, `SEAGRASS`, `CORAL`, `COASTAL_FOREST`), `16` peran fungsional kanonis (`PREY` & `PREDATOR` berbasis `day008b_wator_cpp` + `14` perluasan), `128` entitas-kohort (`32` per ekosistem), `120` langkah waktu, dan aritmetika *fixed-point* `int64_t` (`FP_SCALE = 10_000`) untuk paritas *byte-for-byte* dengan implementasi Go.

Lihat spesifikasi kanonis di [SPEC.md](../../go/day010i_archipelago_ecosystems_go/SPEC.md) dan bukti paritas di [`outputs/day010i/parity_proof.json`](../../../outputs/day010i/parity_proof.json).

## Cara Menjalankan

```bash
cd projects/cpp/day010i_archipelago_ecosystems_cpp
make all
make test
make lines
./build/nawasagara selftest
./build/nawasagara workers 1
./build/nawasagara workers 2
./build/nawasagara workers 4
WORKERS=4 ./build/nawasagara run --out /tmp/day010i_cpp
```

## Ringkasan Teknis & Hasil

- **Baris C++20 Efektif**: `3.003` baris (`3.000..5.000`).
- **Grid & Ensemble**: `15.360` skenario (`8 × 4 × 5 × 4 × 3 × 8`), `64` trace `120`-langkah, `32 × 128 × 5 = 20.480` evaluasi CRN.
- **Keluaran Kanonis**: `16.611` berkas (`15.521` CSV + `1.088` SVG valid XML maks `5.328 B` + `atlas_index.html` `0` tautan rusak + `results.json`), `17/17` kriteria `tercapai`, `vacuous_flags = []`.
- **Benchmark (`WORKERS=4`, 5× run)**: Baseline median **`68.1972 s`** (MAD `0.1296 s`), pasca-optimasi median **`37.2000 s`** (MAD `0.0835 s`, **-45.5%**; `S51` `9.5355 s -> 5.2604 s`, **-44.8%**); `Det-CSV-FNV1a = 815811dac17b1f16`, `Det-SVG-FNV1a = b597520d131a7a17`, paritas `1/2/4 = 3051ad98dc73d026`, identik *byte-for-byte* (`16.610/16.610` berkas non-metadata) dengan Go.
