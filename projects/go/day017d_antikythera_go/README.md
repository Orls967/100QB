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
