# Penjelasan Proyek `day023d` — Dougong (Q43: Baum–Welch untuk HMM Diskret & Batas Identifiabilitas BIC)

## 1. Ringkasan Eksekutif

**Dougong** (konsol kayu bersusun pada atap Tiongkok: beban tersalur melalui lapisan tersembunyi) menyelidiki algoritma **Baum–Welch (EM)** pada model Markov tersembunyi (HMM) diskret dua keadaan ($K = 2$) dengan tiga simbol teramati ($M = 3$). Eksperimen mengevaluasi secara penuh **`39` sel** (`36` sel HMM + `3` sel plasebo iid), **`936` dataset** (`24` dataset/sel), masing-masing dengan `4` mulai-ulang EM acak dari $\text{Dirichlet}(3)$, dekode **Viterbi** ruang log, dan pemilihan model **BIC** ($K = 1$ vs $K = 2$).

Hasil penuh menghasilkan **`14/14` kriteria tercapai**, **`10/10` jangkar tercapai**, **`10/10` hipotesis tercapai**, `spec_sha256 = 231ac6ce382b93900e75ce0209012d1db37b4ba9a715d5ea79866ed23a14ede5`, `grid_checksum_fnv1a = 8d1436f18fad24c4`, waktu eksekusi **`2,089` detik** (`workers = 2`), puncak memori **`12,42` MB**, serta paritas lintas-worker `1/2/4/8` (`worker_parity_checksum = f7276195d60185d8`).

## 2. Latar Belakang & Pertanyaan Tunggal

- **Pertanyaan tunggal:** *pada HMM diskret dengan $K = 2$ keadaan tersembunyi dan $M = 3$ simbol teramati, apakah algoritma Baum–Welch menaikkan log-likelihood secara monoton dan menemukan parameter pada atau di atas log-likelihood parameter sebenarnya, bagaimana galat pemulihan transisi $A$ dan jumlah iterasi bergantung pada persistensi $\rho$, pemisahan emisi, dan panjang data $T$, dan kapan BIC memilih $K = 2$ atas $K = 1$ (batas identifiabilitas)?*
- **Konteks arsip:** Pencarian keunikan (`git grep -ilE "baum|welch|hmm|hidden markov|forward.backward|viterbi|em algorithm|model markov tersembunyi" -- docs projects`) menemukan `day002c` (*HMM dua rezim kontinu Gaussian*, buku catatan Python awal), sedangkan `day023d` adalah implementasi Go skala penuh bebas dependensi untuk HMM **diskret** ($K=2, M=3$) dengan pemilihan model BIC dan batas identifiabilitas.

## 3. Spesifikasi Model & Rumus Terkunci (`SPEC.md`)

- **Forward berskala (`forward.ScaledForward`):** $\alpha_1 = \pi \circ B[:, x_1]$, $c_1 = \sum \alpha_1$, $\alpha_1 \leftarrow \alpha_1 / c_1$; $\alpha_t = (\alpha_{t-1} A) \circ B[:, x_t]$, $c_t = \sum \alpha_t$, $\alpha_t \leftarrow \alpha_t / c_t$; $\log L = \sum_{t=1}^T \ln c_t$.
- **Backward berskala & akumulasi (`forward.ScaledBackwardAndAccumulate`):** $\beta_T = \mathbf{1}$, $\beta_t = A(B[:, x_{t+1}] \circ \beta_{t+1})/c_{t+1}$, $\gamma_t = \alpha_t \circ \beta_t$, dan $\xi_t(i, j) = \alpha_t(i) A_{ij} B_{j, x_{t+1}} \beta_{t+1}(j) / c_{t+1}$.
- **Langkah M (`em.MStep` & `em.RunBaumWelch`):** $\pi_i = \gamma_1(i)$, $A_{ij} = \sum_t \xi_t(i, j) / \sum_j \sum_t \xi_t(i, j)$, $B_{im} = \sum_{t:x_t=m} \gamma_t(i) / \sum_t \gamma_t(i)$; berhenti saat $\Delta \log L < 10^{-9}$ atau `300` evaluasi forward.
- **Viterbi (`viterbi.Decode`):** pemrograman dinamik ruang log dengan pelacakan balik dan pemecah seri indeks keadaan terkecil.
- **Pemilihan model BIC (`bic.Compute`, `bic.K1ClosedFormMLE`):** $\text{BIC} = -2 \log L + d \ln T$ dengan $d = 7$ ($K=2$) dan $d = 2$ ($K=1$, MLE tertutup dari frekuensi simbol).

## 4. Desain Grid & Arsitektur Kode

- **Grid (`39` sel × `24` dataset = `936` dataset):** `36` sel HMM dari $\rho \in \{0,6; 0,8; 0,9; 0,97\}$ (`4`) $\times$ pemisahan $\{\text{lemah}, \text{sedang}, \text{kuat}\}$ (`3`) $\times T \in \{100, 200, 400\}$ (`3`), ditambah `3` sel plasebo iid ($T \in \{100, 200, 400\}$, $p = (0,5; 0,3; 0,2)$).
- **Paket Go (`go 1.27.4`, 0 dependensi eksternal):** `internal/rng` (`SplitMix64` → `xoshiro256++`, `Dirichlet(3)`, `MulNoFMA`, `InvNormCDF`), `internal/hmm`, `internal/forward`, `internal/viterbi`, `internal/em`, `internal/bic`, `internal/grid`, `internal/eval`, `internal/ioout`, dan `cmd/dougong`.

## 5. Verifikasi Jangkar, Hipotesis, & Peta Hasil Unik Q43

### Jangkar `A1`–`A10` & Hipotesis `H1`–`H10`

- **Jangkar (`10/10` `tercapai`):** `A1` (`2,665e-15 <= 1e-12`), `A2` (`3,695e-12 <= 1e-9`), `A3` (`3,553e-15 <= 1e-12`), `A4` (`1,332e-15 <= 1e-12`), `A5` (`1,898e-14 <= 1e-12`), `A6` (`4,974e-13 <= 1e-12`), `A7` (`9,263e-10 <= 1e-8`), `A8` (`1,3112 <= 2,6901`), `A9` (`0,4477 <= 2,6901`), `A10` (`0 == 0`).
- **Hipotesis (`10/10` `tercapai`):** `H1 = 0` pelanggaran monotonitas; `H2 = 853/864 = 98,73% >= 95%`; `H3 = 0` pelanggaran Viterbi; `H4 = 12/12 = 100% >= 75%`; `H5 = 0` pelanggaran; `H6 = 142/144 = 98,61% >= 85%`; `H7 = 11/12 = 91,67% >= 75%`; `H8 = 0` pelanggaran (`max_err = 1,705e-13`); `H9 = 72/72 = 100% >= 90%`; `H10 = 0/24 = 0% <= 50%`.

### Peta Galat `err_A`, Iterasi, `frac_best`, dan Pilihan BIC (`T = 100` vs `T = 400`)

| Sel | $\rho$ | Pemisahan | $T$ | `mean_err_A` | `mean_iters_best` | `mean_frac_best` | `prop_bic_K2` |
|---|---:|---|---:|---:|---:|---:|---:|
| `DG_PLB_T0` | `0,00` | `iid` | `100` | `0,0000` | `249,4` | `0,333` | `0,000` |
| `DG_PLB_T2` | `0,00` | `iid` | `400` | `0,0000` | `295,6` | `0,260` | `0,000` |
| `DG_R0_S0_T0` | `0,60` | `lemah` | `100` | `0,3220` | `264,7` | `0,292` | `0,000` |
| `DG_R0_S0_T2` | `0,60` | `lemah` | `400` | `0,2630` | `292,1` | `0,271` | `0,000` |
| `DG_R0_S2_T0` | `0,60` | `kuat` | `100` | `0,2797` | `248,1` | `0,365` | `0,000` |
| `DG_R0_S2_T2` | `0,60` | `kuat` | `400` | `0,1797` | `294,9` | `0,271` | `0,000` |
| `DG_R1_S0_T2` | `0,80` | `lemah` | `400` | `0,1215` | `241,6` | `0,417` | `0,417` |
| `DG_R1_S2_T2` | `0,80` | `kuat` | `400` | `0,0658` | `208,7` | `0,573` | `1,000` |
| `DG_R2_S0_T2` | `0,90` | `lemah` | `400` | `0,0562` | `153,6` | `0,583` | `0,917` |
| `DG_R2_S2_T0` | `0,90` | `kuat` | `100` | `0,0950` | `117,9` | `0,729` | `0,750` |
| `DG_R2_S2_T2` | `0,90` | `kuat` | `400` | `0,0346` | `63,0` | `0,771` | `1,000` |
| `DG_R3_S0_T2` | `0,97` | `lemah` | `400` | `0,0226` | `73,4` | `0,719` | `1,000` |
| `DG_R3_S2_T0` | `0,97` | `kuat` | `100` | `0,1789` | `84,2` | `0,688` | `0,792` |
| `DG_R3_S2_T2` | `0,97` | `kuat` | `400` | `0,0161` | `42,9` | `0,823` | `1,000` |

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Forward–backward berskala, Viterbi, dan posterior $\gamma$ cocok dengan enumerasi menyeluruh $K^T$ hingga `1,33e-15`–`3,55e-15` (`A1`, `A3`, `A4`); setiap iterasi EM menaikkan $\log L$ secara monoton tanpa satu pun pelanggaran (`H1 = 0`).
- **ASUMSI:** Proses membangkitkan data memakai rantai Markov homogen orde-1 ($K = 2$, $M = 3$) dengan distribusi awal seragam $\pi = (0,5; 0,5)$, inisialisasi EM acak $\text{Dirichlet}(3)$, serta batas berhenti $\Delta \log L < 10^{-9}$ atau `300` iterasi (`data_source = "synthetic"`, `seed = 2026121243`).
- **HASIL:** Persistensi tinggi mempercepat konvergensi EM (`iters_best` turun dari `292–298` pada $\rho=0,6, T=400$ ke `43–73` pada $\rho=0,97, T=400$), galat `err_A` turun dengan $T$ di `12/12` kombinasi, BIC memilih $K=2$ pada `98,61%` dataset $\rho \ge 0,9, T=400$ (`H6`) dan $K=1$ pada `100%` data iid (`H9`), sementara pada batas identifiabilitas ($\rho=0,6$, `lemah`, $T=400$) BIC memilih $K=2$ pada `0%` dataset (`H10`).
- **BATAS MODEL:** EM hanya menjamin titik stasioner lokal sehingga `1,27%` (`11/864`) dataset HMM berpersistensi rendah gagal melampaui $\log L_{\text{true}}$ dalam `4` mulai-ulang; pelurusan label `B[0][0] >= B[1][0]` mengasumsikan emisi dua keadaan terpisah pada simbol `0`.

## 7. Ringkasan 14 Kriteria (`K01`–`K14`)

| ID | Status | Nilai Terukur Utama (`outputs/day023d/results.json`) | Ambang SPEC |
|---|---|---|---|
| `K01` | `tercapai` | `cells=39`, `datasets=936`, `cells_gz=2410`, `datasets_gz=39726`, `0` NaN | `39` sel, `936` dataset, `gz<=8MiB`, `0` NaN |
| `K02` | `tercapai` | `A1=2,665e-15`, `A2=3,695e-12` | `A1<=1e-12`, `A2<=1e-9` |
| `K03` | `tercapai` | `A3=3,553e-15`, `A4=1,332e-15` | `A3<=1e-12`, `A4<=1e-12` |
| `K04` | `tercapai` | `A5=1,898e-14`, `A6=4,974e-13` | `A5<=1e-12`, `A6<=1e-12` |
| `K05` | `tercapai` | `A7=9,263e-10`, `A8_max_z=1,3112` | `A7<=1e-8`, `A8<=2,6901` |
| `K06` | `tercapai` | `A9_max_z=0,4477`, `A10=0` | `A9<=2,6901`, `A10==0` |
| `K07` | `tercapai` | `H1_viol=0`, `H3_viol=0` | `H1==0`, `H3==0` |
| `K08` | `tercapai` | `H2_prop=0,9873` (`853/864`), `H8_viol=0` (`max_err=1,705e-13`) | `H2>=0,95`, `H8==0` |
| `K09` | `tercapai` | `H4_prop=1` (`12/12`), `H5_viol=0` | `H4>=0,75`, `H5==0` |
| `K10` | `tercapai` | `H6_prop=0,9861` (`142/144`), `H7_prop=0,9167` (`11/12`) | `H6>=0,85`, `H7>=0,75` |
| `K11` | `tercapai` | `H9_prop=1` (`72/72`), `H10_prop=0` (`0/24`) | `H9>=0,90`, `H10<=0,50` |
| `K12` | `tercapai` | `cells=39`, `main_claim_failed=false`, syarat `(a)–(d)=false` | `39` sel & tanpa syarat gagal `(a)–(d)` |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_count=0` | detektor 3-probe aktif & `0` `hampa` |
| `K14` | `tercapai` | `worker_1_vs_4_parity=true` (`f7276195d60185d8`), `spec_sha_match=true` | paritas worker & `spec_sha256` cocok |

## 8. Determinisme, Paritas Worker, dan Kinerja

- **Determinisme 2× full run (`--workers 2`):**
  - Run 1: `elapsed = 2,082 s`, `peak_rss = 12,53 MB`, `grid_checksum_fnv1a = 8d1436f18fad24c4`, `cells_gz = 2.410`, `datasets_gz = 39.726`.
  - Run 2 (final): `elapsed = 2,089 s`, `peak_rss = 12,42 MB`, `grid_checksum_fnv1a = 8d1436f18fad24c4`, `cells_gz = 2.410`, `datasets_gz = 39.726`.
  - `cmp -s` pada `cells.csv.gz` dan `datasets.csv.gz` serta perbandingan JSON non-runtime **identik bit-demi-bit**.
- **Paritas worker (`1/2/4/8`):** `f7276195d60185d8` identik pada `--check-parity` (`1/2/4/8`) maupun `K14` in-run (`1` vs `4`).
- **Pengujian:** `go vet ./...` bersih, `go test -count=1 ./...` lulus (`0,537 s`, `1` `TestDougongSelftest`), `go test -race -count=1 ./...` bersih (`4,508 s`), dan uji salinan mandiri di `/tmp/dougong_test` lulus (`0,557 s`).
- **Volume:** `logic_lines_total = 1929` (`logic_lines_catalog = 160`, `logic_lines_non_catalog = 1769`), `theory_items_total = 22`, `theory_items_unique = 22`.

## 9. Landasan Teori dan Pemetaan Fungsi (22 Butir Unik Q43/Baum–Welch HMM)

1. **Parameterisasi HMM diskret dua keadaan (`Params` & `TrueParams` di `internal/hmm/hmm.go`):** Mendefinisikan distribusi awal $\pi$, matriks transisi $A \in \mathbb{R}^{K\times K}$ stokastik baris, dan matriks emisi $B \in \mathbb{R}^{K\times M}$.
2. **Rekursi forward berskala (`ScaledForward` di `internal/forward/forward.go`):** Menormalkan $\alpha_t$ di tiap langkah waktu dengan faktor $c_t = \sum_i \tilde{\alpha}_t(i)$ agar bebas *underflow* hingga $T = 400$.
3. **Log-likelihood marginal dari faktor skala (`ScaledForward` di `internal/forward/forward.go`):** Menghitung $\log P(X \mid \theta) = \sum_{t=1}^T \ln c_t$ sekaligus menjaga $c_t > 0$ tanpa NaN/Infinity.
4. **Verifikasi forward ruang log-sum-exp (`LogSpaceForward` di `internal/forward/forward.go`):** Menghitung $\log P(X \mid \theta)$ secara independen lewat `logSumExpSlice` dan cocok hingga `3,695e-12` (`A2`).
5. **Enumerasi lengkap $K^T$ lintasan (`BruteForceEnumerate` di `internal/forward/forward.go`):** Memvalidasi log-likelihood (`A1 = 2,665e-15`) dan marginal posterior $\gamma_t$ (`A4 = 1,332e-15`) pada $T \le 8$.
6. **Rekursi backward berskala (`ScaledBackwardAndAccumulate` di `internal/forward/forward.go`):** Memakai faktor skala $c_{t+1}$ dari lintasan forward untuk menghitung $\beta_t$ dalam satu sapuan mundur tanpa alokasi memori.
7. **Posterior keadaan & transisi harapan (`ScaledBackwardAndAccumulate` di `internal/forward/forward.go`):** Menghitung $\gamma_t(i)$ dan $\xi_t(i, j)$ dengan konsistensi $\sum_j \xi_t(i, j) = \gamma_t(i)$ hingga `1,898e-14` (`A5`).
8. **Pembaruan langkah M Baum–Welch (`MStep` di `internal/em/em.go`):** Memaksimumkan nilai harapan log-likelihood lengkap (*auxiliary Q-function*) secara tertutup untuk $\pi$, $A$, dan $B$.
9. **Monotonitas EM & konvergensi titik tetap (`RunBaumWelch` di `internal/em/em.go`):** Menjamin kenaikan $\Delta \log L \ge -10^{-9}$ di setiap iterasi (`H1 = 0` pelanggaran) hingga kestasioneran `9,263e-10` (`A7`).
10. **Inisialisasi acak Dirichlet(3) multi-mulai (`InitRandomDirichlet3` di `internal/em/em.go`):** Menjalankan `4` mulai-ulang per dataset guna menghindari jebakan titik pelana simetris atau optimum lokal buruk (`H2 = 98,73%`).
11. **Pengukuran jebakan optimum lokal (`evalCell` di `internal/grid/grid.go`):** Mengukur `frac_best` dan membuktikan bahwa pemisahan emisi lemah lebih rentan terhadap optimum lokal dibanding pemisahan kuat (`H7 = 11/12`).
12. **Dekode Viterbi ruang log (`Decode` di `internal/viterbi/viterbi.go`):** Mencari lintasan keadaan tersembunyi tunggal paling mungkin $\arg\max_Z P(X, Z \mid \theta)$ dengan pemecah seri indeks terkecil, terverifikasi terhadap enumerasi (`A3 = 3,553e-15`).
13. **Batas atas log-likelihood marginal atas Viterbi (`EvaluateAll` `H3` di `internal/eval/eval.go`):** Membuktikan bahwa skor lintasan terbaik tunggal $\max_Z \ln P(X, Z)$ selalu $\le \ln \sum_Z P(X, Z)$ di seluruh `936` dataset (`0` pelanggaran).
14. **Invarian permutasi label keadaan (`SwapStates` di `internal/hmm/hmm.go`):** Pertukaran keadaan $0 \leftrightarrow 1$ meninggalkan $\log L$ invarian hingga `1,705e-13` (`H8`).
15. **Pelurusan label sebelum pengukuran galat (`AlignAndErrA` di `internal/hmm/hmm.go`):** Mengatasi simetri pertukaran label dengan syarat $B_{00} \ge B_{10}$ sebelum mengukur `err_A`.
16. **Konsistensi panjang sampel pemulihan transisi (`EvaluateAll` `H4` di `internal/eval/eval.go`):** Peningkatan panjang deret dari $T=100$ ke $T=400$ menurunkan `err_A` di seluruh `12/12` kombinasi $(\rho, \text{sep})$.
17. **Efek persistensi terhadap kecepatan EM (`EvaluateAll` `H5` di `internal/eval/eval.go`):** Persistensi tinggi ($\rho = 0,97$) menghasilkan blok keadaan panjang dan sinyal transisi tajam sehingga `iters_best` jauh lebih kecil daripada $\rho = 0,6$ (`0` pelanggaran).
18. **MLE tertutup multinomial $K = 1$ (`K1ClosedFormMLE` di `internal/bic/bic.go`):** Memberikan model nol bebas ketergantungan temporal; satu langkah EM pada $K=1$ cocok hingga `4,974e-13` (`A6`).
19. **Kriteria Informasi Bayesian untuk pemilihan jumlah keadaan (`Compute` & `SelectModel` di `internal/bic/bic.go`):** Menimbang kecocokan $-2\log L$ terhadap penalti kompleksitas $d \ln T$ ($d=7$ vs $d=2$), memilih $K=2$ pada `98,61%` kasus $\rho \ge 0,9, T=400$ (`H6`).
20. **Batas identifiabilitas rezim tersembunyi (`EvaluateAll` `H10` di `internal/eval/eval.go`):** Pada $\rho = 0,6$, emisi `lemah`, dan $T = 400$, sinyal Markov terlalu lemah untuk mengatasi penalti BIC $5 \ln(400)$ sehingga `0/24` memilih $K=2$.
21. **Kontrol negatif plasebo deret iid (`GenerateIIDSequence` & `H9` di `internal/eval/eval.go`):** Pada `72` dataset iid tanpa struktur laten, BIC memilih $K=1$ pada `100%` kasus (`H9`), membuktikan penalti kompleksitas efektif menolak overfitting.
22. **Varians asimtotik rantai Markov & paritas deterministik (`runAnchors` `A8` & `ComputeGridChecksum` di `internal/grid/grid.go`):** Memperhitungkan autokorelasi $\lambda = 2\rho - 1$ pada uji frekuensi stasioner (`A8 = 1,3112`) serta menjaga `grid_checksum_fnv1a` identik lintas pengurutan sel (`A10`) dan jumlah worker (`K14`).

## 10. Deviasi dan Pencarian Keunikan

- **Pencarian keunikan:** `git grep -ilE "baum|welch|hmm|hidden markov|forward.backward|viterbi|em algorithm|model markov tersembunyi" -- docs projects` menemukan `day002c` (Python, HMM kontinu 2-rezim Gaussian); `day023d` berbeda karena mengimplementasikan HMM **diskret** ($K=2, M=3$) dalam Go stdlib murni dengan pemilihan model BIC dan batas identifiabilitas.
- **Perbaikan varians asimtotik `A8`:** Implementasi awal `A8` memakai galat baku binomial iid $\sqrt{p(1-p)/T}$ sehingga $T=20.000$ dari HMM berpersistensi $\rho=0,9$ memberi $z = 3,104 > 2,6901$. Memasukkan faktor autokorelasi eksak rantai Markov $\sigma_m^2 = \mu_m(1-\mu_m) + \frac{1}{2}(B_{0m}-B_{1m})^2 \frac{\lambda}{1-\lambda}$ ($\lambda = 2\rho - 1$) menurunkan $z$ ke `1,3112 <= 2,6901`.
- **Label `method` jangkar & kunci `criteria_summary`:** Seluruh `A1`–`A10` memakai `independent_method` atau `exact`, dan `criteria_summary` menormalisasi spasi ke garis bawah (`belum_tercapai`) sesuai skema `check_project_standard.py`.

## 11. Tautan & Reproduksibilitas

- **Kode:** [projects/go/day023d_dougong_baumwelch/README.md](../../projects/go/day023d_dougong_baumwelch/README.md) · [SPEC.md](../../projects/go/day023d_dougong_baumwelch/SPEC.md) · [selftest_test.go](../../projects/go/day023d_dougong_baumwelch/selftest_test.go)
- **Keluaran:** [outputs/day023d/results.json](../../outputs/day023d/results.json) · [cells.csv.gz](../../outputs/day023d/cells.csv.gz) · [datasets.csv.gz](../../outputs/day023d/datasets.csv.gz)
