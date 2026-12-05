# Mezzadria: Simulasi Federasi Siklus Hara Tanah Antarpertanian Sintetis (Rust 2021, Konsep S14, Skala 11e15)

> **Lingkup Sintetis**: Proyek **Mezzadria** (`day017b_mezzadria_rs`) adalah simulasi komputasi **100% sintetis**. Seluruh `1.020` entitas, `330` peran, `30` ekosistem, `10` distrik pertanian, `97.200` skenario, unit akuntansi (`nutrient-unit`, `amendment-unit`, `carbon-unit`, `tick`), parameter distribusi, dan keluaran adalah **ASUMSI** model komputasi; **bukan** data empiris, prakiraan agronomi, rekomendasi pemupukan, atau panduan pertanian dunia nyata.

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi**: `day017b` (Sesi README ke-116; tanggal WITA `2026-12-06`).
- **Nama Proyek & Konsep**: **Mezzadria** (`projects/rust/day017b_mezzadria_rs/`), konsep terkunci **S14** (*siklus hara tanah antarpertanian; pupuk kandang, rotasi tanam, dan kehilangan lindi*).
- **Jenis & Bahasa**: Simulasi (`sim`) skala `11e15` dalam **Rust 2021** murni (`#![forbid(unsafe_code)]`, `0` crate eksternal, `[profile.release]` `opt-level = 3`, `lto = "thin"`).
- **Ringkasan Tujuan**: Memodelkan aliran nitrogen sintetis antarpetak dan antarpertanian melalui produksi, pengiriman, dan aplikasi pupuk kandang/kompos dengan jeda mineralisasi (`30` tick), humifikasi karbon organik tanah dengan ambang & *hysteresis* (`40%`/`60%`), rotasi `Cereal`/`Legume`/`Fallow` dengan fiksasi nitrogen dan penalti monokultur, penanaman penutup berjeda (`60` tick), lindi hara terbawa hujan klaster melalui graf `10` distrik eksplisit, serta audit all-pairs (`1.039.380` pasangan berarah/skenario) pada `97.200` skenario faktorial.
- **Hash Kunci**:
  - `spec_lock_hash`: `5fe45d723295c55192f938d262b76443d6cf44afb2bb88440b2e1fded8117b78`
  - `det_csv_fnv1a`: `4b78c9594ca895b4`
  - `run1_hash`: `4b78c9594ca895b4`
  - `run2_hash`: `4b78c9594ca895b4`
  - `small_csv_fnv1a`: `12f301465df8142b` (`release` dan `dev` identik)

## 2. Masalah dan Tujuan

### Pertanyaan yang Dijawab
1. **FAKTA**: Bagaimana pengiriman pupuk kandang/kompos antardistrik dan jeda mineralisasi (`30` tick) memengaruhi neraca hara tanah, stok amandemen, serta karbon organik tanah dengan *hysteresis* sepanjang `630` tick (`3` siklus @ `210` tick)?
2. **FAKTA**: Bagaimana rotasi legum (`POL_1`), tanaman penutup berjeda (`POL_2`), dan penyangga riparian (`POL_4`) berinteraksi dengan hujan klaster bersama (`RAIN_0`–`RAIN_8`, `D1`–`D4`, `D9`) dalam menekan lindi hara versus *trade-off* pengalihan lindi ke tetangga hilir atau pengurangan hara di pertanian sumber (`POL_3`)?
3. **FAKTA**: Apakah paket gabungan `POL_8` (`POL_1 + POL_2`) di bawah batas lahan/anggaran bersama menghasilkan interaksi non-aditif dibanding penjumlahan efek tunggal?

### Pembeda dari Proyek Pembanding & Pencarian Duplikasi
- **Pencarian Duplikasi**: Pencarian pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `day015b_bocage_c` (`OrchardBlocks`, `NutOrchards` untuk penyerbukan), `day015d_terroir_c` (`SeedOrchards` untuk karbon hutan), `day011d_mottainai_circular_industry_python` (`natural_cellulose_compost` industri), dan `day016f_alpage_ts` (`PastureSprings`). Tidak ditemukan simulasi S14 tentang siklus hara antarpertanian (`MixedFarms`, `Orchards`, `Pastures`, `CompostYards`).
- **Pembanding**: Berbeda dari `day017a_polder_rs` (penangkapan sedimen mangrove & badai pesisir), `day016e_hydria_go` (pasang/gelombang & dispatch energi), dan `day016f_alpage_ts` (lelehan gletser & alokasi hilir).
- **BATAS MODEL**: Seluruh parameter merupakan asumsi sintetis tanpa kalibrasi lapangan dan tidak dapat dijadikan rekomendasi pemupukan.

## 3. Apa yang Dikerjakan Proyek

Proyek membangun biner tunggal `target/release/mezzadria` yang mengeksekusi:
- Mode `small`: `180` skenario representatif (`D0` & `D1` × `9` kebijakan) ke `OUT_DIR ?= out`.
- Mode `run`: `97.200` skenario penuh (`10 × 9 × 5 × 4 × 6 × 9`) dengan `8` worker `std::thread::scope`, menghasilkan `scenarios_all.csv.gz`, `60` berkas sampel (`samples/sc_00000.csv`–`sc_00059.csv`), `6.555` SVG valid XML dalam `6` jenis grafik, `165` tahap (`S001`–`S165`), dan jejak referensi (`traces/trace_all_017b.csv.gz`).
- Mode `workers`: menguji paritas `1/2/4/8` worker pada mode `small`.
- Mode `finalize`: menulis `outputs/day017b/results.json` setelah `bundle_svgs.py verify 017b` dan `merge_scenarios.py verify 017b` lulus bit-demi-bit.

## 4. Uraian Kode

- [`src/rng.rs`](../../projects/rust/day017b_mezzadria_rs/src/rng.rs): `SplitMix64`, `Xoshiro256Pp`, `Fnv1a64`, `pair_hash_noise`, sampler `next_gamma`, `next_beta`, `next_lognormal`, `next_poisson`, `next_categorical`, dan `push_f64_fixed` tanpa `.mul_add(`.
- [`src/registry.rs`](../../projects/rust/day017b_mezzadria_rs/src/registry.rs): `build_farm_ecosystems` (`30` ekosistem × `34` entitas), `build_agri_roles` (`330` peran dari `22 × 15`), `build_districts` (`10` distrik dengan rute angkut & graf aliran lindi eksplisit), dan `build_farm_registry` (`1.020` entitas, setiap peran terpakai minimal `3×`).
- [`src/scenarios.rs`](../../projects/rust/day017b_mezzadria_rs/src/scenarios.rs): `MezzadriaScenario::from_id`, `FarmRule::priority_weights`, dan `MezzadriaLevers::for_policy` (`POL_0`–`POL_8`).
- [`src/nutrient.rs`](../../projects/rust/day017b_mezzadria_rs/src/nutrient.rs): `sample_district_amendment_supply`, `apply_amendments_to_fields` (jeda mineralisasi `30` tick, humifikasi & *hysteresis* SOC `40%`/`60%`), dan `verify_nutrient_fixture`.
- [`src/rotation.rs`](../../projects/rust/day017b_mezzadria_rs/src/rotation.rs): `rotate_crops_and_fix_nitrogen` (rotasi `Cereal`/`Legume`/`Fallow`, penalti monokultur `> 90` tick, jeda tanaman penutup `60` tick), dan `verify_rotation_fixture`.
- [`src/leaching.rs`](../../projects/rust/day017b_mezzadria_rs/src/leaching.rs): `sample_district_rain_forcing`, `compute_district_leachate_exposure` (peredaman riparian & konsentrasi tetangga hilir `POL_4`), `leach_nutrients_by_rain`, dan `verify_leaching_fixture`.
- [`src/pairs.rs`](../../projects/rust/day017b_mezzadria_rs/src/pairs.rs): `PairBitmap` (`16.257` kata `u64`), `FlatDistrictGraph`, dan `evaluate_all_pairs` (`1.039.380` pasangan berarah/skenario).
- [`src/model.rs`](../../projects/rust/day017b_mezzadria_rs/src/model.rs): `FarmWorkerScratch` dan `run_farm_scenario` (`630` tick, verifikasi `3` ledger independen).
- [`src/audit.rs`](../../projects/rust/day017b_mezzadria_rs/src/audit.rs): `run_farm_parallel` (`std::thread::scope`), `audit_farm_metrics`, dan `format_farm_csv_row`.
- [`src/stats.rs`](../../projects/rust/day017b_mezzadria_rs/src/stats.rs): `analyze_farm_crn` (`R = 30` replikasi sentinel CRN, `H1`–`H3`, `POL_1 × POL_2`, plasebo, pembeda `30` ekosistem).
- [`src/report_svg.rs`](../../projects/rust/day017b_mezzadria_rs/src/report_svg.rs): `AgriSvgCanvas` dan `generate_farm_svgs` (`6.555` SVG dalam `6` jenis grafik).
- [`src/stages.rs`](../../projects/rust/day017b_mezzadria_rs/src/stages.rs): `build_farm_stages` (`S001`–`S165`, `105.660` entri manifest logis).
- [`src/output.rs`](../../projects/rust/day017b_mezzadria_rs/src/output.rs): `JsonWriter`, `write_farm_scenarios_and_samples`, `write_farm_trace_csv`, `write_farm_run_meta`, dan `write_farm_results_json`.
- [`tests/selftest.rs`](../../projects/rust/day017b_mezzadria_rs/tests/selftest.rs): tepat `1` fungsi `#[test]` `selftest_mezzadria_s14`.

## 5. Metode dan Alur Kerja

1. **Inisialisasi**: `build_farm_registry()` membangun `1.020` entitas, `330` peran, `30` ekosistem, dan `10` distrik.
2. **Eksekusi Paralel**: `run_farm_parallel` membagi `97.200` skenario ke `8` worker statis dengan `FarmWorkerScratch` pra-alokasi (`0` alokasi hot-loop).
3. **Simulasi 630 Tick**: tiap tick membangkitkan hujan dan pasokan amandemen per distrik, memindahkan pupuk kandang antardistrik (`apply_amendments_to_fields`), memutar tanaman & fiksasi N (`rotate_crops_and_fix_nitrogen`), serta menghitung lindi hilir (`leach_nutrients_by_rain`).
4. **Tiga Ledger Independen**:
   - Hara tanah: `initial_soil_n + applied_manure + applied_compost + fixed == crop_offtake + leached + final_soil_n`
   - Stok amandemen: `initial_amend + produced + received == applied + shipped + final_amend`
   - Karbon organik: `initial_soc + humified_c == mineralized_c + final_soc`
5. **Audit All-Pairs & Output**: `evaluate_all_pairs` mengaudit bitmap `1020×1020`, lalu arsip diverifikasi sebelum `results.json` ditulis.

## 6. Output yang Ditargetkan

- `outputs/day017b/scenarios_all.csv.gz` (`97.200` baris, `_scenario` kolom pertama, `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0`).
- `outputs/day017b/svgs_all.tar.gz` (`>= 6.555` SVG valid XML, `<= 15.360` B, `>= 6` jenis grafik, hash unik `100%`, `min < median < max`).
- `outputs/day017b/results.json` (`<= 200` KB, `15` kriteria `C01`–`C15`, `9` entri `policy_crn_summary`).

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 steps=630 stages=165 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` (`30×4 + 300×3 = 1020`) |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0`, uji lubang `missing_pairs=1` lulus di `selftest` |
| `C04_ReferenceTrace` | `tercapai` | `trace_all_017b.csv.gz` valid (`1,3` KB) |
| `C05_IndependentLedgers` | `tercapai` | `ledger_failures=0` di seluruh `97.200` skenario |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `verify_nutrient_fixture`, `verify_rotation_fixture`, `verify_leaching_fixture` lulus |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=30/30` (ambang `>=20/30`) |
| `C09_DeterminismParity` | `tercapai` | `run1_hash == run2_hash == 4b78c9594ca895b4`, worker `1/2/4/8` = `12f301465df8142b` |
| `C10_OutputVolumes` | `tercapai` | `6.555` SVG (`6` jenis, `960`/`1764`/`3014` B, `6.555` hash unik), `105.660` manifest |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` pada `17` kolom metrik |
| `C12_AntiVacuous` | `sebagian` | `loop_allocs=0`, `policy_crn_summary` `0` vacuous, namun `2` flag pada `H2`/`H3` |
| `C13_CRNAndHypotheses` | `sebagian` | `H2` (`+100,95%`, `-38,67%`) & `H3` (`-26,00%`, `+16,00%`) lulus arah/ambang; `H1` gagal ambang lindi siklus 3 (`-1,82%` vs `<= -5%`, SOC `+169,52%`); plasebo `t=0,0000` (`ns`); interaksi `POL_1×POL_2` = `-22.612,90` (`SE=740,09`) |
| `C14_ArchiveAndSchema` | `tercapai` | `bundle_svgs.py verify 017b` OK (`6555`), `merge_scenarios.py verify 017b` OK (`97200`, `sample_mismatch=0`) |
| `C15_ScopePortabilityDocs` | `tercapai` | `3.555` baris logika Rust (`3.938` total), `clippy` `0` peringatan, `/tmp` & `dev` vs `release` identik |

## 8. Bagian yang Belum Tercapai & Deviasi

### Hasil `sebagian` (`C12`, `C13`)
- **FAKTA**: Pada `H1_POL2_CoverCropLag` (`D1`), `POL_2` menaikkan SOC sebesar `+169,52%` (`t=20,08`) dan menurunkan `cycle3_leached_unit` sebesar `-1,82%` (`t=-15,67`), tidak mencapai ambang praregistrasi `-5%` sehingga `H1` berstatus `false` dan `C13` dicatat `sebagian`.
- **HIPOTESIS**: Penurunan lindi pada siklus 1 dan 2 oleh tanaman penutup membuat stok `soil_n` yang tersisa di siklus 3 lebih besar, sehingga penurunan laju lindi per unit hara sebagian terimbangi oleh basis stok `soil_n` yang lebih tinggi pada siklus 3.
- **FAKTA**: Pada sentinel CRN `R=30`, `H2` (`ta=330,34`, `d > 50`) dan `H3` (`ta=-26000000`, `tb=16000000` karena rasio perlindungan/pantulan tetap menghantam lantai `SE=1e-6`) memicu `2` entri `vacuous_flags`, sehingga `C12` dilaporkan jujur sebagai `sebagian`.

### Deviasi dari Prompt
1. **Perbaikan Typo `meta.json`**: Teks prompt menyebut `session: "a"`, namun `nomor_hari_sesi` adalah `day017b` dan standar `UMM-11` / `check_project_standard.py` mensyaratkan konsistensi sesi `b`; `meta.json` diisi `"session": "b"`.
2. **Perbandingan `compare_sim_code.py`**: Skrip `scripts/compare_sim_code.py` hanya memindai `.c`/`.cpp` sehingga menghasilkan `baris=0` untuk Rust/Go/TS. Perhitungan ulang baca-saja dengan komentar dibuang menghasilkan kode domain-spesifik `71,54%` vs `day017a_polder_rs`, `97,79%` vs `day016e_hydria_go`, dan `97,06%` vs `day016f_alpage_ts`.
3. **Jejak Referensi**: `trace_all_017b.csv.gz` berukuran `1,3` KB (`< 5` MB), disampling tiap `10` tick pada `sc_00000`.

## 9. Landasan Teori (36 Poin Terkait Implementasi)

1. **PRNG `SplitMix64` Seeding**: Inisialisasi status `256`-bit dari seed skenario `64`-bit (`splitmix_step` di `src/rng.rs`).
2. **PRNG `Xoshiro256++`**: Generator deterministik periode `2^256 - 1` (`Xoshiro256Pp::next_u64` di `src/rng.rs`).
3. **Hashing FNV-1a 64-bit**: Verifikasi deterministik byte CSV dan SVG (`Fnv1a64::update` di `src/rng.rs`).
4. **Derau Pasangan Deterministik**: Pencampuran hash `(i, j, pair_seed)` untuk fluks berarah (`pair_hash_noise` di `src/rng.rs`).
5. **Transformasi Box–Muller**: Pembangkitan peubah normal baku (`Xoshiro256Pp::next_normal` di `src/rng.rs`).
6. **Distribusi Gamma Marsaglia–Tsang**: Pembangkitan fluks hara & pasokan positif (`Xoshiro256Pp::next_gamma` di `src/rng.rs`).
7. **Distribusi Beta dari Rasio Gamma**: Pemodelan fraksi serapan dan retensi tanah (`Xoshiro256Pp::next_beta` di `src/rng.rs`).
8. **Distribusi Lognormal Berekor Kanan**: Pemodelan massa hara & lindi (`Xoshiro256Pp::next_lognormal` di `src/rng.rs`).
9. **Distribusi Poisson Knuth**: Pemodelan kejadian aplikasi & panen diskret (`Xoshiro256Pp::next_poisson` di `src/rng.rs`).
10. **Distribusi Kategorikal Diskret**: Pemilihan fase tanaman rotasi (`Xoshiro256Pp::next_categorical` di `src/rng.rs`).
11. **Konservasi Massa Hara Tanah**: Neraca independen pupuk + kompos + fiksasi = serapan + lindi + akhir (`run_farm_scenario` di `src/model.rs`).
12. **Konservasi Stok Amandemen**: Neraca independen awal + produksi + terima = aplikasi + kirim + akhir (`run_farm_scenario` di `src/model.rs`).
13. **Konservasi Karbon Organik Tanah**: Neraca independen awal + humifikasi = mineralisasi + akhir (`run_farm_scenario` di `src/model.rs`).
14. **Jeda Mineralisasi Pupuk Kandang**: Antrean siklik `30` tick sebelum N organik tersedia (`apply_amendments_to_fields` di `src/nutrient.rs`).
15. **Humifikasi & Hysteresis SOC**: Status `degraded_soil` saat SOC `< 40%`, pulih saat `>= 60%` (`apply_amendments_to_fields` di `src/nutrient.rs`).
16. **Residu Tanaman Penutup ke SOC**: Kontribusi biomassa penutup ke humifikasi karbon (`apply_amendments_to_fields` di `src/nutrient.rs`).
17. **Rotasi Tanaman 3-Fase**: Pergeseran `Cereal` → `Legume` → `Fallow` tiap `70` tick (`rotate_crops_and_fix_nitrogen` di `src/rotation.rs`).
18. **Fiksasi Nitrogen Simbiotik**: Penambahan `fixed_nutrient_unit` pada fase `Legume` (`rotate_crops_and_fix_nitrogen` di `src/rotation.rs`).
19. **Penalti Monokultur Berkelanjutan**: Kenaikan serapan `1,28×` saat `monoculture_streak > 90` (`rotate_crops_and_fix_nitrogen` di `src/rotation.rs`).
20. **Jeda Tanaman Penutup (`60` Tick)**: Antrean tunda `COVER_CROP_LAG_TICKS` sebelum kanopi penutup efektif (`rotate_crops_and_fix_nitrogen` di `src/rotation.rs`).
21. **Graf Distrik Pertanian Eksplisit**: Matriks jarak angkut dan aliran hilir `10` distrik (`build_districts` di `src/registry.rs`).
22. **Hujan Klaster Bersama**: Korelasi spasial hujan per distrik (`sample_district_rain_forcing` di `src/leaching.rs`).
23. **Lindi Hara Terbawa Hujan**: Fungsi kepekaan tanah, kapasitas retensi, dan tutupan (`leach_nutrients_by_rain` di `src/leaching.rs`).
24. **Refleksi Penyangga Riparian**: Penurunan lindi terlindung dan pemusatan aliran ke tetangga hilir pada `POL_4` (`compute_district_leachate_exposure` di `src/leaching.rs`).
25. **Desain Faktorial Penuh**: Kisi `10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario (`MezzadriaScenario::from_id` di `src/scenarios.rs`).
26. **Common Random Numbers (CRN)**: Seed bersama lintas `POL_0`–`POL_8` (`MezzadriaScenario::from_id` di `src/scenarios.rs`).
27. **Replikasi Sentinel & Lantai SE**: Uji `t` berpasangan pada `R = 30` replikasi dengan `SE >= 1e-6` (`analyze_farm_crn` di `src/stats.rs`).
28. **Deteksi Klaim Hampa**: Penandaan otomatis `|t| > 1000` atau `|d| > 50` (`analyze_farm_crn` di `src/stats.rs`).
29. **Interaksi Non-Aditif `POL_1 × POL_2`**: Evaluasi batas lahan bersama `POL_8` (`analyze_farm_crn` di `src/stats.rs`).
30. **Kontrol Negatif Plasebo**: Aliran PRNG identik kontrol pada jalur label-nol (`run_farm_scenario` di `src/model.rs`).
31. **Audit All-Pairs Berarah**: Evaluasi `1.039.380` pasangan/skenario dengan alasan domain (`evaluate_all_pairs` di `src/pairs.rs`).
32. **Bitmap Cakupan Pasangan**: Audit bit-set `16.257` kata `u64` untuk `missing_pairs` dan `self_pairs` (`PairBitmap::audit` di `src/pairs.rs`).
33. **Kontrol Negatif Lubang Pasangan**: Injeksi lubang `Some((15, 42))` memicu `missing_pairs == 1` (`selftest_mezzadria_s14` di `tests/selftest.rs`).
34. **Paralelisme Statis Berurut ID**: `std::thread::scope` tanpa `unsafe` atau `rayon` (`run_farm_parallel` di `src/audit.rs`).
35. **Pra-Alokasi Memori Hot-Loop**: `FarmWorkerScratch` dan `PairBitmap` dialokasikan sekali per worker (`FarmWorkerScratch::new` di `src/model.rs`).
36. **Pemformatan Bebas Lokal & Anti-FMA**: Desimal tetap dan larangan `.mul_add(` untuk paritas `dev` vs `release` (`push_f64_fixed` di `src/rng.rs`).

## 10. Kesimpulan dan Batasan

- **HASIL**: Simulasi Rust 2021 `day017b_mezzadria_rs` menuntaskan `97.200` skenario dalam `524,57 s` (`8m 45s`) dengan `8` worker, `peak_rss = 95,66 MiB`, determinisme bit-identik antar-run (`4b78c9594ca895b4`) dan antar-worker `1/2/4/8` (`12f301465df8142b`), `0` pelanggaran standar, `0` peringatan clippy, serta `6.555` SVG valid dalam `6` jenis grafik.
- **BATAS MODEL**: Seluruh dinamika siklus hara adalah asumsi sintetis; kegagalan ambang `H1` (`-1,82%` vs `-5%`) serta flag `vacuous` pada `H2`/`H3` dilaporkan apa adanya tanpa penyetelan parameter pasca-kunci SPEC.

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/rust/day017b_mezzadria_rs/SPEC.md) (`sha256: 5fe45d723295c55192f938d262b76443d6cf44afb2bb88440b2e1fded8117b78`)
- Hasil terstruktur: [`results.json`](../../outputs/day017b/results.json)
- Arsip skenario & SVG: [`scenarios_all.csv.gz`](../../outputs/day017b/scenarios_all.csv.gz), [`svgs_all.tar.gz`](../../outputs/day017b/svgs_all.tar.gz), [`trace_all_017b.csv.gz`](../../outputs/day017b/traces/trace_all_017b.csv.gz)
- Sampel SVG terlacak: [`fig_0000.svg`](../../outputs/day017b/svgs/fig_0000.svg)–[`fig_0023.svg`](../../outputs/day017b/svgs/fig_0023.svg)
- Teori eksternal (dari ingatan literatur, bukan kalibrasi empiris): Blackman & Vigna (2021) untuk `xoshiro256++`; Marsaglia & Tsang (2000) untuk sampler Gamma; Knuth untuk sampler Poisson; konsep siklus nitrogen agroekosistem dan *hysteresis* karbon organik tanah sebagai inspirasi struktur mekanisme sintetis.
