# Penjelasan Proyek Day 021l — Harmonia (Q16: Risk Parity / Equal Risk Contribution — Keunikan, Konveksitas Spinu, dan Stabilitas Estimasi)

## 1. Identitas dan Ringkasan Proyek

- **Kode & Nama:** `day021l` — **Harmonia** (`projects/ruby/day021l_harmonia_riskparity/`)
- **Jenis & Konsep:** Quant Penuh, **Q16** (*Risk Parity / Equal Risk Contribution — keunikan, konveksitas Spinu, dan stabilitas estimasi*)
- **Bahasa & Standar:** Ruby 3.3+ (stdlib murni, 0 gem eksternal), standar `8c9a0e68c766f9c1c646c40e3fafead95932770ab4249e54e3b4ca4a54f96499` (`UMM-01..12`, `QNT-01..17`, `RB-01..07`)
- **Pertanyaan Tunggal:** *Apakah solusi Equal Risk Contribution (ERC) atas kovarian SPD bersifat unik secara global di bawah formulasi konveks Spinu (diuji lewat multi-start acak dan dua solver independen Newton–Spinu vs Cyclical Coordinate Descent), bagaimana sifat perantara ERC di antara Equal-Weight ($1/N$) dan Global Minimum Variance (GMV) dalam risiko serta konsentrasi bobot, dan seberapa stabil bobot ERC terhadap ketidakpastian estimasi sampel terbatas?*
- **Sumber Data & Reproduksibilitas:** `data_source: "synthetic"`, `seed = 2026121012`, `spec_sha256 = 980d0aa55b0817ee331d0f11cd837e60ab34d248b300178f2084a20523e2244c`, `grid_checksum_fnv1a = 0x9fb09adb7cc007a4` (`full`, 4 worker, `6.00 dtk`).

## 2. Masalah dan Tujuan

Portofolio Equal-Weight ($1/N$) membagi modal merata tetapi memusatkan risiko pada aset bervolatilitas tinggi dan blok berkorelasi kuat; sebaliknya, Global Minimum Variance (GMV) meminimalkan varians tetapi bobotnya ekstrem dan amat peka terhadap galat estimasi kovarian $\hat{\Sigma}$. Portofolio Equal Risk Contribution (ERC) menyamakan kontribusi risiko $RC_i(w) = w_i (\Sigma w)_i / (w^\top \Sigma w) = 1/N$. Melalui transformasi log-penghalang Spinu (2013), masalah non-linear ERC berubah menjadi program konveks ketat tak berkendala atas $y \in \mathbb{R}_{++}^N$ yang menjamin keunikan global. Harmonia menguji secara empiris keunikan tersebut lintas multi-start dan dua solver independen, membuktikan jangkar analitik tertutup, dan membandingkan stabilitas bobot serta risiko OOS di bidang $(N, T)$.

## 3. Apa yang Dikerjakan Proyek

1. **Pencarian keunikan:** `git grep -ilE "riskparity|risk parity|equal risk contribution|spinu" -- docs projects` menemukan `day005j_factor_portfolio_lab` yang hanya menempatkan `RiskParity` sebagai salah satu dari 8 strategi *backtest*. Harmonia berfokus penuh pada bukti numerik keunikan & konveksitas ketat Spinu, sifat analitik 2-aset & korelasi seragam, ketaksamaan varians Maillard–Roncalli–Teïletche, serta stabilitas sampel terbatas di bidang $(N, T)$.
2. **Grid 36 sel + uji keunikan:** `3` struktur (`BLOCK_ASYM`, `FACTOR_HET`, `ISO_PLB`) $\times$ `3` dimensi ($N \in \{4, 8, 16\}$) $\times$ `4` ukuran sampel ($T \in \{60, 120, 250, 500\}$), `R = 32` replikasi per sel, ditambah `32` titik awal acak $\text{LogUniform}(10^{-3}, 10^3)$ dan `144` uji konveksitas ketat acak.

## 4. Uraian Kode

- `lib/harmonia/rng.rb`: `SplitMix64` $\to$ `Xoshiro256PP` dengan masker 64-bit eksplisit (`RB-05`) dan normal Marsaglia polar.
- `lib/harmonia/analytic.rb`: Cholesky $L L^\top = \Sigma$, `risk_contributions`, `rc_max_dev`, `hhi`, `weights_ew`, `weights_ivol`, `weights_gmv`, pembangkit kovarian `BLOCK_ASYM`, `FACTOR_HET`, `ISO_PLB`, dan sampel Wishart Gaussian.
- `lib/harmonia/solvers.rb`: `solve_erc_newton` (Newton–Raphson teredam pada formulasi Spinu) dan `solve_erc_ccd` (*Cyclical Coordinate Descent* akar kuadrat positif) serta `check_strict_convexity`.
- `lib/harmonia/metrics.rb`, `lib/harmonia/grid.rb`, `lib/harmonia/eval.rb`, `lib/harmonia/io_out.rb`: uji statistik Bonferroni ($m_{\text{fam}}=5$), paralelisme `Process.fork` + `IO.pipe` (`RB-06`), satu fungsi `evaluate_criterion` (`QNT-11`, `QNT-14`), dan penulis `results.json` & `grid.csv.gz`.
- `bin/harmonia`, `test/test_selftest.rb`: CLI runner & tepat 1 `def test_selftest` (`RB-04`).

## 5. Metode dan Alur Kerja

1. Mengunci `SPEC.md` dan `spec_sha256` sebelum eksekusi penuh.
2. Memverifikasi jangkar tertutup 2-aset ($\rho \in \{-0.6, 0, 0.4, 0.85\}$), korelasi seragam ($N=8, \rho=0.5$), kesepakatan Newton vs CCD, dan ketaksamaan varians Maillard–Roncalli–Teïletche.
3. Menjalankan uji multi-start (`32` titik awal acak per konfigurasi) dan konveksitas ketat (`144` pasangan acak).
4. Mengevaluasi stabilitas sampel terbatas pada `36` sel grid dan memverifikasi paritas bit-identik `--workers 1, 2, 4, 8`.

## 6. Output yang Ditargetkan

- `outputs/day021l/results.json`: jangkar `A1`–`A4`, hipotesis `H1`–`H5`, `criteria_summary`, 14 entri `criteria`, `vacuous_flags`, dan metrik volume `QNT-15` (`logic_lines_total = 1040`, `catalog = 4`, `non_catalog = 1036`, `theory_items_total = theory_items_unique = 15`).
- `outputs/day021l/grid.csv.gz`: tabel 36 sel lengkap berisi deviasi solver, volatilitas populasi & OOS, galat bobot $L_1$, HHI, serta `rc_dev_oos`.

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| K01 Dua aset tertutup invarian terhadap $\rho$ | `tercapai` | `max_err = 1.110e-16 <= 1e-11` | `anchors[0]` |
| K02 Korelasi seragam = *inverse-volatility* | `tercapai` | `max_err = 2.776e-17 <= 1e-11` | `anchors[1]` |
| K03 Kesepakatan Newton–Spinu vs CCD | `tercapai` | `diff = 6.911e-13 <= 1e-10` | `anchors[2]` |
| K04 Ketaksamaan varians $\sigma_{\text{GMV}} \le \sigma_{\text{ERC}} \le \sigma_{\text{EW}}$ | `tercapai` | `inequality = true` | `anchors[3]` |
| K05 Uji keunikan 32-start & konveksitas ketat | `sebagian` | `multi_diff = 1.70e-9 <= 1e-8`, `conv = 144/144` | `criteria[4]` |
| K06 H1: Stabilitas bobot `ERC` vs `GMV` | `tercapai` | `diff = 0.6874`, `t = 22.94 >= 2.5758` | `hypotheses[0]` |
| K07 H2: `ERC` turunkan `rc_max_dev` & var vs `EW` | `tercapai` | `rc_diff = 0.0420`, `min_t = 61.06` | `hypotheses[1]` |
| K08 H3: Konsistensi galat `ERC` ($T: 60\to 500$) | `tercapai` | `l1_decay = 0.0528`, `min_t = 7.30` | `hypotheses[2]` |
| K09 H4: Diversifikasi HHI `ERC < GMV` | `tercapai` | `hhi_diff = 0.9109`, `t = 29.64` | `hypotheses[3]` |
| K10 H5: Plasebo `ISO_PLB` ($N=8, T=250$) | `tercapai` | `pop_err = 0.0`, `rel_vol = 0.00375` | `hypotheses[4]` |
| K11 Peta lengkap 36 sel bebas NaN/Inf | `tercapai` | `36/36 finite` | `criteria[10]` |
| K12 Detektor `hampa` (`QNT-14`) | `tercapai` | `3/3 triggers detected` | `test/test_selftest.rb` |
| K13 Paritas deterministik multi-worker | `tercapai` | `checksum = 0x9fb09adb7cc007a4` | `--check-parity` |
| K14 Kelengkapan skema & standar Ruby | `tercapai` | `complete` | `check_project_standard.py` |

**Ringkasan:** **`13/14 tercapai`**, **`1/14 sebagian` (`K05`)**, `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`.

## 8. Penjelasan Bagian yang Sebagian Tercapai (`K05`)

- **FAKTA:** Pada uji keunikan global 32 titik awal acak $\text{LogUniform}(10^{-3}, 10^3)$, seluruh 144 uji konveksitas ketat lulus (`144/144`) dan kesepakatan antar-solver `max_solver_diff = 6.91e-13`, namun simpangan maksimum multi-start tercatat `multi_diff = 1.70e-9` — jauh di bawah batas falsifier `1e-8` (tidak ada solusi kedua), tetapi sedikit di atas ambang penuh `1e-10` sehingga `evaluate_criterion` memetakannya ke `sebagian`.
- **PENYEBAB:** Pada titik awal ekstrem $y_i^{(0)} \sim 10^3$, solver `CCD` berhenti tepat setelah kriteria henti `rc_max_dev <= 1e-12` terpenuhi, yang menyisakan residu bobot $O(10^{-9})$ terhadap titik tetap Newton.

## 9. Landasan Teori (15 Poin Unik)

1. **Definisi kontribusi risiko marjinal:** Berdasarkan teorema Euler untuk fungsi homogen derajat-1 $\sigma(w) = \sqrt{w^\top \Sigma w}$, risiko total terdekomposisi eksak menjadi $\sum_i w_i \partial_{w_i}\sigma(w)$.
2. **Kondisi Equal Risk Contribution:** Portofolio ERC memenuhi $w_i (\Sigma w)_i = w_j (\Sigma w)_j$ untuk seluruh pasangan aset $(i, j)$ dengan $w > 0$.
3. **Formulasi konveks ketat Spinu (2013):** Masalah $f(y) = \frac{1}{2} y^\top \Sigma y - \sum_i \ln y_i$ atas $y \in \mathbb{R}_{++}^N$ memiliki Hessian $\Sigma + \text{diag}(y_i^{-2}) \succ 0$ yang definit positif ketat di seluruh ortan positif.
4. **Keunikan global solusi ERC:** Konveksitas ketat $f(y)$ dan perilaku koersif di batas $y_i \to 0^+$ dan $y_i \to \infty$ menjamin adanya tepat satu minimizer global $y^*$ untuk sembarang $\Sigma \succ 0$.
5. **Invariansi korelasi pada $N=2$:** Untuk dua aset, persamaan $w_1^2 \sigma_1^2 + \rho w_1 w_2 \sigma_1 \sigma_2 = w_2^2 \sigma_2^2 + \rho w_1 w_2 \sigma_1 \sigma_2$ membatalkan suku $\rho$ secara eksak sehingga $w_1^* = \sigma_2/(\sigma_1+\sigma_2)$.
6. **Korelasi seragam dan *inverse-volatility*:** Jika $\rho_{ij} = \rho \ge 0$ seragam untuk $i \ne j$, substitusi $w_i \propto 1/\sigma_i$ membuat seluruh $RC_i$ identik dengan $1/N$.
7. **Algoritma *Cyclical Coordinate Descent*:** Pembaruan satu koordinat $y_i$ pada formulasi Spinu mereduksi sistem non-linear menjadi persamaan kuadrat skalar dengan akar positif unik.
8. **Ketaksamaan varians Maillard–Roncalli–Teïletche (2010):** Karena GMV meminimalkan varians tanpa batasan risiko dan EW berfokus pada kesamaan modal, selalu berlaku $\sigma_{\text{GMV}} \le \sigma_{\text{ERC}} \le \sigma_{\text{EW}}$ (untuk $\rho > 0$ heterogen).
9. **Kepekaan estimasi GMV terhadap $\hat{\Sigma}^{-1}$:** Inversi kovarian sampel $\hat{\Sigma}$ mengamplifikasi eigen-nilai kecil yang ber-noise, memicu galat bobot $L_1$ besar dan posisi ekstrem.
10. **Stabilitas bobot ERC di sampel terbatas:** Karena ERC menghindari inversi matriks penuh dan menjaga seluruh $w_i > 0$, galat estimasi bobot $\|\hat{w}_{\text{ERC}} - w^*\|_1$ jauh lebih kecil daripada GMV.
11. **Konsentrasi bobot Herfindahl–Hirschman Index:** Nilai $\text{HHI} = \sum w_i^2$ mengukur ketimpangan alokasi modal, menempatkan ERC di antara $1/N$ dan konsentrasi tinggi GMV.
12. **Runtuhnya strategi pada plasebo isotropik:** Saat $\Sigma = \sigma_0^2 I_N$, simetri permutasi memaksa `ERC`, `EW`, `IVOL`, dan `GMV` menyatu identik ke $1/N$.
13. **Konsistensi sampel $O(T^{-1/2})$:** Seiring $T$ meningkat dari $60$ ke $500$, deviasi kovarian sampel menyusut sehingga galat bobot dan deviasi `RC` out-of-sample ERC meluruh signifikan.
14. **Paralelisme deterministik `Process.fork` + `IO.pipe`:** Pembagian tugas statis dan pengurutan eksplisit menurut `cell_id` menjamin `grid_checksum_fnv1a` bit-identik di `--workers 1, 2, 4, 8`.
15. **Koreksi Bonferroni & deteksi `hampa`:** Ambang $z_{\text{crit}} = 2.5758$ mengendalikan galat keluarga $m_{\text{fam}}=5$ dengan lantai `SE >= 1e-12` untuk integritas uji stokastik.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** Seluruh jangkar analitik (`A1`–`A4`), lima hipotesis utama (`H1`–`H5`), dan plasebo `ISO_PLB` berstatus `tercapai`, sedangkan uji multi-start `K05` berstatus `sebagian` (`1.70e-9 <= 1e-8`, `144/144` konveksitas ketat) tanpa ditemukan solusi kedua.
- **Deviasi:** (1) Dokumen penjelasan memakai pola nama `day021l_quant_harmonia-riskparity.md` mengikuti `UMM-05`/`check_docs.py`. (2) Ringkasan buku diperbarui di `site/content/summaries.json` dan diverifikasi `scripts/build_book_data.py --check`.
- **Batasan model:** Seluruh data return bersifat sintetis Gaussian i.i.d. tanpa ekor gemuk, biaya transaksi, atau kendala bobot batas atas/bawah.

## 11. Referensi dan Jejak Bukti

- Kode sumber: `projects/ruby/day021l_harmonia_riskparity/`
- Keluaran terverifikasi: `outputs/day021l/results.json`, `outputs/day021l/grid.csv.gz`
- Verifikasi: `ruby -Ilib:test test/test_selftest.rb`, `rake`, `bin/harmonia --check-parity`, `bin/harmonia --workers 4 --out ../../../outputs/day021l`, `check_project_standard.py` (`0 pelanggaran`).
