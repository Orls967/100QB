# SPEC — Day 021d: Kosmos (Q04: Quasi-Monte Carlo Sobol Teracak vs Monte Carlo dan Dimensi Efektif)

**Status:** TERKUNCI sebelum eksekusi final (`run_final`).  
**Tanggal WITA:** 2026-12-10  
**Bahasa:** Go 1.22+ (stdlib saja; tanpa pustaka eksternal, tanpa `math/rand`)  
**Sumber data:** `data_source = "synthetic"` (tidak ada data pasar nyata, tidak ada jaringan).  
**Seed final:** `seed = 2026121021`, `dir_seed = 2026121099` (seed pilot: `2026121001`).

---

## 1. Pertanyaan Tunggal dan Batas Model

**Pertanyaan proyek:** *Kapan Quasi-Monte Carlo (Sobol teracak / RQMC) mengalahkan Monte Carlo (MC), kapan tidak, dan apakah keunggulannya mengikuti dimensi efektif integran, bukan dimensi nominal?*

**Batas model:**
1. Barisan Sobol dibangun dari polinomial primitif atas $\mathrm{GF}(2)$ yang dibangkitkan langsung di dalam program (`sobol.GeneratePrimitivePolys`) dengan bilangan arah awal ganjil $m_i < 2^i$ dari generator deterministik ber-seed (`dir_seed`, dengan $m_2 = 3$ untuk menjamin equidistribusi 2D pada dimensi $(1,2)$). Ini adalah barisan **tipe-Sobol yang valid**, tetapi **bukan** angka arah Joe–Kuo teroptimasi.
2. Pengacakan menggunakan XOR *digital shift* acak independen per replikasi $r \in \{0,\dots,R-1\}$ (bukan menggeser titik pertama).
3. Parameter opsi Asia (`S0=100, K=100, r=0.05, sigma=0.20, T=1.0`) dan integran produk `PRD` (`a0=0.05`) adalah asumsi **sintetis**, bukan kalibrasi pasar.

---

## 2. Grid Eksperimen dan Anggaran Komputasi

- **Dimensi nominal:** $d \in \{4, 8, 16, 32, 64, 128\}$
- **Konstruksi lintasan Brownian** ($t_i = iT/d$): `{standard, bridge, pca}` untuk integran lintasan (`GEO`, `ARI`); `"na"` untuk `PRD` dan `ODD`.
- **Parameter `PRD`:** $\gamma \in \{0.0, 0.5, 1.0, 2.0\}$, $a_0 = 0.05$.
- **Metode:** `{MC, RQMC}`, ditambah `PLACEBO_IID` (`xoshiro256++` iid pada alur replikasi RQMC untuk `GEO` konstruksi `bridge` pada semua $d$).
- **Titik sampel & replikasi:** $N = 2^{14} = 16384$ (utama), $R = 32$ replikasi; titik laju konvergensi $N \in \{2^{10}, 2^{11}, 2^{12}, 2^{13}\}$ pada $d = 64$ (`GEO` semua konstruksi; `PRD` $\gamma \in \{0, 2\}$).
- **Pembanding independen `ARI`:** MC dengan *control variate* `GEO` pada $N_{\text{CV}} = 2^{18} = 262144$ dengan seed terpisah (`seed + 1000 + d`).
- **Total sel grid:** `178` sel (`36` GEO + `36` ARI + `48` PRD + `12` ODD + `6` PLACEBO_IID + `40` titik laju).
- **Worker default:** `8` goroutine (paritas bit-identik untuk `1, 2, 4, 8` worker).

---

## 3. Kalibrasi Pilot (Sebelum Kunci)

Pilot dijalankan dengan `pilot_seed = 2026121001` pada grid penuh (`workers = 8`, runtime `24.962s` < 10 menit):
- `H1_BridgeAsian` (`d=64, GEO, bridge`): `gain = 1096.95`, `ci_low = 312.71`. Ambang `G1 = 5.0` dipertahankan.
- `H2_ConstructionOrder` (`d=128, GEO`): `gain_bridge / gain_standard = 36.20`. Ambang `G2 = 2.0` dipertahankan.
- `H3_EffectiveDim` (`PRD`): `spearman(log gain, -d_eff) = 0.5678`, `gain(d=64, gamma=0) = 1.31`, `gain(d=64, gamma=2) = 6087.06`. Ambang `>= 0.80`, `G3a = 3.0`, `G3b = 30.0` dipertahankan apa adanya tanpa pelonggaran.
- `PRD` galat maksimum MC pada `d=128, gamma=0`: `0.0397`. Secara teoretis $\mathrm{Var}(\mathrm{PRD}) = 1.05^{128} - 1 \approx 515.1$, sehingga $\mathrm{SE}_{\mathrm{MC}} = \sqrt{515.1 / (16384 \cdot 32)} \approx 0.0313$ dan $z_{\text{crit}} \cdot \mathrm{SE} \approx 0.109$. Oleh karena itu `PRDAnchorTol` dikunci ke `0.12`.

---

## 4. Keluarga Uji Hipotesis, Ambang Bonferroni, dan Falsifier

- **Ukuran keluarga:** $m = 105$ uji simultan (`48` sel PRD + `36` sel GEO + `12` sel ODD + `6` sel ARI CV + `3` hipotesis), $\alpha_{\text{keluarga}} = 0.05$ dua-sisi.
- **Nilai kritis Bonferroni terkunci:** $z_{\text{crit}} = \Phi^{-1}(1 - 0.05 / (2 \times 105)) = 3.493787$.
- **Lantai SE (`QNT-03`, `QNT-14`):** `se_floor = 1e-12`. Pemicu `hampa`: `se < 1e-12`, `|t_stat| > 1e3`, atau `|cohen_d| > 50`.

### Hipotesis (`m = 3`)
1. **H1_BridgeAsian:** Pada $d = 64$, `GEO` konstruksi `bridge` memberi `gain >= 5.0` dan batas bawah selang kepercayaan `ci_low > 1.0`. **Falsifier:** `gain < 5.0` atau `ci_low <= 1.0`.
2. **H2_ConstructionOrder:** Pada $d = 128$, `GEO` memenuhi `gain_bridge / gain_standard >= 2.0`. **Falsifier:** rasio `< 2.0`.
3. **H3_EffectiveDim (bagian unik, QNT-06):** Pada seluruh 24 pasangan `PRD(gamma) × d`: (a) korelasi peringkat Spearman antara `log gain` dan `-d_eff` `>= 0.80`; dan (b) pada $d = 64$, `gain(gamma=0) <= 3.0` serta `gain(gamma=2) >= 30.0`. **Falsifier:** H3 gagal (`belum tercapai` / `sebagian`) apabila (a) atau (b) tidak terpenuhi, khususnya bila keunggulan QMC tidak mengikuti dimensi efektif truncation secara monoton.

### Kontrol Negatif Plasebo (`QNT-05`)
1. **`ODD`:** $g(z) = \sum_{j=1}^d z_j$, rata-rata eksak `0`. Semua sel MC dan RQMC memenuhi `|z_score| <= 3.493787`.
2. **Plasebo barisan (`PLACEBO_IID`):** Titik iid `xoshiro256++` diperlakukan sebagai "RQMC". Batas `|log gain| <= 1.26` ($\approx z_{\text{crit}} \sqrt{4/(R-1)}$).

---

## 5. Daftar 14 Kriteria A Priori

| ID | Kriteria | Jenis / Metode | Ambang Terkunci |
|---|---|---|---|
| C01 | Dimensi grid sesuai SPEC | struktural | `total_cells == 178` |
| C02 | Stratifikasi dyadic Sobol 1D (`d<=128`) & 2D `(1,2)` | `anchor` (`exact`) | `abs_error <= 0` |
| C03 | Konstruksi Brownian $A A^T = \Sigma$ (standard, bridge, PCA) | `anchor` (`analytic`) | `abs_error <= 1e-10` |
| C04 | Jangkar `PRD` integral eksak $= 1$ | `anchor` (`exact`) | `abs_error <= 0.12` |
| C05 | Jangkar `GEO` rumus tertutup (`d=1` == Black–Scholes) | `anchor` (`analytic`) | `abs_error <= 0.10` |
| C06 | Pembanding independen `ARI` vs control-variate MC | `anchor` (`independent_method`) | `abs_error <= 0.10` |
| C07 | Ketakbiasan semua jangkar eksak (`PRD`, `GEO`, `ODD`) | stokastik | `max |z| <= 3.493787` |
| C08 | Lantai SE pada seluruh sel stokastik | stokastik (`QNT-14`) | `min_se >= 1e-12` |
| C09 | Plasebo negatif `ODD` | stokastik (`QNT-05`) | `max |z| <= 3.493787` |
| C10 | Plasebo barisan `PLACEBO_IID` | stokastik (`QNT-05`) | `max |log gain| <= 1.26` |
| C11 | `H1_BridgeAsian` | hipotesis | `gain >= 5.0` & `ci_low > 1.0` |
| C12 | `H2_ConstructionOrder` | hipotesis | `gain_bridge / gain_standard >= 2.0` |
| C13 | `H3_EffectiveDim` (bagian unik `QNT-06`) | hipotesis | `spearman >= 0.80`, `g64(0) <= 3.0`, `g64(2) >= 30.0` |
| C14 | Determinisme, paritas worker 1/2/4/8, integritas skema | integritas | `1.0 == 1.0` |
