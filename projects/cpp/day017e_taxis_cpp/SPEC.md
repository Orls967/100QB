# SPEC — Taxis (`day017e`, S18)

**Status:** Locked (dikunci sebelum full run; SHA-256 penuh dicatat di `results.json` dan dokumen penjelasan)
**Konsep:** S18 — Jadwal kereta dan rotasi rangkaian; kapasitas jalur, rangkaian cadangan, dan keterlambatan menular.
**Bahasa:** C++20 (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, pustaka standar + `std::thread`).

## 1. Lingkup Sintetis & Unit Akuntansi
Seluruh entitas, kapasitas jalur, rangkaian, kru, distribusi permintaan/keterlambatan, kebijakan, dan hasil merupakan asumsi model sintetis untuk federasi jadwal kereta; bukan data operasional, penilaian keselamatan, atau panduan penjadwalan dunia nyata.

- **Unit diskret:** `load-unit` (muatan penumpang & barang), `trainset-unit` (rangkaian laik-operasi), `delay-tick-unit` (keterlambatan diskret).
- **Waktu:** `tick` (langkah abstrak, bukan menit kalender). Horizon simulasi = `630` tick (`3` siklus × `210` tick/siklus).

## 2. Dimensi Terkunci (`11e15`)
- **Entitas:** `1.020` (`ENT_0000`–`ENT_1019`)
- **Peran kanonis:** `330` (`22` keluarga × `15` peran, `RL000`–`RL329`), setiap peran dipakai minimal `3` entitas.
- **Ekosistem:** `30`, masing-masing `34` entitas (`30 × 34 = 1.020`).
  - 4 ekosistem awal terkunci: `CommuterLines`, `FreightLines`, `DepotYards`, `StationHubs`.
  - 26 komponen tambahan: `TrackSegments`, `JunctionSwitches`, `PlatformTracks`, `SignalBlocks`, `TrainsetPools`, `SpareTrainsets`, `MaintenanceBays`, `CrewRosters`, `RelievingCrews`, `TimetableDesks`, `DispatchCenters`, `PassengerFlows`, `FreightTerminals`, `TurnbackSidings`, `PowerSections`, `WeatherSensors`, `LevelCrossings`, `InterchangeCorridors`, `DelayLedgers`, `ReplacementBuses`, `CleaningYards`, `InspectionPits`, `ShuntingYards`, `TicketGates`, `PlatformStaff`, `IncidentTeams`.
- **Skenario:** `97.200` (`10` gangguan × `9` permintaan × `5` keterlambatan × `4` kapasitas × `6` aturan × `9` kebijakan).
- **Pasangan berarah per skenario:** `1.039.380` (`1020 × 1019`).
- **Tahap:** `165` (`S001`–`S165`), kelompok `A`–`H`.
- **Kriteria a priori:** `15`.
- **Output:** `>= 6.555` SVG valid (`<= 15.360` byte, `>= 6` jenis grafik, seluruh hash unik), `>= 105.470` entri manifest logis, `>= 2.775` baris logika C++20.

## 3. Graf Operasional Eksplisit
Graf operasional deterministik (`src/registry.cpp`) menghubungkan `10` klaster operasi dan `30` ekosistem:
1. `CommuterLines`/`FreightLines`/`FreightTerminals` → `TrackSegments`/`JunctionSwitches`/`SignalBlocks`/`PowerSections`/`LevelCrossings` → `StationHubs`/`PlatformTracks`/`TurnbackSidings` (`shared_slot`).
2. `TrainsetPools`/`SpareTrainsets` ↔ `DepotYards`/`MaintenanceBays`/`CleaningYards`/`InspectionPits`/`ShuntingYards` ↔ `CommuterLines`/`FreightLines` (`trainset_rotation`).
3. `CrewRosters`/`RelievingCrews` ↔ `CommuterLines`/`FreightLines`/`DepotYards`/`StationHubs` (`crew_dependency`).
4. `StationHubs`/`InterchangeCorridors`/`PassengerFlows` ↔ `CommuterLines`/`ReplacementBuses`/`TicketGates`/`PlatformStaff` (`passenger_connection`).
5. `TimetableDesks`/`DispatchCenters`/`DelayLedgers`/`WeatherSensors`/`IncidentTeams` ↔ `CommuterLines`/`FreightLines`/`StationHubs`/`SignalBlocks` (`delay_contagion`).
6. Pasangan tanpa jalur proses langsung tetap dievaluasi di `evaluate_all_pairs` sebagai `no_process_route`.

## 4. Tiga Neraca Independen (Residu Wajib Nol)
Seluruh komponen dihitung dalam `int64_t` di `run_scenario` (`src/model.cpp`):
1. **Neraca Muatan (`load-unit`):**
   `initial_waiting_load_unit + arrived_load_unit = carried_load_unit + abandoned_load_unit + final_waiting_load_unit`
2. **Neraca Rangkaian Laik-Operasi (`trainset-unit`):**
   `initial_serviceable_trainset_unit + restored_trainset_unit = failed_trainset_unit + withdrawn_for_maintenance_unit + final_serviceable_trainset_unit`
3. **Neraca Keterlambatan (`delay-tick-unit`):**
   `initial_delay_tick_unit + primary_delay_tick_unit + propagated_delay_tick_unit = absorbed_delay_tick_unit + recovered_delay_tick_unit + final_delay_tick_unit`

## 5. Empat Mekanisme Inti (SIM-14)
1. `allocate_track_slots` (`src/slots.cpp`): alokasi slot segmen/wesel/peron menurut `RULE_0`–`RULE_5`, bottleneck rangkaian/kru, penyangga `POL_2`, prioritas ekspres `POL_4`, jendela barang `POL_6`, serta putar-balik pendek `POL_7`.
2. `rotate_trainsets` & `rotate_crews` (`src/rolling.cpp`, `src/crew.cpp`): kegagalan rangkaian (`D3`), penarikan bengkel (`D8`), penyebaran cadangan hub `POL_1`, kekurangan kru (`D5`/`D9`), dan kolam kru relief `POL_5`.
3. `propagate_delay_across_dependencies` (`src/delay.cpp`): keterlambatan primer `DELAY_0`–`DELAY_4` (log-normal), penularan lintas klaster/sumber daya, penahanan koneksi `POL_3`, penyerapan penyangga `POL_2`, dan pemulihan berlag.
4. `evaluate_all_pairs` (`src/pairs.cpp`): evaluasi `1.039.380` pasangan berarah menggunakan bitmap `1020×1020` pra-alokasi (`loop_allocs == 0`) dan `pair_hash(sc_id, i, j)`.

## 6. Grid Skenario (97.200 Skenario)
- **9 Rezim Permintaan (`DEMAND_0`–`DEMAND_8`):** `LowSteady` (`λ=20`), `HighSteady` (`λ=40`), `TwoPeakDaily` (sinus dua puncak), `ShortSpikes`, `RightTailBurst` (log-normal ekor kanan), `CommuterDominant` (`84%` komuter), `FreightDominant` (`30%` komuter), `DelayedPulse`, `ClusterCorrelated` (`λ=45` di klaster `0..2`).
- **5 Rezim Keterlambatan (`DELAY_0`–`DELAY_4`):** `NearZero`, `RareIndependent`, `CorridorClustered`, `CascadingLongRecov`, `FrequentSmallThinBuf`.
- **4 Kelas Kapasitas (`CAP_0`–`CAP_3`):** `Tight` (`38/11/14/180`), `Balanced` (`50/15/20/260`), `Buffered` (`62/19/28/360`), `Headroom` (`76/24/36/480`).
- **6 Aturan Operasi (`RULE_0`–`RULE_5`):** `OnTimeFirst`, `ThroughputFirst`, `ConnectionProtect`, `RollingStockFirst`, `CrewFirst`, `AdaptiveHold`.
- **10 Profil Gangguan (`D0`–`D9`):** `D0_Nominal`, `D1_SignalFailureCluster` (30 tick, `-38%` slot di klaster `0..3`), `D2_TrackSpeedRestriction` (40 tick, `-28%`), `D3_TrainsetBreakdown` (60 tick), `D4_PeakSurge` (50 tick, `+50%` permintaan), `D5_CrewShortage` (1 siklus, `-0.24` kru), `D6_JunctionBlockage` (30 tick, `-35%`), `D7_WeatherClosure` (40 tick, `-42%`), `D8_DepotMaintenanceBacklog` (1 siklus), `D9_CompoundSignalCrewPeak` (gabungan `D1+D5+D4`).

## 7. Sembilan Kebijakan (`POL_0`–`POL_8`) & Hipotesis
- `POL_0_Control`, `POL_1_HubSpareTrainsets`, `POL_2_ScheduleTimeBuffer`, `POL_3_HoldForConnections`, `POL_4_ExpressPriority`, `POL_5_ReliefCrewPool`, `POL_6_FreightSlotWindow`, `POL_7_ShortTurnAffected`, `POL_8_SparePlusRelief` (`POL_1 + POL_5`).
- **Hipotesis & Falsifier:**
  - `H1_POL2_BufferTradeoff`: pada `D1`, `POL_2` menurunkan `propagated_delay_tick_unit >= 5%` dan menurunkan `carried_load_unit >= 3%` vs `POL_0`.
  - `H2_POL3_HoldContagion`: `POL_3` menaikkan `connection_success_ratio >= 5%` dan menaikkan `propagated_delay_tick_unit >= 3%` vs `POL_0`.
  - `H3_POL7_ShortTurnStranding`: pada `D1`, `POL_7` menaikkan `carried_load_unit` sisi sehat `>= 5%` dan menaikkan `stranded_load_unit >= 3%` vs `POL_0`.
- **Interaksi:** `POL_1 × POL_5` diuji pada `propagated_delay_tick_unit`.
- **Plasebo:** aliran PRNG identik kontrol pada jalur label-nol (`SE >= 1e-6`, hampa bila `|t| > 1e3` atau `|d| > 50`).
