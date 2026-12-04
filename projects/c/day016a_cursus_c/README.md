# `day016a_cursus_c` — Cursus (Konsep `S07`, C11, Skala `11e15`)

Simulasi federasi pos dan kurir jarak terakhir **100% sintetis** berbasis graf berarah hub-spoke, jadwal relai diskret, dan titik serah/loker dalam C11.

## Perintah

```bash
make            # kompilasi build/cursus
make selftest   # uji unit, ledger, all-pairs, kontrol lubang, sensitivitas, 0 alokasi loop
make small      # uji cepat semua 9 kebijakan sebelum lock penuh
make run        # jalankan 97.200 skenario + gzip deterministik
make workers    # uji paritas worker 1/2/4/8
make verify     # verifikasi arsip SVG & skenario serta hasilkan results.json
```
