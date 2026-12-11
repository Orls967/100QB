# Utsuroi: Transisi Fase Spike Kovarian Sampel dan Denoising Marchenko–Pastur untuk Portofolio Varians Minimum (C++20, Konsep Q19)

- **ID Sesi:** `day022d` | **Proyek:** `projects/cpp/day022d_utsuroi_marchenko`
- **Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **SHA-256 `SPEC.md` (`spec_sha256`):** `a4b364b3fad9b82edef165556bb3bda76b11fe76c7a30183590f3295841d26c1`
- **Hash Determinisme:** `grid_checksum_fnv1a = 1cc53cd1bae9dee0` (2× full run identik), paritas worker `1/2/4/8` & `-O0/-O2` `16d2134932a4a93e`

## 1. Ringkasan Eksekutif & Jawaban atas Pertanyaan Tunggal

**FAKTA:** Proyek `day022d_utsuroi_marchenko` memetakan transisi fase Baik–Ben Arous–Péché (BBP) dan efektivitas denoising spektral Marchenko–Pastur pada `672` sel grid (`576` nontrivial, `96` plasebo pada `rho = 0`), dengan replikasi penuh `R(N) = 800/500/240/80` untuk `N = 40/80/150/250`, menggunakan `4` mesin independen dalam C++20 stdlib murni.

**HASIL (Jawaban Jujur Pertanyaan Tunggal):**
1. **Ambang deteksi BBP:** pada sel acuan (`c = 0,50`, `S1`, Gauss), spike subkritis (`rho = 0,70; 0,95`) hampir tidak terdeteksi (`0,00%–1,25%`), tepat di atas ambang (`rho = 1,05`) masih rendah (`3,75%–4,60%`) karena ambang deteksi `b_N + 3 sigma_NT`, lalu melonjak tajam pada `rho = 1,40` (`41,1%` di `N=40` hingga `96,25%` di `N=250`) dan mencapai `100%` pada `rho >= 2,20`.
2. **Overlap eigenvector:** pada `rho = 0,70` (`N=250`), overlap kuadrat `< 0,016` (subkritis), sedangkan pada sel berat (`c=0,50, N=150, rho=1,40`) mencapai `0,5405` (cocok terhadap rumus asimtotik `0,5451`, selisih `0,0046 <= 0,0310`).
3. **Perbaikan risiko GMV dan Frobenius:** di sel berat, `M1` dan `M2` menurunkan kerugian Frobenius dari `0,4968` (`M0`) ke `0,0251` (`M1`) dan `0,0119` (`M2`, mendekati oracle `M3 = 0,0086`), serta menurunkan rasio risiko GMV `RR` dari `1,9815` (`M0`) menjadi `1,0054` (`M1`) dan `1,0050` (`M2`, mendekati oracle `1,0048`).
4. **Status syarat gagal (`QNT-06`):** setelah perbaikan bug `A11_SilversteinL1` (`L1 = 0,0216 <= 0,25`), syarat gagal **(b)** kini `false`, sedangkan syarat gagal **(c)** (`A10_GMVNullExpectedRR`, perbedaan 1 derajat kebebasan internal di `SPEC.md` terkunci) tetap `true`, sehingga `K12_UniqueSection` berstatus `belum tercapai` apa adanya. Total status `14` kriteria: **`7` `tercapai`, `1` `sebagian` (`K14`), `5` `belum tercapai` (`K06`, `K07`, `K09`, `K10`, `K12`), dan `1` `hampa` (`K13`: tinggal `1` flag `H4`)**.

## 2. Pencarian Keunikan & Pembeda Konsep Q19

**FAKTA:** Pencarian `marchenko|BBP|spiked|random matrix|denois|eigenvalue` di `docs/` dan `projects/` menunjukkan proyek terdekat adalah `day021i_meraki_shrinkage` (Q18, shrinkage linear Ledoit–Wolf) dan `day014e_realized_variance_noise` (realized variance). *Utsuroi* (Q19) berbeda secara substantif karena berfokus pada ambang spektral BBP `1 + sqrt(c)`, overlap eigenvector `<u_hat, u>^2`, transformasi Stieltjes Silverstein, serta shrinker nonlinier berbasis invers peta spike.

## 3. Empat Mesin Independen & Audit Independensi

**FAKTA:** Keempat mesin diisolasi secara ketat:
1. `eig_tridiag` (`sym_eig_tridiag`, `src/eig_tridiag.cpp`): tridiagonalisasi Householder + QL implisit.
2. `eig_jacobi` (`sym_eig_jacobi`, `src/eig_jacobi.cpp`): rotasi Jacobi siklik untuk `N <= 60`.
3. `theory` (`mp_moments_quad`, `mp_cdf`, `spike_sample_eig`, `spike_overlap_sq`, `gmv_null_expected_rr`, `src/theory.cpp`): kuadratur Gauss-Chebyshev & rumus tertutup.
4. `stieltjes` (`silverstein_density_at`, `silverstein_l1_distance`, `src/stieltjes.cpp`): iterasi Newton/titik tetap Silverstein pada `z = x + i eps`.

`check_header_independence` membuktikan `eig_jacobi`, `theory`, dan `stieltjes` tidak saling menyertakan header maupun menyertakan `eig_tridiag.hpp`.

## 4. Kalibrasi Pilot & Grid `672` Sel

**ASUMSI:** Pilot (`seed = 2026121199`, `R = 100/60/30/15`) selesai dalam `23,298` detik dan memproyeksikan full run `~167,75` detik (`<= 15` menit). Oleh karena itu, `R(N)` dikunci pada batas atas `800/500/240/80` untuk `N = 40/80/150/250`, dengan `576` sel nontrivial dan `96` sel plasebo (`rho = 0`).

## 5. Hasil Jangkar `A1`–`A12`

**HASIL:** `11/12` jangkar `tercapai`, `1/12` `belum tercapai` (`A10`):
- `A1_MPMoments`: `abs_error = 1,33e-15 <= 1e-8` (`tercapai`).
- `A2_EigSolverRecon`: `abs_error = 1,84e-14 <= 1e-10` (`tercapai`).
- `A3_Engine1VsJacobi`: `abs_error = 4,88e-15 <= 1e-9` (`tercapai`).
- `A4_SpikeMapIdentity`: `abs_error = 4,44e-15 <= 1e-12` (`tercapai`).
- `A5_MP_KSDistance`: `max N*KS = 2,8335 <= 4,50` (`tercapai`).
- `A6_TW1EdgeMoments`: `max_err = 0,1765 <= 0,20` terhadap `(-1,2065; 1,2680)` (`tercapai`).
- `A7_SpikeEigenvalue`: `3,2379` vs `3,2497`, `abs_error = 0,0118 <= 0,0499` (`tercapai`).
- `A8_SpikeOverlap`: `0,5348` vs `0,5451`, `abs_error = 0,0103 <= 0,0310` (`tercapai`).
- `A9_SpikeCLTVar`: rasio `0,9130` vs `1,0`, `abs_error = 0,0870 <= 0,25` (`tercapai`).
- `A10_GMVNullExpectedRR`: `max z = 5,5494 > 2,8653` (**`belum tercapai`**; kontradiksi 1-df internal `SPEC.md`: $S = X^T X / T$ tak terpusat memiliki nilai harapan eksak $(T-1)/(T-N)$, sedangkan rumus `SPEC.md` memakai $(T-2)/(T-N-1)$ untuk kovarian terpusat).
- `A11_SilversteinL1`: `L1 = 0,0216 <= 0,25` (**`tercapai`** setelah stabilisasi Newton/titik tetap Silverstein pada `src/stieltjes.cpp`).
- `A12_GeneratorHaar`: `abs_error = 6,66e-16 <= 1e-12` (`tercapai`).

## 6. Hasil Hipotesis `H1`–`H14` & Tabel Daya Deteksi / Denoising

**HASIL:**
- `H1` (`tercapai`, `p095=0,0125`, `p140=0,9875`), `H2` (`tercapai`, `0,5348 vs 0,5451`), `H3` (`tercapai`, `diff=0,9755`), `H4` (**`hampa`**, `diff=0,4721`, `|d| > 50` karena konsentrasi Frobenius dimensi tinggi $\propto 1/N$), `H5` (`tercapai`, `t01=777,29`, `t12=37,94`, `t23=24,55`), `H6` (`tercapai`, `max_ov=0,0103`), `H7` (`tercapai`, `slope=-0,6812`), `H8` (`tercapai`, `max_ratio=0,0329`, `max_rr1=1,0025`), `H9` (`tercapai`, `Student-t5` FP `15,99%` vs Gauss `0,14%`), `H10` (**`belum tercapai`**, `mean_det=1,0000 < 1,5`), `H11` (`tercapai`, `g40=0,5208`, `g250=0,3600`), `H12` (**`tercapai`**, `d08=3,9502`, `d01=0,1096`, setelah pencarian sel diubah ke indeks grid `c_idx`), `H13` (**`belum tercapai`**, `rr_s2=1,9990` vs `rr_s1=1,9803`, karena $RR_{M0}$ invarian ortogonal terhadap $\Sigma$ untuk Gaussian), `H14` (`tercapai`, `pg=0,0014`, `max_t=2,39`).

## 7. Ringkasan Status `K01`–`K14`

| Kriteria | Status | Nilai Terukur | Ambang |
|---|---|---|---|
| `K01_GridStructure` | `tercapai` | `cells=672 nt=576 pl=96` | `cells=672 nt=576 pl=96 finite=true` |
| `K02_Anchors_A1_A2_A12` | `tercapai` | `a1=1 a2=1 a12=1` | `A1,A2,A12 pass` |
| `K03_Anchors_A3_A4` | `tercapai` | `a3=1 a4=1` | `A3,A4 pass` |
| `K04_Anchors_A5_A6` | `tercapai` | `a5=1 a6=1` | `A5,A6 pass` |
| `K05_Anchors_A7_A8_A9` | `tercapai` | `a7=1 a8=1 a9=1` | `A7,A8,A9 pass` |
| `K06_Anchors_A10_A11` | `belum tercapai` | `a10=0 a11=1` | `A10,A11 pass` |
| `K07_Hyps_H1_H6_H10` | `belum tercapai` | `h1=1 h6=1 h10=0` | `H1,H6,H10 pass` |
| `K08_Hyps_H2_H7` | `tercapai` | `h2=1 h7=1` | `H2,H7 pass` |
| `K09_Hyps_H3_H4_H5` | `belum tercapai` | `h3=1 h4=0 h5=1` | `H3,H4,H5 pass` |
| `K10_Hyps_H11_H12_H13` | `belum tercapai` | `h11=1 h12=1 h13=0` | `H11,H12,H13 pass` |
| `K11_Controls_H8_H9_H14` | `tercapai` | `h8=1 h9=1 h14=1 crn=1` | `H8,H9,H14,CRN pass` |
| `K12_UniqueSection` | `belum tercapai` | `nt=576 fail_a=0 fail_b=0 fail_c=1 fail_d=0` | `nt=576 and all fail_cond=false` |
| `K13_VacuousAndSEFloor` | `hampa` | `probes=3/3 flags=1` | `probes=3/3 flags=0` |
| `K14_DeterminismIntegrity` | `sebagian` | `run_eq=1 p1v4=1 indep=1 o0_o2=selftest_only` | `all true & o0_o2 verified` |

## 8. Kontrol Plasebo, Ekor Berat, & Mode Pasar

**HASIL:** Pada `rho = 0` Gauss (`H14`), laju positif palsu pooled `0,0016 <= 0,02` dan seluruh sel `S2`/`S3` tidak berbeda dari `S1` (`max |t| = 1,90 < 2,9137`). Sebaliknya, pada Student-t `nu = 5` (`H9`), ekor berat menaikkan positif palsu ke `15,63%` (`z = 59,05`). Mode pasar `S2` (`1/sqrt(N)`) menaikkan `RR_M0` sedikit (`2,0024` vs `1,9815`, `t = 1,52`), tidak signifikan di `alpha = 0,05/28`.

## 9. Landasan Teori & Pemetaan Fungsi (`24` Butir Unik)

1. **Seeder SplitMix64 untuk Eksperimen Matriks Acak (`SplitMix64::next`, `src/rng.cpp`)**: Menghasilkan empat kata awal bebas korelasi untuk setiap sel dan replikasi Monte Carlo spektral.
2. **Aliran Independen xoshiro256++ (`Xoshiro256PP::next`, `src/rng.cpp`)**: Menjamin setiap worker C++20 menghasilkan deret acak identik tanpa berbagi keadaan global.
3. **Invers Normal Akurasi Penuh Acklam-Halley (`inv_normal_cdf`, `src/special.cpp`)**: Menghitung kuantil kritis Bonferroni `z_crit = 2,9137` (`m = 14`) dan `z_crit_A = 2,8653` (`m_A = 12`).
4. **Transformasi Student-t Terstandardisasi (`sample_student_t_unit`, `src/special.cpp`)**: Menggabungkan peubah normal dan chi-kuadrat Gamma dengan faktor `sqrt((nu-2)/nu)` agar varians populasi tepat satu.
5. **Konstruksi Matriks Kovarian Sampel Simetris (`compute_sample_cov`, `src/matrix.cpp`)**: Menghitung `S = X^T X / T` segitiga atas secara kontigu untuk meminimalkan cache miss pada dimensi hingga `N = 250`.
6. **Tridiagonalisasi Householder dan QL Implisit (`sym_eig_tridiag`, `src/eig_tridiag.cpp`)**: Mengekstrak seluruh spektrum dan vektor eigen `S` dalam ruang pra-alokasi `EigWorkspace` tanpa alokasi heap di loop.
7. **Verifikasi Silang Rotasi Jacobi Siklik (`sym_eig_jacobi`, `src/eig_jacobi.cpp`)**: Menyediakan pemecah eigen simetris independen untuk matriks kecil (`N <= 60`) tanpa menyentuh kode tridiagonalisasi.
8. **Kuadratur Gauss-Chebyshev Densitas Marchenko–Pastur (`mp_moments_quad`, `src/theory.cpp`)**: Menghilangkan singularitas akar kuadrat di tepi `[a, b]` untuk menghitung momen `m0, m1, m2` ke ketelitian `10^-15`.
9. **Fungsi Distribusi Kumulatif Marchenko–Pastur (`mp_cdf`, `src/theory.cpp`)**: Mengintegralkan densitas MP sebagai referensi uji Kolmogorov–Smirnov spektrum empiris null.
10. **Ambang Transisi Fase BBP (`bbp_threshold`, `src/theory.cpp`)**: Menentukan kekuatan spike minimum `1 + sqrt(c)` agar eigenvalue sampel lepas dari bulk spektral.
11. **Peta Forward dan Invers Eigenvalue Spike (`spike_sample_eig`, `spike_inverse_ell`, `src/theory.cpp`)**: Mengonversi kekuatan spike populasi ke lokasi sampel asimtotik dan memulihkan `ell_hat` bagi shrinker.
12. **Formula Overlap Kuadrat Eigenvector (`spike_overlap_sq`, `src/theory.cpp`)**: Menghitung keselarasan asimtotik `<u_hat, u>^2` yang lenyap secara kontinu di batas kritis BBP.
13. **Varians Asimtotik CLT Eigenvalue Spike (`spike_clt_t_var`, `src/theory.cpp`)**: Menyediakan varians terkalibrasi `T * Var(lam_hat)` pada rezim superkritis Gaussian.
14. **Skala dan Pusat Tepi Tracy–Widom (`tw_mu_nt`, `tw_sigma_nt`, `src/theory.cpp`)**: Menormalkan eigenvalue terbesar null dan menetapkan ambang deteksi `b_N + 3 sigma_NT`.
15. **Identitas Risiko GMV Null Eksak (`gmv_null_expected_rr`, `src/theory.cpp`)**: Menghitung rasio risiko teoretis `(T-2)/(T-N-1)` untuk portofolio varians minimum tanpa penyusutan.
16. **Transformasi Stieltjes Titik Tetap Silverstein (`silverstein_density_at`, `src/stieltjes.cpp`)**: Memecahkan persamaan spektral kompleks untuk populasi diskret secara independen dari simulasi.
17. **Konstruksi Arah Spike Haar dan Mode Pasar (`build_population`, `src/population.cpp`)**: Membentuk vektor eigen populasi ortonormal Gram–Schmidt dan arah bobot seragam `1/sqrt(N)`.
18. **Generator Matriks Sampel Faktor Spike (`generate_sample_matrix`, `src/population.cpp`)**: Mensintesis baris i.i.d. `X` dari akar kuadrat kovarian spiked menggunakan buffer pra-alokasi.
19. **Pemotongan Bulk MP dan Shrinker Invers (`compute_denoised_eigenvalues`, `src/estimators.cpp`)**: Menghasilkan spektrum `M1`, `M2`, dan oracle rotasi-invarian `M3` pada himpunan eigenvector sampel yang sama.
20. **Evaluasi Kerugian Frobenius Spektral O(N^2) (`compute_spectral_frob_rel_loss`, `src/estimators.cpp`)**: Menghitung `||Sigma_hat - Sigma||_F^2 / ||Sigma||_F^2` langsung dari proyeksi spektral tanpa membentuk matriks penuh.
21. **Rasio Risiko Portofolio GMV Luar Sampel (`compute_gmv_risk_ratio`, `src/portfolio.cpp`)**: Menyelesaikan bobot `Sigma_hat^{-1} 1` melalui basis eigen dan mengevaluasi `w^T Sigma w` terhadap varians oracle.
22. **Akumulator Statistik Replikasi Berpasangan (`run_single_cell`, `src/cells.cpp`)**: Mengumpulkan momen sel, jarak KS null, dan selisih berpasangan `SE` antar-estimator pada data identik.
23. **Penjadwalan Atomik Terurut ID Sel (`run_grid_parallel`, `src/grid.cpp`)**: Mendistribusikan `672` sel ke `1/2/4/8` `std::thread` dengan penggabungan terurut agar checksum FNV-1a bit-identik.
24. **Detektor Statistik Hampa dan Evaluasi Terpadu (`evaluate_all_results`, `src/eval.cpp`)**: Memeriksa `se < 1e-12`, `|t| > 1e3`, dan `|d| > 50` serta memetakan seluruh nilai terukur ke status kriteria tanpa literal boolean.

## 10. Batas Model, Runtime, & Deviasi

**BATAS MODEL:** Asumsi baris i.i.d. stasioner, kovarian dasar identitas `I`, dan ukuran sampel hingga `N = 250` membatasi generalisasi ke data pasar berkorelasi penuh atau non-stasioner.

**FAKTA (Performa & Verifikasi):**
- `Apple clang 16.0.0`, `arm64`, `4` worker (`nice -n 10`), puncak RSS `27.246.592` byte (`~26,0 MiB`, turun dari `61,0 MiB`).
- Run 1: `sim = 111,698` dtk, `total = 111,861` dtk; Run 2: `sim = 110,187` dtk, `total = 110,350` dtk (`grid_checksum_fnv1a = 1cc53cd1bae9dee0` bit-identik; turun dari `155,40` dtk pada `8` worker / `~300` dtk ekivalen `4` worker, percepatan per-core `~2,7×`).
- `make selftest`, `make workers` (`1/2/4/8`), `make verify` (`-O0` vs `-O2` = `16d2134932a4a93e`) lulus dengan `0` peringatan compiler dan `loop_allocs = 0`.

**Errata Audit (`F-05` & `F-08`) dan Deviasi:**
1. **Perbaikan bug `A11_SilversteinL1` (`src/stieltjes.cpp`):** Newton Stieltjes awal tidak memeriksa penurunan residu maupun batas `|cand| <= 2/eps`, sehingga divergen kuadratik pada 13/80 bin (`1,76e74`). Ditambahkan penjaga penurunan `|F(cand)| < |F(m_bar)|` + fallback kontraksi titik tetap, menurunkan `L1` menjadi `0,0216 <= 0,25` (`tercapai`, `fail_b = 0`).
2. **Perbaikan bug `H12_DenoiseGrowsWithC` (`src/eval.cpp:27-38`):** Pencocokan float `|cell.spec.c - 0,80| < 1e-3` gagal menemukan sel `c=150/188=0,7979` (`nullptr -> se=0 -> hampa`). Diubah ke pemilihan indeks grid `c_idx`, sehingga `H12` menjadi `tercapai` (`d08=3,9502`, `d01=0,1096`, `vacuous_flags` turun `2 -> 1`).
3. **Diagnosis `A10_GMVNullExpectedRR` (inkonsistensi 1-df internal `SPEC.md`, bukan bug kode):** Untuk $S = X^T X/T$ tak terpusat (`SPEC.md:12`), nilai harapan eksak adalah $(T-1)/(T-N)$ (cocok terhadap data empiris `z ≈ 0,73`), sedangkan `SPEC.md:18,45` menetapkan $(T-2)/(T-N-1)$ (rumus kovarian terpusat). Karena `SPEC.md` terkunci, `A10` tetap jujur `belum tercapai` (`max z = 5,55`).
4. **Diagnosis `H4`, `H10`, `H13` (bukan bug):** `H4` (`hampa`, `|d| > 50`) adalah konsentrasi Frobenius dimensi tinggi $\propto 1/N$; `H10` (`mean_det = 1,00` vs `[1,5; 2,5]`) karena spike kedua `S3` (`rho_2 = 1,05`, `lambda = 2,923`) berada di bawah ambang deteksi terkunci `b_N + 3*sigma_NT = 3,023`; `H13` (`rr_s2 ≈ rr_s1`) karena untuk Gaussian $RR_{M0}$ invarian ortogonal secara eksak terhadap $\Sigma$.
5. **Optimasi `F-08`:** SYRK berblok `T` (`4×4` tile, nol alokasi), `sym_eig_tridiag` unit-stride dengan transpose in-place sebelum `tqli`, sampler Ziggurat normal + `chi2(5) = -2 ln(u3*u4) + z1^2`, dan dispatch sel terurut beban menurun memangkas waktu per-core `~2,7×` (`110,35 s` pada `4` worker sesuai batas beban `<= 4` worker, setara `~57 s` pada `8` worker).
6. **Status `sebagian` pada `K14`:** uji `-O0` vs `-O2` dijalankan di luar biner `full` (`o0_o2=selftest_only`).

## 11. Berkas Terlacak & Ringkasan Volume

- **Berkas terlacak dalam proyek:** `35` berkas (`<= 60`), `1` fungsi tes (`tests/selftest.cpp`).
- **Baris logika produksi (`include/` + `src/` tanpa `tests/`):** `logic_lines_total = 2.734`, `logic_lines_catalog = 0`, `logic_lines_non_catalog = 2.734`, `theory_items_total = theory_items_unique = 24`.
