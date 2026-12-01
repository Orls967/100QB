# day013a — Dujiangyan: Federasi Alokasi dan Hak Air Irigasi Sintetis (C11)

> **Cakupan Sintetis**: Seluruh pengguna air (`ENT_0000`–`ENT_1359`), peran (`R000`–`R439`), saluran, waduk, pompa, parameter salinitas/kekeruhan, tarif, kontrak giliran, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau analisis hidrologi/tata air dunia nyata, dan tidak menyebut lembaga, sungai, atau wilayah sungguhan.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day013a`
- **Tanggal**: `2026-12-02` (WITA / `Asia/Makassar`)
- **Topik**: Dujiangyan: Federasi Alokasi dan Hak Air Irigasi Sintetis
- **Asal Nama**: `Dujiangyan` (都江堰 — sistem pengendalian banjir dan irigasi kuno yang membagi aliran serta mengatur sedimentasi) dari `reference.md` lokal; dipilih karena belum dipakai pada `day001a`–`day012a` dan paling sesuai dengan studi kasus alokasi dan hak air irigasi cekungan.
- **Jenis / Bahasa**: `sim` / `C11` (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `Apple clang 16.0.0`, `libc`/`libm` + `pthreads` saja, tanpa C++, tanpa pustaka eksternal, tanpa jaringan, `target_arch=aarch64`).
- **Direktori Proyek**: [`projects/c/day013a_dujiangyan_c/`](../../projects/c/day013a_dujiangyan_c/)
- **Ringkasan**: Simulasi federasi alokasi dan hak air irigasi sintetis berskala `1.360` entitas, `440` peran kanonis (`40 × 11`), `40` ekosistem cekungan (`34` entitas/ekosistem), `825` langkah waktu, `1.848.240` interaksi berarah per skenario, `135.000` skenario faktorial penuh, dan `219` tahap (`S001`–`S219`) dengan format output RAMPING (`.csv.gz` & `.tar.gz`).

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana mekanisme penawaran volume air, kecocokan kualitas (salinitas & kekeruhan), kehilangan rembesan-penguapan, kapasitas saluran-waduk-pompa, serta kontrak giliran antar `1.360` entitas lintas `40` ekosistem memengaruhi rasio pemanfaatan air, intrusi salinitas, risiko gagal panen, konflik hulu-hilir, dan pemerataan Gini?
2. Bagaimana `9` kebijakan (`POL_0_NoIntervention` s.d. `POL_8_BalancedDujiangyan`) berkinerja pada grid faktorial `135.000` skenario (`10 × 12 × 5 × 5 × 5 × 9`) dan studi CRN berpasangan (`48 × 9 = 432` evaluasi sentinel, ambang `>= 3 SE`)?
3. Apakah cakupan *all-pairs* `1.848.240` pasangan berarah per skenario (dihitung nyata dari bitmap di loop evaluasi, bukan konstanta), konservasi integer volume air (`offered == utilized + recycled + rejected + lost + stored`), *zero constant columns*, dan paritas arsip bit-per-bit terpenuhi?

**Pemisahan Epistemik**:
- **FAKTA**: Kode C11 murni (`4.351` baris logika C terkompilasi pada `results.json` — `4.352` termasuk `selftest.c` pada `make selftest`, `4.938` baris total, `0` peringatan pada `-Wall -Wextra -Wpedantic`), `make selftest` (7 kelompok uji termasuk kontrol negatif tabel berlubang `missing_pairs=1`), paritas `-O0` vs `-O2` (`1a49344db49b0ae2`), paritas worker `1/2/4/8` (`1a49344db49b0ae2`), `3×` bench (`0,3527 s`, `0,3725 s`, `0,3648 s`; median `0,3648 s`, MAD `0,0077 s`), dua *full run* `135.000` skenario (`258,8378 s` & `272,6168 s` pada `8` thread, `aarch64`), `8.700` SVG valid XML, serta verifikasi bit-per-bit `bundle_svgs.py verify` dan `merge_scenarios.py verify` telah dijalankan langsung.
- **ASUMSI**: Parameter pasokan/kebutuhan air, toleransi salinitas-kekeruhan, laju rembesan-penguapan, kapasitas saluran/waduk, dan tarif dimodelkan secara sintetis dalam satuan kilo-liter integer, ppm, NTU, dan basis points.
- **HASIL**: Seluruh keluaran terukur tersimpan pada [`outputs/day013a/results.json`](../../outputs/day013a/results.json), `scenarios_all.csv.gz` (`135.000` baris, `9,8 MB`), `svgs_all.tar.gz` (`8.700` SVG, `0,57 MB`), dan `trace_all_013a.csv.gz` (`9,8 KB`). Dari `30` kriteria a priori, **`29` `tercapai`** dan **`1` `belum tercapai`** (`C26_UpstreamDownstream`: `t = 2,65 < 3,0`).
- **BATAS MODEL**: Model bersifat konseptual dan sintetis; tidak merepresentasikan hidrologi cekungan, hukum hak air, atau jaringan irigasi dunia nyata.

**Cek Duplikasi**: Penelusuran `grep -rnEi "irigasi|hak air|water.?right|WaterReuse|cekungan"` pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `day010c` (*Atlas Irigasi Lembah Sagara*, Ruby: neraca zona akar harian & stres fase tanaman pada 3 cabang kanal) dan ekosistem `WaterReuse` pada `day011d` (simbiosis industri sirkular). `day013a` berbeda total karena memodelkan federasi `1.360` entitas, `440` peran, `40` ekosistem, interaksi *all-pairs* berarah `1.848.240` pasangan, `12` rezim salinitas-kekeruhan, `9` kebijakan hak air, dan `135.000` skenario di C11. `ROADMAP.md` tidak disentuh atau dicentang.

---

## 3. Apa yang Dikerjakan Proyek & Perbandingan `12a → 13a`

| Besaran | `day012a` (Koryu, Rust aktual) | `12a × 1,25` (ceil) | `day013a` (Dujiangyan, C11) | Kenaikan |
| :--- | :---: | :---: | :---: | :---: |
| Entitas | 1.088 | 1.360 | **1.360** (`ENT_0000`–`ENT_1359`) | +25,0% |
| Peran Kanonis | 352 (`32×11`) | 440 | **440** (`40×11`) | +25,0% |
| Ekosistem | 32 | 40 | **40** (`34`/ekosistem) | +25,0% |
| Skenario | 101.250 | 126.563 | **135.000** (`10×12×5×5×5×9`) | +33,3% |
| Pasangan berarah/skenario | 1.182.656 | 1.478.320 | **1.848.240** (`1360×1359`) | +56,3% |
| Langkah waktu | 660 | 825 | **825** (`0..824`) | +25,0% |
| Tahap | 175 | 219 | **219** (`S001`–`S219`) | +25,1% |
| Kriteria a priori | 24 | 30 | **30** (`C01`–`C30`) | +25,0% |
| SVG | 6.960 | 8.700 | **8.700** (maks `1.712 B`) | +25,0% |
| Entri manifest logis | 109.969 | 137.462 | **144.022** | +31,0% |
| Baris logika bahasa | 3.474 (Rust) | 4.343 | **4.351** (C11; total `4.938`) | +25,2% |

**Pelajaran Audit (`11f` & `12a`) yang Diterapkan**:
1. **Cakupan pasangan dihitung nyata**: `dj_evaluate_scenario_pairs` di `src/pairs.c` mengisi bitmap `[28900] uint64_t` per skenario di dalam loop evaluasi dan menghitung `observed_pairs`, `missing_pairs`, serta `self_pairs` lewat `dj_audit_bitmap_counts` (`dj_popcount64`), bukan konstanta; ditambah kontrol negatif `dj_test_holed_pair_table_negative_control` (`missing_pairs == 1`).
2. **Sinkronisasi `results.json` pasca-verifikasi**: `make verify` menjalankan `bundle_svgs.py verify` dan `merge_scenarios.py verify`, lalu memanggil `./build/dujiangyan finalize` untuk menyinkronkan `C15_ArchiveParity` ke `tercapai`.
3. **Baris logika jujur**: Seluruh `440` peran dan `1.360` entitas dibangkitkan saat runtime dari aturan kompak tanpa tabel data raksasa (`4.351` baris logika C11, `4.938` total).
4. **Tautan relatif**: `dujiangyan_gallery.html` dan seluruh dokumen hanya memakai tautan relatif.

---

## 4. Uraian Kode

- [`include/rng.h`](../../projects/c/day013a_dujiangyan_c/include/rng.h) & [`src/rng.c`](../../projects/c/day013a_dujiangyan_c/src/rng.c): `dj_splitmix64_next`, `dj_xoshiro256_init`, `dj_xoshiro256_next`, `dj_derive_scenario_seed`, `dj_derive_entity_seed`, `dj_fnv1a_bytes`, `dj_popcount64`, aritmetika bertanda aman (`dj_add_i64`, `dj_mul_i64`, `dj_mul_div_i64`).
- [`include/registry.h`](../../projects/c/day013a_dujiangyan_c/include/registry.h) & [`src/registry.c`](../../projects/c/day013a_dujiangyan_c/src/registry.c): `40` `k_ecosystems`, `10` `k_disruptions`, `12` `k_qualities`, `5` `k_tariffs`, `5` `k_capacities`, `5` `k_contracts`, `9` `k_policies`, `30` `k_criteria`, `dj_registry_init` (440 peran & 1.360 entitas), `dj_registry_audit`.
- [`include/model.h`](../../projects/c/day013a_dujiangyan_c/include/model.h) & [`src/model.c`](../../projects/c/day013a_dujiangyan_c/src/model.c): `DjWaterLedger`, `dj_ledger_add`, `dj_ledger_is_balanced`, `dj_evaluate_water_transfer`, `dj_compute_ecosystem_metric`, `dj_verify_model_fixtures_and_negatives`, `dj_verify_ecosystem_fixtures_120`.
- [`include/eco_rules.h`](../../projects/c/day013a_dujiangyan_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day013a_dujiangyan_c/src/eco_rules.c): `dj_eval_ecosystem_domain_rule` (aturan khusus 40 ekosistem), `dj_verify_all_40_eco_domain_rules`.
- [`include/pairs.h`](../../projects/c/day013a_dujiangyan_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day013a_dujiangyan_c/src/pairs.c): `dj_pair_table_build` (`1.848.240` pasangan SoA), `dj_audit_bitmap_counts`, `dj_evaluate_scenario_pairs` (nol alokasi heap di loop), `dj_compute_gini`, `dj_test_holed_pair_table_negative_control`.
- [`include/scenarios.h`](../../projects/c/day013a_dujiangyan_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day013a_dujiangyan_c/src/scenarios.c): `dj_build_factorial_jobs` (`135.000` / `180`), `dj_run_factorial_workers` (`pthread` 1/2/4/8 deterministik), `dj_hash_scenario_rows`, `dj_run_crn_sentinel_study`, `dj_run_quality_sensitivity_study`.
- [`include/audit.h`](../../projects/c/day013a_dujiangyan_c/include/audit.h) & [`src/audit.c`](../../projects/c/day013a_dujiangyan_c/src/audit.c): `dj_audit_all_scenarios` (cakupan, neraca, batas, kolom konstan, `vacuous_flags`), `dj_compute_analytics`.
- [`include/analytics.h`](../../projects/c/day013a_dujiangyan_c/include/analytics.h) & [`src/analytics.c`](../../projects/c/day013a_dujiangyan_c/src/analytics.c): `dj_compute_deep_analytics`, `dj_write_deep_analytics_csvs`.
- [`include/basin_report.h`](../../projects/c/day013a_dujiangyan_c/include/basin_report.h) & [`src/basin_report.c`](../../projects/c/day013a_dujiangyan_c/src/basin_report.c): `dj_build_basin_report` (matriks `9×10` & `9×12`, indeks Atkinson & Theil), `dj_write_basin_report_files`, `dj_verify_basin_report_invariants`.
- [`include/contracts.h`](../../projects/c/day013a_dujiangyan_c/include/contracts.h) & [`src/contracts.c`](../../projects/c/day013a_dujiangyan_c/src/contracts.c): `dj_build_contract_report` (11 bin × 75 = 825 langkah), `dj_write_contract_report_csvs`, `dj_verify_contract_report`.
- [`include/diagnostics.h`](../../projects/c/day013a_dujiangyan_c/include/diagnostics.h) & [`src/diagnostics.c`](../../projects/c/day013a_dujiangyan_c/src/diagnostics.c): `dj_write_and_verify_diagnostics`, `dj_check_role_action_coverage`, `dj_check_policy_dominance_sanity`, `dj_check_crn_invariants`, `dj_check_factor_sweep_totals`, `dj_check_ledger_conservation_totals`.
- [`include/validation.h`](../../projects/c/day013a_dujiangyan_c/include/validation.h) & [`src/validation.c`](../../projects/c/day013a_dujiangyan_c/src/validation.c): `dj_validate_svg_file`, `dj_validate_gallery_html`, `dj_validate_csv_schema`, `dj_verify_upscale_vs_12a`, `dj_run_full_validation`.
- [`include/output.h`](../../projects/c/day013a_dujiangyan_c/include/output.h) & [`src/output.c`](../../projects/c/day013a_dujiangyan_c/src/output.c): `dj_write_scenarios_and_samples`, `dj_write_svgs_8700`, `dj_write_gallery_html`, `dj_write_reference_and_sentinel_trace`, `dj_write_ecosystem_reports`.
- [`include/stage_groups.h`](../../projects/c/day013a_dujiangyan_c/include/stage_groups.h), [`src/stage_groups.c`](../../projects/c/day013a_dujiangyan_c/src/stage_groups.c), [`include/stages.h`](../../projects/c/day013a_dujiangyan_c/include/stages.h) & [`src/stages.c`](../../projects/c/day013a_dujiangyan_c/src/stages.c): `dj_execute_all_stage_groups` (`A`–`H`), `dj_run_all_219_stages` (`S001`–`S219`), `dj_finalize_results_json`.
- [`src/main.c`](../../projects/c/day013a_dujiangyan_c/src/main.c) & [`tests/selftest.c`](../../projects/c/day013a_dujiangyan_c/tests/selftest.c): CLI (`small`, `run`, `bench`, `workers`, `finalize`) dan tes tunggal `selftest`.

---

## 5. Metode dan Alur Kerja

1. **Inisialisasi Registry**: `dj_registry_init` membangkitkan `440` peran unik dan `1.360` entitas (`34` per ekosistem) secara deterministik.
2. **All-Pairs Table**: `dj_pair_table_build` menyusun `1.848.240` pasangan berarah `(i, j)` (`i != j`) pada `825` langkah waktu dalam layout SoA.
3. **Eksekusi Faktorial Paralel**: `dj_run_factorial_workers` membagi `135.000` skenario ke `8` thread `pthread` dengan bitmap lokal `28.900 × uint64_t` per worker, menjaga konservasi `vol_offered == vol_utilized + vol_recycled + vol_rejected + vol_lost + vol_stored`.
4. **CRN & Sensitivitas**: `dj_run_crn_sentinel_study` (`48 × 9 = 432` evaluasi) dan `dj_run_quality_sensitivity_study` (`96` pasangan) menguji signifikansi `>= 3 SE`.
5. **Verifikasi Arsip & Finalisasi**: `bundle_svgs.py verify` dan `merge_scenarios.py verify` memverifikasi `.tar.gz` dan `.csv.gz` bit-per-bit sebelum `finalize` menyinkronkan `results.json`.

---

## 6. Output yang Ditargetkan

- `scenarios_all.csv.gz` (`135.000` baris, `25` kolom, `0` kolom konstan) dan `samples/sc_00000.csv`..`sc_00059.csv` (`60` sampel).
- `svgs_all.tar.gz` (`8.700` SVG valid XML ≤ `15 KB`), `traces/trace_all_013a.csv.gz` (`874` baris), `results.json` (`< 200 KB`, `30` kriteria), `144.022` entri manifest logis, dan `>= 4.350` baris logika C.

---

## 7. Status Pencapaian (`29/30` Tercapai, `1/30` Belum Tercapai)

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `ent=1360 role=440 eco=40 steps=825 sc=135000` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsComputed` | `tercapai` | `checked=135000 pair_mismatch=0 miss=0 self=0` |
| `C04_HoleNegControl` | `tercapai` | `hole_detected=true missing_pairs=1` |
| `C05_ReferenceTrace` | `tercapai` | `trace_rows=874 steps=825 unique=1848240` |
| `C06_WaterLedger` | `tercapai` | `unbalanced=0` pada `135.000` skenario |
| `C07_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C08_HandFixtures` | `tercapai` | `model_ok=true fix120_ok=true` |
| `C09_EcosystemDistinct` | `tercapai` | `distinct_eco=40/40` |
| `C10_DeterminismParity` | `tercapai` | `w1_2_4_8=1a49344db49b0ae2`; 2× full run `f183590f4fadfc98` |
| `C11_OutputVolumes` | `tercapai` | `rows=135000 svgs=8700 max_b=1712 manifest=144022` |
| `C12_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C13_AntiVacuous` | `tercapai` | `vacuous_flags=0` |
| `C14_NegativeControls` | `tercapai` | `neg_ctrls_ok=true` |
| `C15_ArchiveParity` | `tercapai` | `merge_scenarios=OK bundle_svgs=OK` |
| `C16_LogicalCLines` | `tercapai` | `logical_c_lines=4351 total=4938` |
| `C17_CRNSignificance` | `tercapai` | `sig_policies_ge_3se=8/8` (`t` `6.48`–`9.79`) |
| `C18_CleanTracked` | `tercapai` | `relative_links_only` |
| `C19_SyntheticScope` | `tercapai` | `synthetic_disclaimer=true` |
| `C20_EcosystemConservation` | `tercapai` | `eco_unbalanced=0` |
| `C21_QualitySensitivity` | `tercapai` | `shift=0.192662 t=19.88` |
| `C22_CSVSchemaParity` | `tercapai` | `schema_cols=25 non_finite=0` |
| `C23_WorkerArchParity` | `tercapai` | `arch=aarch64 w_hash=1a49344db49b0ae2` |
| `C24_UpscaleVerified` | `tercapai` | `upscale_all_ge_1.25x=true` |
| `C25_SalinityQuotaHyp` | `tercapai` | `salt_diff=-0.136738 t=-11.88` |
| `C26_UpstreamDownstream` | `belum tercapai` | `down=0.7598 up=0.7183 diff=0.0415 t=2.65` (`< 3.0`) |
| `C27_PortabilityO0` | `tercapai` | `warnings=0 O0=O2_parity_ok` (`1a49344db49b0ae2`) |
| `C28_ZeroAllocHotLoop` | `tercapai` | `loop_allocs=0` |
| `C29_StageManifest` | `tercapai` | `stages_manifest=219/219` |
| `C30_TheoryDocRefs` | `tercapai` | `48` konsep teori merujuk kode nyata |

---

## 8. Penjelasan Bagian yang Belum Tercapai (`C26_UpstreamDownstream`) & Deviasi

- **FAKTA (`C26_UpstreamDownstream`)**: Pada 48 skenario sentinel CRN (`dj_run_crn_sentinel_study` di `src/scenarios.c`), rata-rata rasio penolakan kualitas ekosistem hilir (`E23`–`E25`) adalah `0,759817` dibandingkan hulu (`E26`–`E28`) sebesar `0,718282`, menghasilkan selisih positif `+0,041535` dengan `t_stat = 2,65` — masih di bawah ambang `>= 3,0` SE sehingga dicatat jujur sebagai `belum tercapai`.
- **HIPOTESIS**: Pada profil gangguan banjir (`DIS_1`) dan kekeruhan ekstrem (`QUAL_10`–`QUAL_11`), baik hulu maupun hilir sama-sama mengalami tingkat penolakan mendekati jenuh sehingga varians selisih antar-sentinel membesar (`SE = 0,01567`). Bukti yang diperlukan untuk mengujinya ialah mengulang studi gradien dengan `N >= 96` sentinel atau memisahkan uji di rezim salinitas menengah (`QUAL_04`–`QUAL_08`).
- **Deviasi**:
  1. `scenarios_all.csv.gz` berukuran `9,8 MB` (`135.000` baris × `25` kolom), tetap di bawah batas commit `12 MB`.
  2. `trace_all_013a.csv.gz` berukuran `9,8 KB` (`825` langkah referensi `sc_00000` + `40` ringkasan ekosistem + `9` ringkasan kebijakan CRN) agar tetap ramping di bawah `5 MB`.

---

## 9. Landasan Teori (48 Konsep dalam Kode)

1. **Alokasi Air Cekungan Dujiangyan**: Pembagian aliran berkapasitas & berprioritas (`src/model.c`: `dj_evaluate_water_transfer`).
2. **Konservasi Volume Air Integer**: Kekekalan `offered = utilized + recycled + rejected + lost + stored` (`src/model.c`: `dj_ledger_is_balanced`).
3. **Kehilangan Rembesan & Penguapan**: Penyusutan aliran proporsional `loss_ppm` (`src/pairs.c`: `eval_pair_inline`).
4. **Gerbang Kualitas Salinitas**: Penolakan apabila `eff_sal_ppm > tol_sal_ppm` (`src/model.c`: `dj_evaluate_water_transfer`).
5. **Gerbang Kualitas Kekeruhan (Turbiditas)**: Penolakan apabila `eff_turb_ntu > tol_turb_ntu` (`src/model.c`: `dj_evaluate_water_transfer`).
6. **Kapasitas Saluran, Waduk & Pompa**: Pembatasan serapan oleh `canal_cap_kl` dan tampungan `store_cap_kl` (`src/pairs.c`: `eval_pair_inline`).
7. **Aliran Balik & Daur Ulang (*Return Flow*)**: Pemanfaatan ulang `reuse_bp` dari sisa atau aliran tertolak (`src/pairs.c`: `eval_pair_inline`).
8. **Gerbang Hak Air & Margin Prioritas**: Evaluasi `rights_margin` antar-entitas (`src/pairs.c`: `dj_evaluate_scenario_pairs`).
9. **Kuota Salinitas Ketat (`POL_7_SalinityQuota`)**: Penolakan dini pada ambang `80%` toleransi salinitas (`src/model.c`: `strict_sal_quota`).
10. **Hak Air Berprioritas (`POL_1_PriorityRights`)**: Penguatan bobot prioritas hulu-hilir (`src/registry.c`: `k_policies`).
11. **Perdagangan Hak Air Terbuka (`POL_2_OpenRightsTrading`)**: Peningkatan likuiditas transfer & daur ulang (`src/registry.c`: `k_policies`).
12. **Tarif Progresif (`POL_3_ProgressiveTariff`)**: Insentif konservasi permintaan air (`src/registry.c`, `src/pairs.c`).
13. **Rotasi Giliran (`POL_4_RotationSchedule`)**: Penyeimbangan akses antar-pengguna & peredaman konflik (`src/registry.c`).
14. **Cadangan Kekeringan (`POL_5_DroughtReserve`)**: Perluasan kapasitas simpan waduk strategis (`src/registry.c`).
15. **Lining & Perbaikan Saluran (`POL_6_CanalLining`)**: Penurunan kehilangan rembesan `loss_reduction_bp` (`src/registry.c`, `src/pairs.c`).
16. **Paket Seimbang Dujiangyan (`POL_8_BalancedDujiangyan`)**: Kombinasi multi-instrumen kebijakan (`src/registry.c`).
17. **Aturan Khusus 40 Ekosistem**: Fungsi evaluasi domain berbeda untuk tiap `E00`–`E39` (`src/eco_rules.c`: `dj_eval_ecosystem_domain_rule`).
18. **Zonasi Elevasi Cekungan (Hulu–Tengah–Hilir)**: Penambahan beban salinitas hilir & friksi zona (`src/pairs.c`: `dj_evaluate_scenario_pairs`).
19. **Hierarki 440 Peran Kanonis**: `40` keluarga × `11` jenjang dengan otorisasi `auth_kl` (`src/registry.c`: `dj_registry_init`).
20. **Bitmask Otorisasi Aksi (`action_mask`)**: Pengkodean `7` aksi izin peran (`include/registry.h`, `src/diagnostics.c`: `dj_check_role_action_coverage`).
21. **Graf Berarah Lengkap All-Pairs**: Evaluasi `1.360 × 1.359 = 1.848.240` pasangan berarah (`src/pairs.c`: `dj_pair_table_build`).
22. **Layout Struct-of-Arrays (SoA)**: Pemisahan array `src`, `dst`, `step` untuk lokalitas cache (`include/pairs.h`: `DjPairTable`).
23. **Audit Cakupan Bitmap 64-Bit**: Bitmap `28.900 × uint64_t` & `dj_popcount64` (`src/pairs.c`: `dj_audit_bitmap_counts`).
24. **Kontrol Negatif Tabel Berlubang**: Penghapusan 1 pasangan terdeteksi `missing_pairs == 1` (`src/pairs.c`: `dj_test_holed_pair_table_negative_control`).
25. **Kontrol Negatif Nol-Kapasitas**: Pembuktian `canal_cap_kl = 0` memaksa `utilized_kl = 0` (`src/model.c`: `dj_verify_model_fixtures_and_negatives`).
26. **Kontrol Negatif Salinitas Berlebih**: Pembuktian `eff_sal_ppm > tol_sal_ppm` memicu `quality_rejected` (`src/model.c`).
27. **Penjadwalan Deterministik 825 Langkah**: Distribusi pasangan ke `11` bin × `75` langkah (`src/contracts.c`: `dj_build_contract_report`).
28. **Nol Alokasi Heap di Loop Panas**: Verifikasi `loop_allocs == 0` & cache stack `DjEntityScCache` (`src/pairs.c`).
29. **PRNG SplitMix64**: Pencampur bit 64-bit deterministik (`src/rng.c`: `dj_splitmix64_next`).
30. **PRNG xoshiro256++**: Generator berperiode $2^{256}-1$ dengan penjaga seed nol (`src/rng.c`: `dj_xoshiro256_next`).
31. **Pencegahan Kontraksi FMA (`-ffp-contract=off`)**: Konsistensi numerik lintas optimasi `-O0` vs `-O2` (`Makefile`).
32. **Aritmetika Integer Terperiksa**: Penjaga overflow `dj_add_i64`, `dj_mul_i64`, `dj_mul_div_i64` (`src/rng.c`).
33. **Hashing Deterministik FNV-1a 64-Bit**: Verifikasi paritas CSV, SVG, dan worker (`src/rng.c`: `dj_fnv1a_bytes`).
34. **Desain Faktorial Penuh 6-Dimensi**: Grid `10 × 12 × 5 × 5 × 5 × 9 = 135.000` skenario (`src/scenarios.c`: `dj_build_factorial_jobs`).
35. **Paralelisme POSIX Threads (`pthread`)**: Eksekusi multi-core dengan reduksi terurut deterministik (`src/scenarios.c`: `dj_run_factorial_workers`).
36. **Common Random Numbers (CRN)**: Evaluasi berpasangan 48 sentinel lintas 9 kebijakan (`src/scenarios.c`: `dj_run_crn_sentinel_study`).
37. **Uji Signifikansi 3-SE & CI95 Wald**: Statistik $t$ berpasangan pada selisih kebijakan vs kontrol (`src/scenarios.c`).
38. **Uji Sensitivitas Rezim Kualitas**: Pergeseran pemanfaatan air pada `QUAL_01` vs `QUAL_09` (`src/scenarios.c`: `dj_run_quality_sensitivity_study`).
39. **Koefisien Gini Pemerataan Cekungan**: Ukuran ketimpangan rasio pemanfaatan lintas `40` ekosistem (`src/pairs.c`: `dj_compute_gini`).
40. **Indeks Ketimpangan Atkinson ($\varepsilon = 0{,}5$)**: Sensitivitas terhadap ekosistem dengan serapan rendah (`src/basin_report.c`: `compute_inequality_indices`).
41. **Indeks Entropi Theil-T**: Dekomposisi ketimpangan alokasi air cekungan (`src/basin_report.c`: `compute_inequality_indices`).
42. **Frontier Pareto Kebijakan**: Identifikasi kebijakan tak-terdominasi pada ruang `(mean_cost_k, mean_resilience)` (`src/audit.c`: `dj_compute_analytics`).
43. **Sapuan Sensitivitas 6 Faktor**: Agregasi statistik per level dimensi (`src/analytics.c`: `dj_compute_deep_analytics`).
44. **Tabulasi Silang Kebijakan × Gangguan & Kualitas**: Matriks `9×10` dan `9×12` (`src/basin_report.c`: `dj_build_basin_report`).
45. **Audit Kolom Konstan & Anti-Hampa**: Deteksi kolom konstan dan `vacuous_flags` (`src/audit.c`: `dj_audit_all_scenarios`).
46. **Validasi Struktural XML SVG & Skema CSV**: Pemeriksaan `<svg>`, `viewBox`, batas 15 KB, dan 25 kolom CSV (`src/validation.c`: `dj_run_full_validation`).
47. **Orkestrasi 219 Tahap & 8 Kelompok (`A`–`H`)**: Eksekusi berjenjang dengan artefak JSON teraudit (`src/stage_groups.c`, `src/stages.c`).
48. **Arsip Deterministik Gzip/Tar (Zero Metadata)**: Pengemasan ulang `scenarios_all.csv.gz` dan `svgs_all.tar.gz` (`scripts/merge_scenarios.py`, `scripts/bundle_svgs.py`).

---

## 10. Kesimpulan dan Batasan

- Proyek `day013a_dujiangyan_c` memenuhi **`29/30`** kriteria a priori dengan `4.351` baris logika C11 (`4.938` total), nol peringatan kompilator, paritas `-O0` vs `-O2`, paritas worker `1/2/4/8` (`1a49344db49b0ae2`), serta dua *full run* `135.000` skenario yang identik bit-per-bit (`7ee9522b4d8ae70edcd42d3702e150499d65ff1d8f60f50be821e7e0f40bcb97`).
- Kriteria `C26_UpstreamDownstream` belum mencapai ambang `>= 3 SE` (`t = 2,65`) dan dilaporkan jujur apa adanya.
- Keterbatasan: seluruh parameter bersifat sintetis dan tidak dikalibrasi ke data hidrologi atau irigasi dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Spesifikasi & Kode: [`SPEC.md`](../../projects/c/day013a_dujiangyan_c/SPEC.md), [`src/`](../../projects/c/day013a_dujiangyan_c/src/), [`include/`](../../projects/c/day013a_dujiangyan_c/include/), [`tests/selftest.c`](../../projects/c/day013a_dujiangyan_c/tests/selftest.c)
- Artefak Terukur: [`results.json`](../../outputs/day013a/results.json), [`dujiangyan_gallery.html`](../../outputs/day013a/dujiangyan_gallery.html), `outputs/day013a/scenarios_all.csv.gz`, `outputs/day013a/svgs_all.tar.gz`, `outputs/day013a/traces/trace_all_013a.csv.gz`
- Pustaka standar C11 + POSIX Threads (`pthreads`), desain faktorial penuh Box–Hunter–Hunter, teknik reduksi varians *Common Random Numbers* (Law & Kelton), serta indeks ketimpangan Gini, Atkinson, dan Theil.
