# day012a — Kōryū: Federasi Pertukaran Talenta & Kapabilitas Keterampilan Sintetis (Rust)

> **Cakupan Sintetis**: Seluruh organisasi (`ENT_0000`–`ENT_1087`), peran (`R000`–`R351`), jam-kompetensi, parameter peluruhan/kredensial, biaya transisi, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau analisis pasar kerja dunia nyata, dan tidak menyebut perusahaan atau orang sungguhan.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day012a`
- **Tanggal**: `2026-12-01` (WITA / `Asia/Makassar`)
- **Topik**: Kōryū: Federasi Pertukaran Talenta & Kapabilitas Keterampilan Sintetis
- **Asal Nama**: `Kōryū` (交流 — pertukaran atau interaksi) dari `reference.md` lokal; dipilih karena paling sesuai untuk pertukaran jam-kompetensi lintas sektor dan belum dipakai pada `day001a`–`day011f`.
- **Jenis / Bahasa**: `sim` / `Rust` (`edition = "2021"`, `rustc 1.93.1`, hanya `std`, `#![forbid(unsafe_code)]`, tanpa crate eksternal, `target_arch=aarch64`, profil release `opt-level=3`, `lto="fat"`, `codegen-units=1`, tanpa `mul_add`/FMA).
- **Direktori Proyek**: [`projects/rust/day012a_koryu_rust/`](../../projects/rust/day012a_koryu_rust/)
- **Ringkasan**: Simulasi federasi pertukaran talenta sintetis berskala `1.088` entitas, `352` peran kanonis (`32 × 11`), `32` ekosistem sektor (`34` entitas/ekosistem), `660` langkah waktu, `1.182.656` interaksi berarah per skenario, `101.250` skenario faktorial penuh, dan `175` tahap (`S001`–`S175`) dengan format output RAMPING (`.csv.gz` & `.tar.gz`).

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana mekanisme pencocokan, pelatihan ulang (*reskilling*), penempatan langsung, dan peminjaman kapabilitas antar `1.088` organisasi lintas `32` ekosistem sektor memengaruhi rasio produktif, penolakan akibat peluruhan/kredensial, beban lembur sintetis, dan pemerataan Gini?
2. Bagaimana `9` kebijakan intervensi (`POL_0_NoIntervention` s.d. `POL_8_BalancedKoryu`) berkinerja pada grid faktorial `101.250` skenario (`10 × 9 × 5 × 5 × 5 × 9`) dan studi CRN berpasangan (`48 × 16 × 9 = 6.912` evaluasi, ambang `>= 3 SE`)?
3. Apakah cakupan *all-pairs* `1.182.656` pasangan berarah per skenario (dihitung nyata dari bitmap di loop evaluasi, bukan konstanta), konservasi integer jam-kompetensi (`offered == placed + reskilled + rejected + decayed + queued`), *zero constant columns*, dan paritas arsip bit-per-bit terpenuhi?

**Pemisahan Epistemik**:
- **FAKTA**: Kode Rust stdlib murni (`3.474` baris logika Rust, `3.780` baris total, `cargo fmt --check` dan `cargo clippy --all-targets -- -D warnings` bersih), `make selftest` (`cargo test --release --test selftest` + `./target/release/koryu selftest`), `3×` bench (`0,1565 s`, `0,1727 s`, `0,1737 s`; median `0,1727 s`, MAD `0,0010 s`), paritas worker `1/2/4/8` (`815749ff3829f032`), dua *full run* `101.250` skenario (`138,645 s` dan `132,858 s` pada `8` thread, `aarch64`), `6.960` SVG valid XML, dan verifikasi bit-per-bit `.csv.gz`/`.tar.gz` telah dijalankan langsung.
- **ASUMSI**: Parameter peluruhan keterampilan, kapasitas kursi pelatihan/penempatan, ambang kredensial, biaya transisi, dan bobot beban lembur dimodelkan secara sintetis dalam satuan integer (basis points / ppm).
- **HASIL**: Seluruh keluaran terukur tersimpan pada [`outputs/day012a/results.json`](../../outputs/day012a/results.json), `scenarios_all.csv.gz` (`101.250` baris, `6,8 MB`), `svgs_all.tar.gz` (`6.960` SVG, `314 KB`), dan `trace_all_012a.csv.gz` (`6,1 KB`).
- **BATAS MODEL**: Model bersifat konseptual; tidak merepresentasikan pasar kerja dunia nyata, upah, atau regulasi sertifikasi profesi aktual.

**Cek Duplikasi**: Penelusuran `grep -rniE "talenta|keterampilan|penempatan|tenaga kerja|workforce|reskill|skill"` pada `docs/project-explanations/` dan `docs/ROADMAP.md` memastikan tidak ada proyek pertukaran talenta atau kapabilitas keterampilan lintas-sektor pada `day001a`–`day011f` (kata *skill*/*keterampilan* hanya muncul sepintas sebagai bagian konteks umum di `day010b`).

---

## 3. Apa yang Dikerjakan Proyek & Perbandingan `11f → 12a`

| Besaran | `day011f` (Kintsugi, Go aktual) | `11f × 1,25` (ceil) | `day012a` (Kōryū, Rust) | Kenaikan |
| :--- | :---: | :---: | :---: | :---: |
| Entitas | 850 | 1.063 | **1.088** (`ENT_0000`–`ENT_1087`) | +28,0% |
| Peran Kanonis | 275 (`25×11`) | 344 | **352** (`32×11`) | +28,0% |
| Ekosistem | 25 | 32 | **32** (`34`/ekosistem) | +28,0% |
| Skenario | 81.000 | 101.250 | **101.250** (`10×9×5×5×5×9`) | +25,0% |
| Pasangan berarah/skenario | 721.650 | 902.063 | **1.182.656** (`1088×1087`) | +63,9% |
| Langkah waktu | 525 | 657 | **660** | +25,7% |
| Tahap | 138 | 173 | **175** (`S001`–`S175`) | +26,8% |
| Kriteria a priori | 19 | 24 | **24** (`C01`–`C24`) | +26,3% |
| SVG | 5.564 | 6.955 | **6.960** (maks `2.950 B`) | +25,1% |
| Entri manifest logis | 87.965 | 109.957 | **109.969** | +25,0% |
| Baris logika bahasa | 2.354 (Go) | 2.943 | **3.474** (Rust; total `3.780`) | +47,6% |

**Pelajaran Audit (`11e` & `11f`) yang Diterapkan**:
1. **Cakupan pasangan dihitung nyata**: `evaluate_scenario_pairs` di `src/pairs.rs` mengisi bitmap `[u64; 18496]` per skenario di dalam loop evaluasi dan menghitung `observed_pairs`, `missing_pairs`, serta `self_pairs` lewat `audit_bitmap_counts` (`count_ones()`), bukan konstanta; ditambah kontrol negatif `test_holed_pair_table_negative_control` yang mendeteksi `missing_pairs == 1`.
2. **Sinkronisasi `results.json` pasca-verifikasi**: `make verify` menjalankan `bundle_svgs.py verify` dan `merge_scenarios.py verify`, lalu memanggil `./target/release/koryu finalize` untuk menyinkronkan `C15_ArchiveParity` ke `tercapai`.
3. **Baris logika jujur**: Seluruh `352` peran, `1.088` entitas, `175` tahap, dan `96` fixture dibangkitkan saat runtime dari aturan kompak (`3.474` baris logika Rust, `3.780` total).
4. **Tautan relatif**: `koryu_gallery.html` dan seluruh dokumen hanya memakai tautan relatif.

---

## 4. Uraian Kode

- [`src/lib.rs`](../../projects/rust/day012a_koryu_rust/src/lib.rs): Deklarasi modul dan `#![forbid(unsafe_code)]`.
- [`src/rng.rs`](../../projects/rust/day012a_koryu_rust/src/rng.rs): `splitmix64_next`, `Xoshiro256`, `derive_scenario_seed`, `derive_entity_seed`, `fnv1a_bytes`, `mul_no_fma`, `mul_add_no_fma`.
- [`src/registry.rs`](../../projects/rust/day012a_koryu_rust/src/registry.rs): Konstanta skala & baseline 11f, `32` `ECOSYSTEMS`, `10` `DISRUPTIONS`, `9` `REGIMES`, `5` `COSTS`, `5` `CAPACITIES`, `5` `CONTRACTS`, `9` `POLICIES`, `24` `CRITERIA_SPECS`, `build_roles_352`, `build_role_compat_matrix`, `build_entities_1088`, `audit_registry`.
- [`src/model.rs`](../../projects/rust/day012a_koryu_rust/src/model.rs): `SkillHourLedger`, `evaluate_skill_offer`, `verify_model_fixtures_and_negatives`, `compute_ecosystem_metrics` (`32` cabang sektor), `run_ecosystem_control_benchmarks`, `verify_96_ecosystem_fixtures`.
- [`src/pairs.rs`](../../projects/rust/day012a_koryu_rust/src/pairs.rs): `build_pairs_table` (`1.182.656` pasangan), `audit_bitmap_counts`, `test_holed_pair_table_negative_control`, `equity_gini`, `evaluate_scenario_pairs`.
- [`src/scenarios.rs`](../../projects/rust/day012a_koryu_rust/src/scenarios.rs): `build_factorial_jobs` (`101.250` skenario), `run_factorial_workers` (`std::thread::scope` `1/2/4/8`), `hash_worker_run`, `run_crn_sentinel_study`, `run_decay_sensitivity_study`.
- [`src/analytics.rs`](../../projects/rust/day012a_koryu_rust/src/analytics.rs): `compute_factor_sweep`, `compute_policy_pareto`, `compute_ecosystem_dispersion`.
- [`src/audit.rs`](../../projects/rust/day012a_koryu_rust/src/audit.rs): `audit_all_scenarios` (cakupan, konservasi, finite/bounds, kolom konstan, `vacuous_flags`).
- [`src/output.rs`](../../projects/rust/day012a_koryu_rust/src/output.rs): `write_scenarios_and_samples`, `generate_svgs_6960` + `koryu_gallery.html`, `write_ecosystem_files`, `write_reference_trace`.
- [`src/stages.rs`](../../projects/rust/day012a_koryu_rust/src/stages.rs): `run_full_175_stages` (`S001`–`S175`, `results.json`) dan `finalize_results_json`.
- [`src/main.rs`](../../projects/rust/day012a_koryu_rust/src/main.rs) & [`tests/selftest.rs`](../../projects/rust/day012a_koryu_rust/tests/selftest.rs): CLI (`selftest`, `small`, `run`, `bench`, `workers`, `finalize`) dan tes integrasi tunggal `selftest`.

---

## 5. Metode dan Alur Kerja

1. **Inisialisasi Registry**: `build_roles_352` dan `build_entities_1088` membangun `352` peran unik dan `1.088` entitas (`34` per ekosistem).
2. **All-Pairs Table**: `build_pairs_table` memprahitung `1.182.656` pasangan berarah `(i, j)` (`i != j`) lintas `660` langkah waktu.
3. **Eksekusi Faktorial Paralel**: `run_factorial_workers` membagi `101.250` skenario ke `8` thread via `std::thread::scope` dengan buffer bitmap lokal per-thread, menjaga konservasi `hours_offered == hours_placed + hours_reskilled + hours_rejected + hours_decayed + hours_queued`.
4. **CRN & Sensitivitas**: `run_crn_sentinel_study` (`6.912` evaluasi) dan `run_decay_sensitivity_study` (`768` pasangan) menguji signifikansi `>= 3 SE`.
5. **Verifikasi Arsip & Finalisasi**: `make verify` memverifikasi `.csv.gz` & `.tar.gz` bit-per-bit lalu menjalankan `finalize` untuk memperbarui `results.json`.

---

## 6. Output yang Ditargetkan

- `scenarios_all.csv.gz` (`101.250` baris, `0` kolom konstan), `samples/sc_00000..00059.csv` (`60` sampel).
- `svgs_all.tar.gz` (`6.960` SVG valid XML ≤ `15 KB`), `traces/trace_all_012a.csv.gz` (`660` langkah referensi + `32` ekosistem + `48` sentinel).
- `results.json` (`8,5 KB < 200 KB`, `24` kriteria), `109.969` entri manifest logis, dan `3.474` baris logika Rust.

---

## 7. Status Pencapaian (`24/24` Tercapai)

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `ent=1088 role=352 eco=32 steps=660 sc=101250` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34` |
| `C03_AllPairsComputed` | `tercapai` | `checked=101250 pair_mismatch=0` |
| `C04_HoleNegControl` | `tercapai` | `hole_detected=true` (`missing_pairs=1`) |
| `C05_ReferenceTrace` | `tercapai` | `obs=1182656 miss=0 self=0` |
| `C06_HoursLedger` | `tercapai` | `unbalanced=0` pada `101.250` skenario |
| `C07_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C08_HandFixtures` | `tercapai` | `model_ok=true fix96_ok=true` |
| `C09_EcosystemDistinct` | `tercapai` | `distinct_eco=31/32` (`>= 24/32`) |
| `C10_DeterminismParity` | `tercapai` | `w1_2_4_8=815749ff3829f032 parity=true`; 2× full run identik |
| `C11_OutputVolumes` | `tercapai` | `rows=101250 svgs=6960 max_b=2950 manifest=109969` |
| `C12_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C13_AntiVacuous` | `tercapai` | `vacuous_flags=0` |
| `C14_NegativeControls` | `tercapai` | `neg_ctrls_ok=true` |
| `C15_ArchiveParity` | `tercapai` | `merge_scenarios=OK bundle_svgs=OK` |
| `C16_LogicalRustLines` | `tercapai` | `logical_rust_lines=3474 total=3780` |
| `C17_CRNSignificance` | `tercapai` | `sig_policies_ge_3se=8/8` (`t_stat` `41.95`–`52.41`) |
| `C18_CleanTracked` | `tercapai` | `relative_links_only` |
| `C19_SyntheticScope` | `tercapai` | `synthetic_disclaimer=true` |
| `C20_EcosystemConservation` | `tercapai` | `eco_unbalanced=0` |
| `C21_DecaySensitivity` | `tercapai` | `shift=0.005409 t=44.86` |
| `C22_CSVSchemaParity` | `tercapai` | `schema_cols=23 non_finite=0` |
| `C23_WorkerArchParity` | `tercapai` | `arch=aarch64 w_hash=815749ff3829f032` |
| `C24_UpscaleVerified` | `tercapai` | `upscale_all_ge_1.25x=true` |

---

## 8. Deviasi dan Catatan

1. **Target `day012a` mengikuti hasil aktual `day011f` × 1,25**: Karena aktual `day011f` (`5.564` SVG, `87.965` manifest, `2.354` baris logika) melebihi target awal 11f, target minimum `day012a` dinaikkan menjadi `>= 6.955` SVG (tercapai `6.960`), `>= 109.957` manifest (tercapai `109.969`), dan `>= 2.943` baris logika (tercapai `3.474`).
2. **Ukuran `scenarios_all.csv.gz` (`6,8 MB`)**: Dengan `101.250` baris (`1,25×` dari `81.000` baris `11f` yang berukuran `4,39 MB`) dan `24` kolom (`_file` + `23` metrik), arsip terkompresi `gzip -n -9` berukuran `6,8 MB` — tetap di bawah batas commit `12 MB`, namun di atas angka nominal `5 MB`.
3. **Trace gabungan `trace_all_012a.csv.gz` (`6,1 KB`)**: Untuk menjaga ukuran di bawah `5 MB`, trace menyimpan ringkasan seluruh `660` langkah referensi (`1.182.656` pasangan terverifikasi unik), `32` ringkasan ekosistem, dan `48` jejak sentinel.

---

## 9. Landasan Teori (38 Konsep dalam Kode)

1. **Pertukaran Talenta Kōryū**: Alokasi jam-kompetensi antar-organisasi lintas sektor (`model.rs`: `evaluate_skill_offer`).
2. **Konservasi Jam-Kompetensi Integer**: Kekekalan `hours_offered = placed + reskilled + rejected + decayed + queued` (`model.rs`: `SkillHourLedger`).
3. **Peluruhan Keterampilan (*Skill Decay*)**: Penyusutan kapabilitas berdasarkan `base_decay_ppm` dan rezim `REG_0`–`REG_8` (`registry.rs`, `pairs.rs`).
4. **Gerbang Kredensial & Sertifikasi**: Penolakan sah apabila peluruhan efektif melebihi `tol_ppm` (`pairs.rs`).
5. **Pelatihan Ulang (*Reskilling*) Berkapasitas**: Konversi sisa jam-kompetensi menjadi kapabilitas baru dibatasi `cap_hours` (`pairs.rs`).
6. **Antrean Kapasitas (*Capacity Queuing*)**: Penampungan jam-kompetensi yang lolos kredensial namun tertahan kursi penempatan (`pairs.rs`).
7. **Beban Lembur Sintetis (*Overtime Impact*)**: Penalti beban kerja akibat antrean dan penolakan per sektor (`pairs.rs`).
8. **Biaya Transisi Berbasis Kontrak**: Diferensiasi friksi biaya pada `CONT_0`–`CONT_4` (`registry.rs`).
9. **Subsidi Pelatihan (`POL_1_TrainingSubsidy`)**: Peningkatan hasil *reskilling* dan penurunan biaya transisi (`registry.rs`).
10. **Magang Bersama (`POL_2_JointApprenticeship`)**: Penguatan kecocokan lintas-peran melalui program magang bersama (`registry.rs`).
11. **Kredensial Portabel (`POL_3_PortableCredentials`)**: Relaksasi hambatan sertifikasi antar-sektor (`registry.rs`).
12. **Bursa Terbuka (`POL_4_OpenExchange`)**: Perluasan pencocokan langsung lintas-ekosistem (`registry.rs`).
13. **Kontrak Jaminan Penempatan (`POL_5_PlacementGuarantee`)**: Pengurangan risiko penolakan penempatan (`registry.rs`).
14. **Koordinasi Kapasitas Kursi (`POL_6_SeatCapacityCoord`)**: Penyelarasan kapasitas kursi pelatihan antar-organisasi (`registry.rs`).
15. **Rotasi Lintas Sektor (`POL_7_CrossSectorRotation`)**: Peningkatan afinitas transfer antar-ekosistem (`registry.rs`).
16. **Paket Seimbang Kōryū (`POL_8_BalancedKoryu`)**: Kombinasi seimbang seluruh mekanisme intervensi (`registry.rs`).
17. **Afinitas Transfer 32-Bit (*Synergy Mask*)**: Pengkodean keterhubungan antar `32` sektor lewat bitmask `synergy_mask` (`registry.rs`, `pairs.rs`).
18. **Matriks Kompatibilitas 352 Peran**: Skor kecocokan antar `32 × 11` peran kanonis (`registry.rs`: `build_role_compat_matrix`).
19. **Graf Berarah Lengkap All-Pairs**: Evaluasi `1.088 × 1.087 = 1.182.656` pasangan berarah per skenario (`pairs.rs`: `build_pairs_table`).
20. **Audit Cakupan Bitmap Per-Skenario**: Array `[u64; 18496]` dan `count_ones()` untuk menghitung `observed_pairs` nyata (`pairs.rs`: `audit_bitmap_counts`).
21. **Kontrol Negatif Tabel Berlubang**: Pembuktian bahwa penghapusan 1 pasangan terdeteksi `missing_pairs == 1` (`pairs.rs`: `test_holed_pair_table_negative_control`).
22. **Kontrol Negatif Nol-Kapasitas**: Pembuktian `cap_hours = 0` memaksa penempatan nol (`model.rs`: `verify_model_fixtures_and_negatives`).
23. **Kontrol Negatif Peluruhan Berlebih**: Pembuktian `decay > tol_ppm` memaksa `rejected` penuh (`model.rs`).
24. **Penjadwalan Deterministik 660 Langkah**: Distribusi interaksi ke `660` langkah waktu tanpa alokasi heap (`pairs.rs`).
25. **PRNG SplitMix64**: Pencampur bit 64-bit dengan `wrapping_add`/`wrapping_mul` eksplisit (`rng.rs`: `splitmix64_next`).
26. **PRNG xoshiro256++**: Generator berperiode $2^{256}-1$ (`rng.rs`: `Xoshiro256`).
27. **Pencegahan Kontraksi FMA**: Pembungkus `mul_no_fma` & `mul_add_no_fma` untuk konsistensi `aarch64` vs `x86_64` (`rng.rs`).
28. **Hashing Deterministik FNV-1a 64-Bit**: Verifikasi paritas CSV, SVG, dan worker (`rng.rs`: `fnv1a_bytes`).
29. **Desain Faktorial Penuh 6-Dimensi**: Grid `10 × 9 × 5 × 5 × 5 × 9 = 101.250` skenario (`scenarios.rs`: `build_factorial_jobs`).
30. **Paralelisme `std::thread::scope`**: Eksekusi multi-thread deterministik dengan agregasi berurutan (`scenarios.rs`: `run_factorial_workers`).
31. **Common Random Numbers (CRN)**: Evaluasi berpasangan pada `48 × 16 × 9 = 6.912` skenario sentinel (`scenarios.rs`: `run_crn_sentinel_study`).
32. **Uji Signifikansi 3-SE & CI95 Wald**: Statistik $t$ berpasangan pada selisih kebijakan vs kontrol (`scenarios.rs`).
33. **Uji Sensitivitas Rezim Peluruhan**: Pergeseran metrik produktif pada `REG_2` vs `REG_1` (`scenarios.rs`: `run_decay_sensitivity_study`).
34. **Koefisien Gini Pemerataan Sektor**: Ukuran ketimpangan rasio produktif lintas `32` ekosistem (`pairs.rs`: `equity_gini`).
35. **Frontier Pareto Kebijakan**: Identifikasi kebijakan tak-terdominasi pada ruang `(mean_cost_k, mean_productive)` (`analytics.rs`: `compute_policy_pareto`).
36. **Sapuan Sensitivitas Faktor**: Agregasi rata-rata per level untuk `6` dimensi faktorial (`analytics.rs`: `compute_factor_sweep`).
37. **Audit Kolom Konstan & Anti-Hampa**: Deteksi otomatis kolom konstan dan `vacuous_flags` (`audit.rs`: `audit_all_scenarios`).
38. **Arsip Deterministik Gzip/Tar (Zero Metadata)**: Pengemasan ulang `scenarios_all.csv.gz` dan `svgs_all.tar.gz` tanpa mtime/uid/gid (`Makefile`, `bundle_svgs.py`).

---

## 10. Kesimpulan dan Batasan

- Proyek `day012a_koryu_rust` memenuhi seluruh `24/24` kriteria a priori dengan `3.474` baris logika Rust (`#![forbid(unsafe_code)]`), nol dependensi eksternal, paritas worker `1/2/4/8` (`815749ff3829f032`), dan dua *full run* `101.250` skenario yang identik bit-per-bit (`0fb25b3f9a6d3e1b128f81e6087e4cc880d0f9013cf289576edc9c5a10f9fb25`).
- Keterbatasan: seluruh parameter bersifat sintetis dan tidak dikalibrasi ke data ketenagakerjaan dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Spesifikasi & Kode: [`SPEC.md`](../../projects/rust/day012a_koryu_rust/SPEC.md), [`src/`](../../projects/rust/day012a_koryu_rust/src/)
- Artefak Terukur: [`results.json`](../../outputs/day012a/results.json), [`koryu_gallery.html`](../../outputs/day012a/koryu_gallery.html), `outputs/day012a/scenarios_all.csv.gz`, `outputs/day012a/svgs_all.tar.gz`, `outputs/day012a/traces/trace_all_012a.csv.gz`
- Pustaka standar Rust (`std::thread::scope`, `core::hint::black_box`), desain faktorial penuh Box–Hunter–Hunter, teknik reduksi varians *Common Random Numbers* (Law & Kelton), dan indeks ketimpangan Gini.
