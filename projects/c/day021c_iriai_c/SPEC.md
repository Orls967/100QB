# SPEC — Iriai (`day021c_iriai_c`, S40, Skala `11e15`)

## 1. Lingkup Sintetis dan Penafian

Proyek **Iriai** (`S40`) adalah simulasi federasi sintetis **hutan komunal dan kayu bakar** dalam C11 murni (hanya libc dan POSIX `pthread`, nol pustaka eksternal). Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran merupakan **asumsi model sintetis** untuk menguji tiga kendala yang saling bergantung: (1) biomassa kayu bakar dan bambu terbatas yang menyusut bila tebang liar melampaui laju regenerasi, (2) antrean izin dan kuota bahan bakar rumah tangga saat musim puncak, serta (3) slot kerja patroli dan regu tanam ulang yang menganggur di luar musim tebang tetapi kewalahan saat gelombang penebangan liar.

Model ini **bukan** data kehutanan, biomassa energi, konservasi daerah aliran sungai, atau hukum hak ulayat/komunal dunia nyata. Konstanta yang terinspirasi literatur (misalnya fraksi regenerasi tahunan tegakan kopis/bambu `0,06–0,18` per siklus dan rasio kelangsungan hidup bibit `0,65–0,88`) ditandai sebagai **dari ingatan literatur** dengan batas model sintetis, bukan kalibrasi empiris terverifikasi.

## 2. Dimensi Terkunci (`11e15`)

- **Entitas**: `1.020` (`ENT_0000`–`ENT_1019`)
- **Peran kanonis**: `330` (`22` keluarga × `15` peran; setiap peran dipakai `>= 3` entitas)
- **Ekosistem**: `30`, masing-masing `34` entitas (4 terkunci: `VillageForests`, `FirewoodPlots`, `BambooGroves`, `WaterheadForests`; 26 tambahan)
- **Klaster hutan sintetis**: `10` (`CLU_0` hulu lindung s.d. `CLU_9` perbatasan rawan tebang liar)
- **Skenario**: `97.200` (`10` gangguan × `9` permintaan bahan bakar × `5` regenerasi hutan × `4` kapasitas × `6` aturan × `9` kebijakan)
- **Pasangan berarah per skenario**: `1.039.380` (`1020 × 1019`, `i != j`)
- **Langkah waktu**: `630` tick (`3` siklus musim tebang–regenerasi @ `210` tick: `120` tick musim puncak bahan bakar + `90` tick luar musim puncak)
- **Tahap**: `165` (`S001`–`S165`), **Kriteria**: `15` (`C01`–`C15`)
- **SVG valid**: `>= 6.555` berkas (`<= 15.360` byte, `>= 6` jenis grafik berbeda)
- **Manifest logis**: `>= 105.470` entri nyata; **Baris logika C non-katalog**: `>= 2.775` baris

## 3. Graf Federasi Eksplisit dan 30 Ekosistem

Topologi proses menggunakan graf berarah eksplisit:
- **Tegakan sumber & hulu**: `VillageForests`, `FirewoodPlots`, `BambooGroves`, `WaterheadForests`, `CoppiceBlocks`, `ForageEdges`, `WatershedSprings`, `SoilBuffers`
- **Bibit & pemulihan**: `SaplingNurseries`, `SeedBanks`, `ReplantCrews`, `PestScouts`, `CanopyMonitors`, `FirebreakLines`
- **Pasokan & konsumsi bahan bakar**: `FuelwoodDepots`, `CharcoalKilns`, `StoveWorkshops`, `ForestTrails`, `HouseholdHearths`, `BakeryOvens`, `BathhouseBoilers`
- **Pengawasan & tata kelola**: `RangerOutposts`, `WatchTowers`, `TimberCheckpoints`, `BoundaryMarkers`, `VillageCouncils`, `PermitDesks`, `QuotaLedgers`, `FineOffices`, `DisputeBoards`

Distribusi sintetis per proses: Poisson untuk permintaan kayu bakar & insiden tebang liar; Gamma untuk waktu regenerasi petak & penyisiran patroli; Beta untuk kepatuhan kuota & kelangsungan hidup bibit; Weibull untuk waktu hingga kerusakan jalur/pos jaga; Kategorikal untuk jenis tegakan & kelas pengguna tungku.

## 4. Grid Skenario (`97.200` Skenario)

### 4.1 Rezim Permintaan Bahan Bakar (`FUEL_0`–`FUEL_8`)
`FUEL_0_LowSteady`, `FUEL_1_MedSteady`, `FUEL_2_EarlyWinterPeak`, `FUEL_3_LateSeasonPeak`, `FUEL_4_FestivalHarvestPulse`, `FUEL_5_RightTailSpike`, `FUEL_6_WeeklyMarket`, `FUEL_7_SeasonalShift`, `FUEL_8_DenseVillageCorrelated`.

### 4.2 Rezim Regenerasi Hutan (`REGEN_0`–`REGEN_4`)
`REGEN_0_LushStable`, `REGEN_1_ModerateStable`, `REGEN_2_PeriodicSeasonal`, `REGEN_3_LongTailDrought`, `REGEN_4_UpstreamSlowCorrelated`.

### 4.3 Level Kapasitas (`CAP_0`–`CAP_3`)
Kelas gabungan `(init_standing_wood, max_standing_wood, depot_quota_cap, base_ranger_slot)`:
- `CAP_0_Constrained`: `(4200, 7400, 32, 22)`
- `CAP_1_Baseline`: `(5400, 9200, 44, 30)`
- `CAP_2_Expanded`: `(6800, 11400, 58, 38)`
- `CAP_3_Abundant`: `(8400, 13800, 74, 48)`

### 4.4 Aturan Kuota & Patroli (`RULE_0`–`RULE_5`)
`FirstCome`, `HighestStockPlotFirst`, `WaterheadShieldFirst`, `FairVillageShare`, `SmallHearthPriority`, `AdaptiveQuota` — masing-masing diimplementasikan sebagai fungsi skor prioritas berbeda bentuk di `src/quotas.c`.

### 4.5 Profil Gangguan (`D0`–`D9`)
- `D0_Nominal`: tanpa gangguan tambahan.
- `D1_ColdFuelSurge`: `[30..80)` tiap siklus (50 tick), permintaan kayu bakar naik `+38%`.
- `D2_PoachingWave`: `[40..80)` tiap siklus (40 tick), tekanan tebang liar klaster perbatasan naik `2.3×`.
- `D3_DrySpellDieback`: `[50..90)` siklus 0 & 1 (40 tick), regenerasi klaster `0, 2` turun `45%`.
- `D4_BarkBeetlePest`: `[10..120)` siklus 0, memangkas regenerasi `35%`.
- `D5_TrailWashout`: `[220..330)`, jalan hutan terputus menurunkan angkutan resmi `28%`.
- `D6_BrushFireEdge`: `[25..55)` siklus 0 & 1 (30 tick), memangkas stok tepi petak.
- `D7_NurseryShortfall`: `[120..150)` siklus 0 (30 tick), menurunkan efektivitas tanam ulang `40%`.
- `D8_RangerShortage`: `[210..300)`, menurunkan slot patroli `40%`.
- `D9_CompoundColdPoach`: gabungan `D1_ColdFuelSurge` dan `D2_PoachingWave`.

## 5. Sembilan Kebijakan (`POL_0`–`POL_8`) dan Kontrol Plasebo

- `POL_0`: kontrol baseline.
- `POL_1`: pungutan kuota dinamis menurut sisa stok tegakan (menekan tebang liar & pemanenan berlebih, menaikkan penundaan rumah tangga kecil).
- `POL_2`: penutupan rotasi petak regenerasi terjadwal ketat (menurunkan `poached_lost_wood_unit`, memperpanjang `hearth_wait_tick`).
- `POL_3`: penambahan `BambooGroves` & `FuelwoodDepots` di klaster utama (menurunkan tertunda & tebang liar, menaikkan slot menganggur di luar musim puncak).
- `POL_4`: perluasan `RangerOutposts` & `WatchTowers` (`+34%` slot patroli, memperpendek `patrol_wait_tick`, menaikkan `offseason_idle_slot_unit`).
- `POL_5`: sistem pra-booking izin tebang & angkut (`+28%` slot terjadwal, memperpendek `permit_wait_tick`, memicu `no_show_idle_slot_unit`).
- `POL_6`: prioritas `HouseholdHearths` kecil pada kuota depot (memperpendek tunggu rumah tangga kecil, memperpanjang tungku besar).
- `POL_7`: subsidi tungku hemat kayu (`StoveWorkshops`, menurunkan bahan bakar tertunda secara tidak merata antarklaster).
- `POL_8`: paket `POL_2 + POL_3` dengan anggaran bersama (`0.78×`).

**Plasebo**: memakai aliran PRNG (`SplitMix64 -> xoshiro256++`) dan urutan konsumsi identik dengan `POL_0`; jalur label-nol identik bit-demi-bit di `tests/selftest.c`.

## 6. Mekanisme Inti (Nama Fungsi C11 Nyata)

1. `iriai_regenerate_and_harvest_wood` (`src/forest.c`): pertumbuhan biomassa tegakan, panen kuota, dan kehilangan tebang liar `poached_lost_wood_unit`.
2. `iriai_allocate_fuelwood_quotas` (`src/quotas.c`): penyaluran kuota ke rumah tangga dan tungku menurut 6 aturan prioritas serta pencatatan `hearth_wait_tick` & `permit_wait_tick`.
3. `iriai_patrol_and_replant_plots` (`src/patrol.c` & `src/replant.c`): pengerahan patroli & regu tanam ulang serta akuntansi `no_show_idle_slot_unit` & `offseason_idle_slot_unit`.
4. `iriai_evaluate_all_pairs` (`src/pairs.c`): evaluasi `1.039.380` pasangan berarah per skenario memakai bitmap `1020^2` bit pra-alokasi (`loop_allocs == 0`).

## 7. Neraca Independen (Residu Wajib `0`)

1. **Neraca Biomassa Kayu (`wood-unit`)**:
   `initial_standing_wood_unit + regrown_wood_unit == harvested_wood_unit + poached_lost_wood_unit + final_standing_wood_unit`
2. **Neraca Pesanan Bahan Bakar (`fuel-order-unit`)**:
   `initial_unmet_fuel_unit + requested_fuel_unit == supplied_fuel_unit + deferred_fuel_unit + final_unmet_fuel_unit`
3. **Neraca Slot Patroli & Tanam Ulang (`ranger-slot-unit`)**:
   `initial_free_slot_unit + opened_slot_unit == used_slot_unit + idle_lost_slot_unit + final_free_slot_unit`

## 8. Metrik, Satuan, dan Batas Model

`harvested_wood_unit`, `poached_lost_wood_unit`, `supplied_fuel_unit`, `deferred_fuel_unit`, `canopy_depletion_peak_ratio` `[0,1]`, `permit_wait_tick` `[0,630]`, `hearth_wait_tick` `[0,630]`, `patrol_wait_tick` `[0,630]`, `no_show_idle_slot_unit`, `offseason_idle_slot_unit`, `watershed_risk_ratio` `[0,1]`, `fuel_access_gap_ratio` `[0,1]`, dan `median_recovery_tick` `[0,630]`.

## 9. Hipotesis A Priori, Falsifier, Interaksi, dan 15 Kriteria

- **H1 (`H1_POL2_PoachHearthWait`)**: Pada `D2_PoachingWave`, `POL_2` menurunkan `poached_lost_wood_unit` `>= 5%` dan menaikkan `hearth_wait_tick` `>= 3%` dibanding `POL_0`.
- **H2 (`H2_POL5_PrebookNoShow`)**: `POL_5` menurunkan `permit_wait_tick` `>= 5%` dan menaikkan `no_show_idle_slot_unit` `>= 3%` dibanding `POL_0`.
- **H3 (`H3_POL4_PatrolOffseasonIdle`)**: `POL_4` menurunkan `patrol_wait_tick` `>= 5%` dan menaikkan `offseason_idle_slot_unit` `>= 3%` dibanding `POL_0`.
- **Interaksi `POL_1 × POL_2`**: Efek gabungan pada `poached_lost_wood_unit` diuji terhadap penjumlahan efek individu.
- **15 Kriteria (`C01`–`C15`)**: dievaluasi oleh satu fungsi deterministik di `src/stats.c` dari nilai terukur terhadap ambang `SPEC.md`.
