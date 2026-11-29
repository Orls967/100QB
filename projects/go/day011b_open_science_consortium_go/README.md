# `day011b` — Atlas Konsorsium Sains Terbuka Nawasagara (Go)

Implementasi **Go murni (standard library saja, `go 1.22+`)** untuk simulasi konsorsium sains terbuka lintas disiplin berskala **336 entitas**, **104 peran kanonis** (`13` keluarga × `8` peran), **9 ekosistem riset sintetis**, **192 langkah waktu**, **30.720 skenario faktorial**, dan **112.560 interaksi berarah all-pairs** (`336 × 335`) pada setiap skenario.

> Seluruh aktor, data, benchmark, dan hasil bersifat **100% sintetis**. Proyek ini tidak membuat klaim tentang mutu riset atau performa disiplin nyata.

## Spesifikasi Utama

- **Entitas & Peran**: `336` entitas unik (`ENT_000`–`ENT_335`), `104` peran kanonis (`RL000`–`RL103` dalam 13 keluarga × 8 peran, setiap peran dipakai minimal 3 entitas).
- **Sembilan Ekosistem Riset**: `E0_CLIMATE_SYSTEMS` (38), `E1_OCEAN_CRYOSPHERE` (38), `E2_BIODIVERSITY_METHODS` (38), `E3_AGRICULTURE_TRIALS` (37), `E4_PUBLIC_HEALTH_MODELS` (37), `E5_ENERGY_SYSTEMS` (37), `E6_MATERIALS_SCIENCE` (37), `E7_AI_COMPUTING` (37), `E8_DISASTER_RESILIENCE` (37).
- **Interaksi All-Pairs Berarah**: `112.560` pasangan berarah per skenario (`expected_pairs=112560`, `observed_pairs=112560`, `missing_pairs=0`, `self_pairs=0`), diproses di dalam loop 192 langkah menggunakan matriks kompatibilitas `104 × 104` dan bitmap kompak `14,1 KB` tanpa alokasi heap di loop panas.
- **Grid Faktorial & CRN**: `8 × 5 × 4 × 4 × 4 × 3 × 4 = 30.720` skenario; `32` sentinel × `64` replikasi × `4` kebijakan akses data = `8.192` evaluasi CRN.
- **Keluaran Kanonis (`outputs/day011b/`)**: `30.720` CSV skenario, `2.065` SVG valid XML (`<= 15 KB`), `33` trace (termasuk `ref_all_pairs_112560.csv`), `9` berkas benchmark ekosistem terpisah, `atlas_index.html`, dan `results.json` (`>= 32.800` berkas total).

## Perintah Uji & Eksekusi

```bash
# Format, vet, unit test, dan race detector
gofmt -w .
go vet ./...
go test ./...
go test -race ./...

# Selftest & hitung baris Go efektif
go run ./cmd/consortium selftest
go run ./cmd/consortium lines

# Mode kecil (256 skenario)
SCALE=small WORKERS=4 go run ./cmd/consortium run --out out

# Paritas worker 1 / 2 / 4 / 8
WORKERS=1 go run ./cmd/consortium workers 1
WORKERS=2 go run ./cmd/consortium workers 2
WORKERS=4 go run ./cmd/consortium workers 4
WORKERS=8 go run ./cmd/consortium workers 8

# Full run kanonis ke outputs/day011b
WORKERS=4 go run ./cmd/consortium run --out ../../../outputs/day011b

# Benchmark 3x full run (median & MAD)
WORKERS=4 go run ./cmd/consortium bench
```
