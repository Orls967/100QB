# Forum (`day022k`, Q30): Pembuat Pasar LMSR, Kerugian Terburuk `b ln n`, dan Identitas Kerugian Harapan terhadap Divergensi KL

## 1. Identitas Proyek dan Ringkasan Eksekutif

- **Kode sesi & proyek:** `day022k` — **Forum** (`projects/go/day022k_forum_lmsr`), konsep **Q30**, jenis **quant** skala penuh.
- **Bahasa & lingkungan:** Go `1.22+` (`go1.27.4`, arsitektur `arm64`, standard library murni, `0` baris `require` eksternal).
- **Kunci spesifikasi (`SPEC.md`):** `spec_sha256 = 625a78172bef8a4558eb11a5182e432fa0a499722055fd4882ead82e603f62a1`, `seed = 2026121130`, `data_source = "synthetic"`.
- **Skala eksperimen:** `2.304` sel (`8 × 8 × 4 × 3 × 3`), `R = 1.000` lintasan perdagangan per sel (`2.304.000` lintasan total), `10` jangkar (`A1`–`A10`), `10` hipotesis (`H1`–`H10`), dan `14` kriteria (`K01`–`K14`).
- **Ringkasan hasil (`outputs/day022k/results.json`):** `12/14` kriteria `tercapai`, `2/14` `belum tercapai` (`K09` pada `H6` dan `K10` pada `H8`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh syarat gagal klaim utama `(a)–(d)` bernilai `false` (`main_claim_failed = false`).

## 2. Masalah dan Pertanyaan Tunggal

Pada pasar prediksi (*prediction market*) dengan $n$ hasil saling eksklusif, pembuat pasar otomatis *Logarithmic Market Scoring Rule* (LMSR) Hanson menetapkan fungsi biaya konveks $C(q) = b \ln \sum_{j=1}^n e^{q_j / b}$ dengan keadaan awal $q_0 = b \ln p_0$ ($\sum p_{0,j} = 1$, sehingga $C(q_0) = 0$) dan harga sesaat $p_i(q) = \partial C / \partial q_i = e^{q_i/b} / \sum_j e^{q_j/b}$. Pertanyaan tunggal yang dijawab:

> *Pada pembuat pasar LMSR dengan fungsi biaya $C(q) = b \ln \sum e^{q_i/b}$, apakah kerugian bandar selalu tidak melebihi $b \ln(1/p_{0,i})$ untuk hasil $i$ mana pun, seberapa ketat batas itu, apakah kerugian harapan terhadap kebenaran $p$ sama persis dengan $b \cdot \text{KL}(p\|p_0)$ ketika trader membawa harga ke $p$, dan apakah kerugian benar-benar tidak bergantung pada lintasan perdagangan dan hanya pada keadaan akhir?*

## 3. Arsitektur Kode dan Fungsi Utama

Seluruh kode produksi berada di `projects/go/day022k_forum_lmsr/` (`logic_lines_total = 1.920`, `catalog = 53`, `non_catalog = 1.867`):

- `internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP`, `Float64`, `NormPair`, `MulNoFMA` (`//go:noinline`), `InvNormCDF`, `FNV1a64`, `FormatFloatDet`.
- `internal/special/special.go`: `LogSumExpStable`, `LogSumExpHighPrec` (aritmetika `math/big.Float` 256-bit), `Digamma` (rekurensi + deret asimtotik Bernoulli), `DigammaSeries` (deret Euler–Mascheroni independen).
- `internal/lmsr/lmsr.go`: `BuildPrior` (`uniform`, `linear`, `geometric`, `spike`), `InitQuantities`, `Cost`, `Prices`, `TradeToBelief`, `Losses`, `LossesAnalytic`, `WorstBound`, `ApplyBundle`.
- `internal/dirichlet/dirichlet.go`: `SampleGammaMT` (Marsaglia–Tsang + boost $\alpha < 1$), `SampleSymmetric`, `SampleCategorical`.
- `internal/kl/kl.go`: `Divergence`, `ExpectedKLDirichlet` ($\ln n + \psi(\alpha + 1) - \psi(n\alpha + 1)$), `ExpectedLossUnderP`.
- `internal/trades/trades.go`: `NewScratch` (alokasi nol di loop panas), `SimulatePath`, `ExtremeTightnessProbe`.
- `internal/grid/grid.go`: `BuildAllSpecs` (`2.304` sel dengan ID kanonik `N%02d_B%02d_P%d_A%d_T%02d` dan seed CRN berbagi lintas `b`), `BuildMiniSpecs`, `RunSingleCell`, `RunGrid`, `ComputeGridChecksum`.
- `internal/eval/eval.go`: `EvaluateCriterion`, `CheckVacuous`, `EvaluateAll` (`A1`–`A10`, `H1`–`H10`, `K01`–`K14`, paritas worker 1 vs 4 in-run, detektor `hampa` 3-probe), `ComputeSpecSHA256`, `CountLogicLines`.
- `internal/ioout/ioout.go`, `cmd/forum/main.go`, `selftest_test.go` (`1` fungsi tes `TestForumSelftest`).

## 4. Hasil Jangkar `A1`–`A10` dan Hipotesis `H1`–`H10`

### Jangkar (`10/10` `tercapai`)

| ID | Deskripsi | `estimate` / `abs_error` | `tolerance` | `method` | Status |
|---|---|---:|---:|---|---|
| `A1` | Log-sum-exp stabil vs deret 256-bit (`1.000` vektor tetap) | `1,421e-14` | `1e-12` | `independent_method` | `tercapai` |
| `A2` | $\sum p_i = 1$, $p_i \in (0,1)$, $\partial C/\partial q_i = p_i$ vs beda hingga sentral | `4,651e-10` | `1e-8` | `analytic` | `tercapai` |
| `A3` | $q_0 = b \ln p_0 \implies C(q_0) = 0, p(q_0) = p_0$ di seluruh `(n, b, prior)` | `2,132e-14` | `1e-12` | `exact` | `tercapai` |
| `A4` | Identitas $\lvert \text{loss}_i - b \ln(p_i/p_{0,i}) \rvert$ (`10` lintasan/sel) | `1,137e-13` | `1e-9` | `exact` | `tercapai` |
| `A5` | Batas $\text{loss}_i \le b \ln(1/p_{0,i})$ pada `2.304.000` lintasan | `0` | `1e-9` | `exact` | `tercapai` |
| `A6` | Digamma buatan sendiri vs deret Euler–Mascheroni pada `[0,1; 60]` | `2,220e-14` | `1e-10` | `independent_method` | `tercapai` |
| `A7` | Sampler Dirichlet (mean & varians, `m_A = 12` uji, `z_crit_A = 2,8653`) | `1,9297` | `2,8653` | `exact` | `tercapai` |
| `A8` | Telescoping jumlah pembayaran bertahap $= C(q_T) - C(q_0)$ | `0` | `1e-9` | `exact` | `tercapai` |
| `A9` | PRNG vektor tetap (`SplitMix64` → `xoshiro256++`) & `MulNoFMA` | `0` | `0` | `exact` | `tercapai` |
| `A10` | Plasebo CRN: dua jalur kode identik bit-demi-bit pada sel acuan | `0` | `0` | `exact` | `tercapai` |

### Hipotesis (`8/10` `tercapai`, `2/10` `belum tercapai`)

- **`H1` (`tercapai`):** `bound_violations = 0` di seluruh `2.304.000` lintasan.
- **`H2` (`tercapai`):** Galat maksimum identitas kerugian per hasil `2,274e-13 <= 1e-9`.
- **`H3` (`tercapai`):** Galat independensi lintasan (pecah `T` perdagangan vs 1 langkah, serta `T = 1` vs `T = 20` menuju keadaan akhir sama) `2,274e-13 <= 1e-9`.
- **`H4` (`tercapai`):** Galat invarian skala `loss/b` antar-sel berbeda `b` (CRN) `7,105e-15 <= 1e-9`.
- **`H5` (`tercapai`):** `0` pelanggaran ketatnya batas pada probe harga ekstrem (`min_i p_i <= 1e-9`), rasio ketatnya minimal `0,9999999956 >= 1 - 1e-6`.
- **`H6` (`belum tercapai`):** Pada `192` sel `T = 1, prior = uniform`, `184/192 = 0,958333 < 0,98` memenuhi $\lvert \text{kl\_mean\_emp} - \text{kl\_mean\_theory} \rvert \le z_{\text{crit}} \cdot \text{SE}$ ($z_{\text{crit}} = 2,8070$). Karena SPEC mewajibkan CRN berbagi aliran RNG lintas `8` nilai `b`, `192` sel tersebut hanya mengandung `24` aliran acak independen `(n, alpha)`. Satu aliran `(n = 6, alpha = 0,3)` mengalami realisasi ekor Monte Carlo ($\text{emp} = 0,755218$ vs $\text{teori} = 0,782022$, selisih $-0,026804$, $\lvert z \rvert > 2,8070$); karena kopling CRN, `1` aliran itu gagal pada seluruh `8` nilai `b` (`N06_B00..B07_P0_A0_T01`), menurunkan proporsi tepat sebesar `8/192 = 4,17%`. Secara teoretis, peluang $\ge 1$ dari `24` aliran independen melampaui batas dua sisi `0,005` adalah $1 - 0,995^{24} \approx 11,3\%$. Hasil ini dilaporkan jujur tanpa mengganti seed atau ambang.
- **`H7` (`tercapai`):** `0` pelanggaran pertidaksamaan Gibbs di seluruh `2.304.000` lintasan (`min_gibbs_gap = 1,251e-13 >= -1e-9`), dan kesamaan saat $\tilde{p} = p$ akurat hingga `max_eq_err = 5,329e-14`.
- **`H8` (`belum tercapai`):** `8` pelanggaran dari `192` pasangan (`N02_B00..B07_P3_A1_T01`). Pada $n = 2$, definisi prior `spike` (`0,5` pada hasil `0`, sisa `0,5/(n-1) = 0,5` pada hasil `1`) menghasilkan vektor `(0,5; 0,5)` yang **identik secara matematis** dengan prior `uniform`, sehingga `bound_worst(spike) == bound_worst(uniform)` dan ketidaksamaan ketat `>` tidak mungkin terpenuhi di $n = 2$. Untuk seluruh $n \ge 3$ (`184/184` pasangan), prior condong secara ketat menaikkan batas terburuk.
- **`H9` (`tercapai`):** `0` pelanggaran; `kl_mean_theory` strictly increasing dalam $n$ pada `uniform, alpha = 1, T = 1` untuk seluruh `8` nilai $b$.
- **`H10` (`tercapai`):** Plasebo beli-lalu-jual `PLB_ROUNDTRIP` memberi galat biaya bersih & kerugian maksimum `1,705e-13 <= 1e-12`.

## 5. Bagian Unik: Peta Kerugian Terburuk, Ketatnya Batas, KL, dan Jarak Gibbs

### Ringkasan per Prior (`576` sel per prior, total `2.304` sel)

| Prior `p0` | Sel | `max_bound_worst` ($b=50, n=12$) | `max_tightness_emp` (lintasan MC) | `min_extreme_tightness` (probe ekstrem) | `mean_gibbs_gap_min` |
|---|---:|---:|---:|---:|---:|
| `uniform` | `576` | `124,2453` | `0,999998` | `0,9999999956` | `0,1293` |
| `linear` | `576` | `217,8354` | `0,999999` | `0,9999999975` | `0,1281` |
| `geometric` | `576` | `415,8761` | `1,000000` | `0,9999999987` | `0,1205` |
| `spike` | `576` | `154,5521` | `0,999979` | `0,9999999964` | `0,1252` |

### Profil `uniform`, $\alpha = 1$, $T = 1$, $b = 1$ terhadap $n$

| `cell_id` | $n$ | `bound_worst` ($\ln n$) | `loss_max_worst` | `tightness_max` | `kl_mean_theory` | `kl_mean_emp` | `loss_mean` (berderau) |
|---|---:|---:|---:|---:|---:|---:|---:|
| `N02_B02_P0_A1_T01` | `2` | `0,693147` | `0,675669` | `0,974784` | `0,193147` | `0,189289` | `0,099765` |
| `N03_B02_P0_A1_T01` | `3` | `1,098612` | `1,037754` | `0,944605` | `0,265279` | `0,261101` | `0,137610` |
| `N04_B02_P0_A1_T01` | `4` | `1,386294` | `1,143441` | `0,824818` | `0,302961` | `0,297961` | `0,115286` |
| `N05_B02_P0_A1_T01` | `5` | `1,609438` | `1,302688` | `0,809405` | `0,326105` | `0,321160` | `0,141458` |
| `N06_B02_P0_A1_T01` | `6` | `1,791759` | `1,396818` | `0,779579` | `0,341759` | `0,335960` | `0,181485` |
| `N08_B02_P0_A1_T01` | `8` | `2,079442` | `1,471177` | `0,707487` | `0,361584` | `0,363577` | `0,145179` |
| `N10_B02_P0_A1_T01` | `10` | `2,302585` | `1,540377` | `0,668977` | `0,373617` | `0,380035` | `0,194025` |
| `N12_B02_P0_A1_T01` | `12` | `2,484907` | `1,591443` | `0,640444` | `0,381696` | `0,381746` | `0,235657` |

Perhatikan bagaimana kerugian rata-rata aktual bandar (`loss_mean`) ketika trader berderau ($\tilde{p}_t = 0,5 p + 0,5 \eta_t$) jauh lebih rendah daripada `kl_mean_theory`: selisih $b \cdot \text{KL}(p\|\tilde{p}_T) \ge 0$ (celah Gibbs) justru menjadi "diskon kerugian" bagi bandar karena kesalahan keyakinan trader!

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Fungsi biaya $C(q) = b \ln \sum_{j=1}^n e^{q_j/b}$ bersifat konveks mulus, memiliki gradien $p_i(q) = \text{softmax}_i(q/b)$, memenuhi identitas eksak $\text{loss}_i = (q_i - q_{0,i}) - (C(q) - C(q_0)) = b \ln(p_i(q)/p_{0,i}) \le b \ln(1/p_{0,i})$, dan kerugian harapannya terhadap $p$ adalah $b \cdot [\text{KL}(p\|p_0) - \text{KL}(p\|\tilde{p})]$.
- **ASUMSI:** Kebenaran $p$ ditarik dari $\text{Dirichlet}(\alpha \mathbf{1})$ dengan parameter simetris $\alpha \in \{0,3; 1; 3\}$; $T$ trader berurutan bergerak langsung ke keyakinan campuran $\tilde{p}_t = 0,5 p + 0,5 \eta_t$ tanpa biaya transaksi, batas anggaran, atau perilaku strategis antar-trader; seluruh data sintetis (`seed = 2026121130`) dengan CRN berbagi aliran acak lintas `b`.
- **HASIL:** `10/10` jangkar `tercapai`, `8/10` hipotesis `tercapai` (`H1`–`H5`, `H7`, `H9`, `H10`), `2/10` hipotesis jujur `belum tercapai` (`H6` proporsi `184/192 = 0,9583` akibat kopling CRN 1 dari 24 aliran; `H8` `8` seri eksak pada $n=2$ karena `spike == uniform`), `12/14` kriteria `tercapai`, `0` syarat gagal klaim utama.
- **BATAS MODEL:** LMSR standar memiliki parameter likuiditas $b$ tetap (bukan adaptif seperti LS-LMSR), mengabaikan risiko inventaris non-linear atau keterbatasan modal trader, serta pada presisi `float64` harga ekstrem di bawah $10^{-300}$ dijaga agar tidak mengalami underflow subnormal.

## 7. Ringkasan 14 Kriteria (`K01`–`K14`)

| ID | Status | Nilai Terukur Utama (`outputs/day022k/results.json`) | Ambang SPEC |
|---|---|---|---|
| `K01` | `tercapai` | `cells=2304`, `paths=2304000`, `gz_bytes=109310`, `ids_ok=true`, `nan=0` | `2304` sel, `2304000` lintasan, `gz<=8MiB`, `0` NaN |
| `K02` | `tercapai` | `A1=1,421e-14`, `A2=4,651e-10`, `A3=2,132e-14` | `A1<=1e-12`, `A2<=1e-8`, `A3<=1e-12` |
| `K03` | `tercapai` | `A4=1,137e-13`, `A5=0` | `A4<=1e-9`, `A5<=1e-9` |
| `K04` | `tercapai` | `A6=2,220e-14`, `A7_max_z=1,9297` | `A6<=1e-10`, `A7<=2,8653` |
| `K05` | `tercapai` | `A8=0`, `A9=0`, `A10=0` | `A8<=1e-9`, `A9==0`, `A10==0` |
| `K06` | `tercapai` | `H1_viol=0`, `H2_max_err=2,274e-13` | `H1==0`, `H2<=1e-9` |
| `K07` | `tercapai` | `H3_path_err=2,274e-13`, `H4_scale_err=7,105e-15` | `H3<=1e-9`, `H4<=1e-9` |
| `K08` | `tercapai` | `H5_viol=0`, `min_tightness=0,9999999956` | `H5==0` & `tightness>=1-1e-6` |
| `K09` | `belum tercapai` | `H6_prop=0,958333` (`184/192` sel) | `H6>=0,98` |
| `K10` | `belum tercapai` | `H7_viol=0`, `H8_viol=8`, `H9_viol=0` | `H7==0`, `H8==0`, `H9==0` |
| `K11` | `tercapai` | `H10_rt_err=1,705e-13`, `A10_crn_err=0` | `H10<=1e-12` & `A10==0` |
| `K12` | `tercapai` | `cells=2304`, `main_claim_failed=false`, `(a)–(d)=false` | `2304` sel & tanpa syarat gagal `(a)–(d)` |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_count=0` | detektor 3-probe aktif & `0` `hampa` |
| `K14` | `tercapai` | `worker_1_vs_4_parity=true` (`286d063becc38d6b`), `spec_sha_match=true` | paritas worker & `spec_sha256` cocok |

## 8. Determinisme, Paritas Worker, dan Kinerja

- **Determinisme 2× full run (`--workers 2`):**
  - Run 1: `elapsed = 5,073 s`, `peak_rss = 11,78 MB`, `grid_checksum_fnv1a = 449105f8fe567dd2`, `gz_bytes = 109.310`.
  - Run 2 (final): `elapsed = 5,061 s`, `peak_rss = 12,59 MB`, `grid_checksum_fnv1a = 449105f8fe567dd2`, `gz_bytes = 109.310`.
  - Perbandingan `cmp -s` pada `grid.csv.gz` dan perbandingan JSON (kecuali field `runtime`) **identik bit-demi-bit**.
- **Paritas worker (`1/2/4/8`):**
  - CLI `--check-parity` (grid mini `32` sel × `100` lintasan): `bb1db92dc65156b9` identik untuk worker `1`, `2`, `4`, dan `8`.
  - In-run `K14` (grid mini `32` sel × `50` lintasan, worker `1` vs `4`): `286d063becc38d6b` identik.
- **Pengujian:** `go vet ./...` bersih, `go test -count=1 ./...` lulus (`0,467 s`, `1` `TestForumSelftest`), `go test -race -count=1 ./...` bersih (`1,575 s`), dan uji portabilitas salinan mandiri di `/tmp` lulus (`0,494 s`).

## 9. Landasan Teori dan Pemetaan Fungsi (22 Butir Unik Q30/LMSR)

1. **Fungsi biaya log-sum-exp pembuat pasar LMSR (`Cost` di `internal/lmsr/lmsr.go`):** Mendefinisikan biaya total inventaris saham prediksi $C(q) = b \ln \sum_{i=1}^n e^{q_i/b}$ dengan penggeseran maksimum $m = \max_j (q_j/b)$ untuk stabilitas numerik penuh pada rentang inventaris besar.
2. **Stabilitas evaluasi eksponensial tergeser vs presisi 256-bit (`LogSumExpStable` dan `LogSumExpHighPrec` di `internal/special/special.go`):** Memisahkan bagian dominan $m$ sebelum penjumlahan eksponensial guna mencegah luapan maupun pelenyapan bit, dan diverifikasi terhadap deret `big.Float` 256-bit dalam `A1`.
3. **Gradien fungsi biaya sebagai vektor harga probabilitas (`Prices` di `internal/lmsr/lmsr.go`):** Menunjukkan bahwa turunan parsial $\partial C(q)/\partial q_i = e^{q_i/b} / \sum_j e^{q_j/b}$ otomatis membentuk distribusi probabilitas ketat pada simpleks $\Delta^{n-1}$ (`A2`).
4. **Inisialisasi inventaris dari probabilitas prior (`InitQuantities` di `internal/lmsr/lmsr.go`):** Menetapkan $q_{0,i} = b \ln p_{0,i}$ sehingga harga pembukaan tepat menyamai prior $p(q_0) = p_0$ dan biaya awal persis nol $C(q_0) = 0$ untuk semua prior dan $b$ (`A3`).
5. **Keluarga distribusi prior pasar prediksi (`BuildPrior` di `internal/lmsr/lmsr.go`):** Membangun empat struktur keyakinan awal (`uniform`, `linear`, `geometric`, dan `spike`) yang menentukan asimetri subsidi awal bandar melalui $\min_i p_{0,i}$.
6. **Pembelian bundel saham menuju harga keyakinan target (`TradeToBelief` di `internal/lmsr/lmsr.go`):** Menghitung bundel transaksi $\delta_i = b \ln(\tilde{p}_i / p_i(q))$ yang secara eksak memindahkan harga pasar LMSR dari $p(q)$ ke keyakinan trader $\tilde{p}$ beserta pembayaran instan $C(q+\delta) - C(q)$.
7. **Identitas kerugian per hasil pembuat pasar (`Losses` dan `LossesAnalytic` di `internal/lmsr/lmsr.go`):** Membuktikan kesetaraan aljabar antara kerugian tunai aktual $(q_i - q_{0,i}) - (C(q) - C(q_0))$ dan bentuk tertutup entropi-relatif $b \ln(p_i(q) / p_{0,i})$ untuk setiap hasil $i$ (`A4`, `H2`).
8. **Batas atas tertutup kerugian terburuk bandar (`WorstBound` di `internal/lmsr/lmsr.go`):** Karena $p_i(q) \le 1$, kerugian bandar pada hasil $i$ tidak pernah melampaui $b \ln(1/p_{0,i})$, sehingga kerugian terburuk global tertutup di $b \ln(1/\min_i p_{0,i})$ dan khusus prior seragam menjadi $b \ln n$ (`A5`, `H1`).
9. **Ketatnya batas terburuk di sudut simpleks harga (`ExtremeTightnessProbe` di `internal/trades/trades.go`):** Mengonfirmasi bahwa batas $b \ln(1/\min_i p_{0,i})$ bukan sekadar batas longgar melainkan supremum ketat yang didekati hingga rasio $\ge 1 - 10^{-6}$ saat keyakinan trader mendekati kepastian penuh pada hasil berprior terkecil (`H5`).
10. **Sifat telescoping pembayaran beruntun (`SimulatePath` di `internal/trades/trades.go`):** Jumlah pembayaran bertahap $\sum_{t=1}^T [C(q_t) - C(q_{t-1})]$ sepanjang lintasan perdagangan sekuensial runtuh secara eksak menjadi $C(q_T) - C(q_0)$ (`A8`).
11. **Independensi lintasan perdagangan LMSR (`SimulatePath` dan evaluasi `H3` di `internal/eval/eval.go`):** Karena $C(q)$ adalah fungsi potensial konservatif, kerugian bandar hanya bergantung pada inventaris akhir $q_T$ (dan harga akhir $p(q_T)$), sepenuhnya invarian terhadap pemecahan transaksi menjadi $1$ atau $20$ langkah (`H3`).
12. **Invarian skala likuiditas terhadap parameter subsidi `b` (`BuildFullSpecs` di `internal/grid/grid.go`):** Dengan aliran angka acak bersama lintas $b$ (CRN), seluruh besaran biaya dan kerugian menskala tepat linear terhadap $b$, sehingga $\text{loss}/b$ invarian lintas seluruh nilai likuiditas (`H4`).
13. **Plasebo perdagangan bolak-balik tanpa gesekan (`ApplyBundle` di `internal/lmsr/lmsr.go`):** Membeli bundel saham $\delta$ lalu segera menjual kembali $-\delta$ memulihkan inventaris ke $q$, memberikan biaya bersih tepat nol dan kerugian bandar tak berubah (`H10`).
14. **Kerugian harapan LMSR dan dekomposisi divergensi KL (`Divergence` dan `ExpectedLossUnderP` di `internal/kl/kl.go`):** Di bawah distribusi kebenaran $p$ dan harga akhir $\tilde{p}$, kerugian harapan bandar memenuhi identitas eksak $\mathbb{E}_p[\text{loss}] = b \cdot [\text{KL}(p\|p_0) - \text{KL}(p\|\tilde{p})]$, yang tepat sama dengan $b \cdot \text{KL}(p\|p_0)$ saat $\tilde{p} = p$.
15. **Pertidaksamaan Gibbs sebagai pelindung bandar terhadap trader berderau (`ExpectedLossUnderP` di `internal/kl/kl.go`):** Karena $\text{KL}(p\|\tilde{p}) \ge 0$, kesalahan kalibrasi trader berderau selalu mengurangi kerugian harapan bandar di bawah $b \cdot \text{KL}(p\|p_0)$ (`H7`), dengan selisih positif $b \cdot \text{KL}(p\|\tilde{p})$ sebagai celah Gibbs.
16. **Ekspektasi analitik divergensi KL di bawah Dirichlet simetris (`ExpectedKLDirichlet` di `internal/kl/kl.go`):** Untuk $p \sim \text{Dirichlet}(\alpha \mathbf{1})$ terhadap prior seragam $p_0$, rata-rata eksak divergensi KL tertutup dalam bentuk $\ln n + \psi(\alpha + 1) - \psi(n\alpha + 1)$, yang naik secara ketat seiring bertambahnya jumlah hasil $n$ (`H9`).
17. **Evaluasi fungsi digamma lewat rekurensi dan asimtotik Bernoulli (`Digamma` dan `DigammaSeries` di `internal/special/special.go`):** Menggeser argumen ke $x \ge 8$ melalui $\psi(x) = \psi(x+1) - 1/x$ lalu mengevaluasi deret asimtotik Bernoulli, serta memvalidasinya terhadap deret Euler–Mascheroni independen (`A6`).
18. **Penarikan distribusi Gamma Marsaglia–Tsang untuk vektor Dirichlet (`SampleGammaMT` dan `SampleSymmetric` di `internal/dirichlet/dirichlet.go`):** Menggunakan skema penolakan Marsaglia–Tsang (2000) dengan boost eksak $G(\alpha) = G(\alpha+1) U^{1/\alpha}$ untuk $\alpha = 0,3 < 1$ dan normalisasi simpleks berjaga underflow (`A7`).
19. **Penarikan hasil acak kategorikal dan aliran CRN per sel (`SampleCategorical` di `internal/dirichlet/dirichlet.go` dan `RunSingleCell` di `internal/grid/grid.go`):** Memisahkan seed PRNG per indeks sel non-$b$ dan lintasan sehingga variasi likuiditas $b$ menerima realisasi kebenaran $p$ dan derau trader identik untuk uji skala eksak (`A10`, `H4`).
20. **Penalti batas terburuk oleh asimetri prior (`BuildPrior` dan evaluasi `H8` di `internal/eval/eval.go`):** Memperlihatkan bahwa memusatkan massa probabilitas awal pada sebagian hasil menurunkan $\min_i p_{0,i} < 1/n$ untuk $n \ge 3$ dan menaikkan batas kerugian terburuk bandar di atas $b \ln n$, dengan kasus batas khusus $n = 2$ pada prior `spike` yang berimpit dengan seragam.
21. **Determinisme lintas-worker dan kontrol FMA (`MulNoFMA`, `FNV1a64`, `FormatFloatDet` di `internal/rng/rng.go` dan `RunGrid` di `internal/grid/grid.go`):** Pembagian sel statis dengan penggabungan berurut ID sel, praalokasi buffer kerja per goroutine, serta pemformat angka deterministik memastikan hash FNV-1a identik pada worker `1`, `2`, `4`, dan `8` (`A9`, `K14`).
22. **Evaluasi kriteria bebas literal dan penjaga statistik hampa (`EvaluateCriterion` dan `CheckVacuous` di `internal/eval/eval.go`):** Memetakan setiap nilai terukur terhadap ambang terkunci `SPEC.md` melalui satu fungsi evaluasi tunggal serta memverifikasi detektor `hampa` (`se < 1e-12`, $\lvert t \rvert > 10^3$, $\lvert d \rvert > 50$) secara eksplisit dalam setiap run (`K13`).

## 10. Deviasi dan Pencarian Keunikan

1. **Pencarian keunikan Q30 sebelum menulis kode:** Menjalankan `grep -rilE "lmsr|market maker|pembuat pasar|prediction market|scoring rule|kerugian terburuk" docs projects` mengonfirmasi bahwa konsep Q30 (LMSR prediction market) belum digunakan pada proyek mana pun di repositori (hanya tercatat sebagai rencana di `docs/PENGEMBANGAN_200QB.md`; kecocokan istilah "market maker" lain merujuk pada model Kyle `day022a`, AMM `day004k`, dan Avellaneda/GLT `day004g`).
2. **Koreksi typo templat pada `meta.json`:** Prompt mencantumkan `session: "g"` pada cuplikan `meta.json` (sisa templat dari `day022g`); sesuai standar `UMM-10` untuk sesi `day022k`, `meta.json` diisi `"session": "k"` dan `"link": "projects/go/day022k_forum_lmsr"`.
3. **Kasus batas $n = 2$ pada `H8` (sifat matematis definisi prior `spike`):** Definisi prior `spike` (`0,5` pada hasil `0`, sisa seragam) pada $n = 2$ identik dengan `uniform` `(0,5; 0,5)`, menghasilkan `8` seri eksak (`N02_B00..B07_P3_A1_T01`). Sesuai `UMM-03`, `SPEC.md`, definisi prior, dan `H8` tidak diubah; `H8` dan `K10` dilaporkan jujur sebagai `belum tercapai`.
4. **Efek granularitas CRN pada `H6` (`184/192 = 0,9583 < 0,98`):** Kopling CRN lintas `8` nilai `b` mereduksi `192` sel uji `H6` menjadi `24` aliran acak independen `(n, alpha)`, sehingga `1` realisasi ekor pada `(n = 6, alpha = 0,3)` menurunkan proporsi sebesar `8/192 = 4,17%`. Sesuai aturan anti-tuning (`UMM-03`), seed dan ambang tidak diubah; `H6` dan `K09` dilaporkan jujur sebagai `belum tercapai`. **Errata Audit Ulang (`day023a`, `G-01`):** rekomputasi Welford independen pada `N06_B02_P0_A0_T01` mengonfirmasi `se = seW = 0,009544` (`|se - seW| = 2,95e-17`), `z = -2,8085` vs `z_crit = 2,807034` (terpaut `0,0015` SE, skewness `+0,414`), dan uji independen `R = 100.000` memberi `emp = 0,782803` vs `teori = 0,782022` (`z = +0,7868`), membuktikan nol bug SE maupun sampler.

## 11. Jawaban Jujur atas Pertanyaan Tunggal

Ya, seluruh keempat pilar mekanisme pembuat pasar LMSR terkonfirmasi hingga presisi mesin pada `2.304.000` lintasan sintetis: (1) kerugian bandar tidak pernah melampaui $b \ln(1/p_{0,i})$ (`0` pelanggaran; `H1`/`A5`) dengan identitas $\text{loss}_i = b \ln(p_i/p_{0,i})$ akurat hingga `2,274e-13` (`H2`), (2) batas tersebut ketat secara asimtotik dengan rasio minimal `0,9999999956` di sudut simpleks (`H5`), (3) kerugian harapan terhadap kebenaran $p$ tepat sama dengan $b \cdot \text{KL}(p\|p_0)$ saat $\tilde{p} = p$ (galat maks `5,329e-14`) dan selalu lebih kecil darinya saat trader berderau sesuai pertidaksamaan Gibbs (`0` pelanggaran, `H7`), serta (4) kerugian sepenuhnya independen dari lintasan perdagangan (galat `2,274e-13`, `H3`), menskala eksak terhadap $b$ (`7,105e-15`, `H4`), dan invarian terhadap perdagangan bolak-balik (`1,705e-13`, `H10`). Dua kriteria tambahan (`K09`/`H6` akibat kopling CRN pada 1 dari 24 aliran acak dan `K10`/`H8` akibat kesetaraan `spike == uniform` pada $n = 2$) dilaporkan apa adanya sebagai `belum tercapai` tanpa memengaruhi klaim utama (`K12` `tercapai`, `0` syarat gagal).
