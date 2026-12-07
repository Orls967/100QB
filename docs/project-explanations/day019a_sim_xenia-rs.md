# Day 19a — Xenia (`day019a_xenia_rs`)

**Xenia: Federasi Penerimaan Pengungsi dan Sponsor Komunitas Sintetis** (Konsep `S30`, Skala `11e15`, Bahasa Rust 2021 tanpa crate eksternal).

## 1. Ringkasan Eksekutif & Lingkup Sintetis

- **FAKTA:** Proyek berada di [projects/rust/day019a_xenia_rs](../../projects/rust/day019a_xenia_rs/README.md) dan dieksekusi penuh pada `97.200` skenario (`10 × 9 × 5 × 4 × 6 × 9`) dengan `1.020` entitas, `330` peran, `30` ekosistem, `630` tick, dan `165` tahap (`S001`–`S165`).
- **FAKTA:** Hasil biner di [results.json](../../outputs/day019a/results.json) mencatat `13/15` kriteria berstatus `tercapai` dan `2/15` berstatus `hampa` (`C12_AntiVacuousAudit`, `C13_CRNAndHypotheses`) karena `H3_POL3_DispersalAccess` memicu uji `SIM-08` (`tb = 85000000.00`, `se_min = 1.00e-9`).
- **ASUMSI:** Seluruh entitas, kapasitas hunian, kelompok bahasa abstrak `L0`–`L5`, distribusi kedatangan/lama tinggal/pencarian kerja, dan 9 kebijakan adalah konstruksi sintetis murni; bukan data empiris, bukan kebijakan suaka, dan bukan nasihat hukum atau imigrasi.
- **BATAS MODEL:** Tidak menyebut kebangsaan, etnis, agama, negara asal, lembaga, atau kota nyata.

## 2. Pembedaan Konsep `S30` & Pencarian Duplikasi

- **FAKTA:** Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` untuk kata kunci `refugee resettlement`, `community sponsorship`, `housing capacity`, `language support`, `ReceptionCenters`, `HostFamilies`, `SchoolPlaces`, dan `JobPools` menghasilkan `0` kecocokan sebelum sesi dimulai.
- **FAKTA:** Berbeda dari `day018k` (*Madang*: antrean kasus telemedisin & rujukan medis), `day018j` (*Pharos*: jaringan stasiun cuaca & asimilasi data), dan `day018c` (*Meitheal*: stok obat & kekosongan apotek), **Xenia (`S30`)** memodelkan **tiga kendala saling bergantung**: (1) kapasitas hunian terbatas, (2) kecocokan bahasa `L0`–`L5` yang menentukan akses sekolah & kerja, serta (3) pencocokan lowongan kerja bergantung bahasa dan sertifikasi keterampilan.

## 3. Arsitektur Graf, Registry, & 30 Ekosistem

- **FAKTA:** `Registry::build` di `src/registry.rs` membangkitkan `330` peran kanonis (`22` keluarga × `15` peran) dan `1.020` entitas (`ENT_0000`–`ENT_1019`, tepat `34` entitas per ekosistem) pada `10` klaster lokasi deterministik (`C0`–`C9`), dengan cakupan minimum `3` entitas per peran.
- **FAKTA:** Keempat ekosistem awal terkunci (`ReceptionCenters`, `HostFamilies`, `SchoolPlaces`, `JobPools`) dilengkapi `26` ekosistem pendukung (`LanguageClasses`, `Interpreters`, `LegalAidDesks`, `HealthScreeners`, `SponsorGroups`, `HousingAgencies`, `TemporaryShelters`, `RentalUnits`, `TransportLinks`, `ChildcareCenters`, `Employers`, `SkillCertifiers`, `MentorCircles`, `FaithCommunities`, `FoodBanks`, `CaseWorkers`, `DocumentOffices`, `BankAccessDesks`, `CommunityHalls`, `VolunteerPools`, `FundingPrograms`, `ClinicLinks`, `YouthPrograms`, `ElderCare`, `DigitalAccess`, `LocalGovernments`) di `src/ecosystems.rs`.
- **FAKTA:** `evaluate_all_pairs` di `src/pairs.rs` mengaudit seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j` menggunakan bitmap `u64` pra-alokasi (`loop_allocs = 0`, `missing_pairs = 0`, `self_pairs = 0`).

## 4. Mekanisme Inti & Tiga Neraca Independen

- **FAKTA:** Tiga neraca konservasi dihitung dari komponen proses masing-masing (bukan residu) dan terverifikasi `max_ledger_residual = 0` di seluruh `97.200` skenario:
  1. **Neraca rumah tangga (`HouseholdLedger`):** `initial_waiting + arriving = placed + withdrawn + final_waiting` (transfer internal tidak dihitung ganda).
  2. **Neraca hunian (`HousingLedger`):** `initial_vacant + released = occupied + closed + final_vacant`.
  3. **Neraca lowongan kerja (`JobLedger`):** `initial_open + posted = filled + expired + final_open`.
- **FAKTA:** Empat mekanisme inti berjalan tiap tick pada `630` tick (`3` musim × `210` tick): `match_households_to_housing` (`src/housing.rs`), `progress_language_and_schooling` (`src/language.rs`), `match_jobs_and_sponsors` (`src/jobs.rs` & `src/sponsorship.rs`), dan `evaluate_all_pairs` (`src/pairs.rs`).

## 5. Grid Skenario, Gangguan, & Sembilan Kebijakan

- **FAKTA:** Grid `97.200` skenario memadukan `10` profil gangguan (`D0_Nominal`–`D9_CompoundSurgeHousing`), `9` rezim kedatangan (`ARR_0`–`ARR_8`), `5` rezim bahasa (`LANG_0`–`LANG_4`), `4` kapasitas (`CAP_0`–`CAP_3`), `6` aturan operasi (`NeedFirst`, `WaitFirst`, `FitFirst`, `EquityFirst`, `ContinuityFirst`, `AdaptiveMatch`), dan `9` kebijakan (`POL_0`–`POL_8`).
- **HASIL:** Kedelapan tuas kebijakan (`POL_1`–`POL_8`) aktif dan berbeda substantif terhadap `POL_0` pada uji `make small` maupun full run.

## 6. Hasil Utama, Hipotesis `H1`–`H3`, Interaksi, & Plasebo

- **HASIL (`H1_POL4_NeedWaitTradeoff` — didukung, non-hampa):** Pada `D1_ArrivalSurge`, `POL_4` menurunkan `high_need_wait_tick` sebesar `68.68%` (`t_a = 45.52`, `d_a = 1.39`) dan menaikkan `low_need_wait_tick` sebesar `11.66%` (`t_b = 31.37`, `d_b = 0.95`, `se_min = 0.080`).
- **HASIL (`H2_POL5_JobLanguageTradeoff` — didukung, non-hampa):** `POL_5` menaikkan `employed_household_unit` sebesar `11.32%` (`t_a = 503.05`, `d_a = 4.84`) dan menurunkan `language_progress_unit` sebesar `26.00%` (`t_b = 343.85`, `d_b = 3.31`, `se_min = 0.805`).
- **HASIL (`H3_POL3_DispersalAccess` — `hampa` menurut `SIM-08`):** `POL_3` menurunkan `housing_wait_tick` sebesar `15.94%` (`t_a = 177.66`, `d_a = 1.71`) dan menaikkan `service_access_gap_ratio` sebesar `60.51%`, namun selisih `service_access_gap_ratio` bernilai deterministik konstan (`+0.085`) antar skenario sehingga `se_min = 1.00e-9 < 1e-6` dan `t_b = 85000000.00 > 1000`.
- **HASIL:** Interaksi `POL_1 × POL_2` (`POL_8` vs penjumlahan `POL_1 + POL_2`) menghasilkan `language_non_additivity = -741.420848` akibat perebutan kapasitas relawan bersama. Kontrol plasebo identik bit-demi-bit (`bit_identical_to_control_zero_label = true`) terhadap kontrol `POL_0` pada seed sama.

## 7. Audit 15 Kriteria & Determinisme

| Kriteria | Status | Nilai / Catatan Terukur |
|---|---|---|
| `C01_DimensionsExact` | `tercapai` | 1.020 entitas, 330 peran, 165 tahap, 97.200 skenario |
| `C02_RoleCoverageAndAssignment` | `tercapai` | `min_entitas_per_peran = 3` |
| `C03_AllPairsAudit` | `tercapai` | `1.039.380` pasangan/skenario, `missing_pairs = 0`, `self_pairs = 0` |
| `C04_ReferenceTraceValid` | `tercapai` | `ref_rows = 630`, `sentinel_rows = 180` |
| `C05_IndependentLedgersZeroResidual` | `tercapai` | `max_residual = 0` |
| `C06_FiniteAndBoundedMetrics` | `tercapai` | `non_finite = 0` |
| `C07_HandComputedFixtures` | `tercapai` | `hand_fixtures_ok = true` |
| `C08_EcosystemControlSubstantiveDiff` | `tercapai` | 30 benchmark ekosistem berbeda substantif |
| `C09_DeterminismAndWorkerParity` | `tercapai` | `run1_hash == run2_hash == 88203f2e830c67f1`, paritas `1/2/4/8` = `2931955441e2f6a4` |
| `C10_Tier11e15Volumes` | `tercapai` | `svg = 6.600` (6 jenis, `max_b = 853`), `manifest_entries = 105.500` |
| `C11_NoConstantMetricColumns` | `tercapai` | `constant_columns = 0` |
| `C12_AntiVacuousAudit` | `hampa` | 1 flag: `H3_POL3_DispersalAccess` (`tb = 85000000.00`, `se_min = 1.00e-9`) |
| `C13_CRNAndHypotheses` | `hampa` | 9 kebijakan CRN, `hyp_didukung = 2/3`, terpicu flag `H3` `hampa` |
| `C14_ArchiveAndSpecLockIntegrity` | `tercapai` | `archive_verified = true`, `spec_lock_hash` SHA-256 64 hex cocok |
| `C15_RustPortabilityAndTheory` | `tercapai` | `logic_lines_non_catalog = 2.796`, 0 crate eksternal, 0 clippy warnings |

- **FAKTA:** `spec_lock_hash = 56290ca4981f3b1ffd98e1e3af66e41723f285001d1b097aa1a3202a2ab0d1b5`, `det_csv_fnv1a = 88203f2e830c67f1`, `run1_hash = 88203f2e830c67f1`, `det_svg_fnv1a = bf2e220bafdfe993`, `small_csv_fnv1a = 2931955441e2f6a4` (identik antara profil `release` dan `dev`).

## 8. Volume Output, Arsip, & Komputasi

- **FAKTA:** Full run dengan `8` worker pada `arm64` (`rustc 1.93.1`, `cargo 1.93.1`) selesai dalam `59.430 ms` (`59,43 detik`).
- **FAKTA:** Arsip terverifikasi bit-demi-bit: `scenarios_all.csv.gz` (`5,1 MB`, `97.200` baris, `sample_mismatch = 0`), `svgs_all.tar.gz` (`319 KB`, `6.600` SVG, sebaran ukuran `338 / 417 / 853 B`, `6.600` hash unik), `manifest.txt.gz` (`254 KB`, `105.500` entri logis nyata), dan `traces/trace_sentinel.csv.gz` (`5,0 KB`).
- **FAKTA:** Penghitungan baris kode Rust: `logic_lines_total = 2.796`, `logic_lines_catalog = 0`, `logic_lines_non_catalog = 2.796`, `total_lines = 3.170`.

## 9. Landasan Teori & Pemetaan ke Fungsi Nyata (`36` Butir Unik)

Ringkasan pelaporan teori: `theory_items_total = 36`, `theory_items_unique = 36`.

1. **Konservasi Antrean Rumah Tangga:** Penjumlahan tunggu awal dan kedatangan harus tepat sama dengan penempatan, penarikan diri, dan tunggu akhir pada `HouseholdLedger::residual` di `src/housing.rs`.
2. **Konservasi Kapasitas Hunian:** Pelepasan dan penutupan tempat hunian dipisahkan dari hunian terisi oleh `HousingLedger::residual` di `src/housing.rs`.
3. **Konservasi Lowongan Kerja:** Lowongan yang kedaluwarsa dihitung independen dari lowongan terisi pada `JobLedger::residual` di `src/jobs.rs`.
4. **Pemisahan Transfer Internal:** Perpindahan antar-lokasi federasi dicatat pada `internal_transfer_household_unit` di `match_households_to_housing` agar tidak menggandakan kedatangan sistem.
5. **Prioritas Kebutuhan vs Waktu Tunggu:** Fungsi `OperatingRule::priority_score` di `src/scenarios.rs` mendefinisikan enam bobot prioritas berbeda untuk `NeedFirst` hingga `AdaptiveMatch`.
6. **Trade-off Prioritas Kebutuhan Tinggi (`POL_4`):** Pembobotan `high_share = 0.86` di `match_households_to_housing` (`src/housing.rs`) memperpendek tunggu kelompok kebutuhan tinggi sambil menggeser antrean kebutuhan rendah.
7. **Dispersal Spasial (`POL_3`):** Penambahan unit perifer di `src/model.rs` mempercepat penempatan hunian sekaligus menaikkan `service_access_gap_ratio` di `match_households_to_housing`.
8. **Perluasan Hunian Sementara (`POL_6`):** Tambahan kapasitas sementara memangkas antrean awal tetapi memperlambat rasio transisi sewa tetap (`perm_rate = 0.45`) di `src/housing.rs`.
9. **Dinamika Kelas Bahasa `L0`–`L5`:** `progress_language_and_schooling` di `src/language.rs` memodelkan penguasaan bahasa sebagai fungsi jam belajar, kapasitas juru bahasa, dan beban sponsor.
10. **Kendala Juru Bahasa Ekor Panjang:** `ScenarioParams::language_support_factor` di `src/scenarios.rs` menurunkan ketersediaan dukungan pada rezim `LANG_2`–`LANG_4` serta gangguan `D2_InterpreterShortage`.
11. **Kepadatan Sekolah & Transportasi:** Faktor `school_overcrowd` di `progress_language_and_schooling` (`src/language.rs`) menekan rasio pendaftaran saat `D5_SchoolOvercrowding` dan `D8_TransportDisruption`.
12. **Jalur Kerja Cepat vs Penguasaan Bahasa (`POL_5`):** `match_jobs_and_sponsors` (`src/jobs.rs`) menaikkan penyerapan kerja awal sementara `progress_language_and_schooling` mengurangi jam belajar bahasa.
13. **Penundaan Kerja akibat Bahasa Intensif (`POL_2`):** Penurunan penggali kerja awal (`0.88`) di `match_jobs_and_sponsors` (`src/jobs.rs`) mencerminkan alokasi waktu menuju kelas bahasa intensif.
14. **Burnout Sponsor Non-Linier:** `step_sponsorship` di `src/sponsorship.rs` memodelkan kelelahan sponsor sebagai fungsi kuadratik dari kelebihan beban di atas ambang `0.85`.
15. **Perebutan Kapasitas Relawan (`POL_1 × POL_2`):** `volunteer_contention_factor` di `step_sponsorship` (`src/sponsorship.rs`) memodelkan persaingan tenaga relawan saat perluasan sponsor dan kelas bahasa berjalan bersamaan.
16. **Lingkaran Mentor (`POL_7` & `POL_8`):** `mentor_stability_idx` di `src/sponsorship.rs` menstabilkan pendampingan rumah tangga dengan anggaran bersama pada `POL_8`.
17. **Kedaluwarsa Lowongan Kerja:** Lowongan terbuka yang tidak terisi dalam jendela waktu tertentu keluar melalui proses `expired` di `match_jobs_and_sponsors` (`src/jobs.rs`).
18. **Kedatangan Poisson & Gelombang Musiman:** `Xoshiro256Pp::sample_poisson` (`src/rng.rs`) dan `arrival_rate_for_season` (`src/scenarios.rs`) memodelkan kedatangan acak dan lonjakan antar musim.
19. **Distribusi Gamma untuk Lama Tinggal:** `Xoshiro256Pp::sample_gamma` di `src/rng.rs` dipakai dalam evaluasi benchmark ekosistem pada `compute_ecosystem_benchmark` (`src/ecosystems.rs`).
20. **Distribusi Beta untuk Peluang Kecocokan:** `Xoshiro256Pp::sample_beta` di `src/rng.rs` memodelkan peluang kecocokan terikat `[0, 1]` pada `src/ecosystems.rs`.
21. **Distribusi Weibull untuk Lama Pencarian Kerja:** `Xoshiro256Pp::sample_weibull` di `src/rng.rs` menangkap variasi durasi pencarian kerja antar ekosistem.
22. **Distribusi Kategorikal untuk Kelompok Bahasa & Ukuran:** `Xoshiro256Pp::sample_categorical` di `src/rng.rs` menyediakan pengambilan sampel diskret berbobot.
23. **PRNG Deterministik `SplitMix64 -> Xoshiro256Pp`:** `SplitMix64::next_u64` dan `Xoshiro256Pp::from_seed` di `src/rng.rs` menjamin aliran acak deterministik per skenario.
24. **Penghindaran Kontraksi FMA:** Seluruh aritmetika titik-ambang di `src/rng.rs` dan modul lain menghindari pemanggilan instruksi FMA tersambung demi kesamaan hash `release` vs `dev`.
25. **Hashing FNV-1a 64-bit:** `fnv1a_64` di `src/rng.rs` mengaudit byte CSV skenario (`det_csv_fnv1a`) dan byte SVG (`det_svg_fnv1a`) secara identik lintas arsitektur.
26. **Derau Pasangan Deterministik:** `hash_pair_noise` di `src/rng.rs` memastikan interaksi `(i, j, skenario)` bergantung pada identitas kedua entitas dan indeks skenario.
27. **Graf Penerimaan Eksplisit:** `Registry::classify_route` di `src/registry.rs` memetakan pasangan domain ke `housing_route`, `language_route`, `job_route`, `shared_cluster`, `capacity_conflict`, atau `no_process_route`.
28. **Audit Bitmap All-Pairs Berarah:** `evaluate_all_pairs` di `src/pairs.rs` memverifikasi `1.039.380` pasangan berarah per skenario memakai bitmap `u64` pra-alokasi (`PairScratch`) tanpa alokasi dalam loop.
29. **Deteksi Lubang & Sensitivitas All-Pairs:** Pengujian `inject_hole = true` di `evaluate_all_pairs` (`src/pairs.rs`) memastikan setiap pasangan terlewat terdeteksi sebagai `missing_pairs = 1`.
30. **Common Random Numbers (CRN) 9 Kebijakan:** `summarize_policies` dan `evaluate_hypotheses` di `src/stats.rs` membandingkan `POL_1`–`POL_8` terhadap `POL_0` pada pasangan grid non-kebijakan yang identik.
31. **Statistik Uji `t` Berpasangan & Cohen `d`:** `paired_t_d` di `src/stats.rs` menghitung mean selisih, `SE`, statistik `t`, dan ukuran efek `d` untuk menguji hipotesis `H1`–`H3`.
32. **Audit Anti-Hampa (`SIM-08`):** `evaluate_hypotheses` dan `evaluate_criteria` di `src/stats.rs` menandai kondisi `|t| > 1000`, `|d| > 50`, atau `SE < 1e-6` sebagai `hampa`.
33. **Kontrol Negatif Plasebo Label-Nol:** `run_scenario_core` dengan `placebo_zero_label = true` di `src/model.rs` memakai aliran PRNG identik kontrol sehingga hasilnya sama bit demi bit.
34. **Paralelisme Statis `std::thread::scope`:** `run_scenarios_parallel` di `src/lib.rs` membagi ID skenario secara statis dan menggabungkan hasil terurut ID skenario.
35. **Evaluasi Kriteria Dinamis Tanpa Hardcode:** `evaluate_criteria` di `src/stats.rs` memetakan nilai terukur terhadap ambang `SPEC.md` ke status `tercapai`, `sebagian`, `belum tercapai`, atau `hampa`.
36. **Integritas Manifest & Arsip Ramping:** `write_manifest` dan `write_scenarios_csv_and_samples` di `src/output.rs` mencatat `105.500` entri logis nyata dan menyelaraskan sampel CSV dengan `merge_scenarios.py`.

## 10. Keragaman Kode & Uji Portabilitas

- **FAKTA:** `scripts/compare_sim_code.py` mencatat `baris = 0` karena skrip tersebut hanya memindai berkas `*.c`/`*.cpp`. Penghitungan ulang hanya-baca atas berkas `*.rs` tanpa komentar menghasilkan baris domain-spesifik sebesar **87,16%** vs `day018k_madang_rs`, **86,01%** vs `day018j_pharos_rs`, dan **87,08%** vs `day018c_meitheal_rs` (seluruhnya di atas target 70%).
- **FAKTA:** Uji salinan di `/tmp/xenia_tmp_test` lulus `make selftest` (`0,03 detik`) dan `make small` (`small_csv_fnv1a = 2931955441e2f6a4`), identik dengan profil `dev` (`cargo run`). `cargo clippy --all-targets -- -D warnings` mencatat `0` peringatan dan `grep -rn mul_add src/` kosong.

## 11. Deviasi & Batas Model

1. **Status `hampa` pada `H3_POL3_DispersalAccess` (`C12`, `C13`):** Selisih `service_access_gap_ratio` antara `POL_3` dan `POL_0` di `match_households_to_housing` (`src/housing.rs`) bersifat deterministik konstan (`+0.085`) tanpa ragam stokastik antar skenario, sehingga `se_min = 1.00e-9 < 1e-6` dan `t_b = 85000000.00 > 1000`. Sesuai `SIM-08`, biner secara jujur menandai `C12` dan `C13` sebagai `hampa` (`13/15 tercapai, 2/15 hampa`), tanpa menyunting `results.json`.
2. **Trace Referensi Ringkas:** Karena trace penuh `1.039.380` pasangan melampaui batas ukuran `5 MB`, disimpan ringkasan `630` tick di `outputs/day019a/traces/trace_reference_summary.csv` serta trace sentinel terkompresi di `outputs/day019a/traces/trace_sentinel.csv.gz`.
3. **Skrip Pembanding Rust:** `scripts/compare_sim_code.py` tidak dimodifikasi; angka domain-spesifik Rust dihitung dengan skrip baca-saja terpisah tanpa komentar.
