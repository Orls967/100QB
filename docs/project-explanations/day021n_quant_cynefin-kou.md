# Cynefin — Model Lompatan Eksponensial Ganda Kou (2002) vs Merton (1976) (`day021n`)

## 1. Tujuan & Pertanyaan Tunggal

**Cynefin** (`projects/go/day021n_cynefin_kou`, Hari 21 sesi n, konsep **Q06**) mengkaji model difusi-lompatan eksponensial ganda **Kou (2002)** dalam bahasa **Go 1.22+** menggunakan **stdlib murni** (`0` dependensi eksternal). Pertanyaan tunggal proyek:

> *Apakah empat mesin penetapan harga independen (transformasi/inversi Fourier Gil-Pelaez, metode COS Fang–Oosterlee, PIDE 1D IMEX dengan Rannacher, dan Monte Carlo eksak) sepakat tentang harga opsi Kou, dan seberapa besar harga sayap, kemiringan implied volatility (IV), skewness, serta excess kurtosis Kou berbeda dari model Merton (1976) yang momen ke-1 dan ke-2 ukuran lompatannya dicocokkan?*

Seluruh data bersifat **sintetis** (`data_source: "synthetic"`, `seed = 2026121014`, `pilot_seed = 2026121099`), tanpa data pasar nyata dan tanpa jaringan.

## 2. Rumusan Matematis & Pencocokan Momen

Di bawah ukuran *risk-neutral* $\mathbb{Q}$ dengan log-return $X_T = \ln(S_T / S_0)$:

$$\frac{dS_t}{S_{t^-}} = (r - q - \lambda \zeta_K)\,dt + \sigma\,dW_t + d\!\left(\sum_{i=1}^{N_t}\left(e^{Y_i} - 1\right)\right), \qquad N_t \sim \text{Poisson}(\lambda t)$$

Ukuran lompatan Kou $Y$ berdistribusi eksponensial ganda asimetris:
- Dengan peluang $p$, $Y = +\text{Exp}(\eta_1)$ ($\eta_1 > 1$); dengan peluang $1 - p$, $Y = -\text{Exp}(\eta_2)$ ($\eta_2 > 0$).
- Kompensator martingale: $\zeta_K = \mathbb{E}[e^Y] - 1 = \frac{p\eta_1}{\eta_1 - 1} + \frac{(1 - p)\eta_2}{\eta_2 + 1} - 1$.
- Eksponen karakteristik: $\psi_K(u) = iu\!\left(r - q - \frac{1}{2}\sigma^2 - \lambda\zeta_K\right) - \frac{1}{2}\sigma^2 u^2 + \lambda\!\left(\frac{p\eta_1}{\eta_1 - iu} + \frac{(1-p)\eta_2}{\eta_2 + iu} - 1\right)$, memenuhi kondisi martingale $\psi_K(-i) = r - q$.

Untuk setiap tupel Kou $(\lambda, p, \eta_1, \eta_2)$, model **Merton** yang dicocokkan momen ke-1 dan ke-2 memakai $\lambda$ dan $\sigma$ yang sama serta $Y_M \sim \mathcal{N}(\mu_J, \sigma_J^2)$ dengan:

$$m_1 = \frac{p}{\eta_1} - \frac{1-p}{\eta_2}, \qquad m_2 = \frac{2p}{\eta_1^2} + \frac{2(1-p)}{\eta_2^2}, \qquad \mu_J = m_1, \qquad \sigma_J^2 = m_2 - m_1^2, \qquad \zeta_M = e^{\mu_J + \sigma_J^2/2} - 1$$

Akibatnya **varians log-return** $\kappa_2 = \sigma^2 T + \lambda T m_2$ identik persis, sedangkan **mean log-return berbeda** sebesar $-\lambda T(\zeta_K - \zeta_M)$ (dilaporkan sebagai jangkar `A9`). Titik nol skewness Kou terletak pada $p^* = \eta_1^3 / (\eta_1^3 + \eta_2^3)$, yaitu `0,771429` untuk `(15, 10)` dan `(6, 4)`, serta `0,822368` untuk `(10, 6)`. Karena seluruh grid memakai $p \in \{0.20, 0.40, 0.70\} < p^*$, skewness analitik Kou tetap negatif di seluruh 360 sel nontrivial.

## 3. Arsitektur Empat Mesin Harga Independen

Paket-paket mesin dipisahkan tegas (`internal/pide` dan `internal/mc` dilarang mengimpor `internal/cos` atau `internal/transform`, diverifikasi via `go list`):

1. **Mesin 1 (`internal/transform/transform.go`):** Rute utama transformasi Laplace terhadap $T$ dengan Gaver–Stehfest (`N = 14`, `math/big.Float` 160-bit) menghasilkan galat `1.843e-07 > 1e-8` pada pengujian batas $\lambda = 0$ (Black–Scholes). Sesuai aturan rancangan, rute cadangan **inversi Fourier Gil–Pelaez** adaptif diaktifkan (`RouteUsed = "gil_pelaez"`, `method: "independent_method"`).
2. **Mesin 2 (`internal/cos/cos.go`):** Metode COS Fang–Oosterlee ($N = 512$, rentang kumulan $L = 12.0$) untuk Call, Put, Digital Call, serta Greeks analitik ($\Delta, \Gamma, \mathcal{V}$).
3. **Mesin 3 (`internal/pide/pide.go`):** PIDE 1D IMEX Crank–Nicolson pada domain log-harga $[-2.5, 2.5]$ (`N_x = 801`, `N_t = 160`) dengan *Rannacher startup* 4 setengah-langkah Implicit Euler, *cell-averaging* payoff di sekitar strike, predictor-corrector orde-2, dan integrasi produk eksponensial eksak $O(N_x)$ rekursif untuk integral lompatan.
4. **Mesin 4 (`internal/mc/mc.go`):** Simulasi eksak proses Poisson majemuk tanpa bias diskretisasi waktu (`M = 128` pasangan antitetik = `256` lintasan per replikasi, `R = 480` replikasi per sel) dengan `SplitMix64 -> xoshiro256++`, sampler Poisson Knuth+PTRS, Common Random Numbers (CRN) untuk Kou vs Merton, dan *control variate* $e^{-rT}S_T$.

## 4. Grid Eksperimen & Anggaran

Grid penuh terdiri dari `540` sel (`360` nontrivial + `180` plasebo $\lambda = 0$):
- $S_0 = 100, r = 0.05, q = 0.01, \sigma = 0.16$.
- $\lambda \in \{0.0, 1.5, 4.0\}$ (3) $\times$ $p \in \{0.20, 0.40, 0.70\}$ (3) $\times$ $(\eta_1, \eta_2) \in \{(15, 10), (10, 6), (6, 4)\}$ (3) $\times$ $K/S_0 \in \{0.75, 0.90, 1.00, 1.10, 1.25\}$ (5) $\times$ $T \in \{0.10, 0.25, 0.50, 1.00\}$ (4).
- Waktu eksekusi penuh dengan `8` worker adalah `1.878 detik` (`peak_rss = 52.7 MB`), dengan `grid_checksum_fnv1a = 0x1f218cbcf9cf7fae` bit-identik pada `1/2/4/8` worker.

## 5. Hasil 10 Jangkar (`A1`–`A10`)

| Jangkar | Deskripsi | Hasil Terukur | Toleransi | Status |
| :--- | :--- | :--- | :--- | :--- |
| `A1` | $\phi(0)=1$ & martingale $\psi(-i)=r-q$ | `3.47e-17` | `<= 1e-12` | `tercapai` |
| `A2` | Paritas Put-Call (COS/Trans/Mer & PIDE) | `3.03e-11` / `4.82e-04` | `<= 1e-10` / `<= 1e-4` | `sebagian` |
| `A3` | Limit $\lambda=0$ ke Black–Scholes | `4.14e-11` | `<= 1e-08` | `tercapai` |
| `A4` | Merton COS vs Deret Poisson-BS | `1.22e-09` | `<= 1e-08` | `tercapai` |
| `A5` | Kou COS vs Gil–Pelaez | `1.09e-07` | `<= 1e-06` | `tercapai` |
| `A6` | Kou COS vs PIDE 1D IMEX | `3.34e-03` | `<= 5e-03` | `tercapai` |
| `A7` | MC Eksak vs COS (`max \|z\|`, $m_A=540$) | `2.843` | `< 3.909` | `tercapai` |
| `A8` | Greeks COS ($\Delta, \Gamma, \mathcal{V}$) vs Beda Hingga | `4.96e-06` | `<= 1e-05` | `tercapai` |
| `A9` | Varians identik, selisih mean, kumulan ke-4 | `0.00 / 0.00 / 1.17e-08` | `<= 1e-12 / <= 1e-6` | `tercapai` |
| `A10` | Solver IV bolak-balik ($\lambda=0 \implies \sigma$) | `6.38e-16` | `<= 1e-10` | `tercapai` |

## 6. Hasil 12 Hipotesis Bonferroni (`H1`–`H12`, $m = 12$, $z_{\text{crit}} = 2.8653$)

| Hipotesis | Deskripsi | Terukur | SE | `t_stat` | `cohen_d` | Status |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `H1` | Sel berat Put `K=75`: Kou $\ne$ Merton | `-0.1409` | `0.1028` | `-1.37` | `-0.06` | `belum tercapai` |
| `H2` | Sel berat Call `K=125`: Kou $\ne$ Merton | `-0.7338` | `0.0529` | `-13.87` | `-0.63` | `tercapai` |
| `H3` | Excess kurtosis Kou $>$ Merton | `+2.4058` | `0.1863` | `+12.91` | `+0.59` | `tercapai` |
| `H4` | CVaR 1% sisi kiri Kou lebih ekstrem | `+0.1762` | `0.0230` | `+7.67` | `+0.35` | `tercapai` |
| `H5` | Skewness Kou naik dengan $p$ & tetap negatif | `+1.3016` | `0.0490` | `+26.56` | `+1.71` | `tercapai` |
| `H6` | Kemiringan IV ($K=75 - K=125$) $p=0.2 > p=0.7$ | `+0.2964` | `0.0152` | `+22.76` | `+1.47` | `tercapai` |
| `H7` | Penebalan ekor `(15,10)->(6,4)` perbesar `\|Kou-Mer\|` | `+1.0992` | `0.0664` | `+16.56` | `+1.07` | `tercapai` |
| `H8` | Intensitas $\lambda: 1.5 \to 4.0$ perbesar `\|Kou-Mer\|` | `+0.5762` | `0.0749` | `+7.69` | `+0.50` | `tercapai` |
| `H9` | Rasio `\|Kou-Mer\|/Mer` lebih besar di $T=0.10$ vs $T=1.0$ | `+0.4092` | `0.0307` | `+13.35` | `+0.86` | `tercapai` |
| `H10` | Digital Call `K=125` sel berat: Kou $\ne$ Merton | `-0.0263` | `0.0015` | `-17.39` | `-0.79` | `tercapai` |
| `H11` | Plasebo $\lambda=0$: `\|Kou-Mer\| <= 1e-12` (180 sel) | `0.00` | `0.00` | `0.00` | `0.00` | `tercapai` |
| `H12` | Plasebo $\lambda=0$: MC vs BS & kurtosis $\approx 0$ | `1.5740` | `0.0095` | `1.57` | `0.00` | `tercapai` |

Contoh perbandingan empat mesin pada sel berat ($\lambda = 4.0, T = 0.25, \eta=(6,4), p=0.20$):
- **Put $K=75$:** `COS = 3.295899`, `Gil-Pelaez = 3.295899`, `PIDE = 3.295872`, `MC = 3.1727 ± 0.0833` (vs `Merton COS = 3.467734`, `IV Kou = 0.7018`, `IV Merton = 0.7163`).
- **Call $K=100$:** `COS = 10.950538`, `Gil-Pelaez = 10.950538`, `PIDE = 10.950522`, `MC = 10.9029 ± 0.0365` (vs `Merton COS = 11.955079`).
- **Call $K=125$:** `COS = 2.284590`, `Gil-Pelaez = 2.284590`, `PIDE = 2.287095`, `MC = 2.2612 ± 0.0469` (vs `Merton COS = 3.072988`).

## 7. Ringkasan 14 Kriteria (`K01`–`K14`)

| Kriteria & Ringkasan | Status |
| :--- | :--- |
| `K01` — Struktur grid `540` sel (`360/180`), `R=480`: `540 sel (360/180)` | `tercapai` |
| `K02` — Jangkar `A1` & `A2` (karakteristik & paritas put-call): `a1=3.47e-17, a2=3.03e-11` (PIDE `4.82e-04`) | `sebagian` |
| `K03` — Jangkar `A3`, `A4`, `A10` (limit BS, Merton deret, solver IV): `bs=4.14e-11, mer=1.22e-09, iv=6.38e-16` | `tercapai` |
| `K04` — Jangkar `A5` & `A6` (COS vs Gil–Pelaez & PIDE + orde): `tr=1.09e-07, pide=3.34e-03, ord=0.47` | `tercapai` |
| `K05` — Jangkar `A7` & `A8` (MC vs COS `max \|z\|` & Greeks FD): `max\|z\|=2.84 (<3.91), greek=4.96e-06` | `tercapai` |
| `K06` — Jangkar `A9` (varians sama, selisih mean, kumulan ke-4): `var_err=0.00, mean_err=0.00, d4_err=1.17e-08` | `tercapai` |
| `K07` — Hipotesis `H1`, `H2`, `H10` (sayap Put75, Call125, Digital125): `t1=-1.37, t2=-13.87, t10=-17.39` | `sebagian` |
| `K08` — Hipotesis `H3` & `H4` (excess kurtosis & CVaR 1% kiri): `t_kurt=12.91, t_cvar=7.67` | `tercapai` |
| `K09` — Hipotesis `H5` & `H6` (skewness negatif & kemiringan IV): `t_skew=26.56, t_iv=22.76, all_neg=true` | `tercapai` |
| `K10` — Hipotesis `H7`, `H8`, `H9` (ekor, intensitas, agregasi tenor): `t7=16.56, t8=7.69, t9=13.35` | `tercapai` |
| `K11` — Plasebo `H11`, `H12` & CRN bit-identik ($\lambda=0$): `an=0.00, \|t\|=1.57, crn0=true` | `tercapai` |
| `K12` — Bagian unik: peta `360` sel & syarat gagal `(a)-(c)`: `360/360 mapped, fail=false` | `tercapai` |
| `K13` — Detektor `hampa` teruji & lantai SE pada sel sayap: `vacDet=true, lowSE_cells=0` | `tercapai` |
| `K14` — Determinisme, paritas `1/2/4/8`, independensi paket, standar Go: `parity=true, indep=true, vet=selftest_only` | `sebagian` |

Ringkasan akhir: `11/14 tercapai`, `3 sebagian` (`K02`, `K07`, `K14`), `0 belum_tercapai`, `0 hampa`, `vacuous_flags = []`.

## 8. Deviasi & Catatan Keterbatasan

1. **Rute Mesin 1 (`gil_pelaez`):** Rute utama Laplace–Stehfest (`N = 14`, 160-bit) mencatat galat `1.843e-07 > 1e-8` pada limit $\lambda = 0$, sehingga rute cadangan Gil–Pelaez diaktifkan dan seluruh label/laporan mencatat `gil_pelaez` secara eksplisit (tidak mengklaim Laplace).
2. **Paritas PIDE (`K02`):** Selisih paritas put-call PIDE maksimum `4.82e-4` sedikit di atas batas `1e-4` pada tenor panjang dengan ekor tebal akibat pemotongan domain $[-2.5, 2.5]$, sehingga `A2` dan `K02` berstatus `sebagian`.
3. **Sinyal Put `K=75` pada `H1`:** Pada sel berat $(\eta_1=6, \eta_2=4, p=0.20, \lambda=4, T=0.25)$, selisih harga Put $K=75$ Kou vs Merton (`-0.172` secara analitik) tertutupi oleh galat baku MC (`SE = 0.1028`, `t = -1.37`) sehingga `H1` berstatus `belum tercapai` dan `K07` berstatus `sebagian` (dilaporkan apa adanya tanpa menyetel parameter).
4. **Pencarian Keunikan:** `git grep -ilE "\b(kou|double exponential)\b" -- docs projects` menghasilkan `0` kecocokan; `day005d` hanya membahas Merton dan `day021e`/`day021j` membahas konstanta jembatan/barrier Broadie–Glasserman–Kou.

### Errata / Catatan Audit Day 21

1. **`F-09` (typo `z_crit_A` di `SPEC.md`):** `SPEC.md:41` menulis `z_crit_A = 3.914` untuk $m_A = 540$, padahal nilai eksak $\Phi^{-1}(1 - 0{,}05/(2 \cdot 540)) = 3{,}909225264$ (dan kode di `internal/eval/eval.go` serta `outputs/day021n/results.json` menggunakan nilai eksak `3.909225`); `SPEC.md` tetap terkunci dan tidak ada keputusan hipotesis yang berubah.
2. **`F-07` (pembagian fungsi karakteristik `A5`):** Jangkar `A5` (COS vs Transformasi Gil–Pelaez) menguji independensi metode inversi Fourier di atas fungsi karakteristik `kou.Params.CharFunc` yang sama; independensi penuh terhadap CF dibuktikan oleh `internal/pide` (`A6`, hanya impor `"math"`) dan `internal/mc` (`A7`, hanya impor `internal/rng`).
3. **`F-02` & `F-12` (`QNT-18`, `QNT-14`):** Jalur `run` kini memverifikasi paritas `1/2/4/8` mode `small`, independensi paket `pide`/`mc`, dan detektor `hampa` (3/3 pemicu) secara nyata; karena `go vet`/`go test -race` dijalankan di luar biner, `K14` jujur berstatus `sebagian` (`11/14 tercapai`, `3 sebagian`), dan bidang `se`/`t_stat`/`cohen_d` dihapus dari hipotesis analitik `H11_Placebo_AnalyticEqual`.

## 9. Daftar Teori & Implementasi Kode (20 Item Unik)

1. **Double-Exponential Jump Compensator (`kou.Params.Zeta`):** Menghitung $\zeta_K = p\eta_1/(\eta_1-1) + (1-p)\eta_2/(\eta_2+1) - 1$ untuk menjaga drift *risk-neutral* di `internal/kou/kou.go`.
2. **Kou Characteristic Exponent (`kou.Params.CharExponent`):** Mengevaluasi $\psi_K(u)$ kompleks pada `complex128` dengan kondisi martingale $\psi_K(-i) = r - q$ di `internal/kou/kou.go`.
3. **Kou Analytical Cumulants (`kou.Params.Cumulants`):** Menghitung $\kappa_1, \kappa_2, \kappa_3, \kappa_4$, skewness, dan excess kurtosis tertutup dari faktorial momen eksponensial di `internal/kou/kou.go`.
4. **Skewness Zero-Crossing (`kou.Params.SkewnessZeroP`):** Menghitung ambang analitik $p^* = \eta_1^3 / (\eta_1^3 + \eta_2^3)$ di `internal/kou/kou.go`.
5. **Hard First-and-Second Moment Matching (`merton.FromKou`):** Memetakan $(\lambda, p, \eta_1, \eta_2)$ ke $(\mu_J, \sigma_J^2)$ Merton secara eksak di `internal/merton/merton.go`.
6. **Merton Poisson-BS Closed Series (`merton.SeriesPrice`):** Menjumlahkan deret tertimbang Poisson atas harga Black–Scholes sebagai jangkar analitik `A4` di `internal/merton/merton.go`.
7. **Fang-Oosterlee COS Expansion (`cos.PriceKou`, `cos.PriceMerton`):** Ekspansi deret kosinus densitas log-return pada rentang kumulan $[a, b]$ di `internal/cos/cos.go`.
8. **COS Analytical Greeks (`cos.GreeksKou`):** Turunan tertutup $\Delta, \Gamma, \mathcal{V}$ langsung dari koefisien Fourier-cosinus di `internal/cos/cos.go`.
9. **Digital Option COS Pricing (`cos.PriceDigitalKou`, `cos.PriceDigitalMerton`):** Penilaian Cash-or-Nothing Digital Call berbasis koefisien COS Heaviside di `internal/cos/cos.go`.
10. **Gil-Pelaez Fourier Inversion (`transform.PriceKouCall`):** Integrasi adaptif dua probabilitas *in-the-money* $\Pi_1, \Pi_2$ dari fungsi karakteristik Kou di `internal/transform/transform.go`.
11. **Laplace-Stehfest Precision Probe (`transform.StehfestBSCheck`):** Pengujian presisi Gaver–Stehfest `N=14` `math/big.Float` 160-bit pada batas $\lambda=0$ di `internal/transform/transform.go`.
12. **1D IMEX Crank-Nicolson PIDE (`pide.PriceKouPIDE`):** Skema beda hingga implisit-eksplisit dengan solver tridiagonal Thomas (`pide.solveThomas`) di `internal/pide/pide.go`.
13. **Rannacher Half-Step Startup (`pide.PriceKouPIDE`):** Empat setengah-langkah Implicit Euler pada dua langkah awal untuk meredam osilasi kink payoff di `internal/pide/pide.go`.
14. **Payoff Cell-Averaging (`pide.PriceKouPIDE`):** Integrasi analitik payoff di sekitar log-strike $x_k$ pada grid diskret di `internal/pide/pide.go`.
15. **Exact Exponential Product Integration (`pide.PriceKouPIDE`):** Rekursi $O(N_x)$ untuk integral lompatan dengan bobot produk eksponensial eksak di `internal/pide/pide.go`.
16. **Exact Compound-Poisson Path Simulation (`mc.SimulateCell`):** Simulasi eksak tanpa diskretisasi waktu memakai `rng.Xoshiro256PP.NextPoisson` (Knuth + PTRS) di `internal/mc/mc.go`.
17. **Common Random Numbers & Control Variate (`mc.SimulateCell`):** Pasangan antitetik dan CRN terpadu untuk Kou vs Merton dengan control variate $e^{-rT}S_T$ di `internal/mc/mc.go`.
18. **Hybrid Newton-Brent Implied Volatility (`iv.ImpliedVol`):** Inversi volatilitas tersirat Black–Scholes bebas osilasi di `internal/iv/iv.go`.
19. **Non-FMA Deterministic Guard (`rng.MulNoFMA`, `rng.MulAddNoFMA`):** Pembungkus `//go:noinline` untuk menjaga konsistensi aritmetika lintas arsitektur di `internal/rng/rng.go`.
20. **Bonferroni Family-Wise Hypothesis Evaluator (`eval.Evaluate`, `metrics.EvaluateCriterion`):** Uji dua sisi dengan $m=12$, $z_{\text{crit}}=2.8653$, lantai SE `1e-12`, dan detektor `hampa` di `internal/eval/eval.go` dan `internal/metrics/metrics.go`.

## 10. Verifikasi & Reproduksibilitas

- `go vet ./...` — lulus tanpa peringatan.
- `go test -v ./...` & `go test -race ./...` — `1` berkas tes (`selftest_test.go`), seluruh asersi dan detektor `hampa` lulus (`0` race).
- `go run ./cmd/cynefin --check-parity` — paritas bit-identik `0x5edfdb004de6a22f` pada `1/2/4/8` worker (mode `small`).
- Pengujian salinan terisolasi di `/tmp/cynefin_test` (`go test ./...`) — lulus.
- Dua eksekusi penuh independen (`workers=8` dan `workers=4`) menghasilkan `grid_checksum_fnv1a = 0x1f218cbcf9cf7fae` yang identik.

## 11. Referensi

1. Kou, S. G. (2002). *A Jump-Diffusion Model for Option Pricing*. Management Science, 48(8), 1086–1101.
2. Kou, S. G., & Wang, H. (2004). *Option Pricing Under a Double Exponential Jump Diffusion Model*. Management Science, 50(9), 1178–1192.
3. Merton, R. C. (1976). *Option Pricing When Underlying Stock Returns Are Discontinuous*. Journal of Financial Economics, 3(1–2), 125–144.
4. Fang, F., & Oosterlee, C. W. (2008). *A Novel Pricing Method for European Options Based on Fourier-Cosine Series Expansions*. SIAM Journal on Scientific Computing, 31(2), 826–848.
5. Cont, R., & Voltchkova, E. (2005). *A Finite Difference Method for Option Pricing in Jump-Diffusion and Exponential Lévy Models*. SIAM Journal on Numerical Analysis, 43(4), 1596–1626.
