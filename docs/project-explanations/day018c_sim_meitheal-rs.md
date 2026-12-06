# Meitheal: Simulasi Federasi Stok Obat Esensial dan Kekosongan Apotek Sintetis (Rust 2021, Skala 11e15, 165 Tahap)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day018c` (`projects/rust/day018c_meitheal_rs/`)
- **Tanggal (WITA):** 2026-12-07
- **Konsep:** S21 — Stok obat esensial dan kekosongan apotek; pemasok tunggal, kedaluwarsa, dan pesanan darurat
- **Jenis / Bahasa / Skala:** `sim` / Rust 2021 (`rustc 1.93.1`, `#![forbid(unsafe_code)]`, nol crate eksternal) / `11e15` (batas keluaran, manifest, baris logika, dan teori 1,5×)
- **Hash Kunci `SPEC.md` (`spec_lock_hash`):** `60214de4719e59ae9988ab11cdff90fc627c27fbfbac22d9161d85fd727d9504`
- **Hash Determinisme:** `det_csv_fnv1a = 40a7d43b270ff7a1`, `run1_hash = 40a7d43b270ff7a1`, `run2_hash = 40a7d43b270ff7a1`, `small_csv_fnv1a = 5476dc98424c649d`, `worker_parity_fnv1a = bcd30bf7f351c8e6`

**FAKTA:** Proyek ini membangun simulasi federasi 30 ekosistem stok obat esensial (`1.020` entitas, `330` peran kanonis, `97.200` skenario faktorial, `1.039.380` pasangan berarah per skenario, `630` tick, `165` tahap, `9.840` SVG valid, `159.935` entri manifest logis, dan `4.181` baris logika Rust).

## 2. Masalah dan Tujuan

**ASUMSI:** Rantai pasok obat esensial menghadapi tiga kerentanan berjenjang: (1) ketergantungan pada pemasok tunggal yang bila terhenti memicu kekosongan dari distributor ke apotek pedesaan, klinik, dan bangsal rumah sakit; (2) pemesanan ulang dengan waktu tunggu dan ukuran batch terhadap umur simpan terbatas; serta (3) pesanan darurat berpremi dan transfer antar-apotek.

**BATAS MODEL:** Seluruh entitas, parameter, distribusi, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data medis atau farmasi, penilaian kebutuhan obat, atau panduan operasi apotek dunia nyata. Pemeriksaan duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menghasilkan nol kecocokan untuk `drug shortage`, `essential medicines`, `pharmacy stock`, `single supplier`, `emergency order`, `RuralPharmacies`, `ClinicStores`, `HospitalWards`, maupun `DistributorHubs`.

## 3. Apa yang Dikerjakan Proyek

Mesin simulasi mengeksekusi 630 tick (3 siklus × 210 tick) pada 30 ekosistem yang dikelompokkan ke 10 klaster pasokan sintetis untuk tiap skenario di grid 97.200 skenario, mengevaluasi seluruh 1.039.380 pasangan berarah dengan audit bitmap nol alokasi, membandingkan 9 kebijakan melalui *Common Random Numbers* (CRN), dan menghasilkan arsip CSV/SVG terverifikasi bit-per-bit beserta `outputs/day018c/results.json`.

## 4. Uraian Kode

- `src/rng.rs`: `splitmix64_step`, `splitmix64_hash`, `Xoshiro256Pp`, `next_poisson`, `next_log_normal`, `next_weibull`, `next_beta`, `next_categorical`, `pair_noise`, `Fnv1a`.
- `src/registry.rs`: `Registry::build` membentuk 330 peran (`22×15`), 30 ekosistem (`RuralPharmacies`, `ClinicStores`, `HospitalWards`, `DistributorHubs` + 26 komponen sintetis), 10 klaster pasokan, 1.020 entitas (`ENT_0000`–`ENT_1019`), dan graf `eco_graph`.
- `src/stock.rs`: `EcoMedState`, `generate_rx_arrivals` (`DEMAND_0`–`DEMAND_8`), `stock_ledger_residual`, `rx_ledger_residual`.
- `src/ordering.rs`: `place_replenishment_orders`, `reorder_priority` (`RULE_0`–`RULE_5`), `execute_inter_store_transfers`, `OrderLedger::residual`.
- `src/supply.rs`: `propagate_supplier_disruption` (`SUPPLY_0`–`SUPPLY_4`, `D1`, `D6`, `D8`, `D9`).
- `src/expiry.rs`: `age_and_expire_stock` (penuaan 3 tingkat batch, `D2`, `D4`, `D9`, `POL_1`/`POL_5`/`POL_8`).
- `src/ecosystems.rs`: `DOMAIN_CATALOG` (30 ekosistem), `DISRUPTION_CATALOG` (10), `POLICY_CATALOG` (9), `DEMAND_CATALOG` (9), `SUPPLY_CATALOG` (5), `RULE_CATALOG` (6), `CAPACITY_CATALOG` (4), `ROLE_FAMILY_CATALOG` (22), `SUPPLY_CLUSTER_CATALOG` (10), `evaluate_ecosystem_benchmarks`, `verify_all_ecosystem_fixtures`.
- `src/pairs.rs`: `WorkerScratch` dan `evaluate_all_pairs` (zero-allocation bitmap audit + atribut kedua entitas + derau deterministik).
- `src/audit.rs`: `check_registry`, `verify_reference_trace`.
- `src/scenarios.rs`: `decode_scenario` (`97.200` skenario CRN) dan `small_grid` (`108` skenario).
- `src/model.rs`: `run_scenario` dan `run_parallel` (`std::thread::scope` partisi statis berurut ID).
- `src/stats.rs`: `compute_policy_crn`, `evaluate_hypotheses` (`H1`–`H3` & `POL_1×POL_2`), `count_constant_columns`.
- `src/output.rs`: `format_scenario_row`, `write_scenarios_csv`, `write_traces_csv`.
- `src/report_svg.rs`: `generate_all` (9.840 SVG unik dalam 6 tipe grafik).
- `src/stages.rs`: `write_stages` (`S001`–`S165` + 51.150 sub-entri manifest).
- `src/lib.rs` & `src/main.rs`: `#![forbid(unsafe_code)]`, subperintah `small`, `run`, `workers`, `finalize`.
- `tests/selftest.rs`: tepat satu `#[test] fn selftest_meitheal()`.

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  A["Registry 30 Eco / 10 Clusters / 1020 Ent"] --> B["Scenario Grid 97200 (CRN)"]
  B --> C["630 Tick: propagate_supplier_disruption -> place_replenishment_orders -> transfers -> Rx fill -> age_and_expire_stock"]
  C --> D["evaluate_all_pairs (1039380 pairs, bitmap)"]
  D --> E["CSV + 60 Samples + Trace + 9840 SVGs"]
  E --> F["Archive Verify -> results.json"]
```

## 6. Output yang Ditargetkan

Target skala `11e15` (1,5× keluaran/baris/teori): `1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan/skenario (`missing=0, self=0`), residu 3 neraca `= 0`, `>= 9.840` SVG (`>= 6` tipe, `<= 15.360` B), `>= 158.205` entri manifest, `>= 4.170` baris logika Rust, `constant_columns == 0`, `loop_allocs == 0`, dan 15 kriteria.

## 7. Status Pencapaian

**HASIL:** Dari 15 kriteria pada `outputs/day018c/results.json`: **14 `tercapai`**, **1 `sebagian` (`C13`)**:

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true` |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=true` di `selftest_meitheal` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=30/30` |
| `C09_DeterminismParity` | `tercapai` | `run1==run2:true` (`40a7d43b270ff7a1`), `parity=true` (`bcd30bf7f351c8e6`) |
| `C10_OutputVolumes` | `tercapai` | `svg=9840 types=6 manifest=159935` |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` |
| `C12_AntiVacuous` | `tercapai` | `loop_allocs=0 vacuous_flags=0` |
| `C13_CRNAndHypotheses` | `sebagian` | `H1` lulus (`-10.44%/+2417.5%`), plasebo `t=0`, `H2` & `H3` falsifikasi |
| `C14_ArchiveAndSchema` | `tercapai` | `archive_verified=true`, `sample_mismatch=0` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical_lines=4181`, `clippy=0`, `/tmp` & `release vs dev` identik |

Contoh keluaran SVG terlacak: [fig_00000.svg](../../outputs/day018c/svgs/fig_00000.svg), [fig_00001.svg](../../outputs/day018c/svgs/fig_00001.svg), [fig_00002.svg](../../outputs/day018c/svgs/fig_00002.svg), [fig_00003.svg](../../outputs/day018c/svgs/fig_00003.svg), [fig_00004.svg](../../outputs/day018c/svgs/fig_00004.svg), [fig_00005.svg](../../outputs/day018c/svgs/fig_00005.svg).

## 8. Analisis Kegagalan Sebagian dan Deviasi

- **FAKTA (`C13_CRNAndHypotheses`):** `H1_POL1_BufferExpiry` lulus (`unfilled_prescription_unit` `-10,44%` pada `D1`, `expired_stock_unit` `+2417,53%`). Namun `H2_POL3_EmergencyPremium` terfalsifikasi karena `shortage_duration_tick` hanya turun `-0,0087%` (agregat `any_stockout` di 30 ekosistem hampir selalu aktif meski `stockout_tick` turun dan `emergency_premium_credit_unit` naik `+100%`). `H3_POL4_TransferDepletion` juga terfalsifikasi pada sisi pemberi: `recipient_unfilled_rx` turun `-26,08% <= -5%`, tetapi `donor_stockout_ticks` tetap `0,00%` karena aturan transfer hanya mengambil `best_avail / 3` dari lokasi bersurplus `> 6` sehingga pemberi tidak langsung mencapai `total_stock <= 2`.
- **Deviasi Perbandingan Kode:** `scripts/compare_sim_code.py` bawaan hanya memindai `src/*.c`/`*.cpp` (`baris=0`). Perbandingan baca-saja dengan baris komentar dibuang menghasilkan kode domain-spesifik `87,3%` vs `day017b_mezzadria_rs`, `96,1%` vs `day018b_kimjang_go`, dan `98,3%` vs `day017e_taxis_cpp`.

## 9. Landasan Teori (53 Butir Terhubung ke Kode)

1. **PRNG SplitMix64** — Inisialisasi state 64-bit bebas korelasi (`rng::splitmix64_step`, `rng::splitmix64_hash`).
2. **PRNG xoshiro256++** — Generator periode $2^{256}-1$ per skenario (`rng::Xoshiro256Pp`).
3. **Larangan `.mul_add(`** — Menghindari kontraksi FMA lintas arsitektur (`grep -rn mul_add src/` kosong).
4. **Hash FNV-1a 64-bit** — Basis offset `14695981039346656037` dan prima `1099511628211` (`rng::Fnv1a`).
5. **Proses Kedatangan Poisson** — Pemodelan kedatangan resep $\text{Poisson}(\lambda)$ (`rng::Xoshiro256Pp::next_poisson`).
6. **Ukuran Batch Log-Normal** — Distribusi miring kanan $\exp(\mu + \sigma Z)$ (`rng::Xoshiro256Pp::next_log_normal`).
7. **Umur Simpan Weibull** — Distribusi ketahanan stok obat (`rng::Xoshiro256Pp::next_weibull`).
8. **Fraksi Pemanfaatan Beta** — Distribusi $\text{Beta}(\alpha, \beta) \in [0,1]$ (`rng::Xoshiro256Pp::next_beta`).
9. **Kategorikal Kelas Obat** — Pemilihan `critical`, `chronic`, `cold_chain`, `general` (`rng::Xoshiro256Pp::next_categorical`).
10. **Ketergantungan Pemasok Tunggal** — Kegagalan pemasok bersama per klaster (`supply::propagate_supplier_disruption`).
11. **Penjalaran Kekosongan Berjenjang** — Propagasi gangguan hulu → hub → apotek/klinik/bangsal (`supply.rs`, `ordering.rs`).
12. **Pemesanan Ulang Berbasis Titik Pesan** — Reorder terhadap target stok pengaman (`ordering::place_replenishment_orders`).
13. **Waktu Tunggu & Keterlambatan Impor** — Penambahan lead-time pada `CAP_0`–`CAP_3` dan `D5_CustomsDelay` (`ordering.rs`).
14. **Pembatasan Kuota Tender** — Penurunan skala kuota pada `SUPPLY_4` dan `D8_TenderFailure` (`supply.rs`).
15. **Inventaris Batch 3-Tingkat** — Pelacakan `Fresh`, `MidLife`, `NearExpiry` (`stock::EcoMedState::batches`).
16. **Penuaan & Kedaluwarsa Stok** — Transisi batch dan pembatasan pengeluaran stok kedaluwarsa (`expiry::age_and_expire_stock`).
17. **Kegagalan Rantai Dingin** — Percepatan kedaluwarsa pada `D4_ColdChainFailure` dan `D9` (`expiry.rs`).
18. **Penarikan Batch Mutu (`D2`)** — Karantina stok cacat pada klaster 2 (`expiry::age_and_expire_stock`).
19. **Konservasi Neraca Stok Obat** — Identitas `init + received = dispensed + expired + final` (`stock::EcoMedState::stock_ledger_residual`).
20. **Konservasi Neraca Resep** — Identitas `init_wait + arrived = filled + unfilled + final_wait` (`stock::EcoMedState::rx_ledger_residual`).
21. **Konservasi Neraca Pesanan** — Identitas `init_open + placed = delivered + cancelled + final_open` (`ordering::OrderLedger::residual`).
22. **Transfer Internal Netral** — Pemindahan antar-apotek tidak dihitung ganda (`ordering::execute_inter_store_transfers`).
23. **Stok Pengaman Lebih Besar (`POL_1`)** — Trade-off antara penurunan resep tak terpenuhi dan kenaikan kedaluwarsa (`ordering.rs`, `expiry.rs`).
24. **Pemasok Kedua (`POL_2`)** — Mitigasi henti pemasok tunggal dengan jeda kualifikasi (`ordering::place_replenishment_orders`).
25. **Jalur Cepat Pesanan Darurat (`POL_3`)** — Pengisian cepat berpremi kredit darurat (`ordering::place_replenishment_orders`).
26. **Transfer Antar-Apotek (`POL_4`)** — Relokasi surplus ke lokasi defisit beserta beban penanganan (`ordering::execute_inter_store_transfers`).
27. **Redistribusi FEFO (`POL_5`)** — Konsumsi *First-Expired-First-Out* menekan kedaluwarsa (`stock::EcoMedState::consume`).
28. **Protokol Substitusi (`POL_6`)** — Pemenuhan alternatif dengan jeda persetujuan (`model::run_scenario`).
29. **Pemesanan Berbasis Prakiraan (`POL_7`)** — Risiko pemesanan berlebih saat `D7_ForecastBias` (`ordering.rs`).
30. **Substitusi Kebijakan (`POL_1 × POL_2`)** — Redundansi paket `POL_8` dibanding jumlah aditif (`stats::evaluate_hypotheses`).
31. **Enam Fungsi Prioritas Operasi** — Perbedaan bentuk `reorder_priority` untuk `RULE_0`–`RULE_5` (`ordering::reorder_priority`).
32. **Kesenjangan Ekuitas Fill Rate** — Selisih `max_fill - min_fill` antar-ekosistem (`model::run_scenario`).
33. **Common Random Numbers (CRN)** — Seed sel dasar sama untuk 9 kebijakan (`scenarios::decode_scenario`).
34. **Uji t Berpasangan** — Evaluasi selisih kebijakan dengan lantai `SE >= 1e-6` (`stats::compute_policy_crn`).
35. **Ukuran Efek Cohen's d** — Normalisasi efek terhadap simpangan baku berpasangan (`stats::compute_policy_crn`).
36. **Deteksi Klaim Hampa** — Penandaan `|t| > 1e3` atau `|d| > 50` (`stats::compute_policy_crn`).
37. **Kontrol Negatif Plasebo** — Konsumsi PRNG identik kontrol pada jalur label-nol (`model::run_scenario`).
38. **Audit Pasangan Berarah Lengkap** — Evaluasi $N(N-1) = 1.039.380$ pasangan per skenario (`pairs::evaluate_all_pairs`).
39. **Verifikasi Bitmap Pasangan** — Pelacakan bit `observed`, `missing`, dan `self_pairs` (`pairs::WorkerScratch`).
40. **Kontrol Negatif Lubang** — Pengujian `missing_pairs == 1` (`tests/selftest.rs`).
41. **Derau Pasangan Deterministik** — Fungsi hash `(i, j, scenario)` (`pairs::evaluate_all_pairs`, `rng::pair_noise`).
42. **Graf Operasional Eksplisit** — Relasi `allocation_quota`, `emergency_lane`, `transfer_route`, `expiry_dependency`, `shared_supplier`, `no_process_route` (`registry::Registry::build`).
43. **Klaster Pasokan Deterministik** — 10 klaster dengan pemasok bersama (`ecosystems::SUPPLY_CLUSTER_CATALOG`).
44. **Indeks Risiko Kaskade** — Agregasi keterpaparan pemasok tunggal per tingkat (`ecosystems::compute_cascade_risk_index`).
45. **Kesiapan Pasokan Terdisrupsi** — Evaluasi kapasitas dan sensitivitas rantai dingin (`ecosystems::compute_supply_readiness`).
46. **Matriks Interaksi Ekosistem** — 900 sel bobot relasi operasional (`ecosystems::build_eco_interaction_matrix`).
47. **Paralelisme `std::thread::scope`** — Partisi statis tanpa crate eksternal dan penggabungan berurut ID (`model::run_parallel`).
48. **Keamanan Memori `#![forbid(unsafe_code)]`** — Penolakan total kode `unsafe` (`src/lib.rs`, `src/main.rs`).
49. **Paritas Worker 1/2/4/8** — Invariansi hash CSV terhadap jumlah thread (`src/main.rs`).
50. **Portabilitas Profil `release` vs `dev`** — Kesamaan hash mode `small` (`small_csv_fnv1a`).
51. **Validasi Trace Per Skenario** — Urutan tick monoton per `ScenarioCode` (`audit::verify_reference_trace`).
52. **Bundling Deterministik Tar/Gzip** — Arsip `mtime=0`, `uid=0`, urutan leksikografis (`scripts/bundle_svgs.py`, `scripts/merge_scenarios.py`).
53. **Penguncian Spesifikasi SHA-256** — Penguncian `SPEC.md` sebelum eksekusi penuh (`src/main.rs`).

## 10. Kesimpulan dan Batasan

Simulasi `day018c` (`Meitheal`, S21) berhasil dijalankan penuh dalam Rust 2021 murni (`63,97 s` pada 8 thread, `58,84 MiB` RSS) dengan determinisme penuh (`run1 == run2 == 40a7d43b270ff7a1`), `14/15` kriteria `tercapai`, `1/15` `sebagian` (`C13`), `9.840` SVG unik, `159.935` entri manifest, dan `4.181` baris logika Rust. Seluruh hasil bersifat sintetis dan terbatas pada asumsi model.

## 11. Referensi dan Jejak Bukti

- Kode sumber: [projects/rust/day018c_meitheal_rs/](../../projects/rust/day018c_meitheal_rs/README.md) dan [SPEC.md](../../projects/rust/day018c_meitheal_rs/SPEC.md)
- Hasil JSON: [results.json](../../outputs/day018c/results.json)
- Ringkasan tahap: [stages_summary.json](../../outputs/day018c/stages/stages_summary.json)
- Arsip skenario & SVG: `outputs/day018c/scenarios_all.csv.gz`, `outputs/day018c/svgs_all.tar.gz`, `outputs/day018c/traces/trace_all_018c.csv.gz`
