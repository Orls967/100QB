# Dugnad (`day016c_dugnad_go`)

Simulasi federasi brigade relawan darurat **100% sintetis** (Konsep `S09`, Skala `11e15`) dalam Go 1.22+ tanpa dependensi eksternal.

## Perintah (`SIM-17`)

- `make` : bangun biner `build/dugnad`
- `make selftest` : jalankan `go test -v ./...` (1 fungsi tes)
- `make small` : jalankan mode kecil ke `OUT_DIR` (default `out/`)
- `make run` : jalankan penuh `97.200` skenario ke `RUN_DIR` (`../../../outputs/day016c`) dan buat arsip `.csv.gz`
- `make workers` : uji paritas worker `1/2/4/8`
- `make verify` : bundel SVG, verifikasi arsip bit-per-bit, dan finalisasi `results.json`
