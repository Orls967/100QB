# SPEC — Allmend (`day021b_allmend_cpp`, S38, Skala `11e15`)

## 1. Lingkup Sintetis dan Penafian

Proyek **Allmend** (`S38`) adalah simulasi federasi sintetis **padang gembala bersama** dalam C++20 (pustaka standar C++20 + `std::thread`, nol dependensi eksternal). Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran merupakan **asumsi model sintetis** untuk menguji tiga kendala yang saling bergantung: (1) daya dukung biomassa rumput yang menyusut akibat injakan dan penggembalaan berlebih, (2) jadwal rotasi kawanan ternak antar-petak musim panas, petak istirahat, kandang musim dingin, dan titik air, serta (3) pelanggaran batas kuota pada jalur perbatasan yang membuat slot patroli menganggur di musim dingin tetapi kewalahan saat musim panas.

Model ini **bukan** data ekologi padang rumput, peternakan, hukum adat/agraria, atau panduan pengelolaan lahan dunia nyata. Konstanta yang terinspirasi literatur (misalnya fraksi ambang kepadatan injakan `0,72–0,90` dari daya dukung dan laju tumbuh kembali musiman `0,08–0,22` per siklus) ditandai sebagai **dari ingatan literatur** dengan batas model sintetis, bukan kalibrasi empiris terverifikasi.

## 2. Dimensi Terkunci (`11e15`)

- **Entitas**: `1.020` (`ENT_0000`–`ENT_1019`)
- **Peran kanonis**: `330` (`22` keluarga × `15` peran; setiap peran dipakai `>= 3` entitas)
- **Ekosistem**: `30`, masing-masing `34` entitas (4 terkunci: `SummerPastures`, `WinterPens`, `WaterPoints`, `BorderTracks`; 26 tambahan)
- **Klaster padang sintetis**: `10` (`CLU_0` padang bawah s.d. `CLU_9` padang atas & perbatasan rawan pelanggaran)
- **Skenario**: `97.200` (`10` gangguan × `9` tekanan gembala × `5` tumbuh rumput × `4` kapasitas × `6` aturan × `9` kebijakan)
- **Pasangan berarah per skenario**: `1.039.380` (`1020 × 1019`, `i != j`)
- **Langkah waktu**: `630` tick (`3` siklus musim gembala–kandang @ `210` tick: `120` tick musim gembala panas + `90` tick kandang musim dingin)
- **Tahap**: `165` (`S001`–`S165`), **Kriteria**: `15` (`C01`–`C15`)
- **SVG valid**: `>= 6.555` berkas (`<= 15.360` byte, `>= 6` jenis grafik berbeda)
- **Manifest logis**: `>= 105.470` entri nyata; **Baris logika C++ non-katalog**: `>= 2.775` baris

## 3. Graf Federasi Eksplisit dan 30 Ekosistem

Topologi proses menggunakan graf berarah eksplisit:
- **Kawanan ternak**: `CattleHerds`, `GoatBands`, `FlockCoops`
- **Petak & titik air**: `SummerPastures`, `AlpineMeadows`, `RestPaddocks`, `WinterPens`, `WaterPoints`, `SpringBrooks`, `TroughStations`, `SaltLicks`
- **Batas & patroli**: `BorderTracks`, `FenceLines`, `GateCheckpoints`, `TrailCrews`, `PastureWardens`, `BoundaryRangers`
- **Cadangan pakan & pemantauan**: `HayBarns`, `FodderDepots`, `ShepherdHuts`, `DairyChalets`, `VetOutposts`, `SoilMonitors`, `ForageScouts`, `WeatherPosts`, `SnowWatchers`
- **Tata kelola & mediasi**: `GrazingCouncils`, `QuotaRegistries`, `FineCollectors`, `DisputeMediators`

Distribusi sintetis per proses: Poisson untuk kedatangan kawanan & pelanggaran batas; Gamma untuk durasi pemulihan rumput & inspeksi patroli; Beta untuk fraksi kerusakan injakan & kepatuhan kuota; Weibull untuk waktu hingga kerusakan pagar/titik air; Kategorikal untuk ukuran kawanan & zona ketinggian petak.

## 4. Grid Skenario (`97.200` Skenario)

### 4.1 Rezim Tekanan Gembala (`GRAZ_0`–`GRAZ_8`)
1. `GRAZ_0_LowSteady`: kedatangan rendah stabil (`λ=10`).
2. `GRAZ_1_MedSteady`: kedatangan sedang stabil (`λ=15`).
3. `GRAZ_2_EarlySummerPeak`: puncak awal musim gembala (`+32%` tick `[0..45)`).
4. `GRAZ_3_LateSeasonPeak`: puncak akhir musim gembala (`+34%` tick `[75..120)`).
5. `GRAZ_4_MigrantHerdPulse`: pulsa kawanan pendatang berulang (`+45%` selama 15 tick/siklus).
6. `GRAZ_5_RightTailSpike`: lonjakan berekor kanan saat `u > 0.78`.
7. `GRAZ_6_WeeklyLivestockMarket`: pola mingguan per 7 tick (`+20%` akhir pekan).
8. `GRAZ_7_SeasonalShift`: pergeseran fase musim `+15` tick.
9. `GRAZ_8_UpperPastureCorrelated`: tekanan berkorelasi pada klaster padang atas (`CLU_8, CLU_9`, `+38%`).

### 4.2 Rezim Tumbuh Rumput (`GROW_0`–`GROW_4`)
1. `GROW_0_LushStable`: laju tumbuh tinggi stabil.
2. `GROW_1_ModerateStable`: laju tumbuh sedang stabil.
3. `GROW_2_PeriodicSeasonal`: osilasi musiman penuh.
4. `GROW_3_LongTailDrought`: kekeringan berekor panjang saat guncangan cuaca `< -1.1`.
5. `GROW_4_DryClusterCorrelated`: gagal tumbuh berkorelasi pada klaster kering (`CLU_0, CLU_1`).

### 4.3 Level Kapasitas (`CAP_0`–`CAP_3`)
Kelas gabungan `(init_forage_unit, winter_hay_cap, water_flow_cap, base_patrol_slot)`:
- `CAP_0_Constrained`: `(4200, 320, 48, 22)`
- `CAP_1_Baseline`: `(5400, 460, 64, 30)`
- `CAP_2_Expanded`: `(6800, 620, 82, 38)`
- `CAP_3_Abundant`: `(8400, 800, 104, 48)`

### 4.4 Aturan Rotasi (`RULE_0`–`RULE_5`)
`FirstCome`, `HighestForageFirst`, `RestPriority`, `FairClanShare`, `SmallFlockPriority`, `AdaptiveRotation` — masing-masing diimplementasikan sebagai fungsi skor prioritas berbeda bentuk di `rotation.cpp`.

### 4.5 Profil Gangguan (`D0`–`D9`)
- `D0_Nominal`: tanpa gangguan tambahan.
- `D1_SummerDrought`: `[30..80)` tiap siklus (50 tick), laju tumbuh rumput turun `45%`.
- `D2_TrespassWave`: `[40..80)` tiap siklus (40 tick), tekanan pelanggaran pada `BorderTracks` naik `2.2×`.
- `D3_WaterPointDryup`: `[50..90)` siklus 0 & 1 (40 tick), debit `WaterPoints` klaster `0, 2` turun `50%`.
- `D4_EarlyFrost`: `[95..120)` siklus 0, memaksa perpindahan dini ke `WinterPens`.
- `D5_FenceBreach`: `[10..120)` siklus 1, kerusakan pagar klaster perbatasan menaikkan pelanggaran `1.6×`.
- `D6_HerdDiseaseQuarantine`: `[25..55)` siklus 0 & 1 (30 tick), menutup `30%` petak klaster `1, 3`.
- `D7_HayShortage`: `[120..150)` siklus 0 (30 tick), cadangan `HayBarns` turun `40%`.
- `D8_TrailLandslide`: `[210..300)`, longsor memutus akses padang atas.
- `D9_CompoundDroughtTrespass`: gabungan `D1_SummerDrought` dan `D2_TrespassWave`.

## 5. Sembilan Kebijakan (`POL_0`–`POL_8`) dan Kontrol Plasebo

- `POL_0`: kontrol baseline.
- `POL_1`: iuran gembala dinamis menurut sisa biomassa petak (menekan kepadatan dan `trampled_lost_forage_unit`, menaikkan penundaan kawanan kecil).
- `POL_2`: penutupan rotasi petak istirahat terjadwal ketat (menurunkan `trampled_lost_forage_unit` secara signifikan terutama saat `D2_TrespassWave`, tetapi menaikkan `small_flock_wait_tick`).
- `POL_3`: penambahan `WaterPoints` & `RestPaddocks` di klaster utama (menurunkan kerusakan rumput & pelanggaran, menaikkan slot menganggur musim dingin).
- `POL_4`: perluasan regu patroli `BoundaryRangers` & `GateCheckpoints` (`+32%` slot patroli, memperpendek `trespass_wait_tick`, menaikkan `winter_idle_slot_unit`).
- `POL_5`: sistem pra-booking izin masuk petak (`+28%` slot terjadwal, memperpendek `grazing_wait_tick`, memicu `no_show_idle_slot_unit`).
- `POL_6`: prioritas kawanan kecil pada petak subur (memperpendek tunggu kawanan kecil, memperpanjang tunggu kawanan besar).
- `POL_7`: subsidi jerami `HayBarns` musim dingin (menurunkan pelanggaran batas, manfaat tidak merata antarklaster).
- `POL_8`: paket `POL_2 + POL_3` dengan anggaran bersama (skala `0.78×`).

**Plasebo**: memakai aliran PRNG (`SplitMix64 -> xoshiro256++`) dan urutan konsumsi identik dengan `POL_0`; jalur label-nol identik bit-demi-bit di `tests/selftest.cpp`.

## 6. Mekanisme Inti (Nama Fungsi C++20 Nyata)

1. `allmend::GrowAndGrazePasture` (`src/pasture.cpp`): pertumbuhan biomassa musiman, konsumsi gembala, dan kerusakan injakan `trampled_lost_forage_unit`.
2. `allmend::RotateHerdsAndWater` (`src/rotation.cpp`): rotasi kawanan antar `SummerPastures`, `RestPaddocks`, `WinterPens`, dan `WaterPoints` menurut 6 aturan prioritas.
3. `allmend::EnforceBordersAndPatrol` (`src/patrol.cpp`): deteksi pelanggaran `trespass_herd_unit` pada `BorderTracks`, penugasan patroli, serta akuntansi `no_show_idle_slot_unit` & `winter_idle_slot_unit`.
4. `allmend::EvaluateAllPairs` (`src/pairs.cpp`): evaluasi `1.039.380` pasangan berarah per skenario memakai bitmap `1020^2` bit pra-alokasi (`loop_allocs == 0`) dan alasan domain (`rotation_link`, `water_access`, `border_trespass`, `patrol_dispatch`, `forage_conflict`, `no_process_route`).

## 7. Neraca Independen (Residu Wajib `0`)

1. **Neraca Biomassa Pakan (`forage-unit`)**:
   `initial_forage_unit + regrown_forage_unit == grazed_forage_unit + trampled_lost_forage_unit + final_forage_unit`
2. **Neraca Hari-Gembala Ternak (`herd-day-unit`)**:
   `initial_pending_herd_unit + scheduled_herd_unit == admitted_herd_unit + trespass_herd_unit + final_pending_herd_unit`
3. **Neraca Slot Patroli (`patrol-slot-unit`)**:
   `initial_free_slot_unit + opened_slot_unit == used_slot_unit + idle_lost_slot_unit + final_free_slot_unit`

## 8. Metrik, Satuan, dan Batas Model

`grazed_forage_unit`, `trampled_lost_forage_unit`, `admitted_herd_unit`, `trespass_herd_unit`, `forage_depletion_peak_ratio` `[0,1]`, `grazing_wait_tick` `[0,630]`, `small_flock_wait_tick` `[0,630]`, `trespass_wait_tick` `[0,630]`, `no_show_idle_slot_unit`, `winter_idle_slot_unit`, `water_stress_ratio` `[0,1]`, `commons_access_gap_ratio` `[0,1]`, dan `median_recovery_tick` `[0,630]`.

## 9. Hipotesis A Priori, Falsifier, Interaksi, dan 15 Kriteria

- **H1 (`H1_POL2_TrampleSmallFlockWait`)**: Pada `D2_TrespassWave`, `POL_2` menurunkan `trampled_lost_forage_unit` `>= 5%` dan menaikkan `small_flock_wait_tick` `>= 3%` dibanding `POL_0`. *Falsifier*: salah satu arah/ambang gagal atau `SE < 1e-6`.
- **H2 (`H2_POL5_PrebookNoShow`)**: `POL_5` menurunkan `grazing_wait_tick` `>= 5%` dan menaikkan `no_show_idle_slot_unit` `>= 3%` dibanding `POL_0`. *Falsifier*: salah satu arah/ambang gagal atau `SE < 1e-6`.
- **H3 (`H3_POL4_TrespassWinterIdle`)**: `POL_4` menurunkan `trespass_wait_tick` `>= 5%` dan menaikkan `winter_idle_slot_unit` `>= 3%` dibanding `POL_0`. *Falsifier*: salah satu arah/ambang gagal atau `SE < 1e-6`.
- **Interaksi `POL_1 × POL_2`**: Efek gabungan pada `trampled_lost_forage_unit` diuji terhadap penjumlahan efek individu.
- **15 Kriteria (`C01`–`C15`)**: dievaluasi oleh satu fungsi deterministik di `src/stats.cpp` dari nilai terukur terhadap ambang `SPEC.md`.
