# Clepsydra (`day018i_clepsydra_cpp`)

Simulasi federasi sintetis skala `11e15` untuk desalinasi air laut, daur ulang air limbah, penjadwalan energi dan brine, serta permintaan musiman (konsep **S26**), diimplementasikan dalam C++20 murni (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`).

## Lingkup Sintetis

Seluruh entitas, parameter, distribusi, kebijakan, dan hasil adalah asumsi model sintetis; bukan data teknik, penilaian kelayakan instalasi, atau panduan pengelolaan air dunia nyata.

## Perintah

```bash
make            # kompilasi build/clepsydra
make selftest   # jalankan tepat 1 tes di tests/selftest.cpp
make small      # mode kecil ke out/
make run        # jalankan 97.200 skenario penuh ke ../../../outputs/day018i
make workers    # uji paritas worker 1, 2, 4, 8
make verify     # bundel & verifikasi arsip SVG + CSV, lalu tulis results.json
```
