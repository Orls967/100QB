# Penjelasan Proyek `day015d`: Terroir — Federasi Kredit Karbon Hutan, Permanensi, Risiko Pembalikan, dan Kolam Penyangga Sintetis (C11)

## 1. Identitas dan ringkasan proyek

- **ID Sesi**: `day015d` (`2026-12-04` WITA, sesi ke-106 repositori, konsep `S04`, skala `11e15`)
- **Nama Proyek**: `Terroir` (`projects/c/day015d_terroir_c/`)
- **Jenis / Bahasa**: `sim` / `C11` (`Apple clang 16.0.0`, `arm64`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthread` tanpa dependensi eksternal)
- **Ringkasan Tujuan**: Memodelkan akuntansi penerbitan, penahanan di kolam penyangga (*buffer pool*), penolakan kelayakan, dan pembalikan unit kredit-karbon-tahun antar-proyek hutan pada `1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario faktorial, `1.039.380` pasangan berarah per skenario, `630` langkah, dan `165` tahap.
- **Cek Duplikasi**: Pencarian `grep -rnEi "(kredit karbon|carbon credit|offset|REDD|permanensi|kolam penyangga|buffer pool)"` pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `day013d_pingheng-c.md` (`ph_carbon_goo_market_eval` untuk `P5_EmissionCap` pada kliring energi/listrik) dan kecocokan substring kata `offset` (seperti `FnvOffset`, `bilateral_offset`), serta **0** proyek yang memodelkan federasi kredit karbon hutan, permanensi, risiko pembalikan, dan kolam penyangga bersama.

---

## 2. Masalah dan tujuan

**FAKTA**: Proyek menjawab bagaimana `9` kebijakan (`POL_0`–`POL_8`) memengaruhi rasio penerbitan terverifikasi (`issued_ratio`), rasio pembalikan tak tertutup (`uncovered_reversal_ratio`), rasio kredit bermasalah yang diterbitkan (`problematic_issued_ratio`), laju penebangan ilegal (`illegal_logging_rate`), dan indeks harga karbon (`carbon_price_idx`) di bawah `10` profil gangguan dan `9` rezim risiko pembalikan.
**BATAS MODEL**: Seluruh proyek hutan, stok karbon, kredit, pembeli, registri, dan benchmark bersifat 100% sintetis dan bukan data atau nasihat pasar karbon, akuntansi karbon, atau investasi dunia nyata.

---

## 3. Apa yang dikerjakan proyek

Simulator C11 mengeksekusi grid faktorial `97.200` skenario (`10 × 9 × 5 × 4 × 6 × 9`) secara paralel lewat `pthread`, mengevaluasi `1.039.380` pasangan berarah `(i, j)` per skenario dengan audit bitmap `1020²`, menjalankan studi *Common Random Numbers* (CRN) `40` replikat untuk `9` kebijakan (`8/8` intervensi aktif) beserta `3` hipotesis tunggal + `1` plasebo, serta menulis `scenarios_all.csv.gz`, `svgs_all.tar.gz` (`6.555` SVG dalam `6` jenis grafik beragam), trace referensi, dan `results.json`.

---

## 4. Uraian kode

- [`Makefile`](../../projects/c/day015d_terroir_c/Makefile): Mengatur flag `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, menghitung baris logika (`2.777` / `3.132` total) dan SHA-256 `SPEC.md`, serta menjalankan target `selftest`, `small`, `run`, `bench`, `workers`, dan `verify` khusus sesi `015d`.
- [`include/rng.h`](../../projects/c/day015d_terroir_c/include/rng.h) & [`src/rng.c`](../../projects/c/day015d_terroir_c/src/rng.c): `tr_splitmix64`, `tr_rng_seed`, `tr_rng_next`, `tr_derive_seed`, `tr_fnv1a64`.
- [`include/registry.h`](../../projects/c/day015d_terroir_c/include/registry.h) & [`src/registry.c`](../../projects/c/day015d_terroir_c/src/registry.c): `tr_registry_init`, `tr_registry_audit`, `tr_eco_name`, `tr_family_name` (`1.020` entitas, `330` peran, `30` ekosistem).
- [`include/eco_rules.h`](../../projects/c/day015d_terroir_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day015d_terroir_c/src/eco_rules.c): `tr_eco_eval_step`, `tr_eco_get_policy_rule`, `tr_eco_additionality_ok`, `tr_eco_leakage_penalty_bp`, `tr_eco_buffer_drawdown_u`, `tr_eco_permanence_horizon_years`, `tr_eco_benchmark_ok`, `tr_eco_distinct_count`.
- [`include/model.h`](../../projects/c/day015d_terroir_c/include/model.h) & [`src/model.c`](../../projects/c/day015d_terroir_c/src/model.c): `tr_add_i64`, `tr_mul_div_i64`, `tr_ledger_balanced`, `tr_ledger_add`, `tr_buffer_pool_init`, `tr_buffer_pool_step`, `tr_vintage_cohort_settle`, `tr_eval_pair`, `tr_verify_model_fixtures_and_negatives`.
- [`include/pairs.h`](../../projects/c/day015d_terroir_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day015d_terroir_c/src/pairs.c): `tr_pair_table_build`, `tr_bitmap_clear`, `tr_bitmap_set`, `tr_bitmap_get`, `tr_run_all_pairs_scenario`, `tr_test_hole_negative_control`, `tr_test_pair_sensitivity`.
- [`include/scenarios.h`](../../projects/c/day015d_terroir_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day015d_terroir_c/src/scenarios.c): `tr_build_factorial_jobs`, `tr_run_factorial_workers`, `tr_hash_scenario_results`, `tr_hot_loop_alloc_reset`, `tr_hot_loop_alloc_count`.
- [`include/audit.h`](../../projects/c/day015d_terroir_c/include/audit.h) & [`src/audit.c`](../../projects/c/day015d_terroir_c/src/audit.c): `tr_audit_scenarios`, `tr_audit_policy_conservation`.
- [`include/stats.h`](../../projects/c/day015d_terroir_c/include/stats.h) & [`src/stats.c`](../../projects/c/day015d_terroir_c/src/stats.c): `tr_paired_stats`, `tr_run_crn_sentinel_study`, `tr_run_locked_hypotheses`, `tr_compute_median_mad`, `tr_run_disturbance_policy_matrix`.
- [`include/stages.h`](../../projects/c/day015d_terroir_c/include/stages.h), [`src/stages.c`](../../projects/c/day015d_terroir_c/src/stages.c), [`include/validation.h`](../../projects/c/day015d_terroir_c/include/validation.h), [`src/validation.c`](../../projects/c/day015d_terroir_c/src/validation.c), [`include/output.h`](../../projects/c/day015d_terroir_c/include/output.h), [`src/output.c`](../../projects/c/day015d_terroir_c/src/output.c), [`src/main.c`](../../projects/c/day015d_terroir_c/src/main.c), dan [`tests/selftest.c`](../../projects/c/day015d_terroir_c/tests/selftest.c).

---

## 5. Cara menjalankan

```sh
cd projects/c/day015d_terroir_c
make
make selftest
make small
make bench
make workers
make run
make verify
```

---

## 6. Desain eksperimen dan asumsi

- **ASUMSI**: Grid faktorial `10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario memetakan interaksi gangguan, rezim risiko pembalikan, rezim harga karbon, kapasitas, aturan penerbitan/verifikasi/kolam, dan kebijakan secara deterministik.
- **FAKTA**: Studi CRN `N = 40` replikat membandingkan `POL_1`–`POL_8` terhadap `POL_0_Control` dan menguji tiga hipotesis tunggal (`C13a`–`C13c`) plus satu plasebo (`C13d`) dengan lantai `SE >= 1e-6`.
- **Mekanisme `|t| > 30`**: Pada `POL_3` (`t = 46,44`), `POL_5` (`t = 39,04`), `POL_6` (`t = 30,17`), dan `POL_8` (`t = 38,12`), parameter `dis_loss_bp` (`-170` s.d. `-230` bp) dan `pol_boost` (`105%`–`111%`) menggeser `issued_ratio` secara konsisten di atas seluruh `40` replikat sehingga simpangan baku selisih relatif kecil (`SE = 0,00046`–`0,00168 >> 1e-6`) namun tetap non-vakum (`|t| < 1000`, `|d| <= 7,34 < 50`).

---

## 7. Ringkasan hasil dan kriteria

- **HASIL Eksekusi**: Benchmark `720` skenario (`3` run, `8` worker): median `1,3235 s` (`MAD = 0,0001 s`). Dua *full run* (`97.200` skenario, `8` worker, `arm64`, `Apple clang 16.0.0`): `186,7533 s` (`31,20 MB` RSS) dan `189,9414 s` (`30,61 MB` RSS), hash identik `c724dfa2fdcdc2d5`, paritas `workers 1/2/4/8` identik (`328298ed38151884`), paritas `-O0` vs `-O2` mode kecil identik (`0d0afb6e77f27a7a`).
- **Arsip**: `scenarios_all.csv.gz` (`3,9 MB`, `97.200` baris, `23` kolom, `0` kolom konstan) dan `svgs_all.tar.gz` (`1,2 MB`, `6.555` SVG, `6` jenis grafik, `6.555` hash unik, `min=2.133 B`, `med=2.632 B`, `max=4.811 B`), keduanya lolos `verify 015d`.

| Kriteria | Status | Pengukuran Ringkas |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 steps=630 stages=165 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `checked=97200 miss=0 self=0 hole=1 sens=ok` |
| `C04_ReferenceTrace` | `tercapai` | `trace_rows=630 steps=630` |
| `C05_CarbonCreditLedger` | `tercapai` | `unbalanced=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=ok neg=ok eco_rules=30/30` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct_eco=29/30` |
| `C09_DeterminismParity` | `tercapai` | `worker_parity=true hash=c724dfa2fdcdc2d5` |
| `C10_OutputVolumes` | `tercapai` | `rows=97200 svgs=6555 types=6 uniq=6555 manifest=105990` |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=0 se_floor=1e-06` |
| `C13_CRNAndHypotheses` | `tercapai` | `sig=8/8 a=1(t=-26.43) b=1(t=-41.57) c=1(t=-20.50) plac=1(t=-0.23)` |
| `C14_ArchiveAndSchema` | `tercapai` | `archive_verified=true schema=OK` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical=2777 total=3132 loop_allocs=0` |

---

## 8. Jika belum tercapai atau belum diketahui

- **FAKTA**: Seluruh `15` kriteria berstatus `tercapai` (`0` sebagian, `0` belum tercapai, `0` hampa).
- **ASUMSI**: Efektivitas `POL_1`–`POL_8` merepresentasikan parameter yang dikunci di `SPEC.md` sebelum eksekusi penuh.
- **Deviasi**: Tidak ada deviasi skala maupun aturan; seluruh angka mengikuti `SIM-10` (`11e15`) dan standar `BAHASA_C.md`.

---

## 9. Landasan teori (36 butir)

1. **Generator Bilangan Acak SplitMix64** — Pencampur bit 64-bit sebagai seeder independen tanpa korelasi antar-skenario (`tr_splitmix64`).
2. **PRNG xoshiro256++** — Generator periode $2^{256}-1$ berkecepatan tinggi untuk simulasi paralel (`tr_rng_next`).
3. **Inisialisasi State PRNG 256-bit** — Pengisian 4 kata 64-bit dari satu seed 64-bit secara deterministik (`tr_rng_seed`).
4. **Derivasi Seed Deterministik** — Pengikatan seed skenario, kebijakan, dan entitas bebas dari urutan thread (`tr_derive_seed`).
5. **Hashing FNV-1a 64-bit** — Verifikasi integritas bit-per-bit pada hasil skenario dan `6.555` berkas SVG (`tr_fnv1a64`).
6. **Katalog Peran Kanonis 22 × 15** — Pembangkitan `330` peran unik dengan cakupan `>= 3` entitas per peran (`tr_registry_init`).
7. **Audit Cakupan Registrasi** — Verifikasi nol peran menganggur, nol duplikasi jobdesk, dan tepat `34` entitas per ekosistem (`tr_registry_audit`).
8. **Aturan Kelayakan Tambahan (*Additionality*)** — Penyaringan proyek berdasarkan kelas tambahan, permanensi, dan integritas (`tr_eco_additionality_ok`).
9. **Penalti Kebocoran Karbon (*Leakage*)** — Penyesuaian kebocoran spesifik ekosistem akibat perpindahan penebangan (`tr_eco_leakage_penalty_bp`).
10. **Horison Permanensi Multi-Dekade** — Penentuan masa simpan karbon terverifikasi per ekosistem (`tr_eco_permanence_horizon_years`).
11. **Evaluasi Langkah Spesifik 30 Ekosistem** — Aturan integritas, sensitivitas pembalikan, harga, dan kolam per ekosistem (`tr_eco_eval_step`).
12. **Aturan Kebijakan Tingkat Ekosistem** — Penetapan ambang minimum tambahan dan prioritas pencairan kolam (`tr_eco_get_policy_rule`).
13. **Pencairan Kolam Penyangga (*Buffer Drawdown*)** — Perhitungan klaim pembalikan yang dapat ditutup oleh cadangan kolam (`tr_eco_buffer_drawdown_u`).
14. **Benchmark Substantif 30 Ekosistem** — Validasi rasio penerbitan terhadap benchmark kontrol masing-masing ekosistem (`tr_eco_benchmark_ok`).
15. **Keterbedaan Antar-Ekosistem** — Pengukuran jumlah ekosistem yang berbeda secara substantif (`tr_eco_distinct_count`).
16. **Konservasi Unit Kredit-Karbon-Tahun** — Neraca integer independen `offered == issued + buffered + rejected + reversed + stored` (`tr_ledger_balanced`).
17. **Akumulasi Neraca Aman Overflow** — Penjumlahan multi-komponen dengan pemeriksaan konservasi (`tr_ledger_add`).
18. **Aritmetika Integer Aman 64-bit** — Penjagaan batas `INT64_MAX`/`INT64_MIN` dan perkalian 128-bit (`tr_add_i64`, `tr_mul_div_i64`).
19. **Dinamika Solvabilitas Kolam Penyangga** — Pelacakan saldo kolam, klaim tertunda, dan kejadian insolvensi (`tr_buffer_pool_step`).
20. **Penyelesaian Kohort Vintage Karbon** — Rekonsiliasi kredit terbit, kontribusi kolam, dan pembalikan per kohort (`tr_vintage_cohort_settle`).
21. **Evaluasi Pasangan Terarah Berbasis Atribut** — Penentuan penawaran, penolakan integritas, harga, dan pembalikan pasangan (`tr_eval_pair`).
22. **Interaksi Terarah Semua-Pasangan ($N(N-1)$)** — Evaluasi graf lengkap terarah pada `1.020` entitas menjadi `1.039.380` pasangan (`tr_pair_table_build`).
23. **Audit Cakupan Berbasis Bitmap `1020²`** — Struktur bitset padat yang melacak pasangan teramati, hilang, dan diri di loop (`tr_bitmap_set`, `tr_bitmap_get`).
24. **Kontrol Negatif Berlubang (*Holed Pair Control*)** — Pengujian detektor bitmap dengan melubangi satu pasangan sehingga `missing_pairs == 1` (`tr_test_hole_negative_control`).
25. **Uji Sensitivitas Pasangan** — Verifikasi perubahan atribut entitas mengubah keluaran interaksi (`tr_test_pair_sensitivity`).
26. **Desain Faktorial Penuh 6 Faktor** — Eksplorasi `10 × 9 × 5 × 4 × 6 × 9 = 97.200` kombinasi parameter (`tr_build_factorial_jobs`).
27. **Paralelisme Lock-Free Atomic Work-Stealing** — Penjadwalan skenario ke `pthread` menggunakan indeks atomik (`tr_run_factorial_workers`).
28. **Zero Heap Allocation di Hot-Loop** — Penggunaan ulang bitmap per-pekerja tanpa alokasi memori di loop pasangan (`tr_hot_loop_alloc_count`).
29. **Audit Konservasi Lintas-Kebijakan** — Verifikasi kesetimbangan neraca agregat per kebijakan (`tr_audit_policy_conservation`).
30. **Common Random Numbers (CRN)** — Pemakaian derau bersama antar-kebijakan untuk menurunkan varians kontras (`tr_run_crn_sentinel_study`).
31. **Uji-t Berpasangan & Ukuran Efek Cohen's d** — Uji signifikansi kontras `8` intervensi vs kontrol beserta besaran efek (`tr_paired_stats`).
32. **Lantai Galat Baku Anti-Vacuous** — Penandaan `hampa` bila `se < 1e-6`, `|t| > 1e3`, atau `|d| > 50` (`tr_paired_stats`).
33. **Kontrol Negatif Plasebo** — Pengacakan seed label pada `POL_0` untuk menguji efek nol menurut konstruksi (`tr_run_locked_hypotheses`).
34. **Matriks Sensitivitas Gangguan × Kebijakan** — Evaluasi paket seimbang `POL_8` vs kontrol pada seluruh `10` profil gangguan (`tr_run_disturbance_policy_matrix`).
35. **Statistik Robust Median & MAD** — Pengukuran median dan *Median Absolute Deviation* waktu eksekusi benchmark (`tr_compute_median_mad`).
36. **Visualisasi Polimorfik 6 Jenis Grafik SVG & Kunci SHA-256** — Penggambaran batang, garis, peta panas, sebar, matriks pasangan, dan jaringan dengan sumbu/legenda serta pengikatan `SPEC.md` penuh (`tr_write_svgs`, `tr_write_results_json`).

---

## 10. Kesimpulan dan batasan

**HASIL**: Simulasi Terroir lulus determinisme penuh pada skala `11e15` (`1,3235 s` median benchmark, `186,75 s` & `189,94 s` full run, `30,61 MB` puncak RSS, `0` alokasi hot-loop, `15/15 tercapai`, `6.555` hash SVG unik dalam `6` jenis grafik).
**BATAS MODEL**: Parameter stok karbon, tambahan, kebocoran, permanensi, risiko pembalikan, dan harga karbon merupakan konstruksi sintetis untuk studi mekanistik dan bukan panduan akuntansi atau pasar karbon dunia nyata.

---

## 11. Referensi dan jejak bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/c/day015d_terroir_c/SPEC.md) (`206c381c4e10e9787e7d136db50b7df4dc0082052220002d38fdbf52da0174ff`).
- Hasil teraudit: [`results.json`](../../outputs/day015d/results.json), [`scenarios_all.csv.gz`](../../outputs/day015d/scenarios_all.csv.gz), [`svgs_all.tar.gz`](../../outputs/day015d/svgs_all.tar.gz).
- Pelajaran audit yang diterapkan: bitmap pasangan nyata (`C03`), ledger independen (`C05`), tuas `8/8` kebijakan hidup (`C13`), `6` jenis SVG ber-hash unik & ukuran beragam (`C10`), arsip berlingkup sesi `015d` (`SIM-09`), dan SHA-256 penuh `SPEC.md` (`C14`).
