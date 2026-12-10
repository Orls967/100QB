# SPEC — Day 021g: Nomos (Q12: Hedging Diskret dengan Biaya Transaksi Proporsional dan Volatilitas Modifikasi Leland)

**Status:** TERKUNCI sebelum eksekusi final (`ruby -Ilib bin/nomos --workers 4 --out ../../../outputs/day021g`).  
**Tanggal WITA:** 2026-12-10  
**Bahasa:** Ruby 4.0.9 (`>= 3.3`, stdlib murni, 0 gem eksternal)  
**Sumber data:** `data_source = "synthetic"` (tidak ada data pasar nyata, tidak ada jaringan).  
**Seed final:** `seed = 2026121051` (seed pilot: `2026121004`).

---

## 1. Pertanyaan Tunggal dan Batas Model

**Pertanyaan proyek:** *Apakah delta-hedging diskret dengan volatilitas termodifikasi Leland ($\sigma_L$) menghilangkan defisit replikasi rata-rata di bawah biaya transaksi proporsional, bagaimana distribusi penuh dan ekor biaya hedging berubah terhadap tarif biaya $k$ serta frekuensi rebalancing $N$, dan di rezim bilangan Leland ($Le$) berapa aproksimasi Leland mulai meleset?*

**Batas model:**
1. Kontrak acuan adalah European Call sintetis ($S_0=100, K=100, r=0.05, \sigma=0.20, T=1.0$), bukan kalibrasi pasar.
2. **Konvensi tarif biaya transaksi:** $k$ adalah tarif *round-trip*, sehingga biaya satu arah pada setiap rebalancing adalah $\frac{k}{2}|\Delta_i - \Delta_{i-1}|S_i$ dan bilangan Leland adalah $Le = \sqrt{\frac{2}{\pi}}\frac{k}{\sigma\sqrt{\Delta t}}$.
3. PRNG lokal `SplitMix64` → `xoshiro256++` dengan masker 64-bit eksplisit dan transformasi normal polar Marsaglia (tanpa `Random::DEFAULT`, tanpa `rand` global, tanpa gem eksternal).
4. Audit terpisah antara rezim biaya **interior** ($E_T^{\text{int}}$, sesuai PDE Leland 1985) dan biaya **penuh** ($E_T^{\text{full}}$, mencakup biaya inisialisasi $i=0$ dan penutupan $t=T$).

---

## 2. Bagian Unik dan Syarat Gagal Eksplisit (`QNT-06`)

- **Bagian unik:** *Distribusi lengkap kesalahan hedging dan biaya transaksi (mean, SD, skewness, P5/P50/P95, CVaR 5%) di bidang $(k, N)$ serta peta validitas bilangan Leland $Le$, termasuk perbedaan antara rezim biaya interior Leland dan biaya penuh (awal + akhir).*
- **Syarat gagal eksplisit:** Proyek dinyatakan gagal pada klaim utamanya apabila:
  1. pada rezim acuan ($k = 0.01, N = 52$, biaya interior), rata-rata biaya replikasi empiris `HEDGE_LELAND` meleset di luar `3 * SE + 0.05` (atau gagal menghilangkan defisit signifikan dibanding `HEDGE_BS`), **atau**
  2. eksponen pertumbuhan rata-rata $TC_{\text{pv}}$ terhadap $N$ pada $k = 0.01$ jatuh di luar `[0.40, 0.60]`.

---

## 3. Grid Eksperimen, Kalibrasi Pilot, dan Bonferroni

- **Sapuan grid:** $k \in \{0.0, 0.005, 0.01, 0.02, 0.04\}$ × $N \in \{12, 26, 52, 104, 252\}$ × `2` strategi (`HEDGE_LELAND`, `HEDGE_BS`) = `50` baris grid (`25` pasangan CRN).
- **Replikasi & lintasan:** $R = 32$ replikasi independen per sel, `M = 200` lintasan per replikasi (`6.400` lintasan/sel), `4` worker `Process.fork` + `IO.pipe`.
- **Kalibrasi pilot (`pilot_seed = 2026121004`):** Pada `M = 500`, CRN menghasilkan `|cohen_d| = 59.82 > 50` (memicu `hampa` `QNT-14`), dan perbandingan `K08` terhadap $N=12$ mencampur derau diskretisasi kasar; oleh karena itu sebelum kunci `SPEC.md`, `M` dikunci ke `200` dan `K08` membandingkan `k=0.04` vs `k=0.005` pada $N = 252$ yang sama.
- **Multiplisitas Bonferroni:** $m = 5$ hipotesis utama (`K05`–`K09`), $\alpha_{\text{fam}} = 0.05$, $\alpha_{\text{adj}} = 0.01$, $z_{\text{crit}} = 2.5758293$. Lantai SE (`QNT-14`): `se_floor = 1e-12`.

---

## 4. Daftar 14 Kriteria Terkunci (`K01`–`K14`)

| ID | Kriteria | Jenis / Metode | Ambang Terkunci |
|---|---|---|---|
| K01 | Jangkar A1: Limit $k=0$ & Put–Call Parity | `anchor` (`exact`) | `abs_error <= 1e-12` |
| K02 | Jangkar A2: Harga Leland tertutup vs kuadratur | `anchor` (`independent_method`) | `abs_error <= 1e-5` |
| K03 | Jangkar A3: Hedging diskret $k=0, N=52$ vs BS | `anchor` (`independent_method`) | `abs_error <= 0.15` & `z <= 3.0` |
| K04 | Jangkar A4: Klaim harga Leland ($k=0.01, N=52$, interior) | `anchor` (`analytic`) | `abs_error <= 3*SE + 0.05` |
| K05 | H1: `HEDGE_LELAND` menghilangkan defisit `HEDGE_BS` | hipotesis (`t-test`) | `t >= 2.575829` |
| K06 | H2: Hukum skala $TC_{\text{pv}} \propto k\sqrt{N}$ | hipotesis (`OLS + t-test`) | `alpha_N in [0.40, 0.60]`, `alpha_k in [0.90, 1.10]` |
| K07 | H3: Trade-off `SD(E_T)` vs `TC_pv` ($N=12 \to 252$) | hipotesis (`t-test`) | `t >= 2.575829` |
| K08 | H4: Rezim $Le \ge 1$ (`long` NaN) & galat `short` membesar | hipotesis (`t-test`) | `t >= 2.575829` |
| K09 | H5: Kontrol negatif plasebo $k=0$ (CRN diff == 0) | plasebo (`QNT-05`) | `crn_diff <= 1e-12` & `|z| < 2.575829` |
| K10 | Distribusi penuh & pergeseran ekor CVaR 5% | distribusi | `cvar5_lel > cvar5_bs` & 0 NaN |
| K11 | Audit biaya interior vs biaya penuh | struktural | `mean_full < mean_int` untuk semua $k>0$ |
| K12 | Detektor `hampa` (`QNT-14`) teruji | unit (`QNT-14`) | `1.0 == 1.0` |
| K13 | Paritas deterministik multi-worker `1/2/4/8` | determinisme (`QNT-10`) | `1.0 == 1.0` |
| K14 | Kelengkapan skema `results.json` & standar | integritas (`QNT-11..17`) | `1.0 == 1.0` |
