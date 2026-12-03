# Penjelasan Proyek `day015a`: Hanse — Federasi Penjadwalan Dermaga dan Jalur Pelayaran Antar-Pelabuhan Sintetis (C11)

## 1. Identitas dan ringkasan proyek

- **ID Sesi**: `day015a` (`2026-12-04` WITA, sesi ke-103 repositori, konsep `S01`)
- **Nama Proyek**: `Hanse` (`projects/c/day015a_hanse_c/`)
- **Jenis / Bahasa**: `sim` / `C11` (`Apple clang 16.0.0`, `arm64`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthread` tanpa dependensi eksternal)
- **Ringkasan Tujuan**: Memodelkan penjatahan slot sandar-jam, kecocokan kapal-dermaga, antrean jangkar (*bunching*), dan keterlambatan berantai antar-pelabuhan pada `680` entitas, `220` peran, `20` ekosistem, `64.800` skenario faktorial, `461.720` pasangan terarah per skenario, `420` langkah, dan `110` tahap.
- **Cek Duplikasi**: Pencarian pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` untuk kata kunci `pelabuhan`, `dermaga`, `berth`, `kapal`, dan `pelayaran` menghasilkan **0** tumpang tindih dengan proyek sebelumnya (`10h` membahas rantai dingin ikan pesisir, bukan penjadwalan dermaga).

---

## 2. Masalah dan tujuan

**FAKTA**: Proyek menjawab bagaimana kebijakan intervensi (`POL_0`–`POL_8`) memengaruhi tingkat keterpakaian slot sandar-jam, waktu tunggu rata-rata kapal, rasio *bunching* di jangkar, dan puncak antrean di bawah `10` profil gangguan dan `9` rezim kedalaman/pasang surut.
**BATAS MODEL**: Seluruh pelabuhan, kapal, tarif, dan metrik bersifat 100% sintetis dan tidak merepresentasikan operasi kepelabuhanan dunia nyata.

---

## 3. Apa yang dikerjakan proyek

Simulator C11 menjalankan grid faktorial `64.800` skenario (`10 × 9 × 5 × 4 × 4 × 9`) secara paralel lewat `pthread`, mengevaluasi seluruh `461.720` pasangan terarah `(i, j)` per skenario dengan audit bitmap, menjalankan studi *Common Random Numbers* (CRN) `40` replikat untuk `9` kebijakan dan `3` hipotesis tunggal + `1` plasebo, serta menulis `scenarios_all.csv.gz`, `svgs_all.tar.gz` (`4.370` SVG), trace referensi, dan `results.json`.

---

## 4. Uraian kode

- [`Makefile`](../../projects/c/day015a_hanse_c/Makefile): Mengatur kompilasi `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, menghitung baris logika (`1.851`) dan SHA-256 `SPEC.md`, serta menyediakan target `selftest`, `small`, `run`, `bench`, `workers`, `verify`.
- [`include/rng.h`](../../projects/c/day015a_hanse_c/include/rng.h) & [`src/rng.c`](../../projects/c/day015a_hanse_c/src/rng.c): `hs_splitmix64_next`, `hs_xoshiro256_init`, `hs_xoshiro256_next`, `hs_xoshiro256_range`, `hs_derive_seed`, `hs_fnv1a64`.
- [`include/registry.h`](../../projects/c/day015a_hanse_c/include/registry.h) & [`src/registry.c`](../../projects/c/day015a_hanse_c/src/registry.c): `hs_registry_init`, `hs_registry_audit`, `hs_get_ecosystem` (`680` entitas, `220` peran, `20` ekosistem).
- [`include/eco_rules.h`](../../projects/c/day015a_hanse_c/include/eco_rules.h) & [`src/eco_rules.c`](../../projects/c/day015a_hanse_c/src/eco_rules.c): `hs_eco_apply_rule`, `hs_verify_all_20_eco_rules` (aturan unik untuk 20 ekosistem).
- [`include/model.h`](../../projects/c/day015a_hanse_c/include/model.h) & [`src/model.c`](../../projects/c/day015a_hanse_c/src/model.c): `hs_add_i64`, `hs_mul_div_i64`, `hs_ledger_balanced`, `hs_eval_pair`, `hs_verify_model_fixtures_and_negatives`.
- [`include/pairs.h`](../../projects/c/day015a_hanse_c/include/pairs.h) & [`src/pairs.c`](../../projects/c/day015a_hanse_c/src/pairs.c): `hs_pair_table_build`, `hs_bitmap_clear`, `hs_bitmap_set`, `hs_bitmap_get`, `hs_run_all_pairs_scenario`, `hs_test_holed_pair_negative_control`, `hs_test_pair_entity_sensitivity`.
- [`include/scenarios.h`](../../projects/c/day015a_hanse_c/include/scenarios.h) & [`src/scenarios.c`](../../projects/c/day015a_hanse_c/src/scenarios.c): `hs_build_factorial_jobs`, `hs_run_factorial_workers`, `hs_hash_scenario_results`, `hs_hot_loop_alloc_reset`, `hs_hot_loop_alloc_count`.
- [`include/stats.h`](../../projects/c/day015a_hanse_c/include/stats.h) & [`src/stats.c`](../../projects/c/day015a_hanse_c/src/stats.c): `hs_paired_stats`, `hs_run_crn_sentinel_study`, `hs_run_locked_hypotheses`.
- [`include/audit.h`](../../projects/c/day015a_hanse_c/include/audit.h) & [`src/audit.c`](../../projects/c/day015a_hanse_c/src/audit.c): `hs_audit_all_scenarios`.
- [`include/stages.h`](../../projects/c/day015a_hanse_c/include/stages.h) & [`src/stages.c`](../../projects/c/day015a_hanse_c/src/stages.c): `hs_run_all_110_stages`.
- [`include/validation.h`](../../projects/c/day015a_hanse_c/include/validation.h) & [`src/validation.c`](../../projects/c/day015a_hanse_c/src/validation.c): `hs_run_full_validation`.
- [`include/output.h`](../../projects/c/day015a_hanse_c/include/output.h) & [`src/output.c`](../../projects/c/day015a_hanse_c/src/output.c): `hs_write_scenarios_and_samples`, `hs_write_svgs_4370`, `hs_write_gallery_html`, `hs_write_reference_and_sentinel_trace`, `hs_write_ecosystems_csv`, `hs_write_audits_json`, `hs_write_results_json`, `hs_finalize_results`.
- [`src/main.c`](../../projects/c/day015a_hanse_c/src/main.c) & [`tests/selftest.c`](../../projects/c/day015a_hanse_c/tests/selftest.c): Titik masuk CLI dan satu executable tes `selftest`.

---

## 5. Metode dan alur kerja

1. **Inisialisasi & Kunci SPEC**: `SPEC.md` dikunci sebelum eksekusi (`be3efed39a81cf87cf785712dde73e1700fe17fab44e713a28037881bb0c3cd5`).
2. **Pemrosesan All-Pairs**: Setiap skenario memanggil `hs_run_all_pairs_scenario` pada `461.720` pasangan berarah, menandai bitmap 680² bit, dan menjumlahkan komponen neraca secara terpisah (`offered == used + diverted + rejected + lost + queued`).
3. **CRN & Hipotesis**: `hs_run_crn_sentinel_study` dan `hs_run_locked_hypotheses` mengevaluasi `40` replikat CRN per kebijakan dengan lantai `SE >= 1e-6`.
4. **Verifikasi & Finalisasi**: `make run` menghasilkan CSV/SVG/trace, lalu `make verify` memverifikasi arsip `.tar.gz` dan `.csv.gz` bit-per-bit sebelum `finalize` menandai `C14` `tercapai`.

---

## 6. Output yang ditargetkan

- `outputs/day015a/scenarios_all.csv.gz` (`64.800` baris + `60` sampel `samples/sc_*.csv`).
- `outputs/day015a/svgs_all.tar.gz` (`4.370` SVG valid XML `<= 15.360` byte + `24` sampel terlacak).
- `outputs/day015a/traces/trace_all_015a.csv.gz` (`468` baris trace referensi & sentinel).
- `outputs/day015a/results.json` (`15` kriteria, `9` ringkasan CRN, `20` rasio ekosistem).

---

## 7. Status pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=680 role=220 eco=20 steps=420 stages=110 sc=64800` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 eco_min=34 dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `checked=64800 miss=0 self=0 hole=1 sens=ok` |
| `C04_ReferenceTrace` | `tercapai` | `trace_rows=468 steps=420` |
| `C05_SlotLedger` | `tercapai` | `unbalanced=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=ok neg=ok eco_rules=20/20` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct_eco=20/20` |
| `C09_DeterminismParity` | `tercapai` | `worker_parity=true hash=b0198c1aad1edd64` |
| `C10_OutputVolumes` | `tercapai` | `rows=64800 svgs=4370 max_b=500 manifest=71588` |
| `C11_NoConstantColumns` | `tercapai` | `const_cols=0` |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=0 se_floor=1e-06` |
| `C13_CRNAndHypotheses` | `sebagian` | `sig=4/8 a=1(t=-31.52) b=1(t=-43.18) c=1(t=-8.13) plac=1(t=-1.41)` |
| `C14_ArchiveAndSchema` | `tercapai` | `merge_scenarios=OK bundle_svgs=OK` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical=1851 total=2118 loop_allocs=0` |

---

## 8. Jika belum tercapai atau belum diketahui

- **FAKTA**: `C13_CRNAndHypotheses` berstatus `sebagian` karena pada metrik agregat `used_ratio`, hanya `4/8` kebijakan intervensi (`POL_1`, `POL_5`, `POL_7`, `POL_8`) yang melampaui ambang `>= 3 SE` terhadap `POL_0`, sementara `POL_2`, `POL_3`, `POL_4`, dan `POL_6` terutama bekerja pada panjang antrean, waktu tunggu, pengalihan, dan *bunching* (ketiga hipotesis tunggal `C13a`, `C13b`, `C13c` serta plasebo `C13d` seluruhnya lulus).
- **ASUMSI**: Kebijakan penetapan harga kemacetan (`POL_2`) dan *virtual arrival* (`POL_6`) memang dirancang untuk menekan kemacetan jangkar daripada menaikkan kapasitas sandar total.
- **Deviasi**: Tidak ada deviasi terhadap skala `11e`, flag kompilasi `C-02`, maupun skema `SIM-06`.

---

## 9. Landasan teori (24 butir)

1. **Generator Bilangan Acak SplitMix64** — Fungsi pencampur bit 64-bit sebagai seeder independen untuk menginisialisasi status tanpa korelasi antar-skenario (`hs_splitmix64_next`).
2. **PRNG xoshiro256++** — Generator periode $2^{256}-1$ berkecepatan tinggi dengan rotasi dan XOR-shift untuk simulasi Monte Carlo paralel (`hs_xoshiro256_next`).
3. **Rejection Sampling Tanpa Bias Modulo** — Pemetaan bilangan acak ke rentang `[0, bound)` dengan membuang nilai di bawah ambang sisa bagi (`hs_xoshiro256_range`).
4. **Derivasi Seed Deterministik** — Pencampuran seed induk dengan ID skenario dan entitas agar urutan eksekusi paralel tidak memengaruhi hasil (`hs_derive_seed`).
5. **Hashing FNV-1a 64-bit** — Fungsi hash non-kriptografis untuk memverifikasi kesamaan bit hasil lintas worker dan antar-run (`hs_fnv1a64`).
6. **Penjadwalan Slot Sandar-Jam (*Berth Scheduling*)** — Alokasi kapasitas dermaga diskret per jam dengan batasan panjang, kedalaman alur, dan jendela waktu (`hs_eval_pair`).
7. **Antrean Kapal Bergelombang (*Vessel Bunching*)** — Akumulasi kedatangan acak dan gangguan cuaca yang memicu kepadatan area labuh jangkar (`bunch_bp` di `hs_eval_pair`).
8. **Konservasi Aliran Integer (Neraca Slot)** — Persamaan kesetimbangan diskret `offered == used + diverted + rejected + lost + queued` yang diaudit independen (`hs_ledger_balanced`).
9. **Aritmetika Aman Overflow 64-bit** — Penjagaan batas `INT64_MAX`/`INT64_MIN` sebelum penjumlahan dan perkalian-pembagian (`hs_add_i64`, `hs_mul_div_i64`).
10. **Interaksi Terarah Semua-Pasangan ($N(N-1)$)** — Evaluasi graf lengkap terarah pada `680` entitas menjadi `461.720` pasangan per skenario (`hs_pair_table_build`).
11. **Audit Cakupan Berbasis Bitmap 680²** — Struktur bitset padat yang melacak pasangan teramati, hilang, dan pasangan-diri di dalam loop nyata (`hs_bitmap_set`, `hs_bitmap_get`).
12. **Kontrol Negatif Berlubang (*Holed Pair Control*)** — Pengujian kesadaran detektor dengan sengaja menghilangkan satu pasangan untuk memverifikasi `missing_pairs == 1` (`hs_test_holed_pair_negative_control`).
13. **Desain Faktorial Penuh 6 Faktor** — Eksplorasi sistematis `10 × 9 × 5 × 4 × 4 × 9 = 64.800` kombinasi parameter (`hs_build_factorial_jobs`).
14. **Common Random Numbers (CRN)** — Pemakaian urutan derau yang sama antar-kebijakan untuk memperkecil varians selisih berpasangan (`hs_run_crn_sentinel_study`).
15. **Uji-t Berpasangan & Ukuran Efek Cohen's d** — Pengukuran signifikansi kontras kebijakan terhadap kontrol beserta rasio besaran efek (`hs_paired_stats`).
16. **Lantai Galat Baku Anti-Vacuous** — Penandaan `hampa` ketika varians stokastik terlalu kecil (`se < 1e-6`) atau statistik ekstrem (`|t| > 1e3`, `|d| > 50`) di `hs_paired_stats`.
17. **Kontrol Negatif Plasebo** — Pengacakan label pada kebijakan yang sama untuk memastikan efek nol menurut konstruksi (`C13d` di `hs_run_locked_hypotheses`).
18. **Kedatangan Virtual (*Virtual Arrival*)** — Penyesuaian kecepatan pelayaran saat dermaga penuh untuk mengurangi waktu tunggu di jangkar (`POL_6` di `hs_eval_pair`).
19. **Penetapan Harga Kemacetan (*Congestion Pricing*)** — Tarif dinamis untuk meratakan puncak antrean kapal (`POL_2` di `hs_eval_pair`).
20. **Paralelisme Lock-Free Atomic Work-Stealing** — Pembagian tugas skenario antar-thread `pthread` memakai indeks atomik tanpa penguncian berat (`hs_worker_fn`).
21. **Zero Heap Allocation di Hot-Loop** — Penggunaan ulang bitmap dan buffer per-pekerja untuk mencegah fragmentasi memori (`hs_hot_loop_alloc_count`).
22. **Pencegahan Kontraksi FMA (`-ffp-contract=off`)** — Penjaminan kesamaan hasil floating-point antara `-O0` dan `-O2` pada arsitektur `arm64` (`Makefile`).
23. **Arsip Deterministik Gzip & Tar PAX** — Penghapusan timestamp/uid/gid (`mtime=0`, `uid=0`, `gid=0`) agar verifikasi bit-per-bit stabil (`merge_scenarios.py`, `bundle_svgs.py`).
24. **Kunci Spesifikasi Kriptografis SHA-256** — Pengikatan `SPEC.md` ke `results.json` untuk mencegah perubahan ambang pasca-eksekusi (`HS_SPEC_SHA256` di `hs_write_results_json`).

---

## 10. Kesimpulan dan batasan

**HASIL**: Simulasi Hanse berjalan deterministik (`42,02 s` median benchmark, `43,73 s` & `43,82 s` full run, `18,05 MB` puncak RSS, `0` alokasi hot-loop, `14 tercapai`, `1 sebagian`, `0 hampa`).
**BATAS MODEL**: Parameter biaya, kedalaman pasang surut, dan elastisitas kebijakan merupakan konstruksi sintetis; hasil tidak dapat digeneralisasi ke pelabuhan sungguhan.

---

## 11. Referensi dan jejak bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/c/day015a_hanse_c/SPEC.md) (`be3efed39a81cf87cf785712dde73e1700fe17fab44e713a28037881bb0c3cd5`).
- Hasil teraudit: [`results.json`](../../outputs/day015a/results.json), [`scenarios_all.csv.gz`](../../outputs/day015a/scenarios_all.csv.gz), [`svgs_all.tar.gz`](../../outputs/day015a/svgs_all.tar.gz).
- Penerapan pelajaran audit: bitmap pasangan nyata (`C03`), ledger independen (`C05`), anti-vacuous & SE-floor (`C12`), SHA-256 penuh `SPEC.md` (`C14`), plasebo nol (`C13d`), dan pelaporan jujur status `sebagian` pada `C13`.
