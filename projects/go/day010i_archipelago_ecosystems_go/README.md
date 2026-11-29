# Day 10i — Atlas Ekosistem Kepulauan Nawasagara (Go 1.21+ Stdlib)

Implementasi **Go** independen (standard library murni, 0 modul eksternal) untuk simulasi beragen **Kepulauan Nawasagara**: `4` ekosistem sintetis terhubung (`MANGROVE`, `SEAGRASS`, `CORAL`, `COASTAL_FOREST`), `16` peran fungsional kanonis (`PREY` & `PREDATOR` berbasis `day008b_wator_cpp` + `14` perluasan), `128` entitas-kohort (`32` per ekosistem), `120` langkah waktu, dan aritmetika *fixed-point* `int64` (`FP_SCALE = 10_000`) untuk paritas *byte-for-byte* dengan implementasi C++20.

Lihat spesifikasi kanonis di [SPEC.md](SPEC.md) dan hasil paritas di [`outputs/day010i/parity_proof.json`](../../../outputs/day010i/parity_proof.json).

## Cara Menjalankan

```bash
cd projects/go/day010i_archipelago_ecosystems_go
gofmt -l .
go vet ./...
go test -race ./...
go build -o nawasagara_go .
./nawasagara_go lines
./nawasagara_go selftest
./nawasagara_go workers 1
./nawasagara_go workers 2
./nawasagara_go workers 4
WORKERS=4 ./nawasagara_go run --out /tmp/day010i_go
```

## Ringkasan Teknis & Hasil

- **Baris Go Efektif**: `3.181` baris (`3.000..5.000`).
- **Grid & Ensemble**: `15.360` skenario (`8 × 4 × 5 × 4 × 3 × 8`), `64` trace `120`-langkah, `32 × 128 × 5 = 20.480` evaluasi CRN.
- **Keluaran Kanonis**: `16.611` berkas (`15.521` CSV + `1.088` SVG valid XML maks `5.328 B` + `atlas_index.html` `0` tautan rusak + `results.json`), `17/17` kriteria `tercapai`, `vacuous_flags = []`.
- **Benchmark (`WORKERS=4`, 5× run)**: Baseline median **`76.7853 s`** (MAD `0.4636 s`), pasca-optimasi median **`30.8325 s`** (MAD `0.1390 s`, **-59.8%**; `S51` `10.6466 s -> 4.3599 s`, **-59.0%**); `Det-CSV-FNV1a = 815811dac17b1f16`, `Det-SVG-FNV1a = b597520d131a7a17`, paritas `1/2/4 = 3051ad98dc73d026`.
