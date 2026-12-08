# Annona: Simulasi Federasi Koperasi Komoditas dan Lumbung Sintetis (C++20, Konsep S35, Skala `11e15`)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day020b` (Hari 20, Sesi b; tanggal WITA `2026-12-09`)
- **Nama Proyek:** `Annona` (`projects/cpp/day020b_annona_cpp`)
- **Konsep:** `S35` — Koperasi komoditas dan lumbung; stok penyangga, harga musiman, dan distribusi
- **Jenis & Bahasa:** `sim` — C++20 murni (`Apple clang 16.0.0`, `arm64`, `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, hanya pustaka standar & `std::thread`)
- **Skala Terkunci (`11e15`):** `1.020` entitas (`ENT_0000`–`ENT_1019`), `330` peran kanonis (`22 × 15`), `30` ekosistem (`34` entitas/ekosistem, `10` klaster), `97.200` skenario, `1.039.380` pasangan berarah per skenario, `630` tick, `165` tahap (`S001`–`S165`), dan `15` kriteria.
- **Ringkasan Eksekusi (`outputs/day020b/results.json`):** `15/15` kriteria berstatus `tercapai`, `0` flag `hampa`, `0` kolom metrik konstan, `det_csv_fnv1a = run1_hash = run2_hash = f8b0754c08f80ef1`, `worker_parity_fnv1a = small_csv_fnv1a = a3e8009956712db6`, `spec_lock_hash = 72de3e00699376b0e92fc367493d0bc60fe432d69e7722027bb485f151911e08`.

---

## 2. Masalah, Tujuan, dan Ruang Lingkup

### 2.1 Pertanyaan Model (ASUMSI & BATAS MODEL)

Annona memodelkan tiga kendala sintetis yang saling bergantung pada federasi koperasi komoditas dan lumbung:
1. **Stok penyangga terbatas yang menyusut** akibat pembusukan (`Weibull`) menurut kelembapan dan lama simpan (`GrainStores`, `OilStores`, `TuberStores`, `ExportDepots`).
2. **Harga musiman dinamis** (`SetSeasonalPrice`) yang bergerak menurut sisa stok dan tekanan pesanan, sehingga menaikkan atau menurunkan pesanan masuk dan pesanan gugur (*lapse*).
3. **Ruang simpan lumbung terbatas** yang menjadi kendala distribusi saat panen melimpah maupun menganggur di luar musim panen.

### 2.2 Pembedaan dari Proyek Pembanding

- **Terhadap `day019b_komorebi_cpp` (S31, C++20):** Komorebi memodelkan antrean pengisian kendaraan listrik dan fleksibilitas beban; Annona memodelkan stok penyangga komoditas, pembusukan, harga musiman, dan ruang simpan (`90,3%` baris logika domain-spesifik via `scripts/compare_sim_code.py`).
- **Terhadap `day018l_agora_cpp` (S29, C++20):** Agora memodelkan lapak pasar terbuka dan pedagang kaki lima; Annona memodelkan lumbung koperasi, pengolah, depo ekspor, dan pembusukan penyangga (`90,9%` baris logika domain-spesifik).
- **Terhadap `day018d_transhumance_cpp` (S22, C++20):** Transhumance memodelkan koridor satwa dan perpindahan ternak musiman; Annona memodelkan pengadaan panen, penetapan harga, dan pemenuhan pesanan (`89,3%` baris logika domain-spesifik).
- **Pencarian Duplikasi:** Penelusuran pada `docs/project-explanations/`, `docs/ROADMAP.md`, dan `projects/` menemukan `day017b_mezzadria_rs` (siklus hara tanah, menyebut kata kunci secara umum), namun tidak ada yang memodelkan S35 koperasi komoditas, `GrainStores`, `OilStores`, `TuberStores`, atau `ExportDepots`.

### 2.3 Lingkup Sintetis

**BATAS MODEL:** Seluruh entitas, parameter, distribusi, harga, kebijakan, dan keluaran adalah asumsi model sintetis; bukan data komoditas, harga pasar, atau kebijakan pangan dunia nyata.

---

## 3. Apa yang Dikerjakan Proyek

1. Membangkitkan registri federasi `1.020` entitas, `330` peran kanonis, `30` ekosistem dalam `10` klaster deterministik, serta graf lumbung eksplisit `EcoGraph` (`supply_route`, `shared_store`, `price_link`, `storage_link`, `capacity_conflict`, `no_process_route`).
2. Menjalankan simulasi `630` tick (`3` musim panen × `210` tick) pada grid `97.200` skenario (`10 × 9 × 5 × 4 × 6 × 9`) secara paralel di `8` thread `std::thread` dengan *Common Random Numbers* (CRN).
3. Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)` per skenario dengan tabel *struct-of-arrays* dan *bitmap* kunjungan pra-alokasi (`loop_allocs == 0`).
4. Menghasilkan `scenarios_all.csv.gz` (`3,6 MB`), `60` sampel `samples/sc_00000.csv`–`sc_00059.csv`, `traces/trace_sentinel_020b.csv.gz` (`265 KB`, `23.040` baris trace), `6.555` grafik SVG (`6` jenis grafik, `svgs_all.tar.gz` `484 KB`), dan `outputs/day020b/results.json` (`12 KB`).

---

## 4. Uraian Kode

| Berkas | Tanggung Jawab & Fungsi Utama |
|---|---|
| [`src/main.cpp`](../../projects/cpp/day020b_annona_cpp/src/main.cpp) | Entry point subperintah `small`, `run`, `workers`, `finalize`. |
| [`src/rng.cpp`](../../projects/cpp/day020b_annona_cpp/src/rng.cpp) | `splitmix64_step` → `Xoshiro256pp`, `pair_noise`, `FNV1a`, serta sampler `poisson`, `gamma`, `beta`, `weibull`, `lognormal`, `categorical`. |
| [`src/registry.cpp`](../../projects/cpp/day020b_annona_cpp/src/registry.cpp) | `build_registry` membangkitkan `1.020` entitas, `330` peran, `30` ekosistem (`10` klaster), dan graf eksplisit `eco_graph`. |
| [`src/ecosystems.cpp`](../../projects/cpp/day020b_annona_cpp/src/ecosystems.cpp) | `build_profiles`, `evaluate_benchmarks`, `verify_distinctness`, `verify_fixtures`, `verify_granary_network_routes`. |
| [`src/stock.cpp`](../../projects/cpp/day020b_annona_cpp/src/stock.cpp) | `init_stock_state`, `procure_and_hold_buffer` (`ProcureAndHoldBuffer`), serta neraca stok & ruang simpan. |
| [`src/spoilage.cpp`](../../projects/cpp/day020b_annona_cpp/src/spoilage.cpp) | `apply_moisture_and_spoilage`, `compute_moisture_risk_index`, `estimate_expected_shelf_life`. |
| [`src/pricing.cpp`](../../projects/cpp/day020b_annona_cpp/src/pricing.cpp) | `set_seasonal_price` (`SetSeasonalPrice`), `compute_price_volatility_band`, `verify_buffer_price_damping`. |
| [`src/distribution.cpp`](../../projects/cpp/day020b_annona_cpp/src/distribution.cpp) | `distribute_to_members` (`DistributeToMembers`), `dispatch_priority` (`RULE_0`–`RULE_5`), `compute_order_demand` (`DEM_0`–`DEM_8`), dan neraca pesanan. |
| [`src/pairs.cpp`](../../projects/cpp/day020b_annona_cpp/src/pairs.cpp) | `make_worker_scratch` & `evaluate_all_pairs` mengevaluasi `1.039.380` pasangan berarah dengan bitmap `visited` dan `loop_allocs == 0`. |
| [`src/model.cpp`](../../projects/cpp/day020b_annona_cpp/src/model.cpp) | `run_scenario` (630 tick + all-pairs) dan `run_parallel` (`std::thread`, penggabungan berurut ID). |
| [`src/audit.cpp`](../../projects/cpp/day020b_annona_cpp/src/audit.cpp) | `check_registry`, `check_ledgers`, `check_all_pairs`, `check_finite_and_bounds`, `check_constant_columns`, `verify_trace`, `count_cpp_lines`. |
| [`src/granary_audit.cpp`](../../projects/cpp/day020b_annona_cpp/src/granary_audit.cpp) | `analyze_cluster_stress`, `verify_disruption_profiles`, `audit_policy_mechanisms`, `compute_rule_fairness_scores`, `evaluate_export_depot_bottleneck_ratio`. |
| [`src/stats.cpp`](../../projects/cpp/day020b_annona_cpp/src/stats.cpp) | `evaluate_policy_crn`, `evaluate_hypotheses`, `evaluate_interaction`, `evaluate_placebo`, dan `evaluate_criteria` (`C01`–`C15`). |
| [`src/report_svg.cpp`](../../projects/cpp/day020b_annona_cpp/src/report_svg.cpp) | `generate_all` merender `6.555` SVG unik pada `6` tipe grafik. |
| [`src/stages.cpp`](../../projects/cpp/day020b_annona_cpp/src/stages.cpp) | `build_all_stages` mencatat `165` tahap `S001`–`S165`. |
| [`src/output.cpp`](../../projects/cpp/day020b_annona_cpp/src/output.cpp) | Pemformat CSV deterministik (`format_scenario_row`), `write_scenarios_csv`, `write_samples`, `write_traces`, `write_manifest`, `write_results_json`. |
| [`tests/selftest.cpp`](../../projects/cpp/day020b_annona_cpp/tests/selftest.cpp) | Satu `int main()` dengan override `operator new` (`loop_allocs == 0`), uji PRNG, 30 ekosistem, fixture, lubang `missing_pairs=1`, sensitivitas, paritas `1` vs `4`, dan plasebo. |

---

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
    A["decode_scenario (0..97199)"] --> B["run_scenario (630 tick)"]
    B --> C["procure_and_hold_buffer"]
    C --> D["apply_moisture_and_spoilage"]
    D --> E["set_seasonal_price"]
    E --> F["distribute_to_members"]
    F --> B
    B --> G["evaluate_all_pairs (1.039.380 pasangan)"]
    G --> H["3 Neraca Independen (Residu=0)"]
    H --> I["CSV.gz + 6.555 SVG + Trace + results.json"]
```

Tiga neraca independen diverifikasi pada setiap skenario (`ledger_failures == 0`):
- **Pesanan:** `initial_unmet_order_unit + arriving_order_unit = fulfilled_order_unit + lapsed_order_unit + final_unmet_order_unit`
- **Stok:** `initial_buffer_stock_unit + procured_stock_unit = distributed_stock_unit + spoiled_stock_unit + final_buffer_stock_unit`
- **Ruang Simpan:** `initial_free_storage_unit + opened_storage_unit = used_storage_unit + idle_lost_storage_unit + final_free_storage_unit`

---

## 6. Output yang Ditargetkan dan Contoh Grafik

Sampel grafik SVG dari `outputs/day020b/svgs/`:
- Bar kebijakan: [`fig_00000.svg`](../../outputs/day020b/svgs/fig_00000.svg)
- Garis linimasa: [`fig_00001.svg`](../../outputs/day020b/svgs/fig_00001.svg)
- Sebaran trade-off: [`fig_00002.svg`](../../outputs/day020b/svgs/fig_00002.svg)
- Peta panas lumbung: [`fig_00003.svg`](../../outputs/day020b/svgs/fig_00003.svg)
- Area ruang simpan: [`fig_00004.svg`](../../outputs/day020b/svgs/fig_00004.svg)
- Radar klaster: [`fig_00005.svg`](../../outputs/day020b/svgs/fig_00005.svg)

---

## 7. Status Pencapaian (FAKTA & HASIL dari `outputs/day020b/results.json`)

| Kriteria | Status | Nilai Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0 hole=true sens=true` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true` (`23.040` rekaman) |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=true` |
| `C08_EcosystemDistinctness` | `tercapai` | `distinct=30/30` |
| `C09_DeterminismParity` | `tercapai` | `run1==run2=f8b0754c08f80ef1`, `worker 1/2/4/8=a3e8009956712db6` |
| `C10_OutputScaleTargets` | `tercapai` | `rows=97200 svg=6555 types=6 maxB=1844 man=127020` |
| `C11_NoConstantMetrics` | `tercapai` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `vacuous_flags=0` |
| `C13_CRNHypothesesPlacebo` | `tercapai` | `active=9/9 hyp=3/3 placebo_bit=true placebo_sig=false` |
| `C14_ArchiveAndSpecLock` | `tercapai` | `archive=true spec_locked=true` |
| `C15_StandardPortabilityLines` | `tercapai` | `port=true logic_non_cat=2789 files=37` |

**HASIL Hipotesis, Interaksi, & Plasebo:**
- `H1_POL2_PricePeakSmallholderWait` (pada `D2`): `price_peak_unit` `-80,72%`, `smallholder_wait_tick` `+721733%` (dari baseline nyaris nol `0,0002`), `t=-39,51`, `d=-1,20` (`passed=true`, `vacuous=false`).
- `H2_POL5_ReservationNoShow`: `order_wait_tick` `-22,69%`, `no_show_idle_storage_unit` `+709,15%`, `t=-52,88`, `d=-0,51` (`passed=true`, `vacuous=false`).
- `H3_POL4_ExportIdle`: `export_wait_tick` `-99,00%`, `offseason_idle_storage_unit` `+8,42%`, `t=-90,41`, `d=-0,87` (`passed=true`, `vacuous=false`).
- **Interaksi `POL_1 × POL_2`:** `pol1_effect=-3039,68`, `pol2_effect=40,98`, `combined=251,80`, `interaction_gap=3250,50` (super-aditif).
- **Plasebo:** `zero_label_bit_identical=true`, `mean_diff_fulfilled=0`, `t_stat=0`, `significant=false`.

---

## 8. Deviasi dan Catatan Audit

- **Metrik Baris & Teori:** `logic_lines_total = 3.190`, `logic_lines_catalog = 401`, `logic_lines_non_catalog = 2.789`, `total_lines = 4.092`; `theory_items_total = 35`, `theory_items_unique = 35`.
- **Perbandingan Kode (`scripts/compare_sim_code.py`):** `90,3%` vs `day019b_komorebi_cpp`, `90,9%` vs `day018l_agora_cpp`, `89,3%` vs `day018d_transhumance_cpp` (seluruhnya `>= 70%`).
- **Tidak ada kriteria yang gagal atau hampa** (`15/15 tercapai`, `vacuous_flags = []`).

---

## 9. Landasan Teori (35 Butir Unik)

1. **Manajemen Stok Penyangga (*Buffer Stock Management*):** Lumbung menahan cadangan musiman untuk meredam gejolak pasokan di `stock::procure_and_hold_buffer`.
2. **Pembusukan Stok Berbasis Weibull (`rng::Xoshiro256pp::weibull`):** Waktu hingga kerusakan komoditas dimodelkan dengan distribusi Weibull di `spoilage::apply_moisture_and_spoilage`.
3. **Indeks Risiko Kelembapan Musiman:** Fungsi kelembapan periodik memodulasi laju kerusakan di `spoilage::compute_moisture_risk_index`.
4. **Estimasi Umur Simpan Efektif:** Masa simpan ekspektasi diturunkan dari parameter skala Weibull dan indeks kelembapan di `spoilage::estimate_expected_shelf_life`.
5. **Penetapan Harga Musiman Endogen (`SetSeasonalPrice`):** Harga bergerak menurut rasio stok terhadap tekanan pesanan di `pricing::set_seasonal_price`.
6. **Elastisitas Harga Musiman:** Respons permintaan terhadap perubahan harga bervariasi antar-fase musim di `ecosystems::compute_seasonal_price_elasticity`.
7. **Pelepasan Penyangga Terjadwal (`POL_2`):** Pembatasan lonjakan harga melalui pelepasan stok terjadwal menurunkan `price_peak_unit` di `pricing::set_seasonal_price`.
8. **Pita Volatilitas Harga:** Rentang relatif harga antar-ekosistem diukur di `pricing::compute_price_volatility_band`.
9. **Kedatangan Pesanan Poisson (`rng::Xoshiro256pp::poisson`):** Pesanan anggota per tick disampel dari proses Poisson tak homogen `distribution::compute_order_demand`.
10. **Peluang Pesanan Gugur Beta (`rng::Xoshiro256pp::beta`):** Probabilitas pembatalan pesanan di antrean memakai distribusi Beta pada `[0, 1]` di `distribution::distribute_to_members`.
11. **Transformasi Panen Gamma (`rng::Xoshiro256pp::gamma`):** Variasi hasil panen musiman dihitung lewat sampler Gamma di `stock::procure_and_hold_buffer`.
12. **Sampler LogNormal & Kategorikal:** Disediakan untuk bobot massa dan pemilihan kelas diskret di `src/rng.cpp`.
13. **Enam Aturan Prioritas Distribusi (`dispatch_priority`):** `FirstCome`, `OldestOrderFirst`, `StockAware`, `FairShare`, `SmallholderPriority`, dan `AdaptivePrice` di `distribution::dispatch_priority`.
14. **Konservasi Neraca Pesanan (`order_ledger_residual`):** Komponen pesanan belum terpenuhi, masuk, terpenuhi, dan gugur dijaga beresidu nol di `distribution::EcoOrderState`.
15. **Konservasi Neraca Stok (`stock_ledger_residual`):** Stok awal, pengadaan, distribusi, pembusukan, dan stok akhir dijaga beresidu nol di `stock::EcoStockState`.
16. **Konservasi Neraca Ruang Simpan (`storage_ledger_residual`):** Ruang bebas awal, dibuka, terpakai, hilang menganggur, dan sisa akhir dijaga beresidu nol di `stock::EcoStockState`.
17. **Transfer Internal Antar-Lumbung Tanpa Hitung Ganda:** Pengalihan stok/pesanan antar-ekosistem dicatat lewat `internal_transfer_in`/`internal_transfer_out` di `distribution::distribute_to_members`.
18. **Graf Lumbung Eksplisit (`EcoGraph`):** Relasi struktural `supply_route`, `shared_store`, `price_link`, `storage_link`, `capacity_conflict`, dan `no_process_route` dibangun di `registry::build_registry`.
19. **Evaluasi All-Pairs Berarah (`evaluate_all_pairs`):** Seluruh `1.039.380` pasangan `(i, j)` dievaluasi terpisah per arah di `pairs::evaluate_all_pairs`.
20. **Audit Bitmap Kunjungan (`visited`):** Array kata `uint64_t` `1020 × 1020` bit memastikan `missing_pairs = 0` dan `self_pairs = 0` di `pairs::evaluate_all_pairs`.
21. **Kontrol Negatif Lubang (*Hole Control*):** Pengujian penghapusan satu pasangan `(12, 34)` memverifikasi deteksi `missing_pairs = 1` di `tests/selftest.cpp`.
22. **Uji Sensitivitas Atribut Pasangan:** Perturbasi atribut stok awal mengubah `score_sum` di `pairs::evaluate_all_pairs`.
23. **Tabel Struct-of-Arrays & Nol Alokasi Hot-Loop:** `pairs::make_worker_scratch` mempra-alokasikan seluruh buffer sehingga `g_alloc_count == 0` via override `operator new` di `tests/selftest.cpp`.
24. **PRNG `SplitMix64` → `xoshiro256++`:** Generator deterministik independen per skenario di `rng::Xoshiro256pp` tanpa `std::*_distribution`.
25. **Derau Pasangan Deterministik (`pair_noise`):** Hash `SplitMix64` atas `(i, j, scenario)` menjamin reproduksibilitas lintas thread di `rng::pair_noise`.
26. **Pencegahan Kontraksi FMA (`-ffp-contract=off`):** Flag kompilasi dan urutan reduksi tetap menjamin hash identik antara `-O0` dan `-O2`.
27. **Hash Streaming FNV-1a 64-Bit (`FNV1a`):** Konsistensi byte CSV dan SVG diverifikasi dengan basis offset `14695981039346656037` di `rng::FNV1a`.
28. **Pemformatan CSV Deterministik (`format_scenario_row`):** Konversi angka memakai `std::snprintf` presisi tetap tanpa ketergantungan lokal di `output::format_scenario_row`.
29. **Paralelisme `std::thread` Statis (`run_parallel`):** Partisi rentang skenario deterministik dan penggabungan berurut indeks di `model::run_parallel` menjamin paritas `1/2/4/8` thread.
30. **Common Random Numbers (CRN):** Setiap sel faktorial `id / 9` berbagi `crn_seed` yang sama lintas sembilan kebijakan di `scenarios::decode_scenario`.
31. **Uji Hipotesis Berpasangan & Deteksi Hampa:** `stats::evaluate_hypotheses` menerapkan lantai `SE >= 1e-6`, ambang `3 SE`, dan bendera `hampa` bila `|t| > 1000` atau `|d| > 50`.
32. **Interaksi Kebijakan Non-Aditif (`evaluate_interaction`):** Pengukuran `interaction_gap` antara `POL_1`, `POL_2`, dan paket gabungan di `stats::evaluate_interaction`.
33. **Kontrol Negatif Plasebo (`evaluate_placebo`):** Jalur label-nol identik bit demi bit pada aliran PRNG yang sama di `stats::evaluate_placebo`.
34. **Trade-off Pra-Pencocokan vs Ruang Menganggur (`POL_5` & `POL_4`):** Pra-pesanan memangkas tunggu pesanan tetapi menaikkan `no_show_idle_storage_unit`; ekspansi ekspor memangkas `export_wait_tick` tetapi menaikkan `offseason_idle_storage_unit`.
35. **Evaluasi Kriteria Algoritmik (`evaluate_criteria`):** Pemetaan nilai terukur dan ambang SPEC ke status sah dilakukan terprogram di `stats::evaluate_criteria`.

---

## 10. Kesimpulan dan Batasan

- **Kesimpulan:** Simulasi federasi koperasi komoditas dan lumbung `Annona` skala `11e15` (`97.200` skenario, `1.039.380` pasangan berarah/skenario) selesai dalam `~112` detik (`8` thread C++20), memenuhi `15/15` kriteria dengan `0` residu neraca dan `0` alokasi hot-loop.
- **Batasan:** Seluruh parameter, distribusi, dan ambang bersifat sintetis dan tidak dikalibrasi terhadap pasar komoditas dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/cpp/day020b_annona_cpp/SPEC.md) (`spec_lock_hash = 72de3e00699376b0e92fc367493d0bc60fe432d69e7722027bb485f151911e08`)
- Hasil biner & audit: [`results.json`](../../outputs/day020b/results.json) (`det_csv_fnv1a = f8b0754c08f80ef1`, `run1_hash = f8b0754c08f80ef1`)
- Arsip skenario: [`scenarios_all.csv.gz`](../../outputs/day020b/scenarios_all.csv.gz) (`3,6 MB`, `97.200` baris)
- Arsip SVG: [`svgs_all.tar.gz`](../../outputs/day020b/svgs_all.tar.gz) (`484 KB`, `6.555` SVG, `6` tipe)
- Trace sentinel: [`trace_sentinel_020b.csv.gz`](../../outputs/day020b/traces/trace_sentinel_020b.csv.gz) (`265 KB`, `23.040` rekaman)
