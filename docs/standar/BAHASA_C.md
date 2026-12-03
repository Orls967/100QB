# Standar Bahasa C (C11) 200QB

Standar proyek C11 untuk `sim` (dan `quant` bila dipilih) pada sesi 103–200.

## Daftar Aturan

- **C-01** [wajib]: Tata letak folder proyek C memuat `Makefile`, `SPEC.md`, `meta.json`, `README.md`, `.gitignore`, `include/*.h`, `src/*.c`, `tests/selftest.c`, dan `out/`. Bukti: `projects/c/day014c_gongsheng_c/Makefile`. Cek: otomatis (`scripts/check_project_standard.py`).
- **C-02** [wajib]: Kompilasi C memakai flag tepat `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude` dengan linker `-lm -lpthread`, tanpa dependensi eksternal di luar libc/POSIX. Bukti: `projects/c/day014c_gongsheng_c/Makefile`. Cek: manual (`grep -E "CFLAGS|LDFLAGS" Makefile`).
- **C-03** [wajib]: Perintah build dan tes persis adalah `make`, `make selftest`, `make small`, `make run`, `make workers`, dan `make verify`. Bukti: `projects/c/day014c_gongsheng_c/Makefile`. Cek: manual (`make selftest`).
- **C-04** [wajib]: Proyek C hanya memiliki `1` berkas tes `tests/selftest.c` dengan tepat `1` fungsi `main(void)` dan tidak memiliki berkas `tests/test_*.c` tambahan. Bukti: `projects/c/day014c_gongsheng_c/tests/selftest.c`. Cek: otomatis (`scripts/check_project_standard.py`).
- **C-05** [wajib]: PRNG deterministik memakai `SplitMix64` sebagai seeder `xoshiro256++` dengan seed per skenario/entitas terpisah, dan flag `-ffp-contract=off` wajib aktif agar hasil `-O0` dan `-O2` identik bit-demi-bit. Bukti: `projects/c/day014c_gongsheng_c/src/rng.c`. Cek: manual (`make workers` dan uji `-O0` vs `-O2`).
- **C-06** [wajib]: Jebakan audit C yang dicegah oleh `selftest` adalah alokasi heap di dalam hot-loop (`loop_allocs == 0`), kontraksi FMA antar-level optimasi, dan konstanta cakupan pasangan alih-alih bitmap. Bukti: `projects/c/day014c_gongsheng_c/tests/selftest.c`. Cek: manual (`make selftest`).
- **C-07** [wajib]: Berkas `.gitignore` proyek C wajib mengecualikan `build/`, `*.o`, `out/`, `*.csv`, dan `*.gz`. Bukti: `projects/c/day014c_gongsheng_c/.gitignore`. Cek: manual (`cat .gitignore`).
