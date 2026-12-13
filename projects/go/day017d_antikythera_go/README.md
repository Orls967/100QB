# Antikythera (`day017d`, S16)

Simulasi federasi pusat data, pendinginan, tarif listrik waktu-guna, dan migrasi beban sintetis skala `11e15` dalam Go 1.22+ (stdlib murni).

## Target Makefile

- `make` — build binary `build/antikythera`
- `make selftest` — jalankan `go test ./...`
- `make small` — jalankan subset mode `small` ke `out/`
- `make run` — jalankan 97.200 skenario penuh + arsip `.csv.gz` ke `../../../outputs/day017d`
- `make workers` — verifikasi paritas worker `1/2/4/8`
- `make verify` — bundel/verifikasi arsip SVG & CSV lalu tulis `results.json`
- `make vet` / `make race` — `go vet ./...` dan `go test -race ./...`

## Status Kriteria & Catatan Audit

- **Kriteria**: `14/15` `tercapai`, `1/15` `belum tercapai` (`C15_ScopePortabilityDocs`: `logical_lines=2736 < 2775` setelah `selftest_test.go` dikecualikan sesuai `SIM-10`; tanpa kode pengisi).
- **Errata 2026-12-13 (`F-05` retroaktif)**: `output.CountGoLines` kini melewati `*_test.go` dan `FinalizeResultsJSON` menghitung ulang baris dari sumber (bukan dari `run_meta.json`); `results.json` dibangkitkan ulang lewat `finalize --peak-rss-mb 136.9531` (hash, runtime, dan RSS tidak berubah).
