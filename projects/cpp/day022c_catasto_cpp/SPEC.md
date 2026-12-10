# SPEC: Catasto (S42) — Federasi Pendaftaran Tanah dan Sengketa Batas Sintetis

**Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`  
**Skala:** `11e15` (`1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan berarah per skenario, `630` tick, `165` tahap)  
**Bahasa Implementasi:** C++20 (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`)  
**Tanggal Penguncian (WITA):** `2026-12-11`

## 1. Lingkup Sintetis
Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis untuk eksplorasi mekanisme pendaftaran tanah, tumpang tindih batas, mediasi, eskalasi pengadilan, dan anggaran kantor pertanahan; bukan data pertanahan, hukum agraria, prosedur kantor pertanahan, atau putusan pengadilan dunia nyata. Persil, pemilik, dan perkara direpresentasikan sebagai kelompok abstrak (`area-unit`, `case-unit`, `budget-unit`, `tick`). Nilai parameter dipilih berdasarkan skala sintetis agar tiga kendala utama (kualitas batas, kapasitas penyelesaian, dan anggaran) berinteraksi secara terukur.

## 2. Dimensi dan Registry (30 Ekosistem × 34 Entitas)
- **Entitas:** `1.020` entitas (`ENT_0000`–`ENT_1019`), `34` per ekosistem.
- **Peran Kanonis:** `330` peran (`22` keluarga × `15` peran), setiap peran dipakai minimal `3` entitas; tiap entitas memiliki tepat `1` `role_id` dan `1` `ecosystem_id`.
- **Ekosistem (30):**
  - Empat ekosistem lahan terkunci: `RuralParcels`, `UrbanParcels`, `ForestParcels`, `CoastalParcels`.
  - Dua puluh enam komponen sintetis: `LandOffices`, `SurveyorGuilds`, `VillageHeads`, `CustomaryCouncils`, `MediationCenters`, `LandCourts`, `NotaryOffices`, `SatelliteMapping`, `DroneSurveyUnits`, `BoundaryMarkers`, `TitleInsurers`, `BankMortgages`, `TaxOffices`, `ForestAgencies`, `CoastalAuthorities`, `IrrigationBoards`, `RoadPlanners`, `HeirFamilies`, `MigrantOwners`, `CommunityMappers`, `ArchiveRooms`, `ComplaintDesks`, `LegalAidClinics`, `FeeCollectors`, `AuditUnits`, `ZoningBoards`.
- **10 Klaster Deterministik (`K0`–`K9`):** ditetapkan secara deterministik dari indeks ekosistem dan indeks entitas dalam ekosistem (`cluster_id = (eco_idx * 7 + local_idx) % 10`), bukan pasangan hash.
- **Graf Pertanahan Eksplisit:** persil terhubung ke persil tetangga lewat batas bersama (`BoundaryMarkers`, `SurveyorGuilds`, `SatelliteMapping`, `DroneSurveyUnits`); sertifikat dicatat oleh `LandOffices`, `NotaryOffices`, `ArchiveRooms` dan dijamin `BankMortgages`/`TitleInsurers`; pengaduan mengalir lewat `ComplaintDesks`, `VillageHeads`, `CustomaryCouncils` ke `MediationCenters`/`LegalAidClinics`, lalu `LandCourts`; biaya mengalir melalui `FeeCollectors` dan `AuditUnits`.

## 3. Unit Akuntansi dan Tiga Neraca Independen
Tiga musim pendaftaran sintetis selama `630` tick (`210` tick per musim). Setiap komponen dihitung dari prosesnya sendiri (bukan residu):
1. **Neraca Luas Terdaftar (`area-unit`):**
   `registered_area_unit = clean_area_unit + disputed_open_area_unit + resolved_area_unit + voided_area_unit`
2. **Neraca Perkara (`case-unit`):**
   `opened_case_unit = mediated_resolved_case_unit + court_resolved_case_unit + withdrawn_case_unit + pending_final_case_unit`
   (Eskalasi mediasi ke pengadilan adalah transfer internal; tidak dihitung ganda sebagai perkara baru.)
3. **Neraca Anggaran (`budget-unit`):**
   `initial_budget_unit + fee_income_unit = survey_cost_unit + mediation_cost_unit + court_cost_unit + admin_cost_unit + final_budget_unit`

## 4. Mekanisme Inti (Fungsi C++20 Nyata)
1. `catasto::register_parcel` (`src/parcel.cpp`): mendaftarkan persil dengan luas lognormal dan memilih metode ukur kategorikal; mencatat biaya survei dan pendapatan biaya pendaftaran.
2. `catasto::detect_overlap` (`src/boundary.cpp`): menghitung galat batas `Beta(alpha, beta)` sesuai medan (`Rural`, `Urban`, `Forest`, `Coastal`), kualitas data `DAT_0..4`, serta umur patok `Weibull(k, lambda)`; memicu tumpang tindih dan duplikasi sertifikat.
3. `catasto::open_and_mediate_dispute` (`src/dispute.cpp`): membuka pengaduan `Poisson`, menugaskan mediator menurut aturan `RULE_0..5`, memodelkan durasi mediasi `Gamma`, dan menghitung penyelesaian atau kesepakatan terpaksa.
4. `catasto::escalate_to_court` (`src/dispute.cpp` & `src/budget.cpp`): mengalihkan perkara gagal mediasi ke slot pengadilan terbatas, menghitung biaya perkara berekor berat `Lomax(alpha, scale)`, penarikan perkara, dan defisit anggaran.
5. `catasto::evaluate_all_pairs` (`src/pairs.cpp`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, per skenario dengan alasan domain (`shared_boundary`, `certificate_link`, `complaint_route`, `mediation_route`, `court_route`, `no_process_route`) menggunakan bitmap `1020 x 1020` bit per worker dan derau deterministik hash `(i, j, scenario_id)`.

## 5. Grid Skenario (97.200 Skenario) & Kebijakan
Grid faktorial penuh: `10` gangguan × `9` rezim klaim × `5` kualitas data × `4` kapasitas × `6` aturan × `9` kebijakan = `97.200` skenario.

- **9 Rezim Klaim (`CLM_0`–`CLM_8`):**
  - `CLM_0`: jarang stabil (`Poisson(lambda=1.4)`).
  - `CLM_1`: sedang stabil (`Poisson(lambda=2.6)`).
  - `CLM_2`: lonjakan pra-tanam (puncak musiman `1.8x` pada tick `40..90, 250..300, 460..510`).
  - `CLM_3`: warisan berantai (pemecahan persil `1.35x` di klaster `K1,K3,K5`).
  - `CLM_4`: korporasi lahan luas (luas rata-rata `1.7x`, laju `Poisson(2.2)`).
  - `CLM_5`: berekor berat (campuran `Poisson` + lonjakan `Lomax` 12%).
  - `CLM_6`: pola mingguan hari pelayanan (gelombang periodik periode `7` tick).
  - `CLM_7`: pergeseran tren penjualan tanah (`+0.12%` per tick).
  - `CLM_8`: klaim berkorelasi di koridor proyek jalan (`2.4x` pada klaster `K0,K2`).
- **5 Rezim Kualitas Data (`DAT_0`–`DAT_4`):**
  - `DAT_0`: arsip bersih (`err_mult=0.65`, `dup_rate=0.01`).
  - `DAT_1`: arsip sebagian rusak (`err_mult=1.10`, `dup_rate=0.04`).
  - `DAT_2`: arsip ganda lintas kantor (`err_mult=1.25`, `dup_rate=0.11`).
  - `DAT_3`: arsip hilang di satu wilayah (`err_mult=1.45` di klaster `K4,K7`, `dup_rate=0.05`).
  - `DAT_4`: pergeseran datum peta sistematis (`bias=0.045`, `err_mult=1.35`, `dup_rate=0.06`).
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):** gabungan `[pengukur, mediator, slot_pengadilan, anggaran_awal]`:
  - `CAP_0`: `[8, 6, 4, 18000]`, `CAP_1`: `[12, 9, 6, 26000]`, `CAP_2`: `[16, 12, 9, 36000]`, `CAP_3`: `[22, 16, 12, 48000]`.
- **6 Aturan Penanganan (`RULE_0`–`RULE_5`):**
  - `RULE_0_FirstFiled`: FIFO menurut tick pengaduan.
  - `RULE_1_LargestAreaFirst`: prioritas `area_unit` terbesar.
  - `RULE_2_OldestCaseFirst`: prioritas usia perkara terbesar.
  - `RULE_3_ProtectSmallholders`: bobot prioritas `2.2x` untuk persil `<= 60 area-unit`.
  - `RULE_4_MediationFirst`: prioritas perkara dengan skor kedekatan klaim tertinggi.
  - `RULE_5_CostMinimizing`: prioritas rasio `biaya_estimasi / luas` terendah.
- **10 Profil Gangguan (`D0`–`D9`):**
  - `D0_Nominal`: tanpa gangguan.
  - `D1_SubsidenceShift`: pergeseran patok di `K0,K1` selama `40` tick (`+45%` galat batas).
  - `D2_FloodErasesMarkers`: banjir menghapus patok pesisir (`CoastalParcels`) selama `35` tick (`+60%` galat).
  - `D3_MassRegistrationDrive`: kedatangan pendaftaran `+65%` selama `30` tick.
  - `D4_InheritanceWave`: gelombang warisan memecah persil selama `30` tick (`+40%` klaim kecil).
  - `D5_ConcessionOverlap`: tumpang tindih konsesi di `ForestParcels` selama `35` tick (`+55%` tumpang tindih).
  - `D6_SurveyorStrike`: kapasitas pengukur `-45%` selama `30` tick.
  - `D7_DigitizationGlitch`: duplikasi sertifikat `+120%` selama `40` tick.
  - `D8_CourtBacklog`: kapasitas slot pengadilan `-50%` sepanjang musim pertama (`210` tick).
  - `D9_CompoundFloodBacklog`: gabungan `D2` dan `D8`.
- **9 Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0`: kontrol baseline.
  - `POL_1`: pemetaan partisipatif komunitas (biaya survei `-28%`, galat batas `+18%`, sengketa informal `+14%`).
  - `POL_2`: mediasi wajib pra-pengadilan (eskalasi pengadilan `-24%`, durasi penyelesaian `+15%`, rasio terpaksa `+8%`).
  - `POL_3`: survei satelit & drone (biaya `-24%`, galat batas di `Rural`/`Urban` `-18%`, tetapi di `Forest`/`Coastal` `+16%` akibat kanopi & pasang surut).
  - `POL_4`: dana penjamin hak milik (kerugian pemilik `-30%`, pengaduan oportunistik `+12%`).
  - `POL_5`: pembebasan biaya petani kecil (pendaftaran petani kecil `+18%`, pendapatan biaya pendaftaran berkurang sehingga defisit anggaran naik).
  - `POL_6`: pengakuan dewan adat (sengketa di `RuralParcels` `-22%`, tumpang tindih sertifikat formal `+14%`).
  - `POL_7`: digitalisasi arsip bertahap (sertifikat ganda `-35%`, biaya admin transisi `+15%` & galat awal `+6%`).
  - `POL_8`: paket `POL_2 + POL_3` dengan anggaran bersama (kapasitas anggaran efektif `-6%`).

## 6. Metrik Domain dan Batas Model
Kolom metrik CSV (`15` metrik domain + metadata + `3` residu neraca + `3` kolom audit pasangan):
- `overlap_area_ratio` (`[0, 1]`), `dispute_open_peak_unit` (`>= 0`), `resolution_time_tick` (`>= 0`), `court_case_unit` (`>= 0`), `mediation_success_ratio` (`[0, 1]`), `boundary_error_ratio` (`[0, 1]`), `survey_cost_unit` (`>= 0`), `smallholder_filing_ratio` (`[0, 1]`), `budget_deficit_unit` (`>= 0`), `duplicate_title_unit` (`>= 0`), `owner_loss_unit` (`>= 0`), `backlog_clear_tick` (`>= 0`), `registered_area_total` (`>= 0`), `opened_cases_total` (`>= 0`), `fee_income_total` (`>= 0`).

## 7. Hipotesis, Falsifier, Interaksi, dan Plasebo
Nilai kritis normal invers akurasi penuh: `z_95 = 1.959963984540054`, `z_crit = 3.8905918864131213` (`alpha = 1e-4` dua sisi). Lantai SE `>= 1e-6`; flag `hampa` jika `|t| > 1e3` atau `|d| > 50` atau `se < 1e-6`.
1. **`H1_POL2_MediationCourtTime`**: pada `D8`, `POL_2` menurunkan `court_case_unit` minimal `10%`, tetapi menaikkan `resolution_time_tick` minimal `5%` dibanding `POL_0`. Falsifier: salah satu arah/ambang gagal.
2. **`H2_POL3_SurveyBiasByTerrain`** (pembalikan tanda menurut medan): `POL_3` menurunkan `boundary_error_ratio` minimal `8%` pada `RuralParcels` dan `UrbanParcels`, tetapi menaikkan `boundary_error_ratio` minimal `3%` pada `ForestParcels` dan `CoastalParcels` dibanding `POL_0`. Falsifier: salah satu kelompok medan gagal arah/ambang.
3. **`H3_POL5_FeeWaiverAccessBudget`**: pada `D3`, `POL_5` menaikkan `smallholder_filing_ratio` minimal `6%`, tetapi menaikkan `budget_deficit_unit` minimal `4%` dibanding `POL_0`. Falsifier: salah satu syarat gagal.
- **Interaksi `POL_2 × POL_6`:** diuji pada `court_case_unit` dan `resolution_time_tick` terhadap efek aditif `POL_2 + POL_6`.
- **Plasebo Negatif:** memakai aliran PRNG identik kontrol (`POL_0`) dengan label acak; pada jalur label-nol identik bit-demi-bit.

## 8. Ambang 15 Kriteria (C01–C15)
- `C01`: dimensi tepat (`1020`, `330`, `30`, `630`, `165`, `97200`).
- `C02`: semua `330` peran terpakai `>= 3` kali; tiap entitas tepat `1` peran & `1` ekosistem.
- `C03`: `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0`, kontrol lubang (`missing==1`) & sensitivitas pasangan lulus.
- `C04`: trace referensi & sentinel valid dengan tick non-menurun.
- `C05`: ketiga neraca independen residu `0`.
- `C06`: semua metrik finite dan dalam batas.
- `C07`: 5 fixture hitung tangan cocok (tumpang tindih, mediasi sukses/eskalasi, biaya perkara, galat batas, dan 3 neraca).
- `C08`: benchmark kontrol `30` ekosistem berbeda secara substantif (`30/30`).
- `C09`: 2 full run identik (`run1_hash == run2_hash`) dan paritas worker `1/2/4/8`.
- `C10`: `97200` baris CSV, `>= 6555` SVG (`>= 6` jenis, `<= 15360` B, hash unik), manifest `>= 127020` (`tercapai`), `105470..127019` (`sebagian`), `< 105470` (`belum tercapai`).
- `C11`: `constant_columns == 0` pada kolom metrik.
- `C12`: `vacuous_flags` kosong (atau flag berstatus `hampa`) dan detektor `hampa` teruji nyata.
- `C13`: `9` kebijakan aktif, `H1`–`H3` lulus & non-hampa, interaksi `POL_2 × POL_6` & plasebo diuji.
- `C14`: verifikasi bit-per-bit `merge_scenarios.py verify 022c` & `bundle_svgs.py verify 022c` keluar `0`, serta `spec_lock_hash` cocok `SPEC.md`.
- `C15`: portabilitas `-O0` vs `-O2` & `/tmp` (`selftest_only` -> `sebagian`), `loop_allocs == 0`, `<= 60` berkas terlacak, `logic_lines_non_catalog` (`>= 3071` `tercapai`, `2775..3070` `sebagian`, `< 2775` `belum tercapai`; status akhir adalah minimum tingkat portabilitas dan baris logika).
