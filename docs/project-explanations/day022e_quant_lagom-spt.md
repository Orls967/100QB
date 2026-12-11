# Lagom: Teori Portofolio Stokastik Fernholz, Bobot Diversitas, dan Tanda Pertumbuhan Relatif terhadap Pasar (Python, Konsep Q23)

- **ID Sesi:** `day022e` | **Proyek:** `projects/python/day022e_lagom_spt`
- **Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **SHA-256 `SPEC.md` (`spec_sha256`):** `8d9a6347f1e18cbd1266b3cc2a7f1f32efe31448b235379c4e62af819e3de63f`
- **Hash Determinisme:** `grid_checksum_fnv1a = 47c7589fc3f1dd60` (identik pada 2× full run), paritas worker `1/2/4/8` = `4fcc7bacdd3be5fd`

## 1. Ringkasan Eksekutif & Jawaban atas Pertanyaan Tunggal

**FAKTA:** Proyek `day022e_lagom_spt` memodelkan portofolio berbobot sama (`EW`) dan berbobot diversitas (`DW(p)` untuk `p in {0,25; 0,50; 0,75}`) terhadap portofolio pasar (`M`) pada `480` sel grid (`R = 500` lintasan/sel, `data_source = "synthetic"`, `seed = 2026121123`).

**HASIL (Jawaban Pertanyaan Tunggal):**
1. **Stabilitas pasar menentukan tanda:** pada pasar stabil (`kappa = 0,15`, `N = 50`, `rho = 0`, homogen, `T = 10`), `Delta_EW = +0,7498` (`t = 682,08`) dengan urutan `EW (+0,7498) > DW25 (+0,5952) > DW50 (+0,4181) > DW75 (+0,2181) > 0`; pada pasar momentum tidak stabil (`kappa = -0,03`), tanda berbalik menjadi negatif (`Delta_EW = -0,5744`, `t = -32,85`) karena kejatuhan diversitas (`-0,8807`) mengalahkan pertumbuhan berlebih terintegrasi (`+0,3063`).
2. **Netralitas GBM simetris (`kappa = 0`):** `Delta_EW = +0,0266` (`t = 2,8030 < 2,8070`), tidak dapat dibedakan dari nol karena `gamma*T = +0,3063` hampir persis diimbangi penurunan diversitas `-0,2795`.
3. **Korelasi, jumlah saham, & horizon:** korelasi `rho = 0,6` meredam keunggulan `EW` dibanding `rho = 0` (`t = 102,56`), kenaikan saham `N = 100` vs `10` memperbesar (`0,8676` vs `0,4637`, `t = 174,19`), horizon `T = 20` vs `2` memperbesar (`1,0719` vs `0,2932`, `t = 350,17`), dan heterogenitas volatilitas tidak membalik tanda (`t = -0,65`).
4. **Status:** seluruh **`14/14` kriteria `tercapai`** (`0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`).

## 2. Pencarian Keunikan & Pembeda Konsep Q23

**FAKTA:** Pencarian `diversity|stochastic portfolio|Fernholz|portofolio stokastik|excess growth|equal.weight` pada `docs/` dan `projects/` membedakan `day022e` (Q23) secara tegas dari `day005j_factor_portfolio_lab` (faktor statis), `day021l_harmonia_riskparity` (alokasi paritas risiko GMV/ERC), dan `day022d_utsuroi_marchenko` (denoising spektral kovarian BBP).

## 3. Model Dinamika Pasar & Identitas Master Fernholz

**ASUMSI:** `N` saham berkapitalisasi awal Zipf `mu_i(0) proportional 1/i` bergerak menurut SDE mingguan (`dt = 1/52`) berparameter penarik balik `kappa` dan korelasi kejut `rho`. Identitas master waktu kontinu memisahkan pertumbuhan relatif `log(V^pi / V^M)` menjadi perubahan diversitas `log(D_p(mu(T)) / D_p(mu(0)))` ditambah pertumbuhan berlebih terintegrasi `(1 - p) int gamma*_pi dt`.

## 4. Kalibrasi Pilot & Grid `480` Sel

**FAKTA:** Pilot (`seed = 2026121193`, `R = 40`) selesai dalam `9,483` detik (`est_full ~ 118,5` detik `<= 10` menit) dan mengkalibrasi `tol_A1 = 5e-3`, `b_A6 = 2,5`. Grid penuh `480` sel (`96` sel netral `kappa = 0`) dipilih lewat kunci tuple eksak (`find_cell_by_key`) tanpa toleransi float.

## 5. Hasil Jangkar `A1`–`A8`

**HASIL (`8/8` `tercapai`):**
- `A1_MasterIdentity`: galat `dt` halus `8,32e-4 <= 5e-3` dengan orde konvergensi empiris `0,5256 >= 0,5` (`err_coarse = 4,28e-3`, `err_ultra = 4,27e-4`).
- `A2_EWIdentity`: galat `gamma*_EW` tertutup vs numerik `3,47e-18 <= 1e-12`.
- `A3_WeightsLimits`: `3,55e-14 <= 1e-13`.
- `A4_MarketPlacebo`: `Delta_M == 0,0` tepat di `480` sel.
- `A5_PermutationInvariance`: `1,29e-14 <= 1e-12`.
- `A6_StationaryVariance`: estimasi `0,10345` vs teori `0,10208` (`abs_error = 1,37e-3 <= 0,01686`).
- `A7_GeneratorCorr`: `0,59156` vs `0,60000` (`abs_error = 8,44e-3 <= 0,01821`).
- `A8_WealthConservation`: `4,44e-16 <= 1e-12`.

## 6. Hasil Hipotesis `H1`–`H10` & Dekomposisi Pertumbuhan Relatif

**HASIL (`10/10` `tercapai`):**
- `H1` (`t = 682,08`), `H2` (`t = -32,85`), `H3` (`t = 2,8030 < 2,8070`), `H4` (batas bawah Wilson `0,984 > 0,5`, `t_dw75 = 721,47`), `H5` (`min_t = 30,21`), `H6` (`t = 102,56`), `H7` (`t = 174,19`), `H8` (`A4=True, A5=True`), `H9` (`t = 350,17`), `H10` (`t = -0,65`).

## 7. Ringkasan Status `K01`–`K14`

| Kriteria | Status | Nilai Terukur | Ambang |
|---|---|---|---|
| `K01_GridStructure` | `tercapai` | `cells=480 bounds=ok` | `cells=480 bounds=ok` |
| `K02_MasterIdentity` | `tercapai` | `err_fine=8.32e-04 order=0.53` | `err<=5.0e-03` |
| `K03_EWAndWeights` | `tercapai` | `a2=True a3=True` | `A2,A3 pass` |
| `K04_PlaceboStationary` | `tercapai` | `a4=True a5=True a6=True` | `A4,A5,A6 pass` |
| `K05_GeneratorWealth` | `tercapai` | `a7=True a8=True` | `A7,A8 pass` |
| `K06_SignStability` | `tercapai` | `h1=True h2=True` | `H1,H2 pass` |
| `K07_GBMNeutrality` | `tercapai` | `t=2.803` | `|t|<2.8070` |
| `K08_DiversityOrdering` | `tercapai` | `w_lo=(0.984,0.984,0.984) t_dw75=721.47` | `Wilson>0.5 & t_dw75>=z_crit` |
| `K09_KappaAndCorr` | `tercapai` | `h5=True h6=True` | `H5,H6 pass` |
| `K10_NHorizonHeterog` | `tercapai` | `h7=True h9=True h10=True` | `H7,H9,H10 pass` |
| `K11_PlaceboCRN` | `tercapai` | `h8=True crn=True` | `H8,CRN pass` |
| `K12_UniqueSection` | `tercapai` | `fail_a=False fail_b=False fail_c=False fail_d=False` | `all fail_cond=false` |
| `K13_VacuousDetector` | `tercapai` | `probes=3/3 flags=0` | `probes=3/3 flags=0` |
| `K14_DeterminismIntegrity` | `tercapai` | `run_eq=True p1v4=True sha=64 files=15` | `all true & files<=60` |

## 8. Kontrol Plasebo & Penjaga Ledakan Numerik

**FAKTA:** `Delta_M == 0` bit-demi-bit di `480` sel (`A4`), invarian permutasi label saham teruji (`1,29e-14`), CRN dua jalur identik bit-demi-bit (`crn_bit_ok = true`), dan penjaga fisik (`check_physical_bounds`) memastikan tidak ada `NaN/Inf` maupun kekayaan `<= 0`.

## 9. Landasan Teori & Pemetaan Fungsi (`22` Butir Unik)

1. **Derivasi Seed Deterministik SplitMix64 (`derive_seed`, `lagom/rng.py`)**: Mengubah `(base_seed, cell_id, tag)` menjadi seed 64-bit independen bagi setiap sel grid portofolio stokastik.
2. **Aliran Acak Terisolasi PCG64 (`make_rng`, `lagom/rng.py`)**: Membentuk generator `numpy.random.PCG64` lokal per sel agar eksekusi paralel `spawn` bebas interferensi.
3. **Hashing FNV-1a 64-Bit Kanonik (`fnv1a64_bytes`, `lagom/rng.py`)**: Menghasilkan sidik jari deterministik atas keluaran terformat grid portofolio lintas jumlah worker.
4. **Distribusi Kapitalisasi Awal Zipf (`initial_zipf_weights`, `lagom/weights.py`)**: Menetapkan bobot pasar awal `mu_i(0)` sebanding `1/i` untuk merepresentasikan ketimpangan ukuran emiten.
5. **Profil Volatilitas Homogen dan Heterogen (`volatility_vector`, `lagom/weights.py`)**: Mengkalibrasi sebaran volatilitas saham `sigma_i` agar akar rata-rata kuadrat tetap `0,25`.
6. **Normalisasi Log-Sum-Exp Bobot Pasar (`normalize_log_weights`, `lagom/weights.py`)**: Menghitung bobot kapitalisasi `mu` dari log-kapitalisasi tanpa risiko overflow eksponensial.
7. **Fungsi Diversitas Orde `p` (`diversity_p`, `lagom/weights.py`)**: Mengevaluasi ukuran konsentrasi pasar Fernholz `D_p(mu) = (sum_i mu_i^p)^(1/p)`.
8. **Konstruksi Bobot Pasar, EW, dan DW (`portfolio_weights`, `lagom/weights.py`)**: Memetakan `mu` ke portofolio `M`, bobot sama `1/N`, serta bobot diversitas `mu^p / sum mu^p`.
9. **Kovarian Laju Log-Kapitalisasi (`build_cov_matrix`, `lagom/weights.py`)**: Membangun matriks kovarian faktor tunggal `a_ij = sigma_i sigma_j (rho + (1-rho)delta_ij)`.
10. **Laju Pertumbuhan Berlebih Sesaat (`excess_growth_rate`, `lagom/weights.py`)**: Menghitung suku `gamma*_pi = 0,5 (sum pi_i a_ii - pi^T a pi)` yang mengukur keuntungan rebalancing.
11. **Formula Tertutup Pertumbuhan Berlebih EW (`closed_form_ew_gamma_star`, `lagom/weights.py`)**: Menyediakan pembanding analitik eksak bagi `gamma*_EW` untuk kondisi homogen maupun heterogen.
12. **Simulasi Rebalancing Mingguan Terventorisasi (`simulate_cell_paths`, `lagom/market.py`)**: Menjalankan `52T` langkah mingguan per sel pada lintasan bersama untuk kelima portofolio secara serempak.
13. **Verifikasi Orde Konvergensi Identitas Master (`verify_master_identity_convergence`, `lagom/identity.py`)**: Mengukur penyusutan residu identitas Fernholz dari `dt` kasar ke `dt` halus (`orde = 0,53`).
14. **Varians Lintas-Saham Stasioner Penarik Balik (`stationary_cross_sec_var`, `lagom/stationary.py`)**: Menghitung nilai stasioner teoretis `sigma^2/(2*kappa)*(N-1)/N` untuk verifikasi dinamika `kappa > 0`.
15. **Selang Skor Wilson Proporsi Dominansi (`wilson_lower_bound`, `lagom/stationary.py`)**: Mengevaluasi batas bawah proporsi lintasan `EW > DW25 > DW50 > DW75` tanpa memicu statistik hampa.
16. **Ringkasan Metrik Portofolio dan Turnover (`summarize_portfolio_metrics`, `lagom/metrics.py`)**: Mengagregasi pertumbuhan relatif, HHI akhir, perputaran mingguan, dan residu identitas per sel.
17. **Pencarian Sel Eksplisit Berbasis Kunci Tuple (`find_cell_by_key`, `lagom/grid.py`)**: Menjamin setiap sel hipotesis ditemukan secara eksak tanpa pencocokan toleransi float.
18. **Eksekusi Paralel Spawn dan Penggabungan Terurut (`run_grid`, `lagom/grid.py`)**: Menjalankan `480` sel lintas `1/2/4/8` worker dengan hasil `grid_checksum_fnv1a` bit-identik.
19. **Penjaga Batas Fisik Kekayaan (`check_physical_bounds`, `lagom/eval.py`)**: Mendeteksi nilai non-finit atau kekayaan `V <= 0` sebelum evaluasi statistik dijalankan.
20. **Detektor Statistik Hampa Tiga Probe (`run_vacuous_detector_probes`, `lagom/eval.py`)**: Menguji pemicu `se < 1e-12`, `|t| > 1e3`, dan `|d| > 50` pada kasus sintetis terisolasi.
21. **Evaluasi Terpadu 14 Kriteria (`evaluate_all`, `lagom/eval.py`)**: Memetakan nilai terukur `A1`–`A8` dan `H1`–`H10` ke status kriteria melalui satu fungsi tunggal.
22. **Arsip Gzip Deterministik dan Penghitung Baris (`write_grid_csv_gz`, `lagom/ioout.py`)**: Menulis `grid.csv.gz` dengan `mtime=0` serta melaporkan baris logika produksi di luar `tests/`.

## 10. Batas Model, Runtime, & Deviasi

**BATAS MODEL:** Dinamika log-kapitalisasi memakai matriks korelasi satu-faktor konstan tanpa biaya transaksi maupun delisting/IPO, sehingga besar pertumbuhan relatif di dunia nyata akan tergerus biaya rebalancing dan pergeseran struktur kovarian.

**FAKTA (Performa & Verifikasi):**
- Python `3.11.18`, `numpy 2.4.6`, `scipy 1.17.1`, `arm64`, `8` worker, puncak RSS `105.201.664` byte (`~100,3 MiB`).
- Run 1: `sim = 68,867` dtk, `total = 73,113` dtk; Run 2: `sim = 62,290` dtk, `total = 66,575` dtk (`grid_checksum_fnv1a = 47c7589fc3f1dd60` bit-identik).
- `pytest -q tests/test_selftest.py`, `--check-parity` (`1/2/4/8` = `4fcc7bacdd3be5fd`), dan uji salinan `/tmp/lagom_test` seluruhnya lulus.

**Deviasi:** Tidak ada deviasi dari standar; `n_steps_override = 52` dipakai pada titik kasar `A1` (`80x` terhadap `4160`) agar orde konvergensi empiris `0,5256 >= 0,5` terukur bersih dari noise Monte Carlo.

## 11. Berkas Terlacak & Ringkasan Volume

- **Berkas terlacak dalam proyek:** `16` berkas terlacak di git (`files=15` saat run sebelum `README.md` ditambahkan, `<= 60`), `1` fungsi tes (`tests/test_selftest.py`).
- **Errata audit (`F-07`):** Verifikasi silang `results.json` terhadap dokumen penjelasan, README proyek, CHANGELOG, dan `summaries.json` memastikan seluruh `14/14` kriteria, `spec_sha256`, `grid_checksum_fnv1a`, runtime (`62,290 s` sim / `66,575 s` total), dan `logic_lines_total = 983` konsisten; hanya jumlah berkas pada tabel `K14` dan Bagian 11 diselaraskan dari `14` menjadi `15` (nilai `results.json`) / `16` (terlacak git).
- **Baris logika produksi (`run.py` + `lagom/`, tanpa `tests/`):** `logic_lines_total = 983`, `logic_lines_catalog = 0`, `logic_lines_non_catalog = 983`, `theory_items_total = theory_items_unique = 22`.
