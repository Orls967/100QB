# Komorebi (`day019b_komorebi_cpp`)

Federasi Jaringan Pengisian Kendaraan Listrik Sintetis (Konsep `S31`, Skala `11e15`, C++20 tanpa pustaka eksternal).

## Lingkup Sintetis

Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah model sintetis abstrak (`vehicle-unit`, `energy-unit`, `charger-hour-unit`, dan `tick` abstrak); bukan data jaringan listrik, bukan tarif nyata, bukan kebijakan energi, dan bukan panduan penempatan dunia nyata.

## Perintah

```bash
make            # bangun biner build/komorebi (-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off)
make selftest   # jalankan tepat 1 tes integrasi di tests/selftest.cpp
make small      # jalankan mode small ke out/
make run        # jalankan simulasi penuh 97.200 skenario ke ../../../outputs/day019b
make workers    # uji paritas worker 1, 2, 4, 8
make verify     # verifikasi arsip SVG & CSV lalu tulis results.json final
```
