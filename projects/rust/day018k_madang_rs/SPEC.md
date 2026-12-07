# SPEC — Madang (day018k, Konsep S28, Rust 2021, Skala 11e15)

## 1. Lingkup Sintetis
Seluruh entitas, parameter, distribusi, kapasitas, kebijakan, dan keluaran adalah asumsi model sintetis untuk eksperimen komputasional; bukan data klinis, panduan medis, atau perencanaan layanan kesehatan dunia nyata.

## 2. Dimensi Terkunci (`11e15`)
- Entitas: `1.020` (`ENT_0000`–`ENT_1019`)
- Peran kanonis: `330` (`22` keluarga × `15` peran; setiap peran dipakai minimal `3` entitas)
- Ekosistem: `30` (`34` entitas per ekosistem):
  `VillageClinics`, `HealthPosts`, `ReferralHospitals`, `MobileUnits`, `TeleconsultHubs`, `SpecialistPools`, `SatelliteLinks`, `MobileNetworks`, `SolarClinics`, `PharmacyStores`, `LabCorners`, `CommunityHealthWorkers`, `AmbulanceBases`, `AirTransfers`, `TriageDesks`, `BedWards`, `MaternityWards`, `Dispensaries`, `VaccinationTeams`, `MedicalSupplyDepots`, `PatientRegistries`, `FundingPrograms`, `TrainingCenters`, `RoadSegments`, `RiverCrossings`, `WeatherMonitors`, `EmergencyDesks`, `CommunityLeaders`, `DataServers`, `TransportVouchers`.
- Klaster layanan: `10` klaster deterministik (`CLU_00`–`CLU_09`).
- Graf layanan eksplisit (`Registry::build`): pasien tiba di `HealthPosts`/`VillageClinics`/`MobileUnits`/`Dispensaries`, konsultasi lewat `SatelliteLinks`/`MobileNetworks` ke `TeleconsultHubs`/`SpecialistPools`, eskalasi masuk antrean rujukan ke `ReferralHospitals`/`BedWards`/`MaternityWards`, dan transfer oleh `AmbulanceBases`/`AirTransfers` melalui `RoadSegments`/`RiverCrossings`.
- Pasangan berarah per skenario: `1.039.380` (`1020 × 1019`, `self_pairs = 0`).
- Langkah waktu: `630` tick dalam 3 musim penyakit sintetis (`0..210`, `210..420`, `420..630`).
- Tahap wajib: `165` (`S001`–`S165`).

## 3. Tiga Neraca Konservasi Independen (Residu Wajib = 0)
1. **Neraca kasus (`case-unit`)**:
   `initial_waiting_case_unit + arriving_case_unit = resolved_local_case_unit + escalated_case_unit + abandoned_case_unit + final_waiting_case_unit`
2. **Neraca rujukan (`referral-unit`)**:
   `initial_referral_queue_unit + submitted_referral_unit = admitted_referral_unit + expired_referral_unit + final_referral_queue_unit`
3. **Neraca jam ambulans (`ambulance-hour-unit`)**:
   `initial_available_ambulance_hour_unit + replenished_ambulance_hour_unit = used_ambulance_hour_unit + idle_lost_ambulance_hour_unit + final_available_ambulance_hour_unit`

## 4. Mekanisme Inti Rust (`src/`)
1. `triage_and_consult_remotely` (`src/consult.rs`): triase keparahan (ringan/sedang/berat), penyelesaian konsultasi lokal sesuai konektivitas & kapasitas spesialis, eskalasi kasus berat/tak selesai, dan pencatatan kasus ditinggalkan saat melebihi batas tunggu.
2. `route_and_queue_referrals` (`src/referral.rs`): antrean rujukan berbasis aturan prioritas (`RULE_0`–`RULE_5`), kapasitas tempat tidur bangsal, dan kedaluwarsa rujukan.
3. `dispatch_ambulances_and_transfer` (`src/dispatch.rs`): pengiriman ambulans sesuai prioritas, ketersediaan jam ambulans, serta kondisi `RoadSegments`/`RiverCrossings`; jam tak terpakai tercatat sebagai `idle_lost_ambulance_hour_unit`.
4. `evaluate_all_pairs` (`src/pairs.rs`): evaluasi `1.039.380` pasangan berarah `(i,j)` (`i != j`) dengan alasan domain (`no_process_route`, `shared_link`, `referral_route`, `transfer_route`, `local_resolution`, `capacity_conflict`), bergantung pada atribut kedua entitas dan `pair_hash_noise(i, j, scenario_id)`.

## 5. Grid Skenario (97.200 Skenario)
`10 gangguan × 9 rezim kasus × 5 rezim konektivitas × 4 kapasitas × 6 aturan × 9 kebijakan = 97.200`.
- **9 Rezim Kasus (`CASE_0`–`CASE_8`)**: rendah stabil, sedang stabil, musiman penyakit, lonjakan wabah pendek, keparahan berekor kanan, klaster kehamilan, kasus kronis stabil, pergeseran musim, kasus berkorelasi pada klaster desa.
- **5 Rezim Konektivitas (`CONN_0`–`CONN_4`)**: stabil baik, stabil lemah, putus-putus harian, gangguan berekor panjang, gangguan berkorelasi pada satu klaster tautan.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: gabungan kapasitas spesialis (`spec_cap`: `28/42/58/76`), tempat tidur (`bed_cap`: `20/30/42/56`), dan jam ambulans/tick (`amb_hr_per_tick`: `26/38/52/68`).
- **6 Aturan Operasi (`RULE_0`–`RULE_5`)**: `SeverityFirst`, `WaitFirst`, `CostFirst`, `EquityFirst`, `ContinuityFirst`, `AdaptiveTriage`.
- **10 Gangguan (`D0`–`D9`)**: `D0_Nominal`, `D1_OutbreakSurge` (klaster 0..2, 50 tick), `D2_ConnectivityOutage` (klaster 3..5, 40 tick), `D3_RoadFlood` (40 tick), `D4_SpecialistShortage` (1 musim), `D5_AmbulanceBreakdown` (1 musim), `D6_BedCapacityCut` (1 musim), `D7_PowerOutage` (klaster 0..2, 30 tick), `D8_FundingGap` (1 musim), `D9_CompoundOutbreakFlood` (`D1 + D3`).
- **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0_Control`, `POL_1_TeleconsultExpand`, `POL_2_ChwTriage`, `POL_3_AmbulancePreposition`, `POL_4_SeverityReferral`, `POL_5_MobileUnits`, `POL_6_StoreAndForward`, `POL_7_RegionalBedPool`, `POL_8_ComboTeleStoreForward`.

## 6. Hipotesis A Priori, Interaksi, & Falsifier
- `H1_POL1_TeleReferralLoad`: pada `D1_OutbreakSurge`, `POL_1` menurunkan `escalated_case_unit` `>= 5%` dan menaikkan `connectivity_load_unit` `>= 3%` vs `POL_0` (`|t| >= 3.0`). Falsifier: salah satu arah/ambang gagal.
- `H2_POL4_SeverityWait`: `POL_4` menurunkan `severe_wait_tick` `>= 5%` dan menaikkan `mild_wait_tick` `>= 3%` vs `POL_0` (`|t| >= 3.0`). Falsifier: salah satu syarat gagal.
- `H3_POL3_PrepositionIdle`: `POL_3` menurunkan `transfer_delay_tick` `>= 5%` dan menaikkan `idle_lost_ambulance_hour_unit` `>= 3%` vs `POL_0` (`|t| >= 3.0`). Falsifier: salah satu arah/ambang gagal.
- Interaksi `POL_1 × POL_2`: diuji via efek substitusi eskalasi (`POL_1` vs `POL_2` vs komposit).
- Plasebo kontrol negatif: jalur label-nol identik bit dengan `POL_0`.
