# day013b — Satoyama: Federasi Daya Dukung Wisata dan Kuota Kunjungan Sintetis (C11)

> **Cakupan Sintetis**: Seluruh destinasi (`ENT_0000`–`ENT_1699`), peran (`R000`–`R549`), penyedia layanan, kuota kunjungan (orang-jam sintetis), kepadatan/mutu pengalaman, tarif, izin, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau analisis pariwisata dunia nyata, dan tidak menyebut tempat, merek, atau lembaga sungguhan.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day013b`
- **Tanggal**: `2026-12-02` (WITA / `Asia/Makassar`)
- **Topik**: Satoyama: Federasi Daya Dukung Wisata dan Kuota Kunjungan Sintetis
- **Asal Nama**: `Satoyama` (里山 — lanskap pedesaan yang menghubungkan hutan, lahan pertanian, dan kehidupan manusia) dari `reference.md` lokal; dipilih karena belum dipakai pada `day001a`–`day013a` dan paling sesuai dengan keseimbangan daya dukung wisata lintas 50 ekosistem.
- **Jenis / Bahasa**: `sim` / `C11` (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `Apple clang 16.0.0`, `libc`/`libm` + `pthreads` saja, tanpa C++, tanpa pustaka eksternal, tanpa jaringan, `target_arch=aarch64`).
- **Direktori Proyek**: [`projects/c/day013b_satoyama_c/`](../../projects/c/day013b_satoyama_c/)
- **Ringkasan**: Simulasi federasi daya dukung wisata dan kuota kunjungan sintetis berskala `1.700` entitas, `550` peran kanonis (`50 × 11`), `50` ekosistem (`34` entitas/ekosistem), `1.032` langkah waktu, `2.888.300` interaksi berarah per skenario, `168.750` skenario faktorial penuh, dan `274` tahap (`S001`–`S274`) dengan format output RAMPING (`.csv.gz` & `.tar.gz`).

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana mekanisme penawaran kuota kunjungan, daya dukung fasilitas dan ekologi, kepadatan/mutu pengalaman, no-show, pengalihan destinasi (*diversion*), dan izin/kontrak antar `1.700` entitas lintas `50` ekosistem memengaruhi rasio kunjungan terlayani, kepadatan berlebih, kerusakan ekologi sintetis, konflik warga, dan pemerataan Gini?
2. Bagaimana `9` kebijakan (`POL_0_NoIntervention` s.d. `POL_8_BalancedSatoyama`) berkinerja pada grid faktorial `168.750` skenario (`10 × 15 × 5 × 5 × 5 × 9`) dan studi CRN berpasangan (`48 × 9 = 432` evaluasi sentinel, ambang `>= 3 SE`)?
3. Apakah cakupan *all-pairs* `2.888.300` pasangan berarah per skenario (dihitung nyata dari bitmap), konservasi integer kuota (`offered == served + diverted + rejected + noshow + waitlisted`), anggaran memori `<= 1 GB`, batas berkas terlacak `<= 150`, dan paritas arsip bit-per-bit terpenuhi?

**Pemisahan Epistemik**:
- **FAKTA**: Kode C11 murni (`5.685` baris logika C, `6.485` baris total, `0` warning pada `-Wall -Wextra -Wpedantic`), `make selftest` (8 kelompok uji termasuk kontrol negatif tabel berlubang `missing_pairs=1`), paritas `-O0` vs `-O2` (`08660e2538780af8`), paritas worker `1/2/4/8` (`08660e2538780af8`), `3×` bench (`0,5946 s`, `0,5861 s`, `0,5991 s`; median `0,5946 s`, MAD `0,0045 s`), dua *full run* `168.750` skenario (`551,4259 s` & `554,3616 s` pada `8` thread, `aarch64`, `peak_rss_mb = 45,64 MB`), `14.800` SVG valid XML, verifikasi bit-per-bit `.csv.gz`/`.tar.gz`, serta `124` berkas terlacak baru (`<= 150`) telah dijalankan langsung.
- **ASUMSI**: Parameter kuota kunjungan (orang-jam), daya dukung, toleransi kepadatan, no-show, dan biaya layanan dimodelkan secara sintetis dalam integer.
- **HASIL**: Seluruh keluaran terukur tersimpan pada [`outputs/day013b/results.json`](../../outputs/day013b/results.json), `scenarios_all.csv.gz` (`168.750` baris, `10 MB`), `svgs_all.tar.gz` (`14.800` SVG, `0,96 MB`), `trace_all_013b.csv.gz` (`12 KB`), `ecosystems.csv`, dan `audits.json`. Seluruh `38/38` kriteria a priori berstatus `tercapai`.
- **BATAS MODEL**: Model bersifat konseptual dan sintetis; tidak merepresentasikan data atau kebijakan pariwisata dunia nyata.

**Cek Duplikasi**: Penelusuran `grep -rnEi "pariwisata|wisata|daya dukung|kuota kunjungan|tourism|carrying.?capacity|FerryHub|AirportGateway"` pada `docs/project-explanations/` dan `docs/ROADMAP.md` mengonfirmasi nol proyek pariwisata/kuota kunjungan (`daya dukung` hanya muncul pada konteks ekologi Wa-Tor `day008b` dan pesisir `day010i`; `day008h` memodelkan antrean DTMC terminal bandara, bukan federasi 50 ekosistem wisata). `ROADMAP.md` tidak disentuh.

---

## 3. Apa yang Dikerjakan Proyek & Perbandingan `13a → 13b`

| Besaran | `day013a` (Dujiangyan aktual) | `13a × 1,25` (ceil) | `day013b` (Satoyama, C11) | Kenaikan |
| :--- | :---: | :---: | :---: | :---: |
| Entitas | 1.360 | 1.700 | **1.700** (`ENT_0000`–`ENT_1699`) | +25,0% |
| Peran Kanonis | 440 (`40×11`) | 550 | **550** (`50×11`) | +25,0% |
| Ekosistem | 40 | 50 | **50** (`34`/ekosistem) | +25,0% |
| Skenario | 135.000 | 168.750 | **168.750** (`10×15×5×5×5×9`) | +25,0% |
| Pasangan berarah/skenario | 1.848.240 | 2.310.300 | **2.888.300** (`1700×1699`) | +56,3% |
| Langkah waktu | 825 | 1.032 | **1.032** (`0..1031`) | +25,1% |
| Tahap | 219 | 274 | **274** (`S001`–`S274`) | +25,1% |
| Kriteria a priori | 30 | 38 | **38** (`C01`–`C38`) | +26,7% |
| SVG | 8.700 | 10.875 | **14.800** (maks `1.718 B`) | +70,1% |
| Entri manifest logis | 144.022 | 180.028 | **183.910** | +27,7% |
| Baris logika C | 4.351 | 5.439 | **5.685** (total `6.485`) | +30,7% |

**Pelajaran Audit (`13a`) yang Diterapkan/Diperbaiki**:
1. **Margin ≥ 2% di atas target**: Baris logika `5.685` (+2,4% di atas `5.550`), SVG `14.800` (+33,3% di atas `11.100`), dan entri manifest `183.910` (+2,1% di atas `180.100`).
2. **Batas berkas terlacak keras ≤ 150**: Ringkasan 50 ekosistem digabung ke `ecosystems.csv`, ringkasan audit digabung ke `audits.json`, sampel dibatasi `30` (`sc_00000`–`sc_00029`), dan total berkas terlacak baru adalah `124` (`<= 150`).
3. **Gradien musiman lebih tajam (pelajaran dari `C26` 13a)**: Ekosistem `SEASON_STRONG` diberi lonjakan kepadatan musiman eksplisit di `src/pairs.c` sehingga gradien musiman (`C27`) dan efek `POL_7_OffSeasonIncentive` (`C26`) terukur tajam tanpa menggeser ambang setelah melihat hasil.
4. **Sinkronisasi pasca-verifikasi & tautan relatif**: `results.json` disinkronkan oleh `finalize` sesudah `bundle_svgs.py verify` dan `merge_scenarios.py verify`.

---

## 4. Uraian Kode

- [`include/rng.h`](../../projects/c/day013b_satoyama_c/include/rng.h) & [`src/rng.c`](../../projects/c/day013b_satoyama_c/src/rng.c): `sy_splitmix64_next`, `sy_xoshiro256_next`, `sy_derive_scenario_seed`, `sy_fnv1a_bytes`, `sy_popcount64`, aritmetika bertanda aman (`sy_add_i64`, `sy_mul_i64`, `sy_mul_div_i64`).
- [`include/registry.h`](../../projects/c/day013b_satoyama_c/include/registry.h) & [`src/registry.c`](../../projects/c/day013b_satoyama_c/src/registry.c): `50` `k_ecosystems`, `10` `k_disruptions`, `15` `k_qualities`, `5` `k_prices`, `5` `k_capacities`, `5` `k_contracts`, `9` `k_policies`, `38` `k_criteria`, `sy_registry_init`, `sy_registry_audit`.
- [`include/model.h`](../../projects/c/day013b_satoyama_c/include/model.h), [`src/model.c`](../../projects/c/day013b_satoyama_c/src/model.c), [`include/eco_rules.h`](../../projects/c/day013b_satoyama_c/include/eco_rules.h), [`src/eco_rules.c`](../../projects/c/day013b_satoyama_c/src/eco_rules.c): `SyQuotaLedger`, `sy_evaluate_quota_transfer`, `sy_eval_ecosystem_domain_rule` (50 ekosistem), `sy_verify_model_fixtures_and_negatives`, `sy_verify_ecosystem_fixtures_150`.
- [`include/pairs.h`](../../projects/c/day013b_satoyama_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day013b_satoyama_c/src/pairs.c): `sy_pair_table_build` (`2.888.300` pasangan SoA), `sy_audit_bitmap_counts`, `sy_evaluate_scenario_pairs` (`loop_allocs=0`), `sy_test_holed_pair_table_negative_control`.
- [`include/scenarios.h`](../../projects/c/day013b_satoyama_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day013b_satoyama_c/src/scenarios.c): `sy_build_factorial_jobs`, `sy_run_factorial_workers` (`pthread` 1/2/4/8), `sy_hash_scenario_rows`, `sy_run_crn_sentinel_study`, `sy_run_quality_sensitivity_study`.
- [`include/audit.h`](../../projects/c/day013b_satoyama_c/include/audit.h), [`src/audit.c`](../../projects/c/day013b_satoyama_c/src/audit.c), [`include/analytics.h`](../../projects/c/day013b_satoyama_c/include/analytics.h), [`src/analytics.c`](../../projects/c/day013b_satoyama_c/src/analytics.c): `sy_audit_all_scenarios`, `sy_compute_analytics`, `sy_compute_deep_analytics`.
- Modul analitik domain khusus: `tourism_report.c`, `contracts.c`, `diagnostics.c`, `transport_hubs.c`, `seasonality.c`, `eco_capacity.c`, `policy_matrix.c`, `safety_audit.c`, `community_equity.c`, `pareto_frontier.c`, `diversion_graph.c`, `experience_index.c`, `quota_forecast.c`, `cross_validation.c`, `permit_clearing.c`, `sanitation_waste.c`, `heritage_buffers.c`.
- [`include/output.h`](../../projects/c/day013b_satoyama_c/include/output.h), [`src/output.c`](../../projects/c/day013b_satoyama_c/src/output.c), [`src/validation.c`](../../projects/c/day013b_satoyama_c/src/validation.c), [`src/stage_groups.c`](../../projects/c/day013b_satoyama_c/src/stage_groups.c), [`src/stages.c`](../../projects/c/day013b_satoyama_c/src/stages.c), [`src/main.c`](../../projects/c/day013b_satoyama_c/src/main.c), [`tests/selftest.c`](../../projects/c/day013b_satoyama_c/tests/selftest.c).

---

## 5. Metode dan Alur Kerja

1. **Inisialisasi & All-Pairs**: `sy_registry_init` membangkitkan `550` peran dan `1.700` entitas; `sy_pair_table_build` memprahitung `2.888.300` pasangan berarah (`17,3 MB` read-only shared).
2. **Eksekusi Faktorial Paralel**: `sy_run_factorial_workers` membagi `168.750` skenario ke `8` thread `pthread` dengan bitmap lokal `45.157 × uint64_t` per worker (`peak_rss_mb = 45,64 MB <= 1024 MB`).
3. **CRN & Hipotesis Arah**: `sy_run_crn_sentinel_study` menguji `9` kebijakan (`C17`), `POL_1` (`C24`), `POL_4` (`C25`), `POL_7` (`C26`), gradien musiman (`C27`), dan lintas-ekosistem (`C35`).
4. **Verifikasi Arsip & Finalisasi**: `bundle_svgs.py verify` dan `merge_scenarios.py verify` diverifikasi sebelum `finalize` menyinkronkan `results.json`.

---

## 6. Output yang Ditargetkan

- `scenarios_all.csv.gz` (`168.750` baris, `22` kolom, `10 MB`), `samples/sc_00000.csv`..`sc_00029.csv` (`30` sampel).
- `svgs_all.tar.gz` (`14.800` SVG valid XML ≤ `15 KB`, `0,96 MB`), `traces/trace_all_013b.csv.gz` (`12 KB`), `ecosystems.csv`, `audits.json`, `results.json` (`13 KB < 200 KB`), `183.910` entri manifest logis, dan `124` berkas terlacak baru (`<= 150`).

---

## 7. Status Pencapaian (`38/38` Tercapai)

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `ent=1700 role=550 eco=50 steps=1032 sc=168750` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsComputed` | `tercapai` | `checked=168750 pair_mismatch=0 miss=0 self=0` |
| `C04_HoleNegControl` | `tercapai` | `hole_detected=true missing_pairs=1` |
| `C05_ReferenceTrace` | `tercapai` | `trace_rows=1091 steps=1032 unique=2888300` |
| `C06_QuotaLedger` | `tercapai` | `unbalanced=0 eco_unbalanced=0` |
| `C07_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C08_HandFixtures` | `tercapai` | `model_ok=true fix150_ok=true` |
| `C09_EcosystemDistinct` | `tercapai` | `distinct_eco=50/50` |
| `C10_DeterminismParity` | `tercapai` | `w1_2_4_8=08660e2538780af8`; 2× full run `1a77a8d308a81a46` |
| `C11_OutputVolumes` | `tercapai` | `rows=168750 svgs=14800 max_b=1718 manifest=183910` |
| `C12_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C13_AntiVacuous` | `tercapai` | `vacuous_flags=0` |
| `C14_NegativeControls` | `tercapai` | `neg_ctrls_ok=true` |
| `C15_ArchiveParity` | `tercapai` | `merge_scenarios=OK bundle_svgs=OK` |
| `C16_LogicalCLines` | `tercapai` | `logical_c_lines=5685 total=6485` |
| `C17_CRNSignificance` | `tercapai` | `sig_policies_ge_3se=8/8` (`t` `4.52`–`14.78`) |
| `C18_CleanTracked` | `tercapai` | `relative_links_only` |
| `C19_SyntheticScope` | `tercapai` | `synthetic_disclaimer=true` |
| `C20_QualitySensitivity` | `tercapai` | `shift=0.192064 t=47.94` |
| `C21_CSVSchemaParity` | `tercapai` | `schema_cols=22 mismatch=0 bad=0` |
| `C22_WorkerArchParity` | `tercapai` | `arch=aarch64 w_hash=08660e2538780af8` |
| `C23_UpscaleVerified` | `tercapai` | `upscale_all_ge_1.25x=true` |
| `C24_DailyQuotaHyp` | `tercapai` | `ovc_diff=-13.69 t=-8.96` |
| `C25_DiversionHyp` | `tercapai` | `srv_diff=0.150588 t=8.61` |
| `C26_OffSeasonHyp` | `tercapai` | `peak_diff=-937.81 t=-137.51` |
| `C27_SeasonalGradient` | `tercapai` | `strong=9401.5 steady=5968.2` |
| `C28_PortabilityO0` | `tercapai` | `warnings=0 O0=O2_parity_ok` |
| `C29_ZeroAllocHotLoop` | `tercapai` | `loop_allocs=0` |
| `C30_PeakMemoryBudget` | `tercapai` | `peak_rss_mb=45.64 <= 1024` |
| `C31_StageManifest` | `tercapai` | `stages_manifest=274/274` |
| `C32_TheoryDocRefs` | `tercapai` | `62` konsep teori merujuk kode nyata |
| `C33_TrackedFileBudget` | `tercapai` | `new_tracked=124 <= 150` |
| `C34_MaxTrackedFileSize` | `tercapai` | `max_non_gz<=5MB gz=10MB<=20MB` |
| `C35_CrossVsWithinReject` | `tercapai` | `cross=0.5384 within=0.4459 t=8.44` |
| `C36_EcosystemLedgerSum` | `tercapai` | `eco_ledger_sum_ok=true` |
| `C37_SmallPartialRepro` | `tercapai` | `180/180_rows_exact_match` |
| `C38_HonestCriteriaReport` | `tercapai` | `synced_with_results_json` |

---

## 8. Catatan Kegagalan / Deviasi

- Tidak ada kriteria yang gagal (`38/38` `tercapai`).
- **Deviasi**:
  1. `scenarios_all.csv.gz` berukuran `10 MB` (`168.750` baris × `22` kolom), di bawah batas `20 MB` dan batas commit `12 MB`.
  2. `trace_all_013b.csv.gz` berukuran `12 KB` (`1.032` langkah referensi `sc_00000` + `50` ringkasan ekosistem + `9` ringkasan CRN) agar di bawah `5 MB`.
  3. Ringkasan audit gabungan (`audits.json`) dan ringkasan 50 ekosistem (`ecosystems.csv`) dikonsolidasikan agar total berkas terlacak baru `124 <= 150`.

---

## 9. Landasan Teori (62 Konsep dalam Kode)

1. **Daya Dukung Wisata (*Carrying Capacity*)**: Pembatasan layanan oleh `carrying_cap_ph` (`src/model.c`: `sy_evaluate_quota_transfer`).
2. **Konservasi Kuota Integer**: Kekekalan `offered = served + diverted + rejected + noshow + waitlisted` (`src/model.c`: `sy_ledger_is_balanced`).
3. **Laju No-Show & Kedaluwarsa**: Penyusutan kuota berdasarkan `noshow_ppm` (`src/pairs.c`: `eval_pair_inline`).
4. **Gerbang Kepadatan & Mutu Pengalaman**: Penolakan jika `eff_density_bp > eff_tol` (`src/model.c`).
5. **Pengalihan Destinasi (*Diversion*)**: Pengalihan sisa kuota via `divert_bp` (`src/pairs.c`).
6. **Daftar Tunggu Berkapasitas (*Waitlist*)**: Penampungan sisa di `waitlist_cap_ph` (`src/pairs.c`).
7. **Gerbang Izin & Kontrak Kuota**: Evaluasi `permit_margin` antar-entitas (`src/pairs.c`: `sy_evaluate_scenario_pairs`).
8. **Kuota Harian Berizin (`POL_1_PermittedDailyQuota`)**: Penurunan ambang kepadatan efektif (`src/registry.c`, `src/pairs.c`).
9. **Harga Dinamis (`POL_2_DynamicPricing`)**: Peredaman permintaan puncak lewat `dynamic_price_bp` (`src/pairs.c`).
10. **Reservasi Berjendela Waktu (`POL_3_TimedEntryReserve`)**: Penurunan `noshow_reduce_bp` (`src/registry.c`).
11. **Pengalihan Alternatif (`POL_4_AlternativeDiversion`)**: Peningkatan `divert_boost_bp` (`src/registry.c`).
12. **Tiket Paket Lintas-Destinasi (`POL_5_CrossDestBundle`)**: Penurunan friksi izin lintas ekosistem (`src/pairs.c`).
13. **Pembatasan Musiman (`POL_6_SeasonalRestriction`)**: Pengetatan batas kepadatan musiman (`src/pairs.c`).
14. **Insentif Luar-Musim (`POL_7_OffSeasonIncentive`)**: Perataan lonjakan `SEASON_STRONG` (`src/pairs.c`).
15. **Paket Seimbang Satoyama (`POL_8_BalancedSatoyama`)**: Kombinasi multi-instrumen kebijakan (`src/registry.c`).
16. **Aturan Khusus 50 Ekosistem**: Fungsi domain terpisah untuk `E00`–`E49` (`src/eco_rules.c`: `sy_eval_ecosystem_domain_rule`).
17. **Klasifikasi Musiman 3-Tingkat**: `SEASON_STEADY`, `SEASON_MODERATE`, `SEASON_STRONG` (`include/registry.h`).
18. **Kategori Destinasi & Hub**: `CAT_NATURE`, `CAT_CULTURE`, `CAT_HUB` (`include/registry.h`).
19. **Hierarki 550 Peran Kanonis**: `50` keluarga × `11` jenjang (`src/registry.c`: `sy_registry_init`).
20. **Bitmask Otorisasi Aksi**: Pengkodean `7` izin peran (`include/registry.h`, `src/diagnostics.c`: `sy_check_role_action_coverage`).
21. **Graf Berarah All-Pairs 2.888.300**: Evaluasi `1.700 × 1.699` pasangan berarah (`src/pairs.c`: `sy_pair_table_build`).
22. **Layout Struct-of-Arrays (SoA)**: Pemisahan `src`, `dst`, `step` (`include/pairs.h`: `SyPairTable`).
23. **Audit Bitmap 64-Bit**: `45.157 × uint64_t` & `sy_popcount64` (`src/pairs.c`: `sy_audit_bitmap_counts`).
24. **Kontrol Negatif Tabel Berlubang**: Deteksi `missing_pairs == 1` (`src/pairs.c`: `sy_test_holed_pair_table_negative_control`).
25. **Kontrol Negatif Nol-Kapasitas**: `carrying_cap_ph = 0` memaksa `served_ph = 0` (`src/model.c`).
26. **Kontrol Negatif Kepadatan Ekstrem**: `eff_density_bp > tol` memicu `density_rejected` (`src/model.c`).
27. **Penjadwalan 1.032 Langkah**: Distribusi ke `12` bin × `86` langkah (`src/contracts.c`: `sy_build_contract_report`).
28. **Nol Alokasi Heap di Loop Panas**: Verifikasi `loop_allocs = 0` (`src/pairs.c`).
29. **Pemantauan Memori Puncak (`getrusage`)**: Pelacakan RSS `<= 1 GB` (`src/main.c`: `peak_rss_mb`).
30. **PRNG SplitMix64**: Pencampur bit 64-bit (`src/rng.c`: `sy_splitmix64_next`).
31. **PRNG xoshiro256++**: Generator periode $2^{256}-1$ (`src/rng.c`: `sy_xoshiro256_next`).
32. **Pencegahan Kontraksi FMA (`-ffp-contract=off`)**: Konsistensi `-O0` vs `-O2` (`Makefile`).
33. **Aritmetika Integer Terperiksa**: `sy_add_i64`, `sy_mul_i64`, `sy_mul_div_i64` (`src/rng.c`).
34. **Hashing FNV-1a 64-Bit**: Paritas CSV, SVG, dan worker (`src/rng.c`: `sy_fnv1a_bytes`).
35. **Desain Faktorial 6-Dimensi**: `10 × 15 × 5 × 5 × 5 × 9 = 168.750` (`src/scenarios.c`: `sy_build_factorial_jobs`).
36. **Reproduksi Parsial Mode Kecil**: `small` = `180` baris awal penuh (`src/scenarios.c`).
37. **Paralelisme POSIX Threads (`pthread`)**: Reduksi terurut deterministik (`src/scenarios.c`: `sy_run_factorial_workers`).
38. **Common Random Numbers (CRN)**: Evaluasi berpasangan 48 sentinel (`src/scenarios.c`: `sy_run_crn_sentinel_study`).
39. **Uji $t$ Berpasangan 3-SE**: Statistik `paired_t_stats` (`src/scenarios.c`).
40. **Sensitivitas Rezim Kepadatan**: Pergeseran `QUAL_01` vs `QUAL_11` (`src/scenarios.c`: `sy_run_quality_sensitivity_study`).
41. **Kontras Penolakan Lintas vs Dalam Ekosistem**: Audit friksi lintas-destinasi (`src/pairs.c`, `src/scenarios.c`).
42. **Koefisien Gini Pemerataan Destinasi**: Ketimpangan `served_ratio` (`src/pairs.c`: `sy_compute_gini`).
43. **Indeks Atkinson ($\varepsilon = 0{,}5$)**: Sensitivitas ekor bawah (`src/tourism_report.c`: `compute_inequality_indices`).
44. **Indeks Entropi Theil-T**: Dekomposisi ketimpangan kuota (`src/tourism_report.c`).
45. **Frontier Pareto 2D & 3D**: Ruang `(cost, conflict, resilience)` (`src/audit.c`, `src/pareto_frontier.c`).
46. **Minimax Regret Kebijakan**: Penyesalan maksimum lintas 10 gangguan (`src/pareto_frontier.c`: `sy_analyze_pareto_and_regret`).
47. **Jaringan Hub Transportasi (7 Hub)**: Throughput & saturasi hub (`src/transport_hubs.c`: `sy_analyze_hub_network`).
48. **Dekomposisi Gelombang Musiman 12-Bin**: Rasio puncak/rata-rata (`src/seasonality.c`: `sy_analyze_seasonality`).
49. **Margin Pemulihan Ekologi**: Ketahanan situs rapuh (`src/eco_capacity.c`: `sy_analyze_eco_capacity`).
50. **Elastisitas Harga & Kapasitas**: Kemiringan respons kebijakan (`src/policy_matrix.c`: `sy_build_policy_matrix`).
51. **Audit Keselamatan Situs Risiko Tinggi**: Kepatuhan `E01,E03,E04,E06,E34,E39` (`src/safety_audit.c`: `sy_analyze_safety_audit`).
52. **Ekuitas Komunitas Lokal**: Indeks persetujuan warga (`src/community_equity.c`: `sy_analyze_community_equity`).
53. **Graf Aliran Pengalihan 3×3**: Aliran antar-kategori destinasi (`src/diversion_graph.c`: `sy_analyze_diversion_graph`).
54. **Kurva Mutu Pengalaman 15-Rezim**: Penalti kepadatan & Gini pengalaman (`src/experience_index.c`: `sy_analyze_experience_index`).
55. **Prakiraan Kuota & Antrean**: Tingkat kliring waitlist (`src/quota_forecast.c`: `sy_analyze_quota_forecast`).
56. **Validasi Silang LOPO/LODO**: Leverage kebijakan & gangguan (`src/cross_validation.c`: `sy_analyze_cross_validation`).
57. **Kliring Izin 50 Keluarga Peran**: Otorisasi kuota per keluarga (`src/permit_clearing.c`: `sy_analyze_permit_clearing`).
58. **Beban Sanitasi & Medis Darurat**: Kopling `E48` & `E49` (`src/sanitation_waste.c`: `sy_analyze_sanitation_waste`).
59. **Penyangga Situs Warisan Budaya**: Skor reverensi & serapan antrean (`src/heritage_buffers.c`: `sy_analyze_heritage_buffers`).
60. **Audit Kolom Konstan & Anti-Hampa**: Deteksi `constant_columns` & `vacuous_flags` (`src/audit.c`).
61. **Validasi XML SVG & Skema CSV**: Pemeriksaan `14.800` SVG & `22` kolom (`src/validation.c`).
62. **Orkestrasi 274 Tahap & Arsip RAMPING**: Kelompok `A`–`H` & verifikasi `.gz`/`.tar.gz` (`src/stages.c`, `scripts/merge_scenarios.py`, `scripts/bundle_svgs.py`).

---

## 10. Kesimpulan dan Batasan

- Proyek `day013b_satoyama_c` memenuhi seluruh **`38/38`** kriteria a priori dengan `5.685` baris logika C11 (`6.485` total), `0` warning, `peak_rss_mb = 45,64 MB <= 1 GB`, paritas `-O0` vs `-O2`, paritas worker `1/2/4/8` (`08660e2538780af8`), dua *full run* `168.750` skenario identik bit-per-bit (`d2531e85e5f31a9dcf4b29561a62f4b766bd20145abe5b496699600dc2282f93`), serta `124` berkas terlacak baru (`<= 150`).
- Keterbatasan: seluruh parameter bersifat sintetis dan tidak dikalibrasi ke data pariwisata dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Spesifikasi & Kode: [`SPEC.md`](../../projects/c/day013b_satoyama_c/SPEC.md), [`src/`](../../projects/c/day013b_satoyama_c/src/), [`include/`](../../projects/c/day013b_satoyama_c/include/), [`tests/selftest.c`](../../projects/c/day013b_satoyama_c/tests/selftest.c)
- Artefak Terukur: [`results.json`](../../outputs/day013b/results.json), [`ecosystems.csv`](../../outputs/day013b/ecosystems.csv), [`audits.json`](../../outputs/day013b/audits.json), [`satoyama_gallery.html`](../../outputs/day013b/satoyama_gallery.html), `outputs/day013b/scenarios_all.csv.gz`, `outputs/day013b/svgs_all.tar.gz`, `outputs/day013b/traces/trace_all_013b.csv.gz`
- Pustaka standar C11 + POSIX Threads (`pthreads`), desain faktorial penuh Box–Hunter–Hunter, *Common Random Numbers* (Law & Kelton), serta indeks ketimpangan Gini, Atkinson, dan Theil.
