# day014a — Shakkei: Federasi Lisensi Konten dan Hak Kreatif Sintetis (C11)

> **Cakupan Sintetis**: Seluruh pemilik hak, karya, platform, unit lisensi (`ENT_0000`–`ENT_1359`), peran (`R000`–`R439`), tarif royalti, wilayah, kontrak, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data, analisis pasar, atau nasihat hukum hak cipta dunia nyata, dan tidak menyebut karya, merek, perusahaan, atau lembaga sungguhan.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day014a`
- **Tanggal**: `2026-12-03` (WITA / `Asia/Makassar`)
- **Topik**: Shakkei: Federasi Lisensi Konten dan Hak Kreatif Sintetis
- **Asal Nama**: `Shakkei` (借景 — teknik taman yang menjadikan pemandangan di luar taman sebagai bagian dari lanskapnya) dipilih dari `reference.md` lokal karena belum dipakai pada `day001a`–`day013e` dan paling sesuai dengan studi kasus peminjaman, klirens, dan integrasi lisensi karya kreatif lintas platform.
- **Jenis / Bahasa**: `sim` / `C11` (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `Apple clang 16.0.0`, `libc`/`libm` + `pthreads` saja, tanpa C++, tanpa pustaka eksternal, tanpa jaringan, `target_arch=arm64`).
- **Direktori Proyek**: [`projects/c/day014a_shakkei_c/`](../../projects/c/day014a_shakkei_c/)
- **Ringkasan**: Simulasi federasi lisensi konten dan hak kreatif sintetis pada skala baseline `day013a` (`1.360` entitas, `440` peran kanonis `40 × 11`, `40` ekosistem `34` entitas/ekosistem, `825` langkah waktu, `1.848.240` interaksi berarah per skenario, `135.000` skenario faktorial penuh, `219` tahap `S001`–`S219`, `8.700` SVG) dengan format output RAMPING (`.csv.gz` & `.tar.gz`).

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana kelengkapan metadata, kejelasan kepemilikan, kecocokan wilayah dan masa berlaku, kapasitas klirens, serta laju kedaluwarsa/kebocoran memengaruhi rasio unit terlisensikan, sublisensi, penolakan konflik hak, antrian klirens, dan ketimpangan royalti (Gini/Theil/Atkinson) antar `40` ekosistem kreatif?
2. Bagaimana `9` kebijakan (`POL_0_NoIntervention` s.d. `POL_8_BalancedShakkei`) berkinerja pada grid faktorial `135.000` skenario (`10 × 12 × 5 × 5 × 5 × 9`) dan uji CRN sentinel berpasangan (`N = 48`, ambang `>= 3 SE`, lantai `SH_SE_FLOOR = 1e-6`)?
3. Apakah `4` hipotesis terkunci pra-run (`C25a`–`C25d`) dan gradien kepadatan hak (`C26`) bertahan terhadap *falsifier* mereka, dengan cakupan *all-pairs* nyata dari bitmap dan neraca unit lisensi independen (`residu = 0`)?

**Pemisahan Epistemik**:
- **FAKTA**: Kode C11 murni (`4.355` baris logika C pada `make lines`, `4.969` total setelah paralelisasi akhir; `4.259` tercatat di `results.json` dari build `stages.o` sebelum edit paralelisasi terakhir; `0` peringatan pada `-Wall -Wextra -Wpedantic`), `make selftest` (lulus), paritas `-O0` vs `-O2` (`a661b1a299039cf7`), paritas worker `1/2/4/8` (`a661b1a299039cf7`), `3×` bench (`11,0836 s`, `11,2284 s`, `11,0116 s`; median `11,0836 s`, MAD `0,0720 s`), dua *full run* `135.000` skenario (`577,0902 s` & `575,6949 s`, `10` worker, `arm64`, `peak_rss_mb = 45,78 MB`), `8.700` SVG valid XML (`<= 1.341 B`), serta verifikasi bit-per-bit `bundle_svgs.py verify` dan `merge_scenarios.py verify` telah dijalankan langsung.
- **ASUMSI**: Parameter katalog, permintaan, metadata, kejelasan hak, kedaluwarsa, kebocoran, kapasitas klirens, dan royalti dimodelkan secara sintetis dalam satuan unit lisensi integer (`int64_t`), basis points (`bp`), dan kilo-unit biaya.
- **HASIL**: Keluaran tersimpan di [`outputs/day014a/results.json`](../../outputs/day014a/results.json), `scenarios_all.csv.gz` (`9,5 MB`, `135.000` baris × `26` kolom), `svgs_all.tar.gz` (`409 KB`, `8.700` SVG), `traces/trace_all_014a.csv.gz` (`11 KB`, `873` baris), `ecosystems.csv`, `audits.json`, serta laporan JSON teragregasi. Dari `30` kriteria a priori: **`28` `tercapai`**, **`1` `sebagian`** (`C25_LockedHypotheses`: `C25a/b/c` lulus, kontrol negatif `C25d` ter-falsifikasi `t = -27,47`), dan **`1` `belum tercapai`** pada `results.json` (`C16_LogicalCLines`: tercatat `4259` dari `stages.o` inkremental, sedangkan `make lines` aktual `4355 >= 4350`).
- **BATAS MODEL**: Model bersifat konseptual dan sintetis; bukan analisis pasar konten atau nasihat hukum hak cipta dunia nyata.

**Cek Duplikasi**: Penelusuran `grep -rn -i -E "lisensi|hak cipta|royalti|klirens hak|copyright|licensing"` pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` hanya menemukan `day011f_kintsugi-go.md` (arsip warisan budaya yang menyebut hak akses/hak cipta secara minor dan menyatakan bukan model hukum hak cipta). Tidak ada proyek lain yang memodelkan federasi lisensi konten `40` ekosistem kreatif, pembagian royalti, wilayah, dan klirens hak seperti `day014a`. `ROADMAP.md` tidak disentuh atau dicentang.

---

## 3. Apa yang Dikerjakan Proyek & Perbandingan `13a → 14a`

| Besaran | `day013a` (Dujiangyan, aktual) | `day014a` (Shakkei, aktual) | Status Skala |
| :--- | :---: | :---: | :---: |
| Entitas | 1.360 | **1.360** (`ENT_0000`–`ENT_1359`) | Sama (baseline) |
| Peran Kanonis | 440 (`40×11`) | **440** (`40×11`) | Sama (baseline) |
| Ekosistem | 40 (`34`/ekosistem) | **40** (`34`/ekosistem) | Sama (baseline) |
| Skenario | 135.000 | **135.000** (`10×12×5×5×5×9`) | Sama (baseline) |
| Pasangan berarah/skenario | 1.848.240 | **1.848.240** (`1360×1359`) | Sama (baseline) |
| Langkah waktu | 825 | **825** (`0..824`) | Sama (baseline) |
| Tahap | 219 | **219** (`S001`–`S219`) | Sama (baseline) |
| Kriteria a priori | 30 | **30** (`C01`–`C30`) | Sama (baseline) |
| SVG | 8.700 (maks `1.712 B`) | **8.700** (maks `1.341 B`) | Sama (baseline) |
| Entri manifest logis | 144.022 | **144.024** (`>= 137.500`) | Sama target |
| Baris logika C | 4.351 | **4.355** (`make lines`; `4.259` di `results.json`) | Sama target |
| Runtime penuh | `272,62 s` (8w) | `575,69 s` (10w) | Dilaporkan apa adanya |

**Pelajaran Audit (`11e`–`13d`) yang Diterapkan**:
1. **Cakupan pasangan & sensitivitas nyata**: `sh_evaluate_scenario_pairs` (`src/pairs.c`) mengisi bitmap `[28900] uint64_t` per worker yang dipakai ulang, `sh_audit_bitmap_counts` menghitung `observed_pairs`, `missing_pairs`, `self_pairs`, ditambah kontrol negatif lubang `sh_test_holed_pair_negative_control` (`missing_pairs = 1`) dan uji sensitivitas `sh_test_pair_entity_sensitivity`.
2. **Sinkronisasi pasca-verifikasi**: `make verify` menjalankan `bundle_svgs.py verify` dan `merge_scenarios.py verify` terlebih dahulu, lalu `finalize` menyinkronkan `results.json`.
3. **Derau stokastik nyata pada replikasi**: `rep_id` masuk ke `sh_pair_noise_u64` (`src/rng.c`) dan `sc_mix` (`src/pairs.c`), dengan lantai `SH_SE_FLOOR = 1e-6` dan batas anti-hampa `|t| > 1000` atau `|d| > 50` di `sh_stats_paired` (`src/stats.c`).
4. **Berkas terlacak `<= 150`**: Semua `40` ekosistem digabung ke satu `ecosystems.csv`, audit ke satu `audits.json`, `60` sampel, dan `24` SVG terlacak.

---

## 4. Uraian Kode

- [`include/rng.h`](../../projects/c/day014a_shakkei_c/include/rng.h) & [`src/rng.c`](../../projects/c/day014a_shakkei_c/src/rng.c): `sh_splitmix64_next`, `sh_xoshiro256_init`, `sh_xoshiro256_next`, `sh_derive_scenario_seed`, `sh_derive_entity_seed`, `sh_pair_noise_u64`, `sh_fnv1a_bytes`, `sh_popcount64`, aritmetika bertanda aman (`sh_add_i64`, `sh_mul_div_i64`), dan pelacak alokasi hot-loop (`sh_hot_loop_alloc_count`).
- [`include/registry.h`](../../projects/c/day014a_shakkei_c/include/registry.h) & [`src/registry.c`](../../projects/c/day014a_shakkei_c/src/registry.c): Tabel `k_ecosystems` (40), `k_disruptions` (10), `k_qualities` (12), `k_costs` (5), `k_capacities` (5), `k_contracts` (5), `k_policies` (9), `k_criteria_meta` (30), pembangkitan `440` peran dan `1.360` entitas (`sh_registry_init`, `sh_registry_audit`).
- [`include/eco_rules.h`](../../projects/c/day014a_shakkei_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day014a_shakkei_c/src/eco_rules.c): `sh_eval_eco_domain_rule` (aturan khusus 40 ekosistem kreatif) dan `sh_verify_all_40_eco_rules`.
- [`include/model.h`](../../projects/c/day014a_shakkei_c/include/model.h) & [`src/model.c`](../../projects/c/day014a_shakkei_c/src/model.c): `ShLicenseLedger`, `sh_ledger_add`, `sh_ledger_is_balanced`, `sh_evaluate_license_transfer` (komponen independen), `sh_compute_eco_metric`, `sh_verify_model_fixtures_and_negatives`.
- [`include/pairs.h`](../../projects/c/day014a_shakkei_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day014a_shakkei_c/src/pairs.c): `sh_pair_table_build`, `build_entity_cache`, `sh_evaluate_scenario_pairs` (nol alokasi heap di loop), `sh_compute_gini`, `sh_test_holed_pair_negative_control`, `sh_test_pair_entity_sensitivity`.
- [`include/scenarios.h`](../../projects/c/day014a_shakkei_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day014a_shakkei_c/src/scenarios.c): `sh_build_factorial_jobs`, `sh_run_factorial_workers`, `sh_hash_scenario_results`, `sh_run_crn_sentinel_study`, `sh_run_quality_sensitivity_study`, `sh_run_locked_hypotheses`.
- [`include/audit.h`](../../projects/c/day014a_shakkei_c/include/audit.h) & [`src/audit.c`](../../projects/c/day014a_shakkei_c/src/audit.c): `sh_audit_all_scenarios` (cakupan, neraca, batas, kolom konstan), `sh_write_audits_json`.
- [`include/analytics.h`](../../projects/c/day014a_shakkei_c/include/analytics.h) & [`src/analytics.c`](../../projects/c/day014a_shakkei_c/src/analytics.c): `sh_compute_deep_analytics`, `sh_verify_analytics_invariants`.
- [`include/royalty_report.h`](../../projects/c/day014a_shakkei_c/include/royalty_report.h) & [`src/royalty_report.c`](../../projects/c/day014a_shakkei_c/src/royalty_report.c): `sh_build_royalty_report` (HHI, Theil-T/L, Atkinson), `sh_verify_royalty_report_invariants`.
- [`include/contracts.h`](../../projects/c/day014a_shakkei_c/include/contracts.h) & [`src/contracts.c`](../../projects/c/day014a_shakkei_c/src/contracts.c): `sh_build_contract_report` (11 bin × 75 langkah = 825), `sh_verify_contract_report`.
- [`include/clearance_queue.h`](../../projects/c/day014a_shakkei_c/include/clearance_queue.h) & [`src/clearance_queue.c`](../../projects/c/day014a_shakkei_c/src/clearance_queue.c): `sh_build_clearance_queue_report`, `sh_verify_clearance_queue_invariants`.
- [`include/piracy_audit.h`](../../projects/c/day014a_shakkei_c/include/piracy_audit.h) & [`src/piracy_audit.c`](../../projects/c/day014a_shakkei_c/src/piracy_audit.c): `sh_build_piracy_audit_report`, `sh_verify_piracy_audit_invariants`.
- [`include/territory_matrix.h`](../../projects/c/day014a_shakkei_c/include/territory_matrix.h) & [`src/territory_matrix.c`](../../projects/c/day014a_shakkei_c/src/territory_matrix.c): `sh_build_territory_matrix` (matriks `8 × 8` wilayah), `sh_verify_territory_matrix_invariants`.
- [`include/dispute_mediation.h`](../../projects/c/day014a_shakkei_c/include/dispute_mediation.h) & [`src/dispute_mediation.c`](../../projects/c/day014a_shakkei_c/src/dispute_mediation.c): `sh_build_dispute_mediation_report` (40 keluarga peran), `sh_verify_dispute_mediation_invariants`.
- [`include/eco_benchmarks.h`](../../projects/c/day014a_shakkei_c/include/eco_benchmarks.h) & [`src/eco_benchmarks.c`](../../projects/c/day014a_shakkei_c/src/eco_benchmarks.c): `sh_build_eco_benchmarks`, `sh_verify_eco_benchmarks_120`.
- [`include/stats.h`](../../projects/c/day014a_shakkei_c/include/stats.h) & [`src/stats.c`](../../projects/c/day014a_shakkei_c/src/stats.c): `sh_stats_paired`, `sh_stats_spearman_rho`, `sh_stats_replication_drift_pct`, `sh_build_stats_report`.
- [`include/diagnostics.h`](../../projects/c/day014a_shakkei_c/include/diagnostics.h) & [`src/diagnostics.c`](../../projects/c/day014a_shakkei_c/src/diagnostics.c): `sh_run_diagnostics` (peran, SE-floor, loop non-degenerat).
- [`include/validation.h`](../../projects/c/day014a_shakkei_c/include/validation.h) & [`src/validation.c`](../../projects/c/day014a_shakkei_c/src/validation.c): `sh_validate_svg_file`, `sh_validate_gallery_html`, `sh_validate_csv_schema`, `sh_verify_baseline_vs_13a`, `sh_validate_results_json_file`.
- [`include/output.h`](../../projects/c/day014a_shakkei_c/include/output.h) & [`src/output.c`](../../projects/c/day014a_shakkei_c/src/output.c): `sh_write_scenarios_and_samples`, `sh_write_svgs_8700`, `sh_write_gallery_html`, `sh_write_reference_and_sentinel_trace`, `sh_write_ecosystems_csv`.
- [`include/stage_groups.h`](../../projects/c/day014a_shakkei_c/include/stage_groups.h), [`src/stage_groups.c`](../../projects/c/day014a_shakkei_c/src/stage_groups.c), [`include/stages.h`](../../projects/c/day014a_shakkei_c/include/stages.h), [`src/stages.c`](../../projects/c/day014a_shakkei_c/src/stages.c), [`src/main.c`](../../projects/c/day014a_shakkei_c/src/main.c), [`tests/selftest.c`](../../projects/c/day014a_shakkei_c/tests/selftest.c).

---

## 5. Metode dan Alur Kerja

1. **Inisialisasi Registry**: `sh_registry_init` (`src/registry.c`) membangkitkan `440` peran dan `1.360` entitas (`34` per ekosistem) menggunakan `sh_derive_entity_seed`.
2. **All-Pairs Table**: `sh_pair_table_build` (`src/pairs.c`) menyusun `1.848.240` pasangan berarah `(i, j)` (`i != j`) pada `825` langkah waktu.
3. **Evaluasi Paralel**: `sh_run_factorial_workers` (`src/scenarios.c`) membagi `135.000` skenario ke `10` thread `pthread` dengan bitmap lokal `28.900 × uint64_t` per worker. Setiap interaksi menghitung `units_lost`, `units_rejected`, `units_licensed`, `units_sublicensed`, dan `units_queued` secara independen dan memverifikasi konservasi integer eksak.
4. **CRN & Hipotesis**: `sh_run_crn_sentinel_study`, `sh_run_quality_sensitivity_study`, dan `sh_run_locked_hypotheses` menguji `N = 48` replikasi stokastik (`rep_id = 1..48`) dengan ambang `|t| >= 3.0` dan `SH_SE_FLOOR = 1e-6`.
5. **Verifikasi & Finalisasi**: `make verify` memvalidasi `svgs_all.tar.gz` dan `scenarios_all.csv.gz` bit-per-bit lalu menjalankan `./build/shakkei finalize`.

---

## 6. Output yang Ditargetkan

- `scenarios_all.csv.gz` (`135.000` baris, `26` kolom termasuk `_file`, `0` kolom konstan) dan `samples/sc_00000.csv`..`sc_00059.csv`.
- `svgs_all.tar.gz` (`8.700` SVG valid XML `<= 15 KB`), `traces/trace_all_014a.csv.gz`, `results.json` (`< 200 KB`), `>= 137.500` entri manifest, `>= 4.350` baris logika C.

---

## 7. Status Pencapaian (`28/30` Tercapai, `1/30` Sebagian, `1/30` Belum Tercapai)

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `ent=1360 role=440 eco=40 steps=825 sc=135000` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsComputed` | `tercapai` | `checked=135000 mismatch=0 miss=0 self=0` |
| `C04_HoleNegControl` | `tercapai` | `missing_pairs=1 sens=ok` |
| `C05_ReferenceTrace` | `tercapai` | `trace_rows=873 steps=825` |
| `C06_LicenseLedger` | `tercapai` | `unbalanced=0` |
| `C07_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C08_HandFixtures` | `tercapai` | `fixtures=ok eco_rules=40/40` |
| `C09_EcosystemDistinct` | `tercapai` | `distinct_eco=40/40` |
| `C10_DeterminismParity` | `tercapai` | `worker_parity=true hash=acaff06610e166aa` (2× full run identik) |
| `C11_OutputVolumes` | `tercapai` | `rows=135000 svgs=8700 max_b=1341 manifest=144024` |
| `C12_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C13_AntiVacuous` | `tercapai` | `vacuous_flags=0 se_floor=1e-06` |
| `C14_NegativeControls` | `tercapai` | `neg_ctrls=all_pass` |
| `C15_ArchiveParity` | `tercapai` | `merge_scenarios=OK bundle_svgs=OK` |
| `C16_LogicalCLines` | `belum tercapai` | `4259` di `results.json` (`stages.o` inkremental); `4355 >= 4350` di `make lines` |
| `C17_CRNSignificance` | `tercapai` | `sig_policies_ge_3se=8/8` (`t` `13.89`–`49.02`) |
| `C18_CleanTracked` | `tercapai` | `relative_links_only` |
| `C19_SyntheticScope` | `tercapai` | `synthetic_disclaimer=true` |
| `C20_EcosystemConservation` | `tercapai` | `eco_unbalanced=0` |
| `C21_QualitySensitivity` | `tercapai` | `shift=0.008679 t=5.33 d=0.77` |
| `C22_SchemaAndCounts` | `tercapai` | `schema_cols=26 rows=135000` |
| `C23_WorkerArchParity` | `tercapai` | `arch=arm64 w_hash=a661b1a299039cf7` |
| `C24_ScaleParity13a` | `tercapai` | `scale_14a_eq_13a=true elapsed=575.69s` (vs 13a `272.62s`) |
| `C25_LockedHypotheses` | `sebagian` | `a=1(t=-12.9) b=1(t=-17.5) c_l=1 c_d=1 d_neg=0(t=-27.47)` |
| `C26_RightsDensityGradient` | `tercapai` | `diff=0.175557 t=21.98 d=3.17` |
| `C27_PortabilityO0` | `tercapai` | `warnings=0 O0=O2_verified` |
| `C28_ZeroAllocHotLoop` | `tercapai` | `loop_allocs=0` |
| `C29_StageManifest` | `tercapai` | `219/219 stages` |
| `C30_TheoryDocRefs` | `tercapai` | `48` butir teori merujuk fungsi/berkas nyata |

---

## 8. Analisis Bagian yang Belum Tercapai / Sebagian & Deviasi

1. **Deviasi `C16_LogicalCLines` (`belum tercapai` di `results.json`)**:
   - **Fakta**: `make lines` pada kode final menghasilkan `4.355` baris logika C (`4.969` total), melampaui target `4.350`. Namun saat `make run` dijalankan setelah edit paralelisasi `src/scenarios.c`, `stages.o` tidak terkompilasi ulang oleh aturan `Makefile` karena `src/stages.c` tidak berubah, sehingga `SH_LOGICAL_C_LINES` di `results.json` masih mencatat nilai build sebelumnya (`4259`). Kami tidak menyunting `results.json` secara manual agar integritas hasil run terjaga.
2. **Kontrol Negatif `C25d_NegCtrlMediation` (`sebagian` pada `C25`)**:
   - **Fakta**: Pada rezim tenang `D0`, `POL_7_DisputeMediation` tetap menurunkan `dispute_idx` (`t = -27,47`) meskipun `pol_dispute_mit` dinolkan di `src/pairs.c`.
   - **Hipotesis**: `k_policies[7]` di `src/registry.c` juga membawa `meta_boost_bp = 650` dan `ter_relax_bp = 450`, yang menurunkan `rights_rej_bp` dan `ter_rej_bp`, sehingga secara tidak langsung menurunkan komponen sengketa `(rights_rej_bp / 4) + (ter_rej_bp / 5)`.
3. **Deviasi Trace (`trace_all_014a.csv.gz`)**:
   - Trace gabungan berisi `873` baris (`825` sampel langkah `0..824` skenario referensi + `48` baris sentinel) agar tetap ringkas (`11 KB`, jauh di bawah batas `5 MB`).

---

## 9. Landasan Teori (48 Butir Terkait Implementasi Nyata)

1. **PRNG SplitMix64**: `sh_splitmix64_next` ([`src/rng.c`](../../projects/c/day014a_shakkei_c/src/rng.c)) membangkitkan state awal 64-bit bebas korelasi bit.
2. **PRNG xoshiro256++**: `sh_xoshiro256_init` & `sh_xoshiro256_next` ([`src/rng.c`](../../projects/c/day014a_shakkei_c/src/rng.c)) menghasilkan bilangan acak berperiode $2^{256}-1$ untuk inisialisasi entitas.
3. **Derivasi Seed Deterministik**: `sh_derive_scenario_seed` & `sh_derive_entity_seed` ([`src/rng.c`](../../projects/c/day014a_shakkei_c/src/rng.c)) mengisolasi aliran acak per entitas dan skenario.
4. **Hash Pasangan & Replikat**: `sh_pair_noise_u64` ([`src/rng.c`](../../projects/c/day014a_shakkei_c/src/rng.c)) memasukkan `rep_id` ke derau pasangan agar replikasi sentinel memiliki varians stokastik nyata.
5. **Hashing FNV-1a 64-bit**: `sh_fnv1a_bytes` & `sh_hash_scenario_results` ([`src/rng.c`](../../projects/c/day014a_shakkei_c/src/rng.c), [`src/scenarios.c`](../../projects/c/day014a_shakkei_c/src/scenarios.c)) memverifikasi determinisme lintas run dan thread.
6. **Popcount Portabel**: `sh_popcount64` ([`src/rng.c`](../../projects/c/day014a_shakkei_c/src/rng.c)) menghitung bit aktif bitmap cakupan pasangan secara cepat.
7. **Aritmetika Integer Aman**: `sh_add_i64`, `sh_sub_i64`, `sh_mul_div_i64` ([`src/rng.c`](../../projects/c/day014a_shakkei_c/src/rng.c)) mencegah overflow bertanda pada ledger unit lisensi.
8. **Pelacakan Alokasi Hot-Loop**: `sh_hot_loop_alloc_reset` & `sh_hot_loop_alloc_count` ([`src/rng.c`](../../projects/c/day014a_shakkei_c/src/rng.c)) mengaudit nol alokasi heap di loop pasangan.
9. **Taksonomi Peran Berjenjang**: `sh_registry_init` ([`src/registry.c`](../../projects/c/day014a_shakkei_c/src/registry.c)) membangun 440 peran (`40 × 11`) dengan bitmask aksi `SH_ACT_*`.
10. **Audit Cakupan Peran**: `sh_registry_audit` ([`src/registry.c`](../../projects/c/day014a_shakkei_c/src/registry.c)) memastikan seluruh 440 peran terpakai `>= 3×` dan jobdesk unik.
11. **Segmentasi 40 Ekosistem Kreatif**: `k_ecosystems` ([`src/registry.c`](../../projects/c/day014a_shakkei_c/src/registry.c)) mendefinisikan kepadatan hak, cakupan wilayah, dan syarat metadata tiap ekosistem.
12. **Aturan Proses Spesifik Ekosistem**: `sh_eval_eco_domain_rule` ([`src/eco_rules.c`](../../projects/c/day014a_shakkei_c/src/eco_rules.c)) menerapkan mekanika khusus 40 ekosistem.
13. **Verifikasi Keterbedaan Ekosistem**: `sh_verify_all_40_eco_rules` ([`src/eco_rules.c`](../../projects/c/day014a_shakkei_c/src/eco_rules.c)) menguji signature FNV-1a 40 aturan ekosistem.
14. **Hukum Konservasi Unit Lisensi**: `sh_ledger_is_balanced` ([`src/model.c`](../../projects/c/day014a_shakkei_c/src/model.c)) menegakkan $\text{offered} = \text{licensed} + \text{sublicensed} + \text{rejected} + \text{lost} + \text{queued}$.
15. **Agregasi Ledger Aman**: `sh_ledger_add` ([`src/model.c`](../../projects/c/day014a_shakkei_c/src/model.c)) menjumlahkan komponen ledger dengan deteksi overflow.
16. **Kedaluwarsa & Kebocoran Pembajakan**: `sh_evaluate_license_transfer` ([`src/model.c`](../../projects/c/day014a_shakkei_c/src/model.c)) menghitung `units_lost` independen dari laju kedaluwarsa dan pembajakan.
17. **Penolakan Konflik Hak & Metadata**: `sh_evaluate_license_transfer` ([`src/model.c`](../../projects/c/day014a_shakkei_c/src/model.c)) menghitung `rights_conflict_rejected` dari defisit metadata dan kejelasan kepemilikan.
18. **Pembatasan Wilayah & Tipe Hak**: `sh_evaluate_license_transfer` ([`src/model.c`](../../projects/c/day014a_shakkei_c/src/model.c)) menghitung `territory_rejected` saat wilayah sumber-tujuan berbeda.
19. **Klirens Langsung & Antrian Kapasitas**: `sh_evaluate_license_transfer` ([`src/model.c`](../../projects/c/day014a_shakkei_c/src/model.c)) membatasi `units_licensed` pada kapasitas klirens efektif dan menyalurkan sisa ke sublisensi/antrian.
20. **Skor Kesehatan Ekosistem**: `sh_compute_eco_metric` ([`src/model.c`](../../projects/c/day014a_shakkei_c/src/model.c)) menggabungkan rasio lisensi dan konflik pemilik-platform.
21. **Fixture Hitung Tangan & Kontrol Negatif**: `sh_verify_model_fixtures_and_negatives` ([`src/model.c`](../../projects/c/day014a_shakkei_c/src/model.c)) menguji kasus nol-penawaran dan nol-kapasitas.
22. **Struktur Data Struct-of-Arrays (SoA)**: `ShPairTable` & `sh_pair_table_build` ([`src/pairs.c`](../../projects/c/day014a_shakkei_c/src/pairs.c)) menyimpan `1.848.240` pasangan secara kompak ramah-cache.
23. **Cache Entitas Per-Skenario**: `build_entity_cache` ([`src/pairs.c`](../../projects/c/day014a_shakkei_c/src/pairs.c)) memprakomputasi atribut 1.360 entitas sebelum loop pasangan.
24. **Bitmap Cakupan Pasangan**: `sh_audit_bitmap_counts` ([`src/pairs.c`](../../projects/c/day014a_shakkei_c/src/pairs.c)) memverifikasi `observed_pairs`, `missing_pairs`, dan `self_pairs` dari bitmap `28.900 × uint64_t`.
25. **Kontrol Negatif Tabel Berlubang**: `sh_test_holed_pair_negative_control` ([`src/pairs.c`](../../projects/c/day014a_shakkei_c/src/pairs.c)) membuktikan lubang 1 pasangan terdeteksi `missing_pairs == 1`.
26. **Uji Sensitivitas Pasangan-Entitas**: `sh_test_pair_entity_sensitivity` ([`src/pairs.c`](../../projects/c/day014a_shakkei_c/src/pairs.c)) memastikan mutasi entitas hanya mengubah pasangan terkait.
27. **Koefisien Gini Royalti**: `sh_compute_gini` ([`src/pairs.c`](../../projects/c/day014a_shakkei_c/src/pairs.c)) mengukur ketimpangan distribusi royalti lintas 40 ekosistem.
28. **Desain Faktorial Penuh 6-Faktor**: `sh_build_factorial_jobs` ([`src/scenarios.c`](../../projects/c/day014a_shakkei_c/src/scenarios.c)) membangun tepat `10×12×5×5×5×9 = 135.000` skenario.
29. **Paralelisme POSIX Threads Deterministik**: `sh_run_factorial_workers` ([`src/scenarios.c`](../../projects/c/day014a_shakkei_c/src/scenarios.c)) membagi skenario ke `1..10` worker tanpa kondisi balap.
30. **Common Random Numbers (CRN)**: `sh_run_crn_sentinel_study` ([`src/scenarios.c`](../../projects/c/day014a_shakkei_c/src/scenarios.c)) membandingkan 9 kebijakan pada seed replikasi berpasangan yang sama.
31. **Uji Sensitivitas Rezim Mutu**: `sh_run_quality_sensitivity_study` ([`src/scenarios.c`](../../projects/c/day014a_shakkei_c/src/scenarios.c)) mengukur pergeseran `licensed_ratio` antara `Q01` dan `Q10`.
32. **Pengujian Hipotesis & Falsifier**: `sh_run_locked_hypotheses` ([`src/scenarios.c`](../../projects/c/day014a_shakkei_c/src/scenarios.c)) menguji `C25a/b/c`, kontrol negatif `C25d`, dan gradien `C26`.
33. **Uji-t Berpasangan & Cohen's d**: `sh_stats_paired` ([`src/stats.c`](../../projects/c/day014a_shakkei_c/src/stats.c)) menghitung SE, t-statistik, ukuran efek, dan kekuatan statistik.
34. **Aturan Anti-Hampa & Lantai SE**: `sh_stats_paired` ([`src/stats.c`](../../projects/c/day014a_shakkei_c/src/stats.c)) menandai `hampa` jika `se < 1e-6`, `|t| > 1000`, atau `|d| > 50`.
35. **Korelasi Peringkat Spearman**: `sh_stats_spearman_rho` ([`src/stats.c`](../../projects/c/day014a_shakkei_c/src/stats.c)) mengukur hubungan monotonik antara syarat metadata dan rasio lisensi.
36. **Konvergensi Replikasi**: `sh_stats_replication_drift_pct` ([`src/stats.c`](../../projects/c/day014a_shakkei_c/src/stats.c)) memantau drift estimasi antara $N=24$ dan $N=48$.
37. **Audit Kolom Konstan & Batas**: `sh_audit_all_scenarios` ([`src/audit.c`](../../projects/c/day014a_shakkei_c/src/audit.c)) memeriksa nilai tak-hingga dan varians minimum setiap kolom CSV.
38. **Indeks Ketimpangan Theil-T & Theil-L**: `sh_build_royalty_report` ([`src/royalty_report.c`](../../projects/c/day014a_shakkei_c/src/royalty_report.c)) mengukur entropi distribusi royalti ekosistem.
39. **Indeks Atkinson & HHI**: `sh_build_royalty_report` ([`src/royalty_report.c`](../../projects/c/day014a_shakkei_c/src/royalty_report.c)) mengukur konsentrasi pasar royalti lintas 40 ekosistem.
40. **Dinamika Kontrak 11 Bin Langkah**: `sh_build_contract_report` ([`src/contracts.c`](../../projects/c/day014a_shakkei_c/src/contracts.c)) mengaudit konservasi unit pada 11 bin × 75 = 825 langkah.
41. **Analisis Antrian Klirens**: `sh_build_clearance_queue_report` ([`src/clearance_queue.c`](../../projects/c/day014a_shakkei_c/src/clearance_queue.c)) mengukur tekanan antrian dan waktu tunggu rata-rata.
42. **Elastisitas Kebocoran & Tebing Metadata**: `sh_build_piracy_audit_report` ([`src/piracy_audit.c`](../../projects/c/day014a_shakkei_c/src/piracy_audit.c)) mengukur kemiringan penolakan dari `Q00` ke `Q11`.
43. **Matriks Wilayah 8 × 8**: `sh_build_territory_matrix` ([`src/territory_matrix.c`](../../projects/c/day014a_shakkei_c/src/territory_matrix.c)) membandingkan aliran intra-wilayah vs lintas-wilayah.
44. **Dekomposisi Konflik 40 Keluarga Peran**: `sh_build_dispute_mediation_report` ([`src/dispute_mediation.c`](../../projects/c/day014a_shakkei_c/src/dispute_mediation.c)) mengaudit konflik pemilik-platform per keluarga peran.
45. **Benchmark 40 Ekosistem × 3 Rezim**: `sh_build_eco_benchmarks` ([`src/eco_benchmarks.c`](../../projects/c/day014a_shakkei_c/src/eco_benchmarks.c)) menguji 120 fixture ekosistem.
46. **Diagnostik Non-Degenerasi Loop**: `sh_run_diagnostics` ([`src/diagnostics.c`](../../projects/c/day014a_shakkei_c/src/diagnostics.c)) membuktikan hasil per-pasangan berbeda dari proksi tunggal (`rel_diff = 0,121160`).
47. **Validasi Skema & XML SVG**: `sh_validate_svg_file`, `sh_validate_csv_schema`, `sh_validate_results_json_file` ([`src/validation.c`](../../projects/c/day014a_shakkei_c/src/validation.c)) menjamin integritas format output.
48. **Orkestrasi 219 Tahap & 8 Kelompok**: `sh_run_all_219_stages` & `sh_execute_all_stage_groups` ([`src/stages.c`](../../projects/c/day014a_shakkei_c/src/stages.c), [`src/stage_groups.c`](../../projects/c/day014a_shakkei_c/src/stage_groups.c)) mencatat seluruh jejak tahap ke manifest.

---

## 10. Kesimpulan dan Batasan

Proyek `day014a` (*Shakkei*) berhasil memindahkan mesin federasi C11 skala `13a` (`1.360` entitas, `440` peran, `40` ekosistem, `135.000` skenario, `1.848.240` pasangan/skenario) ke domain lisensi konten dan hak kreatif sintetis dengan determinisme penuh lintas dua *full run* (`acaff06610e166aa`), paritas worker `1/2/4/8` & `-O0`/`-O2` (`a661b1a299039cf7`), dan verifikasi arsip bit-per-bit. Batasan utama: seluruh parameter bersifat sintetis dan satu kontrol negatif (`C25d`) ter-falsifikasi oleh efek tidak langsung metadata pada `POL_7`.

---

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci (`6c5c902a39a74c89`): [`projects/c/day014a_shakkei_c/SPEC.md`](../../projects/c/day014a_shakkei_c/SPEC.md)
- Kode sumber & tes tunggal: [`projects/c/day014a_shakkei_c/src/`](../../projects/c/day014a_shakkei_c/src/), [`projects/c/day014a_shakkei_c/tests/selftest.c`](../../projects/c/day014a_shakkei_c/tests/selftest.c)
- Hasil terukur & arsip terverifikasi: [`outputs/day014a/results.json`](../../outputs/day014a/results.json), [`outputs/day014a/ecosystems.csv`](../../outputs/day014a/ecosystems.csv), [`outputs/day014a/audits.json`](../../outputs/day014a/audits.json), [`outputs/day014a/shakkei_gallery.html`](../../outputs/day014a/shakkei_gallery.html)
- Referensi teknik: Marsaglia/Blackman–Vigna (xoshiro256++ & SplitMix64), Fowler–Noll–Vo (FNV-1a), Atkinson/Theil/Gini inequality indices.
