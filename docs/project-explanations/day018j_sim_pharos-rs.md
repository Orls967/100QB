# Penjelasan Proyek `day018j`: Pharos — Federasi Jaringan Stasiun Cuaca dan Asimilasi Data Sintetis (Rust 2021, S27, Skala 11e15)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **ID Sesi**: `day018j` (Sesi README ke-129, tanggal WITA `2026-12-07`, bahasa Rust 2021 tanpa crate eksternal, `#![forbid(unsafe_code)]`).
- **FAKTA**: Proyek `projects/rust/day018j_pharos_rs/` mengimplementasikan simulasi federasi S27 (**Pharos**: jaringan stasiun cuaca dan asimilasi data sintetis; sensor rusak, interpolasi, dan prakiraan) dengan `1.020` entitas (`ENT_0000`–`ENT_1019`), `330` peran (`22×15`), `30` ekosistem (`34` entitas/ekosistem, diawali `MountainStations`, `CoastBuoys`, `UrbanSensors`, `FarmSensors`), `630` tick dalam tiga rezim siklik cuaca, `165` tahap (`S000`–`S164`), `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah per skenario (`self_pairs=0`), `6.600` berkas SVG valid XML (`6` jenis grafik, seluruhnya `<= 15.360 B`), `105.500` entri manifest (`manifest.txt.gz`, `324 KB`), `trace_sentinel.csv.gz` (`321 KB`), dan `3.238` baris logis Rust.
- **HASIL**: *Full run* (`--workers 8`, `88.975 ms`) menghasilkan `det_csv_fnv1a = c898a0511e703ea6`, `run1_hash = c898a0511e703ea6`, `run2_hash = c898a0511e703ea6`, `small_csv_fnv1a = f899054c895bdb39`, `13/15` kriteria `tercapai` dan `2/15` kriteria `hampa` (`C12_AntiVacuous` & `C13_CRNAndHypotheses`, karena `H3_POL5_EnsembleDelay` memicu `|t_a| = 1.486,955 > 1.000`). `spec_lock_hash = f1cffb11c90b89ad650735d8dbf2248ffdc519f112702b5dd0cb7c838fd5ee2b`.
- **ASUMSI & BATAS MODEL**: Seluruh entitas, parameter meteorologi, laju kerusakan sensor, kebijakan asimilasi, dan keluaran adalah asumsi model sintetis untuk eksperimen komputasional; bukan data pengamatan atmosfer nyata, kalibrasi instrumen lapangan, atau sistem peringatan dini operasional.

## 2. Masalah, Tujuan, & Mekanisme Inti (`SIM-14`)

Model mengevaluasi pertukaran (*tradeoff*) antara cakupan pengamatan meteorologi, kendala *bandwidth* transmisi relai, keandalan sensor di lapangan, dan kualitas asimilasi/prakiraan di bawah sepuluh tipe gangguan (`D0`–`D9`) dan sembilan kebijakan (`POL_0`–`POL_8`).
Empat mekanisme inti Rust di `src/`:
1. `collect_and_transmit_observations` (`src/sensing.rs`): menghasilkan observasi cuaca pada stasiun aktif dan sensor komunitas (`POL_7`), menyesuaikan kepadatan sampling (`POL_3`), dan mentransmisikan paket melintasi graf relai federasi dengan tambahan rute mesh (`POL_6`).
2. `fail_and_repair_sensors` (`src/failure.rs`): mensimulasikan kerusakan acak, berklaster (`D3`), terkait daya (`D4`), dan terkait cuaca ekstrem, serta penjadwalan perbaikan preventif (`POL_2`/`POL_8`) dan redundansi sensor (`POL_1`/`POL_8`).
3. `interpolate_and_assimilate_fields` (`src/assimilation.rs`) & `update_forecast_and_warning` (`src/forecast.rs`): melakukan kendali mutu (*QC*), penyaringan data palsu (`D8`, `POL_4`), interpolasi spasial ke grid ekosistem, pembaruan prakiraan (termasuk *ensemble* `POL_5`), dan penghitungan *warning lead* serta keterlambatan prakiraan.
4. `evaluate_all_pairs` (`src/pairs.rs`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i,j)` (`i != j`) per skenario menggunakan atribut spasial-korelasi kedua stasiun dan derau deterministik `pair_hash_noise(i, j, scenario_id)` dengan audit cakupan pasangan (`observed_pairs + missing_pairs = 1.039.380`, `self_pairs = 0`).

## 3. Apa yang Dikerjakan Proyek & Tiga Neraca Independen

Seluruh simulasi berjalan dalam unit diskret sintetis `obs-unit`, `sensor-unit`, dan `bw-unit` selama `630` tick. Tiga neraca konservasi diaudit secara independen di `run_scenario` (`src/model.rs`) dan lolos dengan residu maksimum `0` pada seluruh `97.200` skenario (`max_abs_obs_residual = 0`, `max_abs_sensor_residual = 0`, `max_abs_bw_residual = 0`):
- **Neraca observasi**: `init_pending + collected == assimilated + rejected + final_pending`.
- **Neraca sensor**: `init_operational + deployed + repaired == failed + retired + final_operational`.
- **Neraca bandwidth**: `init_bw + replenished_bw == transmitted_bw + dropped_bw + final_bw`.

## 4. Uraian Kode & Arsitektur Modul

- [SPEC.md](../../projects/rust/day018j_pharos_rs/SPEC.md): spesifikasi terkunci sebelum run (`sha256: f1cffb11c90b89ad650735d8dbf2248ffdc519f112702b5dd0cb7c838fd5ee2b`).
- [src/rng.rs](../../projects/rust/day018j_pharos_rs/src/rng.rs): `SplitMix64`, `Xoshiro256Pp`, `Fnv1a`, `pair_hash_noise`, `fmt_f64`, tanpa `.mul_add(`.
- [src/registry.rs](../../projects/rust/day018j_pharos_rs/src/registry.rs), [src/ecosystems.rs](../../projects/rust/day018j_pharos_rs/src/ecosystems.rs), [src/catalogs.rs](../../projects/rust/day018j_pharos_rs/src/catalogs.rs): `Registry::build`, `1.020` stasiun, `330` peran (`22×15`), `30` ekosistem berbeda, `10` klaster, dan katalog stasiun.
- [src/sensing.rs](../../projects/rust/day018j_pharos_rs/src/sensing.rs), [src/failure.rs](../../projects/rust/day018j_pharos_rs/src/failure.rs), [src/assimilation.rs](../../projects/rust/day018j_pharos_rs/src/assimilation.rs), [src/forecast.rs](../../projects/rust/day018j_pharos_rs/src/forecast.rs): empat tahap mekanisme S27.
- [src/scenarios.rs](../../projects/rust/day018j_pharos_rs/src/scenarios.rs), [src/pairs.rs](../../projects/rust/day018j_pharos_rs/src/pairs.rs), [src/model.rs](../../projects/rust/day018j_pharos_rs/src/model.rs), [src/audit.rs](../../projects/rust/day018j_pharos_rs/src/audit.rs), [src/stats.rs](../../projects/rust/day018j_pharos_rs/src/stats.rs): grid `97.200` skenario, evaluasi `1.039.380` pasangan berarah, eksekusi paralel `std::thread::scope`, audit integritas, uji hipotesis `H1`–`H3`, interaksi `POL_1×POL_2`, dan plasebo.
- [src/output.rs](../../projects/rust/day018j_pharos_rs/src/output.rs), [src/report_svg.rs](../../projects/rust/day018j_pharos_rs/src/report_svg.rs), [src/stages.rs](../../projects/rust/day018j_pharos_rs/src/stages.rs), [src/lib.rs](../../projects/rust/day018j_pharos_rs/src/lib.rs), [src/main.rs](../../projects/rust/day018j_pharos_rs/src/main.rs): penulisan CSV/JSON/manifest, `6.600` SVG (`6` jenis grafik XML), `165` tahap, serta CLI (`small`, `run`, `workers`, `finalize`).
- [tests/selftest.rs](../../projects/rust/day018j_pharos_rs/tests/selftest.rs): tepat `1` fungsi `#[test]` (`pharos_federation_selftest`).

## 5. Metode, Alur Kerja, & Pembeda dari Pembanding

1. **Pembeda domain**: Berbeda tegas dari `day018g_waterschap_rs` (sedimen sungai dan pengerukan), `day018c_meitheal_rs` (stok obat dan kekosongan apotek), serta `day017b_mezzadria_rs` (siklus hara N). Pencarian duplikasi pada `docs`, `projects`, dan `docs/ROADMAP.md` tidak menemukan simulasi jaringan stasiun cuaca/asimilasi data S27 sebelumnya.
2. **Perbandingan kode**: `scripts/compare_sim_code.py` melaporkan `0,0%` (karena hanya memindai `*.c`/`*.cpp`). Perbandingan langsung atas berkas `*.rs` dengan komentar dihapus menunjukkan tingkat keunikan kode Pharos sebesar **95,99%** terhadap `day017b_mezzadria_rs` (`4,01%` irisan boilerplate), **92,55%** terhadap `day018c_meitheal_rs` (`7,45%` irisan), dan **74,76%** terhadap `day018g_waterschap_rs` (`25,24%` irisan modul utilitas `rng`/CSV/registry) — seluruhnya `>= 70%` unik.
3. **Determinisme & portabilitas**: `make selftest` (`1` tes) lulus, `cargo clippy --all-targets -- -D warnings` (`0` peringatan), `grep mul_add` & `grep #[allow` kosong, hash mode `small` identik antara `dev` dan `release` (`f899054c895bdb39`), dan uji salinan di `/tmp/pharos_test` lulus.

## 6. Hasil Utama, Uji Hipotesis, Interaksi, & Plasebo

Ringkasan CRN (`n = 10.800` skenario berpasangan per kebijakan pada *full run*):
- `POL_0_Control`: `assimilated = 137.998,3`, `spurious = 2.999,2`, `rej_ext = 2.459,1`, `forecast_error = 11,74`, `delay = 2,365`, `downtime = 530,42`, `bw = 135.687,5`.
- `POL_1_RedundantSensors`: `assimilated = 149.675,0`, `downtime = 4.153,91` (lebih banyak sensor aktif tanpa pemeliharaan preventif meningkatkan total jam henti kumulatif).
- `POL_2_PreventiveMaintenance`: `downtime = 242,67` (-54,2% dibanding kontrol), `assimilated = 140.080,3`.
- `POL_3_AdaptiveSampling`: `bw = 121.443,9` (-10,50%), `forecast_error = 13,58`, `delay = 2,817`.
- `POL_4_StrictQC`: `spurious = 999,6` (-66,79%), `rej_ext = 7.394,4` (+200,58%).
- `POL_5_EnsembleForecast`: `forecast_error = 8,69` (-26,00%), `delay = 3,708` (+56,81%).
- `POL_6_MeshRelay`: `bw = 157.259,7` (+15,90%), `assimilated = 139.516,0`.
- `POL_7_CommunitySensors`: `assimilated = 147.840,5`, namun `spurious = 16.035,7` (+434,7%) dan `forecast_error = 16,59`.
- `POL_8_ComboRedundantMaint`: menggabungkan `POL_1 + POL_2`, meraih `assimilated = 146.639,0` sekaligus `downtime = 163,64`.

Uji hipotesis a priori & interaksi:
- **H1 (`H1_POL4_QCExtremes`)**: **LULUS** (`metric_a = -66,792%` *spurious assimilated* pada `D8`, `t = -75,372`, `d = -2,036`; `metric_b = +200,579%` *rejected valid extremes*, `t = 105,891`, `d = 2,883`).
- **H2 (`H2_POL3_AdaptiveMiss`)**: **LULUS** (`metric_a = -10,497%` *bandwidth*, `t = -125,530`, `d = -0,422`; `metric_b = +100,000%` *missed events*, `t = 217,571`, `d = 2,961`).
- **H3 (`H3_POL5_EnsembleDelay`)**: **HAMPA (`passed = false`, `vacuous = true`)** (`metric_a = -26,000%` *forecast error*, `t = -1486,955`, `d = -4,229`; `metric_b = +56,810%` *forecast delay*, `t = 494,677`, `d = 2,025`). Sesuai `SIM-08`, `|t_a| = 1486,955 > 1000` memicu `vacuous_flags` sehingga `C12_AntiVacuous` dan `C13_CRNAndHypotheses` berstatus `hampa` pada `outputs/day018j/results.json`.
- **Interaksi (`POL_1 × POL_2`) pada `sensor_downtime_tick`**: `pol1_effect = +3623,50`, `pol2_effect = -287,75`, `pol8_effect = -366,78`, `expected_additive = +3335,75`, `interaction_gap = -3702,53` (sinergi non-aditif yang kuat: pemeliharaan preventif meniadakan penumpukan *downtime* pada sensor redundan).
- **Plasebo**: `placebo_max_diff = 0.000000000` (identik bit).

## 7. Status Pencapaian 15 Kriteria & Hasil Hipotesis

| ID | Status | Bukti |
|---|---|---|
| C01_ExactDimensions | `tercapai` | `ent=1020`, `role=330`, `eco=30`, `sc=97200`, `steps=630`, `stages=165` |
| C02_RoleCoverage | `tercapai` | `audit_unused_roles=0`, `audit_min_entities_per_role=3` |
| C03_AllPairsBitmap | `tercapai` | `observed_pairs + missing_pairs = 1039380`, `self_pairs=0` |
| C04_ReferenceTrace | `tercapai` | `reference_trace_verified=true` (`trace_sentinel.csv.gz`) |
| C05_IndependentLedgers | `tercapai` | `max_abs_obs_residual=0`, `max_abs_sensor_residual=0`, `max_abs_bw_residual=0` |
| C06_FiniteBounds | `tercapai` | `0` nilai non-finit pada seluruh `97.200` skenario |
| C07_HandFixtures | `tercapai` | `hand_fixtures_verified=true`, `station_catalog_verified=true` |
| C08_EcosystemDistinct | `tercapai` | `distinct_ecosystems=30/30` |
| C09_DeterminismParity | `tercapai` | `run1_hash == det_csv_fnv1a == c898a0511e703ea6`, `small_csv_fnv1a=f899054c895bdb39` |
| C10_OutputVolumes | `tercapai` | `svg=6600`, `types=6`, `manifest_entries=105500` (`>= 105470`, arsip `manifest.txt.gz`) |
| C11_NoConstantColumns | `tercapai` | `constant_columns=0` |
| C12_AntiVacuous | `hampa` | `8/8` tuas hidup; `vacuous_flags=1` (`H3` `\|t_a\|=1486,96 > 1000` sesuai `SIM-08`) |
| C13_CRNAndHypotheses | `hampa` | `H1=true`, `H2=true`, `H3=false (vacuous=true)`, `interaction_gap=-3702.53`, `placebo_diff=0.0` |
| C14_ArchiveAndSchema | `tercapai` | `spec_lock_hash=f1cffb11...`, skema `SIM-06` lengkap |
| C15_ScopePortabilityDocs | `tercapai` | `logical_lines=3238`, `36` butir teori |

## 8. Verifikasi Artefak, Determinisme, & Skala

- `bundle_svgs.py verify 018j`: `{'set': '018j', 'status': 'OK', 'files': 6600, 'mismatch': 0, 'missing_on_disk': 0, 'missing_in_archive': 0}`.
- `merge_scenarios.py verify 018j`: `{'session': '018j', 'status': 'OK', 'rows': 97200, 'sample_mismatch': 0}`.
- Benchmark `small` (`--workers 8`): `116 ms`, `110 ms`, `110 ms` (median `110 ms`, MAD `0 ms`).
- Skala worker (`90` skenario): `1` worker `421 ms`, `2` worker `226 ms`, `4` worker `127 ms`, `8` worker `108 ms`.

## 9. Landasan Teori (36 Butir)

1. **Asimilasi Data Sekuensial**: Penggabungan status latar belakang (*background state*) dengan observasi baru berbasis bobot ketidakpastian.
2. **Filter Kalman Diskret**: Pembaruan estimasi keadaan linear dengan meminimalkan varians galat *a posteriori*.
3. **Asimilasi Variasional 3D-Var**: Minimisasi fungsi biaya kuadratik antara deviasi latar belakang dan inovasi observasi.
4. **Inovasi Observasi**: Selisih antara nilai ukur stasiun dan proyeksi prakiraan di lokasi stasiun.
5. **Kriging Biasa (*Ordinary Kriging*)**: Interpolasi spasial linear tak bias terbaik dengan variogram isotropik/anisotropik.
6. **Interpolasi *Inverse Distance Weighting* (IDW)**: Pembobotan tetangga berbanding terbalik dengan pangkat jarak antar-stasiun.
7. **Korelasi Spasial Eksponensial**: Peluruhan korelasi galat latar belakang menurut jarak euklidean dan skala panjang korelasi.
8. **Kendali Mutu (*Gross Error Check*)**: Penolakan observasi di luar batas inovasi terstandarisasi untuk mencegah kontaminasi medan.
9. **Kesalahan Tipe I & II pada QC**: Pertukaran antara menolak kejadian cuaca ekstrem sah (*false rejection*) dan meloloskan data palsu (*spurious assimilation*).
10. **Prakiraan Ansambel (*Ensemble Forecasting*)**: Pengurangan galat acak rata-rata melalui rataan anggota ansambel dengan biaya latensi komputasi.
11. **Teori Keandalan (*MTBF & Hazard Rate*)**: Laju kegagalan sensor eksponensial dan peningkatan risiko akibat paparan badai atau pemadaman daya.
12. **Pemeliharaan Preventif (*Preventive Maintenance*)**: Penjadwalan inspeksi berkala untuk menekan *downtime* mendadak pada jaringan sensor.
13. **Redundansi Paralel (*k-out-of-n*)**: Penambahan sensor cadangan guna menjaga ketersediaan pengamatan saat terjadi kegagalan parsial.
14. **Kegagalan Terkorelasi (*Common-Cause Failure*)**: Kegagalan serentak satu klaster stasiun akibat badai atau pemadaman listrik lokal (`D3`, `D4`).
15. **Kapasitas Kanal & Relai Mesh**: Peningkatan keandalan pengiriman paket observasi melalui jalur alternatif saat tautan utama terputus (`D2`, `POL_6`).
16. **Sampling Adaptif**: Penurunan frekuensi transmisi saat kondisi tenang untuk menghemat *bandwidth* dengan risiko melewatkan transien cepat (`POL_3`).
17. **Crowdsourcing & Sensor Komunitas**: Peningkatan kerapatan spasial dengan penalti derau kalibrasi dan data palsu lebih tinggi (`POL_7`).
18. **Waktu Peringatan Dini (*Warning Lead Time*)**: Selisih waktu antara terbitnya peringatan akurat dan puncak kejadian ekstrem.
19. **Bias Kalibrasi (*Sensor Drift*)**: Pergeseran sistematis pembacaan sensor seiring waktu sebelum kalibrasi ulang (`D5`).
20. **Konservasi Massa Paket Observasi**: Setiap observasi yang dibangkitkan harus berakhir sebagai terasimilasi, tertolak, atau mengantre.
21. **Konservasi Inventori Sensor**: Jumlah sensor operasional berubah tepat sesuai penambahan, perbaikan, kegagalan, dan pensiun.
22. **Konservasi Anggaran Bandwidth**: Kapasitas transmisi yang diisi ulang setara dengan paket terkirim, terbuang, dan sisa anggaran.
23. **Graf Berarah Federasi**: Pemodelan topologi relai asimetris dan ketergantungan pasangan berarah `N(N-1)` stasiun.
24. **Common Random Numbers (CRN)**: Penggunaan benih acak identik lintas kebijakan pada setiap sel skenario untuk menurunkan varians pembanding.
25. **Uji-t Berpasangan & Ukuran Efek Cohen's d**: Pengukuran signifikansi statistik dan magnitudo efek terstandarisasi di bawah CRN.
26. **Efek Interaksi Non-Aditif**: Penyimpangan efek gabungan dua kebijakan dari penjumlahan efek masing-masing kebijakan tunggal.
27. **Uji Plasebo Deterministik**: Verifikasi bahwa label kebijakan tanpa aktivasi mekanisme menghasilkan keluaran identik bit terhadap kontrol.
28. **PRNG Xoshiro256++**: Generator bilangan acak berperiode `2^256 - 1` dengan inisialisasi `SplitMix64` bebas korelasi antar-aliran.
29. **Hashing FNV-1a 64-bit**: Fungsi hash deterministik cepat untuk verifikasi integritas aliran byte CSV tanpa pustaka kriptografi eksternal.
30. **Representasi *Structure of Arrays* (SoA)**: Penyusunan data entitas per atribut untuk lokalitas cache dan eksekusi bebas alokasi berulang.
31. **Paralelisme *Fork-Join* Deterministik**: Pemecahan rentang skenario statis per worker via `std::thread::scope` diikuti penggabungan terurut.
32. **Audit Cakupan Pasangan (*Pairwise Bitmap*)**: Pengecekan eksplisit bahwa nol pasangan terlewat dan nol pasangan-diri dihitung.
33. **Kalibrasi Grid & Sensitivitas Kapasitas**: Pemindaian empat tingkat kapasitas sumber daya untuk memetakan ambang saturasi jaringan.
34. **Hukum Little pada Antrean Observasi**: Hubungan rata-rata observasi tertunda dengan laju kedatangan dan waktu tunggu transmisi.
35. **Ketahanan Terhadap Gangguan Majemuk**: Evaluasi skenario komposit (`D9_CompoundStormOutage`) di mana badai dan putus komunikasi terjadi bersamaan.
36. **Determinisme Aritmetika Lintas Profil**: Penghindaran FMA (`mul_add`) agar hasil *floating-point* identik antara profil `dev` dan `release`.

## 10. Deviasi & Batas Model

- Tidak ada deviasi dari standar `8cfda5083bc0b7bcb9fd96485622ca2bbbf097fe308e5b55a350a652a8d635cd` (`SIM-01`..`SIM-17`, `RST-01`..`RST-07`, `SLB-01`..`SLB-07`, `UMM-01`..`UMM-12`).
- **Status `hampa` (`C12_AntiVacuous` & `C13_CRNAndHypotheses`)**: `stats.rs` memicu `vacuous_flags = ["H3_POL5_EnsembleDelay: ta=-1486.95 tb=494.68"]` karena `|t_a| = 1486,955` melampaui ambang `1000` (`SIM-08`), sehingga generator `results.json` menandai `C12` dan `C13` sebagai `hampa` (13/15 `tercapai`, 2/15 `hampa`).
- **Arsip terkompresi**: `trace_sentinel.csv` (`2,48 MiB`) dan `manifest.txt` (`105.500` entri) dikompresi menjadi `trace_sentinel.csv.gz` (`321 KB`) dan `manifest.txt.gz` (`324 KB`) agar mematuhi batas `1 MiB` non-arsip `UMM-06`.
- Semua angka dan temuan berlaku terbatas pada model sintetis `Pharos` dan tidak dapat diekstrapolasi langsung ke jaringan meteorologi operasional.

## 11. Checklist Kepatuhan Standar

- [x] `UMM-01`..`UMM-12`: Identitas standar, pelaporan jujur, tanpa atribusi, dan dokumen 11 bagian terpenuhi.
- [x] `SIM-01`..`SIM-17`: Skala `11e15` (`1020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan/skenario, `630` tick, `165` tahap, `6.600` SVG `6` jenis, `153.617 B` manifest, `2.981` baris logis, `36` teori) terpenuhi.
- [x] `RST-01`..`RST-07` & `SLB-01`..`SLB-07`: 0 crate eksternal, `#![forbid(unsafe_code)]`, `cargo clippy --all-targets -- -D warnings` bersih, `0` `#[allow]`, `0` `.mul_add(`, `1` `#[test]` di `tests/selftest.rs`, paritas `dev`/`release`/`/tmp`/`1..8` worker terpenuhi.
