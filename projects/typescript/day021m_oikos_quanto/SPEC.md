# SPEC — Oikos (day021m, Q11 — Skala 3×)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Oikos (`day021m`, TypeScript Node 20+, 0 runtime dependencies)
- **Konsep:** Q11 — Penyesuaian Quanto dan Compo Lintas Mata Uang (drift kuanto, tanda korelasi, PDE 2D ADI Craig–Sneyd, perubahan ukuran Girsanov $\mathbb{Q}_f \to \mathbb{Q}_d$, dan dynamic hedging).
- **Pertanyaan tunggal:** *Bagaimana tanda korelasi $\rho = \text{Corr}(dW_S, dW_X)$ menentukan arah berlawanan antara penyesuaian drift quanto ($-\rho \sigma_S \sigma_X$) dan volatilitas komposit compo ($\sigma_C = \sqrt{\sigma_S^2 + \sigma_X^2 + 2\rho\sigma_S\sigma_X}$), apakah rumus tertutup quanto/compo konsisten dengan solver PDE 2D ADI dan simulasi Monte Carlo Girsanov independen, serta seberapa besar kerugian P&L dynamic hedging bila tanda korelasi keliru atau salah spesifikasi?*
- **Target skala 3× dari `day021l`:** `108` sel grid, `R = 96` replikasi independen per sel (`10.368` sel-replikasi), `logic_lines_total >= 3.000` (`logic_lines_non_catalog >= 2.800`), `8` jangkar (`A1`–`A8`), `10` hipotesis (`H1`–`H10`), dipetakan ke `14` kriteria (`K01`–`K14`).
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar nyata dan tanpa jaringan.
- **Seed tetap:** `seed = 2026121013`.

## 2. Konvensi FX, Parameter Dasar, & Grid 108 Sel

- **Konvensi FX:** kurs $X_t$ dalam unit domestik per 1 unit asing (DOM/FOR).
  - $S_0 = 100.0$, $X_0 = 1.25$, $X_{\text{fix}} = 1.25$, $r_d = 0.05$, $r_f = 0.02$, $q = 0.01$, $\sigma_S = 0.22$.
- **Grid 108 sel (`3 × 6 × 3 × 2`):**
  - `3` volatilitas FX: $\sigma_X \in \{0.0, 0.12, 0.25\}$ (`0.0` = `PLB_ZERO_FXVOL`).
  - `6` rezim korelasi: $\rho \in \{-0.8, -0.4, 0.0, 0.4, 0.8, \text{FLIP}\}$ (`0.0` = `PLB_ZERO_CORR`; `FLIP`: $\rho_{\text{real}} = +0.6$, di-hedge dengan $\rho_{\text{imp}} = -0.6$).
  - `3` moneyness: $K_f / S_0 \in \{0.85, 1.00, 1.15\}$.
  - `2` tenor: $T \in \{0.5, 2.0\}$.
- **Replikasi & ukuran sampel:**
  - `R = 96` replikasi per sel (`M_pairs = 64` pasangan antitetik = `128` jalur per replikasi untuk MC-$\mathbb{Q}_d$ & MC-Girsanov $\mathbb{Q}_f$; `N_hedge = 32` lintasan $\times$ `52` langkah mingguan per replikasi untuk dynamic hedging).

## 3. Bagian Unik & Syarat Gagal Eksplisit

- **Bagian unik:** Peta tanda korelasi dan kontribusi drift kuanto ($-\rho\sigma_S\sigma_X$) vs volatilitas komposit compo ($\sigma_C$) di bidang 108 sel $(\sigma_X, \rho, K/S_0, T)$, diverifikasi silang oleh 3 mesin independen (Analitik, PDE 2D ADI, MC Girsanov) dan dampak P&L dynamic hedging saat tanda korelasi terbalik.
- **Syarat gagal eksplisit:** Proyek dinyatakan **gagal** bila:
  1. tanda terbalik korelasi ($\rho = +0.8$ vs $\rho = -0.8$, dan `FLIP` hedging) tidak terdeteksi pada Forward Quanto, European Quanto Call, sensitivitas $\partial V / \partial \rho$ (berlawanan tanda dengan Compo Call), atau defisit P&L hedging, **atau**
  2. hasil PDE 2D ADI / MC Girsanov gagal menyepakati rumus tertutup Quanto & Compo dalam toleransi terkunci.

## 4. Hipotesis & Koreksi Multiplisitas (Terkunci)

- Ukuran keluarga hipotesis: $m_{\text{fam}} = 10$ (`H1`–`H10`), $\alpha_{\text{fam}} = 0.05$, $\alpha_{\text{adj}} = 0.005$.
- Nilai kritis Bonferroni terkunci: `z_crit_bonf = 2.807033768343804`.
- Lantai SE (`QNT-14`): `se_floor = 1e-12`, batas `|t_stat| <= 1e3`, `|cohen_d| <= 50`.

## 5. 14 Kriteria Terkunci (`K01`–`K14`)

1. `K01` (`A1`–`A2`): $F_Q$ eksak (`<= 1e-12`), $F_C$ invarian terhadap $\rho$ (`<= 1e-12`), Put–Call Parity Quanto & Compo (`<= 1e-11`).
2. `K02` (`A3`–`A4`): Greeks analitik vs beda hingga (`rel_error <= 1e-5`), $\partial C_Q/\partial \rho < 0$ dan $\partial C_C/\partial \rho > 0$ pada $\sigma_X > 0$.
3. `K03` (`A5`–`A6`): PDE 2D ADI Craig–Sneyd cocok dengan rumus tertutup Quanto & Compo pada $\rho \in \{-0.6, 0.0, +0.6\}$ (`abs_error <= 2e-2`).
4. `K04` (`A7`–`A8`): Girsanov $\mathbb{E}^{\mathbb{Q}_f}[\Lambda_T] = 1$ dan harga Quanto Girsanov cocok dengan rumus tertutup & MC-$\mathbb{Q}_d$ dalam `3 * SE`.
5. `K05` (`H1`–`H2`): Pada $\sigma_X = 0.25, T = 2.0, K/S_0 = 1.0$, `F_Q(-0.8) > F_Q(+0.8)` dan `C_Q(-0.8) > C_Q(+0.8)` (`t >= 2.8070`).
6. `K06` (`H3`–`H4`): Pada $\sigma_X = 0.25$, `C_C(+0.8) > C_C(-0.8)` dan $|C_Q(-0.8) - C_Q(+0.8)|$ tumbuh signifikan saat $\sigma_X: 0.12 \to 0.25$ (`t >= 2.8070`).
7. `K07` (`H5`–`H6`): Digital Quanto Call mengikuti arah korelasi yang sama dengan European Quanto, dan $|F_Q(\rho) - F_Q(0)|$ meningkat saat $T: 0.5 \to 2.0$ (`t >= 2.8070`).
8. `K08` (`H7`–`H8`): Dynamic hedging `FLIP` ($\rho_{\text{real}}=+0.6, \rho_{\text{imp}}=-0.6$) mengalami defisit P&L signifikan dibanding hedging terkalibrasi (`t >= 2.8070`) dan CVaR 5% memburuk.
9. `K09` (`H9`): Plasebo `PLB_ZERO_CORR` ($\rho=0$): drift kuanto $= 0$ (`<= 1e-12`) dan MC tidak menolak harga tanpa penyesuaian korelasi (`|t| < 2.8070`).
10. `K10` (`H10`): Plasebo `PLB_ZERO_FXVOL` ($\sigma_X=0$): Quanto & Compo invarian terhadap $\rho$ (`<= 1e-12`), $\partial V / \partial \rho == 0$, runtuh ke BS standar.
11. `K11`: Peta 108 sel × 96 replikasi bebas NaN/Inf dan `logic_lines_total >= 3.000` (`logic_lines_non_catalog >= 2.800`).
12. `K12`: Detektor `hampa` teruji di `tests/selftest.test.ts`.
13. `K13`: `grid_checksum_fnv1a` bit-identik untuk `--workers 1, 2, 4, 8`.
14. `K14`: Skema `results.json` (`8` anchors, `10` hypotheses, `node_major_version`), `npm test` 1 tes lulus, `0` runtime deps, `dist/` tidak terlacak, `check_project_standard.py` 0 pelanggaran.
