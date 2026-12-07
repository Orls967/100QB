# Penjelasan Proyek `day018l`: Agora — Federasi Pasar Terbuka dan Pedagang Kaki Lima Sintetis (C++20, S29, Skala 11e15)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **ID Sesi**: `day018l` (Sesi README ke-131, tanggal WITA `2026-12-07`, bahasa C++20 murni tanpa pustaka eksternal).
- **FAKTA**: Proyek `projects/cpp/day018l_agora_cpp/` mengimplementasikan simulasi federasi S29 (**Agora**: pasar terbuka dan pedagang kaki lima; lapak terbatas, izin, dan perputaran pelanggan) dengan `1.020` entitas (`ENT_0000`–`ENT_1019`), `330` peran (`22×15`), `30` ekosistem (`34` entitas/ekosistem, diawali `DayMarkets`, `NightMarkets`, `FoodStalls`, `FleaGrounds`), `630` tick dalam tiga musim pasar sintetis, `165` tahap (`S001`–`S165`), `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah per skenario (`self_pairs=0`), `6.600` berkas SVG valid XML (`6` jenis grafik, seluruhnya `<= 15.360 B`), `105.500` entri manifest (`manifest.txt.gz`, `323 KB`), dan `3.000` baris logika C++ (`3.333` total).
- **HASIL**: *Full run* (`--workers 8`, `68.120 ms`) menghasilkan `det_csv_fnv1a = 2cc89da14ecdc9c5`, `run1_hash = 2cc89da14ecdc9c5`, `run2_hash = 2cc89da14ecdc9c5`, `det_svg_fnv1a = 020b656cdedebef0`, `small_csv_fnv1a = 15982d767da4b5e3`, serta `13/15` kriteria `tercapai` dan `2/15` kriteria `hampa` (`C12_AntiVacuous` & `C13_CRNAndHypotheses`, karena `H2` dan `H3` memicu ambang `SIM-08`). `spec_lock_hash = 520c85b53af608c9b6ea2abc60473b79c47d4034b27ad25b4d4db705925e25fa`.
- **ASUMSI & BATAS MODEL**: Seluruh entitas, parameter, distribusi, kapasitas, kebijakan, dan hasil adalah asumsi model sintetis untuk eksperimen komputasional; bukan data perkotaan, nasihat hukum, atau panduan penegakan dunia nyata.

## 2. Masalah, Tujuan, & Mekanisme Inti (`SIM-14`)

Inti model Agora adalah **tiga tekanan yang saling berkaitan**: kelangkaan lapak berpasangan dengan lalu lintas pejalan kaki, kepatuhan izin lewat penegakan yang dapat mengusir pedagang kecil, dan perputaran pelanggan yang menentukan pendapatan serta retribusi.
Empat mekanisme inti C++20 di `include/` & `src/`:
1. `AllocateStallSlots` (`src/slots.cpp`): mengalokasikan lapak tersedia (`vacant_slots`) ke pedagang menurut aturan (`RULE_0`–`RULE_5`), batas izin valid, dan nilai lokasi (`location_match_quality`).
2. `IssueAndEnforcePermits` (`src/permits.cpp` & `EvaluateEnforcementAndWeather` di `src/enforcement.cpp`): menerbitkan izin, memodelkan kedaluwarsa berbasis Weibull, dan mencabut izin lewat patroli penegakan (`vendor_exit_unit`, `small_vendor_exclusion_ratio`, `fee_revenue_unit`).
3. `TurnOverCustomers` (`src/customers.cpp`): memodelkan kedatangan pelanggan Poisson menurut rezim pejalan kaki (`FOOT_0`–`FOOT_8`), pembelian Beta (`purchasing_customer_unit`), kepergian (`departed_customer_unit`), dan kesenjangan pendapatan antar-klaster (`revenue_equity_gap_ratio`).
4. `EvaluateAllPairs` (`src/pairs.cpp`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i,j)` (`i != j`) menggunakan atribut kedua entitas dan `PairHashNoise(i, j, scenario_id)` dengan bitmap audit (`observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0`, `loop_allocs=0`).

## 3. Apa yang Dikerjakan Proyek & Tiga Neraca Independen

Seluruh simulasi berjalan dalam unit diskret sintetis `slot-unit`, `customer-unit`, dan `permit-unit` selama `630` tick. Tiga neraca konservasi dihitung independen di `RunScenario` (`src/model.cpp`) dan lolos dengan residu maksimum `0` pada seluruh `97.200` skenario:
- **Neraca lapak (`slot-unit`)**: `initial_vacant + released == allocated + withdrawn + final_vacant` (`max_abs_slot_residual = 0`).
- **Neraca pelanggan (`customer-unit`)**: `initial_browsing + arriving == purchasing + departed + final_browsing` (`max_abs_customer_residual = 0`).
- **Neraca izin (`permit-unit`)**: `initial_valid + issued == expired + revoked + final_valid` (`max_abs_permit_residual = 0`).

## 4. Uraian Kode & Arsitektur Modul

- [SPEC.md](../../projects/cpp/day018l_agora_cpp/SPEC.md): spesifikasi terkunci sebelum run (`sha256: 520c85b53af608c9b6ea2abc60473b79c47d4034b27ad25b4d4db705925e25fa`).
- [include/rng.hpp](../../projects/cpp/day018l_agora_cpp/include/rng.hpp) & [src/rng.cpp](../../projects/cpp/day018l_agora_cpp/src/rng.cpp): `SplitMix64`, `Xoshiro256Pp`, `Fnv1a`, `PairHashNoise`, `FormatDouble`, sampler `Poisson`, `Gamma`, `Beta`, `Weibull`, dan kategorikal tanpa `std::*_distribution` atau `std::fma`.
- [include/registry.hpp](../../projects/cpp/day018l_agora_cpp/include/registry.hpp), [src/registry.cpp](../../projects/cpp/day018l_agora_cpp/src/registry.cpp), [include/catalogs.hpp](../../projects/cpp/day018l_agora_cpp/include/catalogs.hpp), [src/catalogs.cpp](../../projects/cpp/day018l_agora_cpp/src/catalogs.cpp): `Registry::Build` (SoA `1.020` entitas, `330` peran, `30` ekosistem, `10` klaster, graf lorong eksplisit) dan katalog zona pasar/patroli/grosir/kanopi.
- [src/slots.cpp](../../projects/cpp/day018l_agora_cpp/src/slots.cpp), [src/permits.cpp](../../projects/cpp/day018l_agora_cpp/src/permits.cpp), [src/enforcement.cpp](../../projects/cpp/day018l_agora_cpp/src/enforcement.cpp), [src/customers.cpp](../../projects/cpp/day018l_agora_cpp/src/customers.cpp): mekanisme tiga tekanan S29.
- [src/scenarios.cpp](../../projects/cpp/day018l_agora_cpp/src/scenarios.cpp), [src/pairs.cpp](../../projects/cpp/day018l_agora_cpp/src/pairs.cpp), [src/model.cpp](../../projects/cpp/day018l_agora_cpp/src/model.cpp), [src/audit.cpp](../../projects/cpp/day018l_agora_cpp/src/audit.cpp), [src/stats.cpp](../../projects/cpp/day018l_agora_cpp/src/stats.cpp): grid `97.200` skenario, `EvaluateAllPairs` bebas alokasi, `RunParallel` (`std::thread`), audit, CRN, hipotesis, interaksi, dan plasebo.
- [src/output.cpp](../../projects/cpp/day018l_agora_cpp/src/output.cpp), [src/report_svg.cpp](../../projects/cpp/day018l_agora_cpp/src/report_svg.cpp), [src/stages.cpp](../../projects/cpp/day018l_agora_cpp/src/stages.cpp), [src/main.cpp](../../projects/cpp/day018l_agora_cpp/src/main.cpp): CSV/JSON/manifest, `6.600` SVG (`6` jenis grafik XML), `165` tahap, dan CLI.
- [tests/selftest.cpp](../../projects/cpp/day018l_agora_cpp/tests/selftest.cpp): tepat `1` fungsi `int main(` dengan override `operator new` untuk membuktikan `loop_allocs == 0`.

## 5. Metode, Alur Kerja, & Pembeda dari Pembanding

1. **Pembeda domain**: Berbeda tegas dari `day018i_clepsydra_cpp` (desalinasi dan daur ulang air), `day018e_zunft_cpp` (guild pengrajin dan kelangkaan bahan), serta `day018d_transhumance_cpp` (koridor migrasi satwa). Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menghasilkan `NO_MATCHES` untuk S29.
2. **Perbandingan kode (`scripts/compare_sim_code.py`)**:
   - vs `day018i_clepsydra_cpp`: `baris=1740`, `identik=222 (12.8%)`, **`domain_spesifik=87.2%`** (`>= 70%`).
   - vs `day018e_zunft_cpp`: `baris=1740`, `identik=171 (9.8%)`, **`domain_spesifik=90.2%`** (`>= 70%`).
   - vs `day018d_transhumance_cpp`: `baris=1740`, `identik=170 (9.8%)`, **`domain_spesifik=90.2%`** (`>= 70%`).
3. **Determinisme & portabilitas**: Build `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off` (`0` peringatan), `grep -rnE "_distribution|std::fma|random_device" src include` kosong, `loop_allocs == 0`, serta hash mode `small` identik (`15982d767da4b5e3`) antara `-O0`, `-O2`, `/tmp/agora_test`, dan worker `1/2/4/8`.

## 6. Hasil Utama, Uji Hipotesis, Interaksi, & Plasebo

Ringkasan CRN (`n = 10.800` skenario berpasangan per kebijakan pada *full run*):
- `POL_0_Control`: `purchasing = 24.241,5`, `compliance = 0,7802`, `vendor_exit = 9.633,9`, `fee_revenue = 765.579,6`, `small_exclusion = 0,1743`, `slot_utilization = 0,2855`, `setup_disruption = 10.591,9`.
- `POL_1_LotterySlots`: `purchasing = 19.759,4` (turun akibat berkurangnya kecocokan lokasi-dagangan).
- `POL_2_ShiftRotation`: `slot_utilization = 0,5574` (+95,22%), `setup_disruption = 66.004,0` (+523,16%), `purchasing = 39.461,9`.
- `POL_3_StrictEnforcement`: `compliance = 0,9722` (+21,37% pada `D3`), `vendor_exit = 14.416,0` (+43,35% pada `D3`).
- `POL_4_DynamicFees`: `fee_revenue = 1.133.056,0` (+48,00%), `small_exclusion = 0,3911` (+124,41%).
- `POL_5_RainCanopies`: `purchasing = 23.122,0`, `slot_utilization = 0,2969`, `setup_disruption = 9.884,2`.
- `POL_6_ExtendedNightHours`: `purchasing = 24.736,9` (+2,04%).
- `POL_7_AssociationSupport`: `compliance = 0,8102`, `fee_revenue = 869.963,7`, `small_exclusion = 0,1615`.
- `POL_8_ComboRotationCanopies`: `purchasing = 40.006,2`, `slot_utilization = 0,5933`, `setup_disruption = 63.673,1`.

Uji hipotesis a priori & interaksi:
- **H1 (`H1_POL3_EnforcementExit`)**: **LULUS** (`+21,365%` kepatuhan pada `D3`, `t = 358,061`, `d = 10,895`; `+43,346%` keluar pedagang, `t = 74,895`, `d = 2,279`; `vacuous = false`).
- **H2 (`H2_POL4_PricingExclusion`)**: **HAMPA (`passed = false`, `vacuous = true`)** (`+48,000%` retribusi, `t = 279,893`, `d = 2,693`; `+124,411%` pengucilan pedagang kecil, `t = 45.540,125 > 1000`, `d = 438,210 > 50`). Sesuai `SIM-08`, pelanggaran `|t| > 1000` dan `|d| > 50` menandai `H2` sebagai `hampa`.
- **H3 (`H3_POL2_RotationFriction`)**: **HAMPA (`passed = false`, `vacuous = true`)** (`+95,220%` utilisasi lapak, `t = 2.226,569 > 1000`, `d = 21,425`; `+523,157%` gangguan persiapan, `t = 297,212`, `d = 2,860`). Sesuai `SIM-08`, pelanggaran `|t_a| > 1000` menandai `H3` sebagai `hampa`.
- **Interaksi (`POL_1 × POL_2`)**: `pol1_effect = 0,0000`, `pol2_effect = +0,2719`, `expected_additive = +0,2719`, `interaction_ratio = 0,0000`.
- **Plasebo**: `placebo_max_diff = 0.0` (identik bit).

## 7. Status Pencapaian 15 Kriteria & Hasil Hipotesis

| ID | Status | Bukti |
|---|---|---|
| C01_ExactDimensions | `tercapai` | `ent=1020`, `role=330`, `eco=30`, `sc=97200`, `steps=630`, `stages=165` |
| C02_RoleCoverage | `tercapai` | `audit_unused_roles=0`, `audit_min_entities_per_role=3` |
| C03_AllPairsBitmap | `tercapai` | `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0` |
| C04_ReferenceTrace | `tercapai` | `reference_trace_verified=true` (`trace_sentinel.csv`) |
| C05_IndependentLedgers | `tercapai` | `max_abs_slot_residual=0`, `max_abs_customer_residual=0`, `max_abs_permit_residual=0` |
| C06_FiniteBounds | `tercapai` | `0` nilai non-finit pada seluruh `97.200` skenario |
| C07_HandFixtures | `tercapai` | `hand_fixtures_verified=true` (lubang `missing_pairs=1` & sensitivitas) |
| C08_EcosystemDistinct | `tercapai` | `distinct_ecosystems=30/30` |
| C09_DeterminismParity | `tercapai` | `run1_hash == run2_hash == 2cc89da14ecdc9c5`, parity `1/2/4/8` & `-O0/-O2` (`15982d767da4b5e3`) |
| C10_OutputVolumes | `tercapai` | `svg=6600`, `types=6`, `manifest_entries=105500` (`>= 105470`, arsip `manifest.txt.gz`) |
| C11_NoConstantColumns | `tercapai` | `constant_columns=0` |
| C12_AntiVacuous | `hampa` | `8/8` tuas hidup, `loop_allocs=0`; `vacuous_flags=2` (`H2` `t_b=45540,13`, `d_b=438,21`; `H3` `t_a=2226,57`) sesuai `SIM-08` |
| C13_CRNAndHypotheses | `hampa` | `H1=true`, `H2=false (vacuous=true)`, `H3=false (vacuous=true)`, `placebo_diff=0` |
| C14_ArchiveAndSchema | `tercapai` | `spec_lock_hash=520c85b5...`, skema `SIM-06` lengkap |
| C15_ScopePortabilityDocs | `tercapai` | `logical_lines=3000`, `36` butir teori, `0` peringatan `-Wall -Wextra -Wpedantic` |

## 8. Verifikasi Artefak, Determinisme, & Skala

- `bundle_svgs.py verify 018l`: `{'set': '018l', 'status': 'OK', 'files': 6600, 'mismatch': 0, 'missing_on_disk': 0, 'missing_in_archive': 0}`.
- `merge_scenarios.py verify 018l`: `{'session': '018l', 'status': 'OK', 'rows': 97200, 'sample_mismatch': 0}`.
- Benchmark `small` (`--workers 8`): `104 ms`, `99 ms`, `98 ms` (median `99 ms`, MAD `1 ms`).
- Skala worker (`90` skenario): `1` worker `319 ms`, `2` worker `170 ms`, `4` worker `95 ms`, `8` worker `82 ms`.

## 9. Landasan Teori (36 Butir)

1. **Alokasi Sumber Daya Terbatas (*Stall Slot Allocation*)**: Penjatahan kapasitas lapak diskret di bawah kendala izin dan ukuran lorong (`AllocateStallSlots`).
2. **Mekanisme Undian vs Kecocokan Lokasi**: Undian acak (`POL_1_LotterySlots`) meratakan akses namun menurunkan kesesuaian jenis dagangan dengan zona ramai (`location_match_quality`).
3. **Rotasi Shift Lapak (*Time-Sharing Slots*)**: Penggiliran pemakaian lapak (`POL_2_ShiftRotation`) menaikkan utilisasi harian dengan biaya friksi persiapan dan pembongkaran (`setup_disruption_unit`).
4. **Hukum Kelangkaan & Antrean Pelanggan**: Interaksi panjang antrean penelusuran dengan kapasitas lapak yang melayani di `TurnOverCustomers`.
5. **Kedatangan Pelanggan Poisson**: Pembangkitan arus pejalan kaki per klaster lewat `SamplePoisson` (`src/rng.cpp`).
6. **Sebaran Masa Berlaku Izin Weibull**: Pemodelan peluruhan masa berlaku izin pedagang dengan laju bahaya non-konstan via `SampleWeibull`.
7. **Peluang Pembelian Beta**: Pemodelan rasio konversi pelanggan menelusur menjadi pembeli menggunakan `SampleBetaApprox`.
8. **Lonjakan Lalu Lintas Gamma**: Representasi variasi berekor kanan pada festival dan kerumunan klaster melalui `SampleGammaApprox`.
9. **Ekonomi Penegakan Hukum (*Deterrence & Compliance*)**: Peningkatan intensitas patroli (`POL_3`) menekan pelanggaran izin sekaligus memicu keluarnya pedagang marjinal (`vendor_exit_unit`).
10. **Penetapan Harga Dinamis & Eksklusi**: Kenaikan retribusi (`POL_4`) menaikkan pendapatan pasar sambil menyingkirkan pedagang kecil (`small_vendor_exclusion_ratio`).
11. **Mitigasi Cuaca (*Rain Canopies*)**: Kanopi (`POL_5`) menjaga konversi pembelian saat hujan dengan mengorbankan sebagian ruang lapak.
12. **Perpanjangan Jam Pasar Malam**: Penambahan jam operasional (`POL_6`) meningkatkan arus kedatangan pelanggan (`cluster_foot_mult`).
13. **Dukungan Asosiasi Pedagang**: Bantuan kolektif (`POL_7`) meningkatkan perpanjangan izin dan kepatuhan parsial.
14. **Kesenjangan Keadilan Pendapatan**: Pengukuran dispersi pendapatan antar-klaster lorong melalui `revenue_equity_gap_ratio`.
15. **Konservasi Lapak (`slot-unit`)**: Akuntansi tertutup antara lapak kosong awal, pelepasan, alokasi, penarikan, dan sisa akhir.
16. **Konservasi Pelanggan (`customer-unit`)**: Akuntansi tertutup antara penelusur awal, kedatangan, pembelian, kepergian, dan penelusur akhir.
17. **Konservasi Izin (`permit-unit`)**: Akuntansi tertutup antara izin aktif awal, penerbitan, kedaluwarsa, pencabutan, dan sisa akhir.
18. **Graf Pasar Eksplisit**: Pemodelan topologi lorong (`MarketLaneEdge`) dan tingkat layanan di `Registry::Build`.
19. **Struktur Data *Structure of Arrays* (SoA)**: Penyimpanan atribut entitas (`EntitySoA`) berurutan di memori untuk efisiensi cache.
20. **Evaluasi Pasangan Berarah Lengkap**: Pemindaian seluruh `1.039.380` pasangan `(i,j)` dengan alasan domain (`EvaluateAllPairs`).
21. **Audit Bitmap & Uji Lubang**: Deteksi otomatis pasangan terlewat (`missing_pairs=1`) dan larangan pasangan-diri (`self_pairs=0`) di `VerifyHandFixtures`.
22. **Nol Alokasi Hot-Loop (`loop_allocs = 0`)**: Verifikasi langsung via override `operator new` di `tests/selftest.cpp`.
23. **PRNG Xoshiro256++ & SplitMix64**: Generator acak deterministik mandiri tanpa `<random>` di `src/rng.cpp`.
24. **Hash FNV-1a 64-bit**: Verifikasi integritas byte CSV dan SVG tanpa pustaka kriptografi luar (`Fnv1a`).
25. **Common Random Numbers (CRN)**: Penguncian benih per sel dasar skenario (`CrnSeed`) lintas sembilan kebijakan.
26. **Uji-t Berpasangan & Cohen's d**: Evaluasi signifikansi dan ukuran efek berpasangan pada `EvaluateHypotheses`.
27. **Uji Plasebo Kontrol Negatif**: Verifikasi kesamaan bit jalur label-nol terhadap `POL_0_Control` (`placebo_max_diff = 0`).
28. **Paralelisme `std::thread` Deterministik**: Pembagian blok skenario statis dan penggabungan terurut di `RunParallel`.
29. **Determinisme Lintas Level Optimasi (`-ffp-contract=off`)**: Penonaktifan kontraksi FMA agar hasil `-O0` dan `-O2` identik bit.
30. **Gangguan Majemuk (*Compound Shock*)**: Simulasi serentak kerumunan festival dan hujan deras (`D9_CompoundCrowdRain`).
31. **Hukum Little pada Antrean Pasar**: Keterkaitan antara jumlah pelanggan menelusur, laju kedatangan, dan waktu telusur rata-rata.
32. **Eksternalitas Kerumunan (*Congestion Effect*)**: Penurunan proporsi terlayani ketika kedatangan melampaui kapasitas lapak aktif.
33. **Sensitivitas Atribut Pasangan**: Verifikasi bahwa perubahan atribut entitas mengubah `pair_flux_index`.
34. **Katalog Zona & Protokol Keselamatan**: Validasi deterministik zona pasar, jadwal grosir, dan rute patroli di `VerifyAgoraCatalogs`.
35. **Kompresi Arsip Deterministik**: Penggunaan `gzip -n -9` dan `tar` deterministik (`mtime=0`).
36. **Pemformatan Angka Deterministik**: Penggunaan `snprintf` terkendali di `FormatDouble` untuk konsistensi lintas platform.

## 10. Deviasi & Batas Model

- **Status `hampa` (`C12_AntiVacuous` & `C13_CRNAndHypotheses`)**: Uji `H2` (`t_b = 45.540,13`, `d_b = 438,21`) dan `H3` (`t_a = 2.226,57`) memicu ambang `SIM-08` (`|t| > 1000` / `|d| > 50`), sehingga generator `results.json` menandai `C12` dan `C13` sebagai `hampa` (`13/15` `tercapai`, `2/15` `hampa`). Dilaporkan jujur sesuai `UMM-03`.
- **Arsip manifest terkompresi**: `manifest.txt` (`105.500` entri nyata) dikompresi menjadi `manifest.txt.gz` (`323 KB`) sesuai `UMM-06`.
- **Batas model**: Seluruh entitas, aturan, dan hasil merupakan simulasi sintetis dan tidak dapat digunakan sebagai kebijakan tata kota atau penegakan hukum nyata.

## 11. Checklist Kepatuhan Standar

- [x] `UMM-01`..`UMM-12`: Identitas standar, pelaporan jujur, tanpa atribusi, dan dokumen 11 bagian terpenuhi.
- [x] `SIM-01`..`SIM-17`: Skala `11e15` (`1020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan/skenario, `630` tick, `165` tahap, `6.600` SVG `6` jenis, `105.500` entri manifest di `manifest.txt.gz`, `3.000` baris logis, `36` teori) terpenuhi; `C12` & `C13` berstatus `hampa` sesuai `SIM-08`.
- [x] `CPP-01`..`CPP-07` & `SLB-01`..`SLB-07`: `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off` bersih (`0` peringatan), grep `_distribution|std::fma|random_device` kosong, `loop_allocs = 0`, paritas `-O0/-O2/1..8 worker//tmp` identik, dan `1` `int main(` di `tests/selftest.cpp` terpenuhi.
