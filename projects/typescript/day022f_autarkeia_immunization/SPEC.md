# SPEC: Autarkeia (Q39) — Imunisasi Redington, Dominansi Konveks, dan Deteksi KRD

**Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`  
**Bahasa:** TypeScript (Node >= 20, `0` dependensi runtime, `"strict": true`)  
**Sumber Data:** `synthetic` (`seed = 2026121139`)  
**Tanggal Penguncian (WITA):** `2026-12-11`

## 1. Pertanyaan Tunggal & Lingkup Sintetis
Kapan portofolio obligasi nol-kupon yang memenuhi syarat Redington (`PV_A = PV_L`, `D_A = D_L`, `C_A >= C_L`) menjaga surplus relatif tidak negatif terhadap pergeseran kurva imbal hasil, apakah teorema dominansi konveks memberi jaminan eksak untuk semua pergeseran paralel (`Delta in [-400, +400] bp`), dan seberapa sering imunisasi gagal pada pergeseran non-paralel serta dapatkah kegagalan itu dideteksi dari ketidakcocokan key-rate duration (`KRD`) sebelum revaluasi penuh? Seluruh data adalah simulasi sintetis tanpa data pasar nyata.

## 2. Kurva Spot, Kewajiban, Aset, & Teorema Dominansi Konveks
- **Nelson–Siegel (`lambda = 0.6`):** `z(t) = beta0 + beta1*f(t) + beta2*(f(t) - exp(-lambda*t))`, `f(t) = (1 - exp(-lambda*t))/(lambda*t)` (ekspansi Taylor untuk `lambda*t < 1e-6`). Suku bunga pasca-guncangan tidak dibatasi di nol (boleh negatif).
- **Kewajiban (`PV_L = 100`):** `v_s = c_s*exp(-z(s)*s)/PV_L`, `D_L = sum_s v_s*s`, `C_L = sum_s v_s*s^2`:
  - `L1`: bullet `s = 10`; `L2`: anuitas rata `s = 5..15`; `L3`: pensiun `s = 1..30`, `c_s proportional s*exp(-s/12)`; `L4`: bimodal `s = 3, 20` sama besar.
- **Aset (`PV_A = PV_L`, `D_A = D_L`):**
  - `A1` bullet (`t = D_L`); `A2` barbell sempit (grid `{1,2,3,5,7,10,15,20,30}` mengapit `D_L`); `A3` barbell lebar (`t in {1, 30}`); `A4` tangga 9 titik grid `w_k proportional exp(theta * t_k)` via bisection (`theta in [-2, 2]`, `100` iterasi); `A5` pencocokan aliran kas tepat `L`.
- **Surplus Relatif:** `S = sum_k w_k*exp(-dz(t_k)*t_k) - sum_s v_s*exp(-dz(s)*s)`.
- **KRD & Prediktor Kuadratik:** titik kunci `K = {1,2,3,5,7,10,15,20,30}`, topi segitiga `h_k(t)`, `KRD_k = sum weight*t*h_k(t)`, `C_k = sum weight*t^2*h_k(t)`, `S_hat = -sum_k dKRD_k*dz_k + 0.5*sum_k dC_k*dz_k^2`. Detektor menandai gagal jika `S_hat < 0`.

## 3. Grid Eksperimen (`720` Sel, `434.880` Skenario, `720.000` Tarikan MC)
- `L in {L1..L4}` (`4`) × `A in {A1..A5}` (`5`) × `beta0 in {1%,3%,5%,8%}` (`4`) × `beta1 in {-2%,0,+2%}` (`3`) × `beta2 in {-2%,0,+2%}` (`3`) = `720` sel (dipilih lewat ID sel eksplisit).
- Per sel: `81` paralel (`db0 in [-400..400]bp`), `41` kemiringan (`db1 in [-200..200]bp`), `41` kelengkungan (`db2 in [-200..200]bp`), `441` campuran (`db0, db1 in [-200..200]bp` step `20bp`) = `604` skenario deterministik (`434.880` total).
- Monte Carlo bersama: `R = 1000` tarikan `(db0, db1, db2) ~ N(0, Sigma)`, `sd = (100, 70, 60) bp`, `rho01 = -0.4, rho02 = 0.2, rho12 = -0.3` (Cholesky buatan sendiri).

## 4. Jangkar `A1`–`A10`
`m_A = 1` (`A9` stokastik), `z_crit_A = Phi^{-1}(1 - 0.05/2) = 1.95996...`.
- `A1`: `D` & `C` tertutup vs diferensiasi sentral (`<= 1e-7` / `<= 1e-5`, `analytic`).
- `A2`: konstruksi aset `|PV_A-PV_L|/PV_L <= 1e-13`, `|D_A-D_L| <= 1e-10` (`exact`).
- `A3`: identitas `C_A - C_L = Var_A(t) - Var_L(s)` (`<= 1e-10`, `exact`).
- `A4`: nol guncangan `|S| <= 1e-14` (`exact`).
- `A5`: batas sisa Taylor orde dua `|Delta| <= 100bp` (`selisih >= -1e-14`, `exact`).
- `A6`: `A5` pencocokan aliran kas `|S| <= 1e-12` di `144` sel (`exact`).
- `A7`: `sum_k KRD_k = D` dan `sum_k h_k(t) = 1` (`<= 1e-12`, `exact`).
- `A8`: limit `z(0) = beta0 + beta1` dan forward analitik vs kuadratur `z(t)*t` (`<= 1e-10`, `independent_method`).
- `A9`: Cholesky `||LL^T - Sigma|| <= 1e-14` & rata-rata/kovarian tarikan MC dalam `z_crit_A * SE` (`exact`).
- `A10`: prediktor `|S - S_hat| <= tol_A10 = 5e-3` untuk guncangan `<= 25bp` (`analytic`).

## 5. Hipotesis `H1`–`H10`, Bagian Unik, & Syarat Gagal
`m = 10`, `alpha_fam = 0.05`, `z_crit = Phi^{-1}(1 - 0.05/20) = 2.8070...`; lantai `SE = 1e-12`, `hampa` bila `se < 1e-12`, `|t| > 1e3`, atau `|d| > 50`. Sel referensi: `L2`, `beta = (3%, 0, 0)`.
- `H1` (`A3` `min surplus_rel_par >= -1e-12`), `H2` (`A1` `<= 1e-12` pada `L2..L4`, `0` pada `L1`), `H3` (`>= 98%` tanda cocok `C_A - C_L` pada `+-100bp`), `H4` (`A3` `neg_frac_slope in (0,1)` di `144` sel), `H5` (`A5` `|S| <= 1e-12`), `H6` (detektor akurasi `>= 0.95` pada `<=100bp` dan `acc_50 >= acc_200`), `H7` (MC `E[S|A3] > 0`, `E[S|A1] < 0`), `H8` (`P(S<0|A1) > P(S<0|A3)`), `H9` (`sd(S|A3) > sd(S|A1)`), `H10` (plasebo `(L1,A1)` & nol guncangan `|S| <= 1e-12`).
- **Bagian Unik (QNT-06):** peta 720 sel surplus & akurasi detektor KRD. **Syarat gagal:** (a) `H1` atau `H2` gagal, (b) `A3/A5/A6` gagal, (c) `H4` gagal nyata tetapi `H6 < 0.95`, atau (d) `H5/H10` gagal.
