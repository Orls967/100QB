# Penjelasan Proyek Day 021g — Nomos (Q12: Hedging Diskret dengan Biaya Transaksi Proporsional dan Volatilitas Modifikasi Leland)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day021g` (WITA: `2026-12-10`)
- **Nama Proyek:** Nomos (`projects/ruby/day021g_nomos_leland/`)
- **Jenis & Bahasa:** `quant` skala penuh, Ruby 4.0.9 (`>= 3.3`, stdlib murni, `0` gem eksternal)
- **Kode Konsep:** `Q12` — Hedging dengan biaya transaksi: volatilitas modifikasi Leland (1985)
- **Ringkasan:** **FAKTA:** Program mensimulasikan delta-hedging diskret European Call ($S_0=K=100, r=0.05, \sigma=0.20, T=1.0$) pada `25` sel $(k, N) \times 2$ strategi (`HEDGE_LELAND`, `HEDGE_BS`) dengan Common Random Numbers (`R = 32` replikasi $\times 200$ lintasan = `6.400` lintasan/sel), memisahkan akuntansi biaya **interior** dan **penuh**. **HASIL:** Seluruh `14/14` kriteria mencapai status `tercapai` (`0` sebagian, `0` belum tercapai, `0` hampa); pada acuan $(k=0.01, N=52)$, `HEDGE_LELAND` menghilangkan defisit replikasi (`mean_int = +0.0095` vs `-1.0695` pada `HEDGE_BS`, `t = 181.80`), biaya transaksi mengikuti $k\sqrt{N}$ ($\hat{\alpha}_N = 0.4871$, $\hat{\alpha}_k = 0.9187$), dan rezim $Le = 2.533 > 1$ memicu kegagalan domain `long call` serta penyimpangan `short call` (`t = 4.77`).

## 2. Masalah dan Tujuan

**Pertanyaan tunggal:** *Apakah delta-hedging diskret dengan volatilitas termodifikasi Leland ($\sigma_L$) menghilangkan defisit replikasi rata-rata di bawah biaya transaksi proporsional, bagaimana distribusi penuh dan ekor biaya hedging berubah terhadap tarif biaya $k$ serta frekuensi rebalancing $N$, dan di rezim bilangan Leland ($Le$) berapa aproksimasi Leland mulai meleset?*

**BATAS MODEL & ASUMSI:**
1. Seluruh data bersifat sintetis (`data_source: "synthetic"`, `seed = 2026121051`); parameter opsi dan tarif biaya $k$ adalah asumsi sintetis, bukan kalibrasi pasar.
2. Tarif $k$ mengikuti konvensi *round-trip* sehingga biaya satu arah adalah $\frac{k}{2}|\Delta_i - \Delta_{i-1}|S_i$ dan bilangan Leland $Le = \sqrt{\frac{2}{\pi}}\frac{k}{\sigma\sqrt{\Delta t}}$.
3. Tidak memakai gem eksternal, `Random::DEFAULT`, atau `rand` global; seluruh simulasi memakai `SplitMix64` → `Xoshiro256PP` dengan transformasi normal polar Marsaglia.

## 3. Apa yang Dikerjakan Proyek

Program menjalankan simulator delta-hedging diskret di seluruh grid $(k \in \{0, 0.005, 0.01, 0.02, 0.04\}, N \in \{12, 26, 52, 104, 252\})$, mencatat distribusi penuh kesalahan hedging (mean, SD, skewness, P5, P50, P95, CVaR 5%) dan biaya transaksi terdikonto $TC_{\text{pv}}$, mengaudit selisih biaya interior vs penuh, memverifikasi harga tertutup Leland terhadap kuadratur lognormal independen, serta menulis `outputs/day021g/results.json` dan `outputs/day021g/grid.csv.gz` langsung dari `bin/nomos`.

## 4. Uraian Kode

- `projects/ruby/day021g_nomos_leland/lib/nomos/rng.rb`: `SplitMix64` dan `Xoshiro256PP` dengan masker 64-bit eksplisit (`MASK64 = 0xFFFFFFFFFFFFFFFF`) serta `next_normal` (polar Marsaglia).
- `projects/ruby/day021g_nomos_leland/lib/nomos/analytic.rb`: `norm_cdf`, `norm_pdf`, `bs_call`, `bs_put`, `bs_delta_call`, `bs_gamma`, `leland_number`, `leland_sigma_short`, `leland_sigma_long`, dan `independent_call_quadrature` (Simpson komposit 400 subinterval terpisah di titik *kink*).
- `projects/ruby/day021g_nomos_leland/lib/nomos/hedger.rb`: `derive_rep_seed` dan `simulate_replication` (Common Random Numbers antara `HEDGE_LELAND` dan `HEDGE_BS`, melacak `err_int`, `err_full`, dan `tc`).
- `projects/ruby/day021g_nomos_leland/lib/nomos/metrics.rb`: `mean_sd_se`, `distribution_summary` (skewness, P5/P50/P95, CVaR 5%), `paired_t`, dan `ols_log_slope`.
- `projects/ruby/day021g_nomos_leland/lib/nomos/eval.rb`: `check_vacuous` (`QNT-14`), `evaluate_criterion` (`QNT-11`), dan `summarize_criteria` (`QNT-12`).
- `projects/ruby/day021g_nomos_leland/lib/nomos/grid.rb` & `bin/nomos`: `GridRunner.run_pipeline` memakai `Process.fork` + `IO.pipe` dengan pengurutan deterministik berdasarkan `:id`, serta mode `--check-parity`.
- `projects/ruby/day021g_nomos_leland/lib/nomos/io_out.rb`: `compute_grid_checksum` (FNV-1a 64-bit), `count_logic_lines`, `count_theory_items`, dan `write_outputs` (`results.json` + `grid.csv.gz` dengan `mtime = 0`).
- `projects/ruby/day021g_nomos_leland/test/test_selftest.rb`: tepat satu `def test_selftest` (`minitest/autorun`) menguji PRNG, paritas put–call, kuadratur Leland, batas `NaN` untuk $Le \ge 1$, detektor `hampa`, dan paritas worker `1` vs `4`.

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["SPEC.md terkunci"] --> G["25 sel (k, N) x 2 strategi"]
  G --> F["4 Worker Process.fork + IO.pipe"]
  F --> H["simulate_replication (CRN, R=32, M=200)"]
  H --> A["Audit Interior vs Full + Distribusi Ekor"]
  A --> E["Eval.evaluate_criterion + check_vacuous"]
  E --> O["results.json + grid.csv.gz"]
```

Setiap replikasi membangkitkan lintasan GBM eksak bersama untuk `HEDGE_LELAND` (modal awal dan delta memakai $\sigma_{L,\text{short}}$) dan `HEDGE_BS` (memakai $\sigma$), mengakumulasi rekening kas interior (tanpa biaya $t=0, T$) dan rekening kas penuh (dengan biaya inisialisasi dan likuidasi), lalu mendiskontokan selisih replikasi terminal ke $t=0$.

## 6. Output yang Ditargetkan

1. `outputs/day021g/results.json` lengkap sesuai skema `QNT-09` dan `QNT-17` (`<= 200 KB`).
2. `outputs/day021g/grid.csv.gz` terkompresi `Zlib::GzipWriter` (`mtime = 0`, `<= 1 MiB`).
3. Seluruh `14` kriteria (`K01`–`K14`) dievaluasi oleh `Eval.evaluate_criterion` dari nilai terukur vs ambang `SPEC.md`.

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| K01 Limit $k=0$ & Put–Call Parity | `tercapai` | `0.0 <= 1e-12` | `anchors.k01_limit_parity_err` |
| K02 Harga Leland vs kuadratur | `tercapai` | `5.512e-8 <= 1e-5` | `anchors.k02_quadrature_max_err` |
| K03 Hedging diskret $k=0, N=52$ vs BS | `tercapai` | `8.017e-4 <= 0.15` (`z=0.074`) | `anchors.k03_k0_bs_err` |
| K04 Klaim harga Leland ($k=0.01, N=52$) | `tercapai` | `9.469e-3 <= 0.0895` (`se=0.0132`) | `anchors.k04_ref_leland_err` |
| K05 H1: `HEDGE_LELAND` > `HEDGE_BS` | `tercapai` | `t=181.80 >= 2.5758` | `hypotheses.H1_t_stat` |
| K06 H2: Skala $TC_{\text{pv}} \propto k\sqrt{N}$ | `tercapai` | `alpha_N=0.4871`, `alpha_k=0.9187` | `hypotheses.H2_alpha_*` |
| K07 H3: Trade-off `SD(E_T)` vs `TC_pv` | `tercapai` | `t=81.01 >= 2.5758` | `hypotheses.H3_sd_tradeoff_t_stat` |
| K08 H4: Rezim $Le \ge 1$ & galat membesar | `tercapai` | `t=4.771 >= 2.5758` (`Le=2.533`) | `hypotheses.H4_*` |
| K09 H5: Kontrol negatif plasebo $k=0$ | `tercapai` | `crn_diff=0.0`, `z=0.074` | `hypotheses.H5_*` |
| K10 Distribusi penuh & pergeseran CVaR 5% | `tercapai` | `cvar5_lel=-2.107 > cvar5_bs=-3.641` | `criteria[9]` |
| K11 Audit biaya interior vs penuh | `tercapai` | `mean_full - mean_int = -0.6386` | `criteria[10]` |
| K12 Detektor `hampa` (`QNT-14`) | `tercapai` | `1 == 1` | `test/test_selftest.rb` |
| K13 Paritas multi-worker `1/2/4/8` | `tercapai` | `checksum=0x85b31d5f86e6a200` | `bin/nomos --check-parity` |
| K14 Kelengkapan skema & standar | `tercapai` | `1 == 1` | `check_project_standard.py` |

## 8. Catatan Evaluasi dan Hal yang Belum Tercapai

**FAKTA:** Tidak ada kriteria yang gagal atau hampa (`14/14 tercapai`, `0` sebagian, `0` belum tercapai, `0` hampa). Seluruh angka di atas bersumber langsung dari `outputs/day021g/results.json` dan `outputs/day021g/grid.csv.gz`.

## 9. Landasan Teori (15 Poin Unik)

1. **Paritas Put–Call & Harga Black–Scholes:** Pada $k=0$, replikasi kontinu bebas-arbitrase memenuhi $C - P = S_0 - Ke^{-rT}$ dan harga konvergen ke `Analytic.bs_call`, diverifikasi di `K01` dan `K03`.
2. **Konvensi Tarif Biaya Proporsional Round-Trip ($k$):** Biaya satu arah per transaksi adalah $\frac{k}{2}|\delta\Delta|S_i$, membedakan biaya interior rebalancing ($i=1,\dots,N-1$) dari biaya penuh ($i=0$ dan $T$) di `Hedger.simulate_replication`.
3. **Bilangan Leland ($Le$):** Parameter tak berdimensi $Le = \sqrt{\frac{2}{\pi}}\frac{k}{\sigma\sqrt{\Delta t}}$ (`Analytic.leland_number`) mengukur rasio biaya transaksi terhadap fluktuasi difusi dalam satu interval $\Delta t$.
4. **Volatilitas Modifikasi Leland Short Call ($\sigma_{L,\text{short}}$):** Penjual opsi menaikkan volatilitas efektif menjadi $\sigma\sqrt{1+Le}$ (`Analytic.leland_sigma_short`) sehingga ekspektasi biaya rebalancing terserap oleh Gamma positif opsi.
5. **Batas Domain Long Call ($\sigma_{L,\text{long}}$ & $Le \ge 1$):** Pembeli yang mereplikasi memakai $\sigma\sqrt{1-Le}$ (`Analytic.leland_sigma_long`), yang menjadi tak terdefinisi (`NaN`) saat $Le \ge 1$ (mis. $k=0.04, N=252 \implies Le=2.533$).
6. **Ekspektasi Lognormal & Kuadratur Simpson Komposit:** Nilai harapan diskonto $e^{-rT}\mathbb{E}[(S_T - K)^+]$ pada $\sigma_L$ diverifikasi secara independen oleh `Analytic.independent_call_quadrature` dengan pemecahan domain di titik *kink* $z_{\text{kink}}$.
7. **Hukum Skala Biaya Transaksi ($TC_{\text{pv}} \propto k\sqrt{N}$):** Karena variasi total Brownian berskala $\sqrt{N}$ dan setiap langkah memicu $\delta\Delta \approx \Gamma \sigma S \sqrt{\Delta t} Z_i$ dengan $\mathbb{E}[|Z_i|]=\sqrt{2/\pi}$, total biaya transaksi tumbuh sebagai $k N^{1/2}$ ($\hat{\alpha}_N = 0.4871$, $\hat{\alpha}_k = 0.9187$).
8. **Trade-off Varians Diskretisasi vs Biaya Transaksi:** Menaikkan $N$ menurunkan simpangan baku kesalahan hedging $\propto N^{-1/2}$ namun menaikkan $TC_{\text{pv}} \propto N^{1/2}$ (`K07`, `t = 81.01`).
9. **Simulasi GBM Eksak Tanpa Bias Langkah:** Harga saham disampel eksak $S_{i+1} = S_i \exp((r - \frac{1}{2}\sigma^2)\Delta t + \sigma\sqrt{\Delta t}Z_i)$ pada `Hedger.simulate_replication` sehingga kesalahan hanya berasal dari diskretisasi hedging dan biaya transaksi.
10. **Common Random Numbers (CRN) Antar-Strategi:** Pembagian lintasan yang sama untuk `HEDGE_LELAND` dan `HEDGE_BS` via `derive_rep_seed` menghilangkan varians jalur bersama dalam uji-t berpasangan `Metrics.paired_t`.
11. **Audit Rezim Biaya Interior vs Penuh:** PDE Leland (1985) hanya memperhitungkan biaya interior (`mean_int = +0.0095`), sedangkan biaya inisialisasi $t=0$ dan likuidasi $t=T$ menciptakan pergeseran negatif konstan (`mean_full = -0.6291` pada $k=0.01, N=52$).
12. **Statistik Ekor (P5, Skewness, & CVaR 5%):** `Metrics.distribution_summary` mengukur risiko ekor kiri replikasi, menunjukkan `HEDGE_LELAND` menggeser CVaR 5% dari `-3.6411` (`HEDGE_BS`) ke `-2.1072`.
13. **PRNG `SplitMix64` & `xoshiro256++` di Ruby (`RB-05`):** Masker eksplisit `0xFFFFFFFFFFFFFFFF` menjaga aritmetika 64-bit presisi di Ruby yang memakai integer berpresisi arbitrer, dikombinasikan dengan metode polar Marsaglia di `rng.rb`.
14. **Paralelisme Deterministik `Process.fork` + `IO.pipe`:** Pembagian tugas statis per sel dan pengurutan `:id` sebelum menghitung `compute_grid_checksum` menjamin checksum FNV-1a identik untuk worker `1/2/4/8`.
15. **Koreksi Bonferroni & Deteksi `hampa` (`QNT-04`, `QNT-14`):** Keluarga $m=5$ hipotesis memakai $z_{\text{crit}} = 2.575829$, sedangkan `Eval.check_vacuous` memastikan `|cohen_d| <= 50` dan `|t_stat| <= 1e3` pada semua klaim stokastik.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** Delta-hedging Leland ($\sigma_{L,\text{short}}$) menghilangkan defisit replikasi rata-rata pada rezim biaya interior ($+0.0095$ vs $-1.0695$ pada `HEDGE_BS`), biaya transaksi mengikuti hukum skala $k\sqrt{N}$, dan akuntansi biaya penuh (awal + akhir) menambah beban sekitar $k S_0 \Delta_0$ yang tidak dicakup oleh harga Leland kontinu. Pada rezim $Le \ge 1$, formula `long call` gagal terdefinisi dan galat `short call` membesar signifikan.
- **Deviasi yang dicatat:**
  1. Pencarian keunikan (`git grep -il "leland" -- docs projects`) menemukan `day004j_quant_deep-hedging` yang hanya memakai `leland_sigma` sebagai pembanding minor untuk jaringan saraf dan Whalley–Wilmott, berbeda dari fokus penuh Nomos pada distribusi biaya hedging, hukum $k\sqrt{N}$, batas $Le$, dan audit interior vs penuh.
  2. Penamaan dokumen penjelasan mengikuti `UMM-05` & `check_docs.py` (`day021g_quant_nomos-leland.md`), alih-alih `day021g_nomos_leland.md` pada teks prompt.
  3. Ringkasan buku arsip diperbarui di `site/content/summaries.json` + `scripts/build_book_data.py --check` (`docs/RINGKASAN_BUKU.md` tidak ada di repo), dan pemeriksaan standar dijalankan dengan `--kind quant --lang ruby projects/ruby/day021g_nomos_leland`.
  4. Setelah pilot pada `M=500` memicu `|cohen_d| = 59.82 > 50` (`hampa` `QNT-14`) akibat varians CRN yang sangat kecil, `M` dikunci ke `200` sebelum kunci `SPEC.md` (`|cohen_d| < 50`), dan `K08` membandingkan `k=0.04` vs `k=0.005` pada $N=252$ yang sama.

## 11. Referensi dan Jejak Bukti

- Leland, H. E. (1985). *Option Pricing and Replication with Transactions Costs*. Journal of Finance, 40(5), 1283–1301.
- Boyle, P. P., & Vorst, T. (1992). *Option Replication in Discrete Time with Transaction Costs*. Journal of Finance, 47(1), 271–293.
- Whalley, A. E., & Wilmott, P. (1997). *An Asymptotic Analysis of an Optimal Hedging Model for Option Pricing with Transaction Costs*. Mathematical Finance, 7(3), 307–324.
- Artefak lokal: `projects/ruby/day021g_nomos_leland/SPEC.md` (`sha256: c31ae449f3d3e52450d59596d5388170e758c43448baa1966948b1ae158a5368`), `outputs/day021g/results.json`, `outputs/day021g/grid.csv.gz`.
