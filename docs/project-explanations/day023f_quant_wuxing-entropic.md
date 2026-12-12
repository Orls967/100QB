# Penjelasan Proyek `day023f` — Wuxing (Q49: Ukuran Risiko Entropik, Dual KL, & Sensitivitas Ekor Berat)

## 1. Ringkasan Eksekutif

**Wuxing** (lima fase yang saling menaikkan dan menahan: keseimbangan lewat penimbang eksponensial) menyelidiki ukuran risiko konveks **entropik** $\rho_\theta(L) = \frac{1}{\theta} \ln \mathbb{E}[e^{\theta L}]$ untuk parameter penghindaran risiko $\theta > 0$. Tidak seperti varians atau $\text{CVaR}$, $\rho_\theta$ merupakan fungsi pembangkit kumulan ternormalisasi yang bersifat aditif untuk risiko independen, diapit oleh ekspektasi $\mathbb{E}[L]$ dan batas atas esensial $\operatorname{ess\,sup} L$, serta memiliki representasi dual variasional Donsker–Varadhan $\max_Q \{ \mathbb{E}_Q[L] - \text{KL}(Q\|P)/\theta \}$.

Seluruh **`756` sel** (`408` sel dasar, `336` sel aditivitas konvolusi independen, `9` sel penyeberangan $\text{CVaR}_\alpha$ Gaussian, dan `3` sel ekor berat $t_3$ terpotong) diselesaikan secara deterministik. Hasil penuh mencapai **`14/14` kriteria tercapai**, **`10/10` jangkar tercapai**, **`10/10` hipotesis tercapai**, `spec_sha256 = fa35ed65508131f879e23a578a0f72622a9efd88971e00ff27ee745f4fe32e75`, `grid_checksum_fnv1a = 8a309e4c76dd228d`, waktu eksekusi **`3,190` detik** (`workers = 2`), puncak memori **`12,56` MB**, dan paritas worker `1/2/4/8` (`worker_parity_checksum = b1c7f6ec9eb3b8c8`).

## 2. Latar Belakang & Pertanyaan Tunggal

- **Pertanyaan tunggal:** *untuk kerugian $L$ dan ukuran risiko entropik $\rho_\theta(L) = \frac{1}{\theta} \ln \mathbb{E}[e^{\theta L}]$, apakah $\rho_\theta$ berada di antara $\mathbb{E}[L]$ dan batas atas esensial, naik dalam $\theta$, aditif untuk risiko independen, sama dengan nilai maksimum dual $\max_Q \{ \mathbb{E}_Q[L] - \text{KL}(Q\|P)/\theta \}$ yang dicapai oleh distribusi miring $Q^* \propto e^{\theta L} P$, dan seberapa sensitif terhadap pemotongan ekor ketika momen eksponensial tak terbatas?*
- **Konteks arsip:** Pencarian keunikan (`git grep -ilE "entropic|entropik|donsker|exponential utility|cgf|cumulant|cvar|expected shortfall|kl divergence" -- docs projects`) menemukan proyek $\text{VaR}/\text{ES}$ (`day003d`) dan LMSR (`day022k`), tanpa proyek ukuran risiko entropik $\rho_\theta$, aditivitas kumulan, maupun penyeberangan $\text{CVaR}$ sebelumnya.

## 3. Spesifikasi Model & Rumus Terkunci (`SPEC.md`)

- **Evaluasi stabil (`entropic.Eval`):** menggeser eksponen dengan $m^* = \max_i(\theta x_i)$, $\rho_\theta(L) = \frac{1}{\theta}(m^* + \ln \sum_i w_i e^{\theta x_i - m^*})$.
- **Dual Donsker–Varadhan (`dual.EvalOptimal`, `dual.RandomDualMax`):** ukuran miring eksponensial $Q^*_i = w_i e^{\theta x_i}/M$ memaksimumkan $\mathbb{E}_Q[L] - \text{KL}(Q\|P)/\theta$ dan mengungguli `500` distribusi $Q$ acak.
- **Kuadratur (`quad.BuildMeasure`):** Simpson komposit `4.001` simpul pada rentang pendukung miring hingga $10^{-14}$ (koordinat $u = \sqrt{x}$ untuk Gamma agar simpul padat dekat nol), bobot dinormalisasi.
- **Konvolusi independen (`additive.EvalPairConvolution`):** jumlah ukur produk $2\text{D}$ atas `801` simpul per distribusi dibandingkan terhadap $\rho_\theta(L_1) + \rho_\theta(L_2)$.
- **Penyeberangan CVaR (`cvar.SolveGaussianThetaStar`, `cvar.NumericalFromSorted`):** akar bisection $\rho_\theta = \text{CVaR}_\alpha$ dibandingkan dengan $\theta^* = 2\,\text{CVaR}_\alpha/\sigma^2$.

## 4. Desain Grid & Arsitektur Kode

- **Grid (`756` sel):** `17` distribusi (Gaussian $\sigma \in \{0,5; 1; 2\}$, Gamma $k \in \{1, 2, 4\}$, Seragam $c \in \{1, 2, 4\}$, Bernoulli $a=5, p \in \{0,01; 0,05; 0,1; 0,3\}$, Konstan $c=3$, dan $t_3$ terpotong $B \in \{10, 20, 40\}$) $\times$ `24` $\theta$ (`408` sel dasar); `28` pasangan $\times$ `12` $\theta$ (`336` sel aditivitas); `9` sel CVaR Gaussian; dan `3` sel ekor berat $t_3$ di $\theta=0,5$.
- **Paket Go (`go 1.27.4`, 0 dependensi eksternal):** `internal/rng`, `internal/dist`, `internal/quad`, `internal/entropic`, `internal/dual`, `internal/cvar`, `internal/additive`, `internal/grid`, `internal/eval`, `internal/ioout`, dan `cmd/wuxing`.

## 5. Verifikasi Jangkar, Hipotesis, & Peta Hasil Unik Q49

### Jangkar `A1`–`A10` & Hipotesis `H1`–`H10`

- **Jangkar (`10/10` `tercapai`):** `A1` (`max_ratio = 0,0146 <= 1,0`: `bern = 1,459e-14`, `gauss = 1,616e-13`, `unif = 5,639e-12`, `gamma = 2,679e-11`), `A2 = 6,051e-13 <= 1e-12`, `A3 = 8,059e-9 <= 1e-7`, `A4 = 1,243e-13 <= 1e-9`, `A5 = 1,210e-7 <= 1e-6`, `A6 = 8,080e-7 <= 1e-6`, `A7 = 4,075e-14 <= 1e-12`, `A8 = 0 <= 1e-12`, `A9 = 2,102 <= 2,498`, `A10 = 0`.
- **Hipotesis (`10/10` `tercapai`):** `H1 = 0` pelanggaran pengapit; `H2 = 0` pelanggaran monotonitas $\theta$; `H3 = 0` pelanggaran konveksitas kumulan; `H4 = 0` pelanggaran aditivitas (`max_err = 1,116e-8 <= 1e-7`); `H5 = 0` pelanggaran dual (`max_gap = 1,243e-13`); `H6 = 0` pelanggaran skala (`max_err = 0`); `H7 = 0` pelanggaran penyeberangan CVaR; `H8` rasio $\rho(40)/\rho(10) = 19,37 >= 5$; `H9 = 0` (`PLB_CONSTANT`); `H10 = 0` (batas Bernoulli).

### Peta Penyeberangan CVaR Gaussian ($\theta^*$) & Sensitivitas Ekor $t_3$ ($\theta = 0,5$)

| $\sigma$ | $\alpha$ | `cvar_closed` | `cvar_num` | $\theta^*$ (bisection) | $\theta^* = 2\,\text{CVaR}/\sigma^2$ |
|---:|---:|---:|---:|---:|---:|
| `0,5` | `0,90` | `0,8775` | `0,8775` | `7,0199` | `7,0199` |
| `0,5` | `0,95` | `1,0314` | `1,0314` | `8,2509` | `8,2509` |
| `0,5` | `0,99` | `1,3326` | `1,3326` | `10,6609` | `10,6609` |
| `1,0` | `0,90` | `1,7550` | `1,7550` | `3,5100` | `3,5100` |
| `1,0` | `0,95` | `2,0627` | `2,0627` | `4,1254` | `4,1254` |
| `1,0` | `0,99` | `2,6652` | `2,6652` | `5,3304` | `5,3304` |
| `2,0` | `0,90` | `3,5100` | `3,5100` | `1,7550` | `1,7550` |
| `2,0` | `0,95` | `4,1254` | `4,1254` | `2,0627` | `2,0627` |
| `2,0` | `0,99` | `5,3304` | `5,3304` | `2,6652` | `2,6652` |

- **Sensitivitas ekor berat ($t_3$ terpotong di $[-B, B]$, $\theta = 0,5$):** $\rho_{0,5}(B=10) = 0,7613$, $\rho_{0,5}(B=20) = 2,2072$, dan $\rho_{0,5}(B=40) = 14,7461$ (melonjak `19,37×` akibat divergensinya $\mathbb{E}[e^{\theta L}]$ untuk distribusi ekor kuasa saat $B \to \infty$).

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Risiko entropik numerik cocok dengan seluruh `14` distribusi berbentuk tertutup (`A1`), memenuhi representasi dual KL hingga `1,243e-13` (`A4`), memenuhi aditivitas independen hingga `1,116e-8` (`H4`), dan skala homogenitas `0` galat (`H6`).
- **ASUMSI:** Kerugian statis satu periode berdistribusi diketahui tanpa ketidakpastian parameter, kuadratur Simpson `4.001` simpul pada rentang miring `1e-14`, dan pemotongan $[-B, B]$ untuk $t_3$ agar momen eksponensial ada (`data_source = "synthetic"`, `seed = 2026121249`).
- **HASIL:** `excess = rho - mean_loss` tumbuh monoton dan konveks dalam $\theta$; distribusi terbatas (Seragam, Bernoulli) dibatasi oleh $\operatorname{ess\,sup} L$, sementara Gaussian menembus $\text{CVaR}_\alpha$ tepat pada $\theta^* = 2\,\text{CVaR}_\alpha/\sigma^2$; pada distribusi ekor berat ($t_3$), nilai risiko entropik sangat sensitif terhadap batas pemotongan ekor (`19,37×` antara $B=10$ dan $B=40$).
- **BATAS MODEL:** Tidak terdefinisi ($\rho_\theta = +\infty$) pada distribusi berekor berat tak terpotong ($\mathbb{E}[e^{\theta L}] = \infty$) maupun Gamma dengan $\theta \ge 1$, serta tidak menangkap ketergantungan portofolio non-independen tanpa pemodelan bersama.

## 7. Ringkasan 14 Kriteria (`K01`–`K14`)

| ID | Status | Nilai Terukur Utama (`outputs/day023f/results.json`) | Ambang SPEC |
|---|---|---|---|
| `K01` | `tercapai` | `cells=756`, `cells_gz=15238`, `additive_gz=6783`, `0` NaN | `756` sel, `gz<=8MiB`, `0` NaN |
| `K02` | `tercapai` | `A1_ratio=0,0146`, `A2=6,051e-13` | `A1_ratio<=1,0`, `A2<=1e-12` |
| `K03` | `tercapai` | `A3=8,059e-9` | `A3<=1e-7` |
| `K04` | `tercapai` | `A4=1,243e-13`, `A6=8,080e-7` | `A4<=1e-9`, `A6<=1e-6` |
| `K05` | `tercapai` | `A5=1,210e-7` | `A5<=1e-6` |
| `K06` | `tercapai` | `A7=4,075e-14`, `A8=0` | `A7<=1e-12`, `A8<=1e-12` |
| `K07` | `tercapai` | `A9_max_z=2,1023`, `A10=0` | `A9<=2,4977`, `A10==0` |
| `K08` | `tercapai` | `H1_viol=0`, `H2_viol=0`, `H3_viol=0` | `H1==0`, `H2==0`, `H3==0` |
| `K09` | `tercapai` | `H4_viol=0` (`max_err=1,116e-8`), `H6_viol=0` | `H4==0`, `H6==0` |
| `K10` | `tercapai` | `H5_viol=0`, `H10_viol=0` | `H5==0`, `H10==0` |
| `K11` | `tercapai` | `H7_viol=0`, `H8_ratio_40_10=19,3691` (`passed=true`) | `H7==0`, `H8 true` |
| `K12` | `tercapai` | `cells=756`, `H9_viol=0`, `main_claim_failed=false` | `756` sel, `H9==0` & tanpa gagal `(a)–(d)` |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_count=0` | detektor 3-probe aktif & `0` `hampa` |
| `K14` | `tercapai` | `worker_1_vs_4_parity=true` (`b1c7f6ec9eb3b8c8`), `spec_sha_match=true` | paritas worker & `spec_sha256` cocok |

## 8. Determinisme, Paritas Worker, dan Kinerja

- **Determinisme 2× full run (`--workers 2`):** `3,190 s` (`11,55 MB`) & `3,190 s` (`12,56 MB`), `grid_checksum_fnv1a = 8a309e4c76dd228d`, `cmp -s` pada `.csv.gz` dan JSON non-runtime **identik bit-demi-bit**.
- **Paritas worker (`1/2/4/8`):** `b1c7f6ec9eb3b8c8` identik di `--check-parity` maupun `K14` in-run.
- **Pengujian:** `go vet ./...` bersih, `go test -count=1 ./...` (`0,669 s`), `go test -race -count=1 ./...` (`4,685 s`), `/tmp/wuxing_test` (`0,637 s`).
- **Volume:** `logic_lines_total = 1803` (`136` catalog + `1667` non-catalog), `theory_items_total = theory_items_unique = 22`.

## 9. Landasan Teori dan Pemetaan Fungsi (22 Butir Unik Q49/Risiko Entropik)

1. **Definisi ukuran risiko entropik (`Eval` di `internal/entropic/entropic.go`):** Mendefinisikan $\rho_\theta(L) = \frac{1}{\theta}\ln \mathbb{E}[e^{\theta L}]$ sebagai ekspektasi kepastian utilitas eksponensial.
2. **Stabilitas *log-sum-exp* tergeser (`Eval` di `internal/entropic/entropic.go`):** Menggeser eksponen sebesar $m^* = \max_i(\theta x_i)$ agar bebas *overflow* saat $\theta x_i$ besar, terverifikasi terhadap penjumlahan naif (`A2 = 6,051e-13`).
3. **Bentuk tertutup Gaussian (`ClosedFormRho` di `internal/dist/dist.go`):** Untuk $N(0, \sigma^2)$, $\rho_\theta = \frac{1}{2}\theta\sigma^2$ cocok hingga `1,616e-13` (`A1`).
4. **Bentuk tertutup Gamma (`ClosedFormRho` di `internal/dist/dist.go`):** Untuk $\text{Gamma}(k, 1)$ dengan $\theta < 1$, $\rho_\theta = -(k/\theta)\ln(1-\theta)$ cocok hingga `2,679e-11`.
5. **Bentuk tertutup Seragam dan Bernoulli (`ClosedFormRho` di `internal/dist/dist.go`):** Mengevaluasi CGF eksak dengan `math.Expm1` dan penjaga *overflow* saat $\theta c > 50$.
6. **Kuadratur terkecondong pada koordinat akar untuk Gamma (`BuildMeasure` di `internal/quad/quad.go`):** Memakai rentang miring $10^{-14}$ dan transformasi $u = \sqrt{x}$ untuk Gamma sehingga galat konvolusi turun ke `8,059e-9` (`A3`).
7. **Pengapit ekspektasi dan batas esensial (`EvaluateAll` `H1` di `internal/eval/eval.go`):** Menjamin $\mathbb{E}[L] \le \rho_\theta(L) \le \operatorname{ess\,sup} L$ (ketidaksamaan Jensen `A8` dan batas atas suport).
8. **Monotonitas terhadap penghindaran risiko $\theta$ (`EvaluateAll` `H2` di `internal/eval/eval.go`):** $\rho_\theta$ naik monoton dalam $\theta$ (`0` pelanggaran di `17` distribusi).
9. **Konveksitas fungsi pembangkit kumulan (`EvaluateAll` `H3` di `internal/eval/eval.go`):** Fungsi $\Lambda(\theta) = \theta\rho_\theta(L) = \ln \mathbb{E}[e^{\theta L}]$ bersifat konveks dalam $\theta$.
10. **Identitas turunan kumulan / ukuran miring (`EvaluateAll` `A6` di `internal/eval/eval.go`):** Turunan $\frac{d}{d\theta}(\theta\rho_\theta)$ sama dengan ekspektasi di bawah distribusi miring $\mathbb{E}_{Q^*}[L]$ hingga `8,080e-7`.
11. **Representasi dual Donsker–Varadhan (`EvalOptimal` di `internal/dual/dual.go`):** Mengonfirmasi kesamaan $\rho_\theta(L) = \mathbb{E}_{Q^*}[L] - \text{KL}(Q^*\|P)/\theta$ hingga `1,243e-13` (`A4`).
12. **Optimalitas variasi terhadap ukuran acak (`RandomDualMax` di `internal/dual/dual.go`):** Membuktikan tak ada distribusi $Q$ acak dari `500` tarikan yang melampaui $\rho_\theta$ (`H5`).
13. **Aditivitas independen (`EvalPairConvolution` di `internal/additive/additive.go`):** Mengonfirmasi secara numerik melalui konvolusi $2\text{D}$ bahwa $\rho_\theta(L_1 + L_2) = \rho_\theta(L_1) + \rho_\theta(L_2)$ hingga `1,116e-8` (`H4`).
14. **Invarian skala homogenitas kuasi (`EvaluateAll` `H6` di `internal/eval/eval.go`):** Memvalidasi identitas penskalaan $\rho_\theta(cL) = c\,\rho_{c\theta}(L)$ untuk $c \in \{0,5; 2\}$ (`0` pelanggaran).
15. **Asimtotika batas atas Bernoulli (`EvaluateAll` `H10` di `internal/eval/eval.go`):** Menunjukkan $a + \frac{\ln p}{\theta} \le \rho_\theta \le a$ serta jarak $a - \rho_\theta$ menyusut menuju nol seiring $\theta \to \infty$.
16. **Rumus tertutup CVaR Gaussian (`GaussianClosedForm` di `internal/cvar/cvar.go`):** Mengevaluasi $\text{CVaR}_\alpha = \sigma \phi(z_\alpha)/(1-\alpha)$ sebagai pembanding koheren bebas eksponensial.
17. **Integrasi ekor numerik trapesium (`NumericalFromSorted` di `internal/cvar/cvar.go`):** Menghindari osilasi bobot Simpson `[4,2]` di batas $\text{VaR}_\alpha$ sehingga `A5 = 1,210e-7 <= 1e-6`.
18. **Titik penyeberangan CVaR Gaussian (`SolveGaussianThetaStar` di `internal/cvar/cvar.go`):** Menentukan $\theta^* = 2\,\text{CVaR}_\alpha/\sigma^2$ lewat bisection hingga `1e-9` dan menunjukkan kenaikan dalam $\alpha$ (`H7`).
19. **Ketakberhinggaan momen eksponensial & pemotongan $t_3$ (`EvaluateAll` `H8` di `internal/eval/eval.go`):** Pada $t$-Student ($\nu=3$), $\rho_{0,5}$ meledak `19,37×` saat batas potong naik dari $B=10$ ke $B=40$.
20. **Kontrol plasebo kerugian deterministik (`EvaluateAll` `H9` di `internal/eval/eval.go`):** Kerugian konstan $c=3$ memberi $\rho_\theta = 3$ dan `excess = 0` untuk seluruh $\theta$.
21. **Konservasi probabilitas dan penjagaan NaN (`BuildMeasure` di `internal/quad/quad.go`):** Menjaga bobot nonnegatif berjumlah `1` hingga `4,075e-14` (`A7`).
22. **Invarian urutan dan paritas deterministik (`RunGrid` & `ComputeGridChecksum` di `internal/grid/grid.go`):** Menjamin `grid_checksum_fnv1a` identik di bawah pengacakan sel (`A10`) dan `1/2/4/8` worker (`K14`).

## 10. Deviasi dan Pencarian Keunikan

- **Pencarian keunikan:** `git grep -ilE "entropic|entropik|donsker|exponential utility|cgf|cumulant|cvar|expected shortfall|kl divergence" -- docs projects` menemukan proyek VaR/ES (`day003d`) dan LMSR (`day022k`); tidak ada proyek ukuran risiko entropik sebelumnya.
- **Grid $\theta$ untuk Gaussian $\sigma = 2$:** Sesuai instruksi batas $\theta \le 3$, dipakai `24` titik menaik ketat pada $[0,01; 3,0]$ yang dikunci di `SPEC.md`.
- **Perbaikan resolusi numerik saat pengembangan:** `BuildMeasure` memakai $u = \sqrt{x}$ untuk Gamma, `additive.ConvNodes = 801`, dan `CVarCross` memakai grid trapesium `32.001` simpul agar `A3`, `H4`, dan `A5` memenuhi toleransi `SPEC.md`.

## 11. Tautan & Reproduksibilitas

- **Kode:** [projects/go/day023f_wuxing_entropic/README.md](../../projects/go/day023f_wuxing_entropic/README.md) · [SPEC.md](../../projects/go/day023f_wuxing_entropic/SPEC.md) · [selftest_test.go](../../projects/go/day023f_wuxing_entropic/selftest_test.go)
- **Keluaran:** [outputs/day023f/results.json](../../outputs/day023f/results.json) · [cells.csv.gz](../../outputs/day023f/cells.csv.gz) · [additive.csv.gz](../../outputs/day023f/additive.csv.gz)
