# SPEC — Hanami (`day019c_hanami_rs`, Konsep S32, Skala `11e15`, Volume 5×)

## 1. Lingkup Sintetis & Prinsip Akuntansi

Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil pada `Hanami` adalah **asumsi model sintetis abstrak**; bukan data wisata, bukan kebijakan pengelolaan kawasan, dan bukan panduan konservasi dunia nyata. `TempleGrounds` hanyalah nama komponen sintetis tanpa klaim keagamaan atau nama lokasi nyata.

Unit akuntansi diskret sintetis:
- `visitor-unit`: satuan kelompok pengunjung abstrak.
- `quota-unit`: satuan kuota harian yang diterbitkan dan dipakai atau kedaluwarsa.
- `habitat-unit`: satuan kondisi habitat lokasi yang terdegradasi dan pulih.
- `tick`: langkah waktu diskret abstrak (`630` tick dalam `3` musim kunjungan @ `210` tick).

Tiga neraca konservasi independen (setiap komponen dihitung dari prosesnya sendiri, bukan residu):
1. **Neraca pengunjung:**
   `initial_queued_visitor_unit + arriving_visitor_unit = admitted_visitor_unit + turned_away_visitor_unit + final_queued_visitor_unit`
   (Pengalihan antar-lokasi internal federasi dicatat sebagai transfer internal dan tidak dihitung ganda.)
2. **Neraca kuota:**
   `initial_available_quota_unit + issued_quota_unit = used_quota_unit + expired_quota_unit + final_available_quota_unit`
3. **Neraca kondisi habitat:**
   `initial_habitat_condition_unit + recovered_habitat_unit = degraded_habitat_unit + final_habitat_condition_unit`

## 2. Dimensi Skala `11e15` (Volume Output 5× Khusus Sesi 19c)

- **Entitas:** 1.020 (`ENT_0000`–`ENT_1019`), 10 klaster deterministik (`C0`–`C9`).
- **Peran kanonis:** 330 (22 keluarga × 15 peran); setiap peran dipakai minimal 3 entitas.
- **Ekosistem:** 30 ekosistem tepat (34 entitas/ekosistem):
  `ParkTrails`, `TempleGrounds`, `ViewPoints`, `CoastalBeaches`, `ShrineGates`, `ForestRoutes`, `MountainPeaks`, `LakeShores`, `CampingGrounds`, `ParkingAreas`, `ShuttleBuses`, `TicketOffices`, `GuideAssociations`, `RangerPosts`, `VisitorCenters`, `FoodVendors`, `Lodgings`, `ToiletBlocks`, `WasteStations`, `WildlifeZones`, `RestorationCrews`, `TrailMaintenance`, `WeatherStations`, `EmergencyPosts`, `ReservationSystems`, `CrowdCounters`, `LocalVillages`, `EventOrganizers`, `FundingPrograms`, `ConservationLabs`.
- **Pasangan berarah per skenario:** 1.039.380 (`1020 × 1019`), `missing_pairs == 0`, `self_pairs == 0`.
- **Langkah waktu:** 630 tick; **Tahap:** 165 (`S001`–`S165`); **Skenario:** 97.200 (`10 × 9 × 5 × 4 × 6 × 9`).
- **Target volume 5×:** `SVG >= 32.775` (`<= 15.360 B`, `>= 6` jenis, hash unik), `manifest_entries >= 527.350`, `logic_lines_total >= 13.875` (dengan `logic_lines_non_catalog >= 2.775`), `theory_items_unique >= 175`.

## 3. Grid Skenario & Kebijakan

- **9 Rezim Kunjungan (`VIS_0`–`VIS_8`):** rendah stabil; sedang stabil; mekar musiman; puncak akhir pekan; pulsa festival pendek; lonjakan berekor kanan; dipicu cuaca; pergeseran musim; kunjungan berkorelasi klaster.
- **5 Rezim Kerentanan Lingkungan (`ENV_0`–`ENV_4`):** tangguh; sedang; rapuh musiman; kerusakan berekor panjang; kerusakan berkorelasi klaster.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):** pengali daya dukung, restorasi, dan angkutan: `0.78`, `0.94`, `1.12`, `1.30`.
- **6 Aturan Operasi (`RULE_0`–`RULE_5`):** `FirstCome`, `QuotaStrict`, `DispersalFirst`, `LocalFirst`, `ImpactAware`, `AdaptiveQuota`.
- **10 Profil Gangguan (`D0`–`D9`):** `D0_Nominal`, `D1_FestivalPeak`, `D2_TrailLandslide`, `D3_HeatWave`, `D4_ShuttleBreakdown`, `D5_FireRiskClosure`, `D6_BreedingClosure`, `D7_ViralSurge`, `D8_FundingCut`, `D9_CompoundFestivalRain`.
- **9 Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0`: kontrol baseline.
  - `POL_1`: kuota berbasis reservasi (menurunkan `peak_crowd_unit`, menaikkan `turned_away_visitor_unit`).
  - `POL_2`: tarif dinamis (menggeser kunjungan dari puncak, memperlebar kesenjangan akses).
  - `POL_3`: pengalihan ke lokasi alternatif (menurunkan `hotspot_impact_unit`, menaikkan `secondary_impact_unit`).
  - `POL_4`: akses hanya dengan angkutan (menurunkan `parking_overflow_unit`, menaikkan waktu tunggu).
  - `POL_5`: penutupan bergilir untuk pemulihan (menaikkan `habitat_recovery_unit`, menurunkan `admitted_visitor_unit`).
  - `POL_6`: program pemandu & angkutan desa lokal (menaikkan pendapatan lokal, manfaat tidak merata).
  - `POL_7`: informasi kerumunan waktu nyata (menggeser pengunjung, potensi penumpukan baru di lokasi sepi).
  - `POL_8`: paket `POL_1 + POL_5` dengan anggaran bersama.

## 4. Mekanisme Inti (Rust)

1. `issue_and_allocate_quotas` (`src/quota.rs`): menerbitkan kuota, mencatat penolakan dan kedaluwarsa kuota.
2. `route_and_crowd_visitors` (`src/crowd.rs` & `src/routing.rs`): merutekan pengunjung ke titik populer dan sekunder, menghitung kerumunan dan luapan parkir.
3. `accumulate_and_recover_impact` (`src/impact.rs`): mengakumulasi dampak hotspot & sekunder serta pemulihan habitat oleh kru restorasi.
4. `evaluate_all_pairs` (`src/pairs.rs`): mengaudit seluruh `1.039.380` pasangan berarah dengan bitmap pra-alokasi (`loop_allocs == 0`).

## 5. Hipotesis Terkunci, Falsifier, & 15 Kriteria A Priori

- `H1_POL1_QuotaCrowdTurnaway`: pada `D1_FestivalPeak`, `POL_1` menurunkan `peak_crowd_unit` minimal `5%` dan menaikkan `turned_away_visitor_unit` minimal `3%` dibanding `POL_0` (`|t| >= 3.0`, `SE >= 1e-6`, tidak `hampa`).
- `H2_POL3_DispersalSpillover`: `POL_3` menurunkan `hotspot_impact_unit` minimal `5%` dan menaikkan `secondary_impact_unit` minimal `3%` dibanding `POL_0` (`|t| >= 3.0`, tidak `hampa`).
- `H3_POL5_RotationVisits`: `POL_5` menaikkan `habitat_recovery_unit` minimal `5%` dan menurunkan `admitted_visitor_unit` minimal `3%` dibanding `POL_0` (`|t| >= 3.0`, tidak `hampa`).
- Uji interaksi `POL_1 × POL_2` dan kontrol negatif plasebo (bit-identik dengan kontrol pada jalur label-nol).
- 15 Kriteria (`C01`–`C15`) dievaluasi dinamis oleh `evaluate_criteria` di `src/stats.rs` tanpa hardcode status.
