# `day024b` — Jeong (Q24: Pengendalian False Discovery Rate)

Proyek quant skala penuh (Go `1.22+`, hanya standard library) yang mengkaji prosedur Benjamini–Hochberg (`BH`), Benjamini–Yekutieli (`BY`), Holm, dan Bonferroni pada `288` sel × `1.000` replikasi (`288.000` replikasi uji ganda) di bawah independensi, ketergantungan faktor positif, dan pasangan negatif.

## Perintah

```bash
go vet ./...
go test -v -count=1 ./...
go test -race -count=1 ./...
go run ./cmd/jeong --mode small
go run ./cmd/jeong --check-parity
go run ./cmd/jeong --mode full --workers 2 --out ../../../outputs/day024b
```

## Ringkasan Hasil (`outputs/day024b/results.json`)

- **`spec_sha256`:** `83bc30f66ac1da85aa4566868aece69c7edaf3105281f405e9a3e95eb752d928`
- **`grid_checksum_fnv1a`:** `7d71f3774d9c8d11` (paritas worker `1/2/4/8` = `b07ec2c9762cbe0d`)
- **Kriteria:** **`14/14` `tercapai`** (`0` `sebagian`, `0` `belum_tercapai`, `0` `hampa`, `vacuous_flags = []`)
- **Jangkar & Hipotesis:** `10/10` jangkar (`A1`–`A10`) `tercapai`; `10/10` hipotesis (`H1`–`H10`) `tercapai`
- **Runtime:** `3,566 dtk` (`2` worker, `go1.27.4`, `arm64`, puncak RSS `12,55 MB`)
- **Volume:** `logic_lines_total = 1.520` (`catalog = 34`, `non_catalog = 1.486`), `theory_items_total = theory_items_unique = 22`
