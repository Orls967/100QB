# Penjelasan Proyek `day022a_quant_isegoria-kyle`: Isegoria — Ekuilibrium Kyle (1985), Konvergensi Dampak Harga Multi-Lelang, dan Efisiensi Informasi (Python, Skala Setengah)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **Nomor Hari/Sesi**: `day022a` (sesi 155, tanggal WITA `2026-12-11`)
- **Konsep & Nama**: `Q27` — **Isegoria** (`projects/python/day022a_isegoria_kyle`)
- **Standar Terkunci (`versi_standar`)**: `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56` (`UMM-01..12`, `QNT-01..19`, `PY-01..07`)
- **Bahasa & Runtime**: Python `3.11.18`, `numpy 2.4.6`, `scipy 1.17.1` (`arm64`, `8` worker `multiprocessing` mode `spawn`, `OMP_NUM_THREADS=1`, `OPENBLAS_NUM_THREADS=1`), skala **setengah** (`90` sel nontrivial + `90` sel plasebo, `R = 400` replikasi), **`9/10` kriteria `tercapai`, `1/10` `belum tercapai` (`K07_H4PlaceboControl`)**, `0` `hampa`, `0` pelanggaran `check_project_standard.py`.
- **Hash & Kunci SPEC**:
  - `spec_sha256`: `1d0351446045a39599e4898260a7b22116c142881e79b96e590be964629a2502`
  - `grid_checksum_fnv1a`: `6623c719dc32e628` (identik pada 2× full run)
  - `worker_parity` (`1/2/4/8` worker mode `small`): `27f983ac75c8869d`
- **Jawaban Pertanyaan Tunggal**: Ketika satu periode $[0, 1]$ dengan total varians derau $\sigma_u^2$ tetap dipecah menjadi $N \in \{1, \dots, 32\}$ lelang berurutan, dampak harga $\lambda_n$ bergerak menuju batas waktu-kontinu $\lambda_\infty = \sqrt{\Sigma_0}/\sigma_u$ dengan $\lambda_1(32) = 0,9393 \lambda_\infty$ dan galat relatif lelang terakhir menyusut mengikuti hukum pangkat $|\lambda_N - \lambda_\infty|/\lambda_\infty \approx 0,4715\,N^{-0,2558}$ ($R^2 = 0,9960$), laba harapan pelaku naik dari $0,5000$ ($N=1$) menjadi $0,9307$ ($N=32$, dikonfirmasi MC $t = +6,479$), dan varians fundamental tersisa $\Sigma_N/\Sigma_0$ menyusut monoton dari $0,5000$ menjadi $0,0402$.
- **Lingkup Sintetis (BATAS MODEL)**: Seluruh data (`data_source: "synthetic"`, `seed = 2026121101`) adalah simulasi model Kyle (1985) murni tanpa data pasar atau akses jaringan.

## 2. Pembeda Domain Q27 & Pemeriksaan Duplikasi

- **FAKTA (Duplikasi)**: Pencarian `rg -il "kyle|market maker|insider|price impact|microstructure" docs projects` mengembalikan `0` berkas. Proyek pasar-mikrostruktur terdahulu di repositori seperti `day002h_hawkes_orderbook` (proses titik Hawkes pada buku pesanan) dan `day004g_market_making` (pengelolaan inventaris kuotasi) tidak memodelkan ekuilibrium informasi asimetris multi-lelang Kyle (1985) maupun konvergensi $\lambda_n \to \lambda_\infty$ terhadap jumlah lelang $N$.

## 3. Arsitektur Paket `isegoria/` & Tiga Mesin Independen

- [rng.py](../../projects/python/day022a_isegoria_kyle/isegoria/rng.py): `derive_seed`, `make_rng` (`PCG64`), `fnv1a_64_bytes`, `fmt_float`.
- [kyle_closed.py](../../projects/python/day022a_isegoria_kyle/isegoria/kyle_closed.py): `solve_kyle_closed` (bentuk tertutup $N=1$, nol impor ke mesin lain).
- [kyle_recursion.py](../../projects/python/day022a_isegoria_kyle/isegoria/kyle_recursion.py): `solve_kyle_recursion` dan `_backward_from_terminal` (rekursi mundur fungsi nilai kuadratik $\alpha_n, \beta_n, \lambda_n, \Sigma_n$ via *shooting* skalar `brentq` pada $\Sigma_N$, nol impor ke mesin lain).
- [kyle_independent.py](../../projects/python/day022a_isegoria_kyle/isegoria/kyle_independent.py): `solve_kyle_independent` (sistem $2N \times 2N$ efisiensi pembuat pasar + gradien analitik laba total $\partial \Pi/\partial \beta_n = 0$ via `scipy.optimize.root` tanpa rekursi fungsi nilai, nol impor ke mesin lain).
- [kyle_mc.py](../../projects/python/day022a_isegoria_kyle/isegoria/kyle_mc.py): `simulate_kyle_mc` (simulasi lintasan $N$ lelang memakai `PCG64` per blok `50` replikasi).
- [metrics.py](../../projects/python/day022a_isegoria_kyle/isegoria/metrics.py), [grid.py](../../projects/python/day022a_isegoria_kyle/isegoria/grid.py), [eval.py](../../projects/python/day022a_isegoria_kyle/isegoria/eval.py), [ioout.py](../../projects/python/day022a_isegoria_kyle/isegoria/ioout.py), [run.py](../../projects/python/day022a_isegoria_kyle/run.py), [test_selftest.py](../../projects/python/day022a_isegoria_kyle/tests/test_selftest.py).

## 4. Model Matematis, Grid Eksperimen & Pilot

- **ASUMSI**: Grid faktorial terdiri atas $N \in \{1, 2, 3, 4, 6, 8, 12, 16, 24, 32\}$ × $\Sigma_0 \in \{0.25, 1.0, 4.0\}$ × $\sigma_u \in \{0.5, 1.0, 2.0\}$ = `90` sel nontrivial + `90` sel plasebo (`R = 400`, `seed = 2026121101`).
- **FAKTA (Koreksi Multiplisitas Bonferroni)**: Untuk $m = 10$ uji simultan dua-sisi ($\alpha = 0,05$), `compute_bonferroni_z_crit` menghasilkan $z_{\text{crit}} = \texttt{scipy.stats.norm.isf}(0,0025) = 2.807033768344$.

## 5. Verifikasi Lima Jangkar (`A1`–`A5`)

- **HASIL (`outputs/day022a/results.json`)**:
  - `A1_N1_Exact` (`exact`, tol `1e-10`): galat maksimum $1,110 \times 10^{-16} \le 10^{-10}$ → **`tercapai`**.
  - `A2_N1_MC` (`analytic`, $z_{\text{crit}} = 2,8070$): kasus terburuk $N=1$ (`estimate = 0,83639` vs `anchor_value = 1,0`, `abs_error = 0,16361 <= 0,21407`, `SE = 0,07626`, $t = -2,1454$) → **`tercapai`**.
  - `A3_Multi_Indep` (`independent_method`, tol `1e-8`): selisih maksimum antara `kyle_recursion` dan `kyle_independent` pada $N \in \{2, 4, 8\}$ adalah $8,473 \times 10^{-13} \le 10^{-8}$ → **`tercapai`** (rekursi dari ingatan cocok eksak dengan solusi independen).
  - `A4_ScaleInvariance` (`exact`, tol `1e-10`): penyimpangan invarian skala maksimum lintas 9 kombinasi $(\Sigma_0, \sigma_u)$ adalah $1,410 \times 10^{-14} \le 10^{-10}$ → **`tercapai`**.
  - `A5_MM_ZeroProfit` (`analytic`, $z_{\text{crit}} = 2,8070$): laba pembuat pasar terburuk `0,08242` (`SE = 0,03417`, $t = +2,4121$, `abs_error = 0,08242 <= 0,09591`) dan kerugian pedagang derau identik lintasan-demi-lintasan dengan jumlah laba pelaku + pembuat pasar → **`tercapai`**.

## 6. Hasil Empat Hipotesis (`H1`–`H4`) & Kejujuran Plasebo

- **`H1_LambdaConverges`** (`tercapai`): $\max_n |\lambda_n - \lambda_\infty|/\lambda_\infty$ menyusut monoton dari $0,5000$ ($N=1$) ke $0,1976$ ($N=32$) dengan `0` langkah gagal susut dan eksponen $p = 0,2558 > 0$.
- **`H2_ProfitGrowsWithN`** (`tercapai`): laba harapan teoretis naik monoton dari $0,5000$ ($N=1$) ke $0,9307$ ($N=32$), dan kontras MC $N=32$ vs $N=1$ menghasilkan selisih $+0,4325$ (`SE = 0,06675`, $t = +6,4792 \ge 2,8070$, $d = +0,3240$).
- **`H3_InfoRevealedGrowsWithN`** (`tercapai`): $\Sigma_N/\Sigma_0$ turun monoton dari $0,5000$ ($N=1$) ke $0,0402$ ($N=32$) tanpa langkah naik atau negatif.
- **`H4_PlaceboNoEdge`** (**`belum tercapai`**): jalur label-nol di `selftest` identik bit-demi-bit dengan kontrol, namun pada sinyal independen $v' \perp v$ di jalur plasebo, sel terburuk (`cell_id = 91`, $N=1, \Sigma_0=0.25, \sigma_u=1.0$) mencatat `mean_profit = -0,25719` (`SE = 0,03079`, $t = -8,3526$, $|t| > z_{\text{crit}}$). Secara matematis hal ini nyata karena dalam Kyle (1985) pelaku tetap membayar biaya dampak harga $-\lambda_n \mathbb{E}[x_n^2] < 0$ (untuk $N=1$: $-\lambda \beta^2 \Sigma_0 = -\frac{1}{2}\sigma_u\sqrt{\Sigma_0} = -0,25$) ketika berdagang agresif memakai sinyal derau tak informatif. Sesuai `UMM-03`, kegagalan dilaporkan jujur apa adanya.

## 7. Bagian Unik (`QNT-06`): Peta Laju Konvergensi $\lambda_N$ & 10 Kriteria

- **HASIL (`convergence_rate_map`, $N \ge 4$)**: Seluruh 9 kombinasi $(\Sigma_0, \sigma_u)$ menghasilkan nilai identik $p = 0,2557872597$, `prefactor_c = 0,4715275958`, $R^2 = 0,9959788357$ (`p_spread = 0,000e+00 <= 1e-8`, tidak ada syarat gagal a–c yang terpicu) → `K08` **`tercapai`**.
- **HASIL (`criteria_summary`)**: `9/10` `tercapai`, `1/10` `belum tercapai` (`K07_H4PlaceboControl`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`.

| Kriteria | Status | Nilai Terukur | Ambang SPEC |
|---|---|---|---|
| `K01_GridStructure` | `tercapai` | `nontriv=90 placebo=90 R=400 non_finite=0 gz=True` | `nontriv=90 placebo=90 R=400 non_finite=0 gz=true` |
| `K02_AnchorsA1A2` | `tercapai` | `a1_err=1.110e-16 a2_t=-2.1454 z_crit=2.8070` | `a1_err<=1e-10 and |a2_t|<=2.8070` |
| `K03_AnchorA3Independent` | `tercapai` | `a3_max_err=8.473e-13` | `abs_error<=1e-8` |
| `K04_AnchorsA4A5` | `tercapai` | `a4_err=1.410e-14 a5_t=2.4121 z_crit=2.8070` | `a4_err<=1e-10 and |a5_t|<=2.8070` |
| `K05_H1LambdaConverges` | `tercapai` | `n1_err=0.5000 n32_err=0.1976 non_shrink=0 p=0.2558` | `non_shrink<2 and p>0` |
| `K06_H2H3ProfitAndInfo` | `tercapai` | `prof_drops=0 h2_t=6.4792 sig_non_dec=0 sig32=0.0402` | `prof_drops=0, h2_t>=2.8070, sig_non_dec=0` |
| `K07_H4PlaceboControl` | `belum tercapai` | `worst_t=-8.3526 se=3.079e-02 z_crit=2.8070` | `|t|<=2.8070 and se>=1e-12` |
| `K08_ConvergenceRateMap` | `tercapai` | `p_mean=0.255787 p_spread=0.000e+00 min_r2=0.995979` | `H1 pass, p_spread<=1e-8, p>0` |
| `K09_AntiVacuousDetector` | `tercapai` | `detector_ok=True vacuous_flags=0` | `detector_ok=true vacuous_flags=0` |
| `K10_DeterminismIntegrity` | `tercapai` | `parity_1v4=True spec_len=64 tests=1 files=16` | `parity=true spec_len=64 tests=1 files<=40` |

## 8. Volume Kode, Runtime & Determinisme

- **Baris Logika (`QNT-15`, tanpa `tests/`)**: `logic_lines_total = 1.249`, `logic_lines_catalog = 3`, `logic_lines_non_catalog = 1.246`.
- **Runtime & Memori**: Full run 1 selesai dalam `0,820 dtk`, full run 2 dalam `0,744 dtk` pada `8` worker `arm64`, `peak_rss_mb = 95,05 MB`, `grid.csv.gz` `14 KB` (`SHA-256` identik `9bccf440...`), `results.json` `8,2 KB`.

## 9. Landasan Teori & Mekanisme Kode (24 Butir Unik)

1. **Penurunan Benih Deterministik PCG64**: `derive_seed` dan `make_rng` di `isegoria/rng.py` menurunkan benih 128-bit berbasis SHA-256 dari `(base_seed, cell_id, block_id, tag)`.
2. **Hash FNV-1a 64-Bit Identik C**: `fnv1a_64_bytes` di `isegoria/rng.py` menghitung digest kanonik byte keluaran grid tanpa ketergantungan platform.
3. **Pemformat Angka CSV Kebal Lokal & NaN**: `fmt_float` di `isegoria/rng.py` menolak nilai tak berhingga sebelum serialisasi ke `grid.csv.gz`.
4. **Solusi Tertutup Lelang Tunggal ($N=1$)**: `solve_kyle_closed` di `isegoria/kyle_closed.py` menghitung $\beta = \sigma_u/\sqrt{\Sigma_0}$, $\lambda = \sqrt{\Sigma_0}/(2\sigma_u)$, dan laba harapan $\sigma_u\sqrt{\Sigma_0}/2$.
5. **Rekursi Mundur Fungsi Nilai Kuadratik**: `_backward_from_terminal` di `isegoria/kyle_recursion.py` mempropagasi $\alpha_{n-1} = [4\lambda_n(1 - \alpha_n\lambda_n)]^{-1}$ mundur dari $\alpha_N = 0$.
6. **Pemecah Polinomial Kubik Kondisi Orde Satu**: `_backward_from_terminal` mencari akar unik $\lambda_n \in (0, \frac{1}{2\alpha_n})$ via `scipy.optimize.brentq` untuk setiap tahap mundur.
7. **Verifikasi Kondisi Orde Kedua Pelaku**: `_backward_from_terminal` memeriksa $\lambda_n(1 - \alpha_n\lambda_n) > 0$ pada seluruh langkah dan mencatat nilai minimum `soc_min`.
8. **Metode Shooting Skalar pada Varians Sisa $\Sigma_N$**: `solve_kyle_recursion` mencocokkan $\Sigma_0(\Sigma_N) = \Sigma_0$ dengan `brentq` hingga ketelitian $10^{-14}$.
9. **Penyelesai Ekuilibrium Independen Tanpa Rekursi**: `solve_kyle_independent` di `isegoria/kyle_independent.py` memecahkan sistem $2N \times 2N$ secara serentak via `scipy.optimize.root`.
10. **Efisiensi Semi-Kuat Pembuat Pasar**: `solve_kyle_independent` menegakkan kondisi nol residu $\lambda_n = \beta_n \Sigma_n / (\beta_n^2 \Delta t \Sigma_n + \sigma_u^2)$ pada setiap lelang.
11. **Gradien Analitik Optimalitas Pelaku Berinformasi**: `solve_kyle_independent` menghitung $\partial \Pi / \partial \beta_n = 0$ lewat aturan rantai langsung atas objektif kuadratik tanpa rekursi $\alpha_n$.
12. **Simulasi Lintasan Monte Carlo Terblok**: `simulate_kyle_mc` di `isegoria/kyle_mc.py` mensimulasikan $R=400$ lintasan dalam blok 50 replikasi agar hasil invarian terhadap jumlah worker.
13. **Identitas Laba Lintas Pelaku Lintasan-demi-Lintasan**: `simulate_kyle_mc` menghitung laba pelaku, laba pembuat pasar $(p_n - v)y_n$, dan kerugian pedagang derau $(p_n - v)u_n$ secara terpisah.
14. **Konstruksi Plasebo Sinyal Tak Informatif ($v' \perp v$)**: `simulate_kyle_mc` mengonsumsi aliran acak $(v, v', u)$ dengan urutan identik antara kontrol dan plasebo.
15. **Koreksi Multiplisitas Bonferroni Eksak**: `compute_bonferroni_z_crit` di `isegoria/metrics.py` memakai `scipy.stats.norm.isf(0.05 / (2*m))` untuk $m=10$.
16. **Regresi Log-Log Laju Konvergensi $\lambda_N$ (`QNT-06`)**: `fit_lambda_convergence_exponent` di `isegoria/metrics.py` mengestimasi eksponen $p$ dan $R^2$ pada $N \ge 4$.
17. **Grid Faktorial 90+90 Sel & Invarian Skala**: `build_grid_specs` di `isegoria/grid.py` membangun 10 nilai $N$ kali 9 pasangan $(\Sigma_0, \sigma_u)$ untuk kontrol dan plasebo.
18. **Paralelisme `multiprocessing` Mode `spawn`**: `run_grid` di `isegoria/grid.py` membagi sel statis dan menggabungkan keluaran terurut berdasarkan `cell_id`.
19. **Evaluator Kriteria Berbasis Nilai Terukur (`QNT-11`)**: `evaluate_criterion` di `isegoria/eval.py` memetakan pengukuran dan ambang ke status sah tanpa string literal tetap.
20. **Penjagaan Anti-Hampa Tiga Pemicu (`QNT-14`)**: `evaluate_criterion` menandai status `hampa` dan mengisi `vacuous_flags` bila `se < 1e-12`, `|t| > 1e3`, atau `|d| > 50`.
21. **Penegakan Identitas Jangkar Eksak (`QNT-13`/`QNT-19`)**: `evaluate_all` memastikan `abs_error == |estimate - anchor_value|` pada seluruh entri `A1`–`A5` dan `K03`.
22. **Verifikasi Runtime Nyata Tanpa Literal Boolean (`QNT-18`)**: `main` di `run.py` menjalankan paritas worker 1 vs 4 mode `small` serta probe 3-pemicu detektor `hampa` langsung di jalur `run`.
23. **Penghitung Baris Produksi Non-Tes (`QNT-15`)**: `count_python_logic_lines` di `isegoria/ioout.py` memisahkan baris `catalog` dan `non_catalog` dengan mengecualikan `tests/`.
24. **Arsip Gzip Deterministik (`mtime=0`)**: `write_grid_csv_gz` di `isegoria/ioout.py` menghasilkan `grid.csv.gz` yang identik bit-demi-bit antar eksekusi.

## 10. Deviasi & Catatan Audit

1. **Pilot Pra-Kunci SPEC**: Pilot (`R = 40`, $N=2$ dan $N=8$, $\Sigma_0 = 1, \sigma_u = 1$) mencatat untuk $N=2$: `th_prof = 0,6206`, `mc_prof = 0,4019` (`SE = 0,0864`), `SigN/Sig0 = 0,3460`, `max_rel_lam_err = 0,4118`; untuk $N=8$: `th_prof = 0,8202`, `mc_prof = 0,6600` (`SE = 0,0876`), `SigN/Sig0 = 0,1315`, `max_rel_lam_err = 0,2749`. Arah `H1`–`H3` dan konvergensi `kyle_independent` terkonfirmasi sebelum `SPEC.md` dikunci.
2. **Batas Waktu-Kontinu $\lambda_\infty$**: Nilai $\lambda_1(N)$ mendekati $\lambda_\infty = \sqrt{\Sigma_0}/\sigma_u$ (`0,9393` pada $N=32$), sedangkan $\lambda_N(32) = 0,8024\,\lambda_\infty$ masih memiliki efek batas akhir diskret yang menyusut dengan hukum pangkat $N^{-0,2558}$.
3. **Kegagalan Jujur `H4_PlaceboNoEdge` (`K07`)**: Pelaku yang berdagang memakai sinyal $v' \perp v$ mengalami kerugian dampak harga $-\lambda \beta^2 \Sigma_0 < 0$ ($t = -8,3526$), bukan nol; hasil dilaporkan `belum tercapai` apa adanya tanpa melonggarkan `SPEC.md`.
4. **Kebaruan terhadap Sesi Sebelumnya**: Tidak ada duplikasi konsep Kyle (1985) di repositori (`day002h_hawkes_orderbook` dan `day004g_market_making` memodelkan dinamika orderbook/inventaris, bukan informasi asimetris multi-lelang).

## 11. Penutupan & Verifikasi Akhir

Seluruh pengujian (`.venv/bin/pytest -q tests/test_selftest.py`, `--check-parity` `1/2/4/8`, 2× full run `workers=8`, uji salinan `/tmp`, `check_project_standard.py`, `check_docs.py`, `build_book_data.py --check`, dan `.venv/bin/pytest -q`) lulus dengan `0` pelanggaran tanpa menyentuh `docs/ROADMAP.md` maupun berkas kerja pengguna lainnya.
