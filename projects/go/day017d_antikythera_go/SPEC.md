# SPEC — Antikythera (`day017d`, S16)

**Status:** Locked (dikunci sebelum full run; SHA-256 dicatat di `results.json` dan dokumen penjelasan)
**Konsep:** S16 — Pusat data; pendinginan dan jadwal komputasi; beban kerja, suhu, tarif listrik, dan migrasi beban.
**Bahasa:** Go 1.22+ (stdlib murni, nol dependensi eksternal).

## 1. Lingkup Sintetis & Unit Akuntansi
Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis untuk simulasi federasi pusat data; bukan data empiris, penilaian kapasitas, nasihat keuangan, atau panduan operasi pusat data dunia nyata. Tidak ada konstanta empiris atau kutipan literatur yang diklaim sebagai data terverifikasi; seluruh skala parameter merupakan asumsi sintetis.

- **Unit diskret:** `job-unit` (pekerjaan komputasi diskret), `heat-unit` (panas termal diskret), `credit-unit` (anggaran/biaya kredit listrik diskret).
- **Waktu:** `tick` (langkah abstrak, bukan jam kalender). Horizon simulasi = `630` tick (`3` siklus operasi sintetis × `210` tick/siklus).
- **Suhu & daya:** unit abstrak sintetis (`temp-unit`, `power-unit`).

## 2. Dimensi Terkunci (`11e15`)
- **Entitas:** `1.020` (`ENT_0000`–`ENT_1019`)
- **Peran kanonis:** `330` (`22` keluarga × `15` peran, `RL000`–`RL329`), setiap peran dipakai minimal `3` entitas (`30` peran pertama dipakai `4×`, `300` peran sisanya dipakai `3×`).
- **Ekosistem:** `30`, masing-masing `34` entitas (`30 × 34 = 1.020`).
  - 4 ekosistem awal terkunci: `HyperscaleHalls`, `EdgeRooms`, `ColdAisles`, `BackupPower`.
  - 26 ekosistem tambahan: `ChillerPlants`, `CoolingTowers`, `RackRows`, `ImmersionTanks`, `AirHandlers`, `HotAisleContainments`, `ThermalStorageTanks`, `PowerDistributionUnits`, `UPSBanks`, `GridInterconnects`, `TariffDesks`, `WorkloadSchedulers`, `BatchQueues`, `LatencySensitiveServices`, `MigrationLinks`, `StorageArrays`, `NetworkSpines`, `MaintenanceCrews`, `TemperatureSensors`, `EnergyAuditors`, `CapacityPlanners`, `WaterSupplyLines`, `HeatReuseLoops`, `FirmwareRollouts`, `ColocationTenants`, `IncidentDesks`.
- **Skenario:** `97.200` (`10` gangguan × `9` rezim beban × `5` rezim tarif × `4` kelas kapasitas × `6` aturan operasi × `9` kebijakan).
- **Pasangan berarah per skenario:** `1.039.380` (`1020 × 1019`).
- **Tahap:** `165` (`S001`–`S165`), kelompok `A`–`H`.
- **Kriteria a priori:** `15`.
- **Output:** `>= 6.555` SVG valid (`<= 15.360` byte, `>= 6` jenis grafik, seluruh hash unik), `>= 105.470` entri manifest logis, `>= 2.775` baris logika Go.

## 3. Graf Operasional Eksplisit
Simulasi menggunakan graf operasional deterministik antar-klaster (`10` klaster hall/fasilitas, indeks `0..9`) dan antar-peran ekosistem:
1. `GridInterconnects` / `BackupPower` → `PowerDistributionUnits` / `UPSBanks` → `HyperscaleHalls` / `EdgeRooms` (`power_path`).
2. `ChillerPlants` / `CoolingTowers` / `ThermalStorageTanks` → `ColdAisles` / `AirHandlers` / `ImmersionTanks` → `HyperscaleHalls` / `RackRows` (`heat_path`).
3. `WorkloadSchedulers` → `BatchQueues` / `LatencySensitiveServices` → `HyperscaleHalls` / `EdgeRooms` (`schedule_dependency`).
4. `MigrationLinks` / `NetworkSpines` menghubungkan `HyperscaleHalls` dan `EdgeRooms` antar-klaster bertetangga `c -> (c+1)%10` dan `(c+2)%10` (`migration_link`).
5. `TariffDesks` / `EnergyAuditors` ↔ `GridInterconnects` / `WorkloadSchedulers` (`tariff_window`).
6. Pasangan tanpa jalur proses langsung tetap dievaluasi di `EvaluateAllPairs` dengan alasan `no_process_route`.

## 4. Tiga Neraca Independen (Residu Wajib Nol)
Seluruh komponen dihitung dari prosesnya sendiri dalam bilangan bulat `int64` (unit diskret):
1. **Neraca Beban Kerja (`job-unit`):**
   `initial_queued_job_unit + arrived_job_unit = completed_job_unit + dropped_job_unit + final_queued_job_unit`
   (Migrasi antar-klaster adalah transfer internal dan tidak dihitung ganda sebagai kedatangan/penyelesaian sistem.)
2. **Neraca Panas (`heat-unit`):**
   `initial_thermal_store_unit + generated_heat_unit = removed_heat_unit + dissipated_heat_unit + final_thermal_store_unit`
3. **Neraca Energi & Kredit Biaya (`credit-unit`):**
   `initial_energy_budget_credit_unit + budget_inflow_credit_unit = compute_energy_cost_credit_unit + cooling_energy_cost_credit_unit + backup_energy_cost_credit_unit + final_energy_budget_credit_unit`

## 5. Empat Mekanisme Inti (SIM-14)
1. `DispatchWorkloadsByCapacity` (`internal/workload`): menghitung kedatangan beban (Poisson + burst/korrelasi klaster), pemisahan kelas (kategorikal latensi-sensitif vs batch), durasi (log-normal), prioritas menurut `RULE_0`–`RULE_5`, penggeseran batch (`POL_1`), migrasi lintas-hall (`POL_3`), penjadwalan prediktif (`POL_6`), serta pembuangan (`dropped`) saat antrean melebihi batas.
2. `RemoveHeatThroughCooling` (`internal/cooling`): menghitung pembangkitan panas dari beban selesai/aktif dan suhu lingkungan, kenaikan suhu hall, pembuangan panas oleh `ChillerPlants` dan `ColdAisles` dengan lag dan `ThermalStorageTanks` (`POL_4`), setpoint (`POL_2`), loop pemulihan panas (`POL_7`), serta throttling termal saat suhu melampaui ambang.
3. `SettleEnergyCostByTariff` (`internal/power`, `internal/tariff`): menghitung tarif waktu-guna (`TARIFF_0`–`TARIFF_4`), biaya komputasi dan pendinginan, pemakaian `BackupPower` (`POL_5` & `D5`) yang dibatasi lantai cadangan minimum (`reserve_floor = 120` unit), serta penyelesaian saldo anggaran kredit.
4. `EvaluateAllPairs` (`internal/pairs`): mengevaluasi `1.039.380` pasangan berarah `(i, j)`, `i != j` menggunakan bitmap `1020×1020` pra-alokasi per worker (`0` alokasi di hot loop), atribut entitas kedua arah, rute graf operasional eksplisit, dan derau deterministik `PairHash(scID, i, j)` dengan pelindung anti-FMA `MulNoFMA`/`AddMulNoFMA`.

## 6. Grid Skenario (97.200 Skenario)
- **9 Rezim Beban (`LOAD_0`–`LOAD_8`):**
  `LOAD_0_LowSteady` (Poisson `λ=18`), `LOAD_1_HighSteady` (Poisson `λ=36`), `LOAD_2_DailyBatchWave` (gelombang sinus siklus 210 tick), `LOAD_3_ShortSpikes` (pulsa singkat periodik), `LOAD_4_RightTailBurst` (ekor kanan log-normal), `LOAD_5_LatencyDominant` (`72%` sensitif latensi), `LOAD_6_BatchDominant` (`75%` batch), `LOAD_7_DelayedPulse` (pulsa bergeser fase +35 tick), `LOAD_8_ClusterCorrelated` (beban terkonsentrasi di klaster `0..2`).
- **5 Rezim Tarif (`TARIFF_0`–`TARIFF_4`):**
  `TARIFF_0_Flat` (`10` cr), `TARIFF_1_TwoTier` (`7`/`16` cr), `TARIFF_2_ThreeTier` (`6`/`11`/`19` cr), `TARIFF_3_ShortSpike` (dasar `9` cr + lonjakan `28` cr), `TARIFF_4_ClusterFluct` (tarif berosilasi berbeda fase per klaster).
- **4 Kelas Kapasitas (`CAP_0`–`CAP_3`):**
  `CAP_0_Tight` (`compute=40, cool=36, tank=180`), `CAP_1_Balanced` (`compute=54, cool=50, tank=260`), `CAP_2_Buffered` (`compute=68, cool=64, tank=360`), `CAP_3_Headroom` (`compute=84, cool=80, tank=480`).
- **6 Aturan Operasi (`RULE_0`–`RULE_5`):**
  `RULE_0_LatencyFirst`, `RULE_1_CostFirst`, `RULE_2_CoolingFirst`, `RULE_3_ReliabilityFirst`, `RULE_4_ThermalAwareMigration`, `RULE_5_AdaptiveBudgetQueue` — masing-masing mengubah bobot fungsi skor prioritas antrean, migrasi, dan throttling.
- **10 Profil Gangguan (`D0`–`D9`):**
  `D0_Nominal`, `D1_HeatWaveCluster` (+14 temp-unit selama 30 tick di klaster `0..3`), `D2_ChillerOutage` (kapasitas cooling `-38%` selama 40 tick), `D3_TariffSpike` (tarif `×2.1` selama 1 siklus = 210 tick), `D4_WorkloadBurst` (`+55%` kedatangan selama 50 tick), `D5_GridOutageBackupDraw` (jaringan padam, draw cadangan selama 30 tick), `D6_MigrationLinkDegraded` (kapasitas link `-30%`), `D7_SensorDrift` (bias sensor `+6`/`-6` pada kelompok `4..7`), `D8_MaintenanceWindowClash` (kapasitas hall `-25%` selama 1 siklus), `D9_CompoundHeatTariffOutage` (gelombang panas + lonjakan tarif + gangguan chiller bersamaan).

## 7. Sembilan Kebijakan (`POL_0`–`POL_8`) & Hipotesis
- `POL_0_Control`: baseline tanpa intervensi.
- `POL_1_BatchTariffShift`: geser beban batch ke jendela tarif murah (menurunkan biaya energi, menaikkan `job_wait_tick` & penumpukan antrean).
- `POL_2_RaiseCoolingSetpoint`: naikkan setpoint pendinginan (menurunkan `cooling_energy_unit`, menaikkan `thermal_throttle_tick` saat beban/suhu tinggi).
- `POL_3_HotHallMigration`: migrasi beban dari hall panas (menurunkan `peak_hall_temperature_unit` hall asal, menaikkan `migration_link_utilization_ratio` & latensi).
- `POL_4_ThermalPreCooling`: pra-pendinginan memakai `ThermalStorageTanks` (memindahkan cooling ke waktu murah, rebound saat tangki habis).
- `POL_5_BackupPeakShaving`: pangkas puncak tarif dengan `BackupPower` (menurunkan `energy_cost_credit_unit`, menipiskan `backup_reserve_unit`).
- `POL_6_PredictiveHorizon`: penjadwalan prediktif cakrawala panjang (mengurangi throttling, menambah overhead & risiko prakiraan basi).
- `POL_7_HeatReuseLoop`: loop pemulihan panas (memulihkan sebagian panas buangan, mengikat aliran pendinginan).
- `POL_8_ShiftPlusPreCool`: paket `POL_1 + POL_4` dengan kapasitas tangki dan jendela murah bersama.

**Hipotesis & Falsifier:**
- `H1_POL2_SetpointTradeoff`: pada `D1`, `POL_2` menurunkan `cooling_energy_unit >= 5%` dan menaikkan `thermal_throttle_tick >= 3%` vs `POL_0`. Falsifier: salah satu arah/ambang gagal.
- `H2_POL3_MigrationRelief`: `POL_3` menurunkan `peak_hall_temperature_unit` asal `>= 5%` dan menaikkan `migration_link_utilization_ratio >= 3%` vs `POL_0`. Falsifier: salah satu syarat gagal.
- `H3_POL5_PeakShavingReserve`: pada `D3`, `POL_5` menurunkan `energy_cost_credit_unit >= 5%` dan menurunkan `backup_reserve_unit >= 3%` vs `POL_0`. Falsifier: salah satu arah/ambang gagal.
- **Interaksi:** `POL_1 × POL_4` diuji terhadap `energy_cost_credit_unit` (`POL_8 - POL_1 - POL_4 + POL_0`).
- **Kontrol Negatif Plasebo:** label kebijakan diacak pada aliran PRNG identik dengan `POL_0`; selftest memastikan identik bit-demi-bit pada jalur label-nol, dan run penuh melaporkan t-stat & signifikansi (`SE >= 1e-6`, klaim signifikan `>= 3 SE`, hampa bila `|t| > 1e3` atau `|d| > 50`).
