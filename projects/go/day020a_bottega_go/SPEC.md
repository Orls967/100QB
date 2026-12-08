# SPEC.md — Bottega (`day020a`, Konsep S34, Skala `11e15`, Go 1.22+)

**Judul Proyek:** Bottega: Federasi Magang dan Pencocokan Pasar Kerja Sintetis  
**Kode Konsep:** S34 (Magang dan pencocokan pasar kerja; kapasitas magang, keahlian, dan pergantian)  
**Lingkup Sintetis:** Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data pasar kerja, upah, kebijakan ketenagakerjaan, atau panduan pelatihan dunia nyata. Calon magang dan pemberi kerja direpresentasikan sebagai kelompok abstrak tanpa kalibrasi empiris dunia nyata.

---

## 1. Dimensi Terkunci (Skala `11e15`)

| Besaran | Nilai Wajib |
|---|---:|
| Entitas (`ENT_0000`–`ENT_1019`) | 1.020 |
| Peran kanonis (`22` keluarga × `15` peran) | 330 |
| Ekosistem (`34` entitas per ekosistem) | 30 |
| Skenario faktorial (`10 × 9 × 5 × 4 × 6 × 9`) | 97.200 |
| Pasangan berarah per skenario (`1020 × 1019`) | 1.039.380 |
| Langkah waktu (`tick` abstrak, 3 musim × 210) | 630 |
| Tahap (`S001`–`S165`, kelompok `A`–`H`) | 165 |
| Kriteria a priori | 15 |
| SVG valid (`>= 6` tipe grafik, `<= 15.360` B) | ≥ 6.555 |
| Entri manifest logis | ≥ 105.470 |
| Baris logika Go non-katalog | ≥ 2.775 |
| Butir teori dokumen unik | ≥ 35 |

---

## 2. Mekanisme Inti (Fungsi Go 1.22+ Nyata)

1. `seats.AssignApprenticesToSeats` (`internal/seats/seats.go`):
   Calon magang mendaftar menurut rezim `DEM_0`–`DEM_8` (`Poisson` / `Binomial` sintetis) dan memilih kursi di `WorkshopApprentices`, `FarmApprentices`, `ClinicApprentices`, `OfficeApprentices`, serta ekosistem pendukung berdasarkan keahlian awal, jarak, panjang antrean, sinyal upah, dan aturan penempatan `RULE_0`–`RULE_5`. Calon yang menunggu melebihi ambang kesabaran mundur (`Beta(alpha, beta)`).
2. `mentoring.ProgressSkillsAndMentoring` & `skills.AdvanceAndCertifySkills` (`internal/mentoring/mentoring.go`, `internal/skills/skills.go`):
   Jam mentor yang ditawarkan (`offered_mentor_hour_unit`) dibagi terhadap batas kapasitas mentor; keahlian peserta tumbuh proporsional terhadap jam mentor yang diterima (lama hingga sertifikasi mengikuti `Gamma(k, theta)` sintetis), lalu sertifikasi diberikan saat ambang keahlian tercapai (dipengaruhi antrean penilai `SkillCertifiers` pada `D4_CertifierBacklog`).
3. `turnover.ManageTurnoverAndPlacement` (`internal/turnover/turnover.go`):
   Magang yang keluar sebelum selesai (`Weibull(k, lambda)` waktu-hingga-pergantian) menghilangkan keahlian setengah jadi (`turnover_lost_skill_unit`); kursi dibuka kembali atau disesuaikan menurut permintaan dan anggaran; magang bersertifikat ditempatkan (`placed_apprentice_unit`); jam mentor tak terpakai dicatat sebagai `idle_lost_mentor_hour_unit` (termasuk `no_show_idle_mentor_hour_unit` dan `offseason_idle_mentor_hour_unit`).
4. `pairs.EvaluateAllPairs` (`internal/pairs/pairs.go`):
   Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, menggunakan `WorkerScratch` pra-alokasi (`loop_allocs == 0`), bitmap kunjungan `1020 × 1020` bit, atribut kedua entitas, graf eksplisit `EcoGraph`, dan derau deterministik `rng.PairNoise(i, j, scenario)`. Pasangan tanpa jalur proses tetap dievaluasi dan dicatat dengan alasan `no_process_route`.

---

## 3. Unit Akuntansi & Tiga Neraca Independen

Unit diskret sintetis: `apprentice-unit`, `skill-unit`, `mentor-hour-unit`, dan `tick` abstrak. Semua komponen dihitung dari prosesnya sendiri (bukan sebagai residu), dan diuji memiliki residu nol:

1. **Neraca Magang** (`ApprenticeLedgerResidual`):
   `initial_waiting_apprentice_unit + applying_apprentice_unit = placed_apprentice_unit + dropped_apprentice_unit + final_waiting_apprentice_unit`
   Transfer internal antarkursi dalam federasi (`internal_transfer_unit`) tidak dihitung ganda sebagai pendaftar atau penempatan sistem.
2. **Neraca Keahlian** (`SkillLedgerResidual`):
   `initial_skill_pool_unit + trained_skill_unit = certified_skill_unit + turnover_lost_skill_unit + final_skill_pool_unit`
3. **Neraca Jam Mentor** (`MentorLedgerResidual`):
   `initial_free_mentor_hour_unit + offered_mentor_hour_unit = used_mentor_hour_unit + idle_lost_mentor_hour_unit + final_free_mentor_hour_unit`

---

## 4. Ekosistem (30) & Graf Magang Eksplisit (`10` Klaster)

Empat ekosistem awal terkunci: `WorkshopApprentices`, `FarmApprentices`, `ClinicApprentices`, `OfficeApprentices`.  
26 komponen sintetis: `MentorPools`, `SkillCertifiers`, `VocationalSchools`, `ApprenticeContracts`, `StipendFunds`, `WageSubsidies`, `SectorBoards`, `HiringDesks`, `JobFairs`, `CareerCounselors`, `PlacementOffices`, `LaborRegistries`, `TrainingCurricula`, `ToolLibraries`, `WorkplaceSafetyInspectors`, `TraineeHousing`, `TransportPasses`, `ChildcareSupport`, `LanguageClasses`, `RecruitmentAgents`, `EmployerAssociations`, `AlumniNetworks`, `DemandForecasters`, `PayrollDesks`, `DropoutCounselors`, `ProbationReviewers`.

Pengelompokan ke `10` klaster deterministik (`0..9`):
- `0` Agraris (`FarmApprentices`, `ToolLibraries`, `DemandForecasters`)
- `1` Bengkel & Manufaktur (`WorkshopApprentices`, `WorkplaceSafetyInspectors`, `ApprenticeContracts`)
- `2` Klinik & Kesehatan (`ClinicApprentices`, `ChildcareSupport`, `DropoutCounselors`)
- `3` Perkantoran & Jasa (`OfficeApprentices`, `PayrollDesks`, `LanguageClasses`)
- `4` Mentoring & Kurikulum (`MentorPools`, `SkillCertifiers`, `TrainingCurricula`)
- `5` Pasokan Sekolah (`VocationalSchools`, `CareerCounselors`, `AlumniNetworks`)
- `6` Pendanaan & Tunjangan (`StipendFunds`, `WageSubsidies`, `SectorBoards`)
- `7` Bursa & Rekrutmen (`JobFairs`, `RecruitmentAgents`, `LaborRegistries`)
- `8` Penempatan & Evaluasi (`HiringDesks`, `PlacementOffices`, `ProbationReviewers`)
- `9` Dukungan & Asosiasi (`TraineeHousing`, `TransportPasses`, `EmployerAssociations`)

Tipe tepi graf `EcoGraph`: `seat_route`, `shared_mentor`, `skill_link`, `placement_link`, `capacity_conflict`, dan `no_process_route`.

---

## 5. Grid Skenario (`97.200` Skenario) & Kebijakan (`POL_0`–`POL_8`)

- **9 Rezim Pendaftaran (`DEM_0`–`DEM_8`):**
  - `DEM_0` (`LowStable`): `Poisson(λ=4.0)` konstan.
  - `DEM_1` (`ModerateStable`): `Poisson(λ=7.0)` konstan.
  - `DEM_2` (`AcademicPeak`): `Poisson` dengan lonjakan musim ajaran (`1.8×` pada tick `0..55`, `210..265`, `420..475`).
  - `DEM_3` (`HarvestPeak`): `Poisson` terfokus ke klaster agraris (`2.1×` pada tick `70..130`, `280..340`, `490..550`).
  - `DEM_4` (`GradPulse`): pulsa kelulusan pendek (`2.6×` selama 20 tick per musim).
  - `DEM_5` (`RightTailSpike`): `Poisson` + lonjakan berekor kanan (`Pareto`-like multiplier deterministik).
  - `DEM_6` (`SemesterWave`): gelombang sinusoidal dua semester per 210 tick.
  - `DEM_7` (`SeasonalShift`): pergeseran beban dari bengkel/kantor ke agraris/klinik antar musim.
  - `DEM_8` (`ClusterCorrelated`): pendaftaran berkorelasi kuat pada klaster sektor tertentu.
- **5 Rezim Pasokan Kursi & Mentor (`SKL_0`–`SKL_4`):**
  - `SKL_0` (`LooseStable`): pasokan kursi & jam mentor longgar (`1.25×`).
  - `SKL_1` (`TightStable`): pasokan ketat (`0.80×`).
  - `SKL_2` (`SeasonalSupply`): fluktuasi musiman (`±25%`).
  - `SKL_3` (`HeavyTailDisruption`): gangguan pasokan berekor panjang.
  - `SKL_4` (`CorrelatedEmployerShock`): penurunan pasokan berkorelasi pada klaster pemberi kerja.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):** pengali kapasitas sintetis `{0.75, 1.00, 1.28, 1.56}` untuk jumlah kursi, jam mentor, dan anggaran tunjangan.
- **6 Aturan Penempatan (`RULE_0`–`RULE_5`):** `FirstCome`, `BestSkillFit`, `MentorAware`, `FairShare`, `SchoolReferralPriority`, `AdaptiveStipend` dengan fungsi skor prioritas berbeda bentuk.
- **10 Profil Gangguan (`D0`–`D9`):**
  - `D0_Nominal`: tanpa gangguan.
  - `D1_HarvestSeason`: menyedot calon ke kursi pertanian selama 50 tick (`150..200`).
  - `D2_MentorShortage`: jam mentor turun 45% selama 40 tick (`220..260`).
  - `D3_EmployerClosure`: klaster 1 & 3 tutup 60% kursi selama 40 tick (`180..220`).
  - `D4_CertifierBacklog`: kapasitas sertifikasi turun 50% selama satu musim (`210..420`).
  - `D5_StipendCut`: anggaran tunjangan dipotong 45% selama satu musim (`210..420`).
  - `D6_FloodClosure`: klaster 0 & 2 tutup 70% tempat kerja selama 30 tick (`300..330`).
  - `D7_CohortGraduation`: pendaftaran melonjak `2.2×` selama 30 tick (`100..130`).
  - `D8_SkillMismatch`: ambang keahlian efektif bergeser `+25%` selama satu musim (`420..630`).
  - `D9_CompoundHarvestShortage`: gabungan `D1` + `D2` (`210..260`).
- **9 Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0`: kontrol baseline.
  - `POL_1`: tunjangan dinamis menurut kekosongan kursi (menurunkan mundur, menaikkan pergantian pasca-tunjangan).
  - `POL_2`: rotasi mentoring terjadwal (menurunkan puncak beban mentor, memperpanjang tunggu calon belum memenuhi syarat).
  - `POL_3`: cadangan mentor terlatih di sektor utama (menurunkan kehilangan keahlian & puncak, menaikkan jam menganggur).
  - `POL_4`: perluasan kursi pertanian di klaster agraris (memperpendek tunggu pertanian, menaikkan jam mentor menganggur di luar musim).
  - `POL_5`: pra-pencocokan dan reservasi kursi (memperpendek tunggu penempatan, menaikkan jam mentor hilang tidak datang).
  - `POL_6`: jalur prioritas rujukan sekolah (memperpendek tunggu rujukan, memperpanjang tunggu pendaftar umum).
  - `POL_7`: subsidi transportasi dan hunian magang (menurunkan mundur secara tidak merata).
  - `POL_8`: paket `POL_2 + POL_3` dengan batas anggaran bersama.

---

## 6. Hipotesis A Priori, Falsifier, Interaksi, & Plasebo

1. `H1_POL2_PeakUnderqualWait`: pada `D2_MentorShortage`, `POL_2` menurunkan `mentor_load_peak_unit` ≥ 5% dan menaikkan `underqualified_wait_tick` ≥ 3% dibanding `POL_0`. Falsifier: salah satu arah atau ambang gagal.
2. `H2_POL5_ReservationNoShow`: `POL_5` menurunkan `placement_wait_tick` ≥ 5% dan menaikkan `no_show_idle_mentor_hour_unit` ≥ 3% dibanding `POL_0`. Falsifier: salah satu syarat gagal.
3. `H3_POL4_FarmIdle`: `POL_4` menurunkan `farm_wait_tick` ≥ 5% dan menaikkan `offseason_idle_mentor_hour_unit` ≥ 3% dibanding `POL_0`. Falsifier: salah satu arah atau ambang gagal.
4. **Interaksi `POL_1 × POL_2`:** dievaluasi melalui perbandingan efek gabungan terhadap jumlah efek tunggal (`InteractionGap`).
5. **Kontrol Negatif Plasebo:** jalur label-nol memakai aliran PRNG identik dengan `POL_0` (identik bit demi bit pada seed sama).

---

## 7. Metrik & 15 Kriteria

Metrik: `placed_apprentice_unit`, `dropped_apprentice_unit`, `certified_skill_unit`, `turnover_lost_skill_unit`, `mentor_load_peak_unit`, `placement_wait_tick`, `underqualified_wait_tick`, `farm_wait_tick`, `referral_wait_tick`, `no_show_idle_mentor_hour_unit`, `offseason_idle_mentor_hour_unit`, `training_access_gap_ratio`, `median_recovery_tick`, `pair_interaction_score`.  
Status kriteria (`C01`–`C15`) dihitung secara algoritmik dari nilai terukur terhadap ambang SPEC (`tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`). Ambang `SE >= 1e-6`, signifikansi `>= 3 SE`, dan tanda `hampa` jika `|t| > 1e3` atau `|d| > 50`.
