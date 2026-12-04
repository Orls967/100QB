# Stoa (`day016b_stoa_cpp`)

Simulasi federasi pinjam-antar perpustakaan **100% sintetis** dalam C++20 (skala `11e15`: 1.020 entitas, 330 peran, 30 ekosistem, 97.200 skenario, 1.039.380 pasangan berarah per skenario, 630 langkah, 165 tahap).

## Perintah Build & Run

```bash
make            # kompilasi build/stoa (C++20, -O2, 0 warning)
make selftest   # jalankan 1 tes mandiri (tests/selftest.cpp)
make small      # mode ringkas deterministik ke out/ dan cetak small_csv_fnv1a
make run        # jalankan 97.200 skenario ke ../../../outputs/day016b + arsip .gz
make workers    # uji paritas worker 1/2/4/8
make verify     # verifikasi arsip SVG & CSV lalu tulis results.json
```

## Catatan

Seluruh entitas, judul, katalog, antrean, dan metrik bersifat sintetis (bukan data atau nasihat pengelolaan perpustakaan dunia nyata).
