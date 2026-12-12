# `day024a` — Kaizen: Kaplan–Meier, Nelson–Aalen, Kalibrasi Greenwood, dan Dampak Sensor pada MLE Eksponensial dan Weibull (`Q33`)

## 1. Ringkasan Eksekutif

- **FAKTA:** Proyek `day024a` (**Kaizen**, konsep **Q33**) mengimplementasikan eksperimen analisis kesintasan Weibull tersensor acak independen dengan Go `1.22+` (`go1.27.4`, `arm64`, standard library murni, `0` baris `require` eksternal) atas `180` sel (`n ∈ {20, 50, 100, 200, 400}`, `c ∈ {0, 0,2, 0,5, 0,8}`, `k ∈ {0,7, 1, 1,5}`, `t0 ∈ {0,35, 0,7, 1,4}`) × `400` replikasi = **`72.000` dataset** (`seed = 2026121333`, `data_source: "synthetic"`).
- **HASIL:** Seluruh **`14/14` kriteria (`K01`–`K14`) `tercapai`**, **`10/10` jangkar (`A1`–`A10`) `tercapai`**, dan **`10/10` hipotesis (`H1`–`H10`) `tercapai`** (`vacuous_flags = []`). Dua full run identik bit-demi-bit menghasilkan `grid_checksum_fnv1a = 59ea51f237b41cde` dalam `1,969 dtk` (`2` worker, puncak RSS `11,66 MB`).
- **Jawaban Pertanyaan Tunggal:** Di bawah sensor acak independen, ketaksamaan $\exp(-\mathrm{NA}) \ge \mathrm{KM}$ berlaku tanpa satu pun pelanggaran di seluruh `72.000` dataset (`H1`, `H2`), dan identitas tanpa sensor $\mathrm{KM}(t_0) = 1 - F_n(t_0)$ serta $\mathrm{Var}_{\mathrm{GW}} = S(1-S)/n$ cocok hingga ketelitian mesin (`A3`, `H9`). Galat baku Greenwood terkalibrasi baik pada sensor ringan hingga sedang (`H4`: `98,15%` sel $c \le 0{,}5, n \ge 50$ memiliki `se_ratio ∈ [0,9, 1,1]`; `H5`: `96,30%` sel $c \le 0{,}5, n \ge 100$ memiliki `cover95 ∈ [0,92, 0,98]`), namun runtuh pada sensor berat $c = 0{,}8$ dan sampel kecil $n = 20$ (`H10`: `100%` sel memiliki `cover95 < 0,85`, serendah `0,340`). Bias MLE eksponensial pada $k=1$ menyusut dari `+0,0525`–`+0,0608` (`n=20`) menjadi `+0,0028`–`+0,0050` (`n=400`, $c \le 0{,}5$).

## 2. Pertanyaan Tunggal dan Desain Konsep

- **ASUMSI:** Waktu peristiwa $T \sim \text{Weibull}(k, 1)$ dengan fungsi kesintasan $S(t) = \exp(-t^k)$ dan sensor independen $C = (-\ln U_2 / \rho)^{1/k}$ untuk $\rho = c/(1-c)$ saat $c > 0$.
- **FAKTA:** Pencarian keunikan (`git grep -ilE "kaplan|nelson.aalen|greenwood" -- docs projects`) memastikan belum ada proyek analisis kesintasan Kaplan–Meier/Nelson–Aalen/Greenwood di repositori ini. Nama proyek **Kaizen** (pemantauan berkelanjutan) dipasangkan dengan pegangan `hazard`.

## 3. Spesifikasi Terkunci dan Arsitektur Modul

- **`spec_sha256`:** `35ff07f53e7442ae1264e32bc249f0d5e33d9fb61525cabce3c7ecbe0a1a67fe`
- **Struktur `projects/go/day024a_kaizen_hazard/`:**
  - `internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP`, `MulNoFMA` (`//go:noinline`), `GammaLanczos`, `InvNormCDF`, `FormatFloat`.
  - `internal/weibull/weibull.go`: `Sample`, `Survival`, `Mean`.
  - `internal/censor/censor.go`: `GenerateDataset`, `SortDeterministic` (seri $\delta=1$ sebelum $\delta=0$, bebas alokasi per replikasi).
  - `internal/kaplan/kaplan.go`: `Estimate` (KM + varians Greenwood + penjaga $n_i=1$), `EstimateDirect` ($O(n^2)$), `CurveAt`.
  - `internal/nelsonaalen/nelsonaalen.go`: `Estimate`, `EstimateDirect` ($O(n^2)$).
  - `internal/mle/mle.go`: `ExpMLE`, `ExpMLENewton`, `WeibullMLE`, `WeibullProfileGolden`.
  - `internal/grid/grid.go`: `BuildSpecs` (`180` sel), `Run` (partisi worker statis, urutan kanonik), `Checksum` (FNV-1a 64-bit).
  - `internal/eval/eval.go`: `EvaluateCriterion`, `CheckVacuousDetector`, `RunAnchors`, `RunHypotheses`, `BuildCriteria`, `CountLogicLines`.
  - `internal/ioout/ioout.go`: `WriteCellsGZ`, `WriteCurvesGZ` (`mtime=0`), `WriteResultsJSON`.
  - `cmd/kaizen/main.go` dan `selftest_test.go` (`TestKaizenSelftest`).

## 4. Jangkar Verifikasi (`A1`–`A10`)

| ID | Metode (`method`) | `abs_error` | `tolerance` | Status |
|---|---|---:|---:|---|
| `A1` | `independent_method` | `1,110e-16` | `1e-14` | `tercapai` |
| `A2` | `independent_method` | `4,441e-16` | `1e-14` | `tercapai` |
| `A3` | `exact` | `3,331e-16` | `1e-12` | `tercapai` |
| `A4` | `independent_method` | `2,220e-16` | `1e-10` | `tercapai` |
| `A5` | `independent_method` | `4,601e-08` | `1e-06` | `tercapai` |
| `A6` | `independent_method` | `0,6034` | `3,2905` | `tercapai` |
| `A7` | `independent_method` | `2,2097` | `3,2905` | `tercapai` |
| `A8` | `exact` | `0` | `0` | `tercapai` |
| `A9` | `exact` | `1,3213` | `3,2905` | `tercapai` |
| `A10` | `exact` | `0` | `0` | `tercapai` |

## 5. Hasil Hipotesis (`H1`–`H10`)

| ID | Klaim | Terukur | Ambang | Status |
|---|---|---:|---:|---|
| `H1` | $\exp(-\mathrm{NA}) \ge \mathrm{KM} - 10^{-12}$ | `0` pelanggaran | `0` | `tercapai` |
| `H2` | $\mathrm{KM} \in [0, 1]$ dan monoton turun | `0` pelanggaran | `0` | `tercapai` |
| `H3` | Bias MLE eksponensial $> 0$ ($k=1, n \in \{20,50\}$) | `1,0000` (`24/24`) | `>= 0,90` | `tercapai` |
| `H4` | `se_ratio ∈ [0,9, 1,1]` ($c \le 0{,}5, n \ge 50$) | `0,9815` (`106/108`) | `>= 0,80` | `tercapai` |
| `H5` | `cover95 ∈ [0,92, 0,98]` ($c \le 0{,}5, n \ge 100$) | `0,9630` (`78/81`) | `>= 0,75` | `tercapai` |
| `H6` | `se_mean` tak turun dalam $c$ (`45` triplet) | `1,0000` (`45/45`) | `>= 0,95` | `tercapai` |
| `H7` | `na_km_gap_mean` tak naik dalam $n$ (`36` triplet) | `1,0000` (`36/36`) | `>= 0,95` | `tercapai` |
| `H8` | $\|\hat{k}_{\mathrm{mean}} - 1{,}5\|$ mengecil ($n=400$ vs $20$) | `1,0000` (`12/12`) | `>= 0,90` | `tercapai` |
| `H9` | `PLB_NOCENSOR`: $\mathrm{KM}(t_0) = 1 - F_n(t_0)$ | `0` pelanggaran | `0` | `tercapai` |
| `H10` | Sensor berat: `cover95 < 0,85` ($c=0{,}8, n=20$) | `1,0000` (`9/9`) | `>= 0,75` | `tercapai` |

## 6. Peta Kalibrasi Greenwood dan Bias MLE Eksponensial

- **HASIL (`cells.csv.gz`):**
  - Untuk $c \in \{0, 0{,}2\}$ dan $n \ge 50$: `se_ratio` stabil di `0,917`–`1,064` dan cakupan `cover95` di `0,910`–`0,965`.
  - Untuk $c = 0{,}8$: pada $n = 20$, `se_ratio` turun hingga `0,440` dan `cover95` jatuh ke `0,340`–`0,848`; bahkan pada $n = 400$, ekor $t_0 = 1{,}4$ masih memiliki `se_ratio` serendah `0,556` dan `cover95` serendah `0,580` karena jumlah berisiko efektif $n(t_0)$ habis tersensor.
  - Bias MLE eksponensial ($k = 1$): rata-rata $\hat{\lambda} - 1$ adalah `+0,0525` (`c=0`), `+0,0608` (`c=0,2`), `+0,0586` (`c=0,5`) pada $n=20$; menyusut ke `+0,0158`–`+0,0249` pada $n=50$, dan `< 0,005` pada $n=400$ ($c \le 0{,}5$).

## 7. Matriks 14 Kriteria (`K01`–`K14`)

| ID | Status | Terukur (`measured`) | Ambang (`threshold`) |
|---|---|---|---|
| `K01` | `tercapai` | `cells=180,datasets=72000,non_finite=0` | `cells=180,non_finite=0` |
| `K02` | `tercapai` | `A1=1.110e-16,A2=4.441e-16` | `A1<=1e-14,A2<=1e-14` |
| `K03` | `tercapai` | `A3=3.331e-16,A8=0.000e+00` | `A3<=1e-12,A8<=0e+00` |
| `K04` | `tercapai` | `A4=2.220e-16,A5=4.601e-08` | `A4<=1e-10,A5<=1e-06` |
| `K05` | `tercapai` | `A6=6.034e-01,A7=2.210e+00` | `A6<=3e+00,A7<=3e+00` |
| `K06` | `tercapai` | `A9=1.321e+00,A10=0.000e+00` | `A9<=3e+00,A10<=0e+00` |
| `K07` | `tercapai` | `H1=0,H2=0` | `H1:0,H2:0` |
| `K08` | `tercapai` | `H3=1,H8=1` | `H3:0.9,H8:0.9` |
| `K09` | `tercapai` | `H4=0.9814814814814815,H5=0.9629629629629629` | `H4:0.8,H5:0.75` |
| `K10` | `tercapai` | `H6=1,H7=1` | `H6:0.95,H7:0.95` |
| `K11` | `tercapai` | `H9=0,H10=1` | `H9:0,H10:0.75` |
| `K12` | `tercapai` | `main_claim_failed=false,min_km_sd=0.0201` | `main_claim_failed=false` |
| `K13` | `tercapai` | `vacuous_detector=true,min_km_sd=2.0116e-02` | `detector=true,se_floor>=1e-12` |
| `K14` | `tercapai` | `parity_1v4=true,spec_sha256=35ff07f53e74` | `parity=true,spec_sha256_locked` |

## 8. Verifikasi Determinisme, Paritas, dan Volume

- **Determinisme:** Dua full run identik (`cells.csv.gz` `9.168` byte, `curves.csv.gz` `11.178` byte, `results.json` identik kecuali `runtime`) dengan `grid_checksum_fnv1a = 59ea51f237b41cde`.
- **Paritas Worker:** `--check-parity` menghasilkan `630c8cfb9428e588` identik untuk `workers ∈ {1, 2, 4, 8}`.
- **Volume Kode:** `logic_lines_total = 1.690` (`catalog = 26`, `non_catalog = 1.664`), `theory_items_total = theory_items_unique = 22`, berkas terlacak proyek `16` (`<= 60`), `1` fungsi tes (`TestKaizenSelftest`).

## 9. Landasan Teori Analisis Kesintasan (`Q33`)

1. **Fungsi Kesintasan Weibull (`weibull.Survival`):** Untuk $T \sim \mathrm{Weibull}(k, 1)$, $S(t) = \exp(-t^k)$ menurun secara monoton dari $1$ menuju $0$.
2. **Fungsi Hazard Weibull (`weibull.Sample`):** Laju kegagalan sesaat $h(t) = k t^{k-1}$ menurun untuk $k < 1$, konstan untuk $k = 1$ (eksponensial), dan menaik untuk $k > 1$.
3. **Kalibrasi Sensor Acak Independen (`censor.GenerateDataset`):** Dengan $C \sim \mathrm{Weibull}(k, \rho^{1/k})$ dan $\rho = c/(1-c)$, peluang tersensor tepat $\mathbb{P}(C < T) = c$.
4. **Identifiabilitas Waktu Tersensor (`censor.Obs`):** Hanya $(t_i, \delta_i) = (\min(T_i, C_i), \mathbf{1}[T_i \le C_i])$ yang teramati di bawah sensor kanan non-informatif.
5. **Aturan Seri Deterministik (`censor.SortDeterministic`):** Pada waktu pengamatan yang sama, peristiwa ($\delta=1$) ditempatkan sebelum sensor ($\delta=0$) agar jumlah berisiko $n_i$ terdefinisi konsisten.
6. **Penaksir Produk-Batas Kaplan–Meier (`kaplan.Estimate`):** $\widehat{\mathrm{KM}}(t_0) = \prod_{t_{(i)} \le t_0, \delta_{(i)}=1} (1 - 1/n_i)$ merupakan MLE non-parametrik bagi $S(t_0)$.
7. **Verifikasi $O(n^2)$ Kaplan–Meier (`kaplan.EstimateDirect`):** Pemindaian langsung jumlah berisiko $\#{j: t_j \ge \tau}$ dan peristiwa memverifikasi implementasi $O(n \log n)$ hingga galat mesin.
8. **Kurva Kesintasan Kaplan–Meier (`kaplan.CurveAt`):** Fungsi tangga kanan-kontinu $\widehat{\mathrm{KM}}(t)$ hanya melompat turun pada waktu peristiwa dan konstan pada waktu sensor.
9. **Penaksir Hazard Kumulatif Nelson–Aalen (`nelsonaalen.Estimate`):** $\widehat{\mathrm{NA}}(t_0) = \sum_{t_{(i)} \le t_0, \delta_{(i)}=1} 1/n_i$ menaksir $H(t_0) = -\ln S(t_0)$ secara langsung.
10. **Ketaksamaan Eksponensial $\exp(-\mathrm{NA}) \ge \mathrm{KM}$ (`grid.evalCell`):** Karena $e^{-x} \ge 1 - x$ untuk semua $x \ge 0$, setiap suku produk Kaplan–Meier dibatasi atas oleh eksponensial suku Nelson–Aalen.
11. **Konvergensi Selisih $\mathrm{NA}$–$\mathrm{KM}$ (`eval.RunHypotheses`):** Selisih $\exp(-\widehat{\mathrm{NA}}) - \widehat{\mathrm{KM}}$ berorde $O(1/n)$ sehingga menyusut ketika $n$ membesar.
12. **Formula Varians Greenwood (`kaplan.Estimate`):** $\widehat{\mathrm{Var}}(\widehat{\mathrm{KM}}(t_0)) = \widehat{\mathrm{KM}}(t_0)^2 \sum_{t_{(i)} \le t_0, \delta_{(i)}=1, n_i>1} \frac{1}{n_i(n_i-1)}$ menaksir varians asimtotik penaksir produk-batas.
13. **Penjagaan Suku Akhir $n_i = 1$ (`kaplan.Estimate`):** Ketika hanya tersisa satu subjek berisiko dan mengalami peristiwa, penyebut $n_i(n_i-1)=0$ dihindari dan dicatat di `OmittedNi1`.
14. **Reduksi Tanpa Sensor ke Varians Binomial (`eval.RunAnchors`):** Pada $c = 0$, $\widehat{\mathrm{KM}}(t_0) = 1 - F_n(t_0)$ dan formula Greenwood menyederhana secara eksak menjadi $S(1-S)/n$.
15. **Interval Kepercayaan Linear `95%` (`grid.evalCell`):** Interval Wald $\widehat{\mathrm{KM}} \pm 1{,}96\,\mathrm{SE}$ yang dipotong ke $[0, 1]$ kehilangan cakupan ketika jumlah berisiko efektif di ekor kecil akibat sensor berat.
16. **MLE Eksponensial Tertutup (`mle.ExpMLE`):** Untuk $k=1$ di bawah sensor tak informatif, $\hat{\lambda} = d / \sum_{i=1}^n t_i$ memaksimumkan log-likelihood eksponensial.
17. **Bias Sampel Berhingga MLE Eksponensial (`eval.RunAnchors`):** Tanpa sensor, $\mathbb{E}[\hat{\lambda}] = \frac{n}{n-1}\lambda > \lambda$ menurut ketaksamaan Jensen atas invers jumlah peubah eksponensial.
18. **Persamaan Skor Bentuk Weibull (`mle.WeibullMLE`):** Parameter bentuk $\hat{k}$ memenuhi $1/k + \bar{\ln t}_{\delta=1} - (\sum t_i^k \ln t_i)/(\sum t_i^k) = 0$ dengan turunan kedua negatif ketat.
19. **Profil Log-Likelihood Weibull (`mle.WeibullProfileGolden`):** Mensubstitusikan $\hat{\lambda}^k = d / \sum t_i^k$ mereduksi optimasi 2D menjadi pencarian 1D unimodal pada $k$.
20. **Aproksimasi Lanczos Fungsi Gamma (`rng.GammaLanczos`):** Nilai harapan $\mathbb{E}[T] = \Gamma(1 + 1/k)$ untuk Weibull dihitung mandiri tanpa dependensi eksternal.
21. **Invers CDF Normal Akurasi Tinggi (`rng.InvNormCDF`):** Kuantil Bonferroni $z_{\mathrm{crit},A}$ dihitung dengan aproksimasi rasional dan satu langkah Newton.
22. **Deteksi Kriteria Hampa dan Penjaga NaN (`eval.EvaluateCriterion`):** Lantai galat baku `1e-12` dan pemeriksaan finiteness mencegah laporan statistik semu.

## 10. Batas Model dan Deviasi

- **BATAS MODEL:** Interval linear $\mathrm{KM} \pm 1{,}96\,\mathrm{SE}$ tidak memakai transformasi $\ln(-\ln)$ sehingga pada $c=0{,}8, n=20$ batas bawah/atas terpotong dan Greenwood meremehkan ketidakpastian ekor. Untuk $d < 2$ pada sensor ekstrem, MLE Weibull tidak terdefinisi (`weibull_fail_frac`, bukan `NaN`).
- **Deviasi:** Tidak ada penyimpangan dari `SPEC.md` maupun standar `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`.
- **Errata audit (`day024c`, `O-02`):** Pecahan tereduksi pada tabel Bagian 5 (`53/54` dan `26/27`) diselaraskan ke jumlah sel aktual yang diuji (`106/108` untuk `H4` dengan 2 sel di luar rentang `KZ_059` dan `KZ_062`; `78/81` untuk `H5` dengan 3 sel marginal `KZ_116`, `KZ_123`, `KZ_131`) tanpa mengubah kode, `SPEC.md`, maupun `results.json`.

## 11. Daftar Berkas dan Jejak Audit

- Proyek: `projects/go/day024a_kaizen_hazard/{go.mod,.gitignore,meta.json,SPEC.md,README.md,selftest_test.go,cmd/kaizen/main.go,internal/{rng,weibull,censor,kaplan,nelsonaalen,mle,grid,eval,ioout}/*.go}`.
- Keluaran: `outputs/day024a/{results.json,cells.csv.gz,curves.csv.gz}`.
