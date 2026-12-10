# Penjelasan Proyek Day 021i — Meraki (Q18: Shrinkage Kovarian Linear Ledoit–Wolf 2004, Intensitas Optimal Oracle, dan Risiko Portofolio Dimensi Tinggi)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day021i` (WITA: `2026-12-10`)
- **Nama Proyek:** Meraki (`projects/go/day021i_meraki_shrinkage/`)
- **Jenis & Bahasa:** `quant` skala penuh, Go 1.22+ (`go1.27.4 darwin/arm64`, stdlib murni, `0` `require` eksternal)
- **Kode Konsep:** `Q18` — Shrinkage kovarian linear Ledoit–Wolf (2004) dan intensitas optimal oracle
- **Ringkasan:** **FAKTA:** Program menguji teori oracle Ledoit–Wolf (2004) pada `45` sel grid (`3` struktur populasi `FACTOR`, `TOEPLITZ`, `ISO_PLB` $\times$ `3` dimensi $p \in \{10,25,50\}$ $\times$ `5` rasio konsentrasi $c = p/T \in \{0.1, 0.25, 0.5, 1.0, 2.0\}$, `R = 32` replikasi per sel). **HASIL:** Dari `14` kriteria terkunci, `13` berstatus `tercapai` dan `1` (`K05`) berstatus `belum tercapai` karena pada `FACTOR` ($p=50, c=0.5$) *spike* faktor rank-1 membuat $\delta^*_{\text{pop}} = 0.0469$ kecil sehingga `PRIAL = 68.49% < 80%` (`t = 1.48`), meskipun `TOEPLITZ` mencapai `PRIAL = 97.38%`, akurasi $\hat{\delta}_{\text{LW}}$ sangat tinggi (`bias = 0.0010`), dan varians OOS GMV turun signifikan (`t = 12.64`).

## 2. Masalah dan Tujuan

**Pertanyaan tunggal:** *Seberapa dekat intensitas shrinkage analitik Ledoit–Wolf ($\hat{\delta}_{\text{LW}}$) terhadap intensitas optimal oracle ($\delta^*$) dalam norma Frobenius saat rasio dimensi-sampel $c = p/T$ bergerak dari rendah ($0.1$) hingga tinggi/singular ($2.0$), dan seberapa besar peningkatan akurasi estimasi (PRIAL) serta penurunan varians out-of-sample portofolio minimum-varians (GMV) dibanding kovarian sampel $S$?*

**BATAS MODEL & ASUMSI:**
1. Seluruh data sampel Gaussian $x_t = L z_t \sim \mathcal{N}(0, \Sigma)$ dibangkitkan secara sintetis (`data_source: "synthetic"`, `seed = 2026121071`), bukan data pasar nyata.
2. Menggunakan konvensi mean-nol (Ledoit–Wolf 2004 Bagian 3): $S = \frac{1}{T} X^\top X$, target $F = m I_p$, dan norma Frobenius ternormalisasi $\|A\|_p^2 = \frac{1}{p}\mathrm{tr}(A A^\top)$.
3. PRNG lokal `SplitMix64` → `xoshiro256++` terisolasi per `(taskID, rep)` tanpa berbagi state antar-goroutine (`go test -race` bersih), dengan `MulNoFMA` (`//go:noinline`) pelindung FMA `arm64`.

## 3. Apa yang Dikerjakan Proyek

Program mengimplementasikan Cholesky dan dekomposisi eigen simetris Jacobi dari nol, menghitung jangkar oracle populasi tertutup $\beta_{\text{exact}}^2$ dan memverifikasinya lewat `1.500` realisasi MC independen, memetakan $\hat{\delta}_{\text{LW}}$, $\delta^*_{\text{sample}}$, `PRIAL`, bilangan kondisi $\kappa(\hat{\Sigma}_{\text{LW}})$, dan varians OOS GMV di seluruh `45` sel grid secara paralel, lalu menulis `outputs/day021i/results.json` dan `outputs/day021i/grid.csv.gz`.

## 4. Uraian Kode

- `projects/go/day021i_meraki_shrinkage/internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP` (`NextNormal` polar Marsaglia), `MulNoFMA`, dan `MulAddNoFMA` (`//go:noinline`).
- `projects/go/day021i_meraki_shrinkage/internal/linalg/linalg.go`: `Cholesky`, `CholeskySolve`, `GMVWeights`, `PortfolioVariance`, `JacobiEigen`, `MaxCholeskyError`, dan `MaxJacobiError`.
- `projects/go/day021i_meraki_shrinkage/internal/shrink/shrink.go`: `BuildPopulation` (`FACTOR`, `TOEPLITZ`, `ISO_PLB`), `ExactOracle`, `GenerateGaussianSample`, `SampleCovariance`, `LedoitWolf`, `SampleOracle`, dan `OracleMatrix`.
- `projects/go/day021i_meraki_shrinkage/internal/metrics/metrics.go`: `MeanSDSE`, `PairedT`, dan `TwoSampleT`.
- `projects/go/day021i_meraki_shrinkage/internal/eval/eval.go`: `CheckVacuous` (`QNT-14`), `EvaluateCriterion` (`QNT-11`), dan `SummarizeCriteria` (`QNT-12`).
- `projects/go/day021i_meraki_shrinkage/internal/ioout/ioout.go`: `ComputeGridChecksum` (FNV-1a 64-bit), `FileSHA256`, `CountLogicLines`, `CountTheoryItems`, dan `WriteOutputs`.
- `projects/go/day021i_meraki_shrinkage/internal/grid/grid.go` & `cmd/meraki/main.go`: `RunPipeline`, worker goroutine statis, dan `--check-parity`.
- `projects/go/day021i_meraki_shrinkage/selftest_test.go`: tepat satu `func TestSelftest(t *testing.T)` menguji PRNG, `MulNoFMA`, Cholesky/Jacobi, `ISO_PLB` oracle, detektor `hampa`, dan paritas worker `1` vs `4`.

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["SPEC.md terkunci"] --> G["45 sel (3 Struktur x 3 p x 5 c)"]
  G --> W["4 Worker goroutine statis"]
  W --> MC["R=32 sampel Gaussian x_t = L z_t"]
  MC --> LW["LedoitWolf + Oracle + Jacobi + GMV"]
  LW --> E["eval.EvaluateCriterion + CheckVacuous"]
  E --> O["results.json + grid.csv.gz"]
```

Setiap sel menggunakan seed terisolasi `deriveTaskRepSeed(baseSeed, taskID, rep)` sehingga hasil bit-identik untuk `1, 2, 4, 8` worker.

## 6. Output yang Ditargetkan

1. `outputs/day021i/results.json` lengkap sesuai skema `QNT-09` dan `QNT-17` (`<= 200 KB`).
2. `outputs/day021i/grid.csv.gz` terkompresi `gzip` level 9 (`<= 1 MiB`).
3. Seluruh `14` kriteria (`K01`–`K14`) dievaluasi otomatis oleh `eval.EvaluateCriterion` tanpa status hard-coded.

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| K01 Akurasi Cholesky & Jacobi | `tercapai` | `chol=4.16e-17`, `jac=8.33e-16 <= 1e-11` | `anchors.k01_*` |
| K02 Rumus $\beta_{\text{exact}}^2$ vs MC | `tercapai` | `err=3.49e-5 <= 6.60e-5` (`z=1.587`) | `anchors.k02_*` |
| K03 Oracle eksak `ISO_PLB` | `tercapai` | `0.0 <= 1e-12` | `anchors.k03_iso_oracle_err` |
| K04 Batas bawah GMV sejati | `tercapai` | `2.60e-18 <= 1e-12` | `anchors.k04_gmv_viol` |
| K05 H1: Penurunan Frobenius & PRIAL | `belum tercapai` | `prial_fac=68.49% < 80%`, `min_t=1.48` (`prial_toep=97.38%`) | `hypotheses.H1_*` |
| K06 H2: Konsistensi $\hat{\delta}_{\text{LW}}$ ($p:10\to 50$) | `tercapai` | `bias50=0.0010 <= 0.0336`, `t=5.48 >= 2.5758` | `hypotheses.H2_*` |
| K07 H3: $\hat{\delta}_{\text{LW}}$ naik terhadap $c$ | `tercapai` | `t=20.18 >= 2.5758` (`0.0197 -> 0.2933`) | `hypotheses.H3_c_monotonic_t` |
| K08 H4: GMV OOS & SPD singular | `tercapai` | `t=12.64 >= 2.5758`, `sing_spd=true` | `hypotheses.H4_gmv_oos_t` |
| K09 H5: Plasebo `ISO_PLB` | `tercapai` | `delta_lw=0.9829 >= 0.85`, `t=98.81` | `hypotheses.H5_*` |
| K10 Kestabilan $\lambda_{\min} > 0, \kappa$ | `tercapai` | `1 == 1` | `criteria[9]` |
| K11 Peta PRIAL 3 struktur (45 sel) | `tercapai` | `45 == 45` | `criteria[10]` |
| K12 Detektor `hampa` (`QNT-14`) | `tercapai` | `1 == 1` | `selftest_test.go` |
| K13 Paritas worker & `MulNoFMA` | `tercapai` | `checksum=0xee089103ca3f1903` | `go test -race` & `--check-parity` |
| K14 Kelengkapan skema & standar | `tercapai` | `1 == 1` | `check_project_standard.py` |

## 8. Penjelasan Bagian yang Belum Tercapai (`K05`)

- **FAKTA:** Pada `K05` ($p=50, c=0.5$), `TOEPLITZ` mencapai `PRIAL = 97.38%`, namun `FACTOR` menghasilkan `PRIAL = 68.49% < 80%` dan `t_stat = 1.48 < 2.5758`, sehingga syarat gabungan `K05` berstatus `belum tercapai` (sesuai `UMM-03`, tidak dilonggarkan).
- **HIPOTESIS PENYEBAB:** Pada struktur 1-faktor (`sigma_m = 0.18, p = 50`), nilai eigen terbesar $\lambda_1 \approx 1.62$ mendominasi dispersi terhadap identitas ($\alpha^2 \gg \beta^2$) sehingga intensitas optimal oracle hanya $\delta^*_{\text{pop}} = 0.0469$. Akibatnya ruang penghematan risiko Frobenius total relatif kecil (~4.7%), dan variasi sampel berhingga pada $R = 32$ membuat `PRIAL` Frobenius lebih berisik—berbeda drastis dengan risiko GMV (`K08`, `t = 12.64`) yang bergantung pada nilai eigen kecil $\Sigma^{-1}$.
- **VERIFIKASI LANJUTAN:** Pengujian dengan target 1-faktor (Ledoit–Wolf 2003) atau jumlah replikasi lebih besar ($R \ge 256$) akan memisahkan fluktuasi sampel berhingga dari celah target identitas.

## 9. Landasan Teori (15 Poin Unik)

1. **Norma Frobenius Ternormalisasi:** Hasil kali dalam $\langle A, B \rangle_p = \frac{1}{p}\mathrm{tr}(AB^\top)$ pada `shrink.InnerP` menjaga skala risiko kovarian tetap $O(1)$ saat dimensi $p \to \infty$.
2. **Dekomposisi Ortogonal Ledoit–Wolf (2004):** $\mathbb{E}\|S - \mu I\|_p^2 = \|\Sigma - \mu I\|_p^2 + \mathbb{E}\|S - \Sigma\|_p^2 = \alpha^2 + \beta^2$, mendasari formula intensitas optimal $\delta^*_{\text{pop}} = \beta^2 / (\alpha^2 + \beta^2)$ pada `shrink.ExactOracle`.
3. **Varians Frobenius Eksak Matriks Wishart Gaussian:** Untuk $x_t \sim \mathcal{N}(0, \Sigma)$ i.i.d. dan $S = \frac{1}{T}X^\top X$, berlaku $\beta_{\text{exact}}^2 = \frac{1}{Tp}(\mathrm{tr}(\Sigma^2) + (\mathrm{tr}\,\Sigma)^2)$, diverifikasi secara independen terhadap MC pada `K02`.
4. **Identitas Komputasi Cepat $\bar{b}_n^2$:** Dengan $\sum_{t=1}^T \|x_t x_t^\top - S\|_F^2 = \sum_{t=1}^T \|x_t\|_2^4 - T \|S\|_F^2$, estimator `shrink.LedoitWolf` menghitung $\bar{b}_n^2$ secara eksak dalam $O(Tp + p^2)$.
5. **Pemotongan Intensitas ($b_n^2 = \min(\bar{b}_n^2, d_n^2)$):** Membatasi $\hat{\delta}_{\text{LW}} \in [0, 1]$ mencegah *overshrinkage* negatif pada sampel kecil serta menjamin kombinasi konveks dengan $m I_p$.
6. **Konsistensi Dimensi Tinggi ($p \to \infty, p/T \to c$):** Galat $|\hat{\delta}_{\text{LW}} - \delta^*_{\text{pop}}|$ menyusut dari `0.0647` ($p=10$) ke `0.0058` ($p=50$, `t = 5.48`) sesuai Teorema 3.3 Ledoit–Wolf (2004).
7. **Efisiensi Relatif PRIAL:** $\text{PRIAL} = 100 \times \frac{\mathbb{E}\|S-\Sigma\|_p^2 - \mathbb{E}\|\hat{\Sigma}_{\text{LW}}-\Sigma\|_p^2}{\mathbb{E}\|S-\Sigma\|_p^2 - \mathbb{E}\|\Sigma^*-\Sigma\|_p^2}$ mengukur seberapa dekat estimator analitik terhadap oracle.
8. **Singularitas Kovarian Sampel pada $c = p/T \ge 1$:** Saat $T \le p$, $\mathrm{rank}(S) \le T < p$ sehingga $S$ singular ($\lambda_{\min}(S) = 0$), sedangkan $\hat{\Sigma}_{\text{LW}} = \hat{\delta}_{\text{LW}} m I_p + (1-\hat{\delta}_{\text{LW}}) S$ tetap SPD ($\lambda_{\min} > 0$).
9. **Portofolio Minimum-Varians Global (GMV):** Solusi tertutup $w = \frac{\hat{\Sigma}^{-1}\mathbf{1}}{\mathbf{1}^\top \hat{\Sigma}^{-1}\mathbf{1}}$ (`linalg.GMVWeights`) sangat peka terhadap distorsi nilai eigen terkecil $S$, menjelaskan keunggulan OOS `K08` (`t = 12.64`).
10. **Faktorisasi Cholesky untuk Sampel & Sistem SPD:** `linalg.Cholesky` dan `linalg.CholeskySolve` membangkitkan $x_t = L z_t$ dan menyelesaikan $\hat{\Sigma} x = \mathbf{1}$ dengan galat maksimal $4.16 \times 10^{-17}$.
11. **Dekomposisi Eigen Simetris Jacobi:** `linalg.JacobiEigen` menghitung seluruh spektrum eigen untuk memeriksa $\lambda_{\min}$ dan bilangan kondisi $\kappa(\hat{\Sigma}_{\text{LW}}) = \lambda_{\max}/\lambda_{\min}$ dengan galat $8.33 \times 10^{-16}$.
12. **Kontrol Negatif Plasebo Isotropik (`ISO_PLB`):** Saat $\Sigma = \sigma_0^2 I_p$, $\alpha^2 = 0$ sehingga oracle eksak $\delta^*_{\text{pop}} = 1.0$; `LedoitWolf` memulihkan $\hat{\delta}_{\text{LW}} = 0.9829$ dengan `PRIAL = 99.85%`.
13. **Struktur Faktor Rank-1 vs Peluruhan Toeplitz:** Membandingkan `FACTOR` (target identitas jauh dari $\Sigma$) dengan `TOEPLITZ` ($\rho^{|i-j|}$) memperlihatkan bahwa `PRIAL` Frobenius bergantung pada jarak struktur terhadap target $m I_p$.
14. **PRNG `SplitMix64` → `xoshiro256++` & Pelindung FMA (`GO-05`):** Generator terisolasi per tugas dan `rng.MulAddNoFMA` (`//go:noinline`) mencegah race condition dan kontraksi `FMADDD` pada `arm64`.
15. **Koreksi Bonferroni & Deteksi `hampa` (`QNT-04`, `QNT-14`):** Keluarga $m=5$ hipotesis memakai $z_{\text{crit}} = 2.575829$, sementara `eval.CheckVacuous` mencegah klaim degeneratif lolos sebagai keberhasilan.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** Intensitas analitik Ledoit–Wolf $\hat{\delta}_{\text{LW}}$ melacak intensitas optimal oracle $\delta^*_{\text{pop}}$ dengan sangat presisi pada dimensi tinggi (`bias = 0.0010` di `FACTOR p=50, c=0.5`, `PRIAL = 97.38%` di `TOEPLITZ`, `99.85%` di `ISO_PLB`), memangkas varians OOS GMV secara signifikan (`t = 12.64`), dan mempertahankan sifat SPD di rezim singular $c \in \{1.0, 2.0\}$. Pada `FACTOR` rank-1, `PRIAL` Frobenius turun ke `68.49%` (`K05` `belum tercapai`) karena dominasi eigen terbesar terhadap target identitas.
- **Deviasi yang dicatat:**
  1. Pencarian keunikan (`git grep -ilE "ledoit|shrinkage" -- docs projects`) menunjukkan `day005j` hanya memakai Ledoit–Wolf sebagai modul bantu portofolio dan `day005c` membahas shrinkage mean skalar; Meraki menguji langsung teori oracle Ledoit–Wolf (2004), PRIAL, dan ketahanan SPD pada $c \ge 1$.
  2. Penamaan dokumen penjelasan mengikuti `UMM-05` & `check_docs.py` (`day021i_quant_meraki-shrinkage.md`), alih-alih `day021i_meraki_shrinkage.md` pada teks prompt.
  3. Ringkasan buku arsip diperbarui di `site/content/summaries.json` + `scripts/build_book_data.py --check`, dan pemeriksaan standar dijalankan dengan `--kind quant --lang go projects/go/day021i_meraki_shrinkage`.
  4. Untuk sel singular ($c \ge 1.0$), `cond_s_mean` dan `gmv_oos_s_mean` dicatat sebagai `-1` (penanda matriks $S$ singular) agar JSON/CSV bebas `Infinity`/`NaN`.

## 11. Referensi dan Jejak Bukti

- Ledoit, O., & Wolf, M. (2004). *A well-conditioned estimator for large-dimensional covariance matrices*. Journal of Multivariate Analysis, 88(2), 365–411.
- Ledoit, O., & Wolf, M. (2003). *Improved estimation of the covariance matrix of stock returns with an application to portfolio selection*. Journal of Empirical Finance, 10(5), 603–621.
- Artefak lokal: `projects/go/day021i_meraki_shrinkage/SPEC.md` (`sha256: 320f6dc53ad507696a272311dda088040b82c19463ab15e44843cf107fd5e8fb`), `outputs/day021i/results.json`, `outputs/day021i/grid.csv.gz`.
