# Penjelasan Proyek `day018k`: Madang — Federasi Telemedisin Pedesaan dan Rujukan Sintetis (Rust 2021, S28, Skala 11e15)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **ID Sesi**: `day018k` (Sesi README ke-130, tanggal WITA `2026-12-07`, bahasa Rust 2021 tanpa crate eksternal, `#![forbid(unsafe_code)]`).
- **FAKTA**: Proyek `projects/rust/day018k_madang_rs/` mengimplementasikan simulasi federasi S28 (**Madang**: telemedisin pedesaan dan rujukan; konektivitas, antrean rujukan, dan ambulans) dengan `1.020` entitas (`ENT_0000`–`ENT_1019`), `330` peran (`22×15`), `30` ekosistem (`34` entitas/ekosistem, diawali `VillageClinics`, `HealthPosts`, `ReferralHospitals`, `MobileUnits`), `630` tick dalam tiga musim penyakit sintetis, `165` tahap (`S001`–`S165`), `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah per skenario (`self_pairs=0`), `6.600` berkas SVG valid XML (`6` jenis grafik, seluruhnya `<= 15.360 B`), `153.617` byte manifest (`6.666` entri), dan `2.785` baris logis Rust (`3.059` total).
- **HASIL**: Dua *full run* (`--workers 8`, Run 1 `52.578 ms` & Run 2 `--hash-only` `50.841 ms`) menghasilkan `det_csv_fnv1a = cd07f49b85f28a47`, `run1_hash = cd07f49b85f28a47`, `run2_hash = cd07f49b85f28a47`, `det_svg_fnv1a = f801255372d0f324`, `small_csv_fnv1a = beda7a5f54a9bc2b`, paritas worker `1/2/4/8` (`beda7a5f54a9bc2b`, `282 ms` → `151 ms` → `94 ms` → `74 ms`), serta median benchmark `small` `76 ms` (MAD `1 ms`). `spec_lock_hash = e2b2576b4985aaa081fd0129f20fa4887ae7e9f0b0509a951fa50b0826b1f171`.
- **ASUMSI & BATAS MODEL**: Seluruh entitas, parameter, distribusi, kapasitas, kebijakan, dan hasil adalah asumsi model sintetis untuk eksperimen komputasional; bukan data klinis, panduan medis, atau perencanaan layanan kesehatan dunia nyata.

## 2. Masalah, Tujuan, & Mekanisme Inti (`SIM-14`)

Inti model Madang adalah **tiga antrean yang saling bergantung**: antrean konsultasi (konektivitas dan spesialis), antrean rujukan (tempat tidur rumah sakit), dan antrean transfer (ambulans dan kondisi jalan), dengan keparahan kasus menentukan prioritas tunggu.
Empat mekanisme inti Rust di `src/`:
1. `triage_and_consult_remotely` (`src/consult.rs`): menerima kedatangan kasus (`evaluate_connectivity_and_arrivals` di `src/connectivity.rs`), melakukan triase, menyelesaikan konsultasi jarak jauh sesuai kualitas tautan dan kapasitas spesialis, mengekskalasi kasus tak selesai, dan mencatat kasus ditinggalkan saat melebihi ambang tunggu.
2. `route_and_queue_referrals` (`src/referral.rs`): mengantrekan rujukan ke bangsal rumah sakit menurut enam aturan prioritas (`RULE_0`–`RULE_5`) dan kapasitas tempat tidur, serta mencatat rujukan kedaluwarsa (`expired_referral_unit`).
3. `dispatch_ambulances_and_transfer` (`src/dispatch.rs`): mengirimkan ambulans melintasi ruas jalan dan penyeberangan sesuai jam ambulans tersedia; jam yang tidak terpakai pada akhir giliran tercatat sebagai `idle_lost_ambulance_hour_unit`.
4. `evaluate_all_pairs` (`src/pairs.rs`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i,j)` (`i != j`) menggunakan atribut kedua entitas dan derau deterministik `pair_hash_noise(i, j, scenario_id)` dengan alasan domain eksplisit dan bitmap audit (`observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0`).

## 3. Apa yang Dikerjakan Proyek & Tiga Neraca Independen

Seluruh simulasi berjalan dalam unit diskret sintetis `case-unit`, `referral-unit`, dan `ambulance-hour-unit` selama `630` tick. Tiga neraca konservasi dihitung independen di `run_scenario` (`src/model.rs`) dan lolos dengan residu maksimum `0` pada seluruh `97.200` skenario:
- **Neraca kasus (`case-unit`)**: `initial_waiting + arriving == resolved_local + escalated + abandoned + final_waiting` (`max_abs_case_residual = 0`).
- **Neraca rujukan (`referral-unit`)**: `initial_referral_queue + submitted == admitted + expired + final_referral_queue` (`max_abs_referral_residual = 0`).
- **Neraca jam ambulans (`ambulance-hour-unit`)**: `initial_available + replenished == used + idle_lost + final_available` (`max_abs_amb_residual = 0`).

## 4. Uraian Kode & Arsitektur Modul

- [SPEC.md](../../projects/rust/day018k_madang_rs/SPEC.md): spesifikasi terkunci sebelum run (`sha256: e2b2576b4985aaa081fd0129f20fa4887ae7e9f0b0509a951fa50b0826b1f171`).
- [src/rng.rs](../../projects/rust/day018k_madang_rs/src/rng.rs): `SplitMix64`, `Xoshiro256Pp`, `Fnv1a`, `pair_hash_noise`, `fmt_f64`, sampler `Poisson`, `Lognormal`, `Beta`, dan kategorikal tanpa `.mul_add(`.
- [src/registry.rs](../../projects/rust/day018k_madang_rs/src/registry.rs), [src/ecosystems.rs](../../projects/rust/day018k_madang_rs/src/ecosystems.rs), [src/catalogs.rs](../../projects/rust/day018k_madang_rs/src/catalogs.rs), [src/catalogs_ext.rs](../../projects/rust/day018k_madang_rs/src/catalogs_ext.rs): `Registry::build`, `1.020` entitas, `330` peran (`22×15`), `30` ekosistem berbeda, `10` klaster, graf layanan eksplisit, serta katalog fasilitas/koridor jalan/jadwal satelit/protokol triase.
- [src/connectivity.rs](../../projects/rust/day018k_madang_rs/src/connectivity.rs), [src/consult.rs](../../projects/rust/day018k_madang_rs/src/consult.rs), [src/referral.rs](../../projects/rust/day018k_madang_rs/src/referral.rs), [src/dispatch.rs](../../projects/rust/day018k_madang_rs/src/dispatch.rs): mekanisme tiga antrean S28.
- [src/scenarios.rs](../../projects/rust/day018k_madang_rs/src/scenarios.rs), [src/pairs.rs](../../projects/rust/day018k_madang_rs/src/pairs.rs), [src/model.rs](../../projects/rust/day018k_madang_rs/src/model.rs), [src/audit.rs](../../projects/rust/day018k_madang_rs/src/audit.rs), [src/stats.rs](../../projects/rust/day018k_madang_rs/src/stats.rs): grid `97.200` skenario, evaluasi `1.039.380` pasangan berarah, paralelisme `std::thread::scope`, audit bitmap/lubang, CRN, hipotesis, interaksi, dan plasebo.
- [src/output.rs](../../projects/rust/day018k_madang_rs/src/output.rs), [src/report_svg.rs](../../projects/rust/day018k_madang_rs/src/report_svg.rs), [src/stages.rs](../../projects/rust/day018k_madang_rs/src/stages.rs), [src/lib.rs](../../projects/rust/day018k_madang_rs/src/lib.rs), [src/main.rs](../../projects/rust/day018k_madang_rs/src/main.rs): penulisan CSV/JSON/manifest, `6.600` SVG (`6` jenis grafik XML), `165` tahap, dan CLI (`small`, `run`, `workers`, `finalize`).
- [tests/selftest.rs](../../projects/rust/day018k_madang_rs/tests/selftest.rs): tepat `1` fungsi `#[test]` (`madang_federation_selftest`).

## 5. Metode, Alur Kerja, & Pembeda dari Pembanding

1. **Pembeda domain**: Berbeda tegas dari `day018j_pharos_rs` (jaringan stasiun cuaca dan asimilasi data), `day018c_meitheal_rs` (stok obat dan kekosongan apotek), serta `day018g_waterschap_rs` (sedimen sungai dan pengerukan). Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menghasilkan `NO_MATCHES` untuk S28.
2. **Perbandingan kode**: `scripts/compare_sim_code.py` melaporkan `0,0%` karena hanya memindai `*.c`/`*.cpp`. Penghitungan ulang hanya-baca atas berkas `*.rs` dengan komentar dibuang menghasilkan keunikan domain-spesifik sebesar **92,70%** terhadap `day018c_meitheal_rs`, **82,68%** terhadap `day018g_waterschap_rs`, dan **62,91%** terhadap `day018j_pharos_rs` (irisan `711` baris boilerplate utilitas `rng`/SVG/CSV dengan sesi Rust sebelumnya; dicatat sebagai Deviasi).
3. **Determinisme & portabilitas**: `make selftest` (`1` tes) lulus, `cargo clippy --all-targets -- -D warnings` (`0` peringatan), `grep mul_add` & `grep #[allow` kosong, hash mode `small` identik antara `dev`, `release`, `/tmp/madang_test`, dan worker `1/2/4/8` (`beda7a5f54a9bc2b`).

## 6. Hasil Utama, Uji Hipotesis, Interaksi, & Plasebo

Ringkasan CRN (`n = 10.800` skenario berpasangan per kebijakan pada *full run*):
- `POL_0_Control`: `resolved_local = 13.544,0`, `escalated = 11.011,3`, `abandoned = 6.907,6`, `severe_wait = 0,0366`, `mild_wait = 0,2368`, `transfer_delay = 1,758`, `conn_load = 22.590,8`, `idle_lost_amb = 5.224,7`.
- `POL_1_TeleconsultExpand`: `resolved_local = 18.990,7`, `escalated = 8.541,4` (-22,57% pada `D1`), `conn_load = 40.747,4` (+80,05% pada `D1`).
- `POL_2_ChwTriage`: `resolved_local = 16.153,4`, `escalated = 8.401,2`.
- `POL_3_AmbulancePreposition`: `transfer_delay = 1,075` (-38,88%), `idle_lost_amb = 16.895,2` (+223,37%).
- `POL_4_SeverityReferral`: `severe_wait = 0,0048` (-86,93%), `mild_wait = 0,3356` (+41,71%).
- `POL_5_MobileUnits`: `abandoned = 2.352,4` (turun tajam), namun `transfer_delay = 2,356` dan `expired_ref = 315,8`.
- `POL_6_StoreAndForward`: `resolved_local = 14.418,3`, `abandoned = 6.141,2`, `transfer_delay = 2,262`.
- `POL_7_RegionalBedPool`: `admitted_ref = 11.008,9`, `expired_ref = 9,8`, `transfer_delay = 2,355`.
- `POL_8_ComboTeleStoreForward`: `resolved_local = 20.343,5`, `abandoned = 2.760,6`, `conn_load = 42.549,7`.

Uji hipotesis a priori & interaksi:
- **H1 (`H1_POL1_TeleReferralLoad`)**: **LULUS** (`-22,565%` eskalasi pada `D1`, `t = -50,020`, `d = -1,522`; `+80,051%` beban konektivitas, `t = 199,243`, `d = 6,063`; `vacuous = false`).
- **H2 (`H2_POL4_SeverityWait`)**: **LULUS** (`-86,928%` *severe_wait*, `t = -18,469`, `d = -0,178`; `+41,706%` *mild_wait*, `t = 31,067`, `d = 0,299`; `vacuous = false`).
- **H3 (`H3_POL3_PrepositionIdle`)**: **LULUS** (`-38,881%` *transfer_delay*, `t = -240,105`, `d = -2,310`; `+223,370%` *idle_lost_amb*, `t = 260,405`, `d = 2,506`; `vacuous = false`).
- **Interaksi (`POL_1 × POL_2`)**: `pol1_effect = -2469,87`, `pol2_effect = -2610,03`, `expected_additive = -5079,90`, `substitution_ratio = 0,5138`.
- **Plasebo**: `placebo_max_diff = 0.000000000` (identik bit).

## 7. Status Pencapaian 15 Kriteria & Hasil Hipotesis

| ID | Status | Bukti |
|---|---|---|
| C01_ExactDimensions | `tercapai` | `ent=1020`, `role=330`, `eco=30`, `sc=97200`, `steps=630`, `stages=165` |
| C02_RoleCoverage | `tercapai` | `audit_unused_roles=0`, `audit_min_entities_per_role=3` |
| C03_AllPairsBitmap | `tercapai` | `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0` |
| C04_ReferenceTrace | `tercapai` | `reference_trace_verified=true` (`trace_sentinel.csv`) |
| C05_IndependentLedgers | `tercapai` | `max_abs_case_residual=0`, `max_abs_referral_residual=0`, `max_abs_amb_residual=0` |
| C06_FiniteBounds | `tercapai` | `0` nilai non-finit pada seluruh `97.200` skenario |
| C07_HandFixtures | `tercapai` | `hand_fixtures_verified=true` (lubang `missing_pairs=1` & sensitivitas) |
| C08_EcosystemDistinct | `tercapai` | `distinct_ecosystems=30/30` |
| C09_DeterminismParity | `tercapai` | `run1_hash == run2_hash == cd07f49b85f28a47`, parity `1/2/4/8` (`beda7a5f54a9bc2b`) |
| C10_OutputVolumes | `tercapai` | `svg=6600`, `types=6`, `manifest_bytes=153617` (`>= 105470`) |
| C11_NoConstantColumns | `tercapai` | `constant_columns=0` |
| C12_AntiVacuous | `tercapai` | `8/8` tuas hidup, `vacuous_flags=[]` (`vacuous_flags_count=0`) |
| C13_CRNAndHypotheses | `tercapai` | `H1=true`, `H2=true`, `H3=true`, `substitution_ratio=0.5138`, `placebo=0.0` |
| C14_ArchiveAndSchema | `tercapai` | `bundle_svgs` & `merge_scenarios` `OK`, `spec_lock_hash=e2b2576b...` |
| C15_ScopePortabilityDocs | `tercapai` | `logical_lines=2785`, `36` butir teori, `clippy` bersih, `/tmp` lulus |

## 8. Verifikasi Artefak, Determinisme, & Skala

- `bundle_svgs.py verify 018k`: `{'set': '018k', 'status': 'OK', 'files': 6600, 'mismatch': 0, 'missing_on_disk': 0, 'missing_in_archive': 0}`.
- `merge_scenarios.py verify 018k`: `{'session': '018k', 'status': 'OK', 'rows': 97200, 'sample_mismatch': 0}`.
- Benchmark `small` (`--workers 8`): `73 ms`, `77 ms`, `76 ms` (median `76 ms`, MAD `1 ms`).
- Skala worker (`90` skenario): `1` worker `282 ms`, `2` worker `151 ms`, `4` worker `94 ms`, `8` worker `74 ms`.

## 9. Landasan Teori (36 Butir)

1. **Sistem Antrean Tiga Tahap (*Tandem Queue*)**: Pemodelan konsultasi, rujukan rumah sakit, dan transfer ambulans sebagai antrean berangkai (`triage_and_consult_remotely` → `route_and_queue_referrals` → `dispatch_ambulances_and_transfer`).
2. **Disiplin Prioritas Keparahan (*Preemptive Priority*)**: Pengutamaan kasus berat di antrean rujukan (`POL_4` di `route_and_queue_referrals`) menurunkan waktu tunggu berat dengan konsekuensi antrean ringan memanjang.
3. **Kedatangan Kasus Poisson & Lonjakan Klaster**: Pembangkitan kedatangan diskret melalui `sample_poisson` (`src/rng.rs`) dan guncangan berkorelasi klaster (`evaluate_connectivity_and_arrivals`).
4. **Durasi Konsultasi Lognormal**: Representasi sebaran berekor kanan untuk variasi kompleksitas konsultasi jarak jauh (`sample_lognormal`).
5. **Peluang Penyelesaian Lokal Beta**: Pemodelan proporsi kasus selesai di fasilitas primer menggunakan `sample_beta_approx` (`src/consult.rs`).
6. **Triase Kategorikal Tiga Kelas**: Pemilahan kasus ringan, sedang, dan berat via `sample_categorical`.
7. **Telemedisin Sinkron vs *Store-and-Forward***: Perbedaan ketergantungan tautan langsung (`POL_1`) dan penyanggaan luring (`POL_6`) dalam `triage_and_consult_remotely`.
8. **Beban Kanal & Kongesti Tautan**: Peningkatan lalu lintas data saat ekspansi telekonsultasi (`connectivity_load_unit`).
9. **Kegagalan Tautan Terkorelasi**: Pemodelan gangguan komunikasi berklaster (`CONN_4`, `D2_ConnectivityOutage`, `D7_PowerOutage`).
10. **Pengabaian Antrean (*Reneging / Abandonment*)**: Pasien meninggalkan antrean konsultasi bila panjang antrean melewati ambang kesabaran (`abandoned_case_unit`).
11. **Kedaluwarsa Rujukan (*Referral Expiration*)**: Kegagalan rujukan tertangani ketika antrean bangsal melampaui batas tunggu (`expired_referral_unit`).
12. **Pooling Kapasitas Regional**: Penyatuan tempat tidur lintas fasilitas (`POL_7_RegionalBedPool`) meningkatkan penerimaan dengan tambahan jarak transfer.
13. **Penempatan Ambulans di Depan (*Prepositioning*)**: Penyiagaan armada lebih dekat ke desa (`POL_3`) memangkas `transfer_delay_tick` sambil menaikkan `idle_lost_ambulance_hour_unit`.
14. **Kerentanan Koridor Jalan & Penyeberangan**: Penurunan `road_passability` saat banjir (`D3_RoadFlood`) memperlambat dispatch ambulans (`dispatch_ambulances_and_transfer`).
15. **Unit Keliling (*Mobile Medical Units*)**: Perluasan jangkauan primer (`POL_5`) yang tetap bergantung pada kondisi jalan.
16. **Triase Petugas Kesehatan Masyarakat**: Pendelegasian triase awal (`POL_2`) meningkatkan penyelesaian lokal dengan risiko kesalahan triase pada kasus kompleks.
17. **Substitusi Kebijakan Non-Aditif**: Tumpang tindih penurunan eskalasi antara `POL_1` dan `POL_2` (`substitution_ratio = 0,5138`).
18. **Keadilan Spasial (*Equity Gap Ratio*)**: Rasio selisih antrean maksimum-minimum antar-klaster (`equity_gap_ratio`).
19. **Konservasi Kasus (`case-unit`)**: Akuntansi tertutup antara tunggu awal, kedatangan, selesai lokal, eskalasi, pengabaian, dan tunggu akhir.
20. **Konservasi Rujukan (`referral-unit`)**: Akuntansi tertutup antara antrean awal, pengajuan, penerimaan, kedaluwarsa, dan antrean akhir.
21. **Konservasi Jam Ambulans (`ambulance-hour-unit`)**: Akuntansi tertutup antara jam awal, pengisian, pemakaian, jam hilang menganggur, dan sisa akhir.
22. **Graf Layanan Eksplisit**: Topologi terarah `VillageClinics`/`HealthPosts` → `TeleconsultHubs` → `ReferralHospitals` → `RoadSegments` di `Registry::build`.
23. **Evaluasi Pasangan Berarah Lengkap**: Pemindaian seluruh `1.039.380` pasangan `(i,j)` dengan alasan domain (`evaluate_all_pairs`).
24. **Audit Bitmap & Uji Lubang**: Deteksi otomatis pasangan terlewat (`missing_pairs=1`) dan larangan pasangan-diri (`self_pairs=0`) di `verify_hand_fixtures`.
25. **Common Random Numbers (CRN)**: Penguncian benih per sel dasar skenario (`crn_seed`) lintas sembilan kebijakan.
26. **Uji-t Berpasangan & Cohen's d**: Evaluasi signifikansi dan ukuran efek berpasangan pada `evaluate_hypotheses`.
27. **Uji Plasebo Kontrol Negatif**: Verifikasi bahwa jalur label-nol identik bit dengan kontrol (`placebo_max_diff = 0.0`).
28. **PRNG Xoshiro256++ & SplitMix64**: Generator acak deterministik mandiri di `src/rng.rs`.
29. **Hash FNV-1a 64-bit**: Verifikasi integritas byte CSV dan SVG tanpa dependensi luar (`Fnv1a`).
30. **Paralelisme *Fork-Join* Deterministik**: Pembagian statis per worker via `std::thread::scope` di `run_parallel`.
31. **Pra-Alokasi Buffer Worker (`loop_allocs = 0`)**: Penggunaan ulang `WorkerScratch` dan bitmap tetap di `src/pairs.rs`.
32. **Determinisme *Floating-Point* Lintas Profil**: Larangan `.mul_add(` agar profil `dev` dan `release` identik bit.
33. **Keamanan Memori Rust**: Penerapan `#![forbid(unsafe_code)]` pada pustaka dan biner utama.
34. **Hukum Little pada Antrean Kesehatan**: Keterkaitan antara panjang antrean tunggu, laju kedatangan, dan rata-rata waktu tunggu.
35. **Gangguan Majemuk (*Compound Shock*)**: Simulasi serentak wabah dan banjir jalan (`D9_CompoundOutbreakFlood`).
36. **Kompresi Arsip Deterministik**: Penggunaan `gzip -n -9` dan `tar` deterministik (`mtime=0`) untuk reproduktibilitas biner.

## 10. Deviasi & Batas Model

- **Deviasi keunikan kode vs `day018j_pharos_rs`**: Perbandingan hanya-baca atas baris `.rs` (komentar dibuang) terhadap `day018j_pharos_rs` mencatat **62,91%** baris unik domain-spesifik (sedikit di bawah ambang 70% karena berbagi utilitas `rng.rs`, struktur `report_svg.rs`, dan `output.rs`), sementara terhadap `day018c_meitheal_rs` (**92,70%**) dan `day018g_waterschap_rs` (**82,68%**) melampaui 70%.
- **Batas model**: Seluruh hasil merupakan keluaran simulasi sintetis dan tidak dapat digunakan untuk keputusan klinis atau alokasi sumber daya kesehatan nyata.

## 11. Checklist Kepatuhan Standar

- [x] `UMM-01`..`UMM-12`: Identitas standar, pelaporan jujur, tanpa atribusi, dan dokumen 11 bagian terpenuhi.
- [x] `SIM-01`..`SIM-17`: Skala `11e15` (`1020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan/skenario, `630` tick, `165` tahap, `6.600` SVG `6` jenis, `153.617 B` manifest, `2.785` baris logis, `36` teori) terpenuhi.
- [x] `RST-01`..`RST-07` & `SLB-01`..`SLB-07`: 0 crate eksternal, `#![forbid(unsafe_code)]`, `cargo clippy --all-targets -- -D warnings` bersih, `0` `#[allow]`, `0` `.mul_add(`, `1` `#[test]` di `tests/selftest.rs`, paritas `dev`/`release`/`/tmp`/`1..8` worker terpenuhi.
