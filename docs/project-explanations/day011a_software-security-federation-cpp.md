# Hari 011a — Federasi Respons Insiden Keamanan Perangkat Lunak Sintetis (C++20, 64 Tahap)

**Implementasi C++20 murni (standard library saja)**:
- Proyek C++20: [proyek C++20](../../projects/cpp/day011a_software_security_federation_cpp/README.md) & [spesifikasi 78 peran](../../projects/cpp/day011a_software_security_federation_cpp/SPEC.md)
- Keluaran kanonis: [results.json](../../outputs/day011a/results.json), [galeri SVG](../../outputs/day011a/atlas_index.html), [manifest 20.480 skenario](../../outputs/day011a/large_s48_all_20480.csv)

> **Catatan Ruang Lingkup**: Seluruh ekosistem, entitas, paket, kerentanan, protokol, dan benchmark dalam proyek ini bersifat **100% sintetis** untuk eksperimen simulasi rantai pasok perangkat lunak. Proyek ini tidak membuat klaim keamanan untuk proyek atau organisasi nyata.

---

## 1. Identitas dan Ringkasan Proyek

**FAKTA**:
- **ID Progress**: `day011a` (`day: 11`, `session: "a"`, `topic_no: null`, `type: "sim"`, `language: "cpp"`).
- **Tanggal**: `2026-11-30` (Asia/Makassar / WITA).
- **Bahasa & Toolchain**: C++20 murni (`clang++ 16.0.0`, `-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wpedantic -Werror`, `-lpthread`), tanpa dependensi eksternal.
- **Skala Utama**: `256` entitas (`ENT_000`–`ENT_255`), `78` peran kanonis (`RL00`–`RL77` dalam `13` kelompok × `6` peran), `7` ekosistem perangkat lunak sintetis (`E0`–`E6`), `144` langkah waktu, `65.280` interaksi berarah *all-pairs* per skenario, `20.480` skenario faktorial, dan ensemble CRN `32 × 128 × 8 = 32.768` evaluasi.

---

## 2. Masalah dan Tujuan

**Pertanyaan Utama**: Bagaimana kebijakan disclosure, karantina registri, verifikasi build/provenance, pembatasan dependency, prioritas patch berbasis reachability, dan rollout terpadu memengaruhi durasi paparan produksi, waktu ketersediaan patch, artefak tertahan, pencabutan image, dan downtime layanan di tujuh subsistem rantai pasok perangkat lunak sintetis?

**Tujuan**:
1. Memodelkan **7 ekosistem perangkat lunak sintetis** (`Source Forge`, `Registry Index`, `Build Foundry`, `Dependency Graph`, `Image Harbor`, `Disclosure Sentinel`, `Production Frontline`) dengan benchmark dan metrik khusus masing-masing.
2. Menyusun **78 peran kanonis** (`13 × 6`) dan **256 entitas** (`37×4 + 36×3`) dengan jaminan setiap peran dipakai minimal satu entitas.
3. Memastikan **65.280 interaksi berarah** (`256 × 255`, `missing_pairs = 0`, `self_pairs = 0`) diproses nyata di dalam loop `144` langkah pada setiap skenario full run.
4. Mengeksekusi grid faktorial `20.480` skenario dan ensemble CRN `32 × 128 × 8` secara deterministik lintas jumlah worker (`1/2/4`).

---

## 3. Apa yang Dikerjakan Proyek

Simulator menerima definisi registry peran/entitas, graf dependency `256` simpul, dan grid parameter faktorial (`8` kelas kerentanan × `5` tingkat dampak × `4` kebijakan disclosure × `4` kapasitas patch × `4` rezim interoperabilitas × `8` profil keterlambatan respons = `20.480` skenario). Untuk setiap skenario, simulator menjalankan `144` langkah waktu, menyebarkan kerentanan melalui graf dependency, memicu respons tiap ekosistem, memproses seluruh `65.280` interaksi berarah melalui protokol digest/attestation/compat/patch/quarantine/rollout, lalu menulis `20.480` CSV skenario, `33` trace sentinel & referensi all-pairs, `1.537` grafik SVG, galeri HTML statis, dan `results.json`.

---

## 4. Uraian Kode (Modul, Fungsi, dan Struktur)

| Berkas | Fungsi / Struktur Utama | Tanggung Jawab |
| :--- | :--- | :--- |
| `src/config.hpp`, `src/config.cpp` | `ecosystem_specs()`, `vuln_class_specs()`, `policy_specs()` | Konstanta `256`/`78`/`7`/`144`/`65280`/`20480` serta tabel 7 ekosistem, 8 kelas kerentanan, dan 8 kebijakan. |
| `src/rng.hpp`, `src/rng.cpp` | `SplitMix64`, `fnv1a_bytes()`, `fp_mul()`, `fp_div()`, `fmt_fp4()` | PRNG deterministik, hashing FNV-1a 64-bit, dan aritmetika *fixed-point* `FP_SCALE = 10000`. |
| `src/registry.hpp`, `src/registry.cpp`, `src/entity_catalog.cpp` | `canonical_registry()`, `Registry::validate()`, `entity_catalog_256()` | Registry 78 peran (`RL00`–`RL77`) dan 256 entitas (`ENT_000`–`ENT_255`) dengan spesialisasi dan bobot peran. |
| `src/dep_graph.hpp`, `src/dep_graph.cpp` | `canonical_dep_graph()`, `DepGraph::audit()` | Graf dependency berarah 256 simpul, sisi lintas ekosistem, dan jangkauan transitif BFS. |
| `src/interaction.hpp`, `src/interaction.cpp`, `src/role_interaction_rules.cpp` | `PairCoverageBitmap`, `apply_directed_interaction()`, `lookup_role_group_rule()` | Bitmap audit `8 KB` (`65.280` pasangan), protokol 6 tipe interaksi, dan pembaruan state penerima. |
| `src/protocol_codec.hpp`, `src/protocol_codec.cpp` | `encode_protocol_packet()`, `verify_protocol_packet()` | Enkode/verifikasi paket protokol interaksi dengan checksum FNV-1a. |
| `src/model.hpp`, `src/model.cpp` | `simulate_scenario()` | Mesin simulasi `144` langkah waktu, propagasi transitif, respons 7 ekosistem, dan partisi interaksi all-pairs. |
| `src/scenario.hpp`, `src/scenario.cpp` | `build_factorial_jobs()`, `run_factorial()`, `run_crn_ensemble()` | Generator `20.480` skenario, eksekusi paralel partisi tetap, 32 sentinel, dan CRN `32×128×8`. |
| `src/eco_analytics.cpp`, `src/ecosystem_fixtures.cpp` | `compute_ecosystem_benchmarks()`, `run_ecosystem_fixtures()` | Benchmark khusus 7 ekosistem, trade-off kebijakan×ekosistem, dan fixture kontrol SLA. |
| `src/policy_engine.cpp`, `src/vuln_profiles.cpp`, `src/crn_analysis.cpp` | `summarize_policies()`, `summarize_vuln_classes()`, `compute_global_crn_contrasts()` | Audit efisiensi & dominasi Pareto 8 kebijakan, profil 8 kelas kerentanan, dan kontras CRN berpasangan. |
| `src/role_matrix.cpp`, `src/entity_diagnostics.cpp`, `src/incident_timeline.cpp` | `build_role_group_eco_matrix()`, `compute_entity_risk_summary()`, `build_sentinel_timelines()` | Matriks `13×7` kelompok peran×ekosistem, profil risiko entitas, dan kronologi 32 sentinel. |
| `src/recovery_planner.cpp`, `src/telemetry_monitor.cpp`, `src/advisory_feed.cpp`, `src/provenance_log.cpp` | `plan_cross_ecosystem_recovery()`, `compute_lag_telemetry_buckets()`, `generate_advisory_feed()`, `build_provenance_attestations()` | Rencana gelombang pemulihan 7 ekosistem, telemetri lag, feed advisori sintetis, dan log atestasi provenance. |
| `src/svg.cpp`, `src/svg_advanced.cpp`, `src/io.cpp` | `render_bar_svg()`, `render_line_svg()`, `render_matrix_svg()`, `render_forest_svg()`, `RunContext` | Generator SVG (`<= 15 KB`), penulis CSV/HTML/`results.json`, dan penghitung baris efektif. |
| `src/audit_verifier.cpp`, `src/stage_validators.cpp`, `src/selftest.cpp` | `audit_output_directory()`, `verify_all_stage_invariants()`, `run_selftest()` | Audit pasca-run (XML, ukuran, tautan galeri, non-konstansi ekosistem) dan invarian 64 tahap. |
| `src/stages_ad.cpp`, `src/stages_eg.cpp`, `src/main.cpp` | `run_stages_ad()`, `run_stages_eg()`, `main()` | Orkestrasi 64 tahap (`S01`–`S64`) dan antarmuka CLI (`selftest`, `lines`, `workers`, `run`, `bench`). |

---

## 5. Metode dan Alur Kerja

1. **Inisialisasi & Selftest (`S01`–`S08`)**: Validasi `78` peran (semua terpakai), `256` entitas (`37×4 + 36×3`), `7` ekosistem, vektor RNG `SplitMix64`, serta kontrol nol kerentanan (`V0_ZERO_CONTROL`: paparan `0.0000`, downtime `0.0000`, `65.280` pasangan tetap diproses).
2. **Graf Dependency & Interaksi All-Pairs (`S09`–`S28`)**: Di dalam setiap skenario, `65.280` pasangan berarah `(i → j, i ≠ j)` dipartisi deterministik ke `144` langkah waktu (`pair_idx % 144 == t`). Setiap interaksi memanggil `apply_directed_interaction()`, memperbarui `advisory_awareness_fp`, `attestation_trust_fp`, `compat_score_fp`, `patch_signal_fp`, atau `quarantine_pressure_fp` penerima serta menandai bit di `PairCoverageBitmap` (`8 KB`).
3. **Propagasi, Kebijakan & Grid (`S29`–`S48`)**: Menjalankan `20.480` skenario pada `4` worker partisi tetap, menggabungkan hasil terurut `sc_00000`–`sc_20479`, menulis `20.480` CSV skenario dan ringkasan benchmark 7 ekosistem.
4. **Ensemble CRN & Atlas Visual (`S49`–`S64`)**: Menjalankan `32 × 128 × 8 = 32.768` evaluasi CRN, menghitung CI95 & kontras berpasangan vs `P0_NoMitigation`, merender `1.537` SVG valid XML + `atlas_index.html`, dan mengaudit seluruh direktori keluaran.

---

## 6. Output yang Ditargetkan & Hasil

**HASIL** (berdasarkan [results.json](../../outputs/day011a/results.json) dan keluaran `outputs/day011a/`):
- **Baris C++20 Efektif**: `4.506` baris (dalam target `4.500–7.000`).
- **Keluaran Total**: `22.130` berkas (`20.591` CSV senilai `16.844.196` byte + `1.537` SVG senilai `5.023.589` byte, `max_svg_bytes = 5.071 <= 15.360` + `atlas_index.html` + `results.json`).
- **Audit All-Pairs**: `0` kegagalan dari `20.480` skenario (`65.280` pasangan berarah per skenario, `missing_pairs = 0`, `self_pairs = 0`).
- **Determinisme & Paritas Worker**: `worker_parity_hex = 67f8cecee8851dd5` (identik untuk `workers = 1, 2, 4` skala penuh); `det_csv_fnv1a = 7dc41afc71fbae19`, `det_svg_fnv1a = 97dc763301b3da6e`.
- **Benchmark 7 Ekosistem (`S47` — [s47_ecosystem_tradeoffs.csv](../../outputs/day011a/s47_ecosystem_tradeoffs.csv))**:
  - `E0_SOURCE_FORGE` (`patch_avail_step`): mean `120,7500` (`non_constant = true`)
  - `E1_REGISTRY_INDEX` (`yank_update_step`): mean `18,2593` (`P2` tercepat `17,0859` vs `P0` `20,1961`)
  - `E2_BUILD_FOUNDRY` (`held_artifacts`): mean `51,4985` (`P4` tertinggi `64,1137` vs `P0` `0,0000`)
  - `E3_DEPENDENCY_GRAPH` (`transitive_exposed`): mean `215,6853` (`P5` terendah `206,5328` vs `P0` `219,5031`)
  - `E4_IMAGE_HARBOR` (`images_revoked`): mean `25,3642` (`P4` tertinggi `31,2969` vs `P0` `0,0000`)
  - `E5_DISCLOSURE_SENTINEL` (`detect_step`): mean `10,0005` (`P1` tercepat `9,0727` vs `P0` `11,1695`)
  - `E6_PRODUCTION_FRONTLINE` (`prod_exposure_steps`): mean `0,6943` (`P5` terendah `0,6251` vs `P0` `0,7470`)
- **Kontras CRN Global (`S52` — [s52_crn_global_contrasts.csv](../../outputs/day011a/s52_crn_global_contrasts.csv))**: `P5_DependencyClamp` menurunkan paparan rata-rata `-0,1566` (`CI95 [-0,1626, -0,1506]`, `30` sentinel membaik) dan `P2_RegistryQuarantine` `-0,1451` (`30` sentinel membaik), dengan trade-off downtime tambahan (`+0,4465` dan `+0,5196`) dibanding `P0_NoMitigation`.

---

## 7. Status Pencapaian

| Kriteria | Status | Bukti |
| :--- | :---: | :--- |
| `c1` 256 entitas, 78 peran, 7 ekosistem | `tercapai` | `make test` & `s02_role_registry_78.csv`, `s03_entities_256.csv`, `s04_ecosystems_map_7.csv` |
| `c2` 65.280 pasangan berarah/skenario | `tercapai` | `all_pairs_failures = 0` di `results.json` & `traces/ref_all_pairs_65280.csv` |
| `c3` 20.480 skenario faktorial | `tercapai` | `scenarios = 20480`, `20.480` berkas di `outputs/day011a/scenarios/` |
| `c4` Ensemble CRN `32 × 128 × 8` | `tercapai` | `s50_crn_ensemble.csv` (`32768` evaluasi), `s51_crn_ci95.csv`, `s52_crn_global_contrasts.csv` |
| `c5` Paritas worker `1/2/4` & determinisme | `tercapai` | `worker_parity_hex = 67f8cecee8851dd5`, `det_csv_fnv1a = 7dc41afc71fbae19` |
| `c6` `>= 1.536` SVG valid (`<= 15 KB`) | `tercapai` | `svg_files = 1537`, `max_svg_bytes = 5071`, `bad_xml = 0`, `broken_links = 0` |
| `c7` Benchmark 7 ekosistem nyata & non-konstan | `tercapai` | `non_constant = true` untuk `E0`–`E6` di `s47_ecosystem_tradeoffs.csv`, `vacuous_flags = []` |

---

## 8. Hal yang Belum Tercapai / Catatan

**FAKTA**: Seluruh 7 kriteria (`c1`–`c7`) berstatus `tercapai` dan `vacuous_flags = []`. `clang-format` tidak tersedia pada lingkungan macOS ini sehingga pemformatan mengikuti gaya konsisten manual dan dikompilasi ketat dengan `-Wall -Wextra -Wpedantic -Werror`.

---

## 9. Landasan Teori (16 Konsep dalam Kode)

1. **Aritmetika *Fixed-Point* Deterministik (`FP_SCALE = 10.000`)** — `fp_mul()`, `fp_div()` di `src/rng.cpp` menjaga konsistensi lintas optimasi tanpa *floating-point drift*.
2. **PRNG `SplitMix64`** — `SplitMix64::next_u64()` di `src/rng.cpp` untuk inisialisasi deterministik per skenario dan replikasi CRN.
3. **Hashing FNV-1a 64-bit** — `fnv1a_bytes()` di `src/rng.cpp` untuk verifikasi integritas CSV, SVG, paket protokol, dan paritas worker.
4. **Graf Dependensi Berarah & Jangkauan Transitif (BFS)** — `canonical_dep_graph()` di `src/dep_graph.cpp` memodelkan propagasi kompromi antar paket dan lintas ekosistem.
5. **Turnamen Berarah Lengkap (*All-Pairs Directed Graph* $K_{256}$)** — `65.280` pasangan $(i \to j, i \neq j)$ dipartisi ke `144` langkah di `src/model.cpp`.
6. **Audit Cakupan Berbasis Bitmap Kompak** — `PairCoverageBitmap` (`8 KB`) dengan `__builtin_popcountll` di `src/interaction.cpp`.
7. **Protokol Pertukaran Pesan Terstruktur & Checksum** — `encode_protocol_packet()` & `verify_protocol_packet()` di `src/protocol_codec.cpp`.
8. **Matriks Aturan Interaksi Lintas Kelompok Peran (`13 × 13`)** — `lookup_role_group_rule()` di `src/role_interaction_rules.cpp`.
9. **Desain Faktorial Penuh 6-Faktor ($8\times 5\times 4\times 4\times 4\times 8$)** — `build_factorial_jobs()` di `src/scenario.cpp`.
10. **Paralelisme Partisi Tetap Bebas *Data Race*** — `run_factorial()` menggunakan `std::thread` dengan slot hasil terindeks `sc_num`.
11. **Common Random Numbers (CRN) & Kontras Berpasangan** — `run_crn_ensemble()` di `src/scenario.cpp` dan `compute_global_crn_contrasts()` di `src/crn_analysis.cpp`.
12. **Statistik Non-Parametrik (Median & MAD) & CI95 Normal** — `compute_summary()` dan `quantile()` di `src/stats.cpp`.
13. **Dominasi Pareto Multi-Objektif** — `is_policy_pareto_dominated()` di `src/policy_engine.cpp` mengevaluasi trade-off paparan, downtime, dan biaya.
14. **Model Siklus Hidup Insiden 7-Ekosistem** — `simulate_scenario()` di `src/model.cpp` (deteksi → disclosure → yank/hold → patch → rollout → rollback).
15. **Peluruhan Tekanan Eksploitasi Pasca-Deteksi** — `compute_effective_exploit_pressure()` di `src/vuln_profiles.cpp`.
16. **Audit Invarian & Deteksi Indikator Hampa (*Vacuous Flags*)** — `audit_output_directory()` di `src/audit_verifier.cpp` dan `verify_all_stage_invariants()` di `src/stage_validators.cpp`.

---

## 10. Kesimpulan dan Batasan

**HASIL**: Implementasi C++20 `day011a` berhasil memodelkan federasi respons insiden keamanan perangkat lunak sintetis berskala `256` entitas, `78` peran, `7` ekosistem, `20.480` skenario, dan `65.280` interaksi berarah per skenario dengan `0` kegagalan all-pairs dan `vacuous_flags = []`.

**BATAS MODEL**: Seluruh parameter kerentanan, graf dependency, kapasitas patch, dan biaya bersifat sintetis; model tidak merepresentasikan ekosistem paket nyata maupun kerentanan dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Kode sumber & tes: [projects/cpp/day011a_software_security_federation_cpp/](../../projects/cpp/day011a_software_security_federation_cpp/README.md)
- Spesifikasi 78 peran & 64 tahap: [SPEC.md](../../projects/cpp/day011a_software_security_federation_cpp/SPEC.md)
- Keluaran & bukti audit: [outputs/day011a/results.json](../../outputs/day011a/results.json), [s47_ecosystem_tradeoffs.csv](../../outputs/day011a/s47_ecosystem_tradeoffs.csv), [s46_policy_audit.csv](../../outputs/day011a/s46_policy_audit.csv), [s52_crn_global_contrasts.csv](../../outputs/day011a/s52_crn_global_contrasts.csv), [atlas_index.html](../../outputs/day011a/atlas_index.html)
