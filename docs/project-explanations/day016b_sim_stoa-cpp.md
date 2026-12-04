# Stoa: Simulasi Federasi Pinjam-Antar Perpustakaan Sintetis (C++20, Sim S08, Skala 11e15)

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day016b` (`sesi 110`, `2026-12-05` WITA)
- **Topik & Konsep**: Simulasi federasi pinjam-antar perpustakaan sintetis (**Stoa**, konsep `S08`)
- **Jenis & Bahasa**: `sim` dalam **C++20** (`Apple clang 16.0.0`, `arm64-apple-darwin27.0.0`, flag `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude`, `0` peringatan)
- **Skala (`11e15`)**: `1.020` entitas (`ENT_0000`–`ENT_1019`), `330` peran kanonis (`22` keluarga × `15`), `30` ekosistem (`34` entitas per ekosistem), `630` langkah waktu, `165` tahap (`S001`–`S165`), `1.039.380` pasangan berarah per skenario, dan `97.200` skenario faktorial.
- **Ringkasan Eksekusi (FAKTA)**: Dua *full run* pada `8` worker menghasilkan hash CSV identik bit-demi-bit `det_csv_fnv1a = 5845aefc4e74f563`, `run1_hash = 5845aefc4e74f563`, `run2_hash = 5845aefc4e74f563`, `small_csv_fnv1a = b4b21409391d10e4` (`57,3229 s` dan `54,1832 s`; puncak RSS `23,97 MB`). Seluruh **`15/15` kriteria berstatus `tercapai`** dan `0` kolom konstan maupun flag `hampa`.

## 2. Masalah dan Tujuan

### Pertanyaan yang Dijawab
1. Bagaimana dinamika antrean tahanan (*hold queue*), keausan salinan fisik eksponensial, dan *drift* katalog bersama memengaruhi rasio pemenuhan (`filled_ratio`), waktu tunggu (`wait_mean`), rasio kehilangan/kerusakan (`damage_loss_ratio`), dan rasio salinan hantu (`phantom_hold_ratio`) lintas 30 ekosistem sintetis?
2. Apakah 8 tuas kebijakan (`POL_1`–`POL_8`) terhadap kontrol (`POL_0`) benar-benar hidup secara mekanistik, termasuk *trade-off* non-monoton pada `POL_2` (masa pinjam pendek menaikkan `filled_ratio` sekaligus menaikkan `damage_loss_ratio` dan biaya penanganan)?

### Pembeda dari Sesi Sebelumnya & Cek Duplikasi
- **Cek Duplikasi (FAKTA)**: Pencarian `grep -rnEi "perpustakaan|library|pinjam-antar|interlibrary|antrean tahanan|hold queue|stoa"` di `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menghasilkan `0` proyek domain perpustakaan atau pinjam-antar sebelumnya (hanya kecocokan *noise* seperti `standard library`).
- **Pembeda Domain**: `16a Cursus` memodelkan pos relai hub-spoke (paket bergerak antar-simpul); `15e Epidosis` memodelkan bank benih (viabilitas & regenerasi); `15f Kleroterion` memodelkan penjatahan bipartit acak; sedangkan **`16b Stoa`** memodelkan **satu salinan fisik buku yang dipinjam bergantian, antrean tahanan berprioritas dengan batas tunggu, katalog bersama yang mengalami jalan acak *drift* (menghasilkan salinan hantu), serta keausan eksponensial per pinjaman hingga penarikan atau kehilangan**.

### BATAS MODEL
Seluruh entitas, judul, anggota, parameter keausan, *drift* katalog, benchmark, dan keluaran adalah **100% sintetis**. Hasil bukan data empiris dan **bukan** nasihat pengelolaan perpustakaan atau kebijakan publik dunia nyata.

## 3. Apa yang Dikerjakan Proyek

Proyek [day016b_stoa_cpp](../../projects/cpp/day016b_stoa_cpp/README.md) membangun simulator federasi pinjam-antar perpustakaan C++20 mandiri (*standard library* + `std::thread`) yang:
- Membangkitkan registri kanonis (`1.020` entitas, `330` peran ber-jobdesk unik, `30` ekosistem) secara deterministik saat *runtime*.
- Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)` (`i != j`) per skenario dengan audit bitmap `1020²` bit (`observed_pairs = 1039380`, `missing_pairs = 0`, `self_pairs = 0` sesuai `SIM-11`).
- Menjalankan simulasi 630 langkah untuk seluruh `97.200` skenario grid faktorial (`10 × 9 × 5 × 4 × 6 × 9`) secara paralel di `1/2/4/8` worker dengan paritas bit-identik.
- Menghasilkan `scenarios_all.csv.gz` (`5,4 MB`), `60` sampel `sc_00000.csv`–`sc_00059.csv`, `trace_all_016b.csv.gz`, `6.555` SVG dalam `6` jenis grafik (`svgs_all.tar.gz`, `1,1 MB`), `165` tahap (`105.555` entri manifest logis), dan `results.json` (`7,9 KB`).

## 4. Uraian Kode

| Berkas | Tanggung Jawab & Simbol Nyata |
|---|---|
| [include/types.hpp](../../projects/cpp/day016b_stoa_cpp/include/types.hpp) | Konstanta skala `11e15`, enum `PolicyId`, `DisturbanceId`, `QueueRuleId`, struct `Ledger`, `ScenarioMetrics`, `AllPairsResult`. |
| [include/rng.hpp](../../projects/cpp/day016b_stoa_cpp/include/rng.hpp), [src/rng.cpp](../../projects/cpp/day016b_stoa_cpp/src/rng.cpp) | `SplitMix64`, `Xoshiro256pp`, `ZipfSampler::sample_title`, aproksimasi deterministik `det_exp`, `det_log`, `det_sqrt`, `det_pow`, `pair_mix_hash`, `fnv1a_bytes`. |
| [src/registry.cpp](../../projects/cpp/day016b_stoa_cpp/src/registry.cpp) | `Registry::build`, `Registry::audit` untuk 330 peran (`>= 3` entitas/peran), 30 ekosistem, 1.020 entitas. |
| [src/catalog.cpp](../../projects/cpp/day016b_stoa_cpp/src/catalog.cpp) | `CatalogSync::apply_drift_step`, `CatalogSync::reconcile_sync`, `CatalogSync::is_phantom_hit`. |
| [src/queue.cpp](../../projects/cpp/day016b_stoa_cpp/src/queue.cpp) | `HoldQueue::enqueue_request`, `HoldQueue::advance_and_dispatch`, `HoldQueue::select_best_index` tanpa alokasi heap. |
| [src/wear.cpp](../../projects/cpp/day016b_stoa_cpp/src/wear.cpp) | `WearEngine::apply_loan_wear`, `WearEngine::should_withdraw`, `WearEngine::maintain_and_reconcile`. |
| [src/pairs.cpp](../../projects/cpp/day016b_stoa_cpp/src/pairs.cpp) | `PairNetwork::init_from_registry` (SoA), `eval_all_pairs` (1.039.380 pasangan, bitmap, kontrol lubang, `self_pairs = 0`). |
| [src/model.cpp](../../projects/cpp/day016b_stoa_cpp/src/model.cpp) | `resolve_policy_levers`, `simulate_scenario` (630 langkah, 10 gangguan, 9 kebijakan, jalur `placebo_zero_label`). |
| [src/scenarios.cpp](../../projects/cpp/day016b_stoa_cpp/src/scenarios.cpp) | `build_factorial_grid` (97.200 skenario), `run_scenarios_parallel` (`std::thread`). |
| [src/stats.cpp](../../projects/cpp/day016b_stoa_cpp/src/stats.cpp) | `compute_stats_report`, `compute_paired_contrast` (CRN 30 makro-replikat, H1–H3, plasebo, anti-vacuous). |
| [src/audit.cpp](../../projects/cpp/day016b_stoa_cpp/src/audit.cpp) | `run_hand_fixtures`, `audit_reference_trace`, `audit_all_rows`. |
| [src/stages.cpp](../../projects/cpp/day016b_stoa_cpp/src/stages.cpp) | `run_all_165_stages` (`S001`–`S165`, `105.555` entri manifest). |
| [src/report_svg.cpp](../../projects/cpp/day016b_stoa_cpp/src/report_svg.cpp) | `generate_svg_suite` (6.555 SVG valid XML dalam 6 jenis grafik berbeda). |
| [src/output.cpp](../../projects/cpp/day016b_stoa_cpp/src/output.cpp), [src/main.cpp](../../projects/cpp/day016b_stoa_cpp/src/main.cpp) | `write_scenarios_csv`, `run_small_mode`, `run_full_mode`, `run_bench_mode`, `run_workers_parity`, `run_finalize`. |
| [tests/selftest.cpp](../../projects/cpp/day016b_stoa_cpp/tests/selftest.cpp) | `int main()` tunggal menguji PRNG, registri, bitmap + lubang + sensitivitas, fixture, `loop_allocs == 0`, plasebo bit-identik, paritas 1 vs 4. |

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
    A["Registry::build (1020 ent, 330 role, 30 eco)"] --> B["build_factorial_grid (97200 skenario)"]
    B --> C["run_scenarios_parallel (std::thread 1/2/4/8)"]
    C --> D["eval_all_pairs (1039380 pasangan, bitmap)"]
    D --> E["simulate_scenario (630 langkah: Zipf, CatalogSync, HoldQueue, WearEngine)"]
    E --> F["write_scenarios_csv + samples + trace + 6555 SVGs + 165 stages"]
    F --> G["gzip + bundle_svgs verify + merge_scenarios verify"]
    G --> H["run_finalize -> results.json"]
```

- **Neraca Unit Salinan-Pinjam (FAKTA)**: `requested = filled_local + filled_interlibrary + queued_end + rejected + failed_damaged_or_lost`, dihitung independen dengan `residual() == 0` di seluruh `97.200` skenario; `phantom_hits` dicatat terpisah dan tidak pernah mengisi permintaan.
- **ASUMSI**: Permintaan judul mengikuti distribusi Zipf terpotong 16 tier; keausan salinan bersifat multiplikatif eksponensial per pinjaman; *drift* katalog mengikuti jalan acak terikat yang dikoreksi 85% setiap `sync_period`.

## 6. Output yang Ditargetkan

Target `SPEC.md` (terkunci SHA-256 `b19e1fed2400d155f9b32da03b81bcf72e9a1b65f7c567f97bab45afff513ef8`): `1.020` entitas, `330` peran (`>= 3` entitas/peran), `30` ekosistem, `97.200` skenario, `1.039.380` pasangan/skenario (`self_pairs = 0`), `630` langkah, `165` tahap, `>= 6.555` SVG (`<= 15.360` B, `>= 6` jenis grafik), `>= 105.470` entri manifest, `>= 2.775` baris logika C++, `0` alokasi heap hot-loop, `0` kolom metrik konstan, `8/8` tuas kebijakan hidup termasuk *trade-off* `POL_2`, dan `15` kriteria terukur.

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020`, `role=330`, `eco=30`, `steps=630`, `stages=165`, `sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0`, `min_role=3`, `eco=34`, `dup=0` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0`, `missing=0`, `self_pairs=0`, lubang `missing=1` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true`, `trace_all_016b.csv.gz` (`1,9 KB`) |
| `C05_CopyLoanLedger` | `tercapai` | `ledger_failures=0` di seluruh `97.200` skenario |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0`, `oob=0` |
| `C07_HandFixtures` | `tercapai` | `hand_fixtures_ok=true` (antrean, keausan, katalog, pinjam-antar) |
| `C08_EcosystemDistinct` | `tercapai` | `30/30` ekosistem memiliki profil benchmark berbeda |
| `C09_DeterminismParity` | `tercapai` | `det_csv_fnv1a = run1_hash = run2_hash = 5845aefc4e74f563`, `small_csv_fnv1a = b4b21409391d10e4`, `workers 1/2/4/8 = a10e8abf26ea8c42` |
| `C10_OutputVolumes` | `tercapai` | `97.200` baris, `6.555` SVG (`6` jenis, `1.392–5.179` B, `6.555` hash unik), `105.555` entri manifest |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` pada 8 kolom metrik |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=[]`, seluruh `se >= 1e-6`, `|t| <= 1e3`, `|d| <= 50` |
| `C13_CRNAndHypotheses` | `tercapai` | `H1(POL_1 phantom) t=-12.53`, `H2(POL_3 wear) t=-16.63`, `H3(POL_2 trade-off) fill_t=10.22 & wear_t=14.68`, `plac_t=0.00` |
| `C14_ArchiveAndSchema` | `tercapai` | `bundle_svgs.py verify 016b` OK, `merge_scenarios.py verify 016b` OK, `spec_lock_hash` cocok |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical_cpp_lines=2789`, `total_cpp_lines=3236`, `loop_allocs=0`, uji `/tmp` & `-O0` vs `-O2` identik (`b4b21409391d10e4`), domain-spesifik `94,9%–95,9%` |

## 8. Analisis Trade-Off Kebijakan & Penerapan Pelajaran Audit

- **HASIL Kebijakan (`8/8` Hidup)**: Seluruh 8 intervensi menghasilkan perubahan nyata terhadap `POL_0` (`filled_ratio = 0.5295`, `damage_loss_ratio = 0.0890`, `phantom_hold_ratio = 0.1001`, `wait_mean = 13.39`):
  - `POL_1` menurunkan `phantom_hold_ratio` ke `0.0204` (`t = -12.53`);
  - `POL_2` menaikkan `filled_ratio` ke `0.6275` (`t = +10.22`) **sekaligus** menaikkan `damage_loss_ratio` ke `0.1176` (`t = +14.68`) dan biaya `0.9056` vs `0.6336` (**trade-off non-monoton**);
  - `POL_3` menurunkan `damage_loss_ratio` ke `0.0459` (`t = -16.63`);
  - `POL_4` menurunkan `wait_mean` ke `8.65` dan menaikkan `filled_ratio` ke `0.5943` (`t = +16.80`);
  - `POL_5` menaikkan `filled_ratio` ke `0.5487` (`t = +5.63`);
  - `POL_6` menaikkan `filled_ratio` ke `0.6026` (`t = +35.41`, sebab mekanistik: pembatasan pinjam berlebih menekan kejenuhan antrean sehingga lebih banyak permintaan terselesaikan sebelum kedaluwarsa, dengan varians antar-replikat nyata `se = 0.002065`);
  - `POL_7` menaikkan `filled_ratio` ke `0.5907` (`t = +13.08`);
  - `POL_8` seimbang (`filled = 0.5691`, `dmg = 0.0740`, `phan = 0.0405`, `wait = 11.61`), tidak otomatis terbaik pada metrik mana pun.
- **Pelajaran Audit & Deviasi**: Seluruh `SIM-11`..`SIM-15` diterapkan penuh (`self_pairs=0`, sinkronisasi `det_csv_fnv1a == run1_hash == run2_hash` + `small_csv_fnv1a`, plasebo bit-identik `SIM-13`, `>= 94,9%` domain-spesifik + `6` jenis SVG `SIM-14`, `OUT_DIR ?= out` portabel di `/tmp` `SIM-15`). **Deviasi**: tidak ada deviasi terhadap standar `UMUM.md`/`SIM.md`/`BAHASA_CPP.md`.

## 9. Landasan Teori (36 Poin)

1. **PRNG SplitMix64** — Pencampur bit 64-bit berperiode $2^{64}$ untuk menginisialisasi status generator utama secara independen (`SplitMix64::next_u64`, `src/rng.cpp`).
2. **PRNG xoshiro256++** — Generator keadaan 256-bit cepat dengan rotasi dan pergeseran (`Xoshiro256pp::next_u64`, `src/rng.cpp`) untuk aliran acak skenario.
3. **Hashing FNV-1a 64-bit** — Fungsi hash non-kriptografis deterministik untuk audit CSV, SVG, dan paritas worker (`fnv1a_bytes`, `src/rng.cpp`).
4. **Transformasi Invers Eksponensial** — Pembangkitan peubah acak eksponensial melalui $-\ln(U)/\lambda$ (`Xoshiro256pp::exp_sample`, `src/rng.cpp`).
5. **Metode Polar Marsaglia** — Pembangkitan peubah normal baku deterministik tanpa `<random>` (`Xoshiro256pp::normal_sample`, `src/rng.cpp`).
6. **Aproksimasi `det_exp` & `det_log` Deterministik** — Reduksi rentang $\ln 2$ dan deret Taylor/Pade buatan sendiri (`det_exp`, `det_log`, `src/rng.cpp`) menjamin paritas `-O0` vs `-O2`.
7. **Distribusi Zipf Ekor Berat** — Hukum pangkat $p(k) \propto k^{-\alpha}$ untuk popularitas judul buku lintas 9 rezim (`ZipfSampler::init`, `ZipfSampler::sample_title`, `src/rng.cpp`).
8. **Common Random Numbers (CRN)** — Pemakaian benih identik per blok `(d,z,w,c,r)` untuk seluruh 9 kebijakan mengurangi varians pembanding (`build_factorial_grid`, `src/scenarios.cpp`).
9. **Uji-t Berpasangan CRN** — Statistik $t = \bar{d} / (\text{SD}(d)/\sqrt{R})$ atas $R=30$ makro-replikat seimbang (`compute_paired_contrast`, `src/stats.cpp`).
10. **Ukuran Efek Cohen's $d_z$** — Rasio selisih rerata terhadap simpangan baku pasangan $\bar{d}/\text{SD}(d)$ (`compute_paired_contrast`, `src/stats.cpp`).
11. **Lantai Galat Baku (Anti-Vacuous)** — Penolakan klaim signifikan bila $\text{SE} < 10^{-6}$ atau $|t| > 10^3$ (`STAT_SE_FLOOR`, `src/stats.cpp`).
12. **Kontrol Negatif Plasebo (`SIM-13`)** — Jalur label-nol dengan konsumsi PRNG identik kontrol (`simulate_scenario(..., true)`, `tests/selftest.cpp`).
13. **Antrean Tahanan (*Hold Queue*) Berbatas** — Buffer kapasitas tetap `MAX_QUEUE_SLOTS = 256` tanpa alokasi heap (`HoldQueue::enqueue_request`, `src/queue.cpp`).
14. **Penjadwalan FIFO** — Prioritas berdasarkan umur antrean terlama (`QueueRuleId::R0_FIFO`, `src/queue.cpp`).
15. **Penjadwalan *Shortest-Wait* (EDF)** — Prioritas berdasarkan sisa waktu tunggu terkecil `max_wait - age_steps` (`QueueRuleId::R1_ShortestWait`, `src/queue.cpp`).
16. **Prioritas Lokal-Pertama** — Mendahulukan pemenuhan lokal sebelum pinjam-antar (`QueueRuleId::R2_LocalFirst`, `src/queue.cpp`).
17. **Prioritas Kelangkaan Judul** — Mendahulukan tier judul berstok fisik rendah (`QueueRuleId::R3_RarityPriority`, `src/queue.cpp`).
18. **Pengelompokan Kolektif (*Batching*)** — Prioritas gabungan untuk pra-pemesanan sekolah/komunitas (`QueueRuleId::R4_SchoolCommunityBatch`, `POL_7`, `src/queue.cpp`).
19. **Penyeimbangan Adaptif Pinjam-Antar** — Kombinasi skor prioritas dan umur tunggu (`QueueRuleId::R5_AdaptiveInterlibrary`, `src/queue.cpp`).
20. **Penuaan dan Kedaluwarsa Antrean** — Penghapusan permintaan yang melewati `max_wait` menjadi `rejected` (`HoldQueue::advance_and_dispatch`, `src/queue.cpp`).
21. **Peluruhan Kondisi Eksponensial** — Model keausan fisik $c_{t+1} = c_t \exp(-\lambda_{\text{eff}})$ per peminjaman (`WearEngine::apply_loan_wear`, `src/wear.cpp`).
22. **Ambang Penarikan Salinan** — Penarikan fisik bila kondisi jatuh di bawah `withdraw_threshold = 0.24` (`WearEngine::should_withdraw`, `src/wear.cpp`).
23. **Pemeliharaan dan Penjilidan Preventif** — Pemulihan kondisi periodik pada salinan rentan (`WearEngine::maintain_and_reconcile`, `POL_3`, `src/wear.cpp`).
24. **Jalan Acak *Drift* Katalog** — Akumulasi ketidaksinkronan antara catatan katalog dan stok fisik (`CatalogSync::apply_drift_step`, `src/catalog.cpp`).
25. **Rekonsiliasi Sinkronisasi Periodik** — Koreksi 85% *drift* tiap `sync_period` langkah (`CatalogSync::reconcile_sync`, `POL_1`, `src/catalog.cpp`).
26. **Deteksi Salinan Hantu** — Permintaan yang mengenai entri katalog tanpa salinan fisik dicatat sebagai `phantom_hits` terpisah (`CatalogSync::is_phantom_hit`, `src/catalog.cpp`).
27. **Konservasi Neraca Integer Independen** — Invarian `requested = filled_local + filled_interlibrary + queued_end + rejected + failed_damaged_or_lost` (`Ledger::residual`, `include/types.hpp`).
28. **Representasi Graf *Struct-of-Arrays* (SoA)** — Tata letak array datar 1.020 entitas untuk lokalitas tembolok pada loop pasangan (`PairNetwork`, `src/pairs.cpp`).
29. **Audit Cakupan Semua-Pasangan via Bitmap** — Bitmap `1020²` bit memverifikasi tepat `1.039.380` pasangan berarah per skenario (`eval_all_pairs`, `src/pairs.cpp`).
30. **Kontrol Negatif Lubang Pasangan** — Penghilangan satu pasangan `(5, 17)` wajib menghasilkan `missing_pairs == 1` (`tests/selftest.cpp`).
31. **Sensitivitas Topologi Jaringan** — Pemutusan sisi antar-ekosistem `(0, 1)` mengubah `pair_hash` (`tests/selftest.cpp`).
32. **Trade-Off Perputaran vs Keausan** — Pemendekan masa pinjam (`POL_2`) menaikkan siklus pinjam (`filled_ratio`) sekaligus mempercepat keausan (`damage_loss_ratio`).
33. **Desain Faktorial Penuh 6-Faktor** — Eksplorasi ortogonal `10×9×5×4×6×9 = 97.200` skenario (`build_factorial_grid`, `src/scenarios.cpp`).
34. **Paralelisme Data Deterministik** — Pembagian blok statis pada `std::thread` menjamin hasil identik untuk `1/2/4/8` worker (`run_scenarios_parallel`, `src/scenarios.cpp`).
35. **Pengukuran Alokasi Heap Hot-Loop** — Overloading `operator new` global di `tests/selftest.cpp` membuktikan `loop_allocs == 0`.
36. **Kompresi & Bundel Deterministik** — Arsip `gzip -n -9` (`mtime=0`) dan `tarfile` PAX (`mtime/uid/gid=0`) untuk verifikasi bit-demi-bit (`scripts/merge_scenarios.py`, `scripts/bundle_svgs.py`).

## 10. Kesimpulan dan Batasan

Simulasi **Stoa (`day016b_stoa_cpp`)** membuktikan bahwa dinamika antrean tahanan, keausan eksponensial, dan *drift* katalog bersama dapat dimodelkan secara deterministik dalam C++20 skala `11e15` (`97.200` skenario × `1.039.380` pasangan) dalam `~55 s` pada 8 worker dengan `15/15` kriteria `tercapai` dan `8/8` tuas kebijakan hidup. Keterbatasan utama: model menggunakan 16 tier agregat Zipf per skenario dan parameter keausan/*drift* sintetis; studi lanjutan dapat memperluas resolusi judul per entitas jika diperlukan.

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: [SPEC.md](../../projects/cpp/day016b_stoa_cpp/SPEC.md)
- Kode sumber C++20 & tes tunggal: [Makefile](../../projects/cpp/day016b_stoa_cpp/Makefile), [tests/selftest.cpp](../../projects/cpp/day016b_stoa_cpp/tests/selftest.cpp)
- Keluaran & arsip terverifikasi: [results.json](../../outputs/day016b/results.json), [scenarios_all.csv.gz](../../outputs/day016b/scenarios_all.csv.gz), [svgs_all.tar.gz](../../outputs/day016b/svgs_all.tar.gz)
- Standar acuan: [UMUM.md](../standar/UMUM.md), [SIM.md](../standar/SIM.md), [BAHASA_CPP.md](../standar/BAHASA_CPP.md)
