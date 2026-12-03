# Penjelasan Proyek `day015b`: Bocage — Federasi Jaringan Penyerbukan dan Rute Perpindahan Sarang Lebah Sintetis (C11)

## 1. Identitas dan ringkasan proyek

- **ID Sesi**: `day015b` (`2026-12-04` WITA, sesi ke-104 repositori, konsep `S02`)
- **Nama Proyek**: `Bocage` (`projects/c/day015b_bocage_c/`)
- **Jenis / Bahasa**: `sim` / `C11` (`Apple clang 16.0.0`, `arm64`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthread` tanpa dependensi eksternal)
- **Ringkasan Tujuan**: Memodelkan penjatahan unit layanan penyerbukan-hari antar-blok tanaman, fenologi mekar berurutan, kapasitas sarang/koloni, celah nektar, mortalitas koloni, dan rute perpindahan sarang pada `680` entitas, `220` peran, `20` ekosistem, `64.800` skenario faktorial, `461.720` pasangan terarah per skenario, `420` langkah, dan `110` tahap.
- **Cek Duplikasi**: Pencarian kata kunci `penyerbukan`, `lebah`, `apikultur`, `mekar`, `koloni`, `kebun`, `pollination`, dan `beekeeping` pada `docs/project-explanations/` dan `docs/ROADMAP.md` menghasilkan **1** kecocokan kebisingan (`kolonisasi invasif` pada `day010j`) dan **0** tumpang tindih domain penyerbukan/rute sarang.

---

## 2. Masalah dan tujuan

**FAKTA**: Proyek menjawab bagaimana `9` kebijakan (`POL_0`–`POL_8`) memengaruhi tingkat keterlayanan penyerbukan (`served_ratio`), hari celah nektar (`nectar_gap_mean`), laju mortalitas koloni (`mortality_rate`), dan rasio kepadatan sarang berlebih (`excess_density_ratio`) di bawah `10` profil gangguan dan `9` rezim fenologi mekar.
**BATAS MODEL**: Seluruh kebun, koloni lebah, tanaman, parameter, dan metrik bersifat 100% sintetis dan bukan nasihat apikultur atau pertanian dunia nyata.

---

## 3. Apa yang dikerjakan proyek

Simulator C11 mengeksekusi grid faktorial `64.800` skenario (`10 × 9 × 5 × 4 × 4 × 9`) secara paralel lewat `pthread`, mengevaluasi `461.720` pasangan terarah `(i, j)` per skenario dengan audit bitmap 680², menjalankan studi *Common Random Numbers* (CRN) `40` replikat untuk seluruh `9` kebijakan (`8/8` intervensi aktif) beserta `3` hipotesis tunggal + `1` plasebo, serta menulis `scenarios_all.csv.gz`, `svgs_all.tar.gz` (`4.370` SVG ber-hash unik), trace referensi, dan `results.json`.

---

## 4. Uraian kode

- [`Makefile`](../../projects/c/day015b_bocage_c/Makefile): Mengatur flag `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, menghitung baris logika (`1.928`) dan SHA-256 `SPEC.md`, serta menjalankan target `selftest`, `small`, `run`, `bench`, `workers`, dan `verify` khusus sesi `015b`.
- [`include/rng.h`](../../projects/c/day015b_bocage_c/include/rng.h) & [`src/rng.c`](../../projects/c/day015b_bocage_c/src/rng.c): `bc_splitmix64_next`, `bc_xoshiro256_init`, `bc_xoshiro256_next`, `bc_xoshiro256_range`, `bc_derive_seed`, `bc_fnv1a64`.
- [`include/registry.h`](../../projects/c/day015b_bocage_c/include/registry.h) & [`src/registry.c`](../../projects/c/day015b_bocage_c/src/registry.c): `bc_registry_init`, `bc_registry_audit`, `bc_get_ecosystem` (`680` entitas, `220` peran, `20` ekosistem).
- [`include/eco_rules.h`](../../projects/c/day015b_bocage_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day015b_bocage_c/src/eco_rules.c): `bc_eco_apply_rule`, `bc_verify_all_20_eco_rules`.
- [`include/model.h`](../../projects/c/day015b_bocage_c/include/model.h) & [`src/model.c`](../../projects/c/day015b_bocage_c/src/model.c): `bc_add_i64`, `bc_mul_div_i64`, `bc_ledger_balanced`, `bc_eval_pair`, `bc_verify_model_fixtures_and_negatives`.
- [`include/pairs.h`](../../projects/c/day015b_bocage_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day015b_bocage_c/src/pairs.c): `bc_pair_table_build`, `bc_bitmap_clear`, `bc_bitmap_set`, `bc_bitmap_get`, `bc_run_all_pairs_scenario`, `bc_test_holed_pair_negative_control`, `bc_test_pair_entity_sensitivity`.
- [`include/scenarios.h`](../../projects/c/day015b_bocage_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day015b_bocage_c/src/scenarios.c): `bc_build_factorial_jobs`, `bc_run_factorial_workers`, `bc_hash_scenario_results`, `bc_hot_loop_alloc_reset`, `bc_hot_loop_alloc_count`.
- [`include/stats.h`](../../projects/c/day015b_bocage_c/include/stats.h) & [`src/stats.c`](../../projects/c/day015b_bocage_c/src/stats.c): `bc_paired_stats`, `bc_run_crn_sentinel_study`, `bc_run_locked_hypotheses`.
- [`include/audit.h`](../../projects/c/day015b_bocage_c/include/audit.h) & [`src/audit.c`](../../projects/c/day015b_bocage_c/src/audit.c): `bc_audit_all_scenarios`.
- [`include/stages.h`](../../projects/c/day015b_bocage_c/include/stages.h) & [`src/stages.c`](../../projects/c/day015b_bocage_c/src/stages.c): `bc_run_all_110_stages`.
- [`include/validation.h`](../../projects/c/day015b_bocage_c/include/validation.h) & [`src/validation.c`](../../projects/c/day015b_bocage_c/src/validation.c): `bc_run_full_validation`.
- [`include/output.h`](../../projects/c/day015b_bocage_c/include/output.h) & [`src/output.c`](../../projects/c/day015b_bocage_c/src/output.c): `bc_write_scenarios_and_samples`, `bc_write_svgs_4370`, `bc_write_gallery_html`, `bc_write_reference_and_sentinel_trace`, `bc_write_ecosystems_csv`, `bc_write_audits_json`, `bc_write_results_json`, `bc_finalize_results`.
- [`src/main.c`](../../projects/c/day015b_bocage_c/src/main.c) & [`tests/selftest.c`](../../projects/c/day015b_bocage_c/tests/selftest.c): CLI runner dan satu executable tes `selftest`.

---

## 5. Metode dan alur kerja

1. **Verifikasi Tuas Kebijakan & Kunci SPEC**: Sebelum `SPEC.md` dikunci, `make small` memverifikasi `8/8` tuas intervensi aktif (`|t| >= 3.0`), lalu `SPEC.md` dikunci (`b867346e52f9880c36244806d29ad7089a7b81890918d23af0e73faf8ea4a55c`).
2. **Pemrosesan All-Pairs**: Setiap skenario memanggil `bc_run_all_pairs_scenario` pada `461.720` pasangan, menandai bitmap 680², dan menghitung komponen neraca secara independen.
3. **CRN & Hipotesis**: `bc_run_crn_sentinel_study` dan `bc_run_locked_hypotheses` mengevaluasi `40` replikat CRN per kebijakan dengan lantai `SE >= 1e-6`.
4. **Verifikasi & Finalisasi**: `make run` menghasilkan CSV/SVG/trace, lalu `make verify` menjalankan `bundle_svgs.py verify 015b` dan `merge_scenarios.py verify 015b` sebelum `finalize` menandai `C14` `tercapai`.

---

## 6. Output yang ditargetkan

- `outputs/day015b/scenarios_all.csv.gz` (`64.800` baris + `60` sampel `samples/sc_*.csv`).
- `outputs/day015b/svgs_all.tar.gz` (`4.370` SVG valid XML, seluruh `4.370` hash unik, `med=837 B`, `max=837 B`).
- `outputs/day015b/traces/trace_all_015b.csv.gz` (`468` baris trace referensi & sentinel).
- `outputs/day015b/results.json` (`15` kriteria, `9` ringkasan CRN, `20` rasio ekosistem).

---

## 7. Status pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=680 role=220 eco=20 steps=420 stages=110 sc=64800` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `checked=64800 miss=0 self=0 hole=1 sens=ok` |
| `C04_ReferenceTrace` | `tercapai` | `trace_rows=468 steps=420` |
| `C05_PollinationLedger` | `tercapai` | `unbalanced=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=ok neg=ok eco_rules=20/20` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct_eco=20/20` |
| `C09_DeterminismParity` | `tercapai` | `worker_parity=true hash=b52b2c87a5810ffe` |
| `C10_OutputVolumes` | `tercapai` | `rows=64800 svgs=4370 uniq=4370 med_b=837 max_b=837 manifest=71588` |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=0 se_floor=1e-06` |
| `C13_CRNAndHypotheses` | `tercapai` | `sig=8/8 a=1(t=-28.77) b=1(t=-20.95) c=1(t=-64.81) plac=1(t=0.88)` |
| `C14_ArchiveAndSchema` | `tercapai` | `merge_scenarios=OK bundle_svgs=OK` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical=1928 total=2195 loop_allocs=0` |

---

## 8. Jika belum tercapai atau belum diketahui

- **FAKTA**: Seluruh `15` kriteria berstatus `tercapai` (`0` sebagian, `0` belum tercapai, `0` hampa).
- **ASUMSI**: Efektivitas `POL_1`–`POL_8` pada model mencerminkan koefisien mekanistik yang ditetapkan di `SPEC.md` sebelum eksekusi penuh.
- **Deviasi**: Pada teks prompt terdapat salah ketik `meta.json` (`session: "a"`). Sesuai aturan standar (`UMM-10` dan `nomor_hari_sesi: day015b`), `meta.json` ditulis dengan `session: "b"`.

---

## 9. Landasan teori (24 butir)

1. **Generator Bilangan Acak SplitMix64** — Pencampur bit 64-bit sebagai seeder independen tanpa korelasi antar-skenario (`bc_splitmix64_next`).
2. **PRNG xoshiro256++** — Generator periode $2^{256}-1$ berkecepatan tinggi untuk simulasi paralel (`bc_xoshiro256_next`).
3. **Rejection Sampling Tanpa Bias Modulo** — Pemetaan bilangan acak seragam ke `[0, bound)` tanpa bias sisa bagi (`bc_xoshiro256_range`).
4. **Derivasi Seed Deterministik** — Pengikatan seed skenario dan entitas agar hasil bebas dari urutan eksekusi thread (`bc_derive_seed`).
5. **Hashing FNV-1a 64-bit** — Verifikasi integritas bit-per-bit pada hasil skenario dan `4.370` berkas SVG (`bc_fnv1a64`).
6. **Sinkronisasi Fenologi Mekar (*Bloom Phenology Overlap*)** — Pencocokan fase mekar tanaman terhadap ketersediaan koloni antar-blok (`bc_eval_pair`).
7. **Celah Nektar (*Nectar Gap*)** — Kekosongan pasokan nektar antar-musim mekar yang ditekan oleh pita bunga bergilir (`POL_1` di `bc_eval_pair`).
8. **Konservasi Unit Layanan Penyerbukan-Hari** — Neraca integer independen `offered == served + relocated + rejected + lost + stored` (`bc_ledger_balanced`).
9. **Aritmetika Aman Overflow 64-bit** — Penjagaan batas `INT64_MAX`/`INT64_MIN` sebelum penjumlahan dan pembagian (`bc_add_i64`, `bc_mul_div_i64`).
10. **Interaksi Terarah Semua-Pasangan ($N(N-1)$)** — Evaluasi graf lengkap terarah pada `680` entitas menjadi `461.720` pasangan (`bc_pair_table_build`).
11. **Audit Cakupan Berbasis Bitmap 680²** — Struktur bitset padat yang melacak pasangan teramati, hilang, dan diri di dalam loop (`bc_bitmap_set`, `bc_bitmap_get`).
12. **Kontrol Negatif Berlubang (*Holed Pair Control*)** — Pengujian detektor bitmap dengan melubangi satu pasangan sehingga `missing_pairs == 1` (`bc_test_holed_pair_negative_control`).
13. **Desain Faktorial Penuh 6 Faktor** — Eksplorasi `10 × 9 × 5 × 4 × 4 × 9 = 64.800` kombinasi parameter (`bc_build_factorial_jobs`).
14. **Common Random Numbers (CRN)** — Pemakaian derau bersama antar-kebijakan untuk menurunkan varians kontras (`bc_run_crn_sentinel_study`).
15. **Uji-t Berpasangan & Ukuran Efek Cohen's d** — Uji signifikansi kontras `8` intervensi vs kontrol beserta besaran efek (`bc_paired_stats`).
16. **Lantai Galat Baku Anti-Vacuous** — Penandaan `hampa` bila `se < 1e-6`, `|t| > 1e3`, atau `|d| > 50` (`bc_paired_stats`).
17. **Kontrol Negatif Plasebo** — Pengacakan label pada `POL_0` untuk menguji efek nol menurut konstruksi (`C13d` di `bc_run_locked_hypotheses`).
18. **Zona Penyangga Bebas Pestisida** — Penurunan penolakan zona kimia dan mortalitas koloni (`POL_3` di `bc_eval_pair`).
19. **Rute Perpindahan Sarang Terkoordinasi** — Peningkatan efisiensi relokasi sarang dan penurunan kepadatan berlebih (`POL_4` di `bc_eval_pair`).
20. **Paralelisme Lock-Free Atomic Work-Stealing** — Penjadwalan skenario ke `pthread` menggunakan indeks atomik (`bc_worker_fn`).
21. **Zero Heap Allocation di Hot-Loop** — Penggunaan ulang bitmap per-pekerja tanpa alokasi memori di loop pasangan (`bc_hot_loop_alloc_count`).
22. **Pencegahan Kontraksi FMA (`-ffp-contract=off`)** — Konsistensi hasil floating-point `-O0` vs `-O2` pada `arm64` (`Makefile`).
23. **Arsip Deterministik Berlingkup Sesi (`SIM-09`)** — Pengarsipan `bundle_svgs.py 015b` dan `merge_scenarios.py 015b` tanpa menimpa arsip sesi lama.
24. **Kunci Spesifikasi Kriptografis SHA-256** — Pengikatan `SPEC.md` penuh ke `results.json` melalui `BC_SPEC_SHA256` (`bc_write_results_json`).

---

## 10. Kesimpulan dan batasan

**HASIL**: Simulasi Bocage lulus determinisme penuh (`45,98 s` median benchmark, `48,86 s` & `48,56 s` full run, `17,98 MB` puncak RSS, `0` alokasi hot-loop, `15/15 tercapai`, `4.370` hash SVG unik).
**BATAS MODEL**: Parameter fenologi, mortalitas, dan tarif sewa merupakan konstruksi sintetis untuk studi mekanistik dan bukan panduan apikultur nyata.

---

## 11. Referensi dan jejak bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/c/day015b_bocage_c/SPEC.md) (`b867346e52f9880c36244806d29ad7089a7b81890918d23af0e73faf8ea4a55c`).
- Hasil teraudit: [`results.json`](../../outputs/day015b/results.json), [`scenarios_all.csv.gz`](../../outputs/day015b/scenarios_all.csv.gz), [`svgs_all.tar.gz`](../../outputs/day015b/svgs_all.tar.gz).
- Pelajaran audit yang diterapkan: bitmap pasangan nyata (`C03`), ledger independen (`C05`), tuas `8/8` kebijakan hidup (`C13`), `4.370` SVG unik (`C10`), arsip berlingkup sesi `015b` (`SIM-09`), dan SHA-256 penuh `SPEC.md` (`C14`).
