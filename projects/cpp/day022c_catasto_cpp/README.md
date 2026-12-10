# Catasto (`day022c_catasto_cpp`)

Simulasi federasi pendaftaran tanah dan sengketa batas sintetis (konsep **S42**, skala `11e15`) dalam **C++20** pustaka standar murni (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`).

## Struktur Proyek

- `include/*.hpp`, `src/*.cpp`: 15 modul domain (`rng`, `registry`, `parcel`, `boundary`, `dispute`, `budget`, `pairs`, `model`, `scenarios`, `audit`, `stats`, `report_svg`, `stages`, `output`, `main`).
- `tests/selftest.cpp`: 1 fungsi `int main(` untuk verifikasi PRNG, anti-FMA, 3 neraca, registry, all-pairs + lubang (`missing_pairs=1`), sensitivitas, 5 fixture hitung tangan, paritas worker 1 vs 4, `loop_allocs == 0`, detektor `hampa`, dan plasebo bit-identik.
- `SPEC.md`: spesifikasi terkunci (`spec_lock_hash = ab2e26970693b1419431a7f1a5558169b0fff76761a669f11348a6b4a5308200`).

## Perintah Build dan Uji

```bash
make
make selftest
make small
make run
make workers
make verify
```

## Ringkasan Hasil (`outputs/day022c/results.json`)

- **Dimensi:** `1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan berarah/skenario, `630` tick, `165` tahap.
- **Determinisme:** `det_csv_fnv1a = run1_hash = run2_hash = 44bf1b20204b32dc`, paritas worker `1/2/4/8 = 6ed1bd154ab2aaea`.
- **Kriteria:** `12` `tercapai`, `1` `sebagian` (`C15`: portabilitas `-O0`/`-O2` & `/tmp` berstatus `selftest_only`, baris logika non-katalog `3.117`), `2` `belum tercapai` (`C11`: `budget_deficit_unit` konstan `0`; `C13`: `H2` lulus, `H1` & `H3` gagal ambang karena defisit `0` dan mediasi mempercepat waktu penyelesaian).
