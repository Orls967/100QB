# Penjelasan Proyek `day015e`: Epidosis — Federasi Bank Benih dan Pertukaran Varietas Sintetis (C11, Konsep `S05`)

## 1. Identitas dan ringkasan proyek

- **ID Sesi**: `day015e` (`2026-12-04` WITA, sesi ke-107 repositori, konsep `S05`, skala `11e15`)
- **Nama Proyek**: `Epidosis` (`projects/c/day015e_epidosis_c/`)
- **Jenis / Bahasa**: `sim` / `C11` (`Apple clang 16.0.0`, `arm64`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthread` tanpa dependensi eksternal)
- **Ringkasan Tujuan**: Memodelkan inventaris unit lot aksesi benih sintetis, penurunan viabilitas, regenerasi berkala pada lot yang sama, dan pemenuhan pertukaran antarbank pada `1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario faktorial, `1.039.380` pasangan berarah per skenario, `630` langkah, dan `165` tahap.
- **Cek Duplikasi & Pembeda dari `day011f` (Kintsugi)**:
  - Penelusuran pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan tumpang tindih yang diketahui pada `day011f_kintsugi_go` (Go, `Kintsugi`), yang memuat `1` ekosistem `E20_HERBARIUM_SEEDBANK` (`HerbariumSeedbank`) dengan metrik `seed_viability_rate` dan `moisture_breach_loss` di antara `25` ekosistem pelestarian arsip/warisan budaya. Selain itu, `day010i` (`COASTAL_FOREST`) menyinggung regenerasi seedling secara ekologis, `day015b` (`QueenRearingYards`) memakai `queen_viability_bp` untuk ratu lebah, dan `day014c` memakai `PenjagaBankLahan` untuk bank lahan perumahan.
  - **Pembeda spesifik `day015e` (`Epidosis`, `S05`)**: berpusat khusus pada federasi bank benih dan pertukaran varietas dengan `4` kelas ekosistem awal terkunci S05 (`CerealBanks`, `TuberBanks`, `FruitBanks`, `WildRelatives`) + `26` kategori internal sintetis (**ASUMSI/modelisasi**) yang diturunkan dari alur kerja aksesi, uji viabilitas, regenerasi berkala, dan pertukaran antarbank; serta neraca integer yang merekonsiliasi transfer keluar (`transferred_out`), transfer masuk (`transferred_in`), dan kehilangan pengiriman (`transit_lost`) antarbank.

---

## 2. Masalah dan tujuan

**FAKTA**: Proyek menjawab bagaimana `9` kebijakan (`POL_0`–`POL_8`) memengaruhi proporsi pemenuhan pertukaran antarbank (`exchange_fulfillment_ratio`), proporsi unit aksesi yang memenuhi ambang viabilitas akhir periode (`viable_end_ratio`), proporsi unit terkirim yang gagal ambang viabilitas (`dispatched_fail_ratio`), dan laju kehilangan pengiriman (`transit_loss_rate`) di bawah `10` profil gangguan sintetis dan `9` rezim penurunan viabilitas.
**BATAS MODEL**: Seluruh bank benih, aksesi, varietas, viabilitas, regenerasi, dan permintaan bersifat 100% sintetis dan bukan data empiris biologi benih, panduan penyimpanan, atau klaim tentang lembaga nyata.

---

## 3. Apa yang dikerjakan proyek

Simulator C11 mengeksekusi grid faktorial `97.200` skenario (`10 × 9 × 5 × 4 × 6 × 9`) secara paralel lewat `pthread`, mengevaluasi `1.039.380` pasangan berarah `(i, j)` per skenario dengan audit bitmap `1020²`, menjalankan studi *Common Random Numbers* (CRN) `40` replikat untuk `9` kebijakan (`8/8` intervensi aktif) beserta `3` hipotesis tunggal + `1` plasebo, serta menulis `scenarios_all.csv.gz`, `svgs_all.tar.gz` (`6.555` SVG dalam `6` jenis grafik beragam), trace referensi, dan `results.json`.

---

## 4. Uraian kode

- [`Makefile`](../../projects/c/day015e_epidosis_c/Makefile): Mengatur flag `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, menghitung baris logika (`2.776` / `3.131` total) dan SHA-256 `SPEC.md`, serta menjalankan target `selftest`, `small`, `run`, `bench`, `workers`, dan `verify` khusus sesi `015e`.
- [`include/rng.h`](../../projects/c/day015e_epidosis_c/include/rng.h) & [`src/rng.c`](../../projects/c/day015e_epidosis_c/src/rng.c): `ep_splitmix64`, `ep_rng_seed`, `ep_rng_next`, `ep_derive_seed`, `ep_fnv1a64`.
- [`include/registry.h`](../../projects/c/day015e_epidosis_c/include/registry.h) & [`src/registry.c`](../../projects/c/day015e_epidosis_c/src/registry.c): `ep_registry_init`, `ep_registry_audit`, `ep_eco_name`, `ep_family_name` (`1.020` entitas, `330` peran, `30` ekosistem).
- [`include/eco_rules.h`](../../projects/c/day015e_epidosis_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day015e_epidosis_c/src/eco_rules.c): `ep_eco_eval_step`, `ep_eco_get_storage_rule`, `ep_eco_viability_pass`, `ep_eco_transit_loss_bp`, `ep_eco_regen_recovery_bp`, `ep_eco_benchmark_ok`, `ep_eco_distinct_count`.
- [`include/model.h`](../../projects/c/day015e_epidosis_c/include/model.h) & [`src/model.c`](../../projects/c/day015e_epidosis_c/src/model.c): `ep_add_i64`, `ep_mul_div_i64`, `ep_ledger_balanced`, `ep_ledger_add`, `ep_lot_step_viability`, `ep_eval_pair`, `ep_verify_model_fixtures_and_negatives`.
- [`include/pairs.h`](../../projects/c/day015e_epidosis_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day015e_epidosis_c/src/pairs.c): `ep_pair_table_build`, `ep_bitmap_clear`, `ep_bitmap_set`, `ep_bitmap_get`, `ep_run_all_pairs_scenario`, `ep_test_hole_negative_control`, `ep_test_pair_sensitivity`.
- [`include/scenarios.h`](../../projects/c/day015e_epidosis_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day015e_epidosis_c/src/scenarios.c): `ep_build_factorial_jobs`, `ep_run_factorial_workers`, `ep_hash_scenario_results`, `ep_hot_loop_alloc_reset`, `ep_hot_loop_alloc_count`.
- [`include/audit.h`](../../projects/c/day015e_epidosis_c/include/audit.h) & [`src/audit.c`](../../projects/c/day015e_epidosis_c/src/audit.c): `ep_audit_scenarios`, `ep_audit_policy_conservation`.
- [`include/stats.h`](../../projects/c/day015e_epidosis_c/include/stats.h) & [`src/stats.c`](../../projects/c/day015e_epidosis_c/src/stats.c): `ep_paired_stats`, `ep_run_crn_sentinel_study`, `ep_run_locked_hypotheses`, `ep_compute_median_mad`, `ep_run_disturbance_policy_matrix`.
- [`include/stages.h`](../../projects/c/day015e_epidosis_c/include/stages.h), [`src/stages.c`](../../projects/c/day015e_epidosis_c/src/stages.c), [`include/validation.h`](../../projects/c/day015e_epidosis_c/include/validation.h), [`src/validation.c`](../../projects/c/day015e_epidosis_c/src/validation.c), [`include/output.h`](../../projects/c/day015e_epidosis_c/include/output.h), [`src/output.c`](../../projects/c/day015e_epidosis_c/src/output.c), [`src/main.c`](../../projects/c/day015e_epidosis_c/src/main.c), dan [`tests/selftest.c`](../../projects/c/day015e_epidosis_c/tests/selftest.c).

---

## 5. Cara menjalankan

```sh
cd projects/c/day015e_epidosis_c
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

- **ASUMSI**: Grid faktorial `10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario memetakan `10` gangguan penyimpanan/pengiriman, `9` rezim penurunan viabilitas, `5` rezim permintaan, `4` kapasitas, `6` aturan penyimpanan/regenerasi/pertukaran, dan `9` kebijakan; `26` kategori ekosistem tambahan (`E04`–`E29`) adalah kategori model sintetis yang diturunkan dari alur kerja `S05`.
- **FAKTA**: Studi CRN `N = 40` replikat membandingkan `POL_1`–`POL_8` terhadap `POL_0_Control` dan menguji tiga hipotesis tunggal (`C13a`–`C13c`) plus satu plasebo (`C13d`) dengan lantai `SE >= 1e-6`.
- **Mekanisme `|t| > 30`**: Pada `POL_2` (`t = 40,35`), `POL_3` (`t = 33,40`), `POL_4` (`t = 34,46`), `POL_5` (`t = 41,60`), `POL_6` (`t = 49,87`), `POL_7` (`t = 43,84`), dan `POL_8` (`t = 71,54`), pergeseran parameter `pol_boost` (`104%`–`112%`), `rej_pct` (`62%`–`78%`), dan `dis_loss_bp` (`-140` s.d. `-230` bp) bekerja konsisten di atas seluruh `40` replikat sehingga `SE` tetap nyata (`0,000585`–`0,001267 >> 1e-6`) namun bukan `hampa` (`|t| < 1000`, `|d| <= 11,31 < 50`).

---

## 7. Ringkasan hasil dan kriteria

- **HASIL Eksekusi**: Benchmark `720` skenario (`3` run, `8` worker): median `1,0170 s` (`MAD = 0,0006 s`). Dua *full run* (`97.200` skenario, `8` worker, `arm64`, `Apple clang 16.0.0`): `158,3289 s` (`31,20 MB` RSS) dan `155,2646 s` (`31,58 MB` RSS), dibandingkan `15d` (`186,75 s` & `189,94 s`, `30,61 MB` RSS); hash identik `c2aa41bf68eff804`, paritas `workers 1/2/4/8` identik (`0b3ad50362a40b37`), paritas `-O0` vs `-O2` mode kecil identik (`5b71ce0580ecad0f`).
- **Arsip**: `scenarios_all.csv.gz` (`5,0 MB`, `97.200` baris, `25` kolom, `0` kolom konstan) dan `svgs_all.tar.gz` (`1,2 MB`, `6.555` SVG, `6` jenis grafik, `6.555` hash unik, `min=2.139 B`, `med=2.650 B`, `max=4.792 B`), keduanya lolos `verify 015e`.

| Kriteria | Status | Pengukuran Ringkas |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 steps=630 stages=165 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `checked=97200 miss=0 self=0 hole=1 sens=ok` |
| `C04_ReferenceTrace` | `tercapai` | `trace_rows=630 steps=630` |
| `C05_AccessionLedger` | `tercapai` | `unbalanced=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=ok neg=ok eco_rules=30/30` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct_eco=30/30` |
| `C09_DeterminismParity` | `tercapai` | `worker_parity=true hash=c2aa41bf68eff804` |
| `C10_OutputVolumes` | `tercapai` | `rows=97200 svgs=6555 types=6 uniq=6555 manifest=105990` |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=0 se_floor=1e-06` |
| `C13_CRNAndHypotheses` | `tercapai` | `sig=8/8 a=1(t=24.55) b=1(t=26.94) c=1(t=-25.57) plac=1(t=-0.35)` |
| `C14_ArchiveAndSchema` | `tercapai` | `archive_verified=true schema=OK` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical=2776 total=3131 loop_allocs=0` |

---

## 8. Jika belum tercapai atau belum diketahui

- **FAKTA**: Seluruh `15` kriteria berstatus `tercapai` (`0` sebagian, `0` belum tercapai, `0` hampa).
- **ASUMSI**: Efektivitas `POL_1`–`POL_8` merepresentasikan parameter yang dikunci di `SPEC.md` sebelum eksekusi penuh.
- **Deviasi**: Tidak ada deviasi skala maupun aturan; seluruh angka mengikuti `SIM-10` (`11e15`) dan standar `BAHASA_C.md`.

---

## 9. Landasan teori (36 butir)

1. **Generator Bilangan Acak SplitMix64** — Pencampur bit 64-bit sebagai seeder independen tanpa korelasi antar-skenario (`ep_splitmix64`).
2. **PRNG xoshiro256++** — Generator periode $2^{256}-1$ berkecepatan tinggi untuk simulasi paralel (`ep_rng_next`).
3. **Inisialisasi State PRNG 256-bit** — Pengisian 4 kata 64-bit dari satu seed 64-bit secara deterministik (`ep_rng_seed`).
4. **Derivasi Seed Deterministik** — Pengikatan seed skenario, kebijakan, dan entitas bebas dari urutan thread (`ep_derive_seed`).
5. **Hashing FNV-1a 64-bit** — Verifikasi integritas bit-per-bit pada hasil skenario dan `6.555` berkas SVG (`ep_fnv1a64`).
6. **Katalog Peran Kanonis 22 × 15** — Pembangkitan `330` peran unik dengan cakupan `>= 3` entitas per peran (`ep_registry_init`).
7. **Audit Cakupan Registrasi** — Verifikasi nol peran menganggur, nol duplikasi jobdesk, dan tepat `34` entitas per ekosistem (`ep_registry_audit`).
8. **Penyaringan Ambang Viabilitas** — Uji kelayakan aksesi terhadap ambang viabilitas per kelas penyimpanan (`ep_eco_viability_pass`).
9. **Kehilangan Pengiriman Spesifik Ekosistem** — Estimasi kehilangan rantai dingin/pengiriman antarbank (`ep_eco_transit_loss_bp`).
10. **Pemulihan Viabilitas Regenerasi** — Pembaruan viabilitas lot yang sama setelah siklus regenerasi (`ep_eco_regen_recovery_bp`).
11. **Evaluasi Langkah Spesifik 30 Ekosistem** — Aturan viabilitas, laju peluruhan, kehilangan kirim, dan interval regenerasi (`ep_eco_eval_step`).
12. **Aturan Penyimpanan Tingkat Ekosistem** — Penetapan ambang minimum viabilitas, duplikat cadangan, dan kadensi uji (`ep_eco_get_storage_rule`).
13. **Benchmark Substantif 30 Ekosistem** — Validasi rasio pemenuhan terhadap benchmark kontrol masing-masing ekosistem (`ep_eco_benchmark_ok`).
14. **Keterbedaan Antar-Ekosistem** — Pengukuran jumlah ekosistem yang berbeda secara substantif (`ep_eco_distinct_count`).
15. **Konservasi Unit Lot Aksesi & Transfer** — Neraca integer independen asal dan rekonsiliasi transfer `transferred_out == transferred_in + transit_lost` (`ep_ledger_balanced`).
16. **Akumulasi Neraca Aman Overflow** — Penjumlahan multi-komponen dengan pemeriksaan konservasi (`ep_ledger_add`).
17. **Aritmetika Integer Aman 64-bit** — Penjagaan batas `INT64_MAX`/`INT64_MIN` dan perkalian 128-bit (`ep_add_i64`, `ep_mul_div_i64`).
18. **Dinamika Viabilitas Lot In-Place** — Penurunan viabilitas per langkah dan regenerasi berbasis ambang tanpa penciptaan unit fiktif (`ep_lot_step_viability`).
19. **Evaluasi Pasangan Terarah Berbasis Atribut** — Penentuan penawaran, penolakan viabilitas, transfer keluar/masuk, dan kehilangan (`ep_eval_pair`).
20. **Interaksi Terarah Semua-Pasangan ($N(N-1)$)** — Evaluasi graf lengkap terarah pada `1.020` entitas menjadi `1.039.380` pasangan (`ep_pair_table_build`).
21. **Audit Cakupan Berbasis Bitmap `1020²`** — Struktur bitset padat yang melacak pasangan teramati, hilang, dan diri di loop (`ep_bitmap_set`, `ep_bitmap_get`).
22. **Kontrol Negatif Berlubang (*Holed Pair Control*)** — Pengujian detektor bitmap dengan melubangi satu pasangan sehingga `missing_pairs == 1` (`ep_test_hole_negative_control`).
23. **Uji Sensitivitas Pasangan** — Verifikasi perubahan atribut entitas mengubah keluaran interaksi (`ep_test_pair_sensitivity`).
24. **Desain Faktorial Penuh 6 Faktor** — Eksplorasi `10 × 9 × 5 × 4 × 6 × 9 = 97.200` kombinasi parameter (`ep_build_factorial_jobs`).
25. **Paralelisme Lock-Free Atomic Work-Stealing** — Penjadwalan skenario ke `pthread` menggunakan indeks atomik (`ep_run_factorial_workers`).
26. **Zero Heap Allocation di Hot-Loop** — Penggunaan ulang bitmap per-pekerja tanpa alokasi memori di loop pasangan (`ep_hot_loop_alloc_count`).
27. **Audit Konservasi Lintas-Kebijakan** — Verifikasi kesetimbangan neraca agregat dan transfer per kebijakan (`ep_audit_policy_conservation`).
28. **Common Random Numbers (CRN)** — Pemakaian derau bersama antar-kebijakan untuk menurunkan varians kontras (`ep_run_crn_sentinel_study`).
29. **Uji-t Berpasangan & Ukuran Efek Cohen's d** — Uji signifikansi kontras `8` intervensi vs kontrol beserta besaran efek (`ep_paired_stats`).
30. **Lantai Galat Baku Anti-Vacuous** — Penandaan `hampa` bila `se < 1e-6`, `|t| > 1e3`, atau `|d| > 50` (`ep_paired_stats`).
31. **Kontrol Negatif Plasebo** — Pengacakan seed label pada `POL_0` untuk menguji efek nol menurut konstruksi (`ep_run_locked_hypotheses`).
32. **Matriks Sensitivitas Gangguan × Kebijakan** — Evaluasi paket seimbang `POL_8` vs kontrol pada seluruh `10` profil gangguan (`ep_run_disturbance_policy_matrix`).
33. **Statistik Robust Median & MAD** — Pengukuran median dan *Median Absolute Deviation* waktu eksekusi benchmark (`ep_compute_median_mad`).
34. **Validasi Trace Referensi Independen** — Pemeriksaan jumlah baris, langkah `0..629`, dan konservasi ledger pada trace (`ep_validate_reference_trace`).
35. **Pencegahan Kontraksi FMA (`-ffp-contract=off`)** — Konsistensi hasil floating-point `-O0` vs `-O2` pada `arm64` (`Makefile`).
36. **Visualisasi Polimorfik 6 Jenis Grafik SVG & Kunci SHA-256** — Penggambaran batang, garis, peta panas, sebar, matriks pasangan, dan jaringan serta pengikatan `SPEC.md` penuh (`ep_write_svgs`, `ep_write_results_json`).

---

## 10. Kesimpulan dan batasan

**HASIL**: Simulasi Epidosis lulus determinisme penuh pada skala `11e15` (`1,0170 s` median benchmark, `158,33 s` & `155,26 s` full run, `31,58 MB` puncak RSS, `0` alokasi hot-loop, `15/15 tercapai`, `6.555` hash SVG unik dalam `6` jenis grafik).
**BATAS MODEL**: Parameter aksesi, viabilitas, regenerasi, kapasitas, dan permintaan pertukaran merupakan konstruksi sintetis untuk studi mekanistik dan bukan data atau panduan operasional bank benih dunia nyata.

---

## 11. Referensi dan jejak bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/c/day015e_epidosis_c/SPEC.md) (`b3ed140fbc1b16e4a3757a35d981030067cb76c7ba67bd8650c7450a6a096c2b`).
- Hasil teraudit: [`results.json`](../../outputs/day015e/results.json), [`scenarios_all.csv.gz`](../../outputs/day015e/scenarios_all.csv.gz), [`svgs_all.tar.gz`](../../outputs/day015e/svgs_all.tar.gz).
- Pelajaran audit yang diterapkan: bitmap pasangan nyata (`C03`), ledger asal & transfer independen (`C05`), tuas `8/8` kebijakan hidup (`C13`), `6` jenis SVG ber-hash unik & ukuran beragam (`C10`), arsip berlingkup sesi `015e` (`SIM-09`), dan SHA-256 penuh `SPEC.md` (`C14`).
