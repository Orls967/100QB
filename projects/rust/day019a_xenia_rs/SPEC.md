# SPEC — Xenia (`day019a_xenia_rs`, Konsep S30, Skala `11e15`)

## 1. Lingkup Sintetis & Prinsip Akuntansi

Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil pada `Xenia` adalah **asumsi model sintetis abstrak**; bukan data nyata, bukan kebijakan suaka, bukan nasihat hukum atau imigrasi, dan bukan panduan penempatan dunia nyata. Tidak ada penyebutan kebangsaan, etnis, agama, negara asal, lembaga, program, atau kota nyata. Kelompok bahasa dimodelkan sebagai kelas abstrak `L0`–`L5`.

Unit akuntansi diskret sintetis:
- `household-unit`: satuan rumah tangga abstrak (ukuran 1–6 anggota, sebagian memiliki anak usia sekolah).
- `housing-place-unit`: satuan kapasitas hunian sementara, keluarga inang, atau unit sewa.
- `job-place-unit`: satuan lowongan kerja sintetis pada kolam kerja dan pemberi kerja.
- `tick`: langkah waktu diskret abstrak (630 tick dalam 3 musim penerimaan sintetis @ 210 tick).

Tiga neraca konservasi independen (setiap komponen dihitung dari prosesnya sendiri, bukan residu):
1. **Neraca rumah tangga:**
   `initial_waiting_household_unit + arriving_household_unit = placed_household_unit + withdrawn_household_unit + final_waiting_household_unit`
   (Transfer antar-lokasi internal dalam federasi tidak dihitung ganda sebagai kedatangan maupun penempatan sistem.)
2. **Neraca hunian:**
   `initial_vacant_housing_place_unit + released_housing_place_unit = occupied_housing_place_unit + closed_housing_place_unit + final_vacant_housing_place_unit`
3. **Neraca lowongan kerja:**
   `initial_open_job_place_unit + posted_job_place_unit = filled_job_place_unit + expired_job_place_unit + final_open_job_place_unit`

## 2. Dimensi Skala `11e15`

- **Entitas:** 1.020 (`ENT_0000`–`ENT_1019`), terbagi ke 10 klaster sintetis (`C0`–`C9`) secara deterministik (`eco_idx % 10`, offset peran).
- **Peran kanonis:** 330 (22 keluarga peran × 15 peran per keluarga); seluruh peran dipakai minimal 3 entitas.
- **Ekosistem:** 30 ekosistem tepat (masing-masing 34 entitas):
  `ReceptionCenters`, `HostFamilies`, `SchoolPlaces`, `JobPools`, `LanguageClasses`, `Interpreters`, `LegalAidDesks`, `HealthScreeners`, `SponsorGroups`, `HousingAgencies`, `TemporaryShelters`, `RentalUnits`, `TransportLinks`, `ChildcareCenters`, `Employers`, `SkillCertifiers`, `MentorCircles`, `FaithCommunities`, `FoodBanks`, `CaseWorkers`, `DocumentOffices`, `BankAccessDesks`, `CommunityHalls`, `VolunteerPools`, `FundingPrograms`, `ClinicLinks`, `YouthPrograms`, `ElderCare`, `DigitalAccess`, `LocalGovernments`.
- **Pasangan berarah per skenario:** 1.039.380 (`1020 × 1019`), tanpa self-pairs (`self_pairs == 0`, `missing_pairs == 0`).
- **Langkah waktu:** 630 tick (3 musim × 210 tick).
- **Tahap wajib:** 165 tahap (`S001`–`S165`) dalam 8 kelompok A–H.
- **Grid skenario:** `10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario.
- **Target output ramping:** `SVG >= 6.555` (`<= 15.360 B`, `>= 6` jenis grafik, seluruh hash unik), `manifest_entries >= 105.470` (entri logis nyata), `logic_lines_non_catalog >= 2.775`, `theory_items >= 35`.

## 3. Grid Skenario & Kebijakan

- **9 Rezim Kedatangan (`ARR_0`–`ARR_8`):**
  - `ARR_0`: rendah stabil (Poisson `lambda=8.0` unit/musim-klaster, sebaran seragam).
  - `ARR_1`: sedang stabil (Poisson `lambda=12.0`).
  - `ARR_2`: gelombang musiman (`lambda` sinusoidal antarmusim `8.0..18.0`).
  - `ARR_3`: lonjakan pendek (pulsa 30 tick dengan `2.2x` laju dasar).
  - `ARR_4`: ukuran rumah tangga berekor kanan (kategorikal bobot tinggi pada ukuran 4–6 dan rasio kebutuhan tinggi lebih besar).
  - `ARR_5`: klaster satu kelompok bahasa (`70%` kedatangan berpusat pada `L0`–`L1`).
  - `ARR_6`: kedatangan stabil campuran (campuran seimbang 6 kelompok `L0`–`L5`).
  - `ARR_7`: pergeseran musim (gradien naik antar musim 1→2→3).
  - `ARR_8`: kedatangan berkorelasi pada satu klaster lokasi (`C0`–`C2` menerima `2.1x` pangsa kedatangan).
- **5 Rezim Dukungan Bahasa (`LANG_0`–`LANG_4`):**
  - `LANG_0`: dukungan kuat merata (faktor juru bahasa `1.30`, akses kelas merata).
  - `LANG_1`: dukungan sedang (faktor `1.00`).
  - `LANG_2`: dukungan timpang antar kelompok bahasa (`L0`–`L1` mendapat `0.62x`, `L4`–`L5` mendapat `1.15x`).
  - `LANG_3`: kekurangan juru bahasa berekor panjang (varians gamma ekor panjang, faktor efektif `0.74`).
  - `LANG_4`: kekurangan berkorelasi pada satu klaster lokasi (klaster target `0.55x`).
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):**
  - Pengali kapasitas sintetis gabungan (hunian, sekolah, lowongan kerja): `CAP_0 = 0.78`, `CAP_1 = 0.94`, `CAP_2 = 1.10`, `CAP_3 = 1.28`.
- **6 Aturan Operasi (`RULE_0`–`RULE_5`):**
  - `RULE_0_NeedFirst`: prioritas `w = 2.0 * need_score + 0.3 * wait_norm`.
  - `RULE_1_WaitFirst`: prioritas `w = 2.1 * wait_norm + 0.25 * need_score`.
  - `RULE_2_FitFirst`: prioritas `w = 1.8 * lang_skill_fit + 0.4 * sponsor_compat`.
  - `RULE_3_EquityFirst`: prioritas `w = 1.5 * cluster_equity_deficit + 0.5 * need_score`.
  - `RULE_4_ContinuityFirst`: prioritas `w = 1.6 * continuity_chain + 0.4 * wait_norm`.
  - `RULE_5_AdaptiveMatch`: kombinasi adaptif bergantung rasio okupansi hunian & tingkat bahasa.
- **10 Profil Gangguan (`D0`–`D9`, asumsi sintetis):**
  - `D0_Nominal`: tanpa gangguan tambahan.
  - `D1_ArrivalSurge`: lonjakan kedatangan pada klaster `C0`–`C2` sebesar `+85%` selama 50 tick (`tick 120..170`).
  - `D2_InterpreterShortage`: kapasitas juru bahasa turun `55%` selama 40 tick (`tick 180..220`).
  - `D3_HousingClosure`: penutupan `30%` hunian sementara selama 40 tick (`tick 210..250`).
  - `D4_JobDownturn`: lowongan baru turun `42%` selama 1 musim (`tick 210..420`).
  - `D5_SchoolOvercrowding`: kapasitas `SchoolPlaces` pada klaster `C0`–`C2` tertekan `45%` selama 1 musim (`tick 210..420`).
  - `D6_FundingCut`: anggaran program dipotong `32%` selama 1 musim (`tick 210..420`).
  - `D7_SponsorDropout`: `35%` sponsor berhenti serentak selama 30 tick (`tick 300..330`).
  - `D8_TransportDisruption`: hambatan jarak/transportasi sekolah & kerja `+48%` selama 30 tick (`tick 360..390`).
  - `D9_CompoundSurgeHousing`: gabungan `D1` (`+65%` kedatangan 50 tick) dan `D3` (`25%` penutupan hunian 40 tick).
- **9 Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0`: kontrol baseline.
  - `POL_1`: perluasan pemasangan sponsor (menaikkan penempatan hunian & kecocokan sponsor, tetapi meningkatkan beban dan burnout sponsor).
  - `POL_2`: kelas bahasa intensif (menaikkan kemajuan bahasa, tetapi mengurangi jam pencarian kerja awal dan menunda pekerjaan awal).
  - `POL_3`: penyebaran ke kota kecil/klaster perifer (memperpendek waktu tunggu hunian, tetapi memperlebar kesenjangan akses layanan).
  - `POL_4`: prioritas rumah tangga berkebutuhan tinggi (memperpendek tunggu kebutuhan tinggi, tetapi memperpanjang tunggu kebutuhan rendah pada kapasitas tetap).
  - `POL_5`: jalur kerja cepat (menaikkan `employed_household_unit` awal, tetapi menurunkan jam kelas bahasa dan `language_progress_unit`).
  - `POL_6`: perluasan hunian sementara (memangkas antrean tunggu awal, tetapi menaikkan biaya dan menunda transisi ke hunian tetap).
  - `POL_7`: lingkaran mentor (menstabilkan rumah tangga terdampingi dengan manfaat tidak merata antarklaster).
  - `POL_8`: paket `POL_2 + POL_7` dengan anggaran relawan/dana bersama (tidak dipaksakan terbaik).

## 4. Mekanisme Inti (Rust)

1. `match_households_to_housing` (`src/housing.rs`): menempatkan rumah tangga menurut kebutuhan, ukuran, kapasitas hunian (`TemporaryShelters`, `HostFamilies`, `RentalUnits`), dan sponsor; menghitung `released_housing_place_unit` dan `closed_housing_place_unit` terpisah.
2. `progress_language_and_schooling` (`src/language.rs`): mengisi `LanguageClasses` dan `SchoolPlaces` sesuai `Interpreters`, jam belajar, kelompok `L0`–`L5`, dan beban sponsor.
3. `match_jobs_and_sponsors` (`src/jobs.rs` & `src/sponsorship.rs`): mencocokkan lowongan `JobPools`/`Employers` berdasarkan bahasa, sertifikasi keterampilan, dan akses transportasi; memodelkan burnout sponsor dan kedaluwarsa lowongan.
4. `evaluate_all_pairs` (`src/pairs.rs`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, mencatat alasan domain (`housing_route`, `language_route`, `job_route`, `shared_cluster`, `capacity_conflict`, `no_process_route`), dan mengaudit bitmap pasangan.

## 5. Hipotesis Terkunci, Falsifier, & 15 Kriteria A Priori

- `H1_POL4_NeedWaitTradeoff`: pada `D1_ArrivalSurge`, `POL_4` menurunkan `high_need_wait_tick` minimal `5%` dan menaikkan `low_need_wait_tick` minimal `3%` dibanding `POL_0` (masing-masing `|z| >= 3.0`, `SE >= 1e-6`, tidak `hampa`). Falsifier: salah satu arah atau ambang gagal.
- `H2_POL5_JobLanguageTradeoff`: `POL_5` menaikkan `employed_household_unit` minimal `5%` dan menurunkan `language_progress_unit` minimal `3%` dibanding `POL_0` (`|z| >= 3.0`, tidak `hampa`). Falsifier: salah satu syarat gagal.
- `H3_POL3_DispersalAccess`: `POL_3` menurunkan `housing_wait_tick` minimal `5%` dan menaikkan `service_access_gap_ratio` minimal `3%` dibanding `POL_0` (`|z| >= 3.0`, tidak `hampa`). Falsifier: salah satu arah atau ambang gagal.
- Interaksi `POL_1 × POL_2` diuji pada kapasitas relawan bersama (`non-additivity` dilaporkan jujur).
- Kontrol negatif plasebo memakai aliran PRNG identik kontrol (`seed` sama → metrik identik bit-demi-bit pada jalur label-nol; saat dijalankan di sentinel, efek plasebo diuji agar tidak signifikan palsu).

15 Kriteria (dievaluasi dinamis oleh `evaluate_criteria` di `src/stats.rs`, tanpa hardcode):
- `C01_DimensionsExact`: 1.020 entitas, 330 peran, 30 ekosistem, 630 tick, 165 tahap, 97.200 skenario.
- `C02_RoleCoverageAndAssignment`: tiap peran dipakai >= 3 entitas; tiap entitas tepat 1 peran & 1 ekosistem.
- `C03_AllPairsAudit`: 1.039.380 pasangan teramati per skenario, `missing_pairs == 0`, `self_pairs == 0`, uji lubang & sensitivitas lulus.
- `C04_ReferenceTraceValid`: trace referensi mencakup seluruh pasangan unik serta event/tick sah.
- `C05_IndependentLedgersZeroResidual`: residu nol pada ketiga neraca (rumah tangga, hunian, lowongan).
- `C06_FiniteAndBoundedMetrics`: seluruh metrik finite dan dalam rentang domain.
- `C07_HandComputedFixtures`: fixture hitung tangan penempatan, bahasa, kerja, dan neraca cocok.
- `C08_EcosystemControlSubstantiveDiff`: 30 benchmark ekosistem berbeda substantif.
- `C09_DeterminismAndWorkerParity`: `run1_hash == run2_hash == det_csv_fnv1a` dan paritas worker 1/2/4/8 identik.
- `C10_Tier11e15Volumes`: `scenarios == 97.200`, `svg_count >= 6.555` (`<= 15.360 B`, `>= 6` jenis, hash unik), `manifest_entries >= 105.470`.
- `C11_NoConstantMetricColumns`: `constant_columns == 0` pada seluruh kolom metrik.
- `C12_AntiVacuousAudit`: `vacuous_flags` kosong (bila ada flag, status `hampa` sesuai SIM-08).
- `C13_CRNAndHypotheses`: 9 entri `policy_crn_summary`, `SE >= 1e-6`, status H1–H3 & `POL_1×POL_2` & plasebo dilaporkan jujur.
- `C14_ArchiveAndSpecLockIntegrity`: arsip CSV/SVG terverifikasi bit-demi-bit dan `spec_lock_hash` cocok SHA-256 `SPEC.md`.
- `C15_RustPortabilityAndTheory`: 0 crate eksternal, 0 peringatan clippy, 0 `mul_add`, `small` `release == dev`, `logic_lines_non_catalog >= 2.775`, `theory_items_unique >= 35`.
