# Hydria (`day016e_hydria_go`)

Simulasi federasi energi pasang surut dan gelombang, korosi aset, serta dispatch buffer-jaringan **100% sintetis** (Konsep `S11`, Skala `11e15`) dalam Go 1.22+ tanpa dependensi eksternal.

## Perintah (`SIM-17`)

- `make` : bangun biner `build/hydria`
- `make selftest` : jalankan `go test -v ./...` (1 fungsi tes)
- `make small` : jalankan mode kecil ke `OUT_DIR` (default `out/`)
- `make run` : jalankan penuh `97.200` skenario ke `RUN_DIR` (`../../../outputs/day016e`) dan buat arsip `.csv.gz`
- `make workers` : uji paritas worker `1/2/4/8`
- `make verify` : bundel SVG, verifikasi arsip bit-per-bit, dan finalisasi `results.json`

## Status Kriteria & Catatan Audit

- **Kriteria**: `13/15` `tercapai`, `1/15` `sebagian` (`C13_CRNAndHypotheses`), `1/15` `belum tercapai` (`C15_ScopePortabilityDocs`: `logical_lines=2696 < 2775` setelah `selftest_test.go` dikecualikan sesuai `SIM-10`; tanpa kode pengisi).
- **Errata 2026-12-13 (`F-05` retroaktif)**: `audit.CountGoLines` kini melewati `*_test.go` serta folder `build/`, `out/`, `tests/`; `results.json` dibangkitkan ulang lewat `finalize` (hash, runtime, dan RSS tidak berubah).
