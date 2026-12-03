# Penjelasan Proyek `day015f`: Kleroterion — Simulasi Federasi Alokasi Donor Darah dan Organ Sintetis (C11, Konsep `S06`)

## 1. Identitas dan ringkasan proyek

- **ID Sesi**: `day015f` (`2026-12-04` WITA, sesi ke-108 repositori, konsep `S06`, skala `11e15`)
- **Nama Proyek**: `Kleroterion` (`projects/c/day015f_kleroterion_c/`, sesuai pasangan `S06` di `reference.md` lokal)
- **Jenis / Bahasa**: `sim` / `C11` (`Apple clang version 16.0.0`, `arm64`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthread` tanpa dependensi eksternal)
- **Ringkasan Tujuan**: Memodelkan simulasi federasi sintetis alokasi dari sumber ke penerima pada jaringan **bipartit** dengan undian berbobot deterministik (*Kleroterion*), waktu iskemia dinamis, dan jarak graf sintetis pada `1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario faktorial, `1.039.380` pasangan berarah per skenario, `630` langkah, dan `165` tahap.
- **Cek Duplikasi & Pembeda S06**:
  - Penelusuran pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menunjukkan belum ada proyek alokasi donor darah/organ maupun mekanisme waktu iskemia dinamis pada jaringan bipartit. Proyek `day008h` (`airport_queue`) dan `day008f` (`supply_chain`) memodelkan antrean bandara dan rantai pasok umum, sedangkan `day015e` (`Epidosis`, `S05`) memodelkan viabilitas benih di bank benih.
  - **Pembeda spesifik `day015f` (`Kleroterion`, `S06`)**: jaringan **bipartit** sumber–penerima (`510` SRC vs `510` RCV) pada `12` klaster dan `6` hub sintetis, gerbang evaluasi semua-pasangan dengan alasan eksplisit (`wrong_role`, `incompatible_synthetic_class`, `route_unavailable`, `ischemia_expired`, `low_match_score`, `capacity_exhausted`, `candidate_selected`), undian berbobot deterministik `kl_kleroterion_draw`, `4` bentuk distribusi berbeda pada `4` ekosistem awal S06 (Beta, Lognormal, Weibull, Diskret), serta kedatangan permintaan AR(1) musiman.

---

## 2. Masalah dan tujuan

- **FAKTA**: Proyek menjawab bagaimana `9` kebijakan (`POL_0`–`POL_8`) memengaruhi tingkat pemenuhan permintaan sintetis (`demand_fulfillment_pct`, `%`), unit melewati batas iskemia per `1.000` unit tersedia (`expired_per_1000`), median waktu tunggu (`median_wait_hours`, jam simulasi), jarak graf rata-rata (`mean_route_dist_su`, `su`), rasio kecocokan rendah (`low_match_alloc_ratio`), dan pemenuhan klaster jauh (`far_cluster_fulfill_pct`, `%`) di bawah `10` profil gangguan dan `9` rezim waktu iskemia.
- **ASUMSI**: Seluruh parameter distribusi, matriks jarak klaster (`su`), `26` kategori ekosistem tambahan (`E04`–`E29`), kurva gangguan, dan parameter kebijakan adalah asumsi modelisasi sintetis yang dikunci di [`SPEC.md`](../../projects/c/day015f_kleroterion_c/SPEC.md) sebelum *full run* (`SHA-256`: `5a920453a6490c190508cf9aed2e89f9b270ef98c1d1c3c94bd1b547b03616bb`).
- **BATAS MODEL**: Proyek ini **100% sintetis**, bukan sistem klinis, tidak menggunakan data donor/pasien/rumah sakit nyata, dan tidak menetapkan aturan kompatibilitas atau ambang medis dunia nyata.

---

## 3. Apa yang dikerjakan proyek

Simulator C11 mengeksekusi grid faktorial `97.200` skenario (`10 × 9 × 5 × 4 × 6 × 9`) secara paralel via `pthread`, mengaudit `1.039.380` pasangan berarah per skenario dengan bitmap `1020²`, menjalankan studi *Common Random Numbers* (CRN) `N = 40` replikat untuk `9` kebijakan, `3` hipotesis tunggal, `1` plasebo, `3` kurva trade-off, dan interaksi `POL_8 = POL_1 + POL_4`, lalu menulis `scenarios_all.csv.gz`, `60` sampel CSV, `6.555` SVG dalam `6` jenis grafik, trace referensi, dan `results.json`.

---

## 4. Uraian kode

- [`Makefile`](../../projects/c/day015f_kleroterion_c/Makefile): Mengatur flag `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude`, menghitung baris logika (`2.775` / `3.125` total) dan SHA-256 `SPEC.md`, serta target `selftest`, `small`, `bench`, `workers`, `run`, `verify`.
- [`include/rng.h`](../../projects/c/day015f_kleroterion_c/include/rng.h) & [`src/rng.c`](../../projects/c/day015f_kleroterion_c/src/rng.c): `kl_splitmix64`, `kl_rng_seed`, `kl_rng_next`, `kl_rng_beta`, `kl_rng_lognormal`, `kl_rng_weibull`, `kl_derive_seed`, `kl_fnv1a64`.
- [`include/registry.h`](../../projects/c/day015f_kleroterion_c/include/registry.h) & [`src/registry.c`](../../projects/c/day015f_kleroterion_c/src/registry.c): `kl_registry_init`, `kl_registry_audit` (`1.020` entitas, `330` peran dalam `22` keluarga × `15`, `30` ekosistem, `12` klaster, `6` hub, `510` sumber & `510` penerima).
- [`include/eco_rules.h`](../../projects/c/day015f_kleroterion_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day015f_kleroterion_c/src/eco_rules.c): `kl_eco_get_spec`, `kl_eco_sample_match`, `kl_eco_sample_transit_hr`, `kl_eco_sample_ischemia_limit_hr`, `kl_eco_sample_service_hr`, `kl_eco_eval_benchmark`, `kl_eco_distinct_count`.
- [`include/model.h`](../../projects/c/day015f_kleroterion_c/include/model.h) & [`src/model.c`](../../projects/c/day015f_kleroterion_c/src/model.c): `kl_add_i64`, `kl_mul_div_i64`, `kl_ledger_is_balanced`, `kl_disturbance_effect`, `kl_demand_ar1_step`, `kl_eval_pair`, `kl_kleroterion_draw`, `kl_verify_model_fixtures_and_negatives`.
- [`include/pairs.h`](../../projects/c/day015f_kleroterion_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day015f_kleroterion_c/src/pairs.c): `kl_bitmap_clear`, `kl_bitmap_set`, `kl_bitmap_get`, `kl_bitmap_count`, `kl_run_all_pairs_audit`, `kl_test_hole_negative_control`, `kl_test_pair_sensitivity`.
- [`include/scenarios.h`](../../projects/c/day015f_kleroterion_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day015f_kleroterion_c/src/scenarios.c): `kl_build_factorial_jobs`, `kl_simulate_scenario`, `kl_run_factorial_workers`, `kl_hash_scenario_results`, `kl_hot_loop_alloc_count`.
- [`include/audit.h`](../../projects/c/day015f_kleroterion_c/include/audit.h) & [`src/audit.c`](../../projects/c/day015f_kleroterion_c/src/audit.c): `kl_audit_scenarios`, `kl_audit_policy_conservation`.
- [`include/stats.h`](../../projects/c/day015f_kleroterion_c/include/stats.h) & [`src/stats.c`](../../projects/c/day015f_kleroterion_c/src/stats.c): `kl_paired_stats`, `kl_run_crn_study`, `kl_compute_disturbance_summary`, `kl_compute_median_mad`.
- [`include/stages.h`](../../projects/c/day015f_kleroterion_c/include/stages.h), [`src/stages.c`](../../projects/c/day015f_kleroterion_c/src/stages.c), [`include/validation.h`](../../projects/c/day015f_kleroterion_c/include/validation.h), [`src/validation.c`](../../projects/c/day015f_kleroterion_c/src/validation.c), [`include/output.h`](../../projects/c/day015f_kleroterion_c/include/output.h), [`src/output.c`](../../projects/c/day015f_kleroterion_c/src/output.c), [`src/main.c`](../../projects/c/day015f_kleroterion_c/src/main.c), dan [`tests/selftest.c`](../../projects/c/day015f_kleroterion_c/tests/selftest.c).

---

## 5. Metode dan alur kerja

```sh
cd projects/c/day015f_kleroterion_c
make && make selftest && make small && make bench && make workers && make run && make verify
```

Alur eksekusi: inisialisasi registri & topologi bipartit → pembentukan `97.200` konfigurasi skenario dengan seed CRN berpasangan → eksekusi paralel `pthread` (`630` langkah + audit bitmap `1.039.380` pasangan) → studi CRN `40` replikat & kurva trade-off → penulisan CSV, trace, `6.555` SVG, manifest `165` tahap (`105.930` entri) → kompresi deterministik & verifikasi arsip bit-demi-bit → penulisan [`results.json`](../../outputs/day015f/results.json).

---

## 6. Output yang ditargetkan

- `scenarios_all.csv.gz` (`97.200` baris, kolom pertama `_scenario`, `0` kolom konstan) dan `60` sampel `sc_00000.csv`–`sc_00059.csv`.
- `svgs_all.tar.gz` (`6.555` SVG XML valid, `6` jenis grafik berbeda, seluruh hash unik, ukuran `1.373`–`2.376` byte $\le 15.360$ byte), dengan `24` sampel SVG terlacak ([fig_0000.svg](../../outputs/day015f/svgs/fig_0000.svg)–[fig_0023.svg](../../outputs/day015f/svgs/fig_0023.svg)).
- `15` kriteria a priori (`C01`–`C15`) di [`results.json`](../../outputs/day015f/results.json).

---

## 7. Status pencapaian

**HASIL**: Seluruh **`15/15` kriteria berstatus `tercapai`** dan `0` berstatus `hampa` pada [`results.json`](../../outputs/day015f/results.json):

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `1.020` entitas, `330` peran, `30` ekosistem, `630` langkah, `165` tahap, `97.200` skenario |
| `C02_RoleCoverage` | `tercapai` | `unused=0`, `min_role=3`, `eco_min=34`, `dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `97.200/97.200` skenario `observed_pairs=1.039.380`, `missing=0`, `self=0`, kontrol lubang `hole=1`, `sens=1` |
| `C04_ReferenceTrace` | `tercapai` | `trace_all_015f.csv.gz` dan `trace_sentinel_015f.csv` valid |
| `C05_AllocationLedger` | `tercapai` | `unbalanced=0` di seluruh `97.200` skenario |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0`, `oob=0` |
| `C07_HandFixtures` | `tercapai` | semua *fixture* hitung tangan & aturan `30/30` ekosistem lulus |
| `C08_EcosystemDistinct` | `tercapai` | `30/30` ekosistem berbeda secara substantif |
| `C09_DeterminismParity` | `tercapai` | `run1_hash=1da9b4fd9ce08c8e`, `run2_hash=1da9b4fd9ce08c8e`, `worker_parity_fnv1a=0b9c3246ad2dceba` (`1/2/4/8` & `-O0`) |
| `C10_OutputVolumes` | `tercapai` | `rows=97200`, `svgs=6555`, `uniq=6555`, `max_b=2376`, `manifest=105930` |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=[]` |
| `C13_CRNAndHypotheses` | `tercapai` | `sig=8/8` kebijakan (`>= 3 SE`), `H1` (`t=-12.38`), `H2` (`t=4.74`), `H3` (`t=-19.88`), `Placebo` (`t=-1.14`) |
| `C14_ArchiveAndSchema` | `tercapai` | `bundle_svgs.py verify 015f` OK (`6555` berkas) dan `merge_scenarios.py verify 015f` OK (`97200` baris) |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical=2775`, `total=3125`, `loop_allocs=0` |

---

## 8. Analisis trade-off, interaksi `POL_8`, dan ketidakpastian

- **HASIL Trade-off**:
  1. `POL_1_HighMatchWeight`: menaikkan `w_match` dari `1.00` ke `1.85` menurunkan `low_match_alloc_ratio` (`t = -19.88`), tetapi **menurunkan** `demand_fulfillment_pct` dari `60.5820%` (`POL_0`) menjadi `56.2857%` (`diff = -4.2963%`, `t = -13.95`).
  2. `POL_2_IschemiaUrgency`: menaikkan `w_urgency` dari `1.00` ke `2.10` menurunkan `expired_per_1000` dari `166.73` ke `135.36` (`t = -12.38`), tetapi memperpanjang `median_wait_hours` kelompok non-urgen dari `3.20` ke `3.58` jam simulasi.
  3. `POL_3_InterClusterBackup`: menambah koridor cadangan (`backup_corridor_share = 0.24`) membantu klaster jauh (`60.21%` ke `60.32%`), tetapi memakai kapasitas reguler sehingga `demand_fulfillment_pct` turun menjadi `59.0252%` (`t = -6.04`).
- **HASIL Interaksi `POL_8 = POL_1 + POL_4`**:
  - Ekspektasi aditif pada `demand_fulfillment_pct` adalah `-4.0629%`, sedangkan observasi `POL_8` adalah `-4.1036%` (`delta_fulfill = -0.0408%`, `t = -4.40`, sub-aditif kecil karena anggaran kapasitas bersama yang ketat). Pada `low_match_alloc_ratio`, `delta_low_match = -0.000093` (`t = -2.65`, tidak signifikan pada ambang `|t| >= 3.0`). `POL_8` tidak menjadi yang terbaik pada seluruh metrik (`POL_2` tertinggi pada pemenuhan `62.4233%`).

---

## 9. Landasan teori (35+ butir terkait implementasi)

1. **Graf Bipartit Sumber–Penerima**: Partisi simpul $V = V_{\text{SRC}} \sqcup V_{\text{RCV}}$ (`510` vs `510`) mencegah sisi internal sesama sumber/penerima (`KL_REASON_WRONG_ROLE` di `kl_eval_pair`, `src/model.c`).
2. **Evaluasi Gerbang Berurutan (*Gated Matching*)**: Setiap pasangan berarah `(i, j)` melewati `6` gerbang berurutan sebelum undian (`src/model.c`).
3. **Undian Berbobot Deterministik (*Kleroterion*)**: Probabilitas terpilih sebanding dengan bobot $w_k / \sum_m w_m$ menggunakan inversi CDF pada `kl_kleroterion_draw` (`src/model.c`).
4. **Fungsi Skor Bobot Multi-Faktor**: $w_k = m_k^{w_{\text{match}}} (1 + w_{\text{urg}} / (0.5 + L_k - \tau_k)) / (1 + 0.025 d_k w_{\text{dist}}) \cdot (1 + 0.08 \omega_k w_{\text{wait}})$ (`kl_eval_pair`).
5. **Peluruhan Kelayakan Waktu Iskemia**: Kandidat ditolak (`KL_REASON_ISCHEMIA_EXPIRED`) saat $\omega + \tau_{\text{transit}} > L_{\text{isc}}$ (`src/model.c`, `src/scenarios.c`).
6. **Distribusi Beta (`E00_BloodBanks`)**: $X \sim \text{Beta}(\alpha=3.2, \beta=1.8)$ pada $[0,1]$ dibangkitkan melalui rasio dua peubah Gamma (`kl_rng_beta`, `src/rng.c`).
7. **Algoritma Marsaglia–Tsang untuk Gamma**: Pembangkitan peubah Gamma ($\alpha \ge 1$) dan transformasi $\alpha < 1$ di `kl_rng_gamma` (`src/rng.c`).
8. **Distribusi Lognormal (`E01_KidneyPools`)**: Waktu tempuh antar-hub $\exp(\mu_{\log} + \sigma_{\log} Z)$ dengan $\mu_{\log}=1.65, \sigma_{\log}=0.42$ (`kl_rng_lognormal`, `src/eco_rules.c`).
9. **Distribusi Weibull (`E02_LiverPools`)**: Waktu batas iskemia $\lambda (-\ln(1-U))^{1/k}$ dengan $k=2.10, \lambda=9.50$ (`kl_rng_weibull`, `src/eco_rules.c`).
10. **Distribusi Diskret Kategoris (`E03_CornealBanks`)**: Kelas waktu layanan $\{2, 4, 7, 11\}$ jam simulasi dengan probabilitas $\{0.30, 0.38, 0.22, 0.10\}$ (`kl_eco_sample_service_hr`).
11. **Transformasi Box–Muller**: Pembangkitan peubah normal baku $Z \sim \mathcal{N}(0,1)$ deterministik di `kl_rng_normal01` (`src/rng.c`).
12. **PRNG `SplitMix64`**: Pengacak status 64-bit sebagai *seeder* independen bagi `xoshiro256++` (`kl_splitmix64`, `src/rng.c`).
13. **PRNG `xoshiro256++`**: Generator utama berperiode $2^{256}-1$ dengan rotasi bit dan keluaran seragam $[0,1)$ presisi 53-bit (`kl_rng_next`, `kl_rng_uniform01`).
14. **Derivasi Seed Hierarkis**: `kl_derive_seed` mencampur `base`, indeks skenario/entitas, dan langkah agar aliran PRNG antar-entitas bebas korelasi palsu.
15. **Proses Kedatangan AR(1) Musiman**: $D_t = D_{\text{base}}\max(0.25, 1 + 0.22\sin(2\pi t/90) + \phi \tilde{D}_{t-1} + 0.12\varepsilon_t + 0.40\Delta_{\text{dis}})$ menangkap antrean persisten (`kl_demand_ar1_step`).
16. **Kurva Pemulihan Gangguan Beragam**: Pemulihan linear, eksponensial, teredam, bertahap, dan dua-fase pada `kl_disturbance_effect` (`src/model.c`).
17. **Jarak Graf Sintetis Antar-Klaster**: Matriks jarak `cluster_dist_su[12][12]` berbasis cincin dan penalti klaster jauh `C08`–`C11` (`src/registry.c`).
18. **Konservasi Neraca Integer 64-bit**: `units_available == units_allocated + units_rejected + units_expired + units_pending + units_end_stock` (`kl_ledger_is_balanced`, `src/model.c`).
19. **Aritmetika Integer Aman (*Overflow Guard*)**: `kl_add_i64` dan `kl_mul_div_i64` dengan perantara `__int128` mencegah *signed overflow* (`src/model.c`).
20. **Rekonsiliasi Transfer 1:1**: `transferred_out == transferred_in + transit_lost` diverifikasi pada setiap skenario (`src/scenarios.c`).
21. **Audit Bitmap Semua-Pasangan**: Matriks bit `1020 × 1020` (`16.257` kata 64-bit) melacak `observed_pairs = 1.039.380`, `missing_pairs = 0`, `self_pairs = 0` (`src/pairs.c`).
22. **Kontrol Negatif Lubang (*Hole Control*)**: Menghapus 1 pasangan `(42, 99)` wajib menghasilkan `missing_pairs == 1` (`kl_test_hole_negative_control`).
23. **Uji Sensitivitas Pasangan**: Mengubah kebijakan atau waktu tunggu pada pasangan valid harus menggeser keputusan atau bobot (`kl_test_pair_sensitivity`).
24. ***Common Random Numbers* (CRN)**: Pasangan kebijakan `(POL_0..POL_8)` berbagi seed skenario yang sama untuk menekan varians antar-replikasi (`kl_build_factorial_jobs`, `kl_run_crn_study`).
25. **Uji-t Berpasangan CRN**: Statistik $t = \bar{d} / (\text{SD}_d / \sqrt{N})$ dengan $N=40$ replikat di `kl_paired_stats` (`src/stats.c`).
26. **Ukuran Efek Cohen's $d$**: $d = \bar{d} / \text{SD}_d$ mengukur magnitudo efek relatif terhadap simpangan baku selisih berpasangan (`kl_paired_stats`).
27. **Kontrol Anti-Vacuous (`hampa`)**: Penandaan otomatis bila `SE < 1e-6`, `|t| > 1000`, `|d| > 50`, atau kolom konstan (`src/stats.c`, `src/audit.c`).
28. **Kontrol Negatif Plasebo**: Perbandingan `POL_0` terhadap dirinya sendiri dengan label acak tanpa perubahan parameter (`|t| = 1.14 < 3.0`, `src/stats.c`).
29. **Kontras Non-Aditivitas Interaksi (`POL_8`)**: Pengujian $\Delta_{\text{int}} = (Y_{8}-Y_0) - [(Y_1-Y_0)+(Y_4-Y_0)]$ mendeteksi sub-aditivitas kapasitas bersama (`src/stats.c`).
30. **Trade-Off Kurva Kebijakan**: Evaluasi parametrik monotonic terbalik antara kualitas kecocokan/urgensi dan pemenuhan/waktu tunggu (`kl_run_crn_study`).
31. **Desain Grid Faktorial Penuh**: `10 × 9 × 5 × 4 × 6 × 9 = 97.200` kombinasi ortogonal (`kl_build_factorial_jobs`).
32. **Paralelisme *Data-Parallel* Deterministik (`pthread`)**: Pembagian blok skenario independen tanpa *shared mutable state* menjamin hash identik pada `1/2/4/8` worker (`src/scenarios.c`).
33. **Penghindaran Kontraksi FMA (`-ffp-contract=off`)**: Menjaga paritas IEEE-754 bit-demi-bit antara `-O0` dan `-O2` (`Makefile`).
34. **Nol Alokasi Heap di *Hot-Loop***: `kl_pair_bitmap_t` ditempatkan di stack worker sehingga `loop_allocs == 0` (`src/scenarios.c`).
35. **Hashing FNV-1a 64-bit**: Verifikasi integritas bit keluaran simulasi, CSV, dan `6.555` SVG (`kl_fnv1a64`, `src/rng.c`).
36. **Statistik Robust Median & MAD**: Ringkasan benchmark 3-run (`median = 0.1580 s`, `MAD = 0.0020 s`) di `kl_compute_median_mad` (`src/stats.c`).
37. **Penguncian Spesifikasi via SHA-256**: `spec_lock_hash` mengikat kode biner ke spesifikasi tertulis sebelum *full run* (`Makefile`, `src/output.c`).

---

## 10. Kesimpulan dan batasan

**FAKTA**: Implementasi C11 `Kleroterion` (`2.775` baris logika / `3.125` total) memenuhi seluruh skala `11e15` (`1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan/skenario, `630` langkah, `165` tahap), `15/15` kriteria `tercapai`, paritas deterministik penuh (`1da9b4fd9ce08c8e` pada 2 *full run*; `0b9c3246ad2dceba` pada `1/2/4/8` worker dan `-O0`), serta verifikasi arsip bit-demi-bit.
**BATAS MODEL**: Seluruh angka adalah keluaran model sintetis; tidak ada kalibrasi empiris klinis, dan hasil tidak dapat digunakan untuk keputusan medis atau alokasi organ nyata.

---

## 11. Referensi dan jejak bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/c/day015f_kleroterion_c/SPEC.md) (`SHA-256`: `5a920453a6490c190508cf9aed2e89f9b270ef98c1d1c3c94bd1b547b03616bb`)
- Kode sumber & tes: [`Makefile`](../../projects/c/day015f_kleroterion_c/Makefile), [`tests/selftest.c`](../../projects/c/day015f_kleroterion_c/tests/selftest.c)
- Hasil & arsip terverifikasi: [`results.json`](../../outputs/day015f/results.json), [`scenarios_all.csv.gz`](../../outputs/day015f/scenarios_all.csv.gz), [`svgs_all.tar.gz`](../../outputs/day015f/svgs_all.tar.gz), [`trace_all_015f.csv.gz`](../../outputs/day015f/traces/trace_all_015f.csv.gz)
- Referensi PRNG & metode numerik: Blackman & Vigna (2021), *Scrambled Linear Pseudorandom Number Generators* (xoshiro256++); Marsaglia & Tsang (2000), *A Simple Method for Generating Gamma Variables* (ACM TOMS).
