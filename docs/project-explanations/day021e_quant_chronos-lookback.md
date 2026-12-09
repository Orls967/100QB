# Penjelasan Proyek Day 021e — Chronos (Q02: Opsi Lookback Floating/Fixed, Bias Monitoring Diskret, dan Koreksi Jembatan Brownian)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day021e` (WITA: `2026-12-10`)
- **Nama Proyek:** Chronos (`projects/cpp/day021e_chronos_lookback/`)
- **Jenis & Bahasa:** `quant` skala penuh, C++20 (`Apple clang 16.0.0 arm64`, hanya pustaka standar C++ dan `std::thread`)
- **Kode Konsep:** `Q02` — Opsi lookback floating/fixed, bias monitoring diskret, dan koreksi jembatan Brownian
- **Ringkasan:** **FAKTA:** Program membandingkan simulasi Monte Carlo diskret (`discrete`), koreksi jembatan Brownian eksak (`bridge`), dan koreksi analitik Broadie–Glasserman–Kou (`bgk`) terhadap harga kontinu Goldman–Sosin–Gatto pada `88` sel grid (`4` kontrak, $m \in \{8,\dots,512\}$, sapuan $\sigma, K, r=0$, $N=16.384$, $R=32$). **HASIL:** Seluruh `14/14` kriteria mencapai status `tercapai` (`0` sebagian, `0` belum tercapai, `0` hampa); bias diskret menyusut mengikuti orde $\Delta t^{1/2}$ ($\hat{\alpha} = 0.4793$ dan $0.4650$), jembatan Brownian menghilangkan bias hingga dalam batas Bonferroni (`max |z| = 2.935 <= 3.469454`), dan koreksi BGK mereduksi bias minimal `93.78%`.

## 2. Masalah dan Tujuan

**Pertanyaan tunggal:** *Seberapa besar bias monitoring diskret pada opsi lookback floating-strike dan fixed-strike terhadap harga kontinu Goldman–Sosin–Gatto, apakah bias menyusut mengikuti orde $\Delta t^{1/2}$, dan apakah koreksi jembatan Brownian menghilangkan bias diskretisasi hingga berada di dalam galat baku Monte Carlo?*

**BATAS MODEL & ASUMSI:**
1. Seluruh data bersifat sintetis (`data_source: "synthetic"`, `seed = 2026121031`); parameter harga (`S0=100, r=0.05, sigma=0.20, T=1.0`, sapuan `K in {95, 100, 105}`, `sigma in {0.15, 0.20, 0.35}`, dan `r=0`) adalah asumsi sintetis, bukan kalibrasi pasar.
2. Tidak menggunakan `std::*_distribution`, `std::random_device`, atau `std::fma`; transformasi uniform dan invers normal Acklam + Halley ditulis sendiri.
3. Konstanta BGK $\beta_1 = -\zeta(1/2)/\sqrt{2\pi}$ dihitung langsung di dalam kode melalui deret Dirichlet $\eta(1/2)$ terakselerasi Euler 50 suku.

## 3. Apa yang Dikerjakan Proyek

Program mengevaluasi 4 jenis opsi lookback (`float_call`, `float_put`, `fix_call`, `fix_put`) dengan Common Random Numbers (CRN) pada kerangka Brownian antara `discrete` dan `bridge`, mengkalibrasi ketepatan rumus Goldman–Sosin–Gatto terhadap kuadratur refleksi Lévy 2D independen, mengukur laju penyusutan bias $\hat{\alpha}$ terhadap $\Delta t$, menguji dua kontrol negatif plasebo, serta menulis `outputs/day021e/results.json` dan `outputs/day021e/grid.csv.gz` hanya lewat biner `build/chronos`.

## 4. Uraian Kode

- `projects/cpp/day021e_chronos_lookback/include/rng.hpp` & `src/rng.cpp`: `SplitMix64`, `Xoshiro256PP`, `normal_cdf`, `normal_pdf`, dan `normal_inv_cdf` (Acklam + 1 langkah Halley).
- `projects/cpp/day021e_chronos_lookback/include/lookback.hpp` & `src/lookback.cpp`: `gsg_price` (rumus tertutup Goldman–Sosin–Gatto termasuk limit eksak $r=0$), `bs_call`, `bs_put`, `quadrature_price` (kuadratur Gauss–Legendre 80-titik atas densitas refleksi Lévy dengan pemisahan titik *kink* $K$), `bgk_beta1` (deret $\eta(1/2)$), `bgk_approx_discrete_price`, dan `bgk_corrected_from_discrete`.
- `projects/cpp/day021e_chronos_lookback/include/mc.hpp` & `src/mc.cpp`: `run_cell` (nol alokasi heap di hot-loop jalur), `run_european_placebo`, dan `run_reflection_placebo`.
- `projects/cpp/day021e_chronos_lookback/include/eval.hpp` & `src/eval.cpp`: `check_vacuous` (`QNT-14`), `evaluate_threshold`, `evaluate_range`, `summarize_criteria`, dan `ols_log_slope`.
- `projects/cpp/day021e_chronos_lookback/include/grid.hpp`, `src/grid.cpp`, & `src/main.cpp`: `build_grid` (`88` sel), `compute_grid_checksum` (FNV-1a 64-bit), SHA-256 `SPEC.md`, penghitung `logic_lines_*` dan `theory_items_*`, serta eksekusi paralel `std::thread`.
- `projects/cpp/day021e_chronos_lookback/tests/selftest.cpp`: tepat satu `int main(` menguji determinisme PRNG, akurasi $\Phi^{-1}$, GSG vs kuadratur (termasuk $r=0$), $\beta_1$, dua plasebo, `loop_allocs == 0` via `operator new`, dan paritas worker `1` vs `4`.

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["SPEC.md terkunci"] --> G["build_grid (88 sel)"]
  G --> T["8 std::thread statis"]
  T --> D["MC discrete (CRN skeleton)"]
  T --> B["MC bridge (ekstremum bersyarat)"]
  D --> E["eval + BGK + vacuous check"]
  B --> E
  E --> O["results.json + grid.csv.gz"]
```

Setiap replikasi $r \in \{0,\dots,31\}$ membangkitkan kerangka log-harga $x_{i+1} = x_i + (r - \frac{1}{2}\sigma^2)\Delta t + \sigma\sqrt{\Delta t}Z_i$ yang identik untuk `discrete` dan `bridge`. Metode `bridge` menambahkan pengambilan ekstremum bersyarat jembatan Brownian $x_{\max,i}, x_{\min,i}$ per subinterval menggunakan $(U_i, V_i)$ independen.

## 6. Output yang Ditargetkan

1. `outputs/day021e/results.json` memenuhi skema `QNT-09` dan `QNT-17` (`<= 200 KB`).
2. `outputs/day021e/grid.csv.gz` terkompresi `gzip -n -9` (`<= 1 MiB`).
3. Seluruh `14` kriteria (`C01`–`C14`) dievaluasi oleh fungsi evaluasi dari nilai terukur vs ambang terkunci `SPEC.md`.

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| C01 Dimensi grid | `tercapai` | `88 == 88` | `results.json` (`criteria[0]`) |
| C02 Invers normal & BGK $\beta_1$ | `tercapai` | `2.22e-16 <= 1e-12` (`beta1=0.5825971579`) | `anchors.normal_inv_max_err` |
| C03 Jangkar GSG floating vs kuadratur | `tercapai` | `1.066e-13 <= 1e-6` | `anchors.max_gsg_float_quad_err` |
| C04 Jangkar GSG fixed & $r=0$ vs kuadratur | `tercapai` | `2.096e-13 <= 1e-6` (`r0=1.528e-13`) | `anchors.max_gsg_fixed_quad_err` |
| C05 Identitas batas BS & monotonisitas | `tercapai` | `1 == 1` | `anchors.boundary_identities_ok` |
| C06 Konvergensi diskret $m=512$ | `tercapai` | `0.5983 <= 0.60` (semua bias `<= 0`) | `anchors.worst_m512_abs_bias` |
| C07 Ketakbiasan `bridge` seluruh grid | `tercapai` | `max |z| = 2.935 <= 3.469454` | `criteria[6]` (`fix_call_m64_r_zero`) |
| C08 Lantai SE stokastik (`hampa`) | `tercapai` | `min_se = 0.00806 >= 1e-12` | `vacuous_flags = []` |
| C09 Plasebo Eropa | `tercapai` | `max_path_diff = 0`, `|z| = 1.303 <= 3.469` | `hypotheses.placebo_european` |
| C10 Plasebo simetri refleksi ($\mu=0$) | `tercapai` | `|z| = 0.722 <= 3.469454` | `hypotheses.placebo_reflection` |
| C11 `H1_SqrtDtScaling` (`QNT-06`) | `tercapai` | `float=0.4793, fix=0.4650` $\in [0.42, 0.58]$ | `hypotheses.H1_SqrtDtScaling` |
| C12 `H2_BridgeUnbiased` ($m=16, 64$) | `tercapai` | `min_ratio = 56.23 >= 5.0`, `max_z = 1.862` | `hypotheses.H2_BridgeUnbiased` |
| C13 `H3_BGKCorrection` ($m=32, 64$) | `tercapai` | `min_reduction = 0.9378 >= 0.70` | `hypotheses.H3_BGKCorrection` |
| C14 Determinisme & integritas | `tercapai` | `checksum=0xe4f98694202a0409` | 2 full run, parity `1/2/4/8`, `-O0/-O2` |

## 8. Catatan Evaluasi dan Hal yang Belum Tercapai

**FAKTA:** Tidak ada kriteria yang gagal atau hampa (`14/14 tercapai`, `0` sebagian, `0` belum tercapai, `0` hampa). Seluruh pengamatan pada `C01`–`C14` ditopang langsung oleh keluaran `outputs/day021e/results.json` dan `tests/selftest.cpp`.

## 9. Landasan Teori (15 Poin Unik)

1. **Opsi Lookback Floating-Strike & Fixed-Strike:** Payoff bergantung pada ekstremum kontinu $M_T = \sup_{0\le t\le T} S_t$ atau $m_T = \inf_{0\le t\le T} S_t$, menghasilkan empat kontrak yang diimplementasikan di `gsg_price` dan `run_cell`.
2. **Rumus Tertutup Goldman–Sosin–Gatto (1979) & Conze–Viswanathan (1991):** Solusi analitik kontinu untuk keempat kontrak diturunkan dari distribusi bersama gerak Brownian geometrik dan ekstremumnya, termasuk perlakuan limit $r \to 0$ tanpa pembagian nol di `gsg_price`.
3. **Prinsip Refleksi Lévy & Distribusi Bersama $(W_T, M_W)$:** Untuk gerak Brownian tanpa drift, densitas bersama $(W_T=w, \sup W_t=m)$ adalah $f(w,m) = \frac{2(2m-w)}{\sqrt{2\pi T^3}}\exp(-\frac{(2m-w)^2}{2T})$ untuk $m \ge \max(0,w)$, menjadi dasar jangkar independen `quadrature_price`.
4. **Teorema Girsanov untuk Drift $\mu = r - \frac{1}{2}\sigma^2$:** Perubahan ukuran dari Brownian ber-drift ke Brownian baku dilakukan melalui faktor Radon–Nikodym $\exp(\theta W_T - \frac{1}{2}\theta^2 T)$ dengan $\theta = \mu/\sigma$ pada `quadrature_price`.
5. **Kuadratur Gauss–Legendre & Pemisahan Titik Kink:** Akar polinomial Legendre $P_n(\xi)=0$ dihitung di dalam program untuk integrasi 2D berpresisi tinggi, dengan batas bawah digeser ke $\frac{1}{\sigma}|\ln(K/S_0)|$ agar tidak melintasi *kink* payoff fixed-strike OTM.
6. **Identitas Batas Black–Scholes:** Karena $M_T \ge S_T$ dan $m_T \le S_T$ hampir pasti, berlaku $C_{\text{fix}}(K) \ge C_{\text{BS}}(K)$ dan $P_{\text{fix}}(K) \ge P_{\text{BS}}(K)$, diverifikasi bersama `bs_call` dan `bs_put`.
7. **Bias Monitoring Diskret Orde $\Delta t^{1/2}$:** Pemantauan pada $m$ titik waktu diskret selalu meremehkan $M_T$ dan melebih-lebihkan $m_T$, menghasilkan bias negatif berorde $O(\sqrt{T/m})$ yang diukur regresi OLS log-log `ols_log_slope`.
8. **Ekstremum Bersyarat Jembatan Brownian:** Pada subinterval $[t_i, t_{i+1}]$ bersyarat $x_i, x_{i+1}$, distribusi maksimum dan minimum log-harga memiliki bentuk tertutup $x_{\max,i} = \frac{1}{2}(x_i + x_{i+1} + \sqrt{(x_{i+1}-x_i)^2 - 2\sigma^2\Delta t \ln U_i})$ yang disampel di `run_cell`.
9. **Konstanta Broadie–Glasserman–Kou ($\beta_1$) & Deret Dirichlet Eta:** Konstanta asimtotik $\beta_1 = -\zeta(1/2)/\sqrt{2\pi} \approx 0.5825971579$ dihitung via transformasi Euler 50 suku atas $\eta(1/2) = \sum (-1)^{n-1} n^{-1/2}$ pada `bgk_beta1`.
10. **Koreksi Kontinuitas BGK:** Pergeseran batas efektif sebesar $e^{\pm \beta_1 \sigma \sqrt{\Delta t}}$ pada `bgk_approx_discrete_price` dan `bgk_corrected_from_discrete` mengoreksi bias diskret lebih dari `93%` pada $m \in \{32, 64\}$.
11. **Common Random Numbers (CRN):** Pembagian seed per `(contract, m, params, rep)` pada `derive_rep_seed` memastikan metode `discrete` dan `bridge` berbagi kerangka Brownian yang sama sehingga perbandingan bias lebih tajam.
12. **Generator `SplitMix64` & `xoshiro256++`:** Generator deterministik 256-bit terisolasi per replikasi di `rng.cpp` menghindari ketergantungan `std::*_distribution` dan menjamin paritas lintas worker serta lintas level optimasi `-O0` vs `-O2`.
13. **Invers Normal Acklam + Koreksi Halley:** Hampiran rasional Acklam diikuti satu langkah Halley di `normal_inv_cdf` mencapai galat $< 2.3 \times 10^{-16}$ tanpa fungsi distribusi STL.
14. **Koreksi Multiplisitas Bonferroni & Lantai SE (`QNT-04`, `QNT-14`):** Keluarga $m_{\text{fam}} = 96$ uji memakai $z_{\text{crit}} = 3.469454$, sementara `check_vacuous` menjaga agar tidak ada klaim `hampa` (`se < 1e-12`, $|t| > 10^3$, atau $|d| > 50$).
15. **Kontrol Negatif Non-Path-Dependent & Simetri Refleksi (`QNT-05`):** Opsi Eropa tidak bergantung pada ekstremum lintasan sehingga `bridge - discrete == 0` bit-demi-bit pada `run_european_placebo`, dan gerak Brownian tanpa drift memenuhi $\mathbb{E}[M_W] = \mathbb{E}[-m_W]$ pada `run_reflection_placebo`.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** Bias monitoring diskret opsi lookback menyusut sesuai teori $\Delta t^{1/2}$ ($\hat{\alpha} \approx 0.47$), koreksi BGK memangkas bias $>93\%$ pada $m \ge 32$, dan jembatan Brownian menghilangkan bias hingga berada di dalam galat baku Monte Carlo pada seluruh `88` sel grid.
- **Deviasi yang dicatat:**
  1. Pencarian keunikan (`git grep -ilE "lookback|goldman|sosin|brownian bridge" -- docs projects`) menunjukkan belum ada proyek opsi lookback, Goldman–Sosin–Gatto, atau BGK sebelumnya (`day003a` membahas opsi barrier dan volatilitas lokal; `day021d` membahas konstruksi lintasan QMC Sobol).
  2. Folder proyek dinamai `projects/cpp/day021e_chronos_lookback/` (memuat pegangan `lookback` sesuai instruksi prompt).
  3. Pada `quadrature_price`, batas bawah integral luar digeser ke titik *kink* $\frac{1}{\sigma}|\ln(K/S_0)|$ untuk fixed-strike OTM agar kuadratur Gauss–Legendre 80-titik mencapai akurasi `<= 1e-6`.
  4. Pada `tests/selftest.cpp`, `run_cell` diizinkan 1 alokasi awal `rep_means(R)` sebelum loop jalur $N \times m$, dan `bgk_beta1()` memakai `std::array` sehingga alokasi di dalam hot-loop jalur tetap tepat `0`.

## 11. Referensi dan Jejak Bukti

- Goldman, M. B., Sosin, H. B., & Gatto, M. A. (1979). *Path Dependent Options: "Buy at the Low, Sell at the High"*. Journal of Finance, 34(5), 1111–1127.
- Conze, A., & Viswanathan (1991). *Path Dependent Options: The Case of Lookback Options*. Journal of Finance, 46(5), 1893–1907.
- Broadie, M., Glasserman, P., & Kou, S. G. (1999). *Connecting Discrete and Continuous Path-Dependent Options*. Finance and Stochastics, 3(1), 55–82.
- Glasserman, P. (2003). *Monte Carlo Methods in Financial Engineering*. Springer (Bab 6: Brownian bridge extrema).
- Artefak lokal: `projects/cpp/day021e_chronos_lookback/SPEC.md` (`sha256: 74b19500d2cd1a9ccef76a74a7a7a0a752189f7c6ff1c1ccfa7f940be5c8b9d5`), `outputs/day021e/results.json`, `outputs/day021e/grid.csv.gz`.
