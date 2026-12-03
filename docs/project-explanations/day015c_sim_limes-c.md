# Penjelasan Proyek `day015c`: Limes — Federasi Berbagi Sumber Daya Pemadam Kebakaran Lahan Antar-Wilayah Sintetis (C11)

## 1. Identitas dan ringkasan proyek

- **ID Sesi**: `day015c` (`2026-12-04` WITA, sesi ke-105 repositori, konsep `S03`)
- **Nama Proyek**: `Limes` (`projects/c/day015c_limes_c/`)
- **Jenis / Bahasa**: `sim` / `C11` (`Apple clang 16.0.0`, `arm64`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthread` tanpa dependensi eksternal)
- **Ringkasan Tujuan**: Memodelkan penjatahan dan pemindahan regu, peralatan, sekat api, dan pasokan air pemadam kebakaran lahan antar-wilayah pada `680` entitas, `220` peran, `20` ekosistem, `64.800` skenario faktorial, `461.720` pasangan terarah per skenario, `420` langkah, dan `110` tahap.
- **Cek Duplikasi**: Pencarian `kebakaran|pemadam|karhutla|wildfire|firebreak|sekat api|regu` pada `docs/project-explanations/` dan `docs/ROADMAP.md` hanya menghasilkan kecocokan kebisingan substring (`regu` pada *regularized*/*regulasi*), dan **0** tumpang tindih domain pemadaman kebakaran lahan.

---

## 2. Masalah dan tujuan

**FAKTA**: Proyek menjawab bagaimana `9` kebijakan (`POL_0`–`POL_8`) memengaruhi tingkat pengerahan kapasitas (`deployed_ratio`), rasio area terbakar (`burn_area_ratio`), waktu respons (`response_min`), dan kehilangan kapasitas akibat kelelahan (`fatigue_loss_rate`) di bawah `10` profil gangguan dan `9` rezim bahan bakar/kelembapan.
**BATAS MODEL**: Seluruh wilayah, regu, tangki, sekat api, dan titik api bersifat 100% sintetis dan bukan nasihat pemadaman, mitigasi, atau evakuasi dunia nyata.

---

## 3. Apa yang dikerjakan proyek

Simulator C11 mengeksekusi grid faktorial `64.800` skenario (`10 × 9 × 5 × 4 × 4 × 9`) secara paralel lewat `pthread`, mengevaluasi `461.720` pasangan terarah `(i, j)` per skenario dengan audit bitmap 680², menjalankan studi *Common Random Numbers* (CRN) `40` replikat untuk `9` kebijakan (`8/8` intervensi aktif) beserta `3` hipotesis tunggal + `1` plasebo, serta menulis `scenarios_all.csv.gz`, `svgs_all.tar.gz` (`4.370` SVG dalam `6` jenis grafik beragam), trace referensi, dan `results.json`.

---

## 4. Uraian kode

- [`Makefile`](../../projects/c/day015c_limes_c/Makefile): Mengatur flag `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, menghitung baris logika (`1.979`) dan SHA-256 `SPEC.md`, serta menjalankan target `selftest`, `small`, `run`, `bench`, `workers`, dan `verify` khusus sesi `015c`.
- [`include/rng.h`](../../projects/c/day015c_limes_c/include/rng.h) & [`src/rng.c`](../../projects/c/day015c_limes_c/src/rng.c): `lm_splitmix64_next`, `lm_xoshiro256_init`, `lm_xoshiro256_next`, `lm_xoshiro256_range`, `lm_derive_seed`, `lm_fnv1a64`.
- [`include/registry.h`](../../projects/c/day015c_limes_c/include/registry.h) & [`src/registry.c`](../../projects/c/day015c_limes_c/src/registry.c): `lm_registry_init`, `lm_registry_audit`, `lm_get_ecosystem` (`680` entitas, `220` peran, `20` ekosistem).
- [`include/eco_rules.h`](../../projects/c/day015c_limes_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day015c_limes_c/src/eco_rules.c): `lm_eco_apply_rule`, `lm_verify_all_20_eco_rules`.
- [`include/model.h`](../../projects/c/day015c_limes_c/include/model.h) & [`src/model.c`](../../projects/c/day015c_limes_c/src/model.c): `lm_add_i64`, `lm_mul_div_i64`, `lm_ledger_balanced`, `lm_eval_pair`, `lm_verify_model_fixtures_and_negatives`.
- [`include/pairs.h`](../../projects/c/day015c_limes_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day015c_limes_c/src/pairs.c): `lm_pair_table_build`, `lm_bitmap_clear`, `lm_bitmap_set`, `lm_bitmap_get`, `lm_run_all_pairs_scenario`, `lm_test_holed_pair_negative_control`, `lm_test_pair_entity_sensitivity`.
- [`include/scenarios.h`](../../projects/c/day015c_limes_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day015c_limes_c/src/scenarios.c): `lm_build_factorial_jobs`, `lm_run_factorial_workers`, `lm_hash_scenario_results`, `lm_hot_loop_alloc_reset`, `lm_hot_loop_alloc_count`.
- [`include/stats.h`](../../projects/c/day015c_limes_c/include/stats.h) & [`src/stats.c`](../../projects/c/day015c_limes_c/src/stats.c): `lm_paired_stats`, `lm_run_crn_sentinel_study`, `lm_run_locked_hypotheses`.
- [`include/audit.h`](../../projects/c/day015c_limes_c/include/audit.h) & [`src/audit.c`](../../projects/c/day015c_limes_c/src/audit.c): `lm_audit_all_scenarios`.
- [`include/stages.h`](../../projects/c/day015c_limes_c/include/stages.h) & [`src/stages.c`](../../projects/c/day015c_limes_c/src/stages.c): `lm_run_all_110_stages`.
- [`include/validation.h`](../../projects/c/day015c_limes_c/include/validation.h) & [`src/validation.c`](../../projects/c/day015c_limes_c/src/validation.c): `lm_run_full_validation`.
- [`include/output.h`](../../projects/c/day015c_limes_c/include/output.h) & [`src/output.c`](../../projects/c/day015c_limes_c/src/output.c): `lm_write_scenarios_and_samples`, `lm_write_svgs_4370` (6 jenis grafik), `lm_write_gallery_html`, `lm_write_reference_and_sentinel_trace`, `lm_write_ecosystems_csv`, `lm_write_audits_json`, `lm_write_results_json`, `lm_finalize_results`.
- [`src/main.c`](../../projects/c/day015c_limes_c/src/main.c) & [`tests/selftest.c`](../../projects/c/day015c_limes_c/tests/selftest.c): CLI runner dan satu executable tes `selftest`.

---

## 5. Metode dan alur kerja

1. **Verifikasi Tuas Kebijakan & Kunci SPEC**: Sebelum `SPEC.md` dikunci, `make small` memverifikasi `8/8` tuas intervensi aktif (`|t| >= 3.0`), lalu `SPEC.md` dikunci (`7bd6785abe0ea2c5874b10bda6d50658dc7a155efa372618f325567c1912afa5`).
2. **Pemrosesan All-Pairs**: Setiap skenario memanggil `lm_run_all_pairs_scenario` pada `461.720` pasangan, menandai bitmap 680², dan menghitung komponen neraca secara independen.
3. **Visualisasi 6 Jenis Grafik**: `lm_write_svgs_4370` menggilir `6` jenis grafik (batang, garis, peta panas, sebar, matriks pasangan, jaringan) dengan data skenario/ekosistem berbeda (`min=489 B`, `med=860 B`, `max=2.092 B`, `4.370` hash unik).
4. **Verifikasi & Finalisasi**: `make verify` memverifikasi `bundle_svgs.py verify 015c` dan `merge_scenarios.py verify 015c` sebelum `finalize` menandai `C14` `tercapai`.

---

## 6. Output yang ditargetkan

- `outputs/day015c/scenarios_all.csv.gz` (`64.800` baris + `60` sampel `samples/sc_*.csv`).
- `outputs/day015c/svgs_all.tar.gz` (`4.370` SVG valid XML dalam `6` jenis grafik, `4.370` hash unik, `min=489 B`, `med=860 B`, `max=2.092 B`).
- `outputs/day015c/traces/trace_all_015c.csv.gz` (`468` baris trace referensi & sentinel).
- `outputs/day015c/results.json` (`15` kriteria, `9` ringkasan CRN, `20` rasio ekosistem).

---

## 7. Status pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=680 role=220 eco=20 steps=420 stages=110 sc=64800` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `checked=64800 miss=0 self=0 hole=1 sens=ok` |
| `C04_ReferenceTrace` | `tercapai` | `trace_rows=468 steps=420` |
| `C05_SuppressionLedger` | `tercapai` | `unbalanced=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=ok neg=ok eco_rules=20/20` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct_eco=20/20` |
| `C09_DeterminismParity` | `tercapai` | `worker_parity=true hash=fad4826c2ddc7347` |
| `C10_OutputVolumes` | `tercapai` | `rows=64800 svgs=4370 types=6 uniq=4370 min_b=489 med_b=860 max_b=2092 manifest=71588` |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=0 se_floor=1e-06` |
| `C13_CRNAndHypotheses` | `tercapai` | `sig=8/8 a=1(t=-40.93) b=1(t=-35.21) c=1(t=-23.82) plac=1(t=1.15)` |
| `C14_ArchiveAndSchema` | `tercapai` | `merge_scenarios=OK bundle_svgs=OK` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical=1979 total=2250 loop_allocs=0` |

---

## 8. Jika belum tercapai atau belum diketahui

- **FAKTA**: Seluruh `15` kriteria berstatus `tercapai` (`0` sebagian, `0` belum tercapai, `0` hampa).
- **ASUMSI**: Efektivitas `POL_1`–`POL_8` pada model mencerminkan parameter mekanistik yang ditetapkan di `SPEC.md` sebelum eksekusi penuh.
- **Deviasi**: Pada teks prompt tertulis `meta.json` `session: "a"`; sesuai `UMM-10` dan `nomor_hari_sesi: day015c`, `meta.json` ditulis dengan `session: "c"`.

---

## 9. Landasan teori (24 butir)

1. **Generator Bilangan Acak SplitMix64** — Pencampur bit 64-bit sebagai seeder independen tanpa korelasi antar-skenario (`lm_splitmix64_next`).
2. **PRNG xoshiro256++** — Generator periode $2^{256}-1$ berkecepatan tinggi untuk simulasi paralel (`lm_xoshiro256_next`).
3. **Rejection Sampling Tanpa Bias Modulo** — Pemetaan bilangan acak seragam ke `[0, bound)` tanpa bias sisa bagi (`lm_xoshiro256_range`).
4. **Derivasi Seed Deterministik** — Pengikatan seed skenario dan entitas agar hasil bebas dari urutan eksekusi thread (`lm_derive_seed`).
5. **Hashing FNV-1a 64-bit** — Verifikasi integritas bit-per-bit pada hasil skenario dan `4.370` berkas SVG (`lm_fnv1a64`).
6. **Ketahanan Sekat Api & Kelembapan Bahan Bakar** — Evaluasi daya tahan sekat api terhadap kekeringan bahan bakar (`lm_eval_pair`).
7. **Perambatan Area Terbakar (*Burn Area Ratio*)** — Estimasi rasio luas terbakar akibat kapasitas cadangan tak tertangani dan angin (`burn_area_bp` di `lm_eval_pair`).
8. **Konservasi Unit Kapasitas-Pemadaman-Jam** — Neraca integer independen `offered == deployed + lent + rejected + lost + stored` (`lm_ledger_balanced`).
9. **Aritmetika Aman Overflow 64-bit** — Penjagaan batas `INT64_MAX`/`INT64_MIN` sebelum penjumlahan dan pembagian (`lm_add_i64`, `lm_mul_div_i64`).
10. **Interaksi Terarah Semua-Pasangan ($N(N-1)$)** — Evaluasi graf lengkap terarah pada `680` entitas menjadi `461.720` pasangan (`lm_pair_table_build`).
11. **Audit Cakupan Berbasis Bitmap 680²** — Struktur bitset padat yang melacak pasangan teramati, hilang, dan diri di dalam loop (`lm_bitmap_set`, `lm_bitmap_get`).
12. **Kontrol Negatif Berlubang (*Holed Pair Control*)** — Pengujian detektor bitmap dengan melubangi satu pasangan sehingga `missing_pairs == 1` (`lm_test_holed_pair_negative_control`).
13. **Desain Faktorial Penuh 6 Faktor** — Eksplorasi `10 × 9 × 5 × 4 × 4 × 9 = 64.800` kombinasi parameter (`lm_build_factorial_jobs`).
14. **Common Random Numbers (CRN)** — Pemakaian derau bersama antar-kebijakan untuk menurunkan varians kontras (`lm_run_crn_sentinel_study`).
15. **Uji-t Berpasangan & Ukuran Efek Cohen's d** — Uji signifikansi kontras `8` intervensi vs kontrol beserta besaran efek (`lm_paired_stats`).
16. **Lantai Galat Baku Anti-Vacuous** — Penandaan `hampa` bila `se < 1e-6`, `|t| > 1e3`, atau `|d| > 50` (`lm_paired_stats`).
17. **Kontrol Negatif Plasebo** — Pengacakan label pada `POL_0` untuk menguji efek nol menurut konstruksi (`C13d` di `lm_run_locked_hypotheses`).
18. **Pinjam Regu Antar-Wilayah Terkoordinasi** — Peningkatan efisiensi peminjaman lintas batas dan penurunan waktu respons (`POL_3` di `lm_eval_pair`).
19. **Rotasi Regu Anti-Kelelahan** — Penurunan kehilangan kapasitas akibat kelelahan berkepanjangan (`POL_6` di `lm_eval_pair`).
20. **Paralelisme Lock-Free Atomic Work-Stealing** — Penjadwalan skenario ke `pthread` menggunakan indeks atomik (`lm_worker_fn`).
21. **Zero Heap Allocation di Hot-Loop** — Penggunaan ulang bitmap per-pekerja tanpa alokasi memori di loop pasangan (`lm_hot_loop_alloc_count`).
22. **Pencegahan Kontraksi FMA (`-ffp-contract=off`)** — Konsistensi hasil floating-point `-O0` vs `-O2` pada `arm64` (`Makefile`).
23. **Visualisasi Polimorfik 6 Jenis Grafik SVG** — Penggambaran batang, garis, peta panas, sebar, matriks pasangan, dan jaringan dengan ukuran dan hash bervariasi (`lm_write_svgs_4370`).
24. **Kunci Spesifikasi Kriptografis SHA-256** — Pengikatan `SPEC.md` penuh ke `results.json` melalui `LM_SPEC_SHA256` (`lm_write_results_json`).

---

## 10. Kesimpulan dan batasan

**HASIL**: Simulasi Limes lulus determinisme penuh (`51,64 s` median benchmark, `54,60 s` & `54,43 s` full run, `17,92 MB` puncak RSS, `0` alokasi hot-loop, `15/15 tercapai`, `4.370` hash SVG unik dalam `6` jenis grafik).
**BATAS MODEL**: Parameter bahan bakar, cuaca ekstrem, dan kelelahan merupakan konstruksi sintetis untuk studi mekanistik dan bukan panduan operasi pemadaman nyata.

---

## 11. Referensi dan jejak bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/c/day015c_limes_c/SPEC.md) (`7bd6785abe0ea2c5874b10bda6d50658dc7a155efa372618f325567c1912afa5`).
- Hasil teraudit: [`results.json`](../../outputs/day015c/results.json), [`scenarios_all.csv.gz`](../../outputs/day015c/scenarios_all.csv.gz), [`svgs_all.tar.gz`](../../outputs/day015c/svgs_all.tar.gz).
- Pelajaran audit yang diterapkan: bitmap pasangan nyata (`C03`), ledger independen (`C05`), tuas `8/8` kebijakan hidup (`C13`), `6` jenis SVG ber-hash unik & ukuran beragam (`C10`), arsip berlingkup sesi `015c` (`SIM-09`), dan SHA-256 penuh `SPEC.md` (`C14`).
