# `day024b` — Jeong: Pengendalian False Discovery Rate dengan Benjamini–Hochberg, Ketergantungan, dan Daya terhadap Holm dan Bonferroni (`Q24`)

## 1. Ringkasan Eksekutif

- **FAKTA:** Proyek `day024b` (**Jeong**, konsep **Q24**) mengimplementasikan simulasi pengendalian *false discovery rate* (FDR) dengan Go `1.22+` (`go1.27.4`, `arm64`, standard library murni, `0` baris `require` eksternal) atas `288` sel (`m ∈ {20, 100, 500}`, `π0 ∈ {0,5, 0,8, 0,95, 1}`, `μ ∈ {1,5, 2,5, 3,5}`, `dep ∈ {indep, pos, pos8, neg}`, `q ∈ {0,05, 0,10}`) × `1.000` replikasi = **`288.000` replikasi uji ganda** (`seed = 2026121324`, `data_source: "synthetic"`).
- **HASIL:** Seluruh **`14/14` kriteria (`K01`–`K14`) `tercapai`**, **`10/10` jangkar (`A1`–`A10`) `tercapai`**, dan **`10/10` hipotesis (`H1`–`H10`) `tercapai`** (`vacuous_flags = []`). Dua full run identik bit-demi-bit menghasilkan `grid_checksum_fnv1a = 7d71f3774d9c8d11` dalam `3,566 dtk` (`2` worker, puncak RSS `12,55 MB`).
- **Jawaban Pertanyaan Tunggal:** Di bawah independensi, prosedur Benjamini–Hochberg (`BH`) mengendalikan FDR tepat pada $\pi_0 q$ dalam galat Monte Carlo (`H3`: `100%`, `H4`: `100%`, selisih `fdr_bh − target ∈ [-0,0043, +0,0048]` pada $q=0{,}10$). Di bawah ketergantungan positif faktor bersama (`pos`, `pos8`) FDR BH bersifat konservatif (`H5`: `100%`, selisih hingga `-0,0611`), dan pada pasangan negatif `−0,9` tetap terkendali (`H6`: `100%`). Himpunan tolakan BH selalu memuat tolakan Bonferroni dan Holm (`H1`: `0` pelanggaran) serta memuat BY (`H2`: `0` pelanggaran), sehingga daya BH selalu $\ge$ Holm dan Bonferroni (`H7`: `0` pelanggaran; rata-rata daya pada $q=0{,}10$: BH `0,556` vs BY `0,377`, Holm `0,351`, Bonferroni `0,342` untuk `indep`).

## 2. Pertanyaan Tunggal dan Desain Konsep

- **ASUMSI:** Statistik uji $z_i$ berdistribusi $N(0, 1)$ untuk $m_0 = \mathrm{round}(m\pi_0)$ hipotesis nol dan $N(\mu, 1)$ untuk $m - m_0$ hipotesis alternatif, dengan nilai-p satu-sisi $p_i = 1 - \Phi(z_i)$.
- **FAKTA:** Pencarian keunikan (`git grep -ilE "benjamini|hochberg|false discovery" -- docs projects`) memastikan belum ada proyek pengendalian FDR Benjamini–Hochberg/Benjamini–Yekutieli/Holm di repositori ini. Nama **Jeong** dipasangkan dengan pegangan `fdr`.

## 3. Spesifikasi Terkunci dan Arsitektur Modul

- **`spec_sha256`:** `83bc30f66ac1da85aa4566868aece69c7edaf3105281f405e9a3e95eb752d928`
- **Struktur `projects/go/day024b_jeong_fdr/`:**
  - `internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP`, `NormFloat64` (Marsaglia polar), `MulNoFMA` (`//go:noinline`), `InvNormCDF`, `FormatFloat`.
  - `internal/normal/normal.go`: `CDF` (`math.Erfc`), `OneSidedP`, `CDFSeriesCF` (deret Taylor + pecahan lanjutan Lentz).
  - `internal/depend/depend.go`: `GeneratePValues` (`indep`, `pos` $\rho=0{,}5$, `pos8` $\rho=0{,}8$, `neg` $\rho=-0{,}9$).
  - `internal/procedures/procedures.go`: `SortPIdx` (stabil, bebas alokasi), `HarmonicNumber`, `BHCount`, `BHCountDirect`, `BHAdjusted`, `BHAdjustedDirect`, `HolmCount`, `BonferroniCount`, `StoreyPi0`.
  - `internal/metrics/metrics.go`: `EvalTopK` (`R`, `V`, `FDP`, `Power`).
  - `internal/grid/grid.go`: `BuildSpecs` (`288` sel), `Run`, `Checksum` (FNV-1a 64-bit).
  - `internal/eval/eval.go`: `EvaluateCriterion`, `CheckVacuousDetector`, `RunAnchors`, `RunHypotheses`, `BuildCriteria`, `CountLogicLines`.
  - `internal/ioout/ioout.go`: `WriteCellsGZ`, `WriteReplSampleGZ` (`mtime=0`), `WriteResultsJSON`.
  - `cmd/jeong/main.go` dan `selftest_test.go` (`TestJeongSelftest`).

## 4. Jangkar Verifikasi (`A1`–`A10`)

| ID | Metode (`method`) | `abs_error` | `tolerance` | Status |
|---|---|---:|---:|---|
| `A1` | `independent_method` | `0` | `0` | `tercapai` |
| `A2` | `independent_method` | `0` | `1e-14` | `tercapai` |
| `A3` | `independent_method` | `0` | `0` | `tercapai` |
| `A4` | `exact` | `0` | `0` | `tercapai` |
| `A5` | `independent_method` | `2,220e-16` | `1e-10` | `tercapai` |
| `A6` | `independent_method` | `0,1202` | `3,0902` | `tercapai` |
| `A7` | `exact` | `1,5708` | `3,0902` | `tercapai` |
| `A8` | `exact` | `0` | `0` | `tercapai` |
| `A9` | `exact` | `0,7360` | `3,0902` | `tercapai` |
| `A10` | `exact` | `0` | `0` | `tercapai` |

## 5. Hasil Hipotesis (`H1`–`H10`)

| ID | Klaim | Terukur | Ambang | Status |
|---|---|---:|---:|---|
| `H1` | BH memuat Bonferroni & Holm (`viol_bh_superset`) | `0` pelanggaran | `0` | `tercapai` |
| `H2` | BY dimuat BH (`viol_by_subset`) | `0` pelanggaran | `0` | `tercapai` |
| `H3` | `indep`: `fdr_bh <= q + 3*fdr_se` (`72` sel) | `1,0000` (`72/72`) | `>= 0,95` | `tercapai` |
| `H4` | `indep`: `\|fdr_bh - target\| <= 3*fdr_se` (`72` sel) | `1,0000` (`72/72`) | `>= 0,90` | `tercapai` |
| `H5` | `pos`/`pos8`: `fdr_bh <= target + 3*fdr_se` (`144` sel) | `1,0000` (`144/144`) | `>= 0,95` | `tercapai` |
| `H6` | `neg`: `fdr_bh <= q + 3*fdr_se` (`72` sel) | `1,0000` (`72/72`) | `>= 0,90` | `tercapai` |
| `H7` | `power_bh >= max(power_bonf, power_holm)` (`216` sel) | `0` pelanggaran | `0` | `tercapai` |
| `H8` | `power_bh` tak turun dalam `μ` (`72` kombinasi) | `1,0000` (`72/72`) | `>= 0,95` | `tercapai` |
| `H9` | `PLB_ALLNULL`: `FDR==FWER` (`π0=1`) & `FWER <= q+3se` | `1,0000` | `1` | `tercapai` |
| `H10` | `BY` lebih konservatif (`power_by <= power_bh`, `fdr_by <= fdr_bh`) | `0` pelanggaran | `0` | `tercapai` |

## 6. Peta FDR/FWER/Daya, Selisih Target, dan Bias Storey

- **HASIL (`cells.csv.gz`, $q=0{,}10, \pi_0 < 1$):**
  - `indep`: `fdr_bh − target ∈ [-0,0043, +0,0048]`; rata-rata daya BH `0,556` > BY `0,377` > Holm `0,351` > Bonferroni `0,342`; bias Storey `pi0_storey_mean − π0 ∈ [-0,0158, +0,1634]`.
  - `pos` ($\rho=0{,}5$): `fdr_bh − target ∈ [-0,0458, +0,0053]`; daya BH `0,550` > BY `0,380` > Holm `0,354` > Bonferroni `0,344`; bias Storey `[-0,2213, +0,1134]`.
  - `pos8` ($\rho=0{,}8$): `fdr_bh − target ∈ [-0,0611, -0,0037]`; daya BH `0,545` > BY `0,382` > Holm `0,352` > Bonferroni `0,342`; bias Storey `[-0,3168, +0,0773]`.
  - `neg` ($\rho=-0{,}9$): `fdr_bh − target ∈ [-0,0084, +0,0125]`; daya BH `0,554` > BY `0,377` > Holm `0,352` > Bonferroni `0,343`; bias Storey `[+0,0041, +0,1684]` (selalu konservatif).

## 7. Matriks 14 Kriteria (`K01`–`K14`)

| ID | Status | Terukur (`measured`) | Ambang (`threshold`) |
|---|---|---|---|
| `K01` | `tercapai` | `cells=288,reps=288000,non_finite=0` | `cells=288,non_finite=0` |
| `K02` | `tercapai` | `A1=0.000e+00,A2=0.000e+00` | `A1<=0e+00,A2<=1e-14` |
| `K03` | `tercapai` | `A3=0.000e+00,A4=0.000e+00` | `A3<=0e+00,A4<=0e+00` |
| `K04` | `tercapai` | `A5=2.220e-16` | `A5<=1e-10` |
| `K05` | `tercapai` | `A6=1.202e-01,A7=1.571e+00` | `A6<=3e+00,A7<=3e+00` |
| `K06` | `tercapai` | `A8=0.000e+00,A9=7.360e-01,A10=0.000e+00` | `A8<=0,A9<=3.09,A10<=0` |
| `K07` | `tercapai` | `H1=0,H2=0,H10=0` | `H1=0,H2=0,H10=0` |
| `K08` | `tercapai` | `H3=1,H4=1` | `H3:0.95,H4:0.9` |
| `K09` | `tercapai` | `H5=1,H6=1` | `H5:0.95,H6:0.9` |
| `K10` | `tercapai` | `H7=0,H8=1` | `H7:0,H8:0.95` |
| `K11` | `tercapai` | `H9=1` | `H9=1` |
| `K12` | `tercapai` | `main_claim_failed=false,min_fdr_se=3.0799e-04` | `main_claim_failed=false` |
| `K13` | `tercapai` | `vacuous_detector=true,min_fdr_se=3.0799e-04` | `detector=true,se_floor>=1e-12` |
| `K14` | `tercapai` | `parity_1v4=true,spec_sha256=83bc30f66ac1` | `parity=true,spec_sha256_locked` |

## 8. Verifikasi Determinisme, Paritas, dan Volume

- **Determinisme:** Dua full run identik bit-demi-bit (`cells.csv.gz`, `repl_sample.csv.gz`, `results.json` identik kecuali `runtime`) dengan `grid_checksum_fnv1a = 7d71f3774d9c8d11`.
- **Paritas Worker:** `--check-parity` menghasilkan `b07ec2c9762cbe0d` identik untuk `workers ∈ {1, 2, 4, 8}`.
- **Volume Kode:** `logic_lines_total = 1.520` (`catalog = 34`, `non_catalog = 1.486`), `theory_items_total = theory_items_unique = 22`, berkas terlacak proyek `15` (`<= 60`), `1` fungsi tes (`TestJeongSelftest`).

## 9. Landasan Teori Pengendalian False Discovery Rate (`Q24`)

1. **Distribusi Nilai-p Nol Seragam (`normal.OneSidedP`):** Untuk $z_i \sim N(0, 1)$, transformasi $p_i = 1 - \Phi(z_i)$ berdistribusi seragam di $(0, 1)$ sehingga $\mathbb{E}[p_i] = 1/2$ dan $\mathrm{Var}(p_i) = 1/12$.
2. **Evaluasi Ekor Normal via `erfc` (`normal.CDF`):** Menggunakan $\Phi(z) = \frac{1}{2}\mathrm{erfc}(-z/\sqrt{2})$ menjaga ketelitian relatif di ekor ekstrem $z \in [-8, 8]$.
3. **Verifikasi Pecahan Lanjutan Lentz (`normal.CDFSeriesCF`):** Deret Taylor untuk $|z| \le 2{,}5$ dan pecahan lanjutan untuk $|z| > 2{,}5$ memverifikasi `math.Erfc` secara independen hingga $2{,}22\times 10^{-16}$.
4. **Ketergantungan Faktor Bersama Positif (`depend.GeneratePValues`):** Model $z_i = \sqrt{\rho}\,g + \sqrt{1-\rho}\,e_i$ ($\rho \in \{0{,}5, 0{,}8\}$) memenuhi syarat PRDS (*positive regression dependence on a subset*).
5. **Ketergantungan Pasangan Negatif (`depend.GeneratePValues`):** Korelasi pasangan $\rho = -0{,}9$ menghasilkan anti-korelasi lokal tanpa mematahkan kendali FDR BH dalam simulasi ini.
6. **Pengurutan Stabil Nilai-p (`procedures.SortPIdx`):** Pengurutan $(p_i, i)$ menaik menjamin statistik terurut $p_{(1)} \le \dots \le p_{(m)}$ deterministik saat ada seri.
7. **Definisi *False Discovery Proportion* (`metrics.EvalTopK`):** $\mathrm{FDP} = V / \max(R, 1)$ dengan $V$ banyak nol tertolak dan $R$ total tolakan; $\mathrm{FDR} = \mathbb{E}[\mathrm{FDP}]$.
8. **Prosedur Step-Up Benjamini–Hochberg (`procedures.BHCount`):** Memilih $k^* = \max\{k : p_{(k)} \le k q / m\}$ dan menolak $k^*$ nilai-p terkecil.
9. **Identitas FDR Eksak BH Independen (`eval.RunHypotheses`):** Di bawah independensi, prosedur BH memenuhi $\mathrm{FDR} = (m_0/m) q = \pi_0 q$ secara eksak.
10. **Konservatisme BH pada Ketergantungan PRDS (`grid.evalCell`):** Di bawah korelasi faktor positif ($\rho = 0{,}5, 0{,}8$), FDR empiris BH tetap di bawah $\pi_0 q$.
11. **Nilai-p Terkoreksi BH (`procedures.BHAdjusted`):** Nilai $\mathrm{adj}_{(i)} = \min_{j \ge i} \min(1, m p_{(j)} / j)$ memenuhi ekuivalensi $\{\mathrm{adj}_{(i)} \le q\} \equiv \{i \le k^*\}$.
12. **Kasus Tertutup $m=2$ Semua-Nol (`eval.RunAnchors`):** Untuk $m=2$ i.i.d. nol, $\mathbb{P}(R \ge 1) = 1 - \mathbb{P}(p_{(1)} > q/2 \text{ dan } p_{(2)} > q) = q$.
13. **Faktor Koreksi Harmonik Benjamini–Yekutieli (`procedures.HarmonicNumber`):** Membagi level $q$ dengan $c_m = \sum_{i=1}^m 1/i$ menjamin kendali FDR di bawah struktur ketergantungan sembarang.
14. **Prosedur Step-Down Holm (`procedures.HolmCount`):** Menguji $p_{(i)} \le q / (m - i + 1)$ secara berurutan dari terkecil mengendalikan *family-wise error rate* (FWER).
15. **Koreksi Bonferroni (`procedures.BonferroniCount`):** Ambang seragam $p_i \le q/m$ menjamin $\mathrm{FWER} \le \pi_0 q \le q$ lewat pertidaksamaan Boole.
16. **Hierarki Himpunan Tolakan (`grid.evalCell`):** Karena $q/m \le q/(m-i+1) \le i q / m$ (pada titik henti Holm) dan $q/(m c_m) \le q$, tolakan Bonferroni $\subseteq$ Holm $\subseteq$ BH dan BY $\subseteq$ BH.
17. **Keunggulan Daya BH atas Pengendali FWER (`eval.RunHypotheses`):** Keterkaitan himpunan tolakan menjamin daya BH selalu lebih besar atau sama dengan Holm dan Bonferroni pada $\pi_0 < 1$.
18. **Monotonitas Daya terhadap Kekuatan Sinyal (`eval.RunHypotheses`):** Kenaikan efek alternatif $\mu \in \{1{,}5, 2{,}5, 3{,}5\}$ menaikkan peluang penolakan alternatif BH secara monoton.
19. **Ekuivalensi Plasebo Semua-Nol (`eval.RunHypotheses`):** Saat $\pi_0 = 1$, setiap penolakan adalah palsu ($V = R$), sehingga $\mathrm{FDP} = \mathbf{1}[R \ge 1]$ dan $\mathrm{FDR} \equiv \mathrm{FWER}$.
20. **Penaksir Proporsi Nol Storey (`procedures.StoreyPi0`):** Penaksir $\hat{\pi}_0 = \min(1, (\#\{p_i > 0{,}5\} + 1)/(0{,}5\,m))$ bersifat konservatif pada independen/negatif tetapi dapat bias ke bawah pada korelasi faktor positif kuat.
21. **Pembangkit Normal Polar Marsaglia (`rng.Xoshiro256PP.NormFloat64`):** Menghasilkan pasangan normal baku eksak tanpa fungsi trigonometri dari PRNG `xoshiro256++`.
22. **Deteksi Kriteria Hampa dan Penjaga Finisitas (`eval.EvaluateCriterion`):** Lantai galat baku `1e-12` dan penjaga `R >= V`, `FDP ∈ [0, 1]` menjaga integritas seluruh kriteria.

## 10. Batas Model dan Deviasi

- **BATAS MODEL:** Simulasi memakai statistik normal satu-sisi dengan varians diketahui `1`; penaksir $\hat{\pi}_0$ Storey tidak dimasukkan sebagai adaptasi ambang BH (hanya diamati biasnya di bawah faktor bersama $\rho=0{,}5$ dan $\rho=0{,}8$).
- **Deviasi:** Tidak ada penyimpangan dari `SPEC.md` maupun standar `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`.

## 11. Daftar Berkas dan Jejak Audit

- Proyek: `projects/go/day024b_jeong_fdr/{go.mod,.gitignore,meta.json,SPEC.md,README.md,selftest_test.go,cmd/jeong/main.go,internal/{rng,normal,depend,procedures,metrics,grid,eval,ioout}/*.go}`.
- Keluaran: `outputs/day024b/{results.json,cells.csv.gz,repl_sample.csv.gz}`.
