# Polder: Simulasi Federasi Rawa dan Mangrove Penyangga Pesisir Sintetis (Rust 2021, Konsep S13, Skala 11e15)

> **Lingkup Sintetis**: Proyek **Polder** (`day017a_polder_rs`) adalah simulasi komputasi **100% sintetis**. Seluruh `1.020` entitas, `330` peran, `30` ekosistem, `10` klaster pesisir, `97.200` skenario, unit akuntansi (`sediment-unit`, `cover-unit`, `water-unit`, `tick`), parameter distribusi, dan keluaran adalah **ASUMSI** model komputasi; **bukan** data empiris, prakiraan hidrologi/oseanografi, rekomendasi kebijakan, atau panduan pengelolaan pesisir dunia nyata.

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi**: `day017a` (Sesi README ke-115; tanggal WITA `2026-12-06`).
- **Nama Proyek & Konsep**: **Polder** (`projects/rust/day017a_polder_rs/`), konsep terkunci **S13** (*rawa dan mangrove penyangga pesisir; penyaringan sedimen, badai, dan konversi lahan*).
- **Jenis & Bahasa**: Simulasi (`sim`) skala `11e15` dalam **Rust 2021** murni (`#![forbid(unsafe_code)]`, `0` crate eksternal, `[profile.release]` `opt-level = 3`, `lto = "thin"`).
- **Ringkasan Tujuan**: Memodelkan penangkapan sedimen bergerak oleh vegetasi rawa dan mangrove, perubahan substrat dengan ambang dan *hysteresis*, propagasi paparan badai terklaster melalui graf spasial `10` klaster pesisir eksplisit, konversi lahan serta pemulihan berjeda (`60` tick), dan audit interaksi terarah semua-pasangan (`1.039.380` pasangan/skenario) pada `97.200` skenario faktorial dengan `9` kebijakan CRN.
- **Hash Kunci**:
  - `spec_lock_hash`: `6966a26d94fc6daa39cd890620b39036afa64d5fa53326a8d27f088d6d893e58`
  - `det_csv_fnv1a`: `50f7dc3c62973aa6`
  - `run1_hash`: `50f7dc3c62973aa6`
  - `run2_hash`: `50f7dc3c62973aa6`
  - `small_csv_fnv1a`: `386b315bc9f0ead2` (`release` dan `dev` identik)

## 2. Masalah dan Tujuan

### Pertanyaan yang Dijawab
1. **FAKTA**: Bagaimana dinamika penangkapan sedimen oleh tutupan vegetasi memengaruhi neraca sedimen bergerak, elevasi substrat (termasuk ambang keruntuhan erosi `35%` dan pemulihan *hysteresis* `55%`), dan kelangsungan vegetasi sepanjang `630` tick (`3` siklus @ `210` tick)?
2. **FAKTA**: Sejauh mana topologi `10` klaster pesisir eksplisit mempropagasikan gangguan badai bersama (`D1`–`D4`, `D9`, `STORM_0`–`STORM_8`) dan memunculkan *trade-off* non-monoton pada kebijakan (`POL_3` bypass sedimen, `POL_4` pantulan penghalang surge ke tetangga, `POL_5` hambatan pertukaran air kanal/tambak)?
3. **FAKTA**: Apakah paket gabungan `POL_8` (`POL_1 + POL_2`) dengan batas anggaran lahan bersama menghasilkan interaksi non-aditif dibanding penjumlahan efek tunggal `POL_1` dan `POL_2`?

### Pembeda dari Proyek Sebelumnya & Pencarian Duplikasi
- **Pencarian Duplikasi**: Pencarian pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `day010i` (Archipelago Ecosystems) dan `day010j` (Invasion Biosecurity Atlas) yang memakai `MANGROVE` sebagai satu dari `4` habitat trofik/biosekuriti, serta `day010h` (rantai dingin ikan pesisir). Tidak ditemukan simulasi S13 tentang penyangga pesisir (`MangroveBelts`, `TidalFlats`, `Fishponds`, `SeaWalls`, penangkapan sedimen, atau konversi lahan).
- **Pembanding**: Berbeda dari `day016f_alpage_ts` (pulsa air lelehan gletser & alokasi hilir), `day016e_hydria_go` (pasang/gelombang, korosi, & dispatch energi), dan `day016d_logos_py` (pasangan bahasa & antrean review mutu).
- **BATAS MODEL**: Seluruh parameter merupakan asumsi sintetis tanpa kalibrasi lapangan dan tidak dapat dipakai sebagai rekomendasi rekayasa pesisir.

## 3. Apa yang Dikerjakan Proyek

Proyek membangun biner tunggal `target/release/polder` yang menjalankan:
- Mode `small`: `180` skenario representatif (`20` blok × `9` kebijakan) ke `OUT_DIR ?= out`.
- Mode `run`: `97.200` skenario penuh (`10 × 9 × 5 × 4 × 6 × 9`) dengan `8` worker `std::thread::scope`, menghasilkan `scenarios_all.csv` (dikompres `scenarios_all.csv.gz`), `60` berkas sampel (`samples/sc_00000.csv`–`sc_00059.csv`), `6.555` berkas SVG valid XML dalam `6` jenis grafik berbeda, `165` tahap (`S001`–`S165`), dan jejak referensi (`traces/trace_all_017a.csv.gz`).
- Mode `workers`: menguji paritas deterministik `1/2/4/8` worker pada mode `small`.
- Mode `finalize`: menulis `outputs/day017a/results.json` setelah `bundle_svgs.py verify 017a` dan `merge_scenarios.py verify 017a` lulus bit-demi-bit.

## 4. Uraian Kode

- [`src/rng.rs`](../../projects/rust/day017a_polder_rs/src/rng.rs): `SplitMix64`, `Xoshiro256Pp`, `Fnv1a64` (`14695981039346656037`, prime `1099511628211`), `pair_hash_noise`, sampler `next_gamma`, `next_beta`, `next_lognormal`, `next_exponential`, `next_categorical`, dan pemformat desimal deterministik `push_f64_fixed` tanpa `.mul_add(`.
- [`src/registry.rs`](../../projects/rust/day017a_polder_rs/src/registry.rs): `build_ecosystems` (`30` ekosistem × `34` entitas), `build_roles` (`330` peran dari `22 × 15` keluarga), `build_clusters` (`10` klaster dengan matriks jarak & konektivitas eksplisit), dan `build_registry` (`1.020` entitas, setiap peran terpakai minimal `3×`).
- [`src/scenarios.rs`](../../projects/rust/day017a_polder_rs/src/scenarios.rs): `ScenarioSpec::from_id`, `OperationRule::priority_weights`, `PolicyLevers::for_policy` (`POL_0`–`POL_8`), `Disturbance` (`D0`–`D9`), `StormRegime` (`STORM_0`–`STORM_8`), `SedimentRegime` (`SED_0`–`SED_4`).
- [`src/sediment.rs`](../../projects/rust/day017a_polder_rs/src/sediment.rs): `sample_cluster_sediment_inflow`, `trap_sediment_by_vegetation` (dengan ambang & *hysteresis* `stressed_substrate`), dan `verify_sediment_fixture`.
- [`src/surge.rs`](../../projects/rust/day017a_polder_rs/src/surge.rs): `sample_cluster_storm_forcing`, `propagate_clustered_surge` (peredaman vegetasi hulu + pantulan tetangga `POL_4`), dan `verify_surge_fixture`.
- [`src/land_change.rs`](../../projects/rust/day017a_polder_rs/src/land_change.rs): `advance_conversion_and_recovery` (jeda propagul `60` tick via `lag_queue`), `compute_fishpond_exchange`, dan `verify_land_change_fixture`.
- [`src/pairs.rs`](../../projects/rust/day017a_polder_rs/src/pairs.rs): `PairBitmap` (`16.257` kata `u64`, `0` alokasi hot-loop), `FlatTopology`, dan `evaluate_all_pairs` (`1.039.380` pasangan berarah/skenario).
- [`src/model.rs`](../../projects/rust/day017a_polder_rs/src/model.rs): `WorkerScratch` dan `run_single_scenario` (`630` tick, verifikasi `3` ledger independen).
- [`src/audit.rs`](../../projects/rust/day017a_polder_rs/src/audit.rs): `run_scenarios_parallel` (`std::thread::scope`), `audit_metrics`, dan `format_csv_row`.
- [`src/stats.rs`](../../projects/rust/day017a_polder_rs/src/stats.rs): `analyze_crn_and_hypotheses` (`9` kebijakan CRN, `H1`–`H3`, `POL_1 × POL_2`, plasebo, pembeda `30` ekosistem).
- [`src/report_svg.rs`](../../projects/rust/day017a_polder_rs/src/report_svg.rs): `generate_svgs` (`6.555` SVG dalam `6` jenis grafik struktural berbeda).
- [`src/stages.rs`](../../projects/rust/day017a_polder_rs/src/stages.rs): `build_and_write_stages` (`S001`–`S165`, `105.660` entri manifest logis).
- [`src/output.rs`](../../projects/rust/day017a_polder_rs/src/output.rs): `write_scenarios_and_samples`, `write_trace_csv`, `write_run_meta`, dan `write_results_json`.
- [`tests/selftest.rs`](../../projects/rust/day017a_polder_rs/tests/selftest.rs): tepat `1` fungsi `#[test]` `selftest_polder_s13`.

## 5. Metode dan Alur Kerja

1. **Inisialisasi**: `build_registry()` membangun `1.020` entitas, `330` peran, `30` ekosistem, dan `10` klaster.
2. **Eksekusi Paralel**: `run_scenarios_parallel` membagi `97.200` skenario ke `8` worker statis (`WorkerScratch` pra-alokasi `0` alokasi hot-loop) dan menggabungkan hasil berurut ID skenario.
3. **Simulasi 630 Tick**: tiap tick membangkitkan gangguan klaster bersama (`sample_cluster_storm_forcing`, `sample_cluster_sediment_inflow`), mempropagasikan surge (`propagate_clustered_surge`), mengeksekusi penangkapan sedimen & *hysteresis* (`trap_sediment_by_vegetation`), serta konversi/pemulihan berjeda (`advance_conversion_and_recovery`).
4. **Tiga Ledger Independen**:
   - Sedimen bergerak: `initial_mobile + incoming + resuspended == exported + trapped + final_mobile`
   - Substrat: `initial_bed + trapped == resuspended + final_bed`
   - Tutupan: `initial_cover + recruitment == mortality + converted + final_cover`
5. **Audit All-Pairs & Output**: `evaluate_all_pairs` mengaudit bitmap `1020×1020`, lalu arsip `.csv.gz` dan `svgs_all.tar.gz` diverifikasi sebelum `results.json` ditulis.

## 6. Output yang Ditargetkan

- `outputs/day017a/scenarios_all.csv.gz` (`97.200` baris, kolom pertama `_scenario`, dilengkapi `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0`).
- `outputs/day017a/svgs_all.tar.gz` (`>= 6.555` SVG valid XML, `<= 15.360` B, `>= 6` jenis grafik, hash unik `100%`, `min < median < max`).
- `outputs/day017a/results.json` (`<= 200` KB, `15` kriteria `C01`–`C15`, `9` entri `policy_crn_summary`).

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 steps=630 stages=165 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` (`30×4 + 300×3 = 1020`) |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0`, uji lubang `missing_pairs=1` lulus di `selftest` |
| `C04_ReferenceTrace` | `tercapai` | `trace_all_017a.csv.gz` valid (`1.3` KB) |
| `C05_IndependentLedgers` | `tercapai` | `ledger_failures=0` di seluruh `97.200` skenario |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `verify_sediment_fixture`, `verify_surge_fixture`, `verify_land_change_fixture` lulus |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=28/30` (ambang `>=20/30`) |
| `C09_DeterminismParity` | `tercapai` | `run1_hash == run2_hash == 50f7dc3c62973aa6`, worker `1/2/4/8` = `386b315bc9f0ead2` |
| `C10_OutputVolumes` | `tercapai` | `6.555` SVG (`6` jenis, `954`/`1759`/`3023` B, `6.555` hash unik), `105.660` manifest |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` pada `19` kolom metrik |
| `C12_AntiVacuous` | `sebagian` | `loop_allocs=0`, `policy_crn_summary` `0` vacuous, namun `2` flag `\|t\|>1000` pada `H2`/`H3` |
| `C13_CRNAndHypotheses` | `sebagian` | `H1` lulus (`+511.17%`, `-31.26%`), `H3` lulus (`-30.59%`, `+19.84%`), `H2` gagal ambang ekspor (`+1.93% < 5%`, bed `-59.82%`), plasebo `t=0.0000` (`ns`), interaksi `POL_1×POL_2` = `-154185.05` (`SE=470.41`) |
| `C14_ArchiveAndSchema` | `tercapai` | `bundle_svgs.py verify 017a` OK (`6555`), `merge_scenarios.py verify 017a` OK (`97200`, `sample_mismatch=0`) |
| `C15_ScopePortabilityDocs` | `tercapai` | `3.621` baris logika Rust (`4.045` total), `clippy` `0` peringatan, `/tmp` & `dev` vs `release` identik |

## 8. Bagian yang Belum Tercapai & Deviasi

### Hasil `sebagian` (`C12`, `C13`)
- **FAKTA**: Pada `H2_POL3_SedimentTradeoff` (`SED_1`/`SED_2`), `POL_3` menaikkan `exported_sediment_unit` sebesar `+1.93%` (`t=217.04`) dan menurunkan `final_bed_sediment_unit` sebesar `-59.82%` (`t=-1171.03`). Karena ambang praregistrasi `H2` mensyaratkan kenaikan ekspor `>= 5%`, `H2` berstatus `false` dan `C13` dilaporkan jujur sebagai `sebagian`.
- **FAKTA**: `H2` (`t=-1171.03`) dan `H3` (`neighbor_surge t=2523.83`) melampaui batas `|t| > 1000` pada `10.800` pasangan CRN sehingga memicu `2` entri `vacuous_flags`, menjadikan `C12` berstatus `sebagian` sesuai aturan pelaporan jujur `UMM-03`.
- **HIPOTESIS**: Pada model `630` tick, sebagian besar sedimen masuk pada akhirnya tetap terekspor setelah keseimbangan tercapai, sehingga bypass lokal (`POL_3`) memangkas akresi substrat secara drastis (`-59.82%`) namun hanya menambah ekspor kumulatif ~`2%`.

### Deviasi dari Prompt
1. **Perbandingan `compare_sim_code.py`**: Skrip `scripts/compare_sim_code.py` hanya memindai `src/*.c` dan `src/*.cpp` sehingga mengembalikan `baris=0` untuk proyek Rust/TS/Go/Python. Perbandingan ulang baca-saja dengan komentar dibuang menghasilkan kode domain-spesifik `97.34%` vs `day016f_alpage_ts`, `98.12%` vs `day016e_hydria_go`, dan `99.22%` vs `day016d_logos_py`.
2. **Jejak Referensi**: `trace_all_017a.csv.gz` berukuran `1.3` KB (`< 5` MB), disampling tiap `10` tick pada skenario referensi `sc_00000`.

## 9. Landasan Teori (36 Poin Terkait Implementasi)

1. **PRNG `SplitMix64` Seeding**: Inisialisasi status `256`-bit dari seed skenario `64`-bit (`SplitMix64::next_u64` di `src/rng.rs`).
2. **PRNG `Xoshiro256++`**: Pembangkit periode `2^256 - 1` untuk aliran stokastik per skenario (`Xoshiro256Pp::next_u64` di `src/rng.rs`).
3. **Hashing FNV-1a 64-bit**: Verifikasi deterministik byte CSV dan SVG dengan offset basis `14695981039346656037` (`Fnv1a64::update` di `src/rng.rs`).
4. **Derau Pasangan Deterministik**: Pencampuran hash `(i, j, pair_seed)` untuk interaksi asimetris (`pair_hash_noise` di `src/rng.rs`).
5. **Transformasi Box–Muller**: Pembangkitan peubah normal baku `N(0,1)` (`Xoshiro256Pp::next_normal` di `src/rng.rs`).
6. **Distribusi Gamma Marsaglia–Tsang**: Pembangkitan fluks positif dan komponen Beta (`Xoshiro256Pp::next_gamma` di `src/rng.rs`).
7. **Distribusi Beta dari Rasio Gamma**: Pemodelan fraksi tutupan dan retensi pada `[0,1]` (`Xoshiro256Pp::next_beta` di `src/rng.rs`).
8. **Distribusi Lognormal Berekor Kanan**: Pemodelan massa sedimen masuk (`Xoshiro256Pp::next_lognormal` di `src/rng.rs`).
9. **Campuran Zero-Inflated Lonjakan**: Pemodelan rezim suplai sedimen jarang berpulsa `SED_4` (`sample_cluster_sediment_inflow` di `src/sediment.rs`).
10. **Distribusi Kategorikal Diskret**: Pemilihan kelas lahan/zona (`Xoshiro256Pp::next_categorical` di `src/rng.rs`).
11. **Konservasi Massa Sedimen Bergerak**: Neraca diskret independen masuk + resuspensi = ekspor + tertangkap + akhir (`run_single_scenario` di `src/model.rs`).
12. **Konservasi Substrat Dasar**: Neraca diskret independen awal + tertangkap = resuspensi + akhir (`run_single_scenario` di `src/model.rs`).
13. **Konservasi Tutupan Vegetasi**: Neraca diskret independen awal + rekrutmen = mortalitas + konversi + akhir (`run_single_scenario` di `src/model.rs`).
14. **Penangkapan Sedimen oleh Vegetasi**: Fungsi proporsi tutupan, kecepatan arus, dan kapasitas (`trap_sediment_by_vegetation` di `src/sediment.rs`).
15. **Ambang Erosi & Hysteresis Substrat**: Status `stressed_substrate` dengan ambang runtuh `35%` dan pulih `55%` (`trap_sediment_by_vegetation` di `src/sediment.rs`).
16. **Ambang Penimbunan (*Burial*)**: Penekanan rekrutmen `50%` saat substrat melebihi `220%` stok awal (`advance_conversion_and_recovery` di `src/land_change.rs`).
17. **Graf Spasial Klaster Pesisir**: Matriks ketetanggaan, jarak jalur, dan konektivitas koridor eksplisit `10` klaster (`build_clusters` di `src/registry.rs`).
18. **Kejadian Gangguan Bersama (*Cluster Shock*)**: Korelasi spasial badai per klaster (`sample_cluster_storm_forcing` di `src/surge.rs`).
19. **Propagasi & Peredaman Surge**: Atenuasi eksponensial/linear oleh kanopi hulu dan jarak jalur (`propagate_clustered_surge` di `src/surge.rs`).
20. **Refleksi Energi Penghalang Surge**: *Trade-off* perlindungan lokal vs pengalihan energi ke tetangga pada `POL_4` (`propagate_clustered_surge` di `src/surge.rs`).
21. **Jeda Pemulihan Berantrean (*Lag Queue*)**: Buffer siklik `60` tick untuk pematangan propagul restorasi (`advance_conversion_and_recovery` di `src/land_change.rs`).
22. **Fragmentasi Koridor Konversi Lahan**: Pengurangan tutupan akibat konversi dan gangguan `D7`/`D9` (`advance_conversion_and_recovery` di `src/land_change.rs`).
23. **Tekanan Salinitas Muara**: Penurunan rekrutmen & kenaikan mortalitas pada `D8_SalinityStress` (`advance_conversion_and_recovery` di `src/land_change.rs`).
24. **Pertukaran Air Tambak (*Fishpond Exchange*)**: *Trade-off* antara zonasi lahan `POL_1` / gerbang `POL_5` dan debit tambak (`compute_fishpond_exchange` di `src/land_change.rs`).
25. **Desain Faktorial Penuh**: Kisi `10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario (`ScenarioSpec::from_id` di `src/scenarios.rs`).
26. **Common Random Numbers (CRN)**: Seed sama untuk `POL_0`–`POL_8` pada kombinasi faktor identik (`ScenarioSpec::from_id` di `src/scenarios.rs`).
27. **Uji Statistik Berpasangan & Lantai SE**: Statistik `t` berpasangan dengan `SE >= 1e-6` dan ukuran efek Cohen's `d` (`mean_se_paired` di `src/stats.rs`).
28. **Deteksi Klaim Hampa (*Anti-Vacuous*)**: Penandaan `|t| > 1000` atau `|d| > 50` (`analyze_crn_and_hypotheses` di `src/stats.rs`).
29. **Interaksi Non-Aditif `POL_1 × POL_2`**: Evaluasi batas lahan bersama pada `POL_8` (`analyze_crn_and_hypotheses` di `src/stats.rs`).
30. **Kontrol Negatif Plasebo**: Aliran PRNG identik kontrol pada jalur label-nol (`run_single_scenario` di `src/model.rs`).
31. **Audit Graf Terarah Semua-Pasangan**: Evaluasi `1.039.380` pasangan berarah dengan klasifikasi alasan domain (`evaluate_all_pairs` di `src/pairs.rs`).
32. **Bitmap Cakupan Pasangan**: Audit bit-set `16.257` kata `u64` untuk `missing_pairs` dan `self_pairs` (`PairBitmap::audit` di `src/pairs.rs`).
33. **Kontrol Negatif Lubang Pasangan**: Injeksi lubang `Some((10, 25))` memicu `missing_pairs == 1` (`selftest_polder_s13` di `tests/selftest.rs`).
34. **Paralelisme Statis Berurut ID**: `std::thread::scope` tanpa `unsafe` atau `rayon` (`run_scenarios_parallel` di `src/audit.rs`).
35. **Pra-Alokasi Memori Hot-Loop**: `WorkerScratch` dan `PairBitmap` dialokasikan sekali per worker (`WorkerScratch::new` di `src/model.rs`).
36. **Pemformatan Angka Bebas Lokal & Anti-FMA**: Penulisan desimal tetap dan larangan `.mul_add(` untuk portabilitas `dev` vs `release` (`push_f64_fixed` di `src/rng.rs`).

## 10. Kesimpulan dan Batasan

- **HASIL**: Simulasi Rust 2021 `day017a_polder_rs` berjalan penuh `97.200` skenario dalam `311,89 s` (`5m 12s`) dengan `8` worker, `peak_rss = 98,45 MiB`, determinisme bit-identik antar-run (`50f7dc3c62973aa6`) dan antar-worker `1/2/4/8` (`386b315bc9f0ead2`), `0` pelanggaran standar, `0` peringatan clippy, serta `6.555` SVG valid dalam `6` jenis grafik.
- **BATAS MODEL**: Seluruh dinamika ekologi dan kebijakan adalah asumsi sintetis; hasil `H2` yang hanya menaikkan ekspor `+1,93%` serta flag `|t| > 1000` pada `H2`/`H3` dilaporkan apa adanya tanpa penyesuaian parameter pasca-kunci SPEC.

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/rust/day017a_polder_rs/SPEC.md) (`sha256: 6966a26d94fc6daa39cd890620b39036afa64d5fa53326a8d27f088d6d893e58`)
- Hasil terstruktur: [`results.json`](../../outputs/day017a/results.json)
- Arsip skenario & SVG: [`scenarios_all.csv.gz`](../../outputs/day017a/scenarios_all.csv.gz), [`svgs_all.tar.gz`](../../outputs/day017a/svgs_all.tar.gz), [`trace_all_017a.csv.gz`](../../outputs/day017a/traces/trace_all_017a.csv.gz)
- Sampel SVG terlacak: [`fig_0000.svg`](../../outputs/day017a/svgs/fig_0000.svg)–[`fig_0023.svg`](../../outputs/day017a/svgs/fig_0023.svg)
- Teori eksternal (dari ingatan literatur, bukan kalibrasi empiris): Blackman & Vigna (2021) untuk `xoshiro256++`; Marsaglia & Tsang (2000) untuk sampler Gamma; konsep *hysteresis* ekologi pesisir dan atenuasi gelombang oleh vegetasi mangrove sebagai inspirasi struktur mekanisme sintetis.
