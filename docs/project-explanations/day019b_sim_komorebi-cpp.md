# Day 19b — Komorebi (`day019b_komorebi_cpp`)

**Komorebi: Federasi Jaringan Pengisian Kendaraan Listrik Sintetis** (Konsep `S31`, Skala `11e15`, C++20 tanpa pustaka eksternal).

## 1. Ringkasan Eksekutif & Lingkup Sintetis

- **FAKTA:** Proyek berada di [projects/cpp/day019b_komorebi_cpp](../../projects/cpp/day019b_komorebi_cpp/README.md) dan dieksekusi penuh pada `97.200` skenario (`10 × 9 × 5 × 4 × 6 × 9`) dengan `1.020` entitas, `330` peran, `30` ekosistem, `630` tick, dan `165` tahap (`S001`–`S165`).
- **FAKTA:** Seluruh `15/15` kriteria pada [results.json](../../outputs/day019b/results.json) berstatus `tercapai` (`0` flag `hampa`, `0` kolom konstan, residu seluruh neraca = `0`).
- **ASUMSI:** Seluruh entitas, kendaraan, energi, jam pengisi, distribusi permintaan/jaringan, dan 9 kebijakan adalah model sintetis abstrak (`vehicle-unit`, `energy-unit`, `charger-hour-unit`, `tick` abstrak); bukan data jaringan listrik, bukan tarif nyata, dan bukan panduan penempatan dunia nyata.
- **BATAS MODEL:** Tidak menyebut nama operator, produsen, atau jaringan pengisian sungguhan.

## 2. Pembedaan Konsep `S31` & Pencarian Duplikasi

- **FAKTA:** Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` untuk `EV charging`, `charging network`, `peak load`, `charger siting`, `HighwayHubs`, `CityDepots`, `HomeChargers`, dan `FleetYards` menghasilkan `0` kecocokan.
- **FAKTA:** Berbeda dari `day018l` (*Agora*: pasar terbuka, lapak, izin, pelanggan), `day018i` (*Clepsydra*: desalinasi dan daur ulang air), dan `day017e` (*Taxis*: jadwal kereta dan rotasi rangkaian), **Komorebi (`S31`)** memodelkan **tiga kendala saling bergantung**: (1) antrean kendaraan pada pengisi terbatas, (2) beban puncak yang dibatasi daya penyulang/gardu, serta (3) penempatan pengisi yang memicu jam menganggur di luar jam puncak atau akibat tidak datang (`no-show`).

## 3. Arsitektur Graf, Registry, & 30 Ekosistem

- **FAKTA:** `Registry::Build` di `src/registry.cpp` membangkitkan `330` peran kanonis (`22 × 15`) dan `1.020` entitas (`ENT_0000`–`ENT_1019`, `34` entitas per ekosistem) pada `10` klaster lokasi deterministik (`C0`–`C9`), dengan cakupan minimum `3` entitas per peran.
- **FAKTA:** Empat ekosistem awal terkunci (`HighwayHubs`, `CityDepots`, `HomeChargers`, `FleetYards`) dilengkapi `26` ekosistem pendukung (`FastChargers`, `SlowChargers`, `BatterySwapStations`, `SubstationFeeders`, `SolarCanopies`, `GridStorage`, `TariffDesks`, `ParkingLots`, `RestAreas`, `TruckStops`, `TaxiPools`, `BusDepots`, `DeliveryFleets`, `RideShareHubs`, `ApartmentGarages`, `WorkplaceChargers`, `MallChargers`, `RouteApps`, `PaymentGateways`, `MaintenanceCrews`, `PermitOffices`, `UtilityOperators`, `WeatherSensors`, `PriceSignals`, `FundingPrograms`, `TrafficCounters`) di `src/chargers.cpp`.
- **FAKTA:** `EvaluateAllPairs` di `src/pairs.cpp` memakai struktur SoA (`PairScratch`) dan bitmap `u64` pra-alokasi untuk mengaudit `1.039.380` pasangan berarah/skenario (`loop_allocs = 0`, `missing_pairs = 0`, `self_pairs = 0`).

## 4. Mekanisme Inti & Tiga Neraca Independen

- **FAKTA:** Tiga neraca konservasi independen terverifikasi `max_ledger_residual = 0` pada seluruh `97.200` skenario:
  1. **Neraca kendaraan (`VehicleLedger`):** `initial_waiting + arriving = charged + balked + final_waiting` (transfer internal tidak dihitung ganda).
  2. **Neraca energi (`EnergyLedger`):** `initial_available + supplied = delivered + curtailed + final_available`.
  3. **Neraca jam pengisi (`ChargerHourLedger`):** `initial_free + opened = used + idle_lost + final_free`.
- **FAKTA:** Mekanisme inti berjalan tiap tick selama `630` tick (`3 × 210`): `AssignVehiclesToChargers` (`src/queueing.cpp`), `ScheduleChargingLoad` (`src/gridload.cpp`), `PlaceAndExpandChargers` (`src/siting.cpp`), dan `EvaluateAllPairs` (`src/pairs.cpp`).

## 5. Grid Skenario, Gangguan, & Sembilan Kebijakan

- **FAKTA:** Grid `97.200` skenario menggabungkan `10` gangguan (`D0_Nominal`–`D9_CompoundHolidayHeat`), `9` rezim permintaan (`DEM_0`–`DEM_8`), `5` rezim jaringan (`GRID_0`–`GRID_4`), `4` kapasitas (`CAP_0`–`CAP_3`), `6` aturan operasi (`FirstCome`, `ShortestWait`, `LoadAware`, `FairShare`, `FleetPriority`, `AdaptivePricing`), dan `9` kebijakan (`POL_0`–`POL_8`).
- **HASIL:** Seluruh `8` tuas kebijakan (`POL_1`–`POL_8`) aktif dan berbeda substantif terhadap kontrol `POL_0`.

## 6. Hasil Utama, Hipotesis `H1`–`H3`, Interaksi, & Plasebo

- **HASIL (`H1_POL2_PeakFlexWait` — didukung):** Pada `D2_HeatWave`, `POL_2` menurunkan `peak_load_unit` sebesar `17,95%` (`t_a = 45,34`, `d_a = 1,38`) dan menaikkan `flexible_wait_tick` sebesar `22,30%` (`t_b = 33,86`, `d_b = 1,03`, `se_min = 0,0169`).
- **HASIL (`H2_POL5_ReservationNoShow` — didukung):** `POL_5` menurunkan `queue_wait_tick` sebesar `43,22%` (`t_a = 149,86`, `d_a = 1,44`) dan menaikkan `no_show_idle_charger_hour_unit` sebesar `103,36%` (`t_b = 156,96`, `d_b = 1,51`, `se_min = 0,0287`).
- **HASIL (`H3_POL4_HighwayIdle` — didukung):** `POL_4` menurunkan `highway_wait_tick` sebesar `97,33%` (`t_a = 125,78`, `d_a = 1,21`) dan menaikkan `offpeak_idle_charger_hour_unit` sebesar `186,91%` (`t_b = 237,68`, `d_b = 2,29`, `se_min = 0,0252`).
- **HASIL:** Interaksi `POL_1 × POL_2` menghasilkan `peak_load_non_additivity = 8,259722` (manfaat gabungan sedikit lebih kecil daripada jumlah pengurangan tunggal karena keduanya menggeser puncak beban yang sama). Kontrol plasebo identik bit-demi-bit (`bit_identical_to_control_zero_label = true`) pada jalur label-nol.

## 7. Audit 15 Kriteria & Determinisme

| Kriteria | Status | Nilai / Catatan Terukur |
|---|---|---|
| `C01_DimensionsExact` | `tercapai` | 1.020 entitas, 330 peran, 165 tahap, 97.200 skenario |
| `C02_RoleCoverageAndAssignment` | `tercapai` | `min_entitas_per_peran = 3` |
| `C03_AllPairsAudit` | `tercapai` | `1.039.380` pasangan/skenario, `missing_pairs = 0`, `self_pairs = 0` |
| `C04_ReferenceTraceValid` | `tercapai` | `ref_rows = 630`, `sentinel_rows = 180` |
| `C05_IndependentLedgersZeroResidual` | `tercapai` | `max_residual = 0` |
| `C06_FiniteAndBoundedMetrics` | `tercapai` | `non_finite = 0` |
| `C07_HandComputedFixtures` | `tercapai` | `hand_fixtures_ok = true` |
| `C08_EcosystemControlSubstantiveDiff` | `tercapai` | 30 ekosistem benchmark kontrol berbeda substantif |
| `C09_DeterminismAndWorkerParity` | `tercapai` | `run1_hash == run2_hash == 941acfd431ebbb53`, paritas `1/2/4/8` = `5a3bb54a4f0fa9df` |
| `C10_Tier11e15Volumes` | `tercapai` | `svg = 6.600` (6 jenis, `max_b = 851`), `manifest_entries = 105.500` |
| `C11_NoConstantMetricColumns` | `tercapai` | `constant_columns = 0` |
| `C12_AntiVacuousAudit` | `tercapai` | `0 flag hampa` |
| `C13_CRNAndHypotheses` | `tercapai` | 9 kebijakan CRN, `hyp_didukung = 3/3` |
| `C14_ArchiveAndSpecLockIntegrity` | `tercapai` | `archive_verified = true`, `spec_lock_hash` SHA-256 64 hex cocok |
| `C15_CppPortabilityAndTheory` | `tercapai` | `logic_lines_non_catalog = 2.780`, 0 peringatan, `-O0 == -O2` |

- **FAKTA:** `spec_lock_hash = 2cbf9030d2d5c0b8b8715b373a7fc756f7b1b10a19cd6afee54cc6d1b92595eb`, `det_csv_fnv1a = 941acfd431ebbb53`, `run1_hash = 941acfd431ebbb53`, `det_svg_fnv1a = e839f31bed5db330`, `small_csv_fnv1a = 5a3bb54a4f0fa9df` (identik antara `-O0` dan `-O2`).

## 8. Volume Output, Arsip, & Komputasi

- **FAKTA:** Full run dengan `8` worker (`Apple clang 16.0.0`, `arm64`) selesai dalam `64.912 ms` (`64,91 detik`).
- **FAKTA:** Arsip terverifikasi bit-demi-bit: `scenarios_all.csv.gz` (`5,1 MB`, `97.200` baris, `sample_mismatch = 0`), `svgs_all.tar.gz` (`313 KB`, `6.600` SVG, sebaran ukuran `334 / 412 / 851 B`, `6.600` hash unik), `manifest.txt.gz` (`254 KB`, `105.500` entri logis nyata), dan `traces/trace_sentinel.csv.gz` (`4,5 KB`).
- **FAKTA:** Penghitungan baris kode C++: `logic_lines_total = 2.780`, `logic_lines_catalog = 0`, `logic_lines_non_catalog = 2.780`, `total_lines = 3.203`.

## 9. Landasan Teori & Pemetaan ke Fungsi Nyata (`36` Butir Unik)

Ringkasan pelaporan teori: `theory_items_total = 36`, `theory_items_unique = 36`.

1. **Konservasi Antrean Kendaraan:** `VehicleLedger::Residual` di `include/queueing.hpp` memastikan antrean awal plus kedatangan tepat sama dengan terisi, batal, dan antrean akhir.
2. **Konservasi Energi Gardu:** `EnergyLedger::Residual` di `include/gridload.hpp` memisahkan energi tersalurkan dari energi terpangkas (`curtailed_energy_unit`).
3. **Konservasi Jam Pengisi:** `ChargerHourLedger::Residual` di `include/siting.hpp` memisahkan jam terpakai dari jam hilang menganggur.
4. **Transfer Internal Antar-Titik:** `AssignVehiclesToChargers` di `src/queueing.cpp` mencatat pengalihan internal pada `internal_transfer_vehicle_unit` agar tidak dihitung ganda.
5. **Pembatalan Responsif Harga (`POL_1`):** `AssignVehiclesToChargers` (`src/queueing.cpp`) menaikkan laju pembatalan saat `price_signal` tinggi pada rezim harga dinamis.
6. **Penundaan Fleksibel pada Smart Charging (`POL_2`):** Pembobotan `smart_defer = 0.86` di `AssignVehiclesToChargers` (`src/queueing.cpp`) menggeser beban fleksibel demi meredam puncak.
7. **Prioritas Armada (`POL_6`):** Porsi alokasi `fl_share = 0.46` di `AssignVehiclesToChargers` (`src/queueing.cpp`) memperpendek `fleet_wait_tick` sambil menggeser antrean lain.
8. **Subsidi Pengisi Rumah (`POL_7`):** Penurunan kedatangan publik di `AssignVehiclesToChargers` (`src/queueing.cpp`) disertai pelebaran `charging_access_gap_ratio`.
9. **Batas Daya Penyulang & Pemangkasan:** `ScheduleChargingLoad` di `src/gridload.cpp` memangkas energi yang melampaui `feeder_cap`.
10. **Penyanggaan Baterai Penyimpanan (`POL_3` & `POL_8`):** `storage_absorb` di `ScheduleChargingLoad` (`src/gridload.cpp`) menyerap kelebihan beban puncak untuk mengurangi pemangkasan.
11. **Dampak Gelombang Panas (`D2_HeatWave`):** Penggali `heat_surge = 1.35` di `ScheduleChargingLoad` (`src/gridload.cpp`) dan penurunan pasokan di `GridSupplyFactor` (`src/scenarios.cpp`) menekan margin gardu.
12. **Jam Hilang Tidak Datang (`POL_5`):** `PlaceAndExpandChargers` di `src/siting.cpp` membuka slot reservasi (`expand_mult = 1.18`) sekaligus menaikkan `no_show_idle_sum`.
13. **Jam Hilang Luar Puncak (`POL_4`):** Perluasan pengisi cepat jalan raya (`expand_mult = 1.28`) di `PlaceAndExpandChargers` (`src/siting.cpp`) menaikkan `offpeak_idle_sum` pada jam sepi.
14. **Gelombang Kerusakan Pengisi (`D4_ChargerFailureWave`):** Faktor `failure_wave = 0.70` di `PlaceAndExpandChargers` (`src/siting.cpp`) menurunkan jam pengisi terbuka selama satu musim.
15. **Enam Fungsi Prioritas Operasi:** `RulePriorityScore` di `src/scenarios.cpp` mendefinisikan formula terpisah untuk `FirstCome`, `ShortestWait`, `LoadAware`, `FairShare`, `FleetPriority`, dan `AdaptivePricing`.
16. **Kedatangan Poisson & Siklus Harian:** `Xoshiro256Pp::SamplePoisson` (`src/rng.cpp`) dan `ScenarioParams::ArrivalRate` (`src/scenarios.cpp`) memodelkan kedatangan stokastik dan pulsa liburan.
17. **Distribusi Gamma untuk Lama Pengisian:** `Xoshiro256Pp::SampleGamma` di `src/rng.cpp` memodelkan durasi pengisian pada `ComputeEcosystemBenchmark` (`src/chargers.cpp`).
18. **Distribusi Beta untuk Peluang Pembatalan:** `Xoshiro256Pp::SampleBeta` di `src/rng.cpp` memodelkan probabilitas pembatalan terikat `[0, 1]` pada `src/chargers.cpp`.
19. **Distribusi Weibull untuk Waktu Antar-Gangguan:** `Xoshiro256Pp::SampleWeibull` di `src/rng.cpp` menangkap keandalan perangkat keras pengisi pada `src/chargers.cpp`.
20. **Distribusi Kategorikal:** `Xoshiro256Pp::SampleCategorical` di `src/rng.cpp` menyediakan pengambilan sampel kelas kendaraan dan jenis pengisi.
21. **PRNG Deterministik `SplitMix64 -> xoshiro256++`:** `SplitMix64::NextU64` dan `Xoshiro256Pp::NextU64` di `src/rng.cpp` menjamin determinisme lintas compiler tanpa pustaka `<random>`.
22. **Kontrol Kontraksi FMA (`-ffp-contract=off`):** Pengaturan flag dan pemformatan `FmtF64_6` di `src/rng.cpp` menjaga kesamaan bit-demi-bit antara `-O0` dan `-O2`.
23. **Hashing FNV-1a 64-bit:** `Fnv1a64` di `src/rng.cpp` mengaudit byte CSV (`det_csv_fnv1a`) dan SVG (`det_svg_fnv1a`).
24. **Derau Pasangan Deterministik:** `HashPairNoise` di `src/rng.cpp` membuat interaksi `(i, j, skenario)` bergantung pada identitas kedua entitas dan skenario.
25. **Graf Pengisian Eksplisit:** `Registry::ClassifyRoute` di `src/registry.cpp` mengklasifikasikan pasangan ke `charger_route`, `load_link`, `siting_link`, `shared_feeder`, `capacity_conflict`, atau `no_process_route`.
26. **Statistik Klaster Deterministik:** `Registry::ComputeClusterStats` di `src/registry.cpp` mengagregasi kapasitas dan batas penyulang per klaster `C0`–`C9`.
27. **Audit Bitmap All-Pairs SoA:** `EvaluateAllPairs` di `src/pairs.cpp` mengaudit `1.039.380` pasangan berarah per skenario memakai `PairScratch` pra-alokasi.
28. **Verifikasi Nol Alokasi Hot-Loop:** Override `operator new` di `tests/selftest.cpp` membuktikan `loop_allocs == 0` selama `EvaluateAllPairs`.
29. **Uji Lubang & Sensitivitas All-Pairs:** Parameter `inject_hole = true` pada `EvaluateAllPairs` (`src/pairs.cpp`) memverifikasi deteksi `missing_pairs == 1`.
30. **Common Random Numbers (CRN) 9 Kebijakan:** `SummarizePolicies` dan `EvaluateHypotheses` di `src/stats.cpp` membandingkan `POL_1`–`POL_8` terhadap `POL_0` pada grid identik.
31. **Statistik Uji `t` Berpasangan & Cohen `d`:** `PairedTD` di `src/stats.cpp` menghitung `mean`, `SE`, `t`, dan `d` untuk menguji `H1`–`H3`.
32. **Audit Anti-Hampa (`SIM-08`):** `EvaluateHypotheses` di `src/stats.cpp` memeriksa `|t| > 1000`, `|d| > 50`, dan `SE < 1e-6`.
33. **Sensitivitas Kapasitas & Aturan:** `ComputeCapacitySensitivity` dan `ComputeRuleSensitivity` di `src/stats.cpp` mengaudit variasi respons antar level kapasitas dan aturan operasi.
34. **Kontrol Negatif Plasebo:** `RunScenarioCore` dengan `placebo_zero_label = true` di `src/model.cpp` memastikan hasil identik bit-demi-bit pada jalur label-nol.
35. **Paralelisme Statis `std::thread`:** `RunScenariosParallel` di `src/model.cpp` membagi skenario secara statis dan menggabungkan hasil terurut ID skenario.
36. **Evaluasi Kriteria Dinamis & Arsip:** `EvaluateCriteria` (`src/stats.cpp`) dan `WriteManifest` (`src/output.cpp`) menghitung status `C01`–`C15` secara dinamis dan mencatat `105.500` entri logis nyata.

## 10. Keragaman Kode & Uji Portabilitas

- **FAKTA:** `scripts/compare_sim_code.py` mencatat baris domain-spesifik sebesar **88,3%** terhadap `day018l_agora_cpp`, **90,0%** terhadap `day018i_clepsydra_cpp`, dan **88,7%** terhadap `day017e_taxis_cpp` (seluruhnya melampaui target 70%).
- **FAKTA:** Build `make` dan `make selftest` menghasilkan `0` peringatan di Apple clang `16.0.0`, `grep -rnE "_distribution|std::fma|random_device" src include` kosong, hash mode `small` identik antara `-O0` dan `-O2` (`5a3bb54a4f0fa9df`), dan salinan di `/tmp/komorebi_tmp_test` lulus `make selftest` serta `make small`.

## 11. Deviasi & Batas Model

1. **Trace Referensi Ringkas:** Karena trace penuh `1.039.380` pasangan melampaui batas `5 MB`, disimpan ringkasan `630` tick di `outputs/day019b/traces/trace_reference_summary.csv` dan trace sentinel terkompresi di `outputs/day019b/traces/trace_sentinel.csv.gz`.
2. **Non-additivitas Interaksi `POL_1 × POL_2`:** Nilai `peak_load_non_additivity = +8,259722` menunjukkan bahwa pengurangan beban puncak gabungan `POL_8` sedikit lebih kecil daripada penjumlahan pengurangan tunggal `POL_1 + POL_2`, yang mencerminkan tumpang tindih penggeseran beban puncak.
