# SPEC: Utsuroi (Q19) — Transisi Fase Spike Kovarian Sampel dan Denoising Marchenko–Pastur

**Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`  
**Bahasa & Compiler:** C++20 (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`)  
**Sumber Data:** `synthetic` (`seed_final = 2026121119`, `seed_pilot = 2026121199`)  
**Tanggal Penguncian (WITA):** `2026-12-11`

## 1. Pertanyaan Tunggal & Lingkup Sintetis
Pada rasio dimensi `c = N/T` dan kekuatan sinyal `rho = ell / (1 + sqrt(c))` berapa sebuah eigenvalue populasi "sinyal" mulai terdeteksi di atas tepi spektrum Marchenko–Pastur `b_N = (1 + sqrt(c))^2` (transisi fase BBP), seberapa baik eigenvector sampel menangkap arah sinyalnya, dan seberapa besar denoising (pemotongan MP `M1`, shrinker spike `M2`, serta oracle rotasi-invarian `M3`) memperbaiki kerugian Frobenius dan risiko portofolio varians minimum (GMV) di luar sampel dibanding kovarian sampel mentah `M0`? Seluruh data adalah simulasi sintetis tanpa data pasar nyata.

## 2. Model Teoretis & Empat Mesin Independen
Untuk matriks `X` (`T × N`) berrata nol dengan kovarian populasi spiked `Sigma = I + sum_k (ell_k - 1) u_k u_k^T` dan `S = X^T X / T`:
- **MP (`Sigma = I`):** `f(x) = sqrt((b-x)(x-a)) / (2 pi c x)` pada `[a, b]`, `a = (1 - sqrt(c))^2`, `b = (1 + sqrt(c))^2`; momen `m0 = 1`, `m1 = 1`, `m2 = 1 + c`.
- **Ambang BBP & Peta Spike:** deteksi saat `ell > 1 + sqrt(c)`; `lambda(ell) = ell * (1 + c/(ell - 1))`; invers `ell_hat(lambda) = 0.5 * ((lambda + 1 - c) + sqrt((lambda + 1 - c)^2 - 4*lambda))`.
- **Overlap Eigenvector:** `<u_hat, u>^2 -> (1 - c/(ell - 1)^2) / (1 + c/(ell - 1))` untuk `ell > 1 + sqrt(c)`.
- **CLT Spike (Gaussian):** `sqrt(T)(lambda_hat - lambda(ell)) -> N(0, 2*ell^2*(1 - c/(ell - 1)^2))`.
- **Tepi Null Tracy–Widom (`TW1`, dari ingatan literatur):** `(lambda_1 - mu_NT) / sigma_NT` mendekati `TW1` (`mean ~ -1.2065`, `std ~ 1.2680`), `mu_NT = (sqrt(T)+sqrt(N))^2 / T`, `sigma_NT = (1/T)(sqrt(T)+sqrt(N))(1/sqrt(T)+1/sqrt(N))^(1/3)`.
- **GMV Risk Ratio:** `w = Sigma_hat^{-1} 1 / (1^T Sigma_hat^{-1} 1)`, `RR = (w^T Sigma w) * (1^T Sigma^{-1} 1)`; untuk `Sigma = I` Gaussian dan `M0`, `E[RR] = (T - 2)/(T - N - 1)`.
- **Empat Mesin Independen:**
  1. `eig_tridiag` (`sym_eig_tridiag`): Householder tridiagonalisasi + QL implisit.
  2. `eig_jacobi` (`sym_eig_jacobi`): Jacobi siklik (`N <= 60`, tanpa `#include "eig_tridiag.hpp"`).
  3. `theory` (`mp_moments_quad`, `mp_cdf`, `spike_sample_eig`, `spike_overlap_sq`, `gmv_null_expected_rr`, tanpa `#include "eig_tridiag.hpp"` / `"stieltjes.hpp"`).
  4. `stieltjes` (`silverstein_density_at`, `silverstein_l1_distance`, tanpa `#include "eig_tridiag.hpp"` / `"theory.hpp"`).

## 3. Grid Eksperimen & Kalibrasi Pilot
- `c in {0.10, 0.25, 0.50, 0.80}` (`4`), `T = round(N/c)`
- `N in {40, 80, 150, 250}` (`4`), `R(N) = {800, 500, 240, 80}` (dikunci pada batas atas setelah pilot `23.3` dtk memproyeksikan full run `~168` dtk `<= 15` menit).
- `rho in {0, 0.70, 0.95, 1.05, 1.40, 2.20, 4.00}` (`7`)
- `structure in {S1: HaarSingle, S2: MarketMode 1/sqrt(N), S3: HaarThree (rho, 0.75*rho, 0.50*rho)}` (`3`)
- `dist in {Gaussian, Student-t5 unit variance}` (`2`)
- Total `672` sel (`sel_nontrivial = 576`, `sel_plasebo = 96` pada `rho = 0`).
- **Empat Estimator:** `M0` (sampel), `M1` (MP clipping `<= b_N`), `M2` (spike inverse shrinker), `M3` (oracle rotasi-invarian `d_i = v_i^T Sigma v_i`). Deteksi spike ke-`k` jika `lambda_hat_k > b_N + 3 * sigma_NT`.

## 4. Jangkar `A1`–`A12` & Multiplisitas
`m_A = 12`, `z_crit_A = Phi^{-1}(1 - 0.05/24) = 2.86529...` (invers normal buatan sendiri).
- `A1`: momen MP kuadratur `400` titik (`abs_error <= 1e-8`, `exact`).
- `A2`: rekonstruksi & ortogonalitas `eig_tridiag` `N=150` (`<= 1e-10`, `exact`).
- `A3`: `eig_tridiag` vs `eig_jacobi` `N=40` (`<= 1e-9`, `independent_method`).
- `A4`: identitas `ell_hat(lambda(ell)) = ell` & kontinuitas (`<= 1e-12`, `exact`).
- `A5`: `max N * KS(ESD, MP_CDF)` pada null Gauss (`<= K = 4.5`, `independent_method`).
- `A6`: momen `TW1` pada `N=250, c=0.50, S1, Gauss` (`<= 0.20` terhadap `-1.2065` & `1.2680`, `independent_method`).
- `A7`: `mean(lam1)` vs `lambda(ell)` di sel berat (`c=0.50, N=150, rho=1.40, S1, Gauss`), toleransi `z_crit_A * SE + 2.5/N` (`independent_method`).
- `A8`: `mean(overlap1_sq)` vs formula di sel berat, toleransi `z_crit_A * SE + 2.0/N` (`independent_method`).
- `A9`: rasio `T * Var(lam1) / CLT_var` di `N=250, c=0.50, rho=2.20, S1, Gauss` terhadap `1.0` (`<= 0.25`, `independent_method`).
- `A10`: `max |E[RR] - (T-2)/(T-N-1)| / SE < z_crit_A` di seluruh sel null Gauss (`independent_method`).
- `A11`: jarak `L^1` Silverstein vs ESD pooled di sel berat (`<= 0.25`, `independent_method`).
- `A12`: ortogonalitas Haar `3`-spike (`<= 1e-12`, `exact`).

## 5. Hipotesis `H1`–`H14`, Bagian Unik, & Syarat Gagal
`m = 14`, `alpha_fam = 0.05`, `z_crit = Phi^{-1}(1 - 0.05/28) = 2.91369...`; lantai `SE = 1e-12`; `hampa` bila `se < 1e-12`, `|t| > 1e3`, atau `|d| > 50`.
- `H1`–`H14` sesuai tabel tugas (`H1` daya deteksi, `H2` overlap sel berat, `H3` `M2` turun `RR`, `H4` `M1` turun Frob, `H5` urutan `M3<=M2<=M1<=M0`, `H6` subkritis `<0.10`, `H7` slope konvergensi `[-1.5,-0.5]`, `H8` kontrol positif null, `H9` ekor berat Student-t5, `H10` S3 `[1.5, 2.5]`, `H11` kesenjangan M2-M3 menyusut dengan `N`, `H12` manfaat naik dengan `c`, `H13` mode pasar S2 vs S1, `H14` plasebo null).
- **Bagian Unik (QNT-06):** peta 576 sel nontrivial untuk daya deteksi, overlap, Frob, dan `RR`. **Syarat gagal:** (a) `H1` gagal, atau (b) `A3/A5/A6/A11` gagal, atau (c) `A10` gagal, atau (d) `H3` & `H4` gagal bersama.
