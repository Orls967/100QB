# SPEC: Lagom (Q23) — Teori Portofolio Stokastik Fernholz & Bobot Diversitas

**Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`  
**Bahasa:** Python (`numpy` + `scipy`, `OMP_NUM_THREADS=1`, `OPENBLAS_NUM_THREADS=1`, `PCG64`)  
**Sumber Data:** `synthetic` (`seed_final = 2026121123`, `seed_pilot = 2026121193`)  
**Tanggal Penguncian (WITA):** `2026-12-11`

## 1. Pertanyaan Tunggal & Lingkup Sintetis
Seberapa besar dan ke arah mana portofolio berbobot sama (`EW`) dan berbobot diversitas (`DW(p)`, `p in {0.25, 0.50, 0.75}`) tumbuh relatif terhadap portofolio pasar berbobot kapitalisasi (`M`), bagaimana tanda serta besarnya bergantung pada stabilitas distribusi kapitalisasi (`kappa`), korelasi (`rho`), jumlah saham (`N`), heterogenitas volatilitas, dan horizon (`T`), serta bagaimana identitas pertumbuhan relatif tertutup berlaku lintasan demi lintasan? Seluruh data adalah simulasi sintetis tanpa data pasar nyata.

## 2. Model Dinamika Pasar & Identitas Tertutup
- `N` saham, kapitalisasi awal `mu_i(0) proportional 1/i` (Zipf), langkah mingguan `dt = 1/52`, `n = 52 * T`:
  `dx_i = (-kappa * (log(mu_i) - mean_j log(mu_j)) - 0.5 * sigma_i^2) * dt + sigma_i * sqrt(dt) * eps_i`
  `eps_i = sqrt(rho) * W_0 + sqrt(1 - rho) * W_i`, `W_0, W_i ~ N(0, 1)` independen.
- Volatilitas: homogen `sigma_i = 0.25`, atau heterogen `sigma_i = s * exp(0.3 * xi_i)` dengan `RMS(sigma) = 0.25`.
- Rebalancing mingguan: `g_i = exp(dx_i)`, `V^pi <- V^pi * sum_i pi_i g_i`, pertumbuhan relatif `Delta_pi(T) = log V^pi(T) - log V^M(T)`.
- **Identitas Master (waktu kontinu):**
  - `DW(p)`: `Delta_DW(p)(T) = log(D_p(mu(T)) / D_p(mu(0))) + (1 - p) * int_0^T gamma*_pi(t) dt`, dengan `D_p(mu) = (sum_i mu_i^p)^(1/p)` dan `gamma*_pi = 0.5 * (sum_i pi_i a_ii - pi^T a pi)`.
  - `EW` (`p -> 0`): `Delta_EW(T) = (1/N) sum_i log(mu_i(T)/mu_i(0)) + int_0^T gamma*_EW dt`, dan `gamma*_EW = 0.5 * ((1/N) sum_i sigma_i^2 - (1/N^2) sum_ij a_ij)`.

## 3. Grid Eksperimen (`480` Sel, `R = 500`) & Kalibrasi Pilot
- `N in {10, 25, 50, 100}` (`4`), `rho in {0.0, 0.3, 0.6}` (`3`), `kappa in {-0.03, 0.0, 0.05, 0.15, 0.30}` (`5`), volatilitas `{homogen, heterogen}` (`2`), `T in {2, 5, 10, 20}` (`4`).
- Total `480` sel (`96` sel netral `kappa = 0`), `R = 500` lintasan bersama antar portofolio per sel.
- Pilot (`seed = 2026121193`, `R = 40`): selesai dalam `9.483` detik (`est_full ~ 118.5` detik `<= 10` menit); `tol_A1 = 5e-3`, `b_A6 = 2.5`.

## 4. Jangkar `A1`–`A8`
`m_A = 5` uji stokastik, `z_crit_A = Phi^{-1}(1 - 0.05/10) = 2.5758...`.
- `A1`: identitas master `Delta_DW(p)` pada `dt` halus (`<= 5e-3`, orde `>= 0.5`, `exact`).
- `A2`: `gamma*_EW` tertutup vs numerik (`<= 1e-12`, `exact`).
- `A3`: bobot `sum(pi)=1`, softmax stabil, limit `DW(p->0)=EW` & `DW(p->1)=M` (`<= 1e-13`, `exact`).
- `A4`: plasebo pasar `Delta_M == 0` tepat di `480` sel (`tol = 0`, `exact`).
- `A5`: invarian permutasi label (`<= 1e-12`, `exact`).
- `A6`: varians stasioner `sigma^2/(2*kappa)*(N-1)/N` pada `rho=0, homog, kappa=0.30, T=20, N=50` (`tol = z_crit_A*SE + 2.5*kappa*dt`, `independent_method`).
- `A7`: korelasi shock empiris pada `rho=0.6` (`tol = z_crit_A/sqrt(20000)`, `exact`).
- `A8`: kekekalan kekayaan `<= 1e-12` di `480` sel (`exact`).

## 5. Hipotesis `H1`–`H10`, Bagian Unik, & Syarat Gagal
`m = 10`, `alpha_fam = 0.05`, `z_crit = Phi^{-1}(1 - 0.05/20) = 2.8070...`; lantai `SE = 1e-12`, `hampa` bila `se < 1e-12`, `|t| > 1e3`, atau `|d| > 50`.
- `H1` (`kappa=0.15` `Delta_EW > 0`), `H2` (`kappa=-0.03` `Delta_EW < 0`), `H3` (`kappa=0` `|t| < z_crit`), `H4` (urutan `EW > DW25 > DW50 > DW75 > 0` batas bawah Wilson `> 0.5`), `H5` (monoton dalam `kappa`), `H6` (`rho=0 > rho=0.6`), `H7` (`N=100 > N=10`), `H8` (plasebo `A4, A5`), `H9` (`T=20 > T=2`), `H10` (heterogenitas tidak membalik tanda).
- **Bagian Unik (QNT-06):** peta 480 sel tanda dan besar pertumbuhan relatif beserta dekomposisi diversitas vs pertumbuhan berlebih. **Syarat gagal:** (a) `H1` atau `H2` gagal, (b) `A1` atau `A2` gagal, (c) `A6` gagal, atau (d) `A4` gagal.
