# day014b — Xietong: Federasi Alokasi Spektrum Frekuensi dan Kanal Komunikasi Sintetis (C11)

> **Cakupan Sintetis**: Seluruh operator, kanal, menara, unit kanal-waktu (`ENT_000`–`ENT_679`), peran (`R000`–`R219`), daya pancar, kebersihan sinyal, kontrak, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau nasihat regulasi telekomunikasi dunia nyata, dan tidak menyebut operator, regulator, merek, atau pita frekuensi sungguhan.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day014b`
- **Tanggal**: `2026-12-03` (WITA / `Asia/Makassar`)
- **Topik**: Xietong: Federasi Alokasi Spektrum Frekuensi dan Kanal Komunikasi Sintetis
- **Asal Nama**: `Xietong` (协同 — kerja sama yang terkoordinasi) dipilih dari `reference.md` lokal karena belum dipakai pada `day001a`–`day014a` dan paling sesuai dengan studi kasus koordinasi berbagi spektrum dan penjatahan kanal antar-operator radio.
- **Jenis / Bahasa**: `sim` / `C11` (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `Apple clang 16.0.0`, `libc`/`libm` + `pthreads` saja, tanpa C++, tanpa pustaka eksternal, tanpa jaringan, `target_arch=arm64`).
- **Direktori Proyek**: [`projects/c/day014b_xietong_c/`](../../projects/c/day014b_xietong_c/)
- **Ringkasan**: Simulasi federasi alokasi spektrum frekuensi dan kanal komunikasi sintetis pada skala baseline `day011e` (`680` entitas, `220` peran kanonis `22 × 10`, `20` ekosistem `34` entitas/ekosistem, `420` langkah waktu, `461.720` interaksi berarah per skenario, `64.800` skenario faktorial penuh, `110` tahap `S001`–`S110`, `4.370` SVG) dengan format output RAMPING (`.csv.gz` & `.tar.gz`).

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana kebersihan sinyal (rasio sinyal-ke-interferensi sintetis / SIR), batas daya pancar, guard-band, pelemahan, kapasitas pita/menara, serta aturan kontrak/izin memengaruhi rasio pemakaian kanal, berbagi spektrum dinamis, penolakan interferensi, dan ketimpangan Gini spektrum antar `20` ekosistem komunikasi?
2. Bagaimana `9` kebijakan (`POL_0_NoIntervention` s.d. `POL_8_BalancedXietong`) berkinerja pada grid faktorial `64.800` skenario (`10 × 9 × 5 × 4 × 4 × 9`) dan studi CRN sentinel (`N = 48`, ambang `>= 3 SE`, lantai `XT_SE_FLOOR = 1e-6`)?
3. Apakah cakupan *all-pairs* nyata dari bitmap (`461.720` pasangan/skenario), konservasi integer unit kanal-waktu (`offered == used + shared + rejected + lost + stored`), *zero constant columns*, dan paritas arsip bit-per-bit terpenuhi?

**Pemisahan Epistemik**:
- **FAKTA**: Kode C11 murni (`2.420` baris logika C, `2.755` total, `0` peringatan pada `-Wall -Wextra -Wpedantic`), `make selftest` (lulus), paritas `-O0` vs `-O2` (`b97481d1cfd13f28`), paritas worker `1/2/4/8` (`b97481d1cfd13f28`), `3×` bench (`2,0632 s`, `2,0888 s`, `2,1156 s`; median `2,0888 s`, MAD `0,0256 s`), dua *full run* `64.800` skenario (`61,6841 s` & `58,0700 s`, `10` worker, `arm64`, `peak_rss_mb = 18,23 MB`), `4.370` SVG valid XML (`<= 1.189 B`), serta verifikasi bit-per-bit `bundle_svgs.py verify` dan `merge_scenarios.py verify` telah dijalankan langsung.
- **ASUMSI**: Parameter penawaran/permintaan slot frekuensi-jam, SIR, guard-band, pelemahan, kapasitas pita, dan biaya koordinasi dimodelkan secara sintetis dalam integer (`int64_t`) dan basis points (`bp`).
- **HASIL**: Keluaran tersimpan di [`outputs/day014b/results.json`](../../outputs/day014b/results.json), `scenarios_all.csv.gz` (`3,6 MB`, `64.800` baris × `23` kolom), `svgs_all.tar.gz` (`177 KB`, `4.370` SVG), `traces/trace_all_014b.csv.gz` (`5,9 KB`, `468` baris), `ecosystems.csv`, dan `audits.json`. Dari `15` kriteria a priori: **`14` `tercapai`** dan **`1` `sebagian`** (`C13_CRNAndHypotheses`).
- **BATAS MODEL**: Model bersifat konseptual dan sintetis; bukan analisis teknik radio atau nasihat regulasi telekomunikasi dunia nyata.

**Cek Duplikasi**: Penelusuran `grep -rn -i -E "spektrum|frekuensi|interferensi|kanal komunikasi|spectrum|radio"` pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` tidak menemukan simulasi alokasi spektrum frekuensi/kanal komunikasi radio (hanya penyebutan periferal `SPECTRUM_ORBIT_LIAISON` di `11c`, frekuensi jaringan listrik di `13d`, dan SFS genetika di `09b`). `ROADMAP.md` tidak disentuh atau dicentang.

---

## 3. Apa yang Dikerjakan Proyek & Perbandingan `11e → 14b`

| Besaran | `day011e` (Nemawashi, aktual) | `day014b` (Xietong, aktual) | Status Skala |
| :--- | :---: | :---: | :---: |
| Entitas | 680 | **680** (`ENT_000`–`ENT_679`) | Sama (baseline) |
| Peran Kanonis | 220 (`22×10`) | **220** (`22×10`) | Sama (baseline) |
| Ekosistem | 20 (`34`/ekosistem) | **20** (`34`/ekosistem) | Sama (baseline) |
| Skenario | 64.800 | **64.800** (`10×9×5×4×4×9`) | Sama (baseline) |
| Pasangan berarah/skenario | 461.720 | **461.720** (`680×679`) | Sama (baseline) |
| Langkah waktu | 420 | **420** (`0..419`) | Sama (baseline) |
| Tahap | 110 | **110** (`S001`–`S110`) | Sama (baseline) |
| Kriteria a priori | 15 | **15** (`C01`–`C15`) | Sama (baseline) |
| SVG | 4.370 (maks `2.056 B`) | **4.370** (maks `1.189 B`) | Sama (baseline) |
| Entri manifest logis | 70.313 | **70.361** (`>= 70.313`) | Sama target |
| Baris logika C | 11.195 total (tabel bangkitan) | **2.420** (`>= 1.850`; total `2.755`) | Tanpa tabel bangkitan |
| Runtime penuh | `53,20 s` (8w) | `58,07 s` & `61,68 s` (10w) | Setara (1–5 menit) |

**Pelajaran Audit (`11e`–`13d`) yang Diterapkan**:
1. **Cakupan pasangan dari bitmap nyata**: `xt_evaluate_scenario_pairs` (`src/pairs.c`) mengisi bitmap `[7225] uint64_t` per worker yang dipakai ulang dan menghitung `observed_pairs`, `missing_pairs`, `self_pairs` lewat `xt_audit_bitmap_counts`, ditambah kontrol negatif lubang (`missing_pairs = 1`) dan uji sensitivitas pasangan-entitas.
2. **Sinkronisasi pasca-verifikasi**: `make verify` menjalankan `bundle_svgs.py verify` dan `merge_scenarios.py verify` sebelum `xt_finalize_results_json` memperbarui `C14_ArchiveAndSchema` ke `tercapai`.
3. **Baris sumber jujur**: Seluruh `220` peran dan `680` entitas dibangkitkan runtime oleh `xt_registry_init` (`src/registry.c`) tanpa tabel bangkitan raksasa.
4. **Derau replikasi & anti-hampa**: `rep_id` masuk ke `xt_pair_noise_u64` dan `sc_mix`, dengan lantai `XT_SE_FLOOR = 1e-6`.

---

## 4. Uraian Kode

- [`include/rng.h`](../../projects/c/day014b_xietong_c/include/rng.h) & [`src/rng.c`](../../projects/c/day014b_xietong_c/src/rng.c): `xt_splitmix64_next`, `xt_xoshiro256_init`, `xt_xoshiro256_next`, `xt_derive_scenario_seed`, `xt_derive_entity_seed`, `xt_pair_noise_u64`, `xt_fnv1a_bytes`, `xt_popcount64`, `xt_add_i64`, `xt_mul_div_i64`, `xt_hot_loop_alloc_count`.
- [`include/registry.h`](../../projects/c/day014b_xietong_c/include/registry.h) & [`src/registry.c`](../../projects/c/day014b_xietong_c/src/registry.c): `k_ecosystems` (20), `k_disruptions` (10), `k_signals` (9), `k_costs` (5), `k_capacities` (4), `k_contracts` (4), `k_policies` (9), `k_criteria_meta` (15), `xt_registry_init`, `xt_registry_audit`.
- [`include/eco_rules.h`](../../projects/c/day014b_xietong_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day014b_xietong_c/src/eco_rules.c): `xt_eval_eco_domain_rule`, `xt_verify_all_20_eco_rules`.
- [`include/model.h`](../../projects/c/day014b_xietong_c/include/model.h) & [`src/model.c`](../../projects/c/day014b_xietong_c/src/model.c): `XtChannelLedger`, `xt_ledger_add`, `xt_ledger_is_balanced`, `xt_evaluate_channel_transfer`, `xt_compute_eco_metric`, `xt_verify_model_fixtures_and_negatives`.
- [`include/pairs.h`](../../projects/c/day014b_xietong_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day014b_xietong_c/src/pairs.c): `xt_pair_table_build`, `build_entity_cache`, `xt_evaluate_scenario_pairs`, `xt_compute_gini`, `xt_test_holed_pair_negative_control`, `xt_test_pair_entity_sensitivity`.
- [`include/scenarios.h`](../../projects/c/day014b_xietong_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day014b_xietong_c/src/scenarios.c): `xt_build_factorial_jobs`, `xt_run_factorial_workers`, `xt_hash_scenario_results`, `xt_run_crn_sentinel_study`, `xt_run_locked_hypotheses`.
- [`include/stats.h`](../../projects/c/day014b_xietong_c/include/stats.h) & [`src/stats.c`](../../projects/c/day014b_xietong_c/src/stats.c): `xt_stats_paired`, `xt_stats_spearman_rho`.
- [`include/audit.h`](../../projects/c/day014b_xietong_c/include/audit.h) & [`src/audit.c`](../../projects/c/day014b_xietong_c/src/audit.c): `xt_audit_all_scenarios`, `xt_write_audits_json`.
- [`include/output.h`](../../projects/c/day014b_xietong_c/include/output.h) & [`src/output.c`](../../projects/c/day014b_xietong_c/src/output.c): `xt_write_scenarios_and_samples`, `xt_write_svgs_4370`, `xt_write_gallery_html`, `xt_write_reference_and_sentinel_trace`, `xt_write_ecosystems_csv`.
- [`include/validation.h`](../../projects/c/day014b_xietong_c/include/validation.h) & [`src/validation.c`](../../projects/c/day014b_xietong_c/src/validation.c): `xt_validate_svg_file`, `xt_validate_gallery_html`, `xt_validate_csv_schema`, `xt_verify_baseline_vs_11e`, `xt_validate_results_json_file`.
- [`include/stages.h`](../../projects/c/day014b_xietong_c/include/stages.h), [`src/stages.c`](../../projects/c/day014b_xietong_c/src/stages.c), [`src/main.c`](../../projects/c/day014b_xietong_c/src/main.c), [`tests/selftest.c`](../../projects/c/day014b_xietong_c/tests/selftest.c).

---

## 5. Metode dan Alur Kerja

1. **Registry**: `xt_registry_init` membangkitkan `220` peran unik dan `680` entitas (`34` per ekosistem).
2. **All-Pairs Table**: `xt_pair_table_build` menyusun `461.720` pasangan berarah `(i, j)` (`i != j`) pada `420` langkah.
3. **Eksekusi Paralel**: `xt_run_factorial_workers` mengeksekusi `64.800` skenario lintas `10` worker `pthread` dengan konservasi integer $\text{offered} = \text{used} + \text{shared} + \text{rejected} + \text{lost} + \text{stored}$.
4. **CRN & Hipotesis**: `xt_run_crn_sentinel_study` dan `xt_run_locked_hypotheses` mengevaluasi `9` kebijakan dan `4` hipotesis terkunci pada `N = 48` replikasi.
5. **Verifikasi Arsip**: `make verify` memverifikasi `svgs_all.tar.gz` dan `scenarios_all.csv.gz` sebelum `finalize`.

---

## 6. Output yang Ditargetkan

- `scenarios_all.csv.gz` (`64.800` baris, `23` kolom termasuk `_file`, `0` kolom konstan), `60` sampel, `svgs_all.tar.gz` (`4.370` SVG valid XML `<= 15 KB`), `trace_all_014b.csv.gz`, `results.json` (`< 200 KB`), `>= 70.313` entri manifest, `>= 1.850` baris logika C.

---

## 7. Status Pencapaian (`14/15` Tercapai, `1/15` Sebagian)

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `ent=680 role=220 eco=20 steps=420 stages=110 sc=64800` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `checked=64800 miss=0 self=0 hole=1 sens=ok` |
| `C04_ReferenceTrace` | `tercapai` | `trace_rows=468 steps=420` |
| `C05_ChannelLedger` | `tercapai` | `unbalanced=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=ok neg=ok eco_rules=20/20` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct_eco=20/20` |
| `C09_DeterminismParity` | `tercapai` | `worker_parity=true hash=b915ca37142c0f00` (2× full run identik) |
| `C10_OutputVolumes` | `tercapai` | `rows=64800 svgs=4370 max_b=1189 manifest=70361` |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=0 se_floor=1e-06` |
| `C13_CRNAndHypotheses` | `sebagian` | `sig=8/8 a=1(t=-14.9) b=1/1 c=1/0 d_neg=0(t=118.22)` |
| `C14_ArchiveAndSchema` | `tercapai` | `merge_scenarios=OK bundle_svgs=OK` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical=2420 total=2755 loop_allocs=0` |

---

## 8. Analisis Bagian `sebagian` (`C13`) & Deviasi

1. **`C13c_DynamicShareDisp` & `C13d_NegCtrlEmergency` (`sebagian`)**:
   - **Fakta**: Pada `C13c`, `POL_2_DynamicSpectrumShare` menaikkan utilisasi efektif (`c_eff = 1`), namun kenaikan `dispute_idx` tidak melewati `+0.002` pada `|t| >= 3.0` karena `POL_2` juga membawa `sir_boost_bp = 200` yang meredam komponen interferensi dari sengketa. Pada `C13d` (kontrol negatif rezim tenang `D0`), `POL_5_EmergencyPriority` menggeser `used_ratio` (`t = 118.22`) karena aturan khusus ekosistem `E05_PublicSafetyRadio` dan `E16_EmergencyRelief` di `xt_eval_eco_domain_rule` (`src/eco_rules.c`) masih memeriksa `policy_id == 5` secara langsung.
2. **Deviasi Trace**: `trace_all_014b.csv.gz` menyimpan `468` baris (`420` sampel langkah `0..419` skenario referensi + `48` baris sentinel) agar ringkas (`5.9 KB`).

---

## 9. Landasan Teori (26 Butir Terkait Implementasi Nyata)

1. **PRNG SplitMix64**: `xt_splitmix64_next` ([`src/rng.c`](../../projects/c/day014b_xietong_c/src/rng.c)) membangkitkan state awal 64-bit.
2. **PRNG xoshiro256++**: `xt_xoshiro256_init` & `xt_xoshiro256_next` ([`src/rng.c`](../../projects/c/day014b_xietong_c/src/rng.c)) untuk inisialisasi entitas deterministik.
3. **Derivasi Seed Skenario & Entitas**: `xt_derive_scenario_seed` & `xt_derive_entity_seed` ([`src/rng.c`](../../projects/c/day014b_xietong_c/src/rng.c)).
4. **Hash Pasangan & Replikat**: `xt_pair_noise_u64` ([`src/rng.c`](../../projects/c/day014b_xietong_c/src/rng.c)) memasukkan `rep_id` ke derau pasangan.
5. **Hashing FNV-1a 64-bit**: `xt_fnv1a_bytes` & `xt_hash_scenario_results` ([`src/rng.c`](../../projects/c/day014b_xietong_c/src/rng.c), [`src/scenarios.c`](../../projects/c/day014b_xietong_c/src/scenarios.c)).
6. **Popcount Portabel**: `xt_popcount64` ([`src/rng.c`](../../projects/c/day014b_xietong_c/src/rng.c)) menghitung bit aktif bitmap pasangan.
7. **Aritmetika Integer Aman**: `xt_add_i64` & `xt_mul_div_i64` ([`src/rng.c`](../../projects/c/day014b_xietong_c/src/rng.c)).
8. **Pelacakan Alokasi Hot-Loop**: `xt_hot_loop_alloc_count` ([`src/rng.c`](../../projects/c/day014b_xietong_c/src/rng.c)).
9. **Taksonomi 220 Peran Spektrum**: `xt_registry_init` & `xt_registry_audit` ([`src/registry.c`](../../projects/c/day014b_xietong_c/src/registry.c)).
10. **Aturan 20 Ekosistem Radio**: `xt_eval_eco_domain_rule` & `xt_verify_all_20_eco_rules` ([`src/eco_rules.c`](../../projects/c/day014b_xietong_c/src/eco_rules.c)).
11. **Konservasi Unit Kanal-Waktu**: `xt_ledger_is_balanced` & `xt_ledger_add` ([`src/model.c`](../../projects/c/day014b_xietong_c/src/model.c)).
12. **Kehilangan Guard-Band & Pelemahan**: `xt_evaluate_channel_transfer` ([`src/model.c`](../../projects/c/day014b_xietong_c/src/model.c)).
13. **Penolakan Interferensi SIR & Zona**: `xt_evaluate_channel_transfer` ([`src/model.c`](../../projects/c/day014b_xietong_c/src/model.c)).
14. **Pemakaian Primer & Berbagi Dinamis**: `xt_evaluate_channel_transfer` ([`src/model.c`](../../projects/c/day014b_xietong_c/src/model.c)).
15. **Fixture & Kontrol Negatif**: `xt_verify_model_fixtures_and_negatives` ([`src/model.c`](../../projects/c/day014b_xietong_c/src/model.c)).
16. **Tabel SoA & Cache Entitas**: `xt_pair_table_build` & `build_entity_cache` ([`src/pairs.c`](../../projects/c/day014b_xietong_c/src/pairs.c)).
17. **Audit Bitmap Cakupan Pasangan**: `xt_audit_bitmap_counts` ([`src/pairs.c`](../../projects/c/day014b_xietong_c/src/pairs.c)).
18. **Kontrol Negatif Tabel Berlubang**: `xt_test_holed_pair_negative_control` ([`src/pairs.c`](../../projects/c/day014b_xietong_c/src/pairs.c)).
19. **Uji Sensitivitas Pasangan-Entitas**: `xt_test_pair_entity_sensitivity` ([`src/pairs.c`](../../projects/c/day014b_xietong_c/src/pairs.c)).
20. **Koefisien Gini Spektrum**: `xt_compute_gini` ([`src/pairs.c`](../../projects/c/day014b_xietong_c/src/pairs.c)).
21. **Grid Faktorial 64.800 & POSIX Threads**: `xt_build_factorial_jobs` & `xt_run_factorial_workers` ([`src/scenarios.c`](../../projects/c/day014b_xietong_c/src/scenarios.c)).
22. **Common Random Numbers (CRN) & Hipotesis**: `xt_run_crn_sentinel_study` & `xt_run_locked_hypotheses` ([`src/scenarios.c`](../../projects/c/day014b_xietong_c/src/scenarios.c)).
23. **Uji-t Berpasangan, Cohen's d & Lantai SE**: `xt_stats_paired` ([`src/stats.c`](../../projects/c/day014b_xietong_c/src/stats.c)).
24. **Korelasi Peringkat Spearman**: `xt_stats_spearman_rho` ([`src/stats.c`](../../projects/c/day014b_xietong_c/src/stats.c)).
25. **Audit Kolom Konstan & Batas**: `xt_audit_all_scenarios` ([`src/audit.c`](../../projects/c/day014b_xietong_c/src/audit.c)).
26. **Validasi Skema, SVG XML & 110 Tahap**: `xt_run_full_validation` & `xt_run_all_110_stages` ([`src/validation.c`](../../projects/c/day014b_xietong_c/src/validation.c), [`src/stages.c`](../../projects/c/day014b_xietong_c/src/stages.c)).

---

## 10. Kesimpulan dan Batasan

Proyek `day014b` (*Xietong*) berhasil memodelkan federasi alokasi spektrum frekuensi dan kanal komunikasi sintetis pada skala `day011e` (`680` entitas, `220` peran, `20` ekosistem, `64.800` skenario, `461.720` pasangan/skenario) dengan runtime penuh `58,07 s` (`10` worker), determinisme penuh (`b915ca37142c0f00`), paritas worker & `-O0`/`-O2` (`b97481d1cfd13f28`), dan verifikasi arsip bit-per-bit (`14/15` `tercapai`, `1` `sebagian` pada `C13`).

---

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci (`247571396f664afd`): [`projects/c/day014b_xietong_c/SPEC.md`](../../projects/c/day014b_xietong_c/SPEC.md)
- Kode sumber & tes tunggal: [`projects/c/day014b_xietong_c/src/`](../../projects/c/day014b_xietong_c/src/), [`projects/c/day014b_xietong_c/tests/selftest.c`](../../projects/c/day014b_xietong_c/tests/selftest.c)
- Hasil terukur & arsip terverifikasi: [`outputs/day014b/results.json`](../../outputs/day014b/results.json), [`outputs/day014b/ecosystems.csv`](../../outputs/day014b/ecosystems.csv), [`outputs/day014b/audits.json`](../../outputs/day014b/audits.json), [`outputs/day014b/xietong_gallery.html`](../../outputs/day014b/xietong_gallery.html)
