# Bojagi (`day024d_bojagi_svi`)

Studi kalibrasi SVI bebas arbitrase statis (konsep **Q09**) skala penuh **243.000.000.000** sel Lapis A (`50.000×` `day024c`, `2.500.000×` sim terbesar `97.200`) dalam **C++20** pustaka standar murni + `std::thread` (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, tanpa pustaka eksternal).

## Struktur Proyek

- `include/*.hpp`, `src/*.cpp`: 14 pasangan modul (`alloc_probe`, `rng`, `special`, `treehash`, `svi_raw`, `svi_detect`, `atlas`, `ssvi`, `black`, `mc_density`, `calib`, `grid`, `eval`, `ioout`) + `src/main.cpp`.
- `tests/selftest.cpp`: tepat 1 `int main(` (`22` sub-pemeriksaan termasuk `loop_allocs = 0`, `z_crit_A = 3.94247`, detektor vs enumerasi, `PLB_MIRROR`, `PLB_ORDER`, QP himpunan aktif vs brute force, 3 probe `hampa`).
- `SPEC.md`: terkunci (`spec_sha256 = 6982fbe30b38e6064245f4e95c83b23095f24b00600d308185994582350890da`).
- Volume jujur: `35` berkas terlacak (`<= 60`), `logic_lines_total = 4.692` (`catalog = 19`, `non_catalog = 4.673`), `theory_items_total = theory_items_unique = 24`.

## Perintah

```bash
make
make selftest
make small
make workers
make verify
make run
```

Opsi biner `./build/bojagi`: `--mode small|full`, `--workers N`, `--out DIR`, `--check-parity`, `--compare-with PATH`, `--dump-series PATH`, `--dump-cells SID`.

## Ringkasan Hasil (`outputs/day024d/results.json`)

- **Skala terproses:** Lapis A `243.000.000.000` sel (`60.750.000` seri, `2.700` blok), Lapis B `3.024` irisan SSVI (`252` permukaan, `11.088.000` uji kalender), Lapis C `64` kalibrasi tanpa noise + `1.536` kalibrasi ber-noise + `576` run konvergensi MC (`seed = 2026121309`).
- **Determinisme & kinerja:** `grid_checksum_fnv1a = d31bca0dfcb45bf6` (Lapis A `e212ac7acd4dfeb7`, B `0c2290c395ee5528`, C `456399b63b24e037`), identik bit-demi-bit pada `2×` full run dan seluruh `5` arsip `.csv.gz` (`<= 604.733` B); paritas worker `1/2/4/8` & `-O0/-O2` = `63d519276f8f3e59`; runtime `260,36 s` (`4` worker `arm64`, Apple clang `16.0.0`; Lapis A `230,44 s` = `3,79 ns/sel` ekuivalen 1 inti, B `2,56 s`, C kalibrasi `7,46 s`, C MC `0,90 s`, jangkar `6,81 s`), puncak RSS `39,67 MB`, `loop_allocs = 0`.
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`** (`0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`). Seluruh `10/10` jangkar (`A1`–`A10`) dan `10/10` hipotesis (`H1`–`H10`, termasuk `0` kemelesetan detektor `H2` pada seluruh `60,75` juta seri) `tercapai`. Dua klaim usulan yang diukur secara jujur terbantahkan: `29.921.596 / 54.000.000` (`55,41%`) seri aman-Lee tetap berarbitrase butterfly, dan `497 / 840` (`59,17%`) irisan SSVI dengan `c2 > 4` (`c1 < 4`) tetap bebas arbitrase.
