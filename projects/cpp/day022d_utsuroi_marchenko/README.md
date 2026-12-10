# Utsuroi (`day022d_utsuroi_marchenko`)

Studi transisi fase spike pada kovarian sampel (BBP) dan denoising Marchenko–Pastur untuk portofolio varians minimum (GMV) pada **672** sel grid (`576` nontrivial, `96` plasebo) dalam **C++20** pustaka standar murni (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`).

## Struktur Proyek

- `include/*.hpp`, `src/*.cpp`: 4 mesin independen (`eig_tridiag`, `eig_jacobi`, `theory`, `stieltjes`) + `rng`, `special`, `matrix`, `population`, `estimators`, `portfolio`, `cells`, `grid`, `eval`, `ioout`, `main`.
- `tests/selftest.cpp`: 1 `int main(` (`loop_allocs == 0`, `z_crit = 2.9137`, paritas 1 vs 4, independensi header, 3 probe `hampa`).
- `SPEC.md`: terkunci (`spec_sha256 = a4b364b3fad9b82edef165556bb3bda76b11fe76c7a30183590f3295841d26c1`).

## Perintah

```bash
make
make selftest
make small
make workers
make verify
make run
```

## Ringkasan Hasil (`outputs/day022d/results.json`)

- **Determinisme:** `grid_checksum_fnv1a = 0478fe3c9e948640` (identik 2× full run), paritas worker `1/2/4/8` & `-O0/-O2` `5abf724191c930fe`.
- **Kriteria (`criteria_summary`):** **`7/14` `tercapai`**, **`1/14` `sebagian`** (`K14`: `o0_o2=selftest_only`), **`5/14` `belum tercapai`** (`K06`, `K07`, `K09`, `K10`, `K12`), **`1/14` `hampa`** (`K13`: `vacuous_flags` mencatat `H4` dengan `cohen_d = 51,15` dan `H12` dengan `se = 0`).
