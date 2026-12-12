# `day024a` — Kaizen (Q33: Analisis Kesintasan dengan Sensor)

Proyek quant skala penuh (Go `1.22+`, hanya standard library) yang mengkaji penaksir Kaplan–Meier (`KM`), Nelson–Aalen (`NA`), kalibrasi galat baku Greenwood (`SE`), cakupan interval kepercayaan `95%`, serta MLE eksponensial dan Weibull pada `180` sel × `400` replikasi (`72.000` dataset) dengan sensor acak independen.

## Perintah

```bash
go vet ./...
go test -v -count=1 ./...
go test -race -count=1 ./...
go run ./cmd/kaizen --mode small
go run ./cmd/kaizen --check-parity
go run ./cmd/kaizen --mode full --workers 2 --out ../../../outputs/day024a
```

## Ringkasan Hasil (`outputs/day024a/results.json`)

- **`spec_sha256`:** `35ff07f53e7442ae1264e32bc249f0d5e33d9fb61525cabce3c7ecbe0a1a67fe`
- **`grid_checksum_fnv1a`:** `59ea51f237b41cde` (paritas worker `1/2/4/8` = `630c8cfb9428e588`)
- **Kriteria:** **`14/14` `tercapai`** (`0` `sebagian`, `0` `belum_tercapai`, `0` `hampa`, `vacuous_flags = []`)
- **Jangkar & Hipotesis:** `10/10` jangkar (`A1`–`A10`) `tercapai`; `10/10` hipotesis (`H1`–`H10`) `tercapai`
- **Runtime:** `1,969 dtk` (`2` worker, `go1.27.4`, `arm64`, puncak RSS `11,66 MB`)
- **Volume:** `logic_lines_total = 1.690` (`catalog = 26`, `non_catalog = 1.664`), `theory_items_total = theory_items_unique = 22`
