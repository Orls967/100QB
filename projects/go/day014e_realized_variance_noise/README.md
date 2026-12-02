# Day 014e — Estimasi Varians Terintegrasi di Bawah Derau Mikrostruktur (Go Murni)

Proyek Go murni (`go 1.22`, stdlib saja, tanpa modul eksternal, tanpa cgo, tanpa jaringan) yang mengimplementasikan estimasi varians terintegrasi (*Integrated Variance*) di bawah derau mikrostruktur melalui aljabar matriks berpita (*banded*) eksak $O(n \cdot b)$ dan simulasi Monte Carlo CRN paralel (`sync.WaitGroup`).

## Build, Test & Run

```bash
cd projects/go/day014e_realized_variance_noise
go build ./...
go vet ./...
go test -v ./...
go run ./cmd/run --check-parity --small
go run ./cmd/run --workers 8 --out-dir ../../../outputs/day014e
```

## Struktur Kode

- [internal/rng/rng.go](internal/rng/rng.go) — `SplitMix64`, `Xoshiro256Pp`, normal Box–Muller, Poisson eksak, *hash* FNV-1a
- [internal/special/special.go](internal/special/special.go) — PDF/CDF/invers CDF normal, kuadratur Gauss–Legendre, optimisasi *golden-section* diskret
- [internal/linalg/banded.go](internal/linalg/banded.go) — Matriks simetris berpita `SymBand`, `TraceASigma`, `VarQuadratic` ($O(n \cdot b)$)
- [internal/covar/covar.go](internal/covar/covar.go) — Matriks bentuk kuadrat untuk `RV`, `RV_sparse`, `TSRV`, `MSRV`, `PA`, `RK_Parzen`, `RK_TH`
- [internal/estimators/estimators.go](internal/estimators/estimators.go) — Evaluator jalur $O(n)$ (termasuk *pre-averaging* berbasis *prefix sum*), $\hat{\omega}^2_{\text{Oomen}}$, varians asimtotik
- [internal/jump/jump.go](internal/jump/jump.go) — `BipowerVariation`, `ThresholdRV`, uji lompatan `BNSJumpTestRaw` & `BNSJumpTestPreAveraged`
- [internal/exact/exact.go](internal/exact/exact.go) — Rumus tertutup A1, momen eksak `EvalQuadraticExact`, pencarian parameter optimal `OptimizeCell`
- [internal/mc/mc.go](internal/mc/mc.go) & [internal/grid/grid.go](internal/grid/grid.go) — Mesin MC deterministik (`BlockSize = 1024`), *grid* `240` sel, uji salah-spesifikasi, hipotesis & kontrol negatif
- [internal/svg/svg.go](internal/svg/svg.go) & [internal/jsonout/jsonout.go](internal/jsonout/jsonout.go) — 14 SVG valid XML, galeri HTML, CSV, `results.json`
- [selftest_test.go](selftest_test.go) — Satu fungsi tes `TestSelftest`

## Ringkasan Hasil (`seed = 20261203`, `NSentinel = 200.000`, `NGrid = 5.000`)

- **Waktu penuh**: `126,143 s` (`workers = 8`) & `205,232 s` (`workers = 4`), `darwin/arm64`, *checksum* bit-identik `0x437d407923ab4576`.
- **Kriteria**: **`13 tercapai`**, **`1 belum tercapai`** (`C10`: `H1=true`, `H2=false`, `H3=true`, `placebo t = -0,59`), **`0 hampa`**.
- **Peta Optimal & Salah-Spesifikasi**: `0/30` ketidakcocokan peringkat eksak vs MC pada model dasar i.i.d.; `4/9` pergeseran pemenang pada salah-spesifikasi (`ar1` dan `tick`).

Artefak: [SPEC.md](SPEC.md), [results.json](../../../outputs/day014e/results.json), [grid_results.csv](../../../outputs/day014e/grid_results.csv), dan [rv_gallery.html](../../../outputs/day014e/rv_gallery.html).
