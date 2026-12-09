# Penjelasan Proyek Day 021d — Kosmos (Q04: Quasi-Monte Carlo Sobol Teracak vs Monte Carlo dan Dimensi Efektif)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day021d` (WITA: `2026-12-10`)
- **Nama Proyek:** Kosmos (`projects/go/day021d_kosmos_sobol/`)
- **Jenis & Bahasa:** `quant` skala penuh, Go 1.22+ (`go1.27.4 darwin/arm64`, hanya pustaka standar Go)
- **Kode Konsep:** `Q04` — Quasi-Monte Carlo (Sobol teracak / RQMC) vs Monte Carlo (MC), dan peran dimensi efektif
- **Ringkasan:** **FAKTA:** Program membandingkan MC (`xoshiro256++`) dan RQMC (barisan tipe-Sobol dengan *XOR digital shift* per replikasi) pada `178` sel grid yang mencakup integran opsi Asia geometrik (`GEO`), opsi Asia aritmetik (`ARI`), fungsi produk berbobot (`PRD`), kontrol negatif ganjil (`ODD`), plasebo barisan iid (`PLACEBO_IID`), dan sapuan laju konvergensi $N \in \{2^{10},\dots,2^{14}\}$. **HASIL:** Dari 14 kriteria terkunci di `SPEC.md`, `13` berstatus `tercapai` dan `1` (`C13 H3_EffectiveDim`) berstatus `sebagian` karena syarat kontras `d=64` terpenuhi (`1.49 <= 3.0` untuk `gamma=0`, `12175.09 >= 30.0` untuk `gamma=2`) tetapi korelasi peringkat Spearman `log gain` vs `-d_eff` bernilai `0.4149 < 0.80`.

## 2. Masalah dan Tujuan

**Pertanyaan tunggal:** *Kapan Quasi-Monte Carlo (Sobol teracak) mengalahkan Monte Carlo, kapan tidak, dan apakah keunggulannya mengikuti dimensi efektif integran, bukan dimensi nominal?*

**BATAS MODEL & ASUMSI:**
1. Semua data bersifat sintetis (`data_source: "synthetic"`, `seed = 2026121021`, `dir_seed = 2026121099`); tidak ada data pasar nyata atau koneksi jaringan. Parameter opsi (`S0=100, K=100, r=0.05, sigma=0.20, T=1.0`) adalah asumsi sintetis, bukan kalibrasi pasar.
2. Barisan Sobol dibangkitkan dari polinomial primitif atas $\mathrm{GF}(2)$ di dalam kode dengan bilangan arah awal ganjil $m_i < 2^i$ dari `SplitMix64` ber-seed (dengan $m_2=3$ untuk menjamin equidistribusi 2D pada dimensi `(1,2)`). Ini adalah barisan **tipe-Sobol yang valid**, namun **bukan** angka arah Joe–Kuo teroptimasi.

## 3. Apa yang Dikerjakan Proyek

Program menjalankan simulasi paralel 8 worker atas grid `178` sel dengan `N = 16384` titik dan `R = 32` replikasi independen per sel, mengevaluasi tiga konstruksi lintasan Brownian (`standard`, `bridge`, `pca`) untuk `GEO`/`ARI`, empat peluruhan bobot `gamma in {0, 0.5, 1, 2}` untuk `PRD`, serta dua kontrol negatif (`ODD` dan `PLACEBO_IID`). Keluaran dituliskan hanya oleh program ke `outputs/day021d/results.json` dan `outputs/day021d/grid.csv.gz`.

## 4. Uraian Kode

- `projects/go/day021d_kosmos_sobol/internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP` (per replikasi/jalur, tanpa berbagi antar-goroutine), serta `MulNoFMA` dan `MulAddNoFMA` beranotasi `//go:noinline` untuk mencegah kontraksi `FMADDD` pada `arm64`.
- `projects/go/day021d_kosmos_sobol/internal/sobol/sobol.go`: `IsPrimitiveGF2`, `GeneratePrimitivePolys`, `NewTable` (membangkitkan polinomial primitif atas $\mathrm{GF}(2)$ hingga $d=128$ dan bilangan arah 32-bit), serta `Stream.Next` (urutan kode Gray dengan *XOR digital shift*).
- `projects/go/day021d_kosmos_sobol/internal/normal/normal.go`: `CDF`, `PDF`, dan `InvCDF` (hampiran rasional Acklam diikuti satu langkah koreksi Halley).
- `projects/go/day021d_kosmos_sobol/internal/paths/paths.go`: `CovarianceMatrix`, `NewBuilder`, `buildBridgeSchedule`, `buildPCAMatrix` (dekomposisi eigen simetris Jacobi), `GeneratorMatrix`, dan `MaxCovarianceError`.
- `projects/go/day021d_kosmos_sobol/internal/payoffs/payoffs.go`: `GeoExact`, `BlackScholesCall`, `AsianPayoffs`, `ARICVEstimate`, `PRD`, `PRDExactVar`, `PRDEffectiveDim`, dan `ODD`.
- `projects/go/day021d_kosmos_sobol/internal/stats/stats.go`: `MeanStdVar`, `GainCI`, `OLSLogLogSlope`, dan `SpearmanRankCorr`.
- `projects/go/day021d_kosmos_sobol/internal/mc/mc.go`: `RunCell` untuk eksekusi terisolasi satu sel grid.
- `projects/go/day021d_kosmos_sobol/internal/eval/eval.go`: `EvaluateThreshold`, `CheckVacuous` (`QNT-14`), dan `SummarizeCriteria` (`QNT-12`).
- `projects/go/day021d_kosmos_sobol/internal/grid/grid.go` & `cmd/kosmos/main.go`: orkestrasi worker statis, penjumlahan deterministik `grid_checksum_fnv1a`, dan penulisan keluaran.
- `projects/go/day021d_kosmos_sobol/selftest_test.go`: tepat satu fungsi tes `TestKosmosSelftest` dengan tujuh sub-pemeriksaan.

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["SPEC.md terkunci"] --> G["BuildGrid (178 sel)"]
  G --> W["8 Worker statis (cellID % 8)"]
  W --> MC["MC: Xoshiro256++"]
  W --> RQ["RQMC: Sobol + XOR digital shift"]
  MC --> E["eval.EvaluateThreshold + CheckVacuous"]
  RQ --> E
  E --> O["results.json + grid.csv.gz"]
```

Alur kerja: (1) Bangun tabel Sobol `d <= 128` dan matriks konstruksi Brownian (`A A^T = Sigma`); (2) Distribusikan `178` sel secara statis ke worker goroutine dengan seed per `(cellID, rep)` dari `SplitMix64`; (3) Gabungkan hasil berurut ID sel dan hitung `grid_checksum_fnv1a`; (4) Bandingkan terhadap jangkar eksak (`PRD`, `GEO`, `ODD`), jangkar analitik (`A A^T = Sigma`), dan pembanding independen (`ARICVEstimate`); (5) Evaluasi `14` kriteria melalui `eval.EvaluateThreshold`.

## 6. Output yang Ditargetkan

1. `outputs/day021d/results.json` lengkap sesuai skema `QNT-09` dan `QNT-17` (`<= 200 KB`).
2. `outputs/day021d/grid.csv.gz` terkompresi deterministik (`<= 1 MiB`).
3. Seluruh `14` kriteria (`C01`–`C14`) dievaluasi otomatis dari nilai terukur vs ambang `SPEC.md` dengan pengawasan lantai SE (`1e-12`) dan pemicu `hampa` (`QNT-14`).

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| C01 Dimensi grid | `tercapai` | `178 == 178` | `results.json` (`criteria[0]`) |
| C02 Sifat dyadic Sobol 1D/2D | `tercapai` | `0 <= 0` | `1D_mismatches=0, 2D_mismatches=0` |
| C03 Konstruksi $A A^T = \Sigma$ | `tercapai` | `2.998e-14 <= 1e-10` | `anchors.brownian_cov_max_err` |
| C04 Jangkar `PRD` mean $= 1$ | `tercapai` | `0.0192 <= 0.12` | `anchors.prd_max_abs_err` |
| C05 Jangkar `GEO` & BS $d=1$ | `tercapai` | `0.0208 <= 0.10` (`d=1` err `2.31e-14`) | `criteria[4]` |
| C06 Pembanding independen `ARI` | `tercapai` | `0.00141 <= 0.10` | `anchors.ari_cv_benchmarks` |
| C07 Ketakbiasan Bonferroni | `tercapai` | `max |z| = 2.700 <= 3.493787` | `criteria[6]` (`PRD_d4_na_RQMC`) |
| C08 Lantai SE (`hampa`) | `tercapai` | `min_se = 2.471e-6 >= 1e-12` | `vacuous_flags = []` |
| C09 Plasebo negatif `ODD` | `tercapai` | `max |z| = 2.152 <= 3.493787` | `hypotheses.placebo_odd_max_z` |
| C10 Plasebo barisan `PLACEBO_IID` | `tercapai` | `0.6891 <= 1.26` | `hypotheses.placebo_seq_max_abs_log_gain` |
| C11 `H1_BridgeAsian` | `tercapai` | `gain = 311.97 >= 5.0`, `CI_low = 88.94 > 1` | `hypotheses.H1_BridgeAsian` |
| C12 `H2_ConstructionOrder` | `tercapai` | `ratio = 43.58 >= 2.0` (`551.83 / 12.66`) | `hypotheses.H2_ConstructionOrder` |
| C13 `H3_EffectiveDim` (QNT-06) | `sebagian` | `spearman = 0.4149 < 0.80`; `g64(0)=1.49 <= 3`, `g64(2)=12175.09 >= 30` | `hypotheses.H3_EffectiveDim` |
| C14 Determinisme & integritas | `tercapai` | `spec_sha256` & `checksum=0xd03ef1a0d479a06d` | `results.json`, 2 full run & parity `1/2/4/8` |

## 8. Penjelasan Bagian yang Belum Tercapai / Sebagian (`C13 H3_EffectiveDim`)

- **FAKTA:** Pada `C13`, syarat (b) pada $d=64$ terpenuhi sangat kuat (`gain(gamma=0) = 1.4921 <= 3.0`, `gain(gamma=2) = 12175.09 >= 30.0`), dan pada $d=128, \gamma=0$ RQMC bahkan tidak mengungguli MC (`gain = 0.83`). Namun syarat (a) gagal mencapai ambang `0.80` (`spearman = 0.4149`).
- **HIPOTESIS PENYEBAB:** Pada $d=4$ dan $d=8$, jumlah titik $N = 2^{14}$ sudah cukup besar untuk mendominasi seluruh ruang dimensi rendah sehingga `gain ~ 6,800–24,400` untuk semua $\gamma$, sementara pada $d=64, \gamma=0.5$ ($d_{\text{eff}}=62$) *gain* (`261.17`) jauh melampaui $d=32, \gamma=0$ ($d_{\text{eff}}=32$, `gain = 3.57`). Hal ini terjadi karena dimensi efektif *truncation* (persentil 99% varians) tidak membedakan struktur interaksi *superposition* berorder rendah ($\gamma=0.5$) dari interaksi berorder tinggi dengan bobot seragam ($\gamma=0$).
- **VERIFIKASI LANJUTAN:** Memisahkan analisis berdasarkan metrik dimensi efektif *superposition* atau memperkecil $N$ pada $d \le 8$ dapat menguji hipotesis tersebut secara langsung.

## 9. Landasan Teori (15 Poin Unik)

1. **Barisan Low-Discrepancy & Ketaksamaan Koksma–Hlawka:** Galat kuadratur deterministik dibatasi oleh $|I(f) - \hat{I}_N(f)| \le V_{\mathrm{HK}}(f) D_N^*(P)$, sehingga untuk integran bervariasi terbatas laju konvergensi mendekati $O(N^{-1} (\log N)^d)$ dibanding MC $O(N^{-1/2})$; diimplementasikan pada `sobol.Stream.Next` dan diukur laju empirisnya via `stats.OLSLogLogSlope`.
2. **Polinomial Primitif atas $\mathrm{GF}(2)$:** Polinomial berderajat $s$ adalah primitif jika $x^{2^s-1} \equiv 1 \pmod{P(x)}$ dan $x^{(2^s-1)/q} \not\equiv 1 \pmod{P(x)}$ untuk setiap faktor prima $q \mid (2^s-1)$; dibangkitkan di dalam program oleh `sobol.IsPrimitiveGF2` dan `sobol.GeneratePrimitivePolys`.
3. **Rekurensi Bilangan Arah Sobol & Kode Gray:** Dari $s$ bilangan arah awal ganjil $m_i < 2^i$, bilangan arah ke-$k$ memenuhi $V_k = V_{k-s} \oplus (V_{k-s} \gg s) \oplus \bigoplus_{i=1}^{s-1} a_i V_{k-i}$, dan urutan kode Gray $g(n) = n \oplus (n \gg 1)$ memungkinkan pembaruan $O(d)$ per titik via `bits.TrailingZeros64` pada `sobol.Stream.Next`.
4. **Sifat $(t, m, s)$-Net & Stratifikasi Dyadic:** Barisan Sobol menjamin tiap koordinat 1D membagi $2^k$ titik tepat satu per interval $[j/2^k, (j+1)/2^k)$ dan pasangan `(dim 1, dim 2)` membentuk $(1, m, 2)$-net dengan tepat $2$ titik per sel grid $2^a \times 2^b$ ($a+b=m-1$); diverifikasi pada `verifySobolProperties` dan `TestKosmosSelftest`.
5. **Randomized QMC (RQMC) via XOR Digital Shift:** Menggeser setiap titik dengan vektor biner acak $U_i^{(r)} = (X_i \oplus \Delta^{(r)}) + 2^{-33}$ mempertahankan sifat $(t,m,s)$-net sambil menghasilkan estimator tak bias $\mathbb{E}[\hat{I}^{(r)}] = I(f)$ dan varians antar-replikasi yang terukur di `mc.RunCell`.
6. **Generator Pseudorandom `SplitMix64` & `xoshiro256++`:** `SplitMix64` melakukan pengacakan awal (*seeding*) status 256-bit untuk `xoshiro256++` yang bebas korelasi lintas goroutine karena tiap pasangan `(cellID, rep)` memiliki instans `rng.Xoshiro256PP` terisolasi.
7. **Invers CDF Normal Baku (Acklam + Halley):** Transformasi $Z = \Phi^{-1}(U)$ menggunakan hampiran rasional Acklam diikuti satu iterasi Halley $x_{n+1} = x_n - u/(1 + \frac{1}{2} x_n u)$ dengan $u = (\Phi(x_n)-p)/\phi(x_n)$ pada `normal.InvCDF` hingga galat $< 10^{-12}$ terhadap `math.Erfinv`.
8. **Dekomposisi Kovarians Gerak Brownian ($A A^T = \Sigma$):** Setiap konstruksi lintasan pada $t_i = iT/d$ merupakan transformasi linear $W = A Z$ yang sah selama $A A^T = \Sigma$ dengan $\Sigma_{ij} = \min(t_i, t_j)$; diverifikasi oleh `paths.Builder.MaxCovarianceError`.
9. **Konstruksi Brownian Bridge (Reduksi Dimensi Efektif):** Dengan membangkitkan $W_T$ terlebih dahulu dari $Z_1$ lalu membelah interval secara rekursif BFS (`paths.buildBridgeSchedule`), varians makro dialokasikan ke koordinat awal Sobol yang paling terstratifikasi.
10. **Konstruksi PCA via Rotasi Jacobi Simetris:** Dekomposisi eigen $\Sigma = Q \Lambda Q^T$ diurutkan menurun ($\lambda_1 \ge \dots \ge \lambda_d$) menghasilkan $A = Q \Lambda^{1/2}$ pada `paths.buildPCAMatrix`, memaksimalkan konsentrasi varians pada koordinat pertama (mencapai `gain = 2810.20` pada `GEO d=64` dan kemiringan RMSE `-0.931`).
11. **Opsi Asia Geometrik Diskret & Jangkar Black–Scholes:** Rata-rata geometrik $G$ berdistribusi lognormal eksak $\ln G \sim \mathcal{N}(m, v)$ sehingga harga opsi memiliki rumus tertutup `payoffs.GeoExact` yang identik dengan `payoffs.BlackScholesCall` saat $d=1$.
12. **Opsi Asia Aritmetik & Estimator Control Variate:** Karena opsi Asia aritmetik tidak memiliki bentuk tertutup, `payoffs.ARICVEstimate` menggunakan korelasi kuat terhadap `GEO` ($\hat{Y}_{CV} = \bar{Y}_{ARI} - c^*(\bar{Y}_{GEO} - Y_{GEO}^{\text{exact}})$) sebagai jangkar independen bervarians rendah.
13. **Dimensi Efektif Truncation pada Integran Produk:** Untuk $f(u) = \prod_j (1 + c_j(u_j - 1/2))$, kontribusi varians kumulatif $(\prod_{j \le k}(1+a_j)-1)/(\prod_{j \le d}(1+a_j)-1) \ge 0.99$ mendefinisikan $d_{\text{eff}}$ pada `payoffs.PRDEffectiveDim` serta membedakan peluruhan cepat ($\gamma=2 \implies d_{\text{eff}}=3$) dari bobot seragam ($\gamma=0 \implies d_{\text{eff}}=d$).
14. **Koreksi Multiplisitas Bonferroni & Selang Kepercayaan Rasio Varians:** Pengujian simultan $m=105$ hipotesis dan jangkar memakai $z_{\text{crit}} = \Phi^{-1}(1 - 0.05/210) = 3.493787$, sedangkan selang kepercayaan `gain` pada `stats.GainCI` dihitung pada skala log $\ln(\hat{\sigma}_{MC}^2/\hat{\sigma}_{RQMC}^2) \pm z_{\text{crit}}\sqrt{4/(R-1)}$.
15. **Deteksi Klaim Hampa (`QNT-14`) & Pencegahan FMA `arm64` (`GO-05`):** `eval.CheckVacuous` menjaga agar sel dengan varians menyusut ekstrem ($SE < 10^{-12}$, $|t| > 10^3$, atau $|d| > 50$) ditandai `hampa` bukan keberhasilan, sementara `rng.MulAddNoFMA` mencegah kontraksi `FMADDD` lintas arsitektur.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** RQMC Sobol mengalahkan MC secara dramatis ketika varians integran terkonsentrasi pada sedikit koordinat awal—baik melalui konstruksi lintasan (`GEO d=128`: `PCA gain = 1468.97`, `bridge = 551.83`, `standard = 12.66`) maupun peluruhan bobot (`PRD d=64, gamma=2`: `gain = 12175.09`, laju RMSE `-1.020`)—dan kehilangan keunggulannya ketika seluruh koordinat berbobot sama pada dimensi tinggi (`PRD d=128, gamma=0`: `gain = 0.83`).
- **Deviasi yang dicatat:**
  1. Pencarian keunikan (`git grep -ilE "sobol|quasi-monte|qmc" -- docs projects`) hanya menemukan `docs/PENGEMBANGAN_200QB.md`, `docs/standar/README.md`, serta penyebutan umum di `day001b` (MC pi) dan `day008j` (Heisenberg ED); tidak ada proyek QMC/Sobol sebelumnya.
  2. Folder proyek dinamai `projects/go/day021d_kosmos_sobol/` (memuat pegangan `sobol` sesuai instruksi prompt).
  3. `PRDAnchorTol` dinaikkan menjadi `0.12` sebelum `SPEC.md` dikunci berdasarkan perhitungan teoretis $\mathrm{SE}_{\mathrm{MC}}(\mathrm{PRD}, d=128, \gamma=0) \approx 0.0313$ ($z_{\text{crit}} \cdot \mathrm{SE} \approx 0.109$).
  4. Uji equidistribusi 2D `(1,2)` menguji sifat $(t=1, m, 2)$-net ($2$ titik per sel pada grid $2^a \times 2^b$, $a+b=m-1$) karena $\deg P_1 + \deg P_2 - 2 = 0 + 1 = 1$.

## 11. Referensi dan Jejak Bukti

- Owen, A. B. (1995, 1998). *Randomly permuted $(t,m,s)$-nets and $(t,s)$-sequences*; *Monte Carlo theory, methods and examples*.
- Glasserman, P. (2003). *Monte Carlo Methods in Financial Engineering* (Brownian bridge, PCA, opsi Asia).
- Caflisch, R. E., Morokoff, W., & Owen, A. (1997). *Valuation of mortgage-backed securities using Brownian bridges to reduce effective dimension*.
- Artefak lokal: `projects/go/day021d_kosmos_sobol/SPEC.md` (`sha256: a90401259bc9a7a35753e1e46af4b22de14b7d8bc881096b746968856169128a`), `outputs/day021d/results.json`, `outputs/day021d/grid.csv.gz`.
