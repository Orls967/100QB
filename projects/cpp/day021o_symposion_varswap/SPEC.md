# SPEC — Symposion (`day021o`, Q10)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Symposion (`day021o`, C++20 stdlib murni, `0` pustaka eksternal).
- **Konsep:** Q10 — Replikasi variance swap lewat portofolio opsi OTM pada strike diskret, diukur terhadap varians wajar Heston yang tertutup.
- **Pertanyaan tunggal:** *Seberapa besar bias replikasi variance swap muncul dari jarak strike yang diskret dan dari sayap yang dipotong, apakah bias itu mengikuti prediksi yang ditulis di muka, dan bagaimana parameter Heston (vol-of-vol, korelasi, kecepatan reversi) menggeser pemotongan yang dibutuhkan?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar dan tanpa jaringan.
- **Seed:** `pilot_seed = 2026121077`, `seed = 2026121015`.

## 2. Model Heston & Penurunan Varians Wajar Tertutup

Di bawah ukuran *risk-neutral* $\mathbb{Q}$ dengan $S_0 = 100, r = 0.03, q = 0.01, F = S_0 e^{(r-q)T}$:

$$dS_t = (r - q) S_t\,dt + \sqrt{v_t} S_t\,dW_{1,t}, \qquad dv_t = \kappa(\theta - v_t)\,dt + \xi \sqrt{v_t}\,dW_{2,t}, \qquad d\langle W_1, W_2 \rangle_t = \rho\,dt$$

1. **Varians wajar kontinu tertutup (`K_var`):** Karena $\mathbb{E}[v_t] = \theta + (v_0 - \theta)e^{-\kappa t}$, maka varians wajar tahunan:
   $$K_{\text{var}}(T) = \frac{1}{T}\mathbb{E}\!\left[\int_0^T v_t\,dt\right] = \theta + (v_0 - \theta)\frac{1 - e^{-\kappa T}}{\kappa T}$$
   Pada kasus Black–Scholes ($\xi = 0, v_0 = \theta = \sigma^2$), $K_{\text{var}}(T) = \sigma^2$ persis.
2. **Identitas kontrak log:** Menggunakan lema Itô pada $\ln S_t$, $d(\ln S_t) = \left(r - q - \frac{1}{2}v_t\right)dt + \sqrt{v_t}\,dW_{1,t}$, sehingga:
   $$\frac{1}{T}\mathbb{E}\!\left[\int_0^T v_t\,dt\right] = \frac{2}{T}\!\left((r - q)T - \mathbb{E}\!\left[\ln\frac{S_T}{S_0}\right]\right) = -\frac{2}{T}\mathbb{E}\!\left[\ln\frac{S_T}{F}\right]$$
   dengan $\mathbb{E}[\ln(S_T/S_0)] = -i\,\varphi'_{\ln(S_T/S_0)}(0)$ dari fungsi karakteristik Heston ("little trap" Albrecher 2007).

## 3. Rumus Replikasi Diskret & Penanganan Simpul `F`

Dari formula Carr–Madan / Demeterfi–Derman–Kamal–Zou untuk sembarang titik pisah $K_0 > 0$:

$$\ln\frac{S_T}{F} = \frac{S_T - K_0}{K_0} - \int_0^{K_0} \frac{(K - S_T)^+}{K^2}\,dK - \int_{K_0}^\infty \frac{(S_T - K)^+}{K^2}\,dK + \ln\frac{K_0}{F}$$

Ambil ekspektasi di bawah $\mathbb{Q}$ ($\mathbb{E}[S_T] = F$):

$$K_{\text{var}}(T) = \frac{2}{T}\!\left(\frac{F}{K_0} - 1 - \ln\frac{F}{K_0}\right) + \frac{2 e^{rT}}{T}\!\left(\int_0^{K_0} \frac{P(K)}{K^2}\,dK + \int_{K_0}^\infty \frac{C(K)}{K^2}\,dK\right)$$

- **Aturan grid & simpul $K_0$:** Untuk jarak strike $\Delta K$ dan sayap $[K_{\text{lo}}, K_{\text{hi}}] = [F e^{-L}, F e^{+L}]$, pilih $K_0 = \text{round}(F/\Delta K)\cdot \Delta K$ sebagai simpul pisah terdekat $F$ (bukan $F$ itu sendiri, kecuali bila $F$ kelipatan $\Delta K$). Grid interior adalah $K_i = K_0 + i\Delta K \in (K_{\text{lo}}, K_{\text{hi}})$, ditambah panel ujung $[K_{\text{lo}}, K_{i_{\min}}]$ dan $[K_{i_{\max}}, K_{\text{hi}}]$ dengan aturan trapesium pada $[K_{\text{lo}}, K_0]$ ($P(K)/K^2$) dan $[K_0, K_{\text{hi}}]$ ($C(K)/K^2$) secara terpisah agar fungsi integrasi tetap $C^\infty$ di masing-masing setengah-interval dan menghasilkan galat diskretisasi murni $O(\Delta K^2)$.
- **Prediksi bias pemotongan (`bias_trunc_pred`):**
  $$\text{bias}_{\text{trunc}}(L) = -\frac{2 e^{rT}}{T}\!\left(\int_0^{F e^{-L}} \frac{P(K)}{K^2}\,dK + \int_{F e^{+L}}^\infty \frac{C(K)}{K^2}\,dK\right)$$
  dihitung terpisah dengan kuadratur Gauss–Legendre komposit berpresisi tinggi.

## 4. Himpunan Parameter, Grid 500 Sel, dan Anggaran

- **Parameter (`S0=100, r=0.03, q=0.01`):**
  - `P1`: $\kappa=2.0, \theta=0.04, \xi=0.30, \rho=-0.7, v_0=0.06$
  - `P2`: $\kappa=2.0, \theta=0.04, \xi=0.80, \rho=-0.7, v_0=0.06$ (Feller dilanggar)
  - `P3`: $\kappa=0.5, \theta=0.04, \xi=0.40, \rho=-0.7, v_0=0.06$
  - `P4`: $\kappa=2.0, \theta=0.04, \xi=0.30, \rho=0.0, v_0=0.06$
  - `P5`: $\kappa=2.0, \theta=0.04, \xi=0.30, \rho=-0.7, v_0=0.02$
  - `P0` (plasebo): $\kappa=2.0, \theta=0.04, \xi=0.0, \rho=0.0, v_0=0.04$ ($K_{\text{var}} = 0.04$)
- **Grid Replikasi (`500` sel):** `{P1..P5}` (5) $\times$ $T \in \{0.25, 0.5, 1.0, 2.0\}$ (4) $\times$ $\Delta K/S_0 \in \{0.04, 0.02, 0.01, 0.005, 0.0025\}$ (5) $\times$ $L \in \{0.5, 1.0, 1.5, 2.0, 3.0\}$ (5).
- **Monte Carlo QE Andersen (`20` kombinasi + `P0`):** `R = 48` replikasi independen, `M = 2000` lintasan per replikasi, `N_steps = 1008 * T` ($\ge 4 \cdot 252 \cdot T$).
- **Resolusi Mesin Harga:**
  - **Gil–Pelaez:** formulasi *little trap*, kuadratur Gauss–Legendre 64-titik pada 6 subinterval $[0, 2, 10, 40, 120, 400, 800]$ (`384` titik).
  - **COS Fang–Oosterlee:** $N_{\text{cos}} = 2048$, rentang $[c_1 - \max(20\sqrt{c_2}, w_{\min}),\, c_1 + \max(20\sqrt{c_2}, w_{\min})]$.

## 5. Jangkar `A1`–`A8` & Hipotesis `H1`–`H8` (Bonferroni Terkunci)

- `A1`: $\varphi(0)=1$ & $\mathbb{E}[S_T]=F$ (`<= 1e-10`, `exact`).
- `A2`: Paritas put-call Gil–Pelaez & COS (`<= 1e-8`, `exact`).
- `A3`: Gil–Pelaez vs COS di seluruh grid (`<= 1e-7`, `independent_method`).
- `A4`: `K_var` tertutup vs turunan $\varphi$ (`<= 1e-8`, `independent_method`).
- `A5`: Replikasi halus ($\Delta K/S_0 = 0.0005, L = 4.0$) vs `K_var` (`<= 1e-6`, `analytic`).
- `A6`: Plasebo `P0` ($\xi = 0$): `K_var = 0.04` (`<= 1e-12`) & replikasi sesuai prediksi diskretisasi (`exact`).
- `A7`: MC varians terintegrasi vs `K_var` pada 20 kombinasi (`|z| < z_crit`, $m=20, \alpha_{\text{fam}}=0.05, z_{\text{crit}} = \Phi^{-1}(1 - 0.05/40) \approx 3.02334$, `independent_method`).
- `A8`: Solver IV bolak-balik (`<= 1e-10`, `exact`).
- **Hipotesis `H1`–`H8`:**
  - `H1`: Kemiringan regresi $\log|\text{bias}|$ vs $\log\Delta K$ pada $L=3.0$ berada di `[1.7, 2.3]` untuk semua 20 kombinasi.
  - `H2`: $|\text{bias}_{\text{trunc}} - \text{prediksi}| \le 0.20 |\text{prediksi}|$ untuk semua sel dengan $|\text{prediksi}| \ge 10^{-6}$.
  - `H3`: $|\text{bias}|(L)$ tidak naik saat $L$ naik (toleransi `1e-12`).
  - `H4`: MC varians terintegrasi tak bias ($|t| < z_{\text{crit}}$ pada semua 20 kombinasi).
  - `H5`: $K_{\text{var}} - \sigma_{\text{ATM}}^2$ lebih besar pada `P1` ($\rho=-0.7$) daripada `P4` ($\rho=0$) untuk semua $T$.
  - `H6`: $K_{\text{var}}(T)$ monoton menuju $\theta$ saat $T$ naik (tertutup & replikasi halus).
  - `H7`: $L_{\min}(\text{P2}) \ge L_{\min}(\text{P1})$ pada $T = 2.0$, $\Delta K/S_0 = 0.0025$, $|\text{bias}| < 10^{-4}$.
  - `H8`: Plasebo `P0` ($\xi=0$): selisih tertutup `<= 1e-12` dan detektor `hampa` menyala (`se < 1e-12` tercatat di `vacuous_flags`).
- **Syarat gagal utama:** (a) orde $\Delta K$ di luar `[1.7, 2.3]`, (b) bias pemotongan menyimpang $> 20\%$ dari prediksi saat $|\text{prediksi}| \ge 10^{-6}$, atau (c) `A5` gagal.
