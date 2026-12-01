# day012a — Kōryū: Federasi Pertukaran Talenta & Kapabilitas Keterampilan Sintetis (Rust)

> **Cakupan Sintetis**: Seluruh organisasi (`ENT_0000`–`ENT_1087`), peran (`R000`–`R351`), jam-kompetensi, parameter peluruhan/kredensial, kapasitas pelatihan-penempatan, biaya transisi, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data maupun analisis pasar kerja dunia nyata, dan tidak menyebut perusahaan atau orang sungguhan.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day012a`
- **Tanggal**: `2026-12-01` (WITA / `Asia/Makassar`)
- **Topik**: Kōryū: Federasi Pertukaran Talenta & Kapabilitas Keterampilan Sintetis
- **Asal Nama**: `Kōryū` (交流 — pertukaran atau interaksi) dari `reference.md` lokal; dipilih karena paling sesuai untuk domain pertukaran talenta, pelatihan ulang, dan peminjaman kapabilitas lintas sektor (belum dipakai pada sesi `day001a`–`day011f`).
- **Jenis / Bahasa**: `sim` / `Rust` (`rustc 1.93.1`, edition `2021`, hanya `std`, `#![forbid(unsafe_code)]`, `target_arch=aarch64`, `opt-level=3`, `lto="fat"`, `codegen-units=1`, tanpa `mul_add`/FMA).
- **Direktori Proyek**: [`projects/rust/day012a_koryu_rust/`](../../projects/rust/day012a_koryu_rust/)
- **Ringkasan**: Simulasi federasi pertukaran jam-kompetensi sintetis berskala `1.088` entitas, `352` peran (`32 × 11`), `32` ekosistem sektor (`34` entitas/ekosistem), `660` langkah waktu, `1.182.656` interaksi berarah per skenario, `101.250` skenario faktorial, dan `175` tahap (`S001`–`S175`) dengan format output RAMPING (`.csv.gz` & `.tar.gz`).

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana mekanisme pencocokan langsung, pelatihan ulang (*reskilling*), penjaminan kredensial, dan peminjaman kapabilitas antar `1.088` organisasi lintas `32` ekosistem sektor memengaruhi rasio jam-kompetensi produktif, penolakan, peluruhan, dan pemerataan Gini?
2. Bagaimana kinerja `9` kebijakan pertukaran (`POL_0_NoIntervention` s.d. `POL_8_BalancedKoryu`) pada grid faktorial `101.250` skenario dan studi replikasi CRN berpasangan (`48 × 16 × 9 = 6.912` evaluasi, ambang `>= 3 SE`), serta sensitivitas pergeseran rezim peluruhan (`768` pasangan)?
3. Apakah cakupan *all-pairs* `1.182.656` pasangan/skenario (dihitung nyata dari bitmap di dalam loop), konservasi integer eksak jam-kompetensi pada level skenario dan ekosistem, *zero constant columns*, serta paritas bit-per-bit arsip tercapai?

**Pemisahan Epistemik**:
- **FAKTA**: Kode Rust murni (`3.474` baris logika Rust, `3.780` baris total, `cargo fmt --check` dan `cargo clippy --all-targets -- -D warnings` bersih), `make selftest` (`cargo test --release --test selftest` + CLI `selftest`, termasuk kontrol negatif lubang pasangan), `3×` bench, `workers 1/2/4/8`, dua *full run* `101.250` skenario (`141,218 s` & `132,115 s`), `6.960` SVG valid XML, serta `make verify` (`bundle_svgs.py verify` & `merge_scenarios.py verify`) telah dijalankan di mesin lokal.
- **ASUMSI**: Parameter peluruhan keterampilan (ppm), kapasitas kursi pelatihan/penempatan, gerbang kredensial, biaya transisi, dan bobot beban lembur dimodelkan secara sintetis.
- **HASIL**: Keluaran terukur pada [`outputs/day012a/results.json`](../../outputs/day012a/results.json), [`scenarios_all.csv.gz`](../../outputs/day012a/scenarios_all.csv.gz) (`101.250` baris), [`svgs_all.tar.gz`](../../outputs/day012a/svgs_all.tar.gz) (`6.960` SVG), dan [`trace_all_012a.csv.gz`](../../outputs/day012a/traces/trace_all_012a.csv.gz).
- **BATAS MODEL**: Model bersifat konseptual; tidak merepresentasikan data pasar kerja, sertifikasi profesi, atau produktivitas tenaga kerja dunia nyata.

**Cek Duplikasi**: Penelusuran `grep -rn -i -E "talenta|keterampilan|penempatan|tenaga kerja|workforce|reskill|skill"` pada `docs/project-explanations/` dan `docs/ROADMAP.md` mengonfirmasi tidak ada proyek pertukaran talenta/keterampilan lintas sektor sebelumnya (`day011f` membahas pelestarian arsip/koleksi, `day011e` koordinasi konsensus, `day011d` simbiosis industri sirkular).

---

## 3. Perbandingan `11f → 12a` dan Pelajaran Audit yang Diterapkan

| Besaran | `day011f` (Kintsugi, Go) | `day012a` (Kōryū, Rust) | Kenaikan |
| :--- | :---: | :---: | :---: |
| Entitas | 850 | **1.088** (`ENT_0000`–`ENT_1087`) | +28,0% |
| Peran Kanonis | 275 (`25×11`) | **352** (`32×11`) | +28,0% |
| Ekosistem | 25 | **32** (`34`/ekosistem) | +28,0% |
| Skenario | 81.000 | **101.250** (`10×9×5×5×5×9`) | +25,0% |
| Pasangan berarah/skenario | 721.650 | **1.182.656** (`1088×1087`) | +63,9% |
| Langkah waktu | 525 | **660** | +25,7% |
| Tahap | 138 | **175** (`S001`–`S175`) | +26,8% |
| Kriteria a priori | 19 | **24** (`C01`–`C24`) | +26,3% |
| SVG | 5.564 | **6.960** (≥ `6.955`) | +25,1% |
| Entri manifest logis | 87.965 | **109.969** (≥ `109.957`) | +25,0% |
| Baris logika bahasa | 2.354 (Go) | **3.474** (Rust, tanpa tabel besar) | +47,6% |

**Pelajaran Audit yang Diterapkan**:
1. **Cakupan pasangan dihitung nyata**: `evaluate_scenario_pairs` mengisi bitmap `[u64; 18496]` per skenario di dalam loop evaluasi dan menghitung `observed_pairs`, `missing_pairs`, dan `self_pairs` lewat `audit_bitmap_counts` (`count_ones()`), bukan konstanta; ditambah kontrol negatif `test_holed_pair_table_negative_control` yang mendeteksi `missing_pairs = 1`.
2. **Sinkronisasi `results.json` pasca-verifikasi**: `make verify` menjalankan `bundle_svgs.py verify` dan `merge_scenarios.py verify_session("012a")`, lalu memanggil `./target/release/koryu finalize` untuk menyinkronkan `C15_ArchiveParity` ke `tercapai`.
3. **Baris logika jujur**: Seluruh `352` peran, `1.088` entitas, `175` tahap, dan `96` fixture dibangun dari aturan kompak saat runtime (`3.474` baris logika Rust vs `3.780` baris total).
4. **Tautan relatif**: [`koryu_gallery.html`](../../outputs/day012a/koryu_gallery.html) dan seluruh dokumen hanya memakai tautan relatif (tanpa path absolut lokal).

---

## 4. Uraian Kode

- `src/lib.rs`: Deklarasi modul dan `#![forbid(unsafe_code)]`.
- `src/rng.rs`: `splitmix64_next`, `Xoshiro256`, `derive_scenario_seed`, `derive_entity_seed`, `fnv1a_bytes`, `mul_no_fma`, `mul_add_no_fma`, `hex64`.
- `src/registry.rs`: Konstanta skala, 32 `ECOSYSTEMS`, `DISRUPTIONS` (10), `REGIMES` (9), `COSTS` (5), `CAPACITIES` (5), `CONTRACTS` (5), `POLICIES` (9), `CRITERIA_SPECS` (24), `build_roles_352`, `build_role_compat_matrix`, `build_entities_1088`, `audit_registry`.
- `src/model.rs`: `SkillHourLedger`, `evaluate_skill_offer`, `verify_model_fixtures_and_negatives`, `compute_ecosystem_metrics` (32 cabang sektor), `run_ecosystem_control_benchmarks`, `verify_96_ecosystem_fixtures`.
- `src/pairs.rs`: `build_pairs_table` (`1.182.656` pasangan), `audit_bitmap_counts`, `test_holed_pair_table_negative_control`, `equity_gini`, `evaluate_scenario_pairs`.
- `src/scenarios.rs`: `build_factorial_jobs` (`101.250` skenario), `run_factorial_workers` (`std::thread::scope` `1/2/4/8`), `hash_worker_run`, `run_crn_sentinel_study`, `run_decay_sensitivity_study`.
- `src/analytics.rs`: `compute_factor_sweep`, `compute_policy_pareto`, `compute_ecosystem_dispersion`.
- `src/audit.rs`: `audit_all_scenarios` (cakupan, konservasi, batas, kolom konstan, `vacuous_flags`).
- `src/output.rs`: `write_scenarios_and_samples`, `generate_svgs_6960`, `write_ecosystem_files`, `write_reference_trace`.
- `src/stages.rs`: `run_full_175_stages` (`S001`–`S175`, `results.json`) dan `finalize_results_json`.
- `src/main.rs` & `tests/selftest.rs`: CLI runner dan satu tes terintegrasi `selftest`.

---

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
    A[Registry 352 peran & 1088 entitas] --> B[PairsTable 1.182.656 pasangan]
    B --> C[Factorial Workers std::thread::scope 101.250 skenario]
    C --> D[Audit Bitmap, Konservasi & Kolom Konstan]
    D --> E[CRN 9 Kebijakan & Sensitivitas Peluruhan]
    E --> F[Output RAMPING + Verify + Finalize]
```

1. `build_roles_352` dan `build_entities_1088` membangun `352` peran unik dan `1.088` entitas (`34`/ekosistem).
2. `build_pairs_table` memprahitung `1.182.656` pasangan berarah `(i, j)` (`i != j`) sepanjang `660` langkah.
3. `run_factorial_workers` mengeksekusi `101.250` skenario pada `8` worker thread dengan bitmap lokal per-worker, menjaga konservasi eksak $\text{hours\_offered} = \text{hours\_placed} + \text{hours\_reskilled} + \text{hours\_rejected} + \text{hours\_decayed} + \text{hours\_queued}$.
4. `run_crn_sentinel_study` dan `run_decay_sensitivity_study` menguji signifikansi `>= 3 SE` pada replikasi sentinel.
5. `make verify` memverifikasi arsip `.csv.gz` dan `.tar.gz` bit-per-bit lalu menyinkronkan `results.json`.

---

## 6. Output yang Ditargetkan

- `scenarios_all.csv.gz` (`101.250` baris, `23` kolom, `0` kolom konstan), `samples/sc_00000..00059.csv` (`60` sampel).
- `svgs_all.tar.gz` (`6.960` SVG valid XML `<= 15 KB`), `traces/trace_all_012a.csv.gz` (ringkasan `660` langkah + `32` ekosistem + `48` sentinel).
- `results.json` (`< 200 KB`, `24` kriteria), `109.969` entri manifest logis, dan `3.474` baris logika Rust.

---

## 7. Status Pencapaian (`24/24` `tercapai`)

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `ent=1088 role=352 eco=32 steps=660 sc=101250` (`results.json`). |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34` (`make selftest`). |
| `C03_AllPairsComputed` | `tercapai` | `checked=101250 pair_mismatch=0` (bitmap dalam loop). |
| `C04_HoleNegControl` | `tercapai` | `hole_detected=true` (`missing_pairs=1`). |
| `C05_ReferenceTrace` | `tercapai` | `obs=1182656 miss=0 self=0` (`trace_all_012a.csv.gz`). |
| `C06_HoursLedger` | `tercapai` | `unbalanced=0` di seluruh `101.250` skenario. |
| `C07_FiniteBounds` | `tercapai` | `non_finite=0 oob=0`. |
| `C08_HandFixtures` | `tercapai` | `model_ok=true fix96_ok=true` (`96` fixture ekosistem + model). |
| `C09_EcosystemDistinct` | `tercapai` | `distinct_eco=31/32` (`0.097501` s.d. `0.179726`). |
| `C10_DeterminismParity` | `tercapai` | `w1_2_4_8=815749ff3829f032`; 2× full run `dd866e4ee79f11ff`. |
| `C11_OutputVolumes` | `tercapai` | `rows=101250 svgs=6960 max_b=2950 manifest=109969`. |
| `C12_NoConstantColumns` | `tercapai` | `const_cols=0` pada `scenarios_all.csv`. |
| `C13_AntiVacuous` | `tercapai` | `vacuous_flags=[]`. |
| `C14_NegativeControls` | `tercapai` | `neg_ctrls_ok=true`. |
| `C15_ArchiveParity` | `tercapai` | `merge_scenarios=OK` & `bundle_svgs=OK` (`make verify`). |
| `C16_LogicalRustLines` | `tercapai` | `logical_rust_lines=3474 total=3780`. |
| `C17_CRNSignificance` | `tercapai` | `sig_policies_ge_3se=8/8` (`t_stat` `41.95`–`52.41`). |
| `C18_CleanTracked` | `tercapai` | Tautan relatif; tanpa path absolut lokal atau biner terlacak. |
| `C19_SyntheticScope` | `tercapai` | Disclaimer sintetis eksplisit di semua artefak. |
| `C20_EcosystemConservation` | `tercapai` | `eco_unbalanced=0` pada `32` ekosistem × `101.250` skenario. |
| `C21_DecaySensitivity` | `tercapai` | `shift=0.005409 t=44.86` (`>= 3 SE`). |
| `C22_CSVSchemaParity` | `tercapai` | `schema_cols=23 non_finite=0`. |
| `C23_WorkerArchParity` | `tercapai` | `arch=aarch64 w_hash=815749ff3829f032`. |
| `C24_UpscaleVerified` | `tercapai` | `upscale_all_ge_1.25x=true`. |

---

## 8. Deviasi dan Catatan

1. **Ukuran `scenarios_all.csv.gz` (`6,8 MB`)**: Karena `101.250` baris × `23` kolom bervariasi dengan presisi `3–6` desimal, arsip `scenarios_all.csv.gz` berukuran `6,8 MB` (di bawah batas commit `12 MB`, namun melampaui batas ideal `5 MB` per berkas terlacak).
2. **Ekosistem distinkt (`31/32`)**: Satu pasang ekosistem (`E23_PublicHealthSupport` `0.133342` dan `E24_Education` `0.133275`) berjarak `< 1e-4` pada benchmark kontrol sehingga `31/32` terhitung distinkt pada ambang `1e-4` (tetap melampaui ambang kriteria `>= 24/32`).
3. **Trace ringkas (`trace_all_012a.csv.gz`)**: Sesuai aturan RAMPING (`> 5 MB` dipotong ke ringkasan + sentinel), `trace_all_012a.csv.gz` (`6,1 KB`) menyimpan ringkasan `660` langkah + `32` ekosistem + `48` sentinel sambil tetap memverifikasi bitmap seluruh `1.182.656` pasangan unik referensi (`miss=0, self=0`).

---

## 9. Landasan Teori (38 Konsep dalam Kode)

1. **Pertukaran Talenta Kōryū & Penempatan Produktif**: Alokasi jam-kompetensi ke penempatan langsung dan pelatihan ulang (`model.rs`: `evaluate_skill_offer`).
2. **Konservasi Integer Jam-Kompetensi**: Kekekalan `offered = placed + reskilled + rejected + decayed + queued` tanpa galat titik mengambang (`model.rs`: `SkillHourLedger`).
3. **Peluruhan Keterampilan Berbasis Waktu/Transfer**: Pengurangan jam-kompetensi efektif sesuai rezim peluruhan dan profil gangguan (`pairs.rs`).
4. **Gerbang Kredensial & Obsolesensi (`eff_decay_ppm <= tol_ppm`)**: Penolakan teraudit ketika peluruhan melampaui ambang sertifikasi (`model.rs`).
5. **Kapasitas Kursi Pelatihan & Penempatan**: Pembatasan penyerapan oleh kapasitas kursi per langkah/skenario (`model.rs`, `pairs.rs`).
6. **Biaya Transisi & Beban Lembur Sintetis**: Kuantifikasi friksi pertukaran dan tekanan antrean (`model.rs`, `pairs.rs`).
7. **Subsidi Pelatihan (`POL_1_TrainingSubsidy`)**: Peningkatan hasil *reskilling* dan pengurangan biaya pelatihan (`registry.rs`).
8. **Magang Bersama (`POL_2_JointApprenticeship`)**: Perluasan kapasitas pelatihan lintas organisasi (`registry.rs`).
9. **Kredensial Portabel (`POL_3_PortableCredentials`)**: Relaksasi hambatan sertifikasi lintas sektor (`registry.rs`).
10. **Bursa Terbuka (`POL_4_OpenExchange`)**: Penurunan friksi pencocokan antar-entitas (`registry.rs`).
11. **Kontrak Jaminan Penempatan (`POL_5_PlacementGuarantee`)**: Pengurangan penolakan melalui jaminan serapan (`registry.rs`).
12. **Koordinasi Kapasitas Kursi (`POL_6_SeatCapacityCoord`)**: Penyeimbangan beban kursi antar-ekosistem (`registry.rs`).
13. **Rotasi Lintas Sektor (`POL_7_CrossSectorRotation`)**: Pemanfaatan afinitas transfer 32-bit antar-sektor (`registry.rs`).
14. **Paket Seimbang Kōryū (`POL_8_BalancedKoryu`)**: Kombinasi seimbang seluruh instrumen kebijakan (`registry.rs`).
15. **Graf Berarah Lengkap All-Pairs**: Evaluasi `1.088 × 1.087 = 1.182.656` interaksi berarah per skenario (`pairs.rs`: `build_pairs_table`).
16. **Audit Cakupan Bitmap Per-Skenario**: Buffer `[u64; 18496]` dan `count_ones()` untuk menghitung `observed_pairs` nyata (`pairs.rs`: `audit_bitmap_counts`).
17. **Kontrol Negatif Tabel Berlubang**: Pengujian eksplisit bahwa 1 lubang pasangan terdeteksi `missing_pairs = 1` (`pairs.rs`: `test_holed_pair_table_negative_control`).
18. **Kontrol Negatif Nol-Kapasitas**: Pembuktian `avail_cap = 0` memaksa penempatan ke `0` (`model.rs`: `verify_model_fixtures_and_negatives`).
19. **Kontrol Negatif Peluruhan Berlebih**: Pembuktian `eff_decay > tol_ppm` memaksa seluruh penawaran ke `rejected` (`model.rs`).
20. **Kontrol Negatif Nol-Penawaran**: Pembuktian `offered = 0` menghasilkan ledger nol (`model.rs`).
21. **Penjadwalan Deterministik 660 Langkah**: Distribusi pasangan ke `660` langkah waktu tanpa alokasi heap (`pairs.rs`).
22. **Matriks Kompatibilitas 352 Peran**: Matriks kecocokan antar `32` keluarga × `11` peran kanonis (`registry.rs`: `build_role_compat_matrix`).
23. **Sinergi Lintas-Sektor Bitmask 32-bit**: Pengkodean afinitas transfer antar `32` ekosistem (`registry.rs`, `pairs.rs`).
24. **PRNG SplitMix64**: Pencampur bit 64-bit dengan aritmetika `wrapping_*` (`rng.rs`: `splitmix64_next`).
25. **PRNG xoshiro256++**: Generator berperiode $2^{256}-1$ (`rng.rs`: `Xoshiro256`).
26. **Pencegahan Kontraksi FMA (`mul_no_fma`)**: Menjaga paritas bit float lintas arsitektur `aarch64` vs `x86_64` (`rng.rs`).
27. **Hashing Deterministik FNV-1a 64-bit**: Verifikasi paritas CSV, SVG, dan worker `1/2/4/8` (`rng.rs`: `fnv1a_bytes`).
28. **Desain Faktorial Penuh 6-Dimensi**: Grid `10 × 9 × 5 × 5 × 5 × 9 = 101.250` skenario (`scenarios.rs`: `build_factorial_jobs`).
29. **Paralelisme `std::thread::scope` Deterministik**: Partisi statis dengan agregasi berurutan (`scenarios.rs`: `run_factorial_workers`).
30. **Common Random Numbers (CRN)**: Pasangan evaluasi ber-seed identik pada `48 × 16 × 9 = 6.912` skenario sentinel (`scenarios.rs`: `run_crn_sentinel_study`).
31. **Uji Signifikansi 3-SE & CI95 Wald**: Evaluasi `|t_stat| >= 3.0` pada selisih berpasangan CRN (`scenarios.rs`).
32. **Uji Sensitivitas Rezim Peluruhan**: Evaluasi pergeseran metrik antara `REG_2` vs `REG_1` pada `768` pasangan sentinel (`scenarios.rs`: `run_decay_sensitivity_study`).
33. **Koefisien Gini Pemerataan Penempatan**: Ukuran ketimpangan rasio produktif lintas `32` ekosistem (`pairs.rs`: `equity_gini`).
34. **Frontier Pareto Kebijakan**: Identifikasi kebijakan tak-terdominasi pada ruang `(mean_cost_k, mean_productive)` (`analytics.rs`: `compute_policy_pareto`).
35. **Sapuan Sensitivitas 6 Faktor**: Agregasi metrik per level untuk seluruh dimensi faktorial (`analytics.rs`: `compute_factor_sweep`).
36. **Dispersi Lintas-Ekosistem**: Perhitungan rasio produktif, penolakan, dan peluruhan per sektor (`analytics.rs`: `compute_ecosystem_dispersion`).
37. **Audit Kolom Konstan & Anti-Hampa**: Deteksi otomatis kolom degenerat pada `101.250` baris (`audit.rs`: `audit_all_scenarios`).
38. **Arsip Deterministik Gzip/Tar (Zero Metadata)**: Pengemasan ulang `scenarios_all.csv.gz` dan `svgs_all.tar.gz` tanpa mtime/uid/gid (`Makefile`, `bundle_svgs.py`).

---

## 10. Kesimpulan dan Batasan

- Seluruh `24/24` kriteria a priori berstatus `tercapai` pada `101.250` skenario × `1.182.656` pasangan berarah (`1,197 × 10^11` evaluasi pasangan per *full run*, selesai dalam `141,218 s` dan `132,115 s` dengan hash identik `dd866e4ee79f11ff`).
- Paket kebijakan `POL_8_BalancedKoryu` mencatat peningkatan rasio produktif tertinggi (`+0,132090`, `t = 52,41`) dibanding kontrol tanpa intervensi pada uji CRN berpasangan.
- Keterbatasan utama: seluruh parameter dan hasil bersifat sintetis, tidak menggunakan data pasar kerja dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Kode sumber: [`projects/rust/day012a_koryu_rust/`](../../projects/rust/day012a_koryu_rust/)
- Spesifikasi: [`SPEC.md`](../../projects/rust/day012a_koryu_rust/SPEC.md)
- Ringkasan hasil: [`outputs/day012a/results.json`](../../outputs/day012a/results.json)
- Galeri SVG: [`outputs/day012a/koryu_gallery.html`](../../outputs/day012a/koryu_gallery.html)
- Arsip terverifikasi: [`outputs/day012a/scenarios_all.csv.gz`](../../outputs/day012a/scenarios_all.csv.gz), [`outputs/day012a/svgs_all.tar.gz`](../../outputs/day012a/svgs_all.tar.gz)
