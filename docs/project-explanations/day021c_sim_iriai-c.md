# Penjelasan Proyek `day021c_sim_iriai-c`: Iriai — Simulasi Federasi Hutan Komunal dan Kayu Bakar Sintetis (C11, Skala `11e15`, 165 Tahap)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **Nomor Hari/Sesi**: `day021c` (sesi 141, tanggal WITA `2026-12-10`)
- **Konsep & Nama**: `S40` — **Iriai** (`projects/c/day021c_iriai_c`)
- **Bahasa & Standar**: C11 (`Apple clang 16.0.0 arm64`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`), `0` peringatan, hanya libc + POSIX `pthread`, skala `11e15`, `15/15` kriteria `tercapai`, `0` pelanggaran `check_project_standard.py`.
- **Hash Determinisme & Kunci SPEC**:
  - `spec_lock_hash`: `52bc2e3078a67ab8b770454cae0d8885c49098a8e94dc718bdeb865dc4bdf690`
  - `det_csv_fnv1a`: `415259a475ea55d0`
  - `run1_hash`: `415259a475ea55d0` (`run2_hash = 415259a475ea55d0`, identik)
  - `worker_parity_fnv1a` (`1/2/4/8` worker) & `small_csv_fnv1a`: `b5dd3adbc824e639`
- **Lingkup Sintetis (BATAS MODEL)**: Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran adalah asumsi model sintetis untuk mengevaluasi tiga kendala hutan komunal yang saling bergantung, bukan data kehutanan, biomassa energi, atau hak ulayat dunia nyata.

## 2. Pembeda Domain S40 & Pemeriksaan Duplikasi

- **FAKTA (Duplikasi)**: Pencarian pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `day015d_terroir_c` (`E05_BambooGroves` dalam kolam kredit karbon hutan) dan `day021b_allmend_cpp` (padang gembala bersama). Tidak ada sesi sebelumnya yang memodelkan federasi S40 (`VillageForests`, `FirewoodPlots`, `BambooGroves`, `WaterheadForests`) dengan tiga kendala saling bergantung: biomassa kayu bakar/bambu yang menyusut akibat tebang liar (`poached_lost_wood_unit`), antrean kuota bahan bakar tungku desa (`HouseholdHearths`, `BakeryOvens`, `BathhouseBoilers`), serta slot patroli dan regu tanam ulang yang menganggur di luar musim puncak.
- **Pembeda vs Pembanding (`compare_sim_code.py`)**: `85,4%` baris logika domain-spesifik terhadap `day020c_cloaca_c`, `92,7%` terhadap `day015d_terroir_c`, dan `86,6%` terhadap `day021b_allmend_cpp` (`>= 70%`).

## 3. Arsitektur Berkas & Graf Federasi Eksplisit

Proyek dimodularisasi ke dalam `include/*.h`, `src/*.c`, dan `tests/selftest.c`:
- `rng` ([rng.h](../../projects/c/day021c_iriai_c/include/rng.h), [rng.c](../../projects/c/day021c_iriai_c/src/rng.c)): `iriai_splitmix64_step`, `iriai_rng_seed`, `iriai_rng_u64`, `iriai_fnv_bytes`, `iriai_fmt_i64`, `iriai_fmt_fixed`.
- `registry` ([registry.h](../../projects/c/day021c_iriai_c/include/registry.h), [registry.c](../../projects/c/day021c_iriai_c/src/registry.c)): `iriai_build_registry` membangkitkan `330` peran (`22 × 15`), `30` ekosistem (`VillageForests`, `FirewoodPlots`, `BambooGroves`, `WaterheadForests`, dan 26 komponen tambahan), `1.020` entitas (`ENT_0000`–`ENT_1019`) dalam `10` klaster (`CLU_0`–`CLU_9`), serta `route_matrix` eksplisit.
- `forest` ([forest.c](../../projects/c/day021c_iriai_c/src/forest.c)): `iriai_regenerate_and_harvest_wood`, `iriai_cap_profile`, `iriai_disruption_active`.
- `quotas` ([quotas.c](../../projects/c/day021c_iriai_c/src/quotas.c)): `iriai_allocate_fuelwood_quotas`, `iriai_compute_quota_priority`.
- `patrol` & `replant` ([patrol.c](../../projects/c/day021c_iriai_c/src/patrol.c), [replant.c](../../projects/c/day021c_iriai_c/src/replant.c)): `iriai_patrol_and_replant_plots`, `iriai_replant_sapling_boost`.
- `pairs` ([pairs.c](../../projects/c/day021c_iriai_c/src/pairs.c)): `iriai_evaluate_all_pairs` dengan bitmap `1020^2` bit pra-alokasi (`loop_allocs = 0`).
- `model`, `scenarios`, `audit`, `stats`, `output`, `report_svg`, `stages`: orkestrasi `630` tick, grid `97.200` skenario, audit & `iriai_count_c_lines`, CRN & 15 kriteria, keluaran CSV/SHA-256/manifest, 6 jenis SVG, dan 165 tahap `S001`–`S165`.

## 4. Mekanisme Inti, Neraca Independen & Grid Skenario

- **ASUMSI**: Setiap skenario mensimulasikan `630` tick (`3` siklus `210` tick: `120` tick musim puncak bahan bakar + `90` tick luar musim puncak) atas grid faktorial `10` gangguan (`D0`–`D9`) × `9` permintaan bahan bakar (`FUEL_0`–`FUEL_8`) × `5` regenerasi (`REGEN_0`–`REGEN_4`) × `4` kapasitas (`CAP_0`–`CAP_3`) × `6` aturan (`RULE_0`–`RULE_5`) × `9` kebijakan (`POL_0`–`POL_8`) = `97.200` skenario.
- **FAKTA (Neraca Nol Residu)**: Ketiga neraca independen lulus dengan `ledger_failures = 0` di seluruh `97.200` skenario:
  1. `init_standing_wood_unit + regrown_wood_unit = harvested_wood_unit + poached_lost_wood_unit + final_standing_wood_unit`
  2. `init_unmet_fuel_unit + requested_fuel_unit = supplied_fuel_unit + deferred_fuel_unit + final_unmet_fuel_unit`
  3. `init_free_slot_unit + opened_slot_unit = used_slot_unit + idle_lost_slot_unit + final_free_slot_unit`

## 5. Audit All-Pairs, Determinisme & Portabilitas C11

- **FAKTA**: `iriai_evaluate_all_pairs` mengevaluasi `1.039.380` pasangan berarah per skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`). Kontrol lubang (`hole_neg_ctrl_ok = true`) dan sensitivitas atribut (`sensitivity_pair_ok = true`) lulus di [selftest.c](../../projects/c/day021c_iriai_c/tests/selftest.c).
- **FAKTA**: Kompilasi `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off` bersih (`0` peringatan), `grep -rnE "\b(rand|srand|random|drand48|fma)\s*\(" src include` kosong, hash mode `small` identik (`b5dd3adbc824e639`) antara `-O0` dan `-O2`, serta lulus uji salinan di `/tmp`.

## 6. Hasil CRN 9 Kebijakan, Hipotesis, Interaksi & Plasebo

- **HASIL (`outputs/day021c/results.json`)**:
  - `H1_POL2_PoachHearthWait`: `passed = true`, pada `D2_PoachingWave` `POL_2` menurunkan `poached_lost_wood_unit` sebesar `37,62%` dan menaikkan `hearth_wait_tick` sebesar `249,31%` (`SE = 46,2119`, `t = -190,57`, `vacuous = false`).
  - `H2_POL5_PrebookNoShow`: `passed = true`, `POL_5` menurunkan `permit_wait_tick` sebesar `73,03%` dan menaikkan `no_show_idle_slot_unit` sebesar `907,97%` (`SE = 0,0819`, `t = -83,42`, `vacuous = false`).
  - `H3_POL4_PatrolOffseasonIdle`: `passed = true`, `POL_4` menurunkan `patrol_wait_tick` sebesar `50,94%` dan menaikkan `offseason_idle_slot_unit` sebesar `46,38%` (`SE = 0,0112`, `t = -528,64`, `vacuous = false`).
  - **Interaksi `POL_1 × POL_2`**: `pol1_effect = -4.031,50`, `pol2_effect = -7.085,98`, `combo_effect = -6.372,38` (`interaction = +4.745,10`).
  - **Plasebo**: Jalur label-nol identik bit-demi-bit dengan kontrol (`mean_diff = 0`, `zero_path_eq = true`).
  - **Audit Anti-Hampa**: `constant_columns = 0`, `vacuous_flags = []` (kosong).

## 7. Ringkasan 15 Kriteria & Metrik Baris Logika

- **HASIL**: `15/15` kriteria berstatus `tercapai` (`C01`–`C15`), `0` `belum tercapai`, `0` `hampa`.

| Kriteria | Status | Nilai Terukur | Ambang SPEC |
|---|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `sc=97200` | `sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` | `unused=0 min>=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0` | `fail=0 self=0 hole=true sens=true` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true` | `trace_valid=true` |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=verified` | `fixtures=verified` |
| `C08_EcosystemDistinctness` | `tercapai` | `distinct=30/30` | `30/30 distinct` |
| `C09_DeterminismParity` | `tercapai` | `run_eq=true parity=true` | `run1==run2 and parity=true` |
| `C10_OutputScaleTargets` | `tercapai` | `rows=97200 svg=6555 man=115860` | `rows=97200 svg>=6555 man>=105470` |
| `C11_NoConstantMetrics` | `tercapai` | `constant_columns=0` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `vacuous_flags=0` | `vacuous_flags=0` |
| `C13_CRNHypothesesAndPlacebo` | `tercapai` | `hyps_ok=true` | `H1,H2,H3 pass & non-vacuous` |
| `C14_ArchiveAndSpecLock` | `tercapai` | `verified=true hash_len=64` | `verified=true hash_len=64` |
| `C15_PortabilityAndLogicLines` | `tercapai` | `allocs=0 non_cat=2778` | `allocs=0 non_cat>=2775` |

- **Hitungan Baris C11**: `logic_lines_total = 2.805`, `logic_lines_catalog = 27`, `logic_lines_non_catalog = 2.778` (`>= 2.775`), `total_lines = 3.161`.
- **Arsip & SVG**: `scenarios_all.csv.gz` (`4,9 MB`), `svgs_all.tar.gz` (`470 KB`, `6.555` SVG, `6` jenis grafik: `bar`, `line`, `scatter`, `heatmap`, `radar`, `fan`, ukuran `443`–`1.396` byte, median `656` byte, `6.555` hash unik), `traces/trace_sentinel_021c.csv.gz` (`68 KB`, `11.880` rekaman), `manifest_entries = 115.860` (`>= 105.470`). Contoh SVG terlacak: [fig_0000_t0.svg](../../outputs/day021c/svgs/fig_0000_t0.svg) s.d. [fig_0005_t5.svg](../../outputs/day021c/svgs/fig_0005_t5.svg).

## 8. Benchmark 30 Ekosistem & Kinerja Runtime

- **FAKTA**: Seluruh `30` ekosistem memiliki tolok ukur kontrol berbeda (`distinct = 30/30`), dipimpin oleh `VillageForests`, `FirewoodPlots`, `BambooGroves`, dan `WaterheadForests`.
- **FAKTA**: Full run 1 selesai dalam `54,74` dtk sim (`56,26` dtk total); full run 2 selesai dalam `55,30` dtk sim (`56,69` dtk total) pada 8 worker (`Apple clang 16.0.0 arm64`), jauh di bawah batas `15` menit.

## 9. Landasan Teori & Mekanisme Kode (36 Butir Unik)

1. **PRNG SplitMix64 Seeder**: `iriai_splitmix64_step` menginisialisasi status 256-bit bebas korelasi awal antar-skenario.
2. **PRNG xoshiro256++ Per Jalur**: `iriai_rng_u64` menjamin aliran acak independen per thread POSIX tanpa kunci bersama.
3. **Pencegahan Kontraksi FMA**: flag `-ffp-contract=off` menjamin paritas bit antara `-O0` dan `-O2` pada `arm64`.
4. **Hash FNV-1a 64-Bit**: `iriai_fnv_bytes` memakai basis `14695981039346656037` dan prima `1099511628211` atas byte CSV.
5. **Pemformatan Angka Deterministik**: `iriai_fmt_i64` dan `iriai_fmt_fixed` menulis CSV tanpa ketergantungan lokal.
6. **Transformasi Box–Muller Normal**: `iriai_rng_normal` membangkitkan guncangan cuaca sintetis `weather_shock`.
7. **Proses Kedatangan Poisson**: `iriai_rng_poisson` memodelkan pesanan kayu bakar rumah tangga tiap tick.
8. **Durasi Pemrosesan Gamma**: `iriai_rng_gamma` (Marsaglia–Tsang) menskalakan kapasitas penyaluran depot kayu.
9. **Kelangsungan Hidup Bibit Beta**: `iriai_rng_beta` membagi variabilitas stok tegakan awal dan daya hidup bibit.
10. **Kerusakan Pos Jaga Weibull**: `iriai_rng_weibull` menentukan tick gangguan acak pada skenario nominal.
11. **Pembangkitan Katalog Ringkas**: `iriai_build_registry` membentuk `330` peran dari `22` keluarga × `15` peran secara algoritmik.
12. **Cakupan Peran Merata (`>= 3×`)**: `iriai_verify_registry` menjamin seluruh `330` peran terpakai minimal 3 entitas.
13. **Graf Hutan Komunal Eksplisit**: `iriai_build_registry` mengisi `route_matrix` berdasar sektor hutan, depot, tungku, patroli, tanam ulang, dan tata kelola.
14. **Penugasan Klaster Deterministik**: `iriai_build_registry` memetakan entitas ke `CLU_0`–`CLU_9` secara deterministik tanpa hash pasangan.
15. **Keseimbangan Klaster & Rute**: `iriai_check_cluster_balance` dan `iriai_check_sector_routes` memverifikasi topologi sebelum simulasi.
16. **Tata Letak Struct-of-Arrays (SoA)**: `ent_wood_cap`, `ent_poach_risk`, dan `route_matrix` mempercepat akses hot-loop.
17. **Koordinat Grid Faktorial CRN**: `iriai_decode_scenario` menurunkan `base_seed` dari sel non-kebijakan agar 9 kebijakan berbagi CRN.
18. **Profil Kapasitas Terpadu**: `iriai_cap_profile` menyatukan stok kayu awal, batas tegakan, kapasitas depot, dan slot patroli.
19. **Jadwal Gangguan Terverifikasi**: `iriai_disruption_active` dan `iriai_verify_disruption_schedule` mengatur `D0`–`D9`.
20. **Regenerasi & Tebang Liar**: `iriai_regenerate_and_harvest_wood` menghitung `regrown_wood`, `harvested_wood`, dan `poached_lost_wood`.
21. **Pungutan Kuota Dinamis (`POL_1`)**: `iriai_regenerate_and_harvest_wood` menekan pemanenan dan tebang liar saat stok menipis.
22. **Penutupan Rotasi Ketat (`POL_2`)**: `iriai_allocate_fuelwood_quotas` memangkas porsi tungku rumah tangga (`32%`) sehingga menurunkan tebang liar tetapi menaikkan `hearth_wait_tick`.
23. **Fungsi Prioritas Enam Aturan**: `iriai_compute_quota_priority` mengimplementasikan 6 rumus skor berbeda untuk `RULE_0`–`RULE_5`.
24. **Penyaluran Kuota & Penundaan**: `iriai_allocate_fuelwood_quotas` mencatat `supplied_fuel` dan `deferred_fuel` independen.
25. **Peningkatan Tanam Ulang Bibit**: `iriai_replant_sapling_boost` dan `iriai_plot_recovery_rate` menghitung pemulihan tegakan pascatebang.
26. **Indeks Penyangga Hulu**: `iriai_watershed_buffer_index` mengukur perlindungan zona `WaterheadForests`.
27. **Patroli & Slot Hilang**: `iriai_patrol_and_replant_plots` memisahkan `no_show_idle_slot_unit` (`POL_5`) dan `offseason_idle_slot_unit` (`POL_4`/`POL_3`).
28. **Pembatasan Rollover Slot**: `iriai_run_scenario` membatasi sisa slot di `base_ranger_slot` sehingga kelebihan menjadi `idle_lost_slot_unit`.
29. **Audit Bitmap All-Pairs Pra-Alokasi**: `iriai_evaluate_all_pairs` menandai `IRIAI_BITMAP_WORDS = 16.257` kata `uint64_t` dengan `loop_allocs = 0`.
30. **Evaluasi Pasangan Tanpa Jalur**: `iriai_evaluate_all_pairs` tetap mengevaluasi pasangan `IRIAI_ROUTE_NONE` dengan kontribusi atribut dan derau deterministik.
31. **Paralelisme POSIX `pthread`**: `iriai_run_parallel` membagi `97.200` skenario ke `1/2/4/8` thread dan menggabungkan berurut ID.
32. **Audit Kolom Konstan Terpisah**: `iriai_audit_all_scenarios` mengecualikan 4 kolom bukti audit saat memeriksa `constant_columns == 0`.
33. **Invarian Nol Residu Tiga Neraca**: `iriai_verify_ledger_invariants` memverifikasi konservasi kayu, bahan bakar, dan slot patroli.
34. **SHA-256 Mandiri C11**: `iriai_sha256_file` menghitung `spec_lock_hash` langsung dari `SPEC.md` tanpa pustaka eksternal.
35. **Evaluasi Kriteria & Anti-Hampa**: `iriai_evaluate_criteria`, `iriai_compute_policy_crn`, dan `iriai_evaluate_hypotheses` menandai `hampa` bila `SE < 1e-6` atau `|t| > 1e3`.
36. **Enam Struktur Grafik SVG Unik**: `iriai_generate_all_svgs` menghasilkan `bar`, `line`, `scatter`, `heatmap`, `radar`, dan `fan` berhash unik.

## 10. Deviasi & Catatan Kepatuhan

1. **Pergantian Konsep Awal**: Konsep `S39` (`Tanada`) ditolak `preflight.py` karena `S39` sudah terpakai di repositori; sesuai arahan pengguna, sesi `day021c` dijalankan dengan `S40` (`Iriai`).
2. **Batas Commit**: `RULES.md` menyebut 30–50 commit sedangkan standar sesi `day021c` membatasi `<= 15` commit; aturan sesi `day021c` (`<= 15` commit) dipatuhi.
3. **Trace Sentinel**: Gabungan trace sentinel (`360` skenario, `11.880` rekaman) dikompres menjadi `traces/trace_sentinel_021c.csv.gz` (`68 KB`, jauh di bawah batas `5 MB`).

## 11. Penutupan & Verifikasi Akhir

Seluruh pengujian (`make selftest`, `make small`, `make workers`, 2× `make run`, `make verify`, uji salinan `/tmp`, paritas `-O0` vs `-O2`, `compare_sim_code.py`, `check_project_standard.py`, `check_docs.py`, `build_book_data.py --check`, dan `pytest -q`) lulus penuh sebelum commit penutup tanpa menyentuh `docs/ROADMAP.md` maupun berkas kerja pengguna lainnya.
