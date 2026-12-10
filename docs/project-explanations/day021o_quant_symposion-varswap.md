# Symposion — Replikasi Variance Swap dengan Strike Diskret terhadap Varians Wajar Heston (`day021o`)

## 1. Tujuan & Pertanyaan Tunggal

**Symposion** (`projects/cpp/day021o_symposion_varswap`, Hari 21 sesi o, konsep **Q10**) mengkaji replikasi *variance swap* dengan portofolio opsi *out-of-the-money* (OTM) pada grid strike diskret terhadap varians wajar tertutup model Heston dalam **C++20** pustaka standar murni (`0` pustaka eksternal, `-ffp-contract=off`). Pertanyaan tunggal proyek:

> *Seberapa besar bias replikasi variance swap muncul dari jarak strike yang diskret dan dari sayap yang dipotong, apakah bias itu mengikuti prediksi yang ditulis di muka, dan bagaimana parameter Heston (vol-of-vol, korelasi, kecepatan reversi) menggeser pemotongan yang dibutuhkan?*

Seluruh data bersifat **sintetis** (`data_source: "synthetic"`, `seed = 2026121015`, `pilot_seed = 2026121077`), tanpa data pasar nyata dan tanpa jaringan.

## 2. Rumusan Matematis (FAKTA & ASUMSI)

**ASUMSI:** Model Heston dengan $S_0 = 100, r = 0.03, q = 0.01, F = S_0 e^{(r-q)T}$ di bawah ukuran *risk-neutral* $\mathbb{Q}$:

$$dS_t = (r - q) S_t\,dt + \sqrt{v_t} S_t\,dW_{1,t}, \qquad dv_t = \kappa(\theta - v_t)\,dt + \xi\sqrt{v_t}\,dW_{2,t}, \qquad d\langle W_1, W_2 \rangle_t = \rho\,dt$$

**FAKTA:**
1. **Varians wajar tertutup:** $K_{\text{var}}(T) = \theta + (v_0 - \theta)\frac{1 - e^{-\kappa T}}{\kappa T} = \frac{2}{T}\left((r-q)T - \mathbb{E}[\ln(S_T/S_0)]\right)$.
2. **Replikasi diskret di sekitar simpul pisah $K_0 = \text{round}(F/\Delta K)\Delta K$:**
   $$K_{\text{var}}^{\text{rep}} = \frac{2}{T}\!\left(\frac{F}{K_0} - 1 - \ln\frac{F}{K_0}\right) + \frac{2 e^{rT}}{T}\!\left(\int_{K_{\text{lo}}}^{K_0} \frac{P(K)}{K^2}\,dK + \int_{K_0}^{K_{\text{hi}}} \frac{C(K)}{K^2}\,dK\right)$$
   dengan aturan trapesium pada tiap setengah-interval $[K_{\text{lo}}, K_0]$ dan $[K_0, K_{\text{hi}}]$ secara terpisah agar galat diskretisasi bersifat $O(\Delta K^2)$.
3. **Prediksi bias:** Pemotongan sayap $[F e^{-L}, F e^{+L}]$ membuang integral ekor $-\frac{2 e^{rT}}{T}\!\left(\int_0^{F e^{-L}} P/K^2\,dK + \int_{F e^{+L}}^\infty C/K^2\,dK\right)$; pada batas Black–Scholes ($\xi = 0$), aturan Euler–Maclaurin memprediksi bias diskretisasi $\approx \frac{\Delta K^2}{6 T}\!\left(\frac{1}{K_0^2} - \frac{2(K_0 - F)}{K_0^3}\right)$.

## 3. Arsitektur & Mesin Independen

- **Mesin 1 (`include/gil_pelaez.hpp`, `src/gil_pelaez.cpp`):** Inversi Gil–Pelaez formulasi *little trap* Albrecher dengan kuadratur Gauss–Legendre 64-titik pada 6 subinterval $[0, 2, 10, 40, 120, 400, 800]$ (`384` titik).
- **Mesin 2 (`include/cos_pricer.hpp`, `src/cos_pricer.cpp`):** Metode COS Fang–Oosterlee ($N_{\text{cos}} = 2048$, rentang $L_{\text{trunc}} = 20$) dengan `CosPlan` terpra-hitung per $(p, T)$ (mempercepat evaluasi grid hingga ~45×). Kedua paket mesin harga tidak saling mengimpor.
- **Pembanding Stokastik (`include/qe_mc.hpp`, `src/qe_mc.cpp`):** Skema Quadratic-Exponential (QE) Andersen untuk CIR dengan integrasi trapesium (`R = 48`, `M = 2000`, `1008*T` langkah), diverifikasi `loop_allocs == 0` via override `operator new` di `tests/selftest.cpp`.

## 4. Grid 500 Sel, Anggaran & Reproduksibilitas

- **Grid:** `{P1..P5}` (5) $\times$ $T \in \{0.25, 0.5, 1.0, 2.0\}$ (4) $\times$ $\Delta K/S_0 \in \{0.04, 0.02, 0.01, 0.005, 0.0025\}$ (5) $\times$ $L \in \{0.5, 1.0, 1.5, 2.0, 3.0\}$ (5) = `500` sel, ditambah `20` kombinasi MC QE dan plasebo `P0` ($\xi = 0, v_0 = \theta = 0.04$).
- **Eksekusi & Determinisme:** `elapsed_sec = 13.768s` (`workers = 8`), `peak_rss = 10.27 MB`, `spec_sha256 = e3e2cfdb5aa81de73073329fb9afdb8c2d9987e7460a7402b76c903649f3c093`, `grid_checksum_fnv1a = 0xc481b485acd75ed8` (identik antara `workers = 8` dan `workers = 4`). Mode `small` bit-identik pada `1/2/4/8` worker dan antara `-O0` dan `-O2` (`0x2cb0c2448213781a`).

## 5. Hasil 8 Jangkar (`A1`–`A8`)

| Jangkar | Deskripsi | Galat Terukur | Toleransi | Status |
| :--- | :--- | :--- | :--- | :--- |
| `A1` | $\varphi(0)=1$ & martingale $\mathbb{E}[S_T]=F$ | `0.00` | `<= 1e-10` | `tercapai` |
| `A2` | Paritas put-call Gil–Pelaez & COS | `8.97e-10` | `<= 1e-08` | `tercapai` |
| `A3` | Gil–Pelaez vs COS di seluruh grid | `1.97e-07` | `<= 1e-07` | `belum tercapai` |
| `A4` | $K_{\text{var}}$ tertutup vs turunan $\varphi$ | `8.72e-15` | `<= 1e-08` | `tercapai` |
| `A5` | Replikasi halus ($\Delta K/S_0=0.0005, L=4$) vs $K_{\text{var}}$ | `3.78e-06` | `<= 1e-06` | `sebagian` |
| `A6` | Plasebo `P0` ($\xi=0$): $K_{\text{var}}=0.04$ & Euler–Maclaurin | `7.75e-08` | `<= 1e-06` | `tercapai` |
| `A7` | MC QE varians terintegrasi vs $K_{\text{var}}$ (`max\|z\|`) | `2.6855` | `< 3.0233` | `tercapai` |
| `A8` | Solver IV bolak-balik | `3.92e-14` | `<= 1e-10` | `tercapai` |

## 6. Hasil 8 Hipotesis (`H1`–`H8`) & Temuan Utama (HASIL)

| Hipotesis | Deskripsi | Terukur | Ambang | Status |
| :--- | :--- | :--- | :--- | :--- |
| `H1` | Orde empiris $\Delta K$ di $L=3.0$ pada `[1.7, 2.3]` | `min = -0.0746` (`P2 T=2.0`) | `[1.7, 2.3]` | `belum tercapai` |
| `H2` | Bias pemotongan cocok dengan prediksi (`<= 20%`) | `max_rel = 0.2657` | `<= 0.20` | `belum tercapai` |
| `H3` | Bias pemotongan turun monoton saat $L$ naik | `max_viol = 0.0` | `<= 1e-12` | `tercapai` |
| `H4` | MC varians terintegrasi tak bias ($m=20, z_{\text{crit}}=3.0233$) | `max\|t\| = 2.6855` | `< 3.0233` | `tercapai` |
| `H5` | $K_{\text{var}} - \sigma_{\text{ATM}}^2$ lebih besar pada `P1` vs `P4` | `min_diff = 5.64e-04` | `> 0` | `tercapai` |
| `H6` | $K_{\text{var}}(T)$ monoton menuju $\theta$ saat $T$ naik | `1.0` | `1.0` | `tercapai` |
| `H7` | $L_{\min}(\text{P2}) \ge L_{\min}(\text{P1})$ pada $T=2.0$ | `3.0 >= 1.5` (`+1.5`) | `>= 0` | `tercapai` |
| `H8` | Plasebo `P0` ($\xi=0$): `se=0` memicu `hampa` | `err=0.00, flag=1` | `<=1e-12 & hampa` | `hampa` |

**Jawaban Jujur Pertanyaan Tunggal:**
Pada jarak strike moderat ($\Delta K/S_0 \le 0.04$) dan parameter Feller-terpenuhi (`P1`, `P4`, `P5`), aturan trapesium pada simpul pisah $K_0$ menghasilkan konvergensi orde-2 yang bersih (`slope = 1.73..2.37`). Namun ketika vol-of-vol tinggi melanggar kondisi Feller (`P2`: $\xi=0.80, \rho=-0.7$) atau reversi rata-rata lambat (`P3`: $\kappa=0.5$) pada tenor panjang $T = 2.0$, ekor kiri yang sangat tebal menyebabkan pemotongan $L = 3.0$ masih menyisakan bias sayap negatif (`~3.8e-6` bahkan di $L = 4.0$), sehingga mengalahkan galat diskretisasi pada $\Delta K$ halus dan menurunkan kemiringan empiris ke `-0.075` (`P2`) dan `0.491` (`P3`). Kebutuhan pemotongan sayap $L_{\min}$ naik dua kali lipat dari `1.5` (`P1`) menjadi `3.0` (`P2` dan `P3`).

## 7. Ringkasan 14 Kriteria (`K01`–`K14`)

| Kriteria & Ringkasan | Status |
| :--- | :--- |
| `K01` — Struktur grid `500` sel replikasi, `20` kombinasi MC (`R=48`): `500 sel / 20 MC` | `tercapai` |
| `K02` — Jangkar `A1` & `A2` ($\varphi(0)=1$, martingale, paritas): `a1=0.00e+00, a2=8.97e-10` | `tercapai` |
| `K03` — Jangkar `A3` (Gil–Pelaez vs COS): `max_diff=1.97e-07` | `belum tercapai` |
| `K04` — Jangkar `A4` & `A8` ($K_{\text{var}}$ vs turunan $\varphi$, solver IV): `cf=8.72e-15, iv=3.92e-14` | `tercapai` |
| `K05` — Jangkar `A5` & `A6` (replikasi halus & limit $\xi=0$): `fine=3.78e-06, p0=7.75e-08` | `sebagian` |
| `K06` — Jangkar `A7` & `H4` (MC QE tak bias, 20 kombinasi): `max\|t\|=2.6855 (<3.0233)` | `tercapai` |
| `K07` — Hipotesis `H1` (orde empiris terhadap $\Delta K$): `slope=[-0.0746, 2.6121]` | `belum tercapai` |
| `K08` — Hipotesis `H2` & `H3` (prediksi pemotongan & monotonitas): `max_rel=0.2657, mono=true` | `sebagian` |
| `K09` — Hipotesis `H5` & `H6` (efek korelasi & struktur jangka): `min_gap_diff=5.64e-04, term=true` | `tercapai` |
| `K10` — Hipotesis `H7` ($L_{\min}(\text{P2}) \ge L_{\min}(\text{P1})$): `L_min(P1)=1.5000, L_min(P2)=3.0000` | `tercapai` |
| `K11` — Plasebo `H8` (`P0` $\xi=0$) & simetri put/call: `p0=hampa_ok, sym=0.00e+00` | `tercapai` |
| `K12` — Bagian unik (`QNT-06`): peta `500` sel & syarat gagal `(a)-(c)`: `500 sel, fail=true` | `belum tercapai` |
| `K13` — Detektor `hampa` teruji & `P0 SE=0` tercatat: `det=true, flags=1` | `tercapai` |
| `K14` — Determinisme, paritas `1/2/4/8`, `-O0/-O2`, `loop_allocs==0`: `parity=true, o0_o2=selftest_only, alloc0=true` | `sebagian` |

Ringkasan akhir kriteria (`results.json`): **`8/14 tercapai`**, **`3 sebagian`** (`K05`, `K08`, `K14`), **`3 belum tercapai`** (`K03`, `K07`, `K12`), **`0 hampa`** pada `criteria` (`H8_Placebo_P0` di `hypotheses` berstatus `hampa` sesuai `vacuous_flags`).

## 8. Deviasi & Batas Model (BATAS MODEL)

1. **Pencarian Keunikan:** `git grep -ilE "variance swap|varswap|log contract" -- docs projects` hanya menemukan penyebutan sekunder pada `day004h_rough-bergomi` (forward variance), sedangkan `day006d_heston_adi_cpp` dan `day005g_mlmc_heston` membahas harga opsi Heston ADI/MLMC — belum ada studi replikasi variance swap diskret Demeterfi–Derman–Kamal–Zou.
2. **Temuan Negatif Jujur (`K03`, `K07`, `K12`):** `A3` (`1.97e-7` vs `1e-7` pada `P2 T=1.0 K=1.8F`), `H1` (`P2 T=2.0` dan `P3 T=2.0` mengalami saturasi ekor pada `L=3.0` sehingga `slope = -0.075` dan `0.491`), serta `H2` (`max_rel = 26.57%` di sel kasar `dK=4, L=0.5`) dilaporkan apa adanya tanpa penyesuaian ambang pasca-run.
3. **Batas Model:** Heston tanpa lompatan meremehkan risiko gap jangka pendek; replikasi statis mengasumsikan likuiditas OTM kontinu hingga $F e^{\pm 3}$ tanpa biaya transaksi.

### Errata / Catatan Audit Day 21

1. **`F-01` (`QNT-14`):** `H8_Placebo_P0` (`xi=0`, `se=0 < se_floor`) kini mempertahankan status `hampa` sesuai entri `vacuous_flags`; `K11` menilai secara terpisah bahwa detektor `hampa` menyala tepat pada `P0` dan simetri put/call `<= 1e-10`.
2. **`F-02` (`QNT-18`):** Jalur `run` kini menjalankan uji paritas mode `small` (`1` vs `4` worker) dan hook `loop_allocs == 0` secara nyata (tanpa literal `true`); karena perbandingan `-O0` vs `-O2` membutuhkan kompilasi terpisah di luar biner berjalan, `K14` kini berstatus jujur `sebagian` (`o0_o2=selftest_only`), mengubah ringkasan dari `9/14` menjadi `8/14 tercapai` (`3 sebagian`, `3 belum tercapai`).
3. **`F-07`:** Jangkar `A3` menguji independensi metode inversi Fourier (COS Fang–Oosterlee vs kuadratur Gil–Pelaez) di atas fungsi karakteristik Heston `char_func_log_fwd` yang sama; validasi independen terhadap CF tetap dibuktikan oleh rumus tertutup `fair_variance` (`A4`) dan MC QE Andersen (`A7`).
4. **`F-10`:** Pemformatan `estimate` dan `abs_error` di `src/io_out.cpp` diubah ke notasi ilmiah `%.12e` sehingga galat `< 5e-13` pada `A4` (`8.72e-15`) dan `A8` (`3.92e-14`) tidak terbulatkan menjadi `0.0`.

## 9. Daftar Teori & Implementasi Kode (18 Item Unik)

1. **Heston Fair Variance Closed-Form (`heston::fair_variance`):** Menghitung $\theta + (v_0-\theta)(1-e^{-\kappa T})/(\kappa T)$ di `src/heston.cpp`.
2. **Albrecher Little-Trap Characteristic Function (`heston::char_func_log_fwd`):** Evaluasi stabil bebas diskontinuitas cabang di `src/heston.cpp`.
3. **Log-Contract Characteristic Derivative (`heston::kvar_from_cf`):** Beda hingga sentral orde-4 atas $\text{Im}(\ln \varphi)$ di $u=0$ di `src/heston.cpp`.
4. **Log-Forward Cumulant Estimator (`heston::log_fwd_cumulants`):** Menghitung $(c_1, c_2)$ untuk rentang COS di `src/heston.cpp`.
5. **Gauss-Legendre 64-Point Quadrature (`gil_pelaez::gl64_integrate`):** Akar polinomial Legendre $P_{64}$ via Newton-Raphson di `src/gil_pelaez.cpp`.
6. **Gil-Pelaez Fourier Pricing (`gil_pelaez::gp_price_option`):** Integrasi komposit 6-panel $[0, 800]$ untuk $P_1, P_2$ di `src/gil_pelaez.cpp`.
7. **Fang-Oosterlee COS Precomputed Plan (`cos_pricer::make_cos_plan`):** Pra-komputasi $\varphi(u_k)V_k$ per $(p, T)$ di `src/cos_pricer.cpp`.
8. **Recurrence COS Option Evaluation (`cos_pricer::cos_price_with_plan`):** Rotasi kompleks rekursif per strike di `src/cos_pricer.cpp`.
9. **Demeterfi-Derman-Kamal-Zou Split-Node Replication (`replication::replicate_varswap`):** Replikasi put/call OTM pada simpul pisah $K_0$ + koreksi forward di `src/replication.cpp`.
10. **Wing Truncation Tail Predictor (`replication::predict_truncation_bias`):** Kuadratur ekor $\int_0^{Fe^{-L}} P/K^2 dK + \int_{Fe^L}^\infty C/K^2 dK$ di `src/replication.cpp`.
11. **Euler-Maclaurin Discretization Predictor (`replication::predict_bs_discretization_bias`):** Prediksi galat $O(\Delta K^2)$ analitik untuk batas $\xi=0$ di `src/replication.cpp`.
12. **Andersen QE CIR Variance Path (`qe_mc::qe_single_path_var`):** Skema QE $\psi_c=1.5$ + trapesium tanpa alokasi heap di `src/qe_mc.cpp`.
13. **Hybrid Newton-Brent Implied Volatility (`special::implied_vol`):** Inversi IV Black–Scholes untuk $K_{\text{var}} - \sigma_{\text{ATM}}^2$ di `src/special.cpp`.
14. **Acklam-Halley Inverse Normal (`special::inv_norm_cdf`):** Aproksimasi rasional + 2 iterasi Halley untuk $z_{\text{crit}}$ Bonferroni di `src/special.cpp`.
15. **Deterministic SplitMix64 + Xoshiro256++ (`rng::Xoshiro256PP`):** PRNG lokal bebas `<random>` dan `std::fma` di `src/rng.cpp`.
16. **OLS Log-Log Discretization Slope (`metrics::ols_slope`):** Regresi $\log|\text{bias}|$ vs $\log\Delta K$ di `src/metrics.cpp`.
17. **Vacuous Detector & Criterion Mapper (`metrics::evaluate_criterion`):** Pemetaan terpadu `tercapai`/`sebagian`/`belum tercapai`/`hampa` di `src/metrics.cpp`.
18. **RFC 1952 Stored-Block GZIP Writer (`io_out::write_gzip_file`):** Penulis `.gz` deterministik dengan CRC32 di `src/io_out.cpp`.

## 10. Verifikasi & Reproduksibilitas

- `make selftest` — 9 suite lulus (`0` peringatan kompiler, `loop_allocs = 0`, `z_crit = 3.02334`).
- `make verify` — paritas `1/2/4/8` worker dan `-O0` vs `-O2` bit-identik (`0x2cb0c2448213781a`).
- Dua eksekusi penuh (`workers=8` dan `workers=4`) — `grid_checksum_fnv1a = 0xc481b485acd75ed8` identik.
- Uji salinan terisolasi `/tmp/symposion_test` (`make selftest && make small`) — lulus.

## 11. Referensi

1. Demeterfi, K., Derman, E., Kamal, M., & Zou, J. (1999). *A Guide to Volatility and Variance Swaps*. Journal of Derivatives, 6(4), 9–32.
2. Carr, P., & Madan, D. (1998). *Towards a Theory of Volatility Trading*. Volatility, Risk Publications, 417–427.
3. Albrecher, H., Mayer, P., Schoutens, W., & Tistaert, J. (2007). *The Little Heston Trap*. Wilmott Magazine, 83–92.
4. Fang, F., & Oosterlee, C. W. (2008). *A Novel Pricing Method for European Options Based on Fourier-Cosine Series Expansions*. SIAM J. Sci. Comput., 31(2), 826–848.
5. Andersen, L. (2008). *Simple and Efficient Simulation of the Heston Stochastic Volatility Model*. Journal of Computational Finance, 11(3), 1–42.
