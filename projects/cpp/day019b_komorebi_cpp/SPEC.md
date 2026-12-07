# SPEC — Komorebi (`day019b_komorebi_cpp`, Konsep S31, Skala `11e15`)

## 1. Lingkup Sintetis & Prinsip Akuntansi

Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil pada `Komorebi` adalah **asumsi model sintetis abstrak**; bukan data jaringan listrik, bukan tarif nyata, bukan kebijakan energi, dan bukan panduan penempatan dunia nyata. Tidak ada penyebutan operator, produsen, atau jaringan pengisian sungguhan.

Unit akuntansi diskret sintetis:
- `vehicle-unit`: satuan kendaraan listrik abstrak yang tiba, mengantre, mengisi, atau membatalkan (`balk`).
- `energy-unit`: satuan energi diskret dari penyulang, gardu, penyimpanan, dan surya kanopi.
- `charger-hour-unit`: satuan kapasitas jam pengisi di lokasi pengisian.
- `tick`: langkah waktu diskret abstrak (`630` tick dalam `3` musim permintaan @ `210` tick).

Tiga neraca konservasi independen (setiap komponen dihitung dari prosesnya sendiri, bukan residu):
1. **Neraca kendaraan:**
   `initial_waiting_vehicle_unit + arriving_vehicle_unit = charged_vehicle_unit + balked_vehicle_unit + final_waiting_vehicle_unit`
   (Pengalihan antar-titik internal federasi dicatat sebagai transfer internal dan tidak dihitung ganda sebagai kedatangan maupun pengisian sistem.)
2. **Neraca energi:**
   `initial_available_energy_unit + supplied_energy_unit = delivered_energy_unit + curtailed_energy_unit + final_available_energy_unit`
3. **Neraca jam pengisi:**
   `initial_free_charger_hour_unit + opened_charger_hour_unit = used_charger_hour_unit + idle_lost_charger_hour_unit + final_free_charger_hour_unit`

## 2. Dimensi Skala `11e15`

- **Entitas:** 1.020 (`ENT_0000`–`ENT_1019`), terbagi ke 10 klaster sintetis (`C0`–`C9`) secara deterministik.
- **Peran kanonis:** 330 (22 keluarga × 15 peran); setiap peran dipakai minimal 3 entitas.
- **Ekosistem:** 30 ekosistem tepat (masing-masing 34 entitas):
  `HighwayHubs`, `CityDepots`, `HomeChargers`, `FleetYards`, `FastChargers`, `SlowChargers`, `BatterySwapStations`, `SubstationFeeders`, `SolarCanopies`, `GridStorage`, `TariffDesks`, `ParkingLots`, `RestAreas`, `TruckStops`, `TaxiPools`, `BusDepots`, `DeliveryFleets`, `RideShareHubs`, `ApartmentGarages`, `WorkplaceChargers`, `MallChargers`, `RouteApps`, `PaymentGateways`, `MaintenanceCrews`, `PermitOffices`, `UtilityOperators`, `WeatherSensors`, `PriceSignals`, `FundingPrograms`, `TrafficCounters`.
- **Pasangan berarah per skenario:** 1.039.380 (`1020 × 1019`), tanpa self-pairs (`self_pairs == 0`, `missing_pairs == 0`).
- **Langkah waktu:** 630 tick (3 musim × 210 tick).
- **Tahap wajib:** 165 tahap (`S001`–`S165`) dalam 8 kelompok A–H.
- **Grid skenario:** `10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario.
- **Target output ramping:** `SVG >= 6.555` (`<= 15.360 B`, `>= 6` jenis grafik, seluruh hash unik), `manifest_entries >= 105.470`, `logic_lines_non_catalog >= 2.775`, `theory_items >= 35`.

## 3. Grid Skenario & Kebijakan

- **9 Rezim Permintaan (`DEM_0`–`DEM_8`):**
  - `DEM_0`: rendah stabil (Poisson `lambda=7.5` kendaraan/tick).
  - `DEM_1`: sedang stabil (Poisson `lambda=11.5`).
  - `DEM_2`: puncak harian (modulasi harian periodik `8.0..17.5`).
  - `DEM_3`: puncak akhir pekan (siklus 7-tick dengan puncak 2 tick `+45%`).
  - `DEM_4`: pulsa liburan pendek (pulsa 30 tick dengan `2.1x` laju dasar).
  - `DEM_5`: lonjakan berekor kanan (fraksi kendaraan besar & fleksibilitas rendah lebih tinggi).
  - `DEM_6`: pola malam (puncak pengisian malam untuk depo & rumah).
  - `DEM_7`: pergeseran musim (gradien naik antar musim 1→2→3).
  - `DEM_8`: permintaan berkorelasi pada klaster lokasi `C0`–`C2` (`1.9x` konsentrasi).
- **5 Rezim Pasokan Jaringan (`GRID_0`–`GRID_4`):**
  - `GRID_0`: pasokan stabil longgar (`1.28x` batas daya gardu).
  - `GRID_1`: pasokan stabil ketat (`0.96x`).
  - `GRID_2`: berfluktuasi harian (variasi surya & beban latar).
  - `GRID_3`: gangguan berekor panjang (gamma ekor panjang pada headroom gardu).
  - `GRID_4`: gangguan berkorelasi pada klaster gardu `C0`–`C2` (`0.72x`).
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):**
  - Pengali sintetis gabungan untuk pengisi, daya gardu, dan penyimpanan: `CAP_0 = 0.78`, `CAP_1 = 0.94`, `CAP_2 = 1.12`, `CAP_3 = 1.30`.
- **6 Aturan Operasi (`RULE_0`–`RULE_5`):**
  - `RULE_0_FirstCome`, `RULE_1_ShortestWait`, `RULE_2_LoadAware`, `RULE_3_FairShare`, `RULE_4_FleetPriority`, `RULE_5_AdaptivePricing` (masing-masing fungsi prioritas berbeda bentuk).
- **10 Profil Gangguan (`D0`–`D9`, asumsi sintetis):**
  - `D0_Nominal`: tanpa gangguan tambahan.
  - `D1_HolidayRush`: arus liburan membanjiri titik jalan raya (`+85%`) selama 50 tick (`120..170`).
  - `D2_HeatWave`: gelombang panas menaikkan beban puncak (`+35%`) dan menurunkan daya gardu (`-28%`) selama 40 tick (`180..220`).
  - `D3_SubstationOutage`: satu gardu padam (`-40%` pasokan klaster) selama 40 tick (`210..250`).
  - `D4_ChargerFailureWave`: `30%` pengisi cepat rusak serentak selama 1 musim (`210..420`).
  - `D5_TariffSpike`: harga energi melonjak (`+65%`) selama 1 musim (`210..420`).
  - `D6_StormOutage`: badai memutus penyulang pada satu klaster selama 30 tick (`300..330`).
  - `D7_FleetSurge`: armada kembali ke depo serentak selama 30 tick (`360..390`).
  - `D8_SolarDrop`: produksi surya turun `55%` selama 1 musim (`210..420`).
  - `D9_CompoundHolidayHeat`: gabungan `D1` dan `D2`.
- **9 Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0`: kontrol baseline.
  - `POL_1`: harga dinamis menurut beban (meredam puncak, menaikkan pembatalan `balk`).
  - `POL_2`: penjadwalan pengisian pintar (menurunkan `peak_load_unit`, memperpanjang `flexible_wait_tick`).
  - `POL_3`: penyimpanan baterai di titik utama (menurunkan pemangkasan & puncak, menaikkan biaya & jam hilang penyimpanan).
  - `POL_4`: perluasan pengisi cepat di jalan raya (memperpendek `highway_wait_tick`, menaikkan `offpeak_idle_charger_hour_unit`).
  - `POL_5`: sistem reservasi (menurunkan `queue_wait_tick`, menaikkan `no_show_idle_charger_hour_unit`).
  - `POL_6`: jalur prioritas armada (memperpendek `fleet_wait_tick`, memperpanjang tunggu kendaraan pribadi).
  - `POL_7`: subsidi pengisi rumah (menurunkan permintaan publik dengan manfaat tidak merata).
  - `POL_8`: paket `POL_2 + POL_3` dengan anggaran bersama (tidak dipaksakan terbaik).

## 4. Mekanisme Inti (C++20)

1. `AssignVehiclesToChargers` (`src/queueing.cpp`): penempatan kendaraan ke pengisi, transfer internal, serta pembatalan (`balk`).
2. `ScheduleChargingLoad` (`src/gridload.cpp`): penjadwalan beban terhadap batas gardu, pemangkasan energi (`curtail`), dan penyanggaan baterai/surya.
3. `PlaceAndExpandChargers` (`src/siting.cpp`): pembukaan/perluasan jam pengisi dan pencatatan jam menganggur (`no-show` & `off-peak`).
4. `EvaluateAllPairs` (`src/pairs.cpp`): audit `1.039.380` pasangan berarah `(i, j)`, `i != j`, mencatat alasan (`charger_route`, `load_link`, `siting_link`, `shared_feeder`, `capacity_conflict`, `no_process_route`) dan bitmap.

## 5. Hipotesis Terkunci, Falsifier, & 15 Kriteria A Priori

- `H1_POL2_PeakFlexWait`: pada `D2_HeatWave`, `POL_2` menurunkan `peak_load_unit` minimal `5%` dan menaikkan `flexible_wait_tick` minimal `3%` dibanding `POL_0` (`|t| >= 3.0`, `SE >= 1e-6`, tidak `hampa`). Falsifier: salah satu arah atau ambang gagal.
- `H2_POL5_ReservationNoShow`: `POL_5` menurunkan `queue_wait_tick` minimal `5%` dan menaikkan `no_show_idle_charger_hour_unit` minimal `3%` dibanding `POL_0` (`|t| >= 3.0`, tidak `hampa`). Falsifier: salah satu syarat gagal.
- `H3_POL4_HighwayIdle`: `POL_4` menurunkan `highway_wait_tick` minimal `5%` dan menaikkan `offpeak_idle_charger_hour_unit` minimal `3%` dibanding `POL_0` (`|t| >= 3.0`, tidak `hampa`). Falsifier: salah satu arah atau ambang gagal.
- Uji interaksi `POL_1 × POL_2` pada penggeseran beban dan kontrol negatif plasebo (identik bit-demi-bit pada seed sama di jalur label-nol).

15 Kriteria (`C01`–`C15`) dievaluasi dinamis oleh `EvaluateCriteria` di `src/stats.cpp` tanpa hardcode status:
`C01_DimensionsExact`, `C02_RoleCoverageAndAssignment`, `C03_AllPairsAudit`, `C04_ReferenceTraceValid`, `C05_IndependentLedgersZeroResidual`, `C06_FiniteAndBoundedMetrics`, `C07_HandComputedFixtures`, `C08_EcosystemControlSubstantiveDiff`, `C09_DeterminismAndWorkerParity`, `C10_Tier11e15Volumes`, `C11_NoConstantMetricColumns`, `C12_AntiVacuousAudit`, `C13_CRNAndHypotheses`, `C14_ArchiveAndSpecLockIntegrity`, `C15_CppPortabilityAndTheory`.
