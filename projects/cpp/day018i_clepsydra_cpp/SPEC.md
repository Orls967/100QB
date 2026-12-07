# SPEC: Clepsydra (`day018i_clepsydra_cpp`) — S26 Desalinasi dan Daur Ulang Air

## 1. Lingkup Sintetis & Pembeda Domain
Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis; bukan data teknik, nasihat pengelolaan air, atau panduan instalasi desalinasi dunia nyata.

Pembeda tegas dari pembanding:
- **vs Hydria (`day016e_hydria_go`)**: Hydria memodelkan pembangkitan energi pasang surut dan gelombang serta integrasi jaringan listrik laut; Clepsydra memodelkan **tiga kopling** air–energi (desalinasi memakan energi), air–brine (produksi dibatasi outfall/evaporator), dan air–permintaan musiman (tangki pulau menyerap puncak pariwisata/pertanian/industri).
- **vs Waterschap (`day018g_waterschap_rs`)**: Waterschap memodelkan transportasi sedimen sungai dan pengerukan; Clepsydra memodelkan rantai membran RO, daur ulang air limbah, jadwal energi terbarukan/jaringan/baterai, dan brine.
- **vs Antikythera (`day017d_antikythera_go`)**: Antikythera memodelkan pendinginan pusat data dan jadwal komputasi; Clepsydra memodelkan pasokan air tawar pulau.

## 2. Dimensi Terkunci (`11e15`)
- Entitas: `1.020` (`ENT_0000`–`ENT_1019`)
- Peran kanonis: `330` (`22` keluarga × `15`), setiap peran dipakai minimal `3` entitas
- Ekosistem: `30`, masing-masing `34` entitas (`SeaPlants`, `ReuseLoops`, `IslandTanks`, `IndustrialUse`, ditambah 26 komponen sintetis)
- Klaster deterministik: `10` klaster (`C0`–`C9`) ditetapkan dari graf ekosistem (bukan hash)
- Langkah waktu: `630` tick (3 musim permintaan sintetis: `0..210`, `210..420`, `420..630`)
- Tahap wajib: `165` (`S001`–`S165`)
- Pasangan berarah per skenario: `1.039.380` (`1020 × 1019`)
- Skenario: `97.200` (`10` gangguan × `9` permintaan × `5` energi × `4` kapasitas × `6` aturan × `9` kebijakan)
- Output: `>= 6.555` SVG valid XML (`<= 15.360` byte, `>= 6` jenis grafik, hash unik), manifest logis `>= 105.470`, baris logika C++ `>= 2.775`, butir teori `>= 35`.

## 3. Unit Akuntansi & Tiga Neraca Independen
Unit diskret sintetis (`int64_t`): `water-unit`, `energy-unit`, `brine-unit`, `tick`.

1. **Neraca air** (`water-unit`):
   `initial_stored_water_unit + desalinated_water_unit + recycled_water_unit == delivered_water_unit + leakage_water_unit + final_stored_water_unit`
2. **Neraca energi** (`energy-unit`):
   `initial_energy_reserve_unit + renewable_energy_unit + grid_energy_unit == consumed_energy_unit + curtailed_energy_unit + final_energy_reserve_unit`
3. **Neraca brine** (`brine-unit`):
   `initial_brine_stock_unit + produced_brine_unit == discharged_brine_unit + processed_brine_unit + final_brine_stock_unit`

Seluruh komponen dihitung independen dari prosesnya masing-masing dengan residu `0`.

## 4. Mekanisme Inti (`SIM-14`) & Nama Fungsi C++20 Nyata
1. `clepsydra::ProduceAndStoreWater` (`src/desal.cpp`): menghitung rasio pemulihan membran (Beta), efek fouling (`D4`), pemeliharaan preventif (`POL_6`), produksi air desalinasi dan brine, serta produksi air daur ulang (`POL_2`, terganggu oleh `D8`) dengan biaya energi pengolahan.
2. `clepsydra::ScheduleEnergyAndBrine` (`src/energy.cpp` & `src/brine.cpp`): mencocokkan energi surya/angin dengan beban produksi, menutup defisit via baterai dan jaringan (dipengaruhi `D3`, `D5`, `POL_3`), membuang kelebihan (`curtailed_energy_unit`), serta membuang brine dalam batas outfall (`D6`) atau mengolah brine (`POL_4`) dengan energi tambahan.
3. `clepsydra::AllocateSeasonalDemand` (`src/demand.cpp`): menghitung permintaan musiman (Gamma) untuk zona rumah tangga, hotel, pertanian, dan industri, menerapkan tarif berjenjang (`POL_5`), pasokan darurat tanker (`POL_7`), kebocoran jaringan (`D7`, `POL_1`), dan mengalokasikan air dari tangki sesuai aturan `RULE_0`–`RULE_5`.
4. `clepsydra::EvaluateAllPairs` (`src/pairs.cpp`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i,j)` (`i != j`) menggunakan struct-of-arrays, atribut kedua entitas, derau deterministik hash `(i,j,scenario_id)`, alasan domain (`shared_main`, `energy_link`, `brine_link`, `reuse_loop`, `tariff_dependency`, `no_process_route`), dan bitmap `1020^2` bit pra-alokasi (`loop_allocs == 0`).

## 5. Grid Skenario (97.200) & Kebijakan (`POL_0`–`POL_8`)
- **9 Rezim Permintaan (`DEMAND_0`–`DEMAND_8`)**: `LowSteady`, `MedSteady`, `TourismSeasonal`, `BimodalPeaks`, `ShortHolidayPulse`, `RightTailSpike`, `AgriSeasonal`, `IndustrialStepped`, `ClusterCorrelated`.
- **5 Rezim Energi (`ENERGY_0`–`ENERGY_4`)**: `CheapGrid`, `ExpensiveGrid`, `SolarDiurnal`, `SolarWindFluct`, `ClusterCorrelated`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `(desal_cap, tank_cap, outfall_cap, battery_cap, reuse_cap)`:
  - `CAP_0`: `(140, 900, 110, 220, 45)`
  - `CAP_1`: `(195, 1300, 155, 310, 68)`
  - `CAP_2`: `(260, 1800, 205, 420, 95)`
  - `CAP_3`: `(340, 2400, 270, 560, 130)`
- **6 Aturan Operasi (`RULE_0`–`RULE_5`)**: `ShortageFirst`, `EnergyCostFirst`, `BrineLimitFirst`, `ReuseFirst`, `TierPriority`, `AdaptiveDispatch` (masing-masing dengan bentuk fungsi skor berbeda).
- **10 Profil Gangguan (`D0`–`D9`)**:
  - `D0_Nominal`: tanpa gangguan.
  - `D1_TourismPeak`: permintaan hotel & rumah tangga `+95%` pada klaster `C2` selama `50` tick (`t=150..200`).
  - `D2_DroughtRainFail`: tangkapan hujan & akuifer turun `60%` selama 1 musim (`t=210..420`).
  - `D3_EnergyPriceSpike`: harga energi jaringan `×2.4` selama `40` tick (`t=100..140`).
  - `D4_MembraneFouling`: pemulihan membran turun `28%` selama 1 musim (`t=210..420`).
  - `D5_PowerOutage`: pasokan energi klaster `C1` turun `70%` selama `30` tick (`t=300..330`).
  - `D6_BrineOutfallLimit`: batas outfall turun `45%` selama 1 musim (`t=420..630`).
  - `D7_PipeBurst`: kebocoran pipa utama melonjak `+18%` selama `45` tick (`t=250..295`).
  - `D8_QualityEvent`: jalur daur ulang ditutup selama `40` tick (`t=360..400`).
  - `D9_CompoundPeakOutage`: `D1` (`t=150..200`) + `D5` (`t=165..195`).
- **9 Kebijakan (`POL_0`–`POL_8`)** (semuanya hidup):
  - `POL_0`: kontrol baseline.
  - `POL_1`: penyangga tangki `+45%`, menaikkan kebocoran penyimpanan `+1.5%`.
  - `POL_2`: perluasan daur ulang (`reuse_cap ×2.1`, target daur ulang naik), menurunkan desalinasi dan brine tetapi menaikkan `treatment_energy_unit`.
  - `POL_3`: penjadwalan mengikuti energi terbarukan (menunda produksi saat tarif jaringan tinggi), menurunkan `energy_cost_unit` tetapi menaikkan `unmet_demand_unit`.
  - `POL_4`: pengolahan brine (`evap_cap ×2.5`), menurunkan pelanggaran outfall tetapi menambah konsumsi energi.
  - `POL_5`: tarif berjenjang saat puncak, menurunkan `peak_demand_unit` tetapi menaikkan `equity_gap_ratio`.
  - `POL_6`: perawatan membran preventif berkala, menaikkan pemulihan jangka panjang tetapi menurunkan produksi saat perawatan.
  - `POL_7`: kapal tanker darurat saat defisit tangki, meredakan kekurangan dengan biaya tinggi.
  - `POL_8`: paket `POL_1 + POL_2` dengan anggaran bersama.

## 6. Hipotesis Terkunci, Falsifier, Interaksi, & Plasebo
1. `H1_POL2_ReuseEnergy` (pada `D1_TourismPeak`, `POL_2` vs `POL_0`):
   - `desalinated_water_unit` turun `>= 5%` DAN `treatment_energy_unit` naik `>= 3%`.
2. `H2_POL3_RenewableMismatch` (seluruh skenario, `POL_3` vs `POL_0`):
   - `energy_cost_unit` turun `>= 5%` DAN `unmet_demand_unit` naik `>= 3%`.
3. `H3_POL5_TariffEquity` (pada `D1_TourismPeak`, `POL_5` vs `POL_0`):
   - `peak_demand_unit` turun `>= 5%` DAN `equity_gap_ratio` naik `>= 3%`.
4. Interaksi `POL_1 × POL_2` (via `POL_8`) dan plasebo jalur label-nol identik bit-demi-bit dengan kontrol.
