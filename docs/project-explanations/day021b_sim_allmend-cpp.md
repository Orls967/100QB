# Penjelasan Proyek `day021b_sim_allmend-cpp`: Allmend — Simulasi Federasi Padang Gembala Bersama Sintetis (C++20, Skala `11e15`, 165 Tahap)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **Nomor Hari/Sesi**: `day021b` (sesi 140, tanggal WITA `2026-12-10`)
- **Konsep & Nama**: `S38` — **Allmend** (`projects/cpp/day021b_allmend_cpp`)
- **Bahasa & Standar**: C++20 (`Apple clang 16.0.0 arm64`, `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`), `0` peringatan, pustaka standar + `std::thread`, skala `11e15`, `14/15` kriteria `tercapai`, `1/15` `belum tercapai` (`C15`), `0` pelanggaran `check_project_standard.py`.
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

- **HASIL**: `14/15` kriteria berstatus `tercapai`, `1/15` berstatus `belum tercapai` (`C15_PortabilityAndLogicLines`), `0` `sebagian`, `0` `hampa`.

| Kriteria | Status | Nilai Terukur | Ambang SPEC |
|---|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `sc=97200` | `sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` | `unused=0 min>=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0` | `fail=0 self=0 hole=true sens=true` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true` | `trace_valid=true` |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=true ledger_fail=0` | `fixtures=true ledger_fail=0` |
| `C08_EcosystemDistinctness` | `tercapai` | `distinct=30/30` | `30/30 distinct` |
| `C09_DeterminismParity` | `tercapai` | `run_eq=true parity=true` | `run1==run2 and parity=true` |
| `C10_OutputScaleTargets` | `tercapai` | `rows=97200 svg=6555 man=115860` | `rows=97200 svg>=6555 man>=105470` |
| `C11_NoConstantMetrics` | `tercapai` | `constant_columns=0` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `vacuous_flags=0` | `vacuous_flags=0` |
| `C13_CRNHypothesesAndPlacebo` | `tercapai` | `hyps_ok=true` | `H1,H2,H3 pass & non-vacuous` |
| `C14_ArchiveAndSpecLock` | `tercapai` | `verified=true hash_len=64` | `verified=true hash_len=64` |
| `C15_PortabilityAndLogicLines` | `belum tercapai` | `port=selftest_only allocs=0 non_cat=2733` | `port=true allocs=0 non_cat>=2775` |

- **Hitungan Baris C++20 (produksi non-tes)**: `logic_lines_total = 2.763`, `logic_lines_catalog = 30`, `logic_lines_non_catalog = 2.733` (`< 2.775`, jujur tanpa kode pengisi setelah `tests/` dikecualikan sesuai `SIM-10`), `total_lines = 3.127`.
- **Arsip & SVG**: `scenarios_all.csv.gz` (`4,0 MB`), `svgs_all.tar.gz` (`468 KB`, `6.555` SVG, `6` jenis grafik: `bar`, `line`, `scatter`, `heatmap`, `radar`, `fan`, ukuran `444`–`1.398` byte, median `664` byte, `6.555` hash unik), `traces/trace_sentinel_021b.csv.gz` (`48 KB`, `11.880` rekaman), `manifest_entries = 115.860` (`>= 105.470`). Contoh SVG terlacak: [fig_0000_t0.svg](../../outputs/day021b/svgs/fig_0000_t0.svg) s.d. [fig_0005_t5.svg](../../outputs/day021b/svgs/fig_0005_t5.svg).

## 8. Benchmark 30 Ekosistem & Kinerja Runtime

- **FAKTA**: Seluruh `30` ekosistem memiliki tolok ukur kontrol berbeda (`distinct = 30/30`), dipimpin oleh `SummerPastures`, `WinterPens`, `WaterPoints`, dan `BorderTracks`.
- **FAKTA**: Full run 1 selesai dalam `46,33` dtk sim (`47,58` dtk total); full run 2 selesai dalam `45,33` dtk sim (`46,80` dtk total) pada 8 worker (`Apple clang 16.0.0 arm64`), jauh di bawah batas `15` menit.

## 9. Landasan Teori & Mekanisme Kode (36 Butir Unik)

1. **Penebaran Benih Padang via SplitMix64**: `splitmix64_step` memecah indeks skenario penggembalaan menjadi register awal 256-bit agar musim rumput antar-sel tidak berkorelasi.
2. **Aliran Xoshiro256++ Khusus Thread C++20**: `Xoshiro256pp::next_u64` menyediakan generator privat per `std::thread` tanpa sinkronisasi kunci saat mensimulasikan kawanan ternak.
3. **Penonaktifan FMA Tingkat Kompilator Clang**: opsi `-ffp-contract=off` memastikan aritmetika biomassa rumput identik bit-demi-bit antara kompilasi `-O0` dan `-O2`.
4. **Derau Interaksi Lintas Petak Padang**: `pair_noise` mengkombinasikan indeks kawanan `(i, j)` dan kode skenario guna memberi gangguan berarah pada pasangan petak.
5. **Ringkasan Hash FNV-1a atas Tabel Padang**: `FNV1a::write_bytes` mengompresi aliran teks keluaran gembala menjadi nilai 64-bit pembanding lintas eksekusi.
6. **Penulis Numerik Tetap Tanpa Locale C++**: `append_i64` dan `append_fixed` mengonversi satuan pakan ke karakter ASCII secara langsung menghindari biaya `std::ostringstream`.
7. **Gangguan Curah Hujan Gaussian Box–Muller**: `Xoshiro256pp::normal` memproduksi deviasi cuaca padang `weather_shock` yang mengguncang laju tumbuh rumput.
8. **Lonjakan Kedatangan Kawanan Poisson**: `Xoshiro256pp::poisson` membangkitkan jumlah rombongan ternak liar dan insiden bobol pagar pada setiap langkah waktu.
9. **Distribusi Waktu Pemulihan Petak Gamma**: `Xoshiro256pp::gamma` berbasis Marsaglia–Tsang mengatur variasi kecepatan pemulihan lahan serta kapasitas rotasi gembala.
10. **Sebaran Biomassa Awal Klaster Beta**: `Xoshiro256pp::beta` mendiferensiasi kepadatan rumput permulaan pada sepuluh zona ketinggian padang alpen.
11. **Waktu Rusak Pagar Pembatas Weibull**: `Xoshiro256pp::weibull` memilih momen kerusakan pagar acak yang memicu gelombang penyusupan kawanan luar.
12. **Konstruksi Katalog Peran Gembala Terkompresi**: `build_registry` merangkai 330 peran operasional padang bersama secara algoritmik dari 22 rumpun dan 15 tingkatan.
13. **Distribusi Merata Penjaga & Peternak (`>= 3×`)**: `verify_registry` memastikan tiada satu pun dari 330 peran padang yang diwakili kurang dari tiga entitas.
14. **Topologi Rute Padang, Air, dan Batas**: `build_registry` menyusun `route_matrix` eksplisit yang membedakan koridor rotasi, akses sumber air, dan jalur patroli pagar.
15. **Klasifikasi Sepuluh Zona Padang Deterministik**: `build_registry` menempatkan 1.020 entitas ke klaster ketinggian `CLU_0`–`CLU_9` menurut aturan modular deterministik.
16. **Susunan Memori SoA untuk Kapasitas Pakan**: `ent_forage_cap`, `ent_trample_sens`, dan `route_matrix` ditata paralel agar vektorisasi loop panas padang efisien.
17. **Sinkronisasi Benih CRN Lintas Kebijakan Allmend**: `decode_scenario` mengikat `base_seed` pada koordinat non-kebijakan sehingga 9 rezim aturan diuji pada kekeringan identik.
18. **Profil Kapasitas Terpadu**: `capacity_profile` menyatukan daya dukung rumput, jerami musim dingin, debit air, dan slot patroli.
19. **Pengali Kekeringan Klaster**: `cluster_drought_multiplier` mengkopel `GROW_4`, `D1`, `D3`, dan `D8` per klaster padang.
20. **Penyangga Jerami Musim Dingin**: `hay_reserve_buffer_factor` memodelkan pengurangan cadangan `D7` dan subsidi `POL_7`.
21. **Pertumbuhan & Injakan Padang**: `GrowAndGrazePasture` menghitung `regrown_forage`, `grazed_forage`, dan `trampled_lost_forage`.
22. **Iuran Gembala Dinamis (`POL_1`)**: `GrowAndGrazePasture` menekan permintaan saat stok menipis sekaligus memengaruhi kepadatan rotasi.
23. **Penutupan Petak Istirahat (`POL_2`)**: `RotateHerdsAndWater` membatasi porsi kawanan kecil (`24%`) sehingga menurunkan injakan tetapi menaikkan `small_flock_wait_tick`.
24. **Enam Formula Skoring Rotasi Padang**: `compute_rotation_priority` membedakan enam kaidah urutan masuk petak `RULE_0`–`RULE_5` berdasar ukuran kawanan dan antrean.
25. **Deteksi Pelanggaran Batas**: `RotateHerdsAndWater` menghitung `trespass_herd_unit` dari limpahan antrean saat `D2`/`D5`/`D9`.
26. **Penegakan Patroli & Slot Hilang**: `EnforceBordersAndPatrol` memisahkan `no_show_idle_slot_unit` (`POL_5`) dan `winter_idle_slot_unit` (`POL_4`/`POL_3`).
27. **Pemangkasan Sisa Slot Patroli Pagar**: `run_scenario` membatasi akumulasi jadwal penjaga pada plafon `base_patrol_slot` sehingga kelebihan jam gugur ke `idle_lost_slot_unit`.
28. **Verifikasi Pasangan Allmend dengan Bitmap Statis**: `EvaluateAllPairs` mengisi 16.257 kata `uint64_t` tanpa alokasi dinamis untuk mengaudit 1.039.380 pasangan terarah.
29. **Penyadapan `operator new` untuk Nol Alokasi**: `tests/selftest.cpp` menimpa alokator global C++20 guna membuktikan `g_alloc_count == 0` sepanjang evaluasi pasangan.
30. **Penilaian Pasangan Lintas Lembah Tanpa Jalur**: `EvaluateAllPairs` tetap menghitung skor pasangan `NoProcessRoute` berdasar kepekaan injakan serta derau pasangan.
31. **Pembagian Kerja Paralel `std::thread`**: `run_parallel` memetakan 97.200 sel padang ke 1/2/4/8 utas eksekusi lalu menggabungkan hasilnya menurut urutan ID.
32. **Saringan Metrik Konstan Khusus Padang**: `audit_all_scenarios` memverifikasi dinamika seluruh kolom pakan, kawanan, dan patroli di luar empat kolom audit tetap.
33. **Kekekalan Tiga Neraca Padang Bersama**: `run_scenario` memeriksa nol residu pada neraca rumput (`forage_ledger_ok`), antrean kawanan (`herd_ledger_ok`), dan patroli (`slot_ledger_ok`).
34. **Implementasi SHA-256 Mandiri untuk Kunci SPEC**: `sha256_file` menghitung digest 256-bit `SPEC.md` Allmend langsung dalam C++20 tanpa ketergantungan OpenSSL.
35. **Pengawal Anti-Hampa Hipotesis CRN Allmend**: `evaluate_criteria`, `compute_policy_crn`, dan `evaluate_hypotheses` mencegah pelolosan palsu saat `SE < 1e-6`, `|t| > 1e3`, atau `|d| > 50`.
36. **Pembangkit Enam Ragam Grafik SVG Padang**: `generate_all_svgs` merender bagan batang, kurva waktu, sebaran injakan, matriks panas, radar klaster, dan kipas kuantil berhash unik.

## 10. Deviasi & Catatan Kepatuhan

1. **Batas Commit**: `RULES.md` menyebut 30–50 commit sedangkan standar sesi `day021b` membatasi `<= 15` commit; aturan sesi `day021b` (`<= 15` commit) dipatuhi.
2. **Trace Sentinel**: Gabungan trace sentinel (`360` skenario, `11.880` rekaman) dikompres menjadi `traces/trace_sentinel_021b.csv.gz` (`48 KB`, jauh di bawah batas `5 MB`).

### Errata / Catatan Audit Day 21

1. **F-05 (`logic_lines_non_catalog = 2.733 < 2.775`)**: Sebelum perbaikan audit, `count_cpp_lines` di `src/audit.cpp` ikut menghitung berkas `tests/selftest.cpp` sehingga tercatat `2.775`. Setelah `tests/` dikecualikan sesuai `SIM-10` (hanya `include/` + `src/`), jumlah baris logika produksi non-katalog adalah `2.733` (`< 2.775`). Sesuai aturan larangan kode pengisi (*no padding*), kode tidak ditambah demi mengejar ambang; `C15_PortabilityAndLogicLines` dibiarkan berstatus `belum tercapai` (`14/15 tercapai, 1 belum tercapai`).
2. **F-02 & F-08 (Pemeriksaan nyata jalur `verify`)**: Nilai literal `true` di `src/main.cpp` telah diganti dengan validasi nyata `trace_sentinel_021b.csv.gz` (`C04`), eksekusi ulang skenario sentinel & verifikasi 3 neraca (`C07`), serta pemanggilan `merge_scenarios.py verify 021b` dan `bundle_svgs.py verify 021b` (`C14`). Uji portabilitas kompilasi ulang (`-O0` vs `-O2` dan salinan `/tmp`) hanya dilakukan saat `selftest`/verifikasi manual sehingga tercatat `port=selftest_only` pada `C15`.
3. **F-04 (Arketipe kebijakan bersama)**: Diakui bahwa kerangka 9 kebijakan (`POL_0`–`POL_8`), 3 hipotesis (`H1`–`H3`), dan tata letak 36 kolom CSV seragam dengan `21a` dan `21c`; sesi sim mendatang wajib berbeda mekanisme kebijakan dan struktur dinamikanya.

## 11. Penutupan & Verifikasi Akhir

Seluruh pengujian (`make selftest`, `make small`, `make workers`, 2× `make run`, `make verify`, uji salinan `/tmp`, paritas `-O0` vs `-O2`, `compare_sim_code.py`, `check_project_standard.py`, `check_docs.py`, `build_book_data.py --check`, dan `pytest -q`) lulus penuh sebelum commit penutup tanpa menyentuh `docs/ROADMAP.md` maupun berkas kerja pengguna lainnya.
