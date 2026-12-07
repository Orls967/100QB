# SPEC — Kairos (`day019d_kairos_rs`, Konsep S33, Skala `11e15`)

## 1. Lingkup Sintetis & Prinsip Akuntansi

Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil pada `Kairos` adalah **asumsi model sintetis abstrak**; bukan data klinis, bukan protokol medis, dan bukan perencanaan layanan darurat dunia nyata.

Unit akuntansi diskret sintetis:
- `patient-unit`: satuan pasien abstrak menurut tingkat akuitas (kritis vs rendah).
- `call-unit`: satuan panggilan darurat yang masuk, ditugaskan, atau ditinggalkan.
- `ambulance-hour-unit`: satuan jam layanan armada ambulans.
- `tick`: langkah waktu diskret abstrak (`630` tick dalam `3` musim permintaan @ `210` tick).

Tiga neraca konservasi independen:
1. **Neraca pasien:** `initial_waiting + arriving = treated + left_without_treatment + final_waiting` (transfer internal tidak dihitung ganda).
2. **Neraca panggilan:** `initial_pending + incoming = dispatched + abandoned + final_pending`.
3. **Neraca jam ambulans:** `initial_available + replenished = used + idle_lost + final_available`.

## 2. Dimensi Skala `11e15`

- **Entitas:** 1.020 (`ENT_0000`–`ENT_1019`), 10 klaster deterministik (`C0`–`C9`).
- **Peran kanonis:** 330 (`22 × 15`), minimum 3 entitas per peran.
- **Ekosistem:** 30 ekosistem tepat (34 entitas/ekosistem): `EmergencyRooms`, `AmbulanceBases`, `TraumaCenters`, `CallCenters`, `TriageDesks`, `ObservationWards`, `OperatingTheaters`, `ICUBeds`, `ImagingLabs`, `BloodBanks`, `PharmacyUnits`, `HelicopterPads`, `FireRescueUnits`, `PoliceLiaisons`, `TrafficControl`, `DispatchSoftware`, `RadioNetworks`, `HospitalDiversions`, `TransferCoordinators`, `NurseStaffing`, `PhysicianRosters`, `ParamedicTeams`, `TrainingPrograms`, `MaintenanceShops`, `FuelDepots`, `MassCasualtyPlans`, `PublicHealthDesks`, `HospitalRegistries`, `FundingPrograms`, `WeatherFeeds`.
- **Pasangan berarah/skenario:** `1.039.380` (`missing_pairs == 0`, `self_pairs == 0`).
- **Langkah:** `630` tick; **Tahap:** `165` (`S001`–`S165`); **Skenario:** `97.200` (`10 × 9 × 5 × 4 × 6 × 9`).
- **Target output standar:** `SVG >= 6.555` (`<= 15.360 B`, `>= 6` jenis, hash unik), `manifest_entries >= 105.470`, `logic_lines_non_catalog >= 2.775`, `theory_items_unique >= 35`.

## 3. Grid Skenario & Kebijakan

- **9 Rezim Panggilan (`CALL_0`–`CALL_8`):** rendah stabil; sedang stabil; puncak harian; puncak malam akhir pekan; lonjakan insiden pendek; akuitas berekor kanan; musiman penyakit; pergeseran musim; panggilan berkorelasi klaster.
- **5 Rezim Waktu Tempuh (`ROAD_0`–`ROAD_4`):** lancar; padat sedang; padat berkala harian; gangguan berekor panjang; gangguan berkorelasi klaster.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):** `0.78`, `0.94`, `1.12`, `1.30`.
- **6 Aturan Operasi (`RULE_0`–`RULE_5`):** `NearestFirst`, `SeverityFirst`, `LoadBalanced`, `ReserveBased`, `TimeCritical`, `AdaptiveDispatch`.
- **10 Profil Gangguan (`D0`–`D9`):** `D0_Nominal`, `D1_MassCasualty`, `D2_TrafficGridlock`, `D3_ERBoarding`, `D4_CallCenterOutage`, `D5_FleetShortage`, `D6_FloodRoadClosure`, `D7_StaffSickWave`, `D8_HeatWave`, `D9_CompoundMassCasualtyGridlock`.
- **9 Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0`: kontrol baseline.
  - `POL_1`: penempatan dinamis ambulans (memperpendek `critical_response_tick`, menaikkan `idle_lost_ambulance_hour_unit`).
  - `POL_2`: pengalihan pasien antar-IGD (menurunkan `er_crowding_unit`, menaikkan `transport_time_tick`).
  - `POL_3`: triase perawat di pusat panggilan (menurunkan `unnecessary_dispatch_unit`, menaikkan `under_triage_unit`).
  - `POL_4`: jalur cepat akuitas rendah (memperpendek `low_acuity_wait_tick`, menambah beban akuitas tinggi).
  - `POL_5`: cadangan ambulans kasus kritis (pada `D1`, memperpendek `critical_response_tick`, memperpanjang `low_acuity_wait_tick`).
  - `POL_6`: helikopter untuk trauma (memperpendek tempuh jarak jauh, tergantung cuaca & biaya).
  - `POL_7`: pra-notifikasi & protokol serah terima (mempercepat serah terima, menaikkan peringatan palsu).
  - `POL_8`: paket `POL_1 + POL_7` dengan anggaran bersama.

## 4. Mekanisme Inti (Rust)

1. `triage_and_treat_patients` (`src/triage.rs`): triase & perawatan pasien IGD, pelacakan `left_without_treatment_unit`, dan kepadatan IGD.
2. `answer_and_dispatch_calls` (`src/dispatch.rs`): jawaban pusat panggilan, triase perawat (`POL_3`), dan penugasan ambulans/cadangan kritis (`POL_5`).
3. `transport_and_handover` (`src/transport.rs`): waktu tempuh ruas jalan, pengalihan IGD (`POL_2`), helikopter (`POL_6`), dan jam menganggur serah terima (`POL_1`, `POL_7`).
4. `evaluate_all_pairs` (`src/pairs.rs`): audit `1.039.380` pasangan berarah dengan bitmap pra-alokasi (`loop_allocs == 0`).

## 5. Hipotesis Terkunci, Falsifier, & 15 Kriteria A Priori

- `H1_POL5_CriticalReserveLowWait`: pada `D1_MassCasualty`, `POL_5` menurunkan `critical_response_tick` minimal `5%` dan menaikkan `low_acuity_wait_tick` minimal `3%` dibanding `POL_0`.
- `H2_POL2_DiversionTransport`: `POL_2` menurunkan `er_crowding_unit` minimal `5%` dan menaikkan `transport_time_tick` minimal `3%` dibanding `POL_0`.
- `H3_POL3_NurseTriageUnder`: `POL_3` menurunkan `unnecessary_dispatch_unit` minimal `5%` dan menaikkan `under_triage_unit` minimal `3%` dibanding `POL_0`.
- Uji interaksi `POL_1 × POL_2` dan kontrol negatif plasebo (bit-identik dengan kontrol pada jalur label-nol).
- 15 Kriteria (`C01`–`C15`) dievaluasi dinamis oleh `evaluate_criteria` di `src/stats.rs` tanpa hardcode status.
