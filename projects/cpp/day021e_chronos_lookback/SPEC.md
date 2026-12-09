# SPEC — Day 021e: Chronos (Q02: Opsi Lookback Floating/Fixed, Bias Monitoring Diskret, dan Koreksi Jembatan Brownian)

**Status:** TERKUNCI sebelum eksekusi final (`make run`).  
**Tanggal WITA:** 2026-12-10  
**Bahasa:** C++20 (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, hanya stdlib C++ & `std::thread`)  
**Sumber data:** `data_source = "synthetic"` (tidak ada data pasar nyata, tidak ada jaringan).  
**Seed final:** `seed = 2026121031` (seed pilot: `2026121002`).

---

## 1. Pertanyaan Tunggal dan Batas Model

**Pertanyaan proyek:** *Seberapa besar bias monitoring diskret pada opsi lookback floating-strike dan fixed-strike terhadap harga kontinu Goldman–Sosin–Gatto, apakah bias menyusut mengikuti orde $\Delta t^{1/2}$, dan apakah koreksi jembatan Brownian menghilangkan bias diskretisasi hingga berada di dalam galat baku Monte Carlo?*

**Batas model:**
1. Seluruh parameter harga (`S0=100, r=0.05, sigma=0.20, T=1.0`, sapuan `K in {95, 100, 105}`, `sigma in {0.15, 0.20, 0.35}`, dan kasus batas `r=0`) adalah asumsi **sintetis**, bukan kalibrasi pasar.
2. PRNG menggunakan `SplitMix64` → `xoshiro256++` per jalur/replikasi dengan invers normal Acklam + 1 langkah Halley (`std::*_distribution`, `std::random_device`, dan `std::fma` dilarang).
3. Konstanta BGK $\beta_1 = -\zeta(1/2)/\sqrt{2\pi}$ dihitung langsung di dalam program lewat deret Dirichlet $\eta(1/2)$ terakselerasi Euler (50 suku).

---

## 2. Grid Eksperimen dan Anggaran Komputasi

- **4 kontrak:** `float_call`, `float_put`, `fix_call`, `fix_put`
- **Jumlah titik pantau:** $m \in \{8, 16, 32, 64, 128, 256, 512\}$ untuk `main_m` (`56` sel); $m = 64$ untuk `param_sweep` (`sigma in {0.15, 0.35}`: `16` sel; `K in {95, 105}` fixed-strike: `8` sel) dan `r_zero` (`r=0`: `8` sel).
- **Total sel grid:** `88` sel (`56 + 16 + 8 + 8`).
- **Metode:** `{discrete, bridge}` dengan **Common Random Numbers (CRN)** pada kerangka Brownian antar-metode; ditambah evaluasi analitik `bgk`.
- **Anggaran:** $N = 16.384$ jalur per replikasi, $R = 32$ replikasi independen, `8` worker `std::thread`.

---

## 3. Kalibrasi Pilot (Sebelum Kunci)

Pilot dijalankan pada grid penuh dengan `pilot_seed = 2026121002` (`workers = 8`, runtime `40.178s` < 10 menit):
- `H1_SqrtDtScaling`: `float_call_alpha = 0.4747`, `fix_call_alpha = 0.4724` (keduanya monoton), masuk rentang `[0.42, 0.58]`.
- `H2_BridgeUnbiased`: rasio reduksi bias minimum `26.63x` (`>= 5.0`), `max_z(m=16,64) = 1.853`.
- `H3_BGKCorrection`: reduksi bias minimum BGK `91.22%` (`>= 70%`).
- Pada `C04` kuadratur refleksi 2D, batas bawah integral luar disesuaikan ke titik *kink* $\frac{1}{\sigma}|\ln(K/S_0)|$ untuk fixed-strike OTM agar Gauss–Legendre 80-titik mencapai akurasi `<= 1e-6`.

---

## 4. Keluarga Uji Hipotesis, Ambang Bonferroni, dan Falsifier

- **Ukuran keluarga:** $m_{\text{fam}} = 96$ (`88` sel grid + `2` plasebo + `3` hipotesis + `3` cek batas/monotonisitas), $\alpha_{\text{keluarga}} = 0.05$ dua-sisi.
- **Nilai kritis Bonferroni terkunci:** $z_{\text{crit}} = \Phi^{-1}(1 - 0.05/(2 \times 96)) = 3.469454$.
- **Lantai SE (`QNT-03`, `QNT-14`):** `se_floor = 1e-12`. Pemicu `hampa`: `se < 1e-12`, `|t_stat| > 1e3`, atau `|cohen_d| > 50`.

### Hipotesis (`m = 3`)
1. **H1_SqrtDtScaling (bagian unik, QNT-06):** Untuk `float_call` dan `fix_call` ($K=100, \sigma=0.20$), kemiringan OLS $\hat{\alpha}$ dari $\log|\text{bias}_{\text{discrete}}(m)|$ vs $\log \Delta t$ berada di $[0.42, 0.58]$ dan $|\text{bias}|$ mengecil konsisten seiring $\Delta t \to 0$. **Falsifier:** $\hat{\alpha} \notin [0.42, 0.58]$ atau bias tidak mengecil konsisten.
2. **H2_BridgeUnbiased:** Pada $m \in \{16, 64\}$ untuk keempat kontrak, `bridge` tak bias ($|\text{bias}| \le z_{\text{crit}} \cdot \text{SE}$) dan mereduksi $|\text{bias}|$ minimal $5\times$ dibanding `discrete`. **Falsifier:** galat melampaui $z_{\text{crit}} \cdot \text{SE}$ atau rasio $< 5$.
3. **H3_BGKCorrection:** Koreksi BGK menurunkan $|\text{bias}|$ minimal $70\%$ pada $m \in \{32, 64\}$ untuk keempat kontrak. **Falsifier:** reduksi $< 70\%$ atau galat BGK lebih besar daripada galat diskret mentah.

### Kontrol Negatif Plasebo (`QNT-05`)
1. **Plasebo Eropa:** Call Eropa $(S_T - K)^+$ pada kerangka Brownian yang sama memiliki `max_abs_path_diff == 0` (identik bit-demi-bit) dan `|z_BS| <= 3.469454`.
2. **Plasebo simetri refleksi ($\mu = 0$):** $|\hat{\mathbb{E}}[M_W] - \hat{\mathbb{E}}[-m_W]| \le 3.469454 \cdot \text{SE}$.

---

## 5. Daftar 14 Kriteria A Priori

| ID | Kriteria | Jenis / Metode | Ambang Terkunci |
|---|---|---|---|
| C01 | Dimensi grid sesuai SPEC | struktural | `total_cells == 88` |
| C02 | Invers normal & konstanta BGK $\beta_1$ | `anchor` (`analytic`) | `abs_error <= 1e-12` |
| C03 | Jangkar GSG floating-strike vs kuadratur | `anchor` (`independent_method`) | `abs_error <= 1e-6` |
| C04 | Jangkar GSG fixed-strike & $r=0$ vs kuadratur | `anchor` (`independent_method`) | `abs_error <= 1e-6` |
| C05 | Identitas batas BS & monotonisitas diskret | struktural | `1.0 == 1.0` |
| C06 | Konvergensi MC diskret pada $m=512$ | konvergensi | `worst_abs_bias <= 0.60` & `bias <= 0` |
| C07 | Ketakbiasan `bridge` pada seluruh grid | stokastik | `max |z| <= 3.469454` |
| C08 | Lantai SE stokastik (`QNT-14`) | stokastik | `min_se >= 1e-12` |
| C09 | Plasebo Eropa (`bridge - discrete == 0` & BS) | stokastik (`QNT-05`) | `max_path_diff == 0` & `|z| <= 3.469454` |
| C10 | Plasebo simetri refleksi ($\mu=0$) | stokastik (`QNT-05`) | `|z| <= 3.469454` |
| C11 | `H1_SqrtDtScaling` (bagian unik `QNT-06`) | hipotesis | `alpha in [0.42, 0.58]` & monoton |
| C12 | `H2_BridgeUnbiased` ($m=16, 64$) | hipotesis | `ratio >= 5.0` & `|z| <= 3.469454` |
| C13 | `H3_BGKCorrection` ($m=32, 64$) | hipotesis | `reduction >= 0.70` |
| C14 | Determinisme, paritas worker/O0-O2, integritas | integritas | `1.0 == 1.0` |
