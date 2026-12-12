# Pnyx (`day023a`, Q31): Lelang Harga Pertama, Ekuilibrium Bayes–Nash Tertutup, dan Kegagalan Konvergensi Dinamika Respons Terbaik

## 1. Identitas Proyek dan Ringkasan Eksekutif

- **Kode sesi & proyek:** `day023a` — **Pnyx** (`projects/go/day023a_pnyx_bidding`), konsep **Q31**, jenis **quant** skala penuh.
- **Bahasa & lingkungan:** Go `1.22+` (`go1.27.4`, arsitektur `arm64`, standard library murni, `0` baris `require` eksternal).
- **Kunci spesifikasi (`SPEC.md`):** `spec_sha256 = 9cb212dfbc61d085694c4f98f938a40bdf35cd0e605c2202e0876c6c8313d303`, `seed = 2026121231`, `data_source = "synthetic"`.
- **Skala eksperimen:** `896` sel (`8 × 4 × 7 × 2 × 2`) × `3` titik awal (`S0` seragam, `S1`/`S2` acak Dirichlet(1)) = `2.688` run dinamika (`1.500` ronde per run), `10` jangkar (`A1`–`A10`), `10` hipotesis (`H1`–`H10`), dan `14` kriteria (`K01`–`K14`).
- **Ringkasan hasil (`outputs/day023a/results.json`):** `11/14` kriteria `tercapai`, `3/14` `belum tercapai` (`K06`, `K10`, `K12`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar `tercapai`; syarat gagal `(b)` (`b_small_damping_failed = true` karena `H1 = 0,8620 < 0,95` di rezim $n \cdot \alpha \ge 15$) terpicu jujur dan dilaporkan apa adanya pada `K12`.

## 2. Masalah dan Pertanyaan Tunggal

Dalam lelang tertutup harga pertama dengan $n$ penawar simetris berdistribusi nilai privat independen $F(v) = v^\alpha$ pada $[0, 1]$, teori mekanisme klasik memprediksi penawaran teduh (*bid shading*) linier $b(v) = \kappa v$ dengan $\kappa = \frac{(n-1)\alpha}{(n-1)\alpha + 1}$ serta kesetaraan pendapatan dengan lelang Vickrey harga kedua. Namun dalam praktik komputasional maupun pembelajaran iteratif pada kisi diskret nilai dan tawaran, dinamika respons terbaik (*best-response dynamics*) sering mengalami siklus batas apabila tidak diredam atau apabila kompetisi ekstrem ($n \cdot \alpha$ besar) memampatkan massa probabilitas di ujung atas $[0, 1]$. Pertanyaan tunggal yang dijawab:

> *Pada lelang harga pertama dengan $n$ penawar simetris bernilai independen $F(v) = v^\alpha$ di $[0, 1]$, apakah strategi $b(v) = \kappa v$ dengan $\kappa = \frac{(n-1)\alpha}{(n-1)\alpha + 1}$ adalah ekuilibrium Bayes–Nash dengan pendapatan sama dengan lelang harga kedua, dan seberapa sering dinamika respons terbaik yang diredam dengan faktor $\lambda$ konvergen ke strategi itu pada versi diskret (nilai dan tawaran pada kisi), dibandingkan gagal menetap (berosilasi) pada $\lambda$ besar?*

## 3. Arsitektur Kode dan Fungsi Utama

Seluruh kode produksi berada di `projects/go/day023a_pnyx_bidding/` (`logic_lines_total = 1.997`, `catalog = 48`, `non_catalog = 1.949`):

- `internal/rng/rng.go`: `SplitMix64`, `Xoshiro256PP`, `SeedFrom3`, `Float64`, `Exp1`, `Intn`, `MulNoFMA` (`//go:noinline`), `FNV1aUpdate`, `FormatFloatDet`, `InvNormCDF`.
- `internal/values/values.go`: `CDF`, `PDF`, `BuildValueGrid`, `BuildBidGrid`.
- `internal/winprob/winprob.go`: `PrecomputeBinomDiv`, `WinProbSum` (rumus jumlah binomial bebas pelenyapan), `WinProbPowerDiff` (rumus selisih pangkat independen untuk `A2`).
- `internal/bne/bne.go`: `Kappa`, `BidClosed`, `ExpectedV1Closed`, `ExpectedV2Closed`, `ExpectedPayoffClosed`, `GoldenSectionBestBid`, `QuadSimpsonV1`, `QuadSimpsonV2`, `QuadSimpsonPayoff`.
- `internal/diagnose/diagnose.go`: `MeanBids`, `StrategyError`, `OscillationSD`, `IsConverged`, `MonotoneFraction`, `SellerRevenue`.
- `internal/dynamics/dynamics.go`: `NewScratch` (alokasi nol di loop panas), `InitUniform`, `InitDirichlet1`, `ComputeOpponentBidDist`, `BestResponseForRow`, `StepDamped`, `RunTrajectory`.
- `internal/grid/grid.go`: `BuildFullSpecs` (`896` sel dengan ID kanonik `N%02d_A%d_L%d_V%02d_B%02d`), `BuildMiniSpecs`, `RunSingleCell`, `RunGrid` (pembagian strided statis + pengurutan kanonik ID), `ComputeGridChecksum`.
- `internal/eval/eval.go`: `EvaluateCriterion`, `CheckVacuous`, `EvaluateAll` (`A1`–`A10`, `H1`–`H10`, `K01`–`K14`, paritas worker `1` vs `4` in-run, detektor `hampa` 3-probe), `ComputeSpecSHA256`, `CountLogicLines`.
- `internal/ioout/ioout.go`, `cmd/pnyx/main.go`, `selftest_test.go` (`1` fungsi tes `TestPnyxSelftest`).

## 4. Hasil Jangkar `A1`–`A10` dan Hipotesis `H1`–`H10`

### Jangkar (`10/10` `tercapai`)

| ID | Deskripsi | `estimate` / `abs_error` | `tolerance` | `method` | Status |
|---|---|---:|---:|---|---|
| `A1` | $\kappa v$ tertutup vs pencarian emas atas $(v-b)F(b/\kappa)^{n-1}$ di $[0, \kappa]$ | `4,912e-9` | `1e-8` | `independent_method` | `tercapai` |
| `A2` | Peluang menang seri: rumus jumlah binomial vs selisih pangkat (`1.000` distribusi) | `3,331e-13` | `1e-12` | `independent_method` | `tercapai` |
| `A3` | Massa nilai diskret berjumlah `1` & cocok dengan $F$ pada batas kisi | `3,331e-16` | `1e-14` | `exact` | `tercapai` |
| `A4` | Kesetaraan pendapatan $\kappa n\alpha/(n\alpha+1)$ vs Simpson `4.000` $\mathbb{E}[V_{(2)}]$ (`32` `(n, α)`) | `1,248e-11` | `1e-9` | `independent_method` | `tercapai` |
| `A5` | $\mathbb{E}[V_{(1)}] = n\alpha/(n\alpha+1)$ vs kuadratur Simpson `4.000` | `2,271e-12` | `1e-9` | `independent_method` | `tercapai` |
| `A6` | Pembayaran harapan BNE $(1-\kappa) v F(v)^{n-1}$ vs integral Simpson `4.000` | `8,803e-14` | `1e-9` | `independent_method` | `tercapai` |
| `A7` | Konservasi massa $\lvert \sum_k \sigma[j][k] - 1 \rvert \le 10^{-12}$ & $\sigma \ge 0$ (`2.688` run) | `4,885e-15` | `1e-12` | `exact` | `tercapai` |
| `A8` | Pemecah seri deterministik identik + seri sintetis memilih indeks $k$ terkecil | `0` | `0` | `exact` | `tercapai` |
| `A9` | PRNG vektor tetap, `MulNoFMA`, Dirichlet(1) mean/var (`m_A = 6`, `z_crit_A = 2,6383`) | `2,3248` | `2,6383` | `exact` | `tercapai` |
| `A10` | `PLB_ORDER`: urutan pemrosesan sel diacak memberi `grid_checksum_fnv1a` identik | `0` | `0` | `exact` | `tercapai` |

### Hipotesis (`8/10` `tercapai`, `2/10` `belum tercapai`)

- **`H1` (`belum tercapai`):** Pada $\lambda = 0,02$, tepat `331/384 = 0,8620 < 0,95` run berstatus `converged`. Seluruh `240/240` (`100%`) run dengan $n \cdot \alpha < 15$ menetap mulus (`err_final ≈ 0,0026–0,0058`, `osc <= 0,0004`), sedangkan seluruh `53` run gagal terkonsentrasi di rezim kompetisi ekstrem $n \cdot \alpha \ge 15$ (`n = 8, α >= 2`; `n = 10, α >= 2`; `n = 15, α >= 1`), di mana kurva peluang menang $F(v)^{n-1} = v^{(n-1)\alpha}$ sangat datar di dekat nol ($0,5^{42} \approx 2,3\times 10^{-13}$) dan terlampau curam di dekat $1$ untuk kisi tawaran $B \in \{40, 80\}$, menimbulkan siklus batas berosilasi (`osc = 0,0010–0,0116`, `err_final` hingga `0,132`).
- **`H2` (`tercapai`):** Tanpa peredam ($\lambda = 1$, $n \ge 3$), `308/336 = 0,9167 >= 0,70` run berosilasi dengan `osc >= 1e-3`.
- **`H3` (`tercapai`):** `381/384 = 0,9922 >= 0,90` kelompok memenuhi `err_final(λ=1) >= err_final(λ=0,02)`.
- **`H4` (`tercapai`):** Pada $\lambda = 0,02$, `176/192 = 0,9167 >= 0,80` kelompok memenuhi `err_final(B=80) < err_final(B=40)`.
- **`H5` (`tercapai`):** Kesetaraan pendapatan eksak terpenuhi di seluruh `32` pasangan `(n, α)` dengan galat maksimum `1,248e-11 <= 1e-9`.
- **`H6` (`tercapai`):** Di antara `1.430` run `converged`, `1.401/1.430 = 0,9797 >= 0,95` memenuhi `rev_rel_err <= 0,05`.
- **`H7` (`tercapai`):** `0` pelanggaran; faktor peneduhan $\kappa$ naik tegas dalam $n$ dan $\alpha$.
- **`H8` (`tercapai`):** Di antara `1.430` run `converged`, `1.415/1.430 = 0,9895 >= 0,95` memenuhi `mono_frac >= 0,95`.
- **`H9` (`belum tercapai`):** Plasebo `PLB_N2A1` ($n = 2, \alpha = 1$) mencatat `26/84` pelanggaran (`max_err_final = 0,0792`). Pada $\lambda \le 0,05$, seluruh `36/36` run (`S0`, `S1`, `S2`) lulus (`max_err_final = 0,0074 <= 0,01`), dan dari titik awal seragam `S0`, seluruh `28/28` run termasuk $\lambda = 1$ lulus (`err_final = 0,0000` pada `V=20,B=40` & `V=40,B=80`, `0,00625` pada `V=20,B=80` & `V=40,B=40`). Seluruh `26` pelanggaran berasal dari titik awal acak Dirichlet `S1`/`S2` pada $\lambda \ge 0,10$, karena respons terbaik keras terhadap distribusi awal tak seragam membentuk siklus batas cobweb diskret.
- **`H10` (`tercapai`):** Pada `459` sel yang ketiga titik awalnya `converged`, `456/459 = 0,9935 >= 0,90` memenuhi `start_spread <= 0,01`.

## 5. Bagian Unik: Peta Kekonvergenan Menurut $\lambda$, $n$, dan $\alpha$ serta Pendapatan

### Ringkasan Dinamika per Faktor Peredam $\lambda$ (`384` run per $\lambda$, total `2.688` run)

| $\lambda$ | Run Konvergen | Fraksi Konvergen | Rata-rata `err_final` | Rata-rata `osc` | Rata-rata `rev_rel_err` |
|---:|---:|---:|---:|---:|---:|
| `0,01` | `327 / 384` | `85,16%` | `0,01475` | `0,00087` | `0,00389` |
| `0,02` | `331 / 384` | `86,20%` | `0,01461` | `0,00088` | `0,00415` |
| `0,05` | `326 / 384` | `84,90%` | `0,01492` | `0,00109` | `0,00534` |
| `0,10` | `256 / 384` | `66,67%` | `0,01625` | `0,00145` | `0,00783` |
| `0,20` | `131 / 384` | `34,11%` | `0,02380` | `0,00304` | `0,01946` |
| `0,50` | `22 / 384` | `5,73%` | `0,04960` | `0,00941` | `0,08930` |
| `1,00` | `37 / 384` | `9,64%` | `0,07657` | `0,01270` | `0,17171` |

### Cuplikan Peta $(n, \alpha)$: $\lambda = 0,02$ vs $\lambda = 1,00$ dan Kesetaraan Pendapatan

| $n$ | $\alpha$ | $\kappa$ | `rev_bne` | `err_final` ($\lambda=0,02$) | `osc` ($\lambda=0,02$) | `err_final` ($\lambda=1$) | `osc` ($\lambda=1$) | $\lambda_{\max}$ konv. penuh | `rev_rel_err` ($\lambda=0,02$) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `2` | `0,5` | `0,3333` | `0,1667` | `0,00576` | `0,00024` | `0,03834` | `0,01215` | `0,02` | `0,0300` |
| `2` | `1,0` | `0,5000` | `0,3333` | `0,00281` | `0,00013` | `0,04638` | `0,01187` | `0,05` | `0,0029` |
| `3` | `1,0` | `0,6667` | `0,5000` | `0,00347` | `0,00024` | `0,08327` | `0,02384` | `0,05` | `0,0034` |
| `4` | `1,0` | `0,7500` | `0,6000` | `0,00275` | `0,00030` | `0,07483` | `0,02023` | `0,05` | `0,0019` |
| `5` | `2,0` | `0,8889` | `0,8081` | `0,00402` | `0,00022` | `0,06004` | `0,01036` | `0,10` | `0,0033` |
| `6` | `3,0` | `0,9375` | `0,8882` | `0,01513` | `0,00043` | `0,06404` | `0,00411` | `0,02` | `0,0042` |
| `8` | `1,0` | `0,8750` | `0,7778` | `0,00295` | `0,00025` | `0,05443` | `0,01090` | `0,10` | `0,0018` |
| `8` | `3,0` | `0,9545` | `0,9164` | `0,04090` | `0,00221` | `0,11903` | `0,01234` | `0` | `0,0028` |
| `10` | `1,0` | `0,9000` | `0,8182` | `0,00353` | `0,00023` | `0,04598` | `0,00816` | `0,10` | `0,0018` |
| `10` | `3,0` | `0,9643` | `0,9332` | `0,06915` | `0,00386` | `0,16045` | `0,00900` | `0` | `0,0058` |
| `15` | `0,5` | `0,8750` | `0,7721` | `0,00335` | `0,00023` | `0,06345` | `0,01087` | `0,10` | `0,0019` |
| `15` | `3,0` | `0,9767` | `0,9555` | `0,12949` | `0,00806` | `0,24180` | `0,02431` | `0` | `0,0103` |

Menariknya, meski galat strategi `err_final` di $n = 15, \alpha = 3$ mencapai `0,129` (akibat penawar bernilai rendah yang nyaris tidak pernah menang), **pendapatan penjual** tetap hanya meleset `1,03%` dari $\text{rev}_{\text{BNE}} = 0,9555$ karena pendapatan didominasi oleh penawar bernilai tertinggi di dekat $1$!

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Pada lelang harga pertama nilai privat independen simetris dengan $F(v) = v^\alpha$, strategi linier $b(v) = \kappa v$ ($\kappa = \frac{(n-1)\alpha}{(n-1)\alpha + 1}$) memenuhi syarat orde pertama global, menghasilkan pendapatan identik dengan lelang harga kedua $\mathbb{E}[V_{(2)}] = \kappa \frac{n\alpha}{n\alpha + 1}$, dan memiliki pembayaran harapan interim $(1-\kappa)v F(v)^{n-1} = \int_0^v F(y)^{n-1}\,dy$.
- **ASUMSI:** Seluruh $n$ penawar simetris, netral risiko, bernilai iid $F(v) = v^\alpha$ tanpa harga cadangan; dinamika pembelajaran diskret menggunakan kisi titik tengah seragam $V \in \{20, 40\}$, $B \in \{40, 80\}$, pemecah seri indeks terkecil ($10^{-12}$), dan $T = 1.500$ ronde diredam dengan faktor konstan $\lambda$ (`data_source = "synthetic"`, `seed = 2026121231`).
- **HASIL:** `10/10` jangkar `tercapai`, `8/10` hipotesis `tercapai` (`H2`–`H8`, `H10`), `2/10` hipotesis jujur `belum tercapai` (`H1` `86,20% < 95%` akibat kegagalan menetap kisi diskret pada $n \cdot \alpha \ge 15$; `H9` `26/84` akibat siklus batas dari titik awal acak Dirichlet pada $\lambda \ge 0,10$), dan `11/14` kriteria `tercapai` (dengan `K12` jujur `belum tercapai` karena syarat gagal `(b)` terpicu).
- **BATAS MODEL:** Kisi diskret $B \in \{40, 80\}$ memiliki resolusi langkah `1/B` tetap yang tak memadai ketika $F(v)^{n-1}$ terkonsentrasi tajam pada $n \cdot \alpha \ge 15$; dinamika juga memakai pembaruan respons terbaik keras (bukan *logit/quantal response* yang menghaluskan puncak utilitas) serta horizon tetap `1.500` ronde.

## 7. Ringkasan 14 Kriteria (`K01`–`K14`)

| ID | Status | Nilai Terukur Utama (`outputs/day023a/results.json`) | Ambang SPEC |
|---|---|---|---|
| `K01` | `tercapai` | `cells=896`, `runs=2688`, `grid_gz=45895`, `runs_gz=109852`, `ids_ok=true`, `nan=0` | `896` sel, `2688` run, arsip `<=8MiB`, `0` NaN |
| `K02` | `tercapai` | `A1=4,912e-9`, `A2=3,331e-13`, `A3=3,331e-16` | `A1<=1e-8`, `A2<=1e-12`, `A3<=1e-14` |
| `K03` | `tercapai` | `A4=1,248e-11`, `A5=2,271e-12`, `A6=8,803e-14` | `A4<=1e-9`, `A5<=1e-9`, `A6<=1e-9` |
| `K04` | `tercapai` | `A7=4,885e-15`, `A8=0` | `A7<=1e-12`, `A8==0` |
| `K05` | `tercapai` | `A9_max_z=2,3248`, `A10=0` | `A9<=2,6383`, `A10==0` |
| `K06` | `belum tercapai` | `H1_prop=0,8620` (`331/384`), `H2_prop=0,9167` (`308/336`) | `H1>=0,95`, `H2>=0,70` |
| `K07` | `tercapai` | `H3_prop=0,9922` (`381/384`), `H4_prop=0,9167` (`176/192`) | `H3>=0,90`, `H4>=0,80` |
| `K08` | `tercapai` | `H5_max_err=1,248e-11`, `H7_viol=0` | `H5<=1e-9`, `H7==0` |
| `K09` | `tercapai` | `H6_prop=0,9797`, `H8_prop=0,9895` (`1.430` run konvergen) | `H6>=0,95`, `H8>=0,95` |
| `K10` | `belum tercapai` | `H9_viol=26` (`max_err=0,0792`), `H10_prop=0,9935` (`456/459`) | `H9==0`, `H10>=0,90` |
| `K11` | `tercapai` | `A10_order_diff=0` | `A10==0` (invarian urutan) |
| `K12` | `belum tercapai` | `cells=896`, `main_claim_failed=true` (`b_small_damping_failed=true`; `(a),(c),(d)=false`) | `896` sel & tanpa syarat gagal `(a)–(d)` |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_count=0` | detektor 3-probe aktif & `0` `hampa` |
| `K14` | `tercapai` | `worker_1_vs_4_parity=true` (`6a608fe0d33262d9`), `spec_sha_match=true` | paritas worker & `spec_sha256` cocok |

## 8. Determinisme, Paritas Worker, dan Kinerja

- **Determinisme 2× full run (`--workers 2`):**
  - Run 1: `elapsed = 9,951 s`, `peak_rss = 9,30 MB`, `grid_checksum_fnv1a = 26bf4f681a096f08`, `grid_gz = 45.895`, `runs_gz = 109.852`.
  - Run 2 (final): `elapsed = 9,917 s`, `peak_rss = 9,38 MB`, `grid_checksum_fnv1a = 26bf4f681a096f08`, `grid_gz = 45.895`, `runs_gz = 109.852`.
  - `cmp -s` pada `grid.csv.gz` dan `runs.csv.gz` serta perbandingan JSON (non-runtime) **identik bit-demi-bit**.
- **Paritas worker (`1/2/4/8`):**
  - CLI `--check-parity` (grid mini `24` sel × `200` ronde): `83c748fb5f55ee1b` identik pada worker `1`, `2`, `4`, dan `8`.
  - In-run `K14` (grid mini `24` sel × `150` ronde, worker `1` vs `4`): `6a608fe0d33262d9` identik.
- **Pengujian:** `go vet ./...` bersih, `go test -count=1 ./...` lulus (`0,386 s`, `1` `TestPnyxSelftest`), `go test -race -count=1 ./...` bersih (`1,651 s`), dan uji salinan mandiri di `/tmp` lulus (`0,461 s`).

## 9. Landasan Teori dan Pemetaan Fungsi (22 Butir Unik Q31/Lelang Harga Pertama)

1. **Distribusi nilai privat independen pangkat (`CDF` dan `PDF` di `internal/values/values.go`):** Memodelkan valuasi penawar $v_i \stackrel{\text{iid}}{\sim} F(v) = v^\alpha$ pada $[0, 1]$ dengan parameter konsentrasi $\alpha \in \{0,5; 1; 2; 3\}$ yang menggeser kepadatan valuasi menuju batas atas.
2. **Faktor peneduhan tawaran Bayes–Nash (`Kappa` dan `BidClosed` di `internal/bne/bne.go`):** Menurunkan strategi ekuilibrium simetris $b(v) = \kappa v$ dengan $\kappa = \frac{(n-1)\alpha}{(n-1)\alpha + 1}$ yang menyeimbangkan kenaikan margin menang $(v - b)$ terhadap penurunan peluang mengalahkan $n-1$ lawan.
3. **Verifikasi kondisi orde pertama lewat optimasi bebas turunan (`GoldenSectionBestBid` di `internal/bne/bne.go`):** Memaksimalkan fungsi utilitas $(v - b) F(b/\kappa)^{n-1}$ secara numerik pada $b \in [0, \kappa]$ tanpa memakai rumus turunan untuk mengonfirmasi ekuilibrium Nash pada `A1`.
4. **Statistik urutan tertinggi dan harapan nilai pemenang (`ExpectedV1Closed` dan `QuadSimpsonV1` di `internal/bne/bne.go`):** Menghitung nilai harapan valuasi penawar tertinggi $\mathbb{E}[V_{(1)}] = \frac{n\alpha}{n\alpha + 1}$ sekaligus memverifikasinya terhadap kuadratur Simpson `4.000` interval (`A5`).
5. **Teorema Kesetaraan Pendapatan Vickrey–Myerson (`ExpectedV2Closed` dan `QuadSimpsonV2` di `internal/bne/bne.go`):** Membuktikan kesamaan eksak antara pendapatan lelang harga pertama $\kappa \mathbb{E}[V_{(1)}]$ dan pendapatan lelang harga kedua $\mathbb{E}[V_{(2)}]$ untuk seluruh `32` pasangan $(n, \alpha)$ (`A4`, `H5`).
6. **Substitusi analitik kuantil dan akar kuadrat pada kuadratur Simpson (`QuadSimpsonV2` di `internal/bne/bne.go`):** Memakai substitusi $v = t^2$ untuk $(n-1)\alpha < 10$ (menghilangkan singularitas turunan $\alpha = 0,5$ di $v = 0$) dan substitusi kuantil $u = F(v)$ untuk $(n-1)\alpha \ge 10$ (menekan turunan orde empat di $v = 1$) agar akurasi `< 1,3e-11`.
7. **Pembayaran harapan interim dan Teorema Amplop (`ExpectedPayoffClosed` dan `QuadSimpsonPayoff` di `internal/bne/bne.go`):** Menyamakan surplus harapan tipe $v$ di BNE sebesar $(1-\kappa)v F(v)^{n-1}$ dengan integral amplop $\int_0^v F(y)^{n-1}\,dy$ (`A6`).
8. **Monotonitas peneduhan tawaran terhadap intensitas persaingan (`Kappa` dan evaluasi `H7` di `internal/eval/eval.go`):** Menunjukkan bahwa penambahan jumlah penawar $n$ maupun konsentrasi valuasi tinggi $\alpha$ secara ketat mendorong $\kappa \to 1$ sehingga tawaran mendekati nilai sejati (`H7`).
9. **Diskretisasi nilai privat pada kisi titik tengah (`BuildValueGrid` di `internal/values/values.go`):** Membagi $[0, 1]$ menjadi $V$ sel titik tengah $v_j = (j+0,5)/V$ bermassa eksak $F((j+1)/V) - F(j/V)$ sehingga total massa tepat satu dan CDF batas cocok hingga $10^{-16}$ (`A3`).
10. **Kisi ruang tawaran terhingga (`BuildBidGrid` di `internal/values/values.go`):** Menetapkan $B \in \{40, 80\}$ titik tengah tawaran $b_k = (k+0,5)/B$ yang menimbulkan kesalahan kuantisasi $\mathcal{O}(1/B)$ pada strategi ekuilibrium diskret (`H4`).
11. **Agregasi distribusi tawaran lawan dari strategi campuran (`ComputeOpponentBidDist` di `internal/dynamics/dynamics.go`):** Memproyeksikan matriks strategi campuran simetris $\sigma[j][k]$ melalui bobot massa nilai $m_j^{\text{val}}$ menjadi distribusi marginal tawaran lawan $pb[k] = \sum_j m_j^{\text{val}} \sigma[j][k]$.
12. **Peluang menang dengan pembagian seri rata via koefisien binomial (`PrecomputeBinomDiv` dan `WinProbSum` di `internal/winprob/winprob.go`):** Mengevaluasi $w[k] = \sum_{m=0}^{n-1} \binom{n-1}{m} pb[k]^m cdfm[k]^{n-1-m} / (m+1)$ hanya dengan suku non-negatif guna menghindari pelenyapan katastrofik ketika $pb[k] \to 0$.
13. **Identitas selisih pangkat peluang menang (`WinProbPowerDiff` di `internal/winprob/winprob.go`):** Menyediakan rumus tertutup independen $(cdf[k]^n - cdfm[k]^n)/(n \cdot pb[k])$ untuk memverifikasi akurasi `WinProbSum` hingga `3,33e-13` pada `1.000` distribusi acak (`A2`).
14. **Pemecah seri deterministik pada respons terbaik (`BestResponseForRow` di `internal/dynamics/dynamics.go`):** Memilih indeks tawaran terkecil di dalam toleransi $10^{-12}$ dari utilitas maksimum $(v_j - b_k)w[k]$ dan memaksa $k = 0$ saat seluruh utilitas $\le 0$, menjamin determinisme mutlak (`A8`).
15. **Dinamika pembelajaran respons terbaik diredam (`StepDamped` di `internal/dynamics/dynamics.go`):** Memperbarui strategi campuran melalui kombinasi konveks $\sigma \leftarrow (1-\lambda)\sigma + \lambda \cdot \text{BR}$ yang menjaga non-negativitas dan konservasi massa tiap baris hingga `4,89e-15` sepanjang `1.500` ronde (`A7`).
16. **Inisialisasi strategi seragam vs acak Dirichlet(1) (`InitUniform` dan `InitDirichlet1` di `internal/dynamics/dynamics.go`):** Menguji kepekaan lintasan pembelajaran terhadap keadaan awal dengan membangkitkan baris acak simpleks dari peubah eksponensial $-\ln U$ (`A9`, `H10`).
17. **Pengukuran galat strategi potong-bawah dan deteksi osilasi (`MeanBids`, `StrategyError`, `OscillationSD`, `IsConverged` di `internal/diagnose/diagnose.go`):** Mengevaluasi simpangan rata-rata tawaran terhadap $\kappa v_j$ pada $j \ge V/10$ dan simpangan baku ekor `500` ronde terakhir guna membedakan penetapan stabil dari siklus batas (`H1`, `H2`, `H3`).
18. **Ketidakstabilan siklus batas pada respons terbaik tanpa peredam (`RunTrajectory` dan `H2`/`H9` di `internal/eval/eval.go`):** Memperlihatkan bahwa $\lambda = 1$ memicu loncatan bergantian (*undercutting / overbidding cycle*) pada `91,67%` run $n \ge 3$ serta bahkan pada $n = 2, \alpha = 1$ bila dimulai dari titik awal tak seragam `S1`/`S2`.
19. **Pendapatan penjual eksak pada strategi diskret (`SellerRevenue` di `internal/diagnose/diagnose.go`):** Menghitung ekspektasi tawaran pemenang $\text{rev}_{\text{dynamics}} = n \sum_k b_k pb[k] w[k]$ untuk membandingkan kinerja pendapatan dinamika terhadap tolok ukur kesetaraan pendapatan (`H6`).
20. **Monotonitas strategi menawar terhadap valuasi (`MonotoneFraction` di `internal/diagnose/diagnose.go`):** Memeriksa syarat *single-crossing* bahwa rata-rata tawaran $m_j$ tak menurun sepanjang kisi nilai $v_j$ pada `98,95%` run yang konvergen (`H8`).
21. **Invarian urutan pemrosesan dan paritas lintas-worker (`RunGrid` dan `ComputeGridChecksum` di `internal/grid/grid.go`):** Mengurutkan hasil sel menurut ID kanonik dan memformat angka secara deterministik (`FormatFloatDet`, `MulNoFMA`) sehingga pengacakan urutan (`PLB_ORDER`, `A10`) maupun perubahan jumlah worker `1/2/4/8` memberi hash FNV-1a identik (`K11`, `K14`).
22. **Evaluasi kriteria bebas literal dan penjaga statistik hampa (`EvaluateCriterion` dan `CheckVacuous` di `internal/eval/eval.go`):** Memetakan seluruh nilai terukur terhadap ambang terkunci `SPEC.md` melalui satu fungsi evaluasi tunggal serta memverifikasi tiga probe sintetis detektor `hampa` dalam setiap run (`K13`).

## 10. Deviasi dan Pencarian Keunikan

1. **Pencarian keunikan Q31 sebelum menulis kode:** Menjalankan `git grep -ilE "first.price|harga pertama|bayes.nash|lelang|auction|revenue equivalence|kesetaraan pendapatan" -- docs projects` memastikan konsep **Q31** (lelang tertutup harga pertama IPV, ekuilibrium Bayes–Nash $b(v)=\kappa v$, kesetaraan pendapatan, dan dinamika respons terbaik diredam) belum pernah dipakai pada proyek mana pun (hanya tercantum di `docs/PENGEMBANGAN_200QB.md`; kecocokan kata "auction/lelang" lain adalah lelang batch Kyle `day022a_isegoria_kyle`, lelang gagal bayar CCP di simulasi `day013c`, lelang *demand-response* di `day013d`, simulasi rantai pasok `day008f`, dan AMM `day004k`).
2. **Koreksi typo templat pada `meta.json`:** Cuplikan prompt menulis `day: 22`, `session: "g"` (sisa templat dari `day022g`); sesuai standar `UMM-10` dan praflight sesi `day023a`, `meta.json` diisi `"day": 23`, `"session": "a"`, `"date": "2026-12-12"`, dan `"link": "projects/go/day023a_pnyx_bidding"`.
3. **Kegagalan jujur `H1` (`86,20% < 95%`) dan syarat gagal `(b)` pada `K12`:** Pada rezim $n \cdot \alpha \ge 15$ (`53/384` run di $\lambda = 0,02$), kurva $F(v)^{n-1}$ terlampau ekstrem untuk kisi diskret $B \in \{40, 80\}$ sehingga muncul siklus batas kecil (`osc = 0,0010–0,0116`) melampaui ambang `1e-3`. Sesuai `UMM-03` dan `QNT-06`, grid, horizon, dan ambang tidak diubah; `H1`, `K06`, dan `K12` dilaporkan jujur sebagai `belum tercapai`.
4. **Kegagalan jujur `H9` (`PLB_N2A1`, `26/84` pelanggaran):** Dari titik awal seragam `S0` seluruh $\lambda$ menetap tepat di BNE (`err_final <= 0,00625`), namun dari titik awal acak Dirichlet `S1`/`S2` pada $\lambda \ge 0,10$ terjadi siklus batas cobweb diskret (`max_err_final = 0,0792`). Sesuai `UMM-03`, `H9` dan `K10` dilaporkan jujur sebagai `belum tercapai`. **Errata Audit Ulang (`day023b`, `H-01`):** implementasi ulang independen Python/NumPy pada `12` run gagal `H1` ($\lambda=0,02$, $n \in \{8, 10, 15\}$) cocok dengan Go hingga `1,23e-5` (selisih kecil akibat pelenyapan `WinProbPowerDiff` pada `pb` kecil vs `WinProbSum` di Go), dan uji perpanjangan hingga $T = 5.000$ ronde tetap mempertahankan osilasi (`0,0010–0,0116`), membuktikan siklus batas permanen kisi diskret (bukan bug kode maupun sisa transien).

## 11. Jawaban Jujur atas Pertanyaan Tunggal

Pada model kontinu, **ya sepenuhnya**: strategi $b(v) = \kappa v$ dengan $\kappa = \frac{(n-1)\alpha}{(n-1)\alpha + 1}$ terkonfirmasi sebagai ekuilibrium Bayes–Nash hingga `4,912e-9` (`A1`) dengan kesetaraan pendapatan eksak terhadap lelang harga kedua $\mathbb{E}[V_{(2)}]$ hingga `1,248e-11` (`A4`, `H5`) di seluruh `32` pasangan $(n, \alpha)$. Pada dinamika respons terbaik diredam versi diskret, **peredam kecil ($\lambda = 0,02$) mengonvergenkan `86,20%` run secara keseluruhan (`100%` pada seluruh $240$ run dengan $n \cdot \alpha < 15$, galat akhir `≈ 0,003–0,006` dan galat pendapatan `<= 0,7%` kecuali $n=2,\alpha=0,5$ sebesar `3,0%`), tetapi gagal menetap pada `53` run ber-ekor curam $n \cdot \alpha \ge 15$** karena resolusi kisi diskret $B \in \{40, 80\}$ menimbulkan osilasi persisten (`H1` dan `K12` jujur `belum tercapai`). Sebaliknya, **tanpa peredam ($\lambda = 1$), `91,67%` run untuk $n \ge 3$ gagal menetap dan berosilasi (`H2`)** dengan galat akhir rata-rata `0,0766` (lebih dari `5×` galat $\lambda = 0,02$) dan galat pendapatan rata-rata `17,17%`, serta bahkan pada $n = 2, \alpha = 1$ titik awal tak seragam (`S1`/`S2`) berosilasi saat $\lambda \ge 0,10$ (`H9` jujur `belum tercapai`).
