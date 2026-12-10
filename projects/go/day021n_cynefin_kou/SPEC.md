# SPEC — Cynefin (day021n, Q06)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Cynefin (`day021n`, Go 1.22+ stdlib murni, 0 `require` eksternal)
- **Konsep:** Q06 — Model lompatan eksponensial ganda Kou (2002), empat mesin harga independen, dan divergensi terhadap Merton (1976) pada momen ke-1 dan ke-2 yang dicocokkan.
- **Pertanyaan tunggal:** *Apakah empat mesin independen (transformasi/inversi, COS, PIDE, Monte Carlo eksak) sepakat tentang harga opsi Kou, dan seberapa besar harga sayap, kemiringan implied volatility (IV), skewness, dan excess kurtosis Kou berbeda dari Merton yang dicocokkan pada momen ke-1 dan ke-2 ukuran lompatan?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar dan tanpa jaringan.
- **Seed pilot:** `pilot_seed = 2026121099`; **Seed final:** `seed = 2026121014`.

## 2. Rumusan Model & Pencocokan Momen

- **Kou (2002):** $\frac{dS}{S} = (r - q - \lambda \zeta_K)\,dt + \sigma\,dW + d\!\left(\sum_{i \le N_t}(e^{Y_i}-1)\right)$, $\zeta_K = \frac{p\eta_1}{\eta_1-1} + \frac{(1-p)\eta_2}{\eta_2+1} - 1$, $\eta_1 > 1, \eta_2 > 0$.
  - Eksponen karakteristik: $\psi_K(u) = iu(r - q - \frac{1}{2}\sigma^2 - \lambda\zeta_K) - \frac{1}{2}\sigma^2 u^2 + \lambda\!\left(\frac{p\eta_1}{\eta_1 - iu} + \frac{(1-p)\eta_2}{\eta_2 + iu} - 1\right)$.
- **Merton (1976) dengan pencocokan momen keras:**
  - $m_1 = \mathbb{E}[Y] = \frac{p}{\eta_1} - \frac{1-p}{\eta_2}$, $m_2 = \mathbb{E}[Y^2] = \frac{2p}{\eta_1^2} + \frac{2(1-p)}{\eta_2^2}$.
  - $\mu_J = m_1$, $\sigma_J^2 = m_2 - m_1^2$, $\zeta_M = e^{\mu_J + \sigma_J^2/2} - 1$.
  - Varians log-return $\kappa_2 = \sigma^2 T + \lambda T m_2$ identik; selisih mean log-return analitik $= -\lambda T (\zeta_K - \zeta_M)$.
- **Kumulan analitik:** $\kappa_n = \lambda T \mathbb{E}[Y^n]$ ($n \ge 3$), skewness $= \kappa_3 / \kappa_2^{3/2}$, excess kurtosis $= \kappa_4 / \kappa_2^2$; titik nol skewness Kou $p^* = \eta_1^3 / (\eta_1^3 + \eta_2^3)$.

## 3. Empat Mesin Independen & Resolusi Numerik

1. **Mesin 1 (`internal/transform/`):** Rute utama transformasi Laplace wrt $T$ (4 akar karakteristik Kou + sistem $4\times 4$) diinversi dengan Gaver–Stehfest (`N = 14` memakai `math/big.Float` 160-bit) gagal pada pemeriksaan $\lambda = 0$ terhadap Black–Scholes (`err = 1.843e-07 > 1e-8` akibat batas presisi Gaver–Stehfest di $N=14$), sehingga sesuai aturan proyek rute cadangan **inversi Fourier Gil-Pelaez** adaptif diaktifkan (`RouteUsed = "gil_pelaez"`, label `method: "independent_method"`).
2. **Mesin 2 (`internal/cos/`):** Fang–Oosterlee COS, $L = 12.0$, $N = 512$ (uji konvergensi $N \in \{128, 256, 512, 1024\}$), Greeks analitik cosinus.
3. **Mesin 3 (`internal/pide/`):** PIDE 1D IMEX Crank–Nicolson (`N_x = 801`, `N_t = 160`, domain $[-2.5, 2.5]$), Rannacher 4 setengah-langkah Implicit Euler, cell-averaging payoff, predictor-corrector orde-2 + integrasi produk eksponensial eksak $O(N_x)$ rekursif; dilarang mengimpor `cos` atau `transform`.
4. **Mesin 4 (`internal/mc/`):** MC eksak tanpa bias diskretisasi waktu (`M = 128` pasangan antitetik = `256` lintasan per replikasi, `R = 480` replikasi per sel), `SplitMix64` $\to$ `xoshiro256++`, control variate $e^{-rT}S_T$ ($\beta_{\text{CV}} = 0.5$), CRN untuk Kou $-$ Merton; dilarang mengimpor `cos` atau `transform`.

## 4. Grid 540 Sel (`360` Nontrivial + `180` Plasebo)

- Parameter dasar: $S_0 = 100, r = 0.05, q = 0.01, \sigma = 0.16$.
- $\lambda \in \{0.0, 1.5, 4.0\}$ (3) $\times$ $p \in \{0.20, 0.40, 0.70\}$ (3) $\times$ $(\eta_1, \eta_2) \in \{(15, 10), (10, 6), (6, 4)\}$ (3) $\times$ $K/S_0 \in \{0.75, 0.90, 1.00, 1.10, 1.25\}$ (5) $\times$ $T \in \{0.10, 0.25, 0.50, 1.00\}$ (4) = `540` sel (`360` nontrivial, `180` plasebo $\lambda = 0$).

## 5. Jangkar `A1`–`A10` & Hipotesis `H1`–`H12` (Bonferroni Terkunci)

- `A1`: $\phi(0) = 1$, $\psi(-i) = r - q$ (`<= 1e-12`, `exact`).
- `A2`: Paritas put-call (`<= 1e-10` analitik/COS/transformasi, `<= 1e-4` PIDE, `exact`).
- `A3`: Limit $\lambda = 0$ ke BS (`<= 1e-8` COS/transformasi, `<= 5e-3` PIDE, `exact`).
- `A4`: Merton COS vs deret Poisson-BS (`<= 1e-8`, `analytic`).
- `A5`: Kou COS vs Mesin 1 (`<= 1e-6`, `independent_method`).
- `A6`: Kou COS vs PIDE (`<= 5e-3`, `independent_method`).
- `A7`: MC eksak vs COS (`|z| < z_crit_A`, $m_A = 540$, `z_crit_A = 3.914`, `independent_method`).
- `A8`: Greeks COS vs beda hingga sentral (`rel_error <= 1e-5`, `analytic`).
- `A9`: Momen analitik varians sama (`<= 1e-12`), selisih mean $= -\lambda T(\zeta_K - \zeta_M)$ (`<= 1e-12`), kumulan vs $\psi$ (`<= 1e-6`, `exact`).
- `A10`: Solver IV bolak-balik & $\lambda=0 \implies \sigma$ (`<= 1e-10`, `exact`).
- **Hipotesis `H1`–`H12`:** $m = 12$, $\alpha_{\text{fam}} = 0.05$, uji dua sisi, `z_crit = InvNormCDF(1 - 0.05/24) = 2.8653...`. Lantai SE `1e-12`, `|t_stat| <= 1e3`, `|cohen_d| <= 50`.
- **Bagian unik & syarat gagal:** Peta divergensi `360` sel nontrivial; gagal bila (a) `|t| < z_crit` pada H1 & H2 bersama, atau (b) 4 mesin gagal sepakat pada `A5`/`A6`/`A7` di daerah valid, atau (c) selisih varians `A9` tidak nol.

## 6. 14 Kriteria `K01`–`K14`

- `K01` Struktur grid (`540` sel, `R=480`, `360/180`, 0 NaN/Inf).
- `K02` `A1`, `A2`; `K03` `A3`, `A4`, `A10`; `K04` `A5`, `A6` + orde PIDE; `K05` `A7`, `A8`; `K06` `A9`.
- `K07` `H1`, `H2`, `H10`; `K08` `H3`, `H4`; `K09` `H5`, `H6`; `K10` `H7`, `H8`, `H9`; `K11` `H11`, `H12` + plasebo CRN bit-demi-bit.
- `K12` Bagian unik & evaluasi syarat gagal (a)–(c).
- `K13` Detektor `hampa` teruji di selftest & sel `SE < 1e-12` tercatat di `vacuous_flags`.
- `K14` Determinisme, paritas worker `1/2/4/8`, `spec_sha256`, independensi paket, `<= 60` berkas, `1` tes, `go vet`, `-race`, `check_project_standard`.
