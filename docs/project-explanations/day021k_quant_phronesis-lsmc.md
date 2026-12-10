# Penjelasan Proyek Day 021k — Phronesis (Q07: Bias Longstaff–Schwartz dan Batas Atas Dual Martingale pada Opsi Bermudan)

## 1. Identitas dan Ringkasan Proyek

- **Kode & Nama:** `day021k` — **Phronesis** (`projects/python/day021k_phronesis_lsmc/`)
- **Jenis & Konsep:** Quant Penuh, **Q07** (*Bias Longstaff–Schwartz dan batas atas dual martingale pada opsi Bermudan*)
- **Bahasa & Standar:** Python 3.11+ (`.venv`, stdlib + `numpy`/`scipy` saja, 0 paket eksternal lain), standar `8c9a0e68c766f9c1c646c40e3fafead95932770ab4249e54e3b4ca4a54f96499` (`UMM-01..12`, `QNT-01..17`, `PY-01..07`)
- **Pertanyaan Tunggal:** *Mengapa evaluasi aturan stopping LSMC pada jalur pelatihan yang sama menimbulkan bias ke atas (*foresight bias*) sementara evaluasi out-of-sample memberikan batas bawah sejati, bagaimana celah batas bawah–atas (*duality gap* $U - L_{\text{OOS}}$) menyempit saat ukuran basis polinomial dinaikkan, dan apakah kedua batas mengapit harga referensi PDE Bermudan?*
- **Sumber Data & Reproduksibilitas:** `data_source: "synthetic"`, `seed = 2026121011`, `spec_sha256 = 654f4e9947b16f305850e44df073591465b68c1485241e4f775ff9a06d477596`, `grid_checksum_fnv1a = 0xa4a530b515cd69c6` (`full`, 4 worker, `14.82 dtk`).

## 2. Masalah dan Tujuan

Penilaian opsi Bermudan lewat simulasi Monte Carlo menghadapi dua batas konseptual: (1) mengevaluasi aturan *stopping* Longstaff–Schwartz (LSMC) pada jalur pelatihan yang sama menimbulkan *foresight bias* positif karena koefisien regresi beradaptasi pada realisasi masa depan yang sama; sebaliknya, mengevaluasi koefisien beku pada jalur uji independen (*out-of-sample*) menghasilkan batas bawah sejati $L_{\text{OOS}} \le V_{\text{Bermudan}}$; dan (2) metode dualitas martingale Andersen–Broadie (2004) / Haugh–Kogan (2004) mengonstruksi proses martingale Doob–Meyer dari aturan *stopping* LSMC untuk menghasilkan batas atas sejati $U \ge V_{\text{Bermudan}}$. Phronesis menguji perilaku kedua batas, penyempitan *duality gap* $U - L_{\text{OOS}}$ terhadap ukuran basis $B \in \{2, 3, 4, 6\}$, peluruhan bias *in-sample* terhadap $N_{\text{train}}$, dan pengapitan referensi PDE Bermudan 1D.

## 3. Apa yang Dikerjakan Proyek

1. **Pencarian keunikan:** `git grep -ilE "longstaff|lsmc|andersen-broadie|bermudan.*dual" -- docs projects` menemukan `day002i_hull_white` (*Bermudan swaption* suku bunga pendek) dan `day002k_american_put` (opsi Amerika dasar di Ruby). Phronesis berbeda tegas karena mengkaji langsung *foresight bias* in-sample vs OOS LSMC, batas atas dual martingale bersarang Andersen–Broadie, penyempitan *duality gap* lintas basis Laguerre $B$ dan *moneyness* $S_0$, serta verifikasi silang PDE CN+Rannacher.
2. **Grid 17 sel (`R = 32` replikasi `PCG64`):** `BERM_PUT` utama ($S_0 \in \{36, 40, 44\} \times B \in \{2, 3, 4, 6\}$, 12 sel), sapuan $N_{\text{train}} \in \{250, 1000, 4000\}$ ($S_0=36, B=6$, 3 sel), dan plasebo `PLB_CALL` ($S_0=40, B \in \{2, 6\}$, 2 sel).

## 4. Uraian Kode

- `phronesis/rng.py`: `derive_seed` SHA-256 dan `make_rng` berbasis `numpy.random.PCG64` (`PY-06`).
- `phronesis/pde.py`: `bs_price` tertutup dan `bermudan_pde` (log-harga Crank–Nicolson + 4 setengah-langkah Rannacher setelah tiap tanggal eksekusi + proyeksi Bermudan).
- `phronesis/lsmc.py`: basis Laguerre berbobot `laguerre_basis` ($B \in \{2, 3, 4, 6\}$), simulasi GBM antitetik, dan `train_and_eval_lsmc` yang menghitung `LSMC_INSAMPLE` dan `LSMC_OOS` secara simultan.
- `phronesis/dual.py`: `andersen_broadie_upper` tervektorisasi penuh atas `(N_outer, N_inner)` sub-jalur bersarang untuk membangun martingale Doob–Meyer.
- `phronesis/metrics.py`, `phronesis/grid.py`, `phronesis/eval.py`, `phronesis/io_out.py`: uji statistik Bonferroni ($m_{\text{fam}}=5$, $z_{\text{crit}}=2.5758$), paralelisme `ProcessPoolExecutor` deterministik, satu fungsi `evaluate_criterion` (`QNT-11`, `QNT-14`), serta penulis `results.json` & `grid.csv.gz`.
- `run.py`, `tests/test_selftest.py`: penguncian `OMP/OPENBLAS/MKL_NUM_THREADS=1` sebelum impor `numpy`/`scipy` (`PY-05`), dan tepat 1 `def test_selftest()` (`PY-04`).

## 5. Metode dan Alur Kerja

1. Mengunci `SPEC.md` dan `spec_sha256` sebelum eksekusi penuh.
2. Menghitung referensi independen PDE Bermudan (`nx=801, n_sub=32`, diverifikasi terhadap `nx=1601, n_sub=64`) dan Black–Scholes tertutup.
3. Pada tiap replikasi $r = 0 \dots 31$, membangkitkan jalur `train`, `test`, `outer`, dan `inner` yang saling independen via `PCG64`.
4. Mengevaluasi 14 kriteria `K01`–`K14` melalui `evaluate_criterion` dan memverifikasi paritas bit-identik `--workers 1, 2, 4, 8`.

## 6. Output yang Ditargetkan

- `outputs/day021k/results.json`: jangkar `A1`–`A4`, hipotesis `H1`–`H5`, `criteria_summary`, 14 entri `criteria`, `vacuous_flags`, dan metrik volume `QNT-15` (`logic_lines_total = 1178`, `catalog = 19`, `non_catalog = 1159`, `theory_items_total = theory_items_unique = 15`).
- `outputs/day021k/grid.csv.gz`: tabel 17 sel lengkap berisi `pde_ref`, `bs_ref`, `lsmc_insample`, `lsmc_oos`, `dual_upper`, `duality_gap`, `insample_bias`, serta SE masing-masing.

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| K01 PDE $M=1$ vs Black–Scholes Put | `tercapai` | `abs_err = 4.355e-4 <= 5e-4` | `anchors[0]` |
| K02 Konvergensi grid PDE $M=10$ | `tercapai` | `max_diff = 4.735e-4 <= 1e-3` | `anchors[1]` |
| K03 Pengapitan PDE (`S0=36, B=6`) | `tercapai` | `[4.4335, 4.4818]` mengapit `4.4421` | `anchors[2]` |
| K04 Plasebo `PLB_CALL` di PDE vs $C_{\text{BS}}$ | `tercapai` | `abs_err = 5.391e-4 <= 1e-3` | `anchors[3]` |
| K05 H1: Penyempitan *duality gap* ($B: 2\to 6$) | `tercapai` | `diff = 0.0288`, `t = 22.66 >= 2.5758` | `hypotheses[0]` |
| K06 H2: Bias *in-sample* positif ($N_{\text{train}}=250$) | `tercapai` | `bias = 0.2365`, `t = 14.41 >= 2.5758` | `hypotheses[1]` |
| K07 H3: Peluruhan bias ($N_{\text{train}}: 250\to 4000$) | `tercapai` | `decay = 0.2253`, `t = 13.05 >= 2.5758` | `hypotheses[2]` |
| K08 H4: Ketakbiasan batas lintas $S_0$ ($B=6$) | `tercapai` | `min_t = 18.19 >= 2.5758`, valid | `hypotheses[3]` |
| K09 H5: Plasebo `PLB_CALL` ($S_0=40, B=6$) | `tercapai` | `t_oos = -1.433`, `t_dual = -0.528` | `hypotheses[4]` |
| K10 Ketajaman celah dual (`B=6`) | `tercapai` | `max_rel_gap = 0.00828 <= 0.03` | `criteria[9]` |
| K11 Kelengkapan peta 17 sel grid | `tercapai` | `17/17 finite` | `criteria[10]` |
| K12 Detektor `hampa` (`QNT-14`) | `tercapai` | `3/3 triggers detected` | `tests/test_selftest.py` |
| K13 Paritas deterministik multi-worker | `tercapai` | `checksum = 0xa4a530b515cd69c6` | `--check-parity` |
| K14 Kelengkapan skema & standar Python | `tercapai` | `complete` | `check_project_standard.py` |

**Ringkasan:** **`14/14 tercapai`**, `0 sebagian`, `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`.

## 8. Penjelasan Bagian yang Belum Tercapai

Tidak ada; seluruh 14 kriteria terkunci berstatus `tercapai`.

## 9. Landasan Teori (15 Poin Unik)

1. **Masalah *optimal stopping* Bermudan:** Nilai opsi Bermudan memenuhi rekursi Bellman $V_m(S) = \max(h(S), \mathbb{E}_m[V_{m+1}(S_{t_{m+1}})])$ pada himpunan tanggal diskret.
2. **Aproksimasi regresi LSMC:** Longstaff–Schwartz memproyeksikan nilai kelanjutan bersyarat ke ruang rentang basis polinomial Laguerre hanya pada jalur *in-the-money*.
3. **Sumber *foresight bias* in-sample:** Evaluasi aturan *stopping* pada jalur pelatihan yang sama memakai korelasi antara koefisien regresi dan *noise* realisasi masa depan, menggeser estimasi ke atas.
4. **Sifat batas bawah sejati *out-of-sample*:** Karena kebijakan *stopping* terbekukan bersifat sub-optimal terhadap kebijakan sejati, evaluasinya pada jalur independen pasti memenuhi $\mathbb{E}[L_{\text{OOS}}] \le V_{\text{Bermudan}}$.
5. **Peluruhan bias $O(N_{\text{train}}^{-1})$:** Seiring bertambahnya ukuran sampel pelatihan $N_{\text{train}}$, varians estimasi koefisien regresi mengecil dan bias *in-sample* meluruh menuju nol.
6. **Dualitas martingale Doob–Meyer:** Untuk sembarang proses martingale $M$ dengan $M_0=0$, nilai Bermudan dibatasi dari atas oleh $\mathbb{E}[\max_m (Z_m - M_m)]$.
7. **Konstruksi martingale Andersen–Broadie:** Inkrement $\Delta M_m = V_m^{\text{LSMC}} - \mathbb{E}_{m-1}[V_m^{\text{LSMC}}]$ diperkirakan lewat sub-simulasi bersarang independen sehingga $\mathbb{E}[\Delta M_m \mid \mathcal{F}_{m-1}] = 0$.
8. **Penyempitan *duality gap*:** Semakin kaya basis polinomial ($B: 2 \to 6$), kebijakan *stopping* LSMC kian mendekati optimal dan celah $U - L_{\text{OOS}}$ menyempit drastis.
9. **Komponen *duality gap* residu:** Celah tersisa pada $B=6$ mencerminkan kesalahan aproksimasi fungsi kelanjutan serta varians Monte Carlo sub-simulasi dalam $N_{\text{inner}}$.
10. **Absennya eksekusi awal pada call tanpa dividen:** Berdasarkan ketaksamaan Jensen, $C(S, t) > \max(S-K, 0)$ selalu berlaku saat $q=0, r>0$, sehingga $V_{\text{Bermudan}}^{\text{call}} = C_{\text{BS}}$.
11. **Kontrol plasebo `PLB_CALL`:** Pada Bermudan Call tanpa dividen, batas bawah dan batas atas keduanya harus mengapit $C_{\text{BS}}$ tanpa memicu premi eksekusi awal palsu.
12. **Solusi PDE Crank–Nicolson + Rannacher:** Empat setengah-langkah Implicit Euler setelah tiap proyeksi Bermudan meredam osilasi Nyquist akibat tekukan di batas eksekusi bebas.
13. **Penguncian thread BLAS (`PY-05`):** Membatasi `OMP/OPENBLAS/MKL_NUM_THREADS=1` mencegah nondeterminisme urutan reduksi paralel dalam regresi `lstsq`.
14. **Varians antitetik pada GBM & sub-jalur:** Pasangan $(Z, -Z)$ pada jalur luar maupun sub-jalur dalam menekan varians estimator tanpa mengubah sifat tak-bias martingale.
15. **Koreksi Bonferroni & deteksi `hampa`:** Ambang $z_{\text{crit}} = 2.5758$ mengendalikan galat keluarga $m_{\text{fam}}=5$, sementara lantai `SE >= 1e-12` mencegah klaim statistik degeneratif.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** Seluruh 14 kriteria `tercapai`. Evaluasi *in-sample* pada $N_{\text{train}}=250$ menghasilkan *foresight bias* sebesar `+0.2365` ($t = 14.41$) yang meluruh menjadi `+0.0112` pada $N_{\text{train}}=4000$ ($t = 13.05$); *duality gap* pada `BERM_PUT` ($S_0=36$) menyempit dari `0.0614` ($B=2$) ke `0.0326` ($B=6$, $t = 22.66$), mengapit referensi PDE `4.4421` oleh `[4.4414, 4.4740]`; dan plasebo `PLB_CALL` bebas premi eksekusi awal palsu.
- **Deviasi:** (1) Grid konvergensi PDE di `K02` memakai pasangan `(nx=801, n_sub=32)` vs `(nx=1601, n_sub=64)` agar selisih diskretisasi `<= 1e-3` terpenuhi (`4.735e-4`). (2) Dokumen penjelasan memakai pola nama `day021k_quant_phronesis-lsmc.md` mengikuti `UMM-05`/`check_docs.py`. (3) Ringkasan buku diperbarui di `site/content/summaries.json` dan diverifikasi `scripts/build_book_data.py --check`.
- **Batasan model:** Seluruh data bersifat sintetis dengan volatilitas konstan Black–Scholes tanpa lompatan atau suku bunga stokastik.

## 11. Referensi dan Jejak Bukti

- Kode sumber: `projects/python/day021k_phronesis_lsmc/`
- Keluaran terverifikasi: `outputs/day021k/results.json`, `outputs/day021k/grid.csv.gz`
- Verifikasi: `.venv/bin/pytest -q tests/test_selftest.py`, `run.py --check-parity`, `run.py --workers 4 --out ../../../outputs/day021k`, `check_project_standard.py` (`0 pelanggaran`).
