# Day 021i — Meraki (Q18: Shrinkage Kovarian Linear Ledoit–Wolf 2004, Intensitas Optimal Oracle, dan Risiko Portofolio Dimensi Tinggi)

Proyek quant Go 1.22+ (`go1.27.4 darwin/arm64`, stdlib murni, `0` `require` eksternal, `data_source: "synthetic"`, `seed = 2026121071`).

## Pertanyaan Tunggal
*Seberapa dekat intensitas shrinkage analitik Ledoit–Wolf ($\hat{\delta}_{\text{LW}}$) terhadap intensitas optimal oracle ($\delta^*$) dalam norma Frobenius saat rasio dimensi-sampel $c = p/T$ bergerak dari rendah ($0.1$) hingga tinggi/singular ($2.0$), dan seberapa besar peningkatan akurasi estimasi (PRIAL) serta penurunan varians out-of-sample portofolio minimum-varians (GMV) dibanding kovarian sampel $S$?*

## Ringkasan Hasil (`outputs/day021i/results.json`)
- **Status kriteria (`criteria_summary`):** `13/14 tercapai`, `0/14 sebagian`, `1/14 belum tercapai` (`K05`), `0/14 hampa`, `0/14 belum diketahui`.
- **`spec_sha256`:** `320f6dc53ad507696a272311dda088040b82c19463ab15e44843cf107fd5e8fb`
- **`grid_checksum_fnv1a`:** `0xee089103ca3f1903` (deterministik antar-run; paritas worker `1/2/4/8` pada mode `small`: `0x9d6f51361312eb01`).
- **Temuan kunci (`K05` `belum tercapai`, `K06`–`K09` `tercapai`):**
  - Pada `TOEPLITZ` ($p=50, c=0.5$), `PRIAL = 97.38%`, dan pada `ISO_PLB`, `PRIAL = 99.85%` (`delta_LW = 0.9829`).
  - Pada `FACTOR` ($p=50, c=0.5$), $\hat{\delta}_{\text{LW}} = 0.0459$ sangat dekat ke oracle $\delta^*_{\text{pop}} = 0.0469$ (`bias = 0.0010`), namun karena *spike* faktor rank-1 mendominasi norma Frobenius ($\delta^* \approx 4.7\%$), `PRIAL = 68.49% < 80%` (`t = 1.48`) sehingga `K05` berstatus `belum tercapai`. Sebaliknya, varians OOS portofolio GMV (`K08`) turun signifikan (`0.009865` vs `0.012361`, `t = 12.64`), dan pada $c \in \{1.0, 2.0\}$ matriks $\hat{\Sigma}_{\text{LW}}$ tetap SPD.

## Perintah
```bash
go test -race ./...
go vet ./...
go run ./cmd/meraki --check-parity
go run ./cmd/meraki --workers 4 --out ../../../outputs/day021i
```
