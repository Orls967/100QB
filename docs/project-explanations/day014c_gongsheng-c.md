# day014c — Gongsheng: Federasi Alokasi Hunian Sewa dan Layanan Permukiman Perkotaan Sintetis (C11)

> **Cakupan Sintetis**: Seluruh pemilik unit, pengelola gedung, penyewa, bangunan, unit hunian-bulan (`ENT_000`–`ENT_679`), peran (`R000`–`R219`), harga sewa, kelayakan huni, kontrak, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau nasihat kebijakan perumahan atau hukum sewa dunia nyata, dan tidak menyebut kota, lembaga, pengembang, atau program sungguhan.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day014c`
- **Tanggal**: `2026-12-03` (WITA / `Asia/Makassar`)
- **Topik**: Gongsheng: Federasi Alokasi Hunian Sewa dan Layanan Permukiman Perkotaan Sintetis
- **Asal Nama**: `Gongsheng` (共生 — hidup atau berkembang bersama; simbiosis) dipilih dari `reference.md` lokal karena belum dipakai pada `day001a`–`day014b` dan paling sesuai dengan studi kasus alokasi hunian sewa dan layanan permukiman perkotaan yang saling terhubung.
- **Jenis / Bahasa**: `sim` / `C11` (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `Apple clang 16.0.0`, `libc`/`libm` + `pthreads` saja, tanpa C++, tanpa pustaka eksternal, tanpa jaringan, `target_arch=arm64`).
- **Direktori Proyek**: [`projects/c/day014c_gongsheng_c/`](../../projects/c/day014c_gongsheng_c/)
- **Ringkasan**: Simulasi federasi alokasi hunian sewa dan layanan permukiman perkotaan sintetis pada skala baseline `day011e` (`680` entitas, `220` peran kanonis `22 × 10`, `20` ekosistem `34` entitas/ekosistem, `420` langkah waktu, `461.720` interaksi berarah per skenario, `64.800` skenario faktorial penuh, `110` tahap `S001`–`S110`, `4.370` SVG) dengan format output RAMPING (`.csv.gz` & `.tar.gz`).

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana kelayakan huni (kondisi bangunan & sanitasi), kecocokan ukuran rumah tangga-unit, kapasitas bangunan/layanan, keterjangkauan sewa, serta aturan izin/kontrak memengaruhi rasio unit terhuni, sub-sewa/relokasi, penolakan kelayakan, tunggakan, dan ketimpangan Gini hunian antar `20` ekosistem permukiman?
2. Bagaimana `9` kebijakan (`POL_0_NoIntervention` s.d. `POL_8_BalancedGongsheng`) berkinerja pada grid faktorial `64.800` skenario (`10 × 9 × 5 × 4 × 4 × 9`) dan studi CRN sentinel (`N = 48`, ambang `>= 3 SE`, lantai `GS_SE_FLOOR = 1e-6`)?
3. Apakah `3` hipotesis tunggal terkunci (`C13a`–`C13c`) serta kontrol negatif plasebo murni (`C13d`), cakupan *all-pairs* nyata dari bitmap, dan neraca unit hunian-bulan independen terpenuhi?

**Pemisahan Epistemik**:
- **FAKTA**: Kode C11 murni (`2.372` baris logika C, `2.701` total, `0` peringatan pada `-Wall -Wextra -Wpedantic`), `make selftest` (lulus), paritas `-O0` vs `-O2` (`243a0b898dd8a400`), paritas worker `1/2/4/8` (`243a0b898dd8a400`), `3×` bench (`1,9700 s`, `1,9766 s`, `1,9890 s`; median `1,9766 s`, MAD `0,0066 s`), dua *full run* `64.800` skenario (`58,8717 s` & `56,9916 s`, `10` worker, `arm64`, `peak_rss_mb = 17,92 MB`), `4.370` SVG valid XML (`<= 1.192 B`), serta verifikasi bit-per-bit `bundle_svgs.py verify` dan `merge_scenarios.py verify` telah dijalankan langsung.
- **ASUMSI**: Parameter penawaran/permintaan unit hunian-bulan, kelayakan bangunan, sanitasi, kapasitas gedung, biaya sewa, dan risiko penggusuran dimodelkan secara sintetis dalam integer (`int64_t`) dan basis points (`bp`).
- **HASIL**: Keluaran tersimpan di [`outputs/day014c/results.json`](../../outputs/day014c/results.json), `scenarios_all.csv.gz` (`3,6 MB`, `64.800` baris × `23` kolom), `svgs_all.tar.gz` (`184 KB`, `4.370` SVG), `traces/trace_all_014c.csv.gz` (`6,1 KB`, `468` baris), `ecosystems.csv`, dan `audits.json`. Seluruh **`15/15` kriteria a priori berstatus `tercapai`**.
- **BATAS MODEL**: Model bersifat konseptual dan sintetis; bukan data atau nasihat kebijakan perumahan atau hukum sewa dunia nyata.

**Cek Duplikasi**: Penelusuran `grep -rn -i -E "hunian|perumahan|permukiman|penggusuran|housing|rent|eviction"` pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` tidak menemukan proyek atau dokumen bertopik alokasi hunian sewa/permukiman (kecocokan kata hanya noise di dokumen quant dan sim lain). `ROADMAP.md` tidak disentuh atau dicentang.

---

## 3. Apa yang Dikerjakan Proyek & Perbandingan `11e → 14c`

| Besaran | `day011e` (Nemawashi, aktual) | `day014c` (Gongsheng, aktual) | Status Skala |
| :--- | :---: | :---: | :---: |
| Entitas | 680 | **680** (`ENT_000`–`ENT_679`) | Sama (baseline) |
| Peran Kanonis | 220 (`22×10`) | **220** (`22×10`) | Sama (baseline) |
| Ekosistem | 20 (`34`/ekosistem) | **20** (`34`/ekosistem) | Sama (baseline) |
| Skenario | 64.800 | **64.800** (`10×9×5×4×4×9`) | Sama (baseline) |
| Pasangan berarah/skenario | 461.720 | **461.720** (`680×679`) | Sama (baseline) |
| Langkah waktu | 420 | **420** (`0..419`) | Sama (baseline) |
| Tahap | 110 | **110** (`S001`–`S110`) | Sama (baseline) |
| Kriteria a priori | 15 | **15** (`C01`–`C15`) | Sama (baseline) |
| SVG | 4.370 (maks `2.056 B`) | **4.370** (maks `1.192 B`) | Sama (baseline) |
| Entri manifest logis | 70.313 | **70.361** (`>= 70.313`) | Sama target |
| Baris logika C | 11.195 total (tabel bangkitan) | **2.372** (`>= 1.850`; total `2.701`) | Tanpa tabel bangkitan |
| Runtime penuh | `53,20 s` (8w) / `14b: 58,07 s` (10w) | `56,99 s` & `58,87 s` (10w) | Setara (1–5 menit) |

**Pelajaran Audit (`11e`–`14b`) yang Diterapkan**:
1. **Cakupan pasangan dari bitmap nyata**: `gs_evaluate_scenario_pairs` (`src/pairs.c`) mengisi bitmap `[7225] uint64_t` per worker yang dipakai ulang dan menghitung `observed_pairs`, `missing_pairs`, `self_pairs` lewat `gs_audit_bitmap_counts`, ditambah kontrol negatif lubang (`missing_pairs = 1`) dan uji sensitivitas pasangan-entitas.
2. **Hipotesis tunggal & plasebo nol menurut konstruksi (perbaikan temuan `14b`)**: Tiap hipotesis dipecah menjadi satu klaim tunggal (`C13a` antrian, `C13b` tunggakan, `C13c` hunian terhuni) dan kontrol negatif `C13d` menggunakan plasebo acak murni pada `POL_0` (`t = -1,03`, tidak menyentuh jalur kausal kebijakan).
3. **Sinkronisasi pasca-verifikasi & baris sumber jujur**: `make verify` menjalankan `bundle_svgs.py verify` dan `merge_scenarios.py verify` sebelum `gs_finalize_results_json`; registry dibangkitkan runtime oleh `gs_registry_init`.

---

## 4. Uraian Kode

- [`include/rng.h`](../../projects/c/day014c_gongsheng_c/include/rng.h) & [`src/rng.c`](../../projects/c/day014c_gongsheng_c/src/rng.c): `gs_splitmix64_next`, `gs_xoshiro256_init`, `gs_xoshiro256_next`, `gs_derive_scenario_seed`, `gs_derive_entity_seed`, `gs_pair_noise_u64`, `gs_fnv1a_bytes`, `gs_popcount64`, `gs_add_i64`, `gs_mul_div_i64`, `gs_hot_loop_alloc_count`.
- [`include/registry.h`](../../projects/c/day014c_gongsheng_c/include/registry.h) & [`src/registry.c`](../../projects/c/day014c_gongsheng_c/src/registry.c): `k_ecosystems` (20), `k_disruptions` (10), `k_habs` (9), `k_costs` (5), `k_capacities` (4), `k_contracts` (4), `k_policies` (9), `k_criteria_meta` (15), `gs_registry_init`, `gs_registry_audit`.
- [`include/eco_rules.h`](../../projects/c/day014c_gongsheng_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day014c_gongsheng_c/src/eco_rules.c): `gs_eval_eco_domain_rule`, `gs_verify_all_20_eco_rules`.
- [`include/model.h`](../../projects/c/day014c_gongsheng_c/include/model.h) & [`src/model.c`](../../projects/c/day014c_gongsheng_c/src/model.c): `GsHousingLedger`, `gs_ledger_add`, `gs_ledger_is_balanced`, `gs_evaluate_housing_transfer`, `gs_compute_eco_metric`, `gs_verify_model_fixtures_and_negatives`.
- [`include/pairs.h`](../../projects/c/day014c_gongsheng_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day014c_gongsheng_c/src/pairs.c): `gs_pair_table_build`, `build_entity_cache`, `gs_evaluate_scenario_pairs`, `gs_compute_gini`, `gs_test_holed_pair_negative_control`, `gs_test_pair_entity_sensitivity`.
- [`include/scenarios.h`](../../projects/c/day014c_gongsheng_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day014c_gongsheng_c/src/scenarios.c): `gs_build_factorial_jobs`, `gs_run_factorial_workers`, `gs_hash_scenario_results`, `gs_run_crn_sentinel_study`, `gs_run_locked_hypotheses`.
- [`include/stats.h`](../../projects/c/day014c_gongsheng_c/include/stats.h) & [`src/stats.c`](../../projects/c/day014c_gongsheng_c/src/stats.c): `gs_stats_paired`, `gs_stats_spearman_rho`.
- [`include/audit.h`](../../projects/c/day014c_gongsheng_c/include/audit.h) & [`src/audit.c`](../../projects/c/day014c_gongsheng_c/src/audit.c): `gs_audit_all_scenarios`, `gs_write_audits_json`.
- [`include/output.h`](../../projects/c/day014c_gongsheng_c/include/output.h) & [`src/output.c`](../../projects/c/day014c_gongsheng_c/src/output.c): `gs_write_scenarios_and_samples`, `gs_write_svgs_4370`, `gs_write_gallery_html`, `gs_write_reference_and_sentinel_trace`, `gs_write_ecosystems_csv`.
- [`include/validation.h`](../../projects/c/day014c_gongsheng_c/include/validation.h) & [`src/validation.c`](../../projects/c/day014c_gongsheng_c/src/validation.c): `gs_validate_svg_file`, `gs_validate_gallery_html`, `gs_validate_csv_schema`, `gs_verify_baseline_vs_11e`, `gs_validate_results_json_file`.
- [`include/stages.h`](../../projects/c/day014c_gongsheng_c/include/stages.h), [`src/stages.c`](../../projects/c/day014c_gongsheng_c/src/stages.c), [`src/main.c`](../../projects/c/day014c_gongsheng_c/src/main.c), [`tests/selftest.c`](../../projects/c/day014c_gongsheng_c/tests/selftest.c).

---

## 5. Metode dan Alur Kerja

1. **Registry**: `gs_registry_init` membangkitkan `220` peran unik dan `680` entitas (`34` per ekosistem).
2. **All-Pairs Table**: `gs_pair_table_build` menyusun `461.720` pasangan berarah `(i, j)` (`i != j`) pada `420` langkah.
3. **Eksekusi Paralel**: `gs_run_factorial_workers` mengeksekusi `64.800` skenario lintas `10` worker `pthread` dengan konservasi integer $\text{offered} = \text{occupied} + \text{sublet} + \text{rejected} + \text{lost} + \text{stored}$.
4. **CRN & Hipotesis**: `gs_run_crn_sentinel_study` dan `gs_run_locked_hypotheses` mengevaluasi `9` kebijakan, `3` hipotesis tunggal (`C13a`–`C13c`), dan `1` plasebo nol (`C13d`) pada `N = 48` replikasi.
5. **Verifikasi Arsip**: `make verify` memverifikasi `svgs_all.tar.gz` dan `scenarios_all.csv.gz` sebelum `finalize`.

---

## 6. Output yang Ditargetkan

- `scenarios_all.csv.gz` (`64.800` baris, `23` kolom termasuk `_file`, `0` kolom konstan), `60` sampel, `svgs_all.tar.gz` (`4.370` SVG valid XML `<= 15 KB`), `trace_all_014c.csv.gz`, `results.json` (`< 200 KB`), `>= 70.313` entri manifest, `>= 1.850` baris logika C.

---

## 7. Status Pencapaian (`15/15` Tercapai)

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `ent=680 role=220 eco=20 steps=420 stages=110 sc=64800` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `checked=64800 miss=0 self=0 hole=1 sens=ok` |
| `C04_ReferenceTrace` | `tercapai` | `trace_rows=468 steps=420` |
| `C05_HousingLedger` | `tercapai` | `unbalanced=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=ok neg=ok eco_rules=20/20` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct_eco=20/20` |
| `C09_DeterminismParity` | `tercapai` | `worker_parity=true hash=9d967e34fb830768` (2× full run identik) |
| `C10_OutputVolumes` | `tercapai` | `rows=64800 svgs=4370 max_b=1192 manifest=70361` |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=0 se_floor=1e-06` |
| `C13_CRNAndHypotheses` | `tercapai` | `sig=8/8 a=1(t=-17.8) b=1(t=-87.8) c=1(t=25.8) plac=1(t=-1.03)` |
| `C14_ArchiveAndSchema` | `tercapai` | `merge_scenarios=OK bundle_svgs=OK` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical=2372 total=2701 loop_allocs=0` |

---

## 8. Deviasi

- **Trace gabungan**: `trace_all_014c.csv.gz` menyimpan `468` baris (`420` sampel langkah `0..419` skenario referensi + `48` baris sentinel) agar ringkas (`6.1 KB`).

---

## 9. Landasan Teori (26 Butir Terkait Implementasi Nyata)

1. **PRNG SplitMix64**: `gs_splitmix64_next` ([`src/rng.c`](../../projects/c/day014c_gongsheng_c/src/rng.c)) membangkitkan state awal 64-bit.
2. **PRNG xoshiro256++**: `gs_xoshiro256_init` & `gs_xoshiro256_next` ([`src/rng.c`](../../projects/c/day014c_gongsheng_c/src/rng.c)) untuk inisialisasi entitas deterministik.
3. **Derivasi Seed Skenario & Entitas**: `gs_derive_scenario_seed` & `gs_derive_entity_seed` ([`src/rng.c`](../../projects/c/day014c_gongsheng_c/src/rng.c)).
4. **Hash Pasangan & Replikat**: `gs_pair_noise_u64` ([`src/rng.c`](../../projects/c/day014c_gongsheng_c/src/rng.c)) memasukkan `rep_id` ke derau pasangan.
5. **Hashing FNV-1a 64-bit**: `gs_fnv1a_bytes` & `gs_hash_scenario_results` ([`src/rng.c`](../../projects/c/day014c_gongsheng_c/src/rng.c), [`src/scenarios.c`](../../projects/c/day014c_gongsheng_c/src/scenarios.c)).
6. **Popcount Portabel**: `gs_popcount64` ([`src/rng.c`](../../projects/c/day014c_gongsheng_c/src/rng.c)) menghitung bit aktif bitmap pasangan.
7. **Aritmetika Integer Aman**: `gs_add_i64` & `gs_mul_div_i64` ([`src/rng.c`](../../projects/c/day014c_gongsheng_c/src/rng.c)).
8. **Pelacakan Alokasi Hot-Loop**: `gs_hot_loop_alloc_count` ([`src/rng.c`](../../projects/c/day014c_gongsheng_c/src/rng.c)).
9. **Taksonomi 220 Peran Permukiman**: `gs_registry_init` & `gs_registry_audit` ([`src/registry.c`](../../projects/c/day014c_gongsheng_c/src/registry.c)).
10. **Aturan 20 Ekosistem Hunian**: `gs_eval_eco_domain_rule` & `gs_verify_all_20_eco_rules` ([`src/eco_rules.c`](../../projects/c/day014c_gongsheng_c/src/eco_rules.c)).
11. **Konservasi Unit Hunian-Bulan**: `gs_ledger_is_balanced` & `gs_ledger_add` ([`src/model.c`](../../projects/c/day014c_gongsheng_c/src/model.c)).
12. **Kehilangan Renovasi & Kekosongan**: `gs_evaluate_housing_transfer` ([`src/model.c`](../../projects/c/day014c_gongsheng_c/src/model.c)).
13. **Penolakan Kelayakan & Izin**: `gs_evaluate_housing_transfer` ([`src/model.c`](../../projects/c/day014c_gongsheng_c/src/model.c)).
14. **Hunian Primer & Sub-Sewa**: `gs_evaluate_housing_transfer` ([`src/model.c`](../../projects/c/day014c_gongsheng_c/src/model.c)).
15. **Fixture & Kontrol Negatif**: `gs_verify_model_fixtures_and_negatives` ([`src/model.c`](../../projects/c/day014c_gongsheng_c/src/model.c)).
16. **Tabel SoA & Cache Entitas**: `gs_pair_table_build` & `build_entity_cache` ([`src/pairs.c`](../../projects/c/day014c_gongsheng_c/src/pairs.c)).
17. **Audit Bitmap Cakupan Pasangan**: `gs_audit_bitmap_counts` ([`src/pairs.c`](../../projects/c/day014c_gongsheng_c/src/pairs.c)).
18. **Kontrol Negatif Tabel Berlubang**: `gs_test_holed_pair_negative_control` ([`src/pairs.c`](../../projects/c/day014c_gongsheng_c/src/pairs.c)).
19. **Uji Sensitivitas Pasangan-Entitas**: `gs_test_pair_entity_sensitivity` ([`src/pairs.c`](../../projects/c/day014c_gongsheng_c/src/pairs.c)).
20. **Koefisien Gini Hunian**: `gs_compute_gini` ([`src/pairs.c`](../../projects/c/day014c_gongsheng_c/src/pairs.c)).
21. **Grid Faktorial 64.800 & POSIX Threads**: `gs_build_factorial_jobs` & `gs_run_factorial_workers` ([`src/scenarios.c`](../../projects/c/day014c_gongsheng_c/src/scenarios.c)).
22. **CRN, Hipotesis Tunggal & Plasebo**: `gs_run_crn_sentinel_study` & `gs_run_locked_hypotheses` ([`src/scenarios.c`](../../projects/c/day014c_gongsheng_c/src/scenarios.c)).
23. **Uji-t Berpasangan, Cohen's d & Lantai SE**: `gs_stats_paired` ([`src/stats.c`](../../projects/c/day014c_gongsheng_c/src/stats.c)).
24. **Korelasi Peringkat Spearman**: `gs_stats_spearman_rho` ([`src/stats.c`](../../projects/c/day014c_gongsheng_c/src/stats.c)).
25. **Audit Kolom Konstan & Batas**: `gs_audit_all_scenarios` ([`src/audit.c`](../../projects/c/day014c_gongsheng_c/src/audit.c)).
26. **Validasi Skema, SVG XML & 110 Tahap**: `gs_run_full_validation` & `gs_run_all_110_stages` ([`src/validation.c`](../../projects/c/day014c_gongsheng_c/src/validation.c), [`src/stages.c`](../../projects/c/day014c_gongsheng_c/src/stages.c)).

---

## 10. Kesimpulan dan Batasan

Proyek `day014c` (*Gongsheng*) berhasil memodelkan federasi alokasi hunian sewa dan layanan permukiman perkotaan sintetis pada skala `day011e` (`680` entitas, `220` peran, `20` ekosistem, `64.800` skenario, `461.720` pasangan/skenario) dengan runtime penuh `56,99 s` (`10` worker), determinisme penuh (`9d967e34fb830768`), paritas worker & `-O0`/`-O2` (`243a0b898dd8a400`), verifikasi arsip bit-per-bit, dan **`15/15` kriteria `tercapai`** (termasuk `3` hipotesis tunggal dan `1` plasebo nol).

---

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci (`9f89aba87bb6a9a5`): [`projects/c/day014c_gongsheng_c/SPEC.md`](../../projects/c/day014c_gongsheng_c/SPEC.md)
- Kode sumber & tes tunggal: [`projects/c/day014c_gongsheng_c/src/`](../../projects/c/day014c_gongsheng_c/src/), [`projects/c/day014c_gongsheng_c/tests/selftest.c`](../../projects/c/day014c_gongsheng_c/tests/selftest.c)
- Hasil terukur & arsip terverifikasi: [`outputs/day014c/results.json`](../../outputs/day014c/results.json), [`outputs/day014c/ecosystems.csv`](../../outputs/day014c/ecosystems.csv), [`outputs/day014c/audits.json`](../../outputs/day014c/audits.json), [`outputs/day014c/gongsheng_gallery.html`](../../outputs/day014c/gongsheng_gallery.html)
