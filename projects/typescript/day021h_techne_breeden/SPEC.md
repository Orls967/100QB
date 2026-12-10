# SPEC — Day 021h: Techne (Q14: Ekstraksi Kerapatan Risk-Neutral Breeden–Litzenberger, Amplifikasi Noise, dan Regularisasi Bebas Arbitrase)

**Status:** TERKUNCI sebelum eksekusi final (`npm run run`).  
**Tanggal WITA:** 2026-12-10  
**Bahasa:** TypeScript (`ES2022`, `NodeNext`, `strict: true`, Node 24.21.0, `0` runtime dependencies)  
**Sumber data:** `data_source = "synthetic"` (tidak ada data pasar nyata, tidak ada jaringan).  
**Seed final:** `seed = 2026121061` (seed pilot: `2026121005`).

---

## 1. Pertanyaan Tunggal dan Batas Model

**Pertanyaan proyek:** *Seberapa cepat laju kerapatan negatif ($q(K) < 0$) melonjak akibat noise harga opsi $\sigma_\varepsilon$ dan pemadatan jarak strike $\Delta K$ (efek ill-posed $\propto \sigma_\varepsilon/\Delta K^2$), serta seberapa efektif regularisasi Tikhonov dan proyeksi konveks bebas butterfly menekan kerapatan negatif tanpa merusak momen distribusi?*

**Batas model:**
1. Kedua model harga opsi (`LOGNORMAL`: $\sigma=0.20$; `MIX_LN`: $w=0.6, \sigma_1=0.15, \sigma_2=0.35$) dengan $S_0=100, r=0.05, T=1.0$ dan domain $K \in [35, 220]$ adalah asumsi **sintetis**, bukan kalibrasi pasar.
2. PRNG menggunakan `SplitMix64` → `xoshiro256++` berbasis `BigInt` (`TS-05`) dengan transformasi normal polar Marsaglia (tanpa `Math.random`).
3. Aturan pemilihan parameter regularisasi Tikhonov dikunci deterministik tanpa melihat kebenaran dasar: $\gamma_{\text{idx}} = 5000 \cdot \sigma_\varepsilon / \Delta K^2$ (nol bila $\sigma_\varepsilon = 0$) pada sistem pentadiagonal $(I + \gamma_{\text{idx}} D_2^T D_2) c = \tilde{C}$ yang diselesaikan via faktorisasi $LDL^T$ buatan sendiri.

---

## 2. Bagian Unik dan Syarat Gagal Eksplisit (`QNT-06`)

- **Bagian unik:** *Peta laju kerapatan negatif (`neg_rate`, `neg_mass`) dan hukum amplifikasi $\sigma_\varepsilon / \Delta K^2$ di bidang $(\sigma_\varepsilon, \Delta K)$ untuk `FD_RAW`, `TIKHONOV`, dan `CONVEX_PROJ` pada `LOGNORMAL` serta `MIX_LN`.*
- **Syarat gagal eksplisit:** Proyek dinyatakan gagal pada klaim utamanya apabila:
  1. pada `FD_RAW` ($\Delta K = 1.0$, `LOGNORMAL`), `neg_rate` tidak meningkat signifikan saat $\sigma_\varepsilon$ naik dari $10^{-4}$ ke $10^{-2}$, **atau**
  2. eksponen empiris amplifikasi galat $L_2$ pada `FD_RAW` terhadap $\Delta K$ di rezim didominasi noise ($\sigma_\varepsilon = 2\times 10^{-3}$) jatuh di luar `[-2.20, -1.80]`.

---

## 3. Grid Eksperimen, Kalibrasi Pilot, dan Bonferroni

- **Grid:** `2` model (`LOGNORMAL`, `MIX_LN`) × `5` tingkat noise $\sigma_\varepsilon \in \{0.0, 10^{-4}, 5\times 10^{-4}, 2\times 10^{-3}, 10^{-2}\}$ × `4` jarak strike $\Delta K \in \{0.5, 1.0, 2.0, 4.0\}$ × `3` estimator (`FD_RAW`, `TIKHONOV`, `CONVEX_PROJ`) = `120` sel (`40` triplet CRN).
- **Replikasi & worker:** $R = 32$ replikasi independen per sel, `4` worker `node:worker_threads`.
- **Kalibrasi pilot (`pilot_seed = 2026121005`):** Pilot mengonfirmasi runtime penuh `0.070s` (`13/14` kriteria lulus sebelum kunci `SPEC.md`). `erfcExact` presisi mesin ($\sim 10^{-16}$) dipakai untuk `normCDF` agar galat diferensiasi orde-2 bebas noise pada $\Delta K = 0.5$ tidak tercemar lantai hampiran $1.5\times 10^{-7}$.
- **Multiplisitas Bonferroni:** $m = 5$ hipotesis utama (`K05`–`K09`), $\alpha_{\text{fam}} = 0.05$, $\alpha_{\text{adj}} = 0.01$, $z_{\text{crit}} = 2.5758293$. Lantai SE (`QNT-14`): `se_floor = 1e-12`.

---

## 4. Daftar 14 Kriteria Terkunci (`K01`–`K14`)

| ID | Kriteria | Jenis / Metode | Ambang Terkunci |
|---|---|---|---|
| K01 | Jangkar A1: Massa & forward `LOGNORMAL` eksak | `anchor` (`exact`) | `mass_err <= 1e-4`, `fwd_err <= 1e-2` |
| K02 | Jangkar A2: Rekonstruksi call Simpson `LOGNORMAL` & `MIX_LN` | `anchor` (`independent_method`) | `max_abs_err <= 5e-3` |
| K03 | Jangkar A3: `FD_RAW` bebas noise ($\Delta K=0.5$) vs $q_{\text{LN}}$ | `anchor` (`exact`) | `l2_err <= 5e-4` |
| K04 | Jangkar A4: Rasio amplifikasi noise vs $\sqrt{6}e^{rT}\sigma_\varepsilon/\Delta K^2$ | `anchor` (`analytic`) | `ratio in [0.90, 1.10]` |
| K05 | H1: `neg_rate` & `neg_mass` naik ($\sigma_\varepsilon: 10^{-4}\to 10^{-2}$) | hipotesis (`t-test`) | `t >= 2.575829` |
| K06 | H2: Hukum pangkat $\sigma_\varepsilon / \Delta K^2$ | hipotesis (`OLS + t-test`) | `slope_eps in [0.85, 1.15]`, `slope_dk in [-2.20, -1.80]` |
| K07 | H3: Trade-off ill-posed $\Delta K=0.5$ vs $4.0$ | hipotesis (`t-test`) | `t >= 2.575829` |
| K08 | H4: `CONVEX_PROJ` `neg_rate==0` & `TIKHONOV` < `FD_RAW` | hipotesis (`t-test`) | `proj_zero && t >= 2.575829` |
| K09 | H5: Kontrol negatif plasebo $\sigma_\varepsilon=0$ ($O(\Delta K^2)$) | plasebo (`QNT-05`) | `neg_rate==0` & `slope_dk in [1.75, 2.25]` |
| K10 | Konservasi momen `TIKHONOV` & `CONVEX_PROJ` | momen | `|mass - 1| <= 0.03` & 0 NaN/Inf |
| K11 | Peta simetris `LOGNORMAL` vs `MIX_LN` | kelengkapan | `120 == 120` |
| K12 | Detektor `hampa` (`QNT-14`) teruji | unit (`QNT-14`) | `1 == 1` |
| K13 | Paritas deterministik multi-worker `1/2/4/8` | determinisme (`QNT-10`) | `1 == 1` |
| K14 | Kelengkapan skema `results.json` & standar | integritas (`QNT-11..17`) | `1 == 1` |
