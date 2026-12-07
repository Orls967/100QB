# Agora — Federasi Pasar Terbuka dan Pedagang Kaki Lima Sintetis (S29, C++20)

Simulasi federasi sintetis skala `11e15` (`1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan berarah per skenario, `630` tick, `165` tahap) menggunakan C++20 murni (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`).

## Perintah
- `make` — kompilasi `build/agora`
- `make selftest` — jalankan tepat 1 tes integrasi di `tests/selftest.cpp`
- `make small` — jalankan subset 90 skenario ke `out/`
- `make run` — jalankan seluruh 97.200 skenario ke `../../../outputs/day018l/`
- `make workers` — uji paritas 1/2/4/8 worker
- `make verify` — bundel & verifikasi arsip SVG serta CSV
