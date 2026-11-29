# Day 11c — Atlas Manajemen Lalu Lintas Orbit Sintetis (Go)

Simulasi deterministik **Atlas Manajemen Lalu Lintas Orbit Sintetis** menggunakan Go stdlib murni (`go 1.22+`). Seluruh entitas, orbit, ketidakpastian posisi, manuver penghindaran tabrakan (CAM), konsumsi bahan bakar, dan gangguan cuaca antariksa bersifat **sintetis** dan tidak merepresentasikan objek atau regulasi operasi antariksa nyata.

## Skala Sistem

- **432 entitas orbit sintetis** (`ENT_000`–`ENT_431`, 36 entitas per ekosistem)
- **136 peran kanonis** (`RL000`–`RL135`, 17 keluarga × 8 peran, seluruhnya terpakai)
- **12 ekosistem orbit sintetis** (`E0_VLEO_DRAG` s.d. `E11_SERVICING_CORR`)
- **256 langkah waktu** per skenario
- **186.192 pasangan berarah** (`432 × 431`) per skenario (`missing_pairs = 0`, `self_pairs = 0`)
- **40.960 skenario faktorial** (`8 × 5 × 4 × 4 × 4 × 16`)
- **64 tahap eksekusi** (`S01`–`S64`) dengan galeri statis (`atlas_index.html`) dan `>= 2.688` SVG valid (`<= 15 KB`)

## Perintah Verifikasi & Eksekusi

```bash
# Format, vet, dan unit test (termasuk race detector)
gofmt -w .
go vet ./...
go test -count=1 ./...
go test -race ./...

# Audit selftest dan jumlah baris efektif Go
go run ./cmd/orbital selftest
go run ./cmd/orbital lines

# Uji skala kecil cepat (256 skenario)
SCALE=small WORKERS=4 go run ./cmd/orbital run --out out

# Build binary dan jalankan full run (40.960 skenario)
go build -o /tmp/day011c_orbital ./cmd/orbital
WORKERS=4 /tmp/day011c_orbital run --out ../../../outputs/day011c

# Uji paritas worker (1/2/4/8) dan benchmark 3x full run
WORKERS=4 /tmp/day011c_orbital bench
```

## Catatan

- Semua perhitungan menggunakan aritmetika fixed-point (`FP_SCALE = 10000`) dan PRNG deterministik `SplitMix64` sehingga keluaran CSV dan SVG identik secara byte antar-worker (`1/2/4/8`) dan antar-run.
- Dokumentasi lengkap tersedia pada `docs/project-explanations/day011c_orbital-conjunction-atlas-go.md`.
