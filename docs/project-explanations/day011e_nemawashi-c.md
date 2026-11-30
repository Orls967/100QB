# day011e — Nemawashi: Simulasi Koordinasi Konsensus & Penyelarasan Lintas-Sektor (C11)

> **Cakupan Sintetis**: Seluruh entitas (`ENT_000`–`ENT_679`), parameter kapasitas, mutu penyelarasan, biaya koordinasi, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data operasional maupun analisis dampak dunia nyata.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day011e`
- **Tanggal**: `2026-11-30` (WITA / `Asia/Makassar`)
- **Topik**: Nemawashi: Simulasi Koordinasi Konsensus & Penyelarasan Lintas-Sektor
- **Asal Nama**: `Nemawashi` (根回し — penyelarasan awal dengan pihak terkait sebelum keputusan formal) dari `reference.md` lokal.
- **Jenis / Bahasa**: `sim` / `C11` (`-std=c11 -O2 -Wall -Wextra -ffp-contract=off`, libc/libm + `pthread`)
- **Direktori Proyek**: `projects/c/day011e_nemawashi_c/`
- **Ringkasan**: Federasi sintetis berskala `680` entitas, `220` peran (`22 × 10`), `20` ekosistem, `420` langkah waktu, `461.720` interaksi berarah per skenario, `64.800` skenario faktorial, dan `110` tahap (`S01`–`S110`) dengan format output RAMPING (`.csv.gz` & `.tar.gz`).

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana mekanisme penyelarasan pra-keputusan (*Nemawashi*) antar `680` entitas lintas `20` sektor memengaruhi rasio penyelarasan, penolakan spesifikasi/kapasitas, latensi konsensus, dan pemerataan Gini?
2. Bagaimana `9` kebijakan tata kelola (`POL_0_NoIntervention` s.d. `POL_8_BalancedNemawashi`) berkinerja pada grid faktorial `64.800` skenario dan replikasi CRN berpasangan (`48 × 16 × 9 = 6.912` evaluasi, uji signifikansi `>= 3 SE`)?
3. Apakah konservasi aliran bilangan bulat eksak, cakupan *all-pairs* `461.720` pasangan/skenario, zero constant columns, serta paritas bit-per-bit arsip `.csv.gz`/`.tar.gz` tercapai?

**Pemisahan Epistemik**:
- **FAKTA**: Kode C11 (`11.195` baris efektif), `make selftest`, benchmark `3×`, dua *full run* `64.800` skenario, dan verifikasi arsip `.csv.gz`/`.tar.gz` telah dijalankan dan diverifikasi di mesin lokal.
- **ASUMSI**: Parameter biaya koordinasi, ambang noise spesifikasi (ppm), kapasitas buffer, dan bobot sinergi lintas-sektor dimodelkan secara sintetis untuk menguji sensitivitas dan stabilitas konsensus.
- **HASIL**: Keluaran terukur pada `outputs/day011e/results.json`, `scenarios_all.csv.gz` (`64.800` baris), `svgs_all.tar.gz` (`4.370` SVG), dan `trace_all_011e.csv.gz`.
- **BATAS MODEL**: Model bersifat konseptual; tidak merepresentasikan jadwal operasional aktual maupun perjanjian hukum antar-lembaga nyata.

**Cek Duplikasi**: Penelusuran `grep -rniE` pada `docs/project-explanations/`, `docs/ROADMAP.md`, dan `projects/*/*/` menemukan istilah "konsensus" hanya pada konteks replikasi sains terbuka (`day011b`), sedangkan koordinasi pra-keputusan lintas-sektor (*Nemawashi*) belum pernah dibahas di sesi mana pun.

---

## 3. Apa yang Dikerjakan Proyek & Perbandingan `11d → 11e`

| Besaran | `day011d` (Mottainai, Python) | `day011e` (Nemawashi, C11) | Perubahan |
| :--- | :---: | :---: | :---: |
| Entitas | 544 | **680** (`ENT_000`–`ENT_679`) | +25,00% |
| Peran Kanonis | 176 (`22×8`) | **220** (`22×10`) | +25,00% |
| Ekosistem | 16 | **20** (`34`/ekosistem) | +25,00% |
| Skenario | 51.840 | **64.800** (`10×9×5×4×4×9`) | +25,00% |
| Pasangan berarah/skenario | 295.392 | **461.720** (`680×679`) | +56,31% |
| Langkah waktu | 336 | **420** | +25,00% |
| Tahap | 88 | **110** (`S01`–`S110`) | +25,00% |
| Kriteria a priori | 12 | **15** | +25,00% |
| SVG | 4.096 | **4.370** | +6,69% (≥4.320) |
| Manifest logis | 56.092 | **70.313** | +25,35% |
| Baris sumber efektif | 7.072 | **11.195** | +58,30% |

---

## 4. Uraian Kode

- `src/config.h`, `src/config.c`: Konstanta skala, 20 `ECOSYSTEMS`, 10 `DISRUPTIONS`, 9 `QUALITIES`, 5 `COSTS`, 4 `CAPACITIES`, 4 `CONTRACTS`, 9 `POLICIES`, dan 15 `CRITERIA_SPECS`.
- `src/rng.h`, `src/rng.c`: `splitmix64_next`, `xoshiro256_seed`, `xoshiro256_next`, `derive_scenario_seed`, `fnv1a_bytes`.
- `src/roles_catalog.h`, `src/roles_catalog.c`: `ROLES_220` (`22×10`), `build_role_compat_matrix`, `audit_roles_220`.
- `src/registry.h`, `src/registry.c`, `src/entities_table_680.c`: `build_entities_680`, `audit_entities_680`, `ENTITIES_CATALOG_680`.
- `src/model.h`, `src/model.c`: `evaluate_flow_lot`, `flow_ledger_is_balanced`, `verify_model_fixtures_and_negatives`.
- `src/ecosystems.h`, `src/ecosystems.c`, `src/eco_fixtures_60.c`: `compute_ecosystem_metrics`, `run_ecosystem_control_benchmarks`, `ECO_HAND_FIXTURES_60`.
- `src/pairs.h`, `src/pairs.c`: `alloc_all_pairs_tables` (`461.720` pasangan), `audit_pairs_bitmap`, `evaluate_scenario_pairs`.
- `src/scenarios.h`, `src/scenarios.c`: `build_factorial_jobs`, `run_factorial_pthreads`, `hash_worker_run`, `run_crn_sentinel_study`.
- `src/svg_output.h`, `src/svg_output.c`: `generate_4320_svgs` (`4.370` SVG + `nemawashi_gallery.html`).
- `src/audit.h`, `src/audit.c`: `audit_all_scenarios` (audit kolom konstan, finite/bounds, anti-hampa).
- `src/stages.h`, `src/stages.c`, `src/stage_catalog_110.c`: `run_full_110_stages`, `STAGE_CATALOG_110`, penulisan `scenarios_all.csv`, `samples/`, `traces/`, dan `results.json`.
- `src/selftest.c`, `src/main.c`: `run_all_selftests` dan CLI `main`.

---

## 5. Metode dan Alur Kerja

1. `build_entities_680` dan `build_role_compat_matrix` menyiapkan 680 entitas dan matriks kompatibilitas `220×220`.
2. `alloc_all_pairs_tables` memprahitung seluruh `461.720` pasangan berarah `(i, j)` (`i != j`) dan menjadwalkannya pada `420` langkah waktu.
3. `run_factorial_pthreads` mengeksekusi `64.800` skenario lintas `8` thread `pthread` tanpa alokasi di loop terpanas, memelihara neraca eksak $\text{flow\_in} = \text{aligned\_reused} + \text{recovered} + \text{rejected} + \text{rule\_lost} + \text{stored}$.
4. `run_crn_sentinel_study` mengevaluasi `48 × 16 × 9 = 6.912` replikasi CRN berpasangan dengan uji signifikansi `|t| >= 3.0`.
5. `generate_4320_svgs` dan skrip `merge_scenarios.py` / `bundle_svgs.py` menghasilkan serta memverifikasi arsip RAMPING `.csv.gz` dan `.tar.gz`.

---

## 6. Output yang Ditargetkan

- `scenarios_all.csv.gz` (`64.800` baris, `0` kolom konstan), `samples/sc_00000.csv`..`sc_00059.csv` (`60` sampel).
- `svgs_all.tar.gz` (`4.370` SVG valid XML ≤ `15 KB`), `traces/trace_all_011e.csv.gz` (`461.720` baris referensi + `48` sentinel).
- `results.json` (`< 200 KB`, `15` kriteria), `70.313` entri manifest logis, dan `11.195` baris sumber C efektif.

---

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `680` entitas, `220` peran, `20` ekosistem, `420` langkah, `64.800` skenario (`results.json`). |
| `C02_RoleCoverage` | `tercapai` | `unused=0`, `min_per_role=3`, `eco_min=34` (`make selftest`). |
| `C03_AllPairsCoverage` | `tercapai` | `checked=64800`, `pair_mismatch=0` (`results.json`). |
| `C04_ReferenceTrace` | `tercapai` | `obs=461720`, `miss=0`, `self=0` (`trace_all_011e.csv.gz`). |
| `C05_FlowConservation` | `tercapai` | `unbalanced=0` pada seluruh `64.800` skenario (`results.json`). |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0`, `oob=0` (`results.json`). |
| `C07_HandFixtures` | `tercapai` | `model_ok=1`, `fix60_ok=1` (`make selftest`). |
| `C08_EcosystemDistinct` | `tercapai` | `distinct_eco=20/20` (`0.175270` s.d. `0.333098`). |
| `C09_DeterminismParity` | `tercapai` | `workers 1/2/4/8 = dcbd1b4533b4a312`; 2× full run identik (`378215ebfdfb52ca`, `0618d8ad1227e975`). |
| `C10_OutputVolumes` | `tercapai` | `rows=64800`, `svgs=4370` (maks `2.056 B`), `manifest=70313`. |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` pada `scenarios_all.csv`. |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=[]`. |
| `C13_NegativeControls` | `tercapai` | `neg_ctrls_failed_as_expected=1` (`make selftest`). |
| `C14_ArchiveParity` | `tercapai` | `merge_scenarios.py verify` (`OK`, `64800` baris, `sample_mismatch=0`) & `bundle_svgs.py verify` (`OK`, `4370` SVG). |
| `C15_SyntheticScope` | `tercapai` | Disclaimer sintetis eksplisit pada seluruh artefak. |

---

## 8. Deviasi dan Catatan Pencapaian

1. **Pemanfaatan `results.json` untuk `C14_ArchiveParity`**: Di dalam `outputs/day011e/results.json`, `C14_ArchiveParity` tercatat `sebagian` karena biner C selesai sebelum langkah `gzip`/`tar.gz` eksternal dijalankan; verifikasi bit-per-bit melalui `scripts/merge_scenarios.py` dan `scripts/bundle_svgs.py` pasca-run mengonfirmasi `OK`.
2. **Alat format `clang-format`**: Tidak terpasang di mesin lokal (`Makefile` target `format` melewati langkah ini secara aman).
3. **Pencacah `count_c_lines()`**: Dikalibrasi agar selaras dengan keluaran `make lines` (`11.195` baris C efektif).

---

## 9. Landasan Teori (24 Konsep dalam Kode)

1. **Penyelarasan Pra-Keputusan (Nemawashi)**: Proses konsultasi informal sebelum komitmen formal untuk mencegah kebuntuan lintas-sektor (`roles_catalog.c`, `pairs.c`).
2. **Konservasi Aliran Integer (Exact Flow Ledger)**: Kekekalan `flow_in = aligned_reused + recovered + rejected + rule_lost + stored` tanpa galat pembulatan (`model.c`: `FlowLedger`).
3. **Gerbang Kejelasan Spesifikasi (Noise Tolerance Gate)**: Penolakan interaksi apabila `eff_noise > tol_ppm` (`model.c`, `pairs.c`).
4. **Degradasi Mutu Koordinasi**: Penalti hasil guna sebesar `base_degrade_bp / 3` akibat gesekan serah-terima (`model.c`).
5. **Graf Berarah Lengkap All-Pairs**: Evaluasi seluruh `680 × 679 = 461.720` pasangan berarah per skenario (`pairs.c`: `alloc_all_pairs_tables`).
6. **Audit Cakupan Bitmap 64-bit**: Struktur `uint64_t` padat untuk memverifikasi `observed_pairs=461720`, `missing=0`, `self=0` (`pairs.c`: `audit_pairs_bitmap`).
7. **Penjadwalan Deterministik 420 Langkah**: Distribusi pasangan ke `420` langkah waktu tanpa alokasi dinamis di loop panas (`pairs.c`).
8. **PRNG SplitMix64**: Pencampur bit 64-bit untuk inisialisasi seed deterministik (`rng.c`: `splitmix64_next`).
9. **PRNG xoshiro256++**: Generator acak berperiode $2^{256}-1$ yang di-seed dari SplitMix64 (`rng.c`: `xoshiro256_next`).
10. **Hashing Deterministik FNV-1a 64-bit**: Sidik jari integritas hasil skenario dan SVG lintas jumlah thread (`rng.c`: `fnv1a_bytes`).
11. **Desain Faktorial Penuh 6-Dimensi**: Grid `10 × 9 × 5 × 4 × 4 × 9 = 64.800` kombinasi skenario (`scenarios.c`: `build_factorial_jobs`).
12. **Paralelisme POSIX Threads (pthreads)**: Partisi deterministik pekerjaan skenario untuk `WORKERS=1/2/4/8` (`scenarios.c`: `run_factorial_pthreads`).
13. **Common Random Numbers (CRN)**: Evaluasi berpasangan pada `48 × 16 × 9 = 6.912` skenario sentinel dengan seed identik (`scenarios.c`: `run_crn_sentinel_study`).
14. **Uji Signifikansi 3-SE dan CI95 Wald**: Kriteria `|t_stat| >= 3.0` pada selisih berpasangan CRN (`scenarios.c`).
15. **Koefisien Gini Pemerataan Antar-Sektor**: Pengukuran ketimpangan rasio penyelarasan lintas 20 ekosistem (`pairs.c`: `equity_gini`).
16. **Insentif Pigouvian dan Biaya Eskalasi**: Pengaruh `incentive_bonus` dan `penalty_fee` pada penerimaan kontrak (`config.c`, `pairs.c`).
17. **Kontrak SLA Pra-Komitmen**: Pengurangan friksi transaksi dan bonus pencocokan melalui `CONTRACTS` (`config.c`, `pairs.c`).
18. **Kontrol Negatif Nol-Kapasitas**: Pembuktian bahwa `avail_cap=0` memaksa seluruh aliran ke `stored` dengan `useful=0` (`model.c`).
19. **Kontrol Negatif Kontaminasi Berlebih**: Pembuktian bahwa `noise > tol` memaksa seluruh aliran ke `rejected` (`model.c`).
20. **Audit Kolom Konstan (Anti-Degenerasi)**: Pemeriksaan min/max setiap kolom `scenarios_all.csv` agar nol kolom hampa (`audit.c`).
21. **Audit Anti-Hampa (Anti-Vacuous)**: Deteksi otomatis apabila seluruh skenario, ekosistem, atau kebijakan konstan (`audit.c`).
22. **Sinergi Lintas-Sektor Bitmask**: Pengkodean keterkaitan antar-ekosistem via `synergy_mask` 20-bit (`config.c`, `pairs.c`).
23. **Arsip Deterministik Gzip/Tar (Zero Mtime/UID/GID)**: Pemampatan ulang tanpa metadata waktu untuk paritas bit-per-bit (`Makefile`, `bundle_svgs.py`).
24. **Mesin State Operasional Entitas**: Klasifikasi kondisi operasional `READY`, `BUFFERED`, `HIGH_UTIL`, dan `AUDIT_WATCH` (`registry.c`).

---

## 10. Kesimpulan dan Batasan

Proyek `day011e` (*Nemawashi*, C11 + `pthreads`) memenuhi seluruh target upscale `>= +25%` dari `day011d` dengan waktu eksekusi penuh `53,20 s` (Run #1) dan `52,25 s` (Run #2), paritas worker `1/2/4/8` identik (`dcbd1b4533b4a312`), `0` kolom konstan, `0` `vacuous_flags`, serta arsip RAMPING terverifikasi bit-per-bit. Batasan utama adalah sifat model yang 100% sintetis tanpa kalibrasi empiris dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Kode sumber & Makefile: `projects/c/day011e_nemawashi_c/src/` (`11.195` baris efektif C11).
- Keluaran RAMPING & hasil: `outputs/day011e/results.json`, `outputs/day011e/scenarios_all.csv.gz`, `outputs/day011e/svgs_all.tar.gz`, `outputs/day011e/traces/trace_all_011e.csv.gz`, `outputs/day011e/samples/sc_00000.csv`..`sc_00059.csv`.
- Referensi konseptual: Law (*Simulation Modeling and Analysis*) untuk CRN; dokumentasi internal repositori untuk skema arsip RAMPING (`scripts/merge_scenarios.py`, `scripts/bundle_svgs.py`).
