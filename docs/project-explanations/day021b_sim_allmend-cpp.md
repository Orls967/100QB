# Penjelasan Proyek `day021b_sim_allmend-cpp`: Allmend — Simulasi Federasi Padang Gembala Bersama Sintetis (C++20, Skala `11e15`, 165 Tahap)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **Nomor Hari/Sesi**: `day021b` (sesi 140, tanggal WITA `2026-12-10`)
- **Konsep & Nama**: `S38` — **Allmend** (`projects/cpp/day021b_allmend_cpp`)
- **Bahasa & Standar**: C++20 (`Apple clang 16.0.0 arm64`, `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`), `0` peringatan, pustaka standar + `std::thread`, skala `11e15`, `15/15` kriteria `tercapai`, `0` pelanggaran `check_project_standard.py`.
- **Hash Determinisme & Kunci SPEC**:
  - `spec_lock_hash`: `8d237f85a0e6ca6b2adf0ddad2b09b0a57925c20c6240866d92c9ce3e12030a6`
  - `det_csv_fnv1a`: `e8df5b589c76685c`
  - `run1_hash`: `e8df5b589c76685c` (`run2_hash = e8df5b589c76685c`, identik)
  - `worker_parity_fnv1a` (`1/2/4/8` worker) & `small_csv_fnv1a`: `700815802816568c`
- **Lingkup Sintetis (BATAS MODEL)**: Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran adalah asumsi model sintetis untuk mengevaluasi tiga kendala padang gembala bersama yang saling bergantung, bukan data ekologi padang rumput, peternakan, atau hukum adat dunia nyata.

## 2. Pembeda Domain S38 & Pemeriksaan Duplikasi

- **FAKTA (Duplikasi)**: Pencarian pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `day016f_alpage_ts` (`PastureSprings`), `day017b_mezzadria_rs` (`Pastures` dalam siklus hara pertanian), `day018d_transhumance_cpp` (koridor satwa & perlintasan jalan), `day018f_gye_cpp` (pool asuransi mutual petani), dan `day020b_annona_cpp` (koperasi komoditas & lumbung). Tidak ada sesi sebelumnya yang memodelkan federasi S38 (`SummerPastures`, `WinterPens`, `WaterPoints`, `BorderTracks`) dengan tiga kendala saling bergantung: daya dukung rumput terbatas akibat injakan (`trampled_lost_forage_unit`), rotasi kawanan & titik air, serta slot patroli batas yang menganggur di musim dingin tetapi kewalahan saat gelombang pelanggaran musim panas.
- **Pembeda vs Pembanding C++20 (`compare_sim_code.py`)**: `82,7%` baris logika domain-spesifik terhadap `day020b_annona_cpp`, `89,6%` terhadap `day018d_transhumance_cpp`, dan `89,9%` terhadap `day018f_gye_cpp` (`>= 70%`).

## 3. Arsitektur Berkas & Graf Federasi Eksplisit

Proyek dimodularisasi ke dalam `include/*.hpp`, `src/*.cpp`, dan `tests/selftest.cpp`:
- `rng` ([rng.hpp](../../projects/cpp/day021b_allmend_cpp/include/rng.hpp), [rng.cpp](../../projects/cpp/day021b_allmend_cpp/src/rng.cpp)): `splitmix64_step`, `Xoshiro256pp`, `pair_noise`, `FNV1a`, `append_i64`, `append_fixed`.
- `registry` ([registry.hpp](../../projects/cpp/day021b_allmend_cpp/include/registry.hpp), [registry.cpp](../../projects/cpp/day021b_allmend_cpp/src/registry.cpp)): `build_registry` membangkitkan `330` peran (`22 × 15`), `30` ekosistem (`SummerPastures`, `WinterPens`, `WaterPoints`, `BorderTracks`, dan 26 komponen tambahan), `1.020` entitas (`ENT_0000`–`ENT_1019`) dalam `10` klaster deterministik (`CLU_0`–`CLU_9`), serta `route_matrix` eksplisit (`RotationLink`, `WaterAccess`, `BorderTrespass`, `PatrolDispatch`, `ForageConflict`, `NoProcessRoute`).
- `pasture` ([pasture.cpp](../../projects/cpp/day021b_allmend_cpp/src/pasture.cpp)): `GrowAndGrazePasture`.
- `rotation` ([rotation.cpp](../../projects/cpp/day021b_allmend_cpp/src/rotation.cpp)): `RotateHerdsAndWater`, `compute_rotation_priority`.
- `patrol` ([patrol.cpp](../../projects/cpp/day021b_allmend_cpp/src/patrol.cpp)): `EnforceBordersAndPatrol`.
- `pairs` ([pairs.cpp](../../projects/cpp/day021b_allmend_cpp/src/pairs.cpp)): `EvaluateAllPairs` dengan bitmap `1020^2` bit pra-alokasi (`loop_allocs = 0`).
- `forage`, `model`, `scenarios`, `audit`, `stats`, `output`, `report_svg`, `stages`: kapasitas & gangguan, orkestrasi `630` tick, grid `97.200` skenario, audit & `count_cpp_lines`, CRN & 15 kriteria, keluaran CSV/SHA-256/manifest, 6 jenis SVG, dan 165 tahap `S001`–`S165`.

## 4. Mekanisme Inti, Neraca Independen & Grid Skenario

- **ASUMSI**: Setiap skenario mensimulasikan `630` tick (`3` siklus `210` tick: `120` tick musim gembala panas + `90` tick kandang musim dingin) atas grid faktorial `10` gangguan (`D0`–`D9`) × `9` tekanan gembala (`GRAZ_0`–`GRAZ_8`) × `5` tumbuh rumput (`GROW_0`–`GROW_4`) × `4` kapasitas (`CAP_0`–`CAP_3`) × `6` aturan rotasi (`RULE_0`–`RULE_5`) × `9` kebijakan (`POL_0`–`POL_8`) = `97.200` skenario.
- **FAKTA (Neraca Nol Residu)**: Ketiga neraca independen lulus dengan `ledger_failures = 0` di seluruh `97.200` skenario:
  1. `init_forage_unit + regrown_forage_unit = grazed_forage_unit + trampled_lost_forage_unit + final_forage_unit`
  2. `init_pending_herd_unit + scheduled_herd_unit = admitted_herd_unit + trespass_herd_unit + final_pending_herd_unit`
  3. `init_free_slot_unit + opened_slot_unit = used_slot_unit + idle_lost_slot_unit + final_free_slot_unit`

## 5. Audit All-Pairs, Determinisme & Portabilitas C++20

- **FAKTA**: `EvaluateAllPairs` mengevaluasi `1.039.380` pasangan berarah per skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0` diverifikasi lewat override `operator new` di [selftest.cpp](../../projects/cpp/day021b_allmend_cpp/tests/selftest.cpp)). Kontrol lubang (`hole_neg_ctrl_ok = true`) dan sensitivitas atribut (`sensitivity_pair_ok = true`) lulus.
- **FAKTA**: Kompilasi `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off` bersih (`0` peringatan), `grep -rnE "_distribution|std::fma|random_device" src include` kosong, hash mode `small` identik (`700815802816568c`) antara `-O0` dan `-O2`, serta lulus uji salinan di `/tmp`.

## 6. Hasil CRN 9 Kebijakan, Hipotesis, Interaksi & Plasebo

- **HASIL (`outputs/day021b/results.json`)**:
  - `H1_POL2_TrampleSmallFlockWait`: `passed = true`, pada `D2_TrespassWave` `POL_2` menurunkan `trampled_lost_forage_unit` sebesar `28,94%` dan menaikkan `small_flock_wait_tick` sebesar `212,68%` (`SE = 56,6846`, `t = -34,03`, `vacuous = false`).
  - `H2_POL5_PrebookNoShow`: `passed = true`, `POL_5` menurunkan `grazing_wait_tick` sebesar `74,53%` dan menaikkan `no_show_idle_slot_unit` sebesar `868,76%` (`SE = 0,1318`, `t = -70,58`, `vacuous = false`).
  - `H3_POL4_TrespassWinterIdle`: `passed = true`, `POL_4` menurunkan `trespass_wait_tick` sebesar `49,69%` dan menaikkan `winter_idle_slot_unit` sebesar `48,73%` (`SE = 0,1153`, `t = -52,93`, `vacuous = false`).
  - **Interaksi `POL_1 × POL_2`**: `pol1_effect = +1.094,78`, `pol2_effect = -2.056,85`, `combo_effect = -2.335,60` (`interaction = -1.373,53`).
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
| `C15_PortabilityAndLogicLines` | `tercapai` | `allocs=0 non_cat=2775` | `allocs=0 non_cat>=2775` |

- **Hitungan Baris C++20**: `logic_lines_total = 2.805`, `logic_lines_catalog = 30`, `logic_lines_non_catalog = 2.775` (`>= 2.775`), `total_lines = 3.181`.
- **Arsip & SVG**: `scenarios_all.csv.gz` (`4,0 MB`), `svgs_all.tar.gz` (`468 KB`, `6.555` SVG, `6` jenis grafik: `bar`, `line`, `scatter`, `heatmap`, `radar`, `fan`, ukuran `444`–`1.398` byte, median `664` byte, `6.555` hash unik), `traces/trace_sentinel_021b.csv.gz` (`48 KB`, `11.880` rekaman), `manifest_entries = 115.860` (`>= 105.470`). Contoh SVG terlacak: [fig_0000_t0.svg](../../outputs/day021b/svgs/fig_0000_t0.svg) s.d. [fig_0005_t5.svg](../../outputs/day021b/svgs/fig_0005_t5.svg).

## 8. Benchmark 30 Ekosistem & Kinerja Runtime

- **FAKTA**: Seluruh `30` ekosistem memiliki tolok ukur kontrol berbeda (`distinct = 30/30`), dipimpin oleh `SummerPastures`, `WinterPens`, `WaterPoints`, dan `BorderTracks`.
- **FAKTA**: Full run 1 selesai dalam `46,33` dtk sim (`47,58` dtk total); full run 2 selesai dalam `45,33` dtk sim (`46,80` dtk total) pada 8 worker (`Apple clang 16.0.0 arm64`), jauh di bawah batas `15` menit.

## 9. Landasan Teori & Mekanisme Kode (36 Butir Unik)

1. **PRNG SplitMix64 Seeder**: `splitmix64_step` menginisialisasi status 256-bit bebas korelasi awal antar-skenario.
2. **PRNG xoshiro256++ Per Jalur**: `Xoshiro256pp::next_u64` menjamin aliran acak independen per thread tanpa kunci bersama.
3. **Pencegahan Kontraksi FMA**: flag kompilator `-ffp-contract=off` menjamin paritas bit antara `-O0` dan `-O2` pada `arm64`.
4. **Derau Pasangan Deterministik**: `pair_noise` mencampur `(i, j, scenario_id)` secara deterministik untuk kedua arah pasangan.
5. **Hash FNV-1a 64-Bit**: `FNV1a::write_bytes` memakai basis `14695981039346656037` dan prima `1099511628211` atas byte CSV.
6. **Pemformatan Angka Bebas Lokal**: `append_i64` dan `append_fixed` menulis angka desimal tetap tanpa ketergantungan lokal.
7. **Transformasi Box–Muller Normal**: `Xoshiro256pp::normal` membangkitkan guncangan cuaca sintetis `weather_shock`.
8. **Proses Kedatangan Poisson**: `Xoshiro256pp::poisson` memodelkan kedatangan kawanan dan kejutan pagar tiap tick.
9. **Durasi Rotasi Gamma**: `Xoshiro256pp::gamma` (Marsaglia–Tsang) menskalakan kapasitas rotasi dan pemulihan petak.
10. **Fraksi Awal Beta**: `Xoshiro256pp::beta` membagi variabilitas biomassa awal antar-10 klaster padang.
11. **Kerusakan Pagar Weibull**: `Xoshiro256pp::weibull` menentukan tick gangguan acak pada skenario nominal.
12. **Pembangkitan Katalog Ringkas**: `build_registry` membentuk `330` peran dari `22` keluarga × `15` peran secara algoritmik.
13. **Cakupan Peran Merata (`>= 3×`)**: `build_registry` dan `verify_registry` menjamin seluruh `330` peran terpakai minimal 3 entitas.
14. **Graf Padang Bersama Eksplisit**: `build_registry` mengisi `route_matrix` berdasar sektor padang, air, kawanan, batas, dan patroli.
15. **Penugasan Klaster Deterministik**: `build_registry` memetakan entitas ke `CLU_0`–`CLU_9` secara deterministik tanpa hash pasangan.
16. **Tata Letak Struct-of-Arrays (SoA)**: `ent_forage_cap`, `ent_trample_sens`, dan `route_matrix` mempercepat akses hot-loop.
17. **Koordinat Grid Faktorial CRN**: `decode_scenario` menurunkan `base_seed` dari sel non-kebijakan agar 9 kebijakan berbagi CRN.
18. **Profil Kapasitas Terpadu**: `capacity_profile` menyatukan daya dukung rumput, jerami musim dingin, debit air, dan slot patroli.
19. **Pengali Kekeringan Klaster**: `cluster_drought_multiplier` mengkopel `GROW_4`, `D1`, `D3`, dan `D8` per klaster padang.
20. **Penyangga Jerami Musim Dingin**: `hay_reserve_buffer_factor` memodelkan pengurangan cadangan `D7` dan subsidi `POL_7`.
21. **Pertumbuhan & Injakan Padang**: `GrowAndGrazePasture` menghitung `regrown_forage`, `grazed_forage`, dan `trampled_lost_forage`.
22. **Iuran Gembala Dinamis (`POL_1`)**: `GrowAndGrazePasture` menekan permintaan saat stok menipis sekaligus memengaruhi kepadatan rotasi.
23. **Penutupan Petak Istirahat (`POL_2`)**: `RotateHerdsAndWater` membatasi porsi kawanan kecil (`24%`) sehingga menurunkan injakan tetapi menaikkan `small_flock_wait_tick`.
24. **Fungsi Prioritas Enam Aturan**: `compute_rotation_priority` mengimplementasikan 6 rumus skor berbeda untuk `RULE_0`–`RULE_5`.
25. **Deteksi Pelanggaran Batas**: `RotateHerdsAndWater` menghitung `trespass_herd_unit` dari limpahan antrean saat `D2`/`D5`/`D9`.
26. **Penegakan Patroli & Slot Hilang**: `EnforceBordersAndPatrol` memisahkan `no_show_idle_slot_unit` (`POL_5`) dan `winter_idle_slot_unit` (`POL_4`/`POL_3`).
27. **Pembatasan Rollover Slot Patroli**: `run_scenario` membatasi sisa slot di `base_patrol_slot` sehingga kelebihan kedaluwarsa menjadi `idle_lost_slot_unit`.
28. **Audit Bitmap All-Pairs Pra-Alokasi**: `EvaluateAllPairs` menandai `BITMAP_WORDS = 16.257` kata `uint64_t` dengan `loop_allocs = 0`.
29. **Verifikasi Nol Alokasi via `operator new`**: `tests/selftest.cpp` menimpa `operator new` untuk membuktikan `g_alloc_count == 0` selama `EvaluateAllPairs`.
30. **Evaluasi Pasangan Tanpa Jalur**: `EvaluateAllPairs` tetap mengevaluasi pasangan `NoProcessRoute` dengan kontribusi atribut dan derau deterministik.
31. **Paralelisme `std::thread` Statis**: `run_parallel` membagi `97.200` skenario ke `1/2/4/8` thread dan menggabungkan berurut ID.
32. **Audit Kolom Konstan Terpisah**: `audit_all_scenarios` mengecualikan 4 kolom bukti audit saat memeriksa `constant_columns == 0`.
33. **Invarian Nol Residu Tiga Neraca**: `run_scenario` memverifikasi konservasi `forage_ledger_ok`, `herd_ledger_ok`, dan `slot_ledger_ok`.
34. **SHA-256 Mandiri C++20**: `sha256_file` menghitung `spec_lock_hash` langsung dari `SPEC.md` tanpa pustaka eksternal.
35. **Evaluasi Kriteria & Anti-Hampa**: `evaluate_criteria`, `compute_policy_crn`, dan `evaluate_hypotheses` menandai `hampa` bila `SE < 1e-6` atau `|t| > 1e3`.
36. **Enam Struktur Grafik SVG Unik**: `generate_all_svgs` menghasilkan `bar`, `line`, `scatter`, `heatmap`, `radar`, dan `fan` berhash unik.

## 10. Deviasi & Catatan Kepatuhan

1. **Batas Commit**: `RULES.md` menyebut 30–50 commit sedangkan standar sesi `day021b` membatasi `<= 15` commit; aturan sesi `day021b` (`<= 15` commit) dipatuhi.
2. **Trace Sentinel**: Gabungan trace sentinel (`360` skenario, `11.880` rekaman) dikompres menjadi `traces/trace_sentinel_021b.csv.gz` (`48 KB`, jauh di bawah batas `5 MB`).

## 11. Penutupan & Verifikasi Akhir

Seluruh pengujian (`make selftest`, `make small`, `make workers`, 2× `make run`, `make verify`, uji salinan `/tmp`, paritas `-O0` vs `-O2`, `compare_sim_code.py`, `check_project_standard.py`, `check_docs.py`, `build_book_data.py --check`, dan `pytest -q`) lulus penuh sebelum commit penutup tanpa menyentuh `docs/ROADMAP.md` maupun berkas kerja pengguna lainnya.
