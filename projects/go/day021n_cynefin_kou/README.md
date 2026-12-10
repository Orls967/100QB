# Cynefin — Model Lompatan Eksponensial Ganda Kou (2002) vs Merton (1976) (`day021n`)

**Bahasa:** Go 1.22+ (stdlib murni, `0` `require` eksternal)  
**Konsep:** Q06 — Empat mesin harga independen (Gil-Pelaez/Transformasi, COS Fang–Oosterlee, PIDE 1D IMEX + Rannacher, Monte Carlo eksak CRN) dan divergensi terhadap model Merton yang momen ke-1 dan ke-2 ukuran lompatannya dicocokkan.  
**Sumber data:** `data_source: "synthetic"`, `seed = 2026121014`, tanpa data pasar nyata dan tanpa jaringan.

## Pertanyaan Tunggal

*Apakah empat mesin independen (transformasi/inversi, COS, PIDE, Monte Carlo eksak) sepakat tentang harga opsi Kou, dan seberapa besar harga sayap, kemiringan implied volatility (IV), skewness, dan excess kurtosis Kou berbeda dari Merton yang dicocokkan pada momen ke-1 dan ke-2 ukuran lompatan?*

## Struktur Proyek

```text
projects/go/day021n_cynefin_kou/
├── go.mod
├── .gitignore
├── meta.json
├── SPEC.md
├── README.md
├── selftest_test.go
├── cmd/cynefin/main.go
└── internal/
    ├── rng/rng.go             # SplitMix64 -> xoshiro256++, Knuth+PTRS Poisson, MulNoFMA, FNV-1a 64-bit
    ├── special/special.go     # NormPDF, NormCDF, InvNormCDF, Black-Scholes & BS Vega
    ├── kou/kou.go             # Parameter Kou, eksponen karakteristik psi(u), kumulan, titik nol skewness p*
    ├── merton/merton.go       # Pencocokan momen keras m1/m2 dari Kou, deret Poisson-BS tertutup
    ├── iv/iv.go               # Solver Implied Volatility (Newton-Raphson + Brent)
    ├── cos/cos.go             # Mesin 2: Metode COS Fang-Oosterlee + Greeks analitik
    ├── transform/transform.go # Mesin 1: Laplace-Stehfest (utama) & Gil-Pelaez Fourier (cadangan aktif)
    ├── pide/pide.go           # Mesin 3: PIDE 1D IMEX CN + Rannacher + cell-averaging + produk eksponensial
    ├── mc/mc.go               # Mesin 4: MC lompatan Poisson majemuk eksak + CRN + control variate
    ├── metrics/metrics.go     # Statistik Welford, t-stat, Cohen's d, detektor hampa
    ├── grid/grid.go           # Grid 540 sel (360 nontrivial + 180 plasebo lambda=0) & worker pool
    ├── eval/eval.go           # Evaluasi 10 jangkar (A1-A10), 12 hipotesis (H1-H12), 14 kriteria (K01-K14)
    └── ioout/ioout.go         # Penulis results.json & grid.csv.gz + penghitung logic lines
```

## Cara Menjalankan & Menguji

```bash
cd projects/go/day021n_cynefin_kou
go vet ./...
go test -v ./...
go test -race ./...
go run ./cmd/cynefin --mode small
go run ./cmd/cynefin --check-parity
go run ./cmd/cynefin --workers 8 --out ../../../outputs/day021n
```

## Ringkasan Hasil (`outputs/day021n/results.json`)

- **Skala Grid:** `540` sel (`360` nontrivial + `180` plasebo $\lambda = 0$) $\times R = 480$ replikasi CRN per sel (`259.200` sel-replikasi), `runtime = 1.878s` (`workers=8`), `grid_checksum_fnv1a = 0x1f218cbcf9cf7fae` (bit-identik `1/2/4/8` worker).
- **Rute Mesin 1:** Laplace–Stehfest (`N = 14`, 160-bit `math/big.Float`) menghasilkan galat `1.843e-07 > 1e-8` pada batas $\lambda = 0$, sehingga rute cadangan **Gil–Pelaez** aktif (`transform_route = "gil_pelaez"`).
- **Kriteria (`criteria_summary`):** `11/14 tercapai`, `3 sebagian` (`K02`: paritas PIDE `4.82e-4 > 1e-4` meski COS/Transform/Merton `3.03e-11`; `K07`: `H1` put sayap `K=75` di sel berat memberi `t = -1.37` belum signifikan sedangkan `H2` call `K=125` `t = -13.87` dan `H10` digital `K=125` `t = -17.39`; `K14`: paritas `1/2/4/8` dan independensi paket diverifikasi nyata di jalur `run`, sedangkan `go vet`/`go test -race` hanya dibuktikan di luar biner), `0 belum_tercapai`, `0 hampa`.

## Errata / Catatan Audit Day 21

- **F-02 (`QNT-18`):** Jalur `run` kini memverifikasi paritas `1/2/4/8` mode `small`, independensi paket `pide`/`mc`, dan detektor `hampa` (3/3 pemicu) secara nyata; karena `go vet`/`go test -race` tidak dijalankan dari dalam biner, `K14` jujur berstatus `sebagian` (`vet=selftest_only`).
- **F-07:** Jangkar `A5` menguji independensi metode inversi Fourier (COS Fang–Oosterlee vs kuadratur Gil–Pelaez) di atas fungsi karakteristik `kou.Params.CharFunc` yang sama; independensi penuh terhadap CF dibuktikan oleh `internal/pide` (`A6`) dan `internal/mc` (`A7`) yang tidak mengimpor `kou`, `cos`, maupun `transform`.
- **F-09:** `SPEC.md:41` menulis `z_crit_A = 3.914` untuk `m_A = 540`, sedangkan nilai eksak $\Phi^{-1}(1 - 0{,}05/1080) = 3{,}909225$ yang dipakai langsung oleh kode (`results.json`); tidak ada keputusan hipotesis yang berubah.
- **F-12:** Bidang `se`/`t_stat`/`cohen_d` dihilangkan dari hipotesis analitik deterministik `H11_Placebo_AnalyticEqual`.
- **Kesepakatan 4 Mesin:** `A5` (COS vs Gil–Pelaez) `1.09e-07`, `A6` (COS vs PIDE) `3.34e-03`, `A7` (MC vs COS) `max|z| = 2.84 < 3.909`.
- **Pencocokan Momen (`A9`):** varians log-return identik (`err = 0.00`), selisih mean $= -\lambda T(\zeta_K - \zeta_M)$ (`err = 0.00`), kumulan ke-4 vs turunan numerik $\psi$ (`err = 1.17e-08`).
