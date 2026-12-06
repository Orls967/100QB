# SPEC.md — Meguri (`day018a`, Konsep S19, Skala `11e15`, Go 1.22+)

**Judul Proyek:** Meguri: Federasi Berbagi Sepeda dan Skuter serta Penyeimbangan Armada Sintetis  
**Kode Konsep:** S19 (Berbagi sepeda dan skuter, penyeimbangan)  
**Lingkup Sintetis:** Seluruh entitas, parameter, distribusi, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data empiris, penilaian keselamatan, nasihat operasional, atau panduan operasi berbagi kendaraan dunia nyata.

---

## 1. Dimensi Terkunci (Skala `11e15`)

| Besaran | Nilai |
|---|---:|
| Entitas (`ENT_0000`–`ENT_1019`) | 1.020 |
| Peran kanonis (`22` keluarga × `15`) | 330 |
| Ekosistem (`34` entitas/ekosistem) | 30 |
| Skenario faktorial (`10 × 9 × 5 × 4 × 6 × 9`) | 97.200 |
| Pasangan berarah per skenario (`1020 × 1019`) | 1.039.380 |
| Langkah waktu (`tick` abstrak, 3 siklus × 210) | 630 |
| Tahap (`S001`–`S165`, kelompok `A`–`H`) | 165 |
| Kriteria a priori | 15 |

---

## 2. Mekanisme Inti (Fungsi Go 1.22+ Nyata)

1. `demand.GenerateImbalancedDemand` (`internal/demand/demand.go`): membangkitkan kedatangan permintaan (`Poisson`), durasi (`LogNormal`), jenis kendaraan (`Categorical`), bias pengembalian antar dok (turun bukit, komuter, acara), kehilangan akibat harga (`POL_1`/`POL_8`), pelanggaran parkir, dan jarak jalan (`POL_5`).
2. `rebalance.DispatchRebalancingTrucks` (`internal/rebalance/rebalance.go`): mengirim truk pemindah dari dok surplus ke dok defisit berdasarkan `PriorityScore` (`RULE_0`–`RULE_5`), kapasitas truk (`CAP_0`–`CAP_3`), jarak rute, dan waktu tempuh; mendukung pengiriman proaktif (`POL_2`/`POL_8`) dan berbagi kru dengan van tukar baterai (`POL_3`).
3. `battery.ChargeAndSwapBatteries` (`internal/battery/battery.go`): menghitung pengurasan baterai per perjalanan dan kehilangan menganggur, menarik kendaraan kehabisan baterai ke antrean pemulihan (`withdrawn`), dan memulihkan kendaraan melalui lemari pengisi (`ChargingCabinets`) serta van tukar baterai (`POL_3`).
4. `pairs.EvaluateAllPairs` (`internal/pairs/pairs.go`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, menggunakan buffer `WorkerScratch` pra-alokasi (`loop_allocs == 0`), bitmap kunjungan, atribut kedua entitas, graf ekosistem eksplisit (`EcoGraph`), dan derau deterministik hash `(i, j, skenario)`. Pasangan tanpa jalur proses tetap dievaluasi dengan label `no_process_route`.

---

## 3. Unit Akuntansi & Tiga Neraca Independen

Unit diskret sintetis: `vehicle-unit`, `demand-unit`, `charge-unit`, dan `tick` abstrak.

1. **Neraca Permintaan** (`docks.DockState.DemandLedgerResidual`):
   `initial_waiting_demand_unit + arrived_demand_unit = served_demand_unit + lost_demand_unit + final_waiting_demand_unit` (residu wajib `0`).
2. **Neraca Kendaraan Tersedia** (`docks.DockState.VehicleLedgerResidual`):
   `initial_available_vehicle_unit + returned_vehicle_unit + restored_vehicle_unit + internal_in = rented_vehicle_unit + withdrawn_vehicle_unit + internal_out + final_available_vehicle_unit` (transfer truk `sum(internal_in) == sum(internal_out)`, residu sistem wajib `0`).
3. **Neraca Baterai** (`battery.BatteryState.BatteryLedgerResidual`):
   `initial_battery_charge_unit + charged_charge_unit = ride_discharge_charge_unit + idle_loss_charge_unit + final_battery_charge_unit` (residu wajib `0`).

---

## 4. Ekosistem & Graf Operasional Eksplisit

30 ekosistem (`34` entitas/ekosistem): `CampusDocks`, `StationDocks`, `RiversideDocks`, `HillDocks`, `RebalancingTrucks`, `ChargingCabinets`, `BatterySwapVans`, `ScooterZones`, `BikeLanes`, `DemandHotspots`, `CommuterCorridors`, `TouristLoops`, `NightEconomyZones`, `ParkingCorrals`, `GeofenceDesks`, `RepairWorkshops`, `FleetMonitors`, `PricingDesks`, `RebalancingDispatchers`, `WeatherStations`, `EventVenues`, `TransitInterchanges`, `SafetyPatrols`, `UserSupportDesks`, `PromotionCampaigns`, `WarehouseDepots`, `RoutePlanners`, `TheftWatchers`, `CityPermits`, `LostAndFoundDesks`.

Graf `EcoGraph` menghubungkan `HillDocks` → `CampusDocks`/`StationDocks`/`RiversideDocks` (`downhill_flow`), antar-dok klaster (`shared_corridor`), `WarehouseDepots`/`RebalancingTrucks` → dok (`rebalancing_route`), `ChargingCabinets`/`BatterySwapVans` → dok (`charging_dependency`), dan `EventVenues`/`TransitInterchanges` → dok (`event_cluster`); sisanya dicatat sebagai `no_process_route`.

---

## 5. Grid Skenario (`97.200` Skenario)

- **9 Rezim Arus (`FLOW_0`–`FLOW_8`):** `FlowBalancedLow` ($\lambda=3.2$), `FlowBalancedHigh` ($\lambda=7.2$), `FlowDownhillDominant` (`HillDocks` $\lambda=8.8$, `returnBias=0.45`), `FlowMorningOneWay`, `FlowCommuterReversal`, `FlowEventSpikeShort`, `FlowRightTailSurge`, `FlowWeekendTourist`, `FlowClusterCorrelated`.
- **5 Rezim Cuaca (`WEATHER_0`–`WEATHER_4`):** `WeatherClearStable` (`1.02, 1.00`), `WeatherLightRain` (`0.88, 1.08`), `WeatherHeavyRainBurst` (`0.62, 1.24` saat burst), `WeatherProlongedHeat` (`0.90, 1.18`), `WeatherClusterAlternating`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):** pengali kapasitas dok sintetis `{0.78, 1.00, 1.24, 1.50}`, kapasitas truk `{6, 9, 12, 15}` unit, dan pengisian `{8, 12, 16, 20}` unit.
- **6 Aturan Operasi (`RULE_0`–`RULE_5`):** `DemandFirst`, `BalanceFirst`, `BatteryFirst`, `CostFirst`, `CoverageFirst`, `AdaptiveRoute` dengan fungsi `PriorityScore` berbeda bentuk.
- **10 Profil Gangguan (`D0`–`D9`):** `D0_Nominal`, `D1_EventCrowdCluster` (tick `210..240`, klaster 0, `2.15×`), `D2_TruckShortage` (tick `100..140`, truk=1), `D3_ChargingOutage` (tick `160..200`, kapasitas pengisi `0.5×`), `D4_RainBurst` (tick `180..230`, `0.65×` permintaan, `1.28×` baterai), `D5_HillImbalance` (tick `210..420`, `1.75×` arus bukit), `D6_GeofenceRestriction` (tick `150..180`, `0.72×` klaster 1–2), `D7_TheftWave` (tick `240..270`, penarikan dok klaster 2), `D8_TransitDisruptionSpillover` (tick `120..160`, `1.90×` stasiun), `D9_CompoundEventRainTruck` (tick `300..340`).
- **9 Kebijakan (`POL_0`–`POL_8`):** `POL_0` kontrol, `POL_1` harga dinamis, `POL_2` penyeimbangan proaktif, `POL_3` van tukar baterai (berbagi kru dengan truk), `POL_4` perluasan dok titik panas, `POL_5` korral geofence, `POL_6` prioritas e-bike bukit, `POL_7` kredit pengguna, `POL_8` kombinasi `POL_1 + POL_2` beranggaran bersama.

---

## 6. Hipotesis A Priori, Falsifier, Interaksi, dan Plasebo

1. `H1_POL2_ProactiveRebalancing`: pada `D1`, `POL_2` menurunkan `lost_demand_unit` ≥ 5% dan menaikkan `truck_distance_unit` ≥ 3% vs `POL_0`. Falsifier: salah satu arah atau ambang gagal.
2. `H2_POL1_PricingTradeoff`: `POL_1` menurunkan `dock_imbalance_ratio` ≥ 5% dan menaikkan `price_induced_loss_unit` ≥ 3% vs `POL_0`. Falsifier: salah satu syarat gagal.
3. `H3_POL5_CorralAccess`: pada `D5`, `POL_5` menurunkan `parking_violation_unit` ≥ 5% dan menaikkan `average_walk_distance_unit` ≥ 3% vs `POL_0`. Falsifier: salah satu syarat gagal.
4. **Interaksi `POL_2 × POL_3`:** truk pemindah dan van tukar baterai berbagi kapasitas pengiriman (`maxTrucks--` saat `POL_3` aktif), diukur lewat `InteractionGap`.
5. **Kontrol Negatif Plasebo:** jalur label-nol memakai aliran PRNG identik dengan `POL_0` (identik bit demi bit pada seed sama).

---

## 7. Metrik & 15 Kriteria

Metrik: `served_demand_unit`, `lost_demand_unit`, `dock_imbalance_ratio`, `empty_dock_tick`, `full_dock_tick`, `truck_distance_unit`, `battery_depleted_vehicle_unit`, `charge_energy_unit`, `parking_violation_unit`, `average_walk_distance_unit`, `price_induced_loss_unit`, `median_recovery_tick`, `pair_interaction_score`.  
Kriteria `C01`–`C15` dievaluasi dengan status sah (`tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`).
