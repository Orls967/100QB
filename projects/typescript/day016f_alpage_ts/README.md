# Alpage (`day016f_alpage_ts`)

Simulasi federasi air lelehan gletser, penyimpanan hulu, dan alokasi hilir **100% sintetis** (Konsep `S12`, Skala `11e15`) dalam TypeScript (Node >= 20).

## Perintah (`SIM-17`, `TS-03`)

- `make` : kompilasi TypeScript (`npm run build`)
- `make selftest` : jalankan `npm test` (`node --test` tepat 1 tes)
- `make small` : jalankan mode kecil ke `OUT_DIR` (default `out/`)
- `make run` : jalankan penuh `97.200` skenario ke `RUN_DIR` (`../../../outputs/day016f`) dan buat arsip `.csv.gz`
- `make workers` : uji paritas `node:worker_threads` `1/2/4/8`
- `make verify` : bundel SVG, verifikasi arsip bit-per-bit, dan finalisasi `results.json`
