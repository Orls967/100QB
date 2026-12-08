# SPEC.md — Cloaca (`day020c`, Konsep S36, Skala `11e15`, C11)

**Judul Proyek:** Cloaca: Federasi Sanitasi Permukiman Informal Sintetis  
**Kode Konsep:** S36 (Sanitasi permukiman informal; jalur limbah, kapasitas septik, dan banjir)  
**Lingkup Sintetis:** Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data kesehatan masyarakat, sanitasi, hidrologi, kualitas air, atau kebijakan permukiman dunia nyata. Warga dan operator direpresentasikan sebagai kelompok abstrak tanpa kalibrasi empiris.

---

## 1. Dimensi Terkunci (Skala `11e15`)

| Besaran | Nilai Wajib |
|---|---:|
| Entitas (`ENT_0000`–`ENT_1019`) | 1.020 |
| Peran kanonis (`22` keluarga × `15` peran) | 330 |
| Ekosistem (`34` entitas per ekosistem) | 30 |
| Skenario faktorial (`10 × 9 × 5 × 4 × 6 × 9`) | 97.200 |
| Pasangan berarah per skenario (`1020 × 1019`) | 1.039.380 |
| Langkah waktu (`tick` abstrak, 3 siklus × 210) | 630 |
| Tahap (`S001`–`S165`, kelompok `A`–`H`) | 165 |
| Kriteria a priori | 15 |
| SVG valid (`>= 6` tipe grafik, `<= 15.360` B) | ≥ 6.555 |
| Entri manifest logis | ≥ 105.470 |
| Baris logika C non-katalog | ≥ 2.775 |
| Butir teori dokumen unik | ≥ 35 |

---

## 2. Mekanisme Inti (Fungsi C11 Nyata)

1. `accumulate_and_desludge_septic` (`src/septic.c`):
   Limbah rumah tangga (`LOAD_0`–`LOAD_8`, `Poisson`) terakumulasi di `SharedToilets` dan `PitLatrines`, dijadwalkan untuk penyedotan armada (`SepticFleets`, `VacuumCarts`, `ManualEmptiers`) menurut aturan prioritas (`RULE_0`–`RULE_5`), dan meluap sebagai `overflow_waste_unit` saat kapasitas tangki terlampaui (`D2_SepticBacklog`, `D5_FleetFuelShortage`, `D8_AlleyFloodCut`).
2. `route_drainage_and_flood` (`src/drainage.c`):
   Limpasan hujan (`RAIN_0`–`RAIN_4`) dan air kelabu dialirkan melalui `DrainChannels`, `StormCulverts`, `RetentionPonds`, dan `PumpStations` dengan akumulasi sumbatan (`Beta(alpha, beta)`) serta kerusakan pompa (`Weibull`); luapan banjir pada klaster rendah memicu kontaminasi pasokan air bersih (`D1_MonsoonDeluge`, `D3_DrainBlockage`, `D6_PumpFailure`, `D9_CompoundFloodContam`).
3. `allocate_water_and_crews` (`src/water.c`, `src/crews.c`):
   Air bersih didistribusikan ke `WaterKiosks`, `Standpipes`, dan `RainwaterCisterns` setelah dikurangi kehilangan akibat kontaminasi (`contaminated_lost_water_unit`), sementara slot kerja armada/regu (`crew-slot-unit`) dialokasikan ke panggilan sedot dan drainase (`Gamma` durasi pembersihan); slot tak terpakai dicatat sebagai `idle_lost_slot_unit` (`no_show_idle_slot_unit` dan `dryseason_idle_slot_unit`).
4. `evaluate_all_pairs` (`src/pairs.c`):
   Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, memakai tabel *struct-of-arrays* (`WorkerScratch`), bitmap kunjungan `1020 × 1020` bit (`loop_allocs == 0`), atribut kedua entitas, graf eksplisit `eco_graph`, dan derau deterministik `SplitMix64` `(i, j, scenario)`. Pasangan tanpa jalur proses dicatat sebagai `no_process_route`.

---

## 3. Unit Akuntansi & Tiga Neraca Independen

Unit diskret sintetis: `waste-unit`, `water-unit`, `crew-slot-unit`, dan `tick` abstrak. Semua komponen dihitung dari prosesnya sendiri (bukan residu) dan diuji beresidu nol:

1. **Neraca Limbah** (`waste_ledger_residual`):
   `initial_stored_waste_unit + generated_waste_unit = treated_waste_unit + overflow_waste_unit + final_stored_waste_unit`
   Pemindahan antar-stasiun transfer atau antar-armada adalah transfer internal tanpa hitung ganda.
2. **Neraca Air Bersih** (`water_ledger_residual`):
   `initial_water_stock_unit + supplied_water_unit = dispensed_water_unit + contaminated_lost_water_unit + final_water_stock_unit`
3. **Neraca Slot Kerja Armada/Regu** (`slot_ledger_residual`):
   `initial_free_slot_unit + opened_slot_unit = used_slot_unit + idle_lost_slot_unit + final_free_slot_unit`

---

## 4. Ekosistem (30) & Graf Sanitasi Eksplisit (`10` Klaster)

Empat ekosistem awal terkunci: `SharedToilets`, `SepticFleets`, `DrainChannels`, `WaterKiosks`.  
26 komponen sintetis: `PitLatrines`, `TransferStations`, `SludgeTreatmentPlants`, `CompostPits`, `GreywaterTraps`, `StormCulverts`, `RetentionPonds`, `PumpStations`, `Standpipes`, `RainwaterCisterns`, `HandwashStations`, `SoapDepots`, `WaterQualityLabs`, `PathogenMonitors`, `HealthOutposts`, `DesludgingDepots`, `VacuumCarts`, `ManualEmptiers`, `DrainageCrews`, `PipeRepairTeams`, `FloodWatchers`, `CommunityCommittees`, `TariffCollectors`, `VoucherDesks`, `MaintenanceYards`, `SludgeDryingBeds`.

Pengelompokan deterministik ke `10` klaster (`0..9`, termasuk klaster gang padat `0, 1` dan klaster rendah rawan banjir `2, 3`):
- `0` Gang Padat Toilet (`SharedToilets`, `PitLatrines`, `HandwashStations`)
- `1` Gang Padat Armada (`SepticFleets`, `VacuumCarts`, `ManualEmptiers`)
- `2` Klaster Rendah Drainase (`DrainChannels`, `StormCulverts`, `GreywaterTraps`)
- `3` Klaster Rendah Pompa & Kios (`WaterKiosks`, `PumpStations`, `RetentionPonds`)
- `4` Stasiun Transfer & Lumpur (`TransferStations`, `SludgeTreatmentPlants`, `SludgeDryingBeds`)
- `5` Pengolahan Kompos & Depo (`CompostPits`, `DesludgingDepots`, `MaintenanceYards`)
- `6` Pasokan Air & Higiene (`Standpipes`, `RainwaterCisterns`, `SoapDepots`)
- `7` Pengawasan Mutu & Kesehatan (`WaterQualityLabs`, `PathogenMonitors`, `HealthOutposts`)
- `8` Regu Pemeliharaan & Banjir (`DrainageCrews`, `PipeRepairTeams`, `FloodWatchers`)
- `9` Tata Kelola & Tarif (`CommunityCommittees`, `TariffCollectors`, `VoucherDesks`)

Tipe tepi graf `eco_graph`: `no_process_route`, `septic_route`, `drain_link`, `water_contamination`, `crew_dispatch`, dan `capacity_conflict`.

---

## 5. Grid Skenario (`97.200` Skenario) & Kebijakan (`POL_0`–`POL_8`)

- **9 Rezim Beban Sanitasi (`LOAD_0`–`LOAD_8`):** `LowStable`, `ModerateStable`, `MorningEveningPeak`, `MonsoonPeak`, `TransientMigrantSurge`, `RightTailSpike`, `WeeklyMarketWave`, `SeasonalShift`, `DenseAlleyCorrelated` (`Poisson`).
- **5 Rezim Curah Hujan (`RAIN_0`–`RAIN_4`):** `DryStable`, `ModerateStable`, `SeasonalPeriodic`, `HeavyTailStorms`, `LowlandCorrelatedExtreme`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):** pengali kapasitas sintetis `{0.75, 1.00, 1.28, 1.56}` untuk tangki septik, debit drainase, stok air kios, dan slot armada sedot.
- **6 Aturan Dispatch (`RULE_0`–`RULE_5`):** `FirstCome`, `FullestTankFirst`, `FloodRiskFirst`, `FairClusterShare`, `DenseAlleyPriority`, `AdaptiveDispatch`.
- **10 Profil Gangguan (`D0`–`D9`):** `D0_Nominal`, `D1_MonsoonDeluge` (50 tick, `140..190`), `D2_SepticBacklog` (40 tick, `220..260`), `D3_DrainBlockage` (40 tick, `180..220`, klaster 2–3), `D4_KioskContamination` (210 tick, `210..420`, klaster 2–3), `D5_FleetFuelShortage` (210 tick, `210..420`), `D6_PumpFailure` (30 tick, `300..330`, klaster 2–3), `D7_DrySeasonWaterDrop` (30 tick, `100..130`), `D8_AlleyFloodCut` (210 tick, `420..630`, klaster 0–1), `D9_CompoundFloodContam` (`210..260`).
- **9 Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0`: kontrol baseline.
  - `POL_1`: tarif sedot dinamis menurut keterisian tangki (menekan luapan, menaikkan penundaan klaster padat).
  - `POL_2`: pengosongan septik terjadwal berkala (menurunkan `overflow_waste_unit`, memperpanjang `alley_wait_tick`).
  - `POL_3`: tangki penyangga & stasiun transfer tambahan di klaster padat (menurunkan luapan & kontaminasi, menaikkan slot menganggur musim kering).
  - `POL_4`: perluasan armada sedot & pompa banjir (memperpendek `flood_wait_tick`, menaikkan `dryseason_idle_slot_unit`).
  - `POL_5`: sistem pra-booking jadwal sedot (menurunkan `desludge_wait_tick`, menaikkan `no_show_idle_slot_unit`).
  - `POL_6`: prioritas gang padat & titik rawan kontaminasi (memperpendek tunggu gang padat, memperpanjang tunggu pinggiran).
  - `POL_7`: subsidi voucher toilet bersama & kios air (menurunkan air tak terlayani secara tidak merata).
  - `POL_8`: paket `POL_2 + POL_3` dengan anggaran bersama.

---

## 6. Hipotesis A Priori, Falsifier, Interaksi, & Plasebo

1. `H1_POL2_OverflowAlleyWait`: pada `D2_SepticBacklog`, `POL_2` menurunkan `overflow_waste_unit` ≥ 5% dan menaikkan `alley_wait_tick` ≥ 3% dibanding `POL_0`. Falsifier: salah satu arah atau ambang gagal.
2. `H2_POL5_PrebookNoShow`: `POL_5` menurunkan `desludge_wait_tick` ≥ 5% dan menaikkan `no_show_idle_slot_unit` ≥ 3% dibanding `POL_0`. Falsifier: salah satu syarat gagal.
3. `H3_POL4_FloodDryIdle`: `POL_4` menurunkan `flood_wait_tick` ≥ 5% dan menaikkan `dryseason_idle_slot_unit` ≥ 3% dibanding `POL_0`. Falsifier: salah satu arah atau ambang gagal.
4. **Interaksi `POL_1 × POL_2`:** dievaluasi melalui selisih efek gabungan terhadap jumlah efek tunggal (`interaction_gap`).
5. **Kontrol Negatif Plasebo:** jalur label-nol memakai aliran PRNG identik dengan `POL_0` (identik bit demi bit pada seed sama).

---

## 7. Metrik & 15 Kriteria

Metrik: `treated_waste_unit`, `overflow_waste_unit`, `dispensed_water_unit`, `contaminated_lost_water_unit`, `septic_fill_peak_ratio`, `desludge_wait_tick`, `alley_wait_tick`, `flood_wait_tick`, `no_show_idle_slot_unit`, `dryseason_idle_slot_unit`, `drain_blockage_ratio`, `sanitation_access_gap_ratio`, `median_recovery_tick`, `pair_interaction_score`.  
Status kriteria (`C01`–`C15`) dihitung secara algoritmik dari nilai terukur terhadap ambang SPEC (`tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`). Ambang `SE >= 1e-6`, signifikansi `>= 3 SE`, dan tanda `hampa` jika `|t| > 1e3` atau `|d| > 50`.
