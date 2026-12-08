# Cloaca: Simulasi Federasi Sanitasi Permukiman Informal Sintetis (C11, Konsep S36, Skala `11e15`)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day020c` (Hari 20, Sesi c; tanggal WITA `2026-12-09`)
- **Nama Proyek:** `Cloaca` (`projects/c/day020c_cloaca_c`)
- **Konsep:** `S36` — Sanitasi permukiman informal; jalur limbah, kapasitas septik, dan banjir
- **Jenis & Bahasa:** `sim` — C11 murni (`Apple clang 16.0.0`, `arm64`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, hanya libc dan POSIX `pthread`)
- **Skala Terkunci (`11e15`):** `1.020` entitas (`ENT_0000`–`ENT_1019`), `330` peran kanonis (`22 × 15`), `30` ekosistem (`34` entitas/ekosistem, `10` klaster), `97.200` skenario, `1.039.380` pasangan berarah per skenario, `630` tick, `165` tahap (`S001`–`S165`), dan `15` kriteria.
- **Ringkasan Eksekusi (`outputs/day020c/results.json`):** `15/15` kriteria berstatus `tercapai`, `0` flag `hampa`, `0` kolom metrik konstan, `det_csv_fnv1a = run1_hash = run2_hash = 6e54c30b3a29c1d7`, `worker_parity_fnv1a = small_csv_fnv1a = fb60241f18f6073f`, `spec_lock_hash = 40ac598b3ae1b5c80c067eaed6bd7202e9d7b446f862c4733551188014bccbb9`.

---

## 2. Masalah, Tujuan, dan Ruang Lingkup

### 2.1 Pertanyaan Model (ASUMSI & BATAS MODEL)

Cloaca memodelkan tiga kendala sintetis yang saling bergantung pada federasi sanitasi permukiman informal:
1. **Kapasitas tangki septik terbatas** (`SharedToilets`, `PitLatrines`) yang meluap (`overflow_waste_unit`) apabila jadwal penyedotan armada (`SepticFleets`, `VacuumCarts`, `ManualEmptiers`) terlambat.
2. **Kapasitas drainase tersumbat** (`DrainChannels`, `StormCulverts`, `PumpStations`) saat hujan deras sehingga banjir memicu kontaminasi pasokan air bersih (`WaterKiosks`, `Standpipes`).
3. **Slot kerja armada dan regu** (`crew-slot-unit`) yang menganggur di musim kering (`dryseason_idle_slot_unit`) tetapi kewalahan saat puncak hujan dan penumpukan septik.

### 2.2 Pembedaan dari Proyek Pembanding

- **Terhadap `day016a_cursus_c` (C11):** Cursus memodelkan pos dan kurir jarak terakhir; Cloaca memodelkan limbah septik, penyedotan, sumbatan drainase, banjir, dan kontaminasi kios air (`89,8%` baris logika domain-spesifik via `scripts/compare_sim_code.py`).
- **Terhadap `day018i_clepsydra_cpp` (C++20):** Clepsydra memodelkan desalinasi dan daur ulang air; Cloaca memodelkan toilet bersama, tangki septik, saluran banjir, dan kontaminasi kios air (`96,9%` baris logika domain-spesifik).
- **Terhadap `day018g_waterschap_rs` (Rust):** Waterschap memodelkan sedimen sungai dan pengerukan; Cloaca memodelkan sanitasi permukiman informal dan regu sedot/drainase (`97,0%` baris logika domain-spesifik).
- **Pencarian Duplikasi:** Penelusuran di `docs/project-explanations/`, `docs/ROADMAP.md`, dan `projects/` menemukan rujukan drainase/banjir pada `day018g_waterschap_rs` dan `day010b_urban_flood_atlas_ruby`, serta rembesan tailing pada `day017c_tatara_go`, namun tidak ada yang memodelkan S36 sanitasi permukiman informal, `SharedToilets`, `SepticFleets`, `DrainChannels`, atau `WaterKiosks`.

### 2.3 Lingkup Sintetis

**BATAS MODEL:** Seluruh entitas, parameter, distribusi, kebijakan, dan keluaran adalah asumsi model sintetis; bukan data kesehatan masyarakat, sanitasi, hidrologi, kualitas air, atau kebijakan permukiman dunia nyata.

---

## 3. Apa yang Dikerjakan Proyek

1. Membangkitkan registri federasi `1.020` entitas, `330` peran kanonis, `30` ekosistem dalam `10` klaster deterministik (termasuk klaster gang padat `0, 1` dan klaster rendah rawan banjir `2, 3`), serta graf sanitasi eksplisit `eco_graph` (`septic_route`, `drain_link`, `water_contamination`, `crew_dispatch`, `capacity_conflict`, `no_process_route`).
2. Menjalankan simulasi `630` tick (`3` siklus hujan–kemarau × `210` tick) pada grid `97.200` skenario (`10 × 9 × 5 × 4 × 6 × 9`) secara paralel di `8` thread POSIX `pthread` dengan *Common Random Numbers* (CRN).
3. Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)` per skenario dengan tabel *struct-of-arrays* dan *bitmap* kunjungan pra-alokasi (`loop_allocs == 0`).
4. Menghasilkan `scenarios_all.csv.gz` (`3,8 MB`), `60` sampel `samples/sc_00000.csv`–`sc_00059.csv`, `traces/trace_sentinel_020c.csv.gz` (`306 KB`, `23.040` rekaman), `6.555` grafik SVG (`6` jenis grafik, `svgs_all.tar.gz` `488 KB`), dan `outputs/day020c/results.json` (`12 KB`).

---

## 4. Uraian Kode

| Berkas | Tanggung Jawab & Fungsi Utama |
|---|---|
| [`src/main.c`](../../projects/c/day020c_cloaca_c/src/main.c) | Entry point subperintah `small`, `run`, `workers`, `finalize`. |
| [`src/rng.c`](../../projects/c/day020c_cloaca_c/src/rng.c) | `cl_splitmix64_step` → `cl_rng_u64` (`xoshiro256++`), `cl_pair_noise`, `cl_fnv1a_write_bytes`, serta sampler `poisson`, `gamma`, `beta`, `weibull`, `lognormal`, `categorical`. |
| [`src/registry.c`](../../projects/c/day020c_cloaca_c/src/registry.c) | `cl_build_registry` membangkitkan `1.020` entitas, `330` peran, `30` ekosistem (`10` klaster), dan graf eksplisit `eco_graph`. |
| [`src/ecosystems.c`](../../projects/c/day020c_cloaca_c/src/ecosystems.c) | `cl_build_profiles`, `cl_evaluate_benchmarks`, `cl_verify_distinctness`, `cl_verify_fixtures`, `cl_verify_sanitation_routes`. |
| [`src/septic.c`](../../projects/c/day020c_cloaca_c/src/septic.c) | `accumulate_and_desludge_septic`, `cl_dispatch_priority` (`RULE_0`–`RULE_5`), `cl_compute_waste_load` (`LOAD_0`–`LOAD_8`), dan neraca limbah `cl_waste_ledger_residual`. |
| [`src/drainage.c`](../../projects/c/day020c_cloaca_c/src/drainage.c) | `route_drainage_and_flood`, `cl_compute_rainfall` (`RAIN_0`–`RAIN_4`), akumulasi sumbatan `Beta`, dan kerusakan pompa `Weibull`. |
| [`src/water.c`](../../projects/c/day020c_cloaca_c/src/water.c) | `allocate_water_supply`, kehilangan kontaminasi air bersih, dan neraca air bersih `cl_water_ledger_residual`. |
| [`src/crews.c`](../../projects/c/day020c_cloaca_c/src/crews.c) | `allocate_water_and_crews`, pembukaan slot regu `Gamma`, `no_show_idle_slots`, `dryseason_idle_slots`, dan `cl_slot_ledger_residual`. |
| [`src/pairs.c`](../../projects/c/day020c_cloaca_c/src/pairs.c) | `cl_alloc_worker_scratch` & `evaluate_all_pairs` mengevaluasi `1.039.380` pasangan berarah dengan bitmap `visited` dan `loop_allocs == 0`. |
| [`src/model.c`](../../projects/c/day020c_cloaca_c/src/model.c) | `cl_run_scenario` (630 tick + all-pairs) dan `cl_run_parallel` (POSIX `pthread`, penggabungan berurut ID). |
| [`src/audit.c`](../../projects/c/day020c_cloaca_c/src/audit.c) | `cl_check_registry`, `cl_check_ledgers`, `cl_check_all_pairs`, `cl_check_finite_and_bounds`, `cl_check_constant_columns`, `cl_verify_trace`, `cl_count_c_lines`. |
| [`src/sanitation_audit.c`](../../projects/c/day020c_cloaca_c/src/sanitation_audit.c) | `cl_analyze_cluster_sanitation`, `cl_verify_disruption_profiles`, `cl_audit_policy_mechanisms`, `cl_compute_ecosystem_health_scores`. |
| [`src/stats.c`](../../projects/c/day020c_cloaca_c/src/stats.c) | `cl_evaluate_policy_crn`, `cl_evaluate_hypotheses`, `cl_evaluate_interaction`, `cl_evaluate_placebo`, dan `cl_evaluate_criteria` (`C01`–`C15`). |
| [`src/report_svg.c`](../../projects/c/day020c_cloaca_c/src/report_svg.c) | `cl_generate_all_svgs` merender `6.555` SVG unik pada `6` tipe grafik. |
| [`src/stages.c`](../../projects/c/day020c_cloaca_c/src/stages.c) | `cl_build_all_stages` mencatat `165` tahap `S001`–`S165`. |
| [`src/output.c`](../../projects/c/day020c_cloaca_c/src/output.c) | Pemformat CSV deterministik (`cl_format_scenario_row`), `cl_write_scenarios_csv`, `cl_write_samples`, `cl_write_traces`, `cl_write_manifest`, `cl_write_results_json`. |
| [`tests/selftest.c`](../../projects/c/day020c_cloaca_c/tests/selftest.c) | Satu `int main(void)` menguji PRNG, registri, 30 ekosistem, fixture neraca, lubang `missing_pairs=1`, sensitivitas, `loop_allocs=0`, paritas `1` vs `4`, dan plasebo. |

---

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
    A["cl_decode_scenario (0..97199)"] --> B["cl_run_scenario (630 tick)"]
    B --> C["route_drainage_and_flood"]
    C --> D["accumulate_and_desludge_septic"]
    D --> E["allocate_water_supply"]
    E --> F["allocate_water_and_crews"]
    F --> B
    B --> G["evaluate_all_pairs (1.039.380 pasangan)"]
    G --> H["3 Neraca Independen (Residu=0)"]
    H --> I["CSV.gz + 6.555 SVG + Trace + results.json"]
```

Tiga neraca independen diverifikasi di setiap skenario (`ledger_failures == 0`):
- **Limbah:** `initial_stored_waste_unit + generated_waste_unit = treated_waste_unit + overflow_waste_unit + final_stored_waste_unit`
- **Air Bersih:** `initial_water_stock_unit + supplied_water_unit = dispensed_water_unit + contaminated_lost_water_unit + final_water_stock_unit`
- **Slot Kerja:** `initial_free_slot_unit + opened_slot_unit = used_slot_unit + idle_lost_slot_unit + final_free_slot_unit`

---

## 6. Output yang Ditargetkan dan Contoh Grafik

Sampel grafik SVG dari `outputs/day020c/svgs/`:
- Bar kebijakan: [`fig_00000.svg`](../../outputs/day020c/svgs/fig_00000.svg)
- Garis linimasa: [`fig_00001.svg`](../../outputs/day020c/svgs/fig_00001.svg)
- Sebaran trade-off: [`fig_00002.svg`](../../outputs/day020c/svgs/fig_00002.svg)
- Peta panas gang: [`fig_00003.svg`](../../outputs/day020c/svgs/fig_00003.svg)
- Area slot kerja: [`fig_00004.svg`](../../outputs/day020c/svgs/fig_00004.svg)
- Radar klaster: [`fig_00005.svg`](../../outputs/day020c/svgs/fig_00005.svg)

---

## 7. Status Pencapaian (FAKTA & HASIL dari `outputs/day020c/results.json`)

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
| `C09_DeterminismParity` | `tercapai` | `run1==run2=6e54c30b3a29c1d7`, `worker 1/2/4/8=fb60241f18f6073f` |
| `C10_OutputScaleTargets` | `tercapai` | `rows=97200 svg=6555 types=6 maxB=1844 man=127020` |
| `C11_NoConstantMetrics` | `tercapai` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `vacuous_flags=0` |
| `C13_CRNHypothesesPlacebo` | `tercapai` | `active=9/9 hyp=3/3 placebo_bit=true placebo_sig=false` |
| `C14_ArchiveAndSpecLock` | `tercapai` | `archive=true spec_locked=true` |
| `C15_StandardPortabilityLines` | `tercapai` | `port=true logic_non_cat=2786 files=39` |

**HASIL Hipotesis, Interaksi, & Plasebo:**
- `H1_POL2_OverflowAlleyWait` (pada `D2`): `overflow_waste_unit` `-36,93%`, `alley_wait_tick` `+63,40%`, `t=-32,43`, `d=-0,99` (`passed=true`, `vacuous=false`).
- `H2_POL5_PrebookNoShow`: `desludge_wait_tick` `-77,84%`, `no_show_idle_slot_unit` `+590,50%`, `t=-149,86`, `d=-1,44` (`passed=true`, `vacuous=false`).
- `H3_POL4_FloodDryIdle`: `flood_wait_tick` `-99,98%`, `dryseason_idle_slot_unit` `+49,62%`, `t=-23,59`, `d=-0,23` (`passed=true`, `vacuous=false`).
- **Interaksi `POL_1 × POL_2`:** `pol1_effect=-1609,08`, `pol2_effect=3819,93`, `combined=5827,53`, `interaction_gap=3616,68` (super-aditif).
- **Plasebo:** `zero_label_bit_identical=true`, `mean_diff_treated=0`, `t_stat=0`, `significant=false`.

---

## 8. Deviasi dan Catatan Audit

- **Metrik Baris & Teori:** `logic_lines_total = 3.271`, `logic_lines_catalog = 485`, `logic_lines_non_catalog = 2.786`, `total_lines = 4.078`; `theory_items_total = 35`, `theory_items_unique = 35`.
- **Perbandingan Kode (`scripts/compare_sim_code.py`):** `89,8%` vs `day016a_cursus_c`, `96,9%` vs `day018i_clepsydra_cpp`, dan `97,0%` vs `day018g_waterschap_rs` (dengan aturan normalisasi setara pada berkas `.rs`).
- **Tidak ada kriteria yang gagal atau hampa** (`15/15 tercapai`, `vacuous_flags = []`).

---

## 9. Landasan Teori (35 Butir Unik)

1. **Akumulasi dan Luapan Tangki Septik (`accumulate_and_desludge_septic`):** Limbah terakumulasi melampaui kapasitas septik akan meluap sebagai `overflow_waste_unit` di `src/septic.c`.
2. **Enam Aturan Dispatch Armada (`cl_dispatch_priority`):** `FirstCome`, `FullestTankFirst`, `FloodRiskFirst`, `FairClusterShare`, `DenseAlleyPriority`, dan `AdaptiveDispatch` di `src/septic.c`.
3. **Timbulan Limbah Poisson (`cl_rng_poisson`):** Kedatangan beban sanitasi disampel dari proses Poisson tak homogen `cl_compute_waste_load` di `src/septic.c`.
4. **Akumulasi Sumbatan Drainase Beta (`cl_rng_beta`):** Peluang sumbatan saluran per tick memakai distribusi Beta pada `[0, 1]` di `route_drainage_and_flood`.
5. **Keandalan Stasiun Pompa Weibull (`cl_rng_weibull`):** Kegagalan pompa drainase dimodelkan lewat distribusi Weibull di `route_drainage_and_flood`.
6. **Pembukaan Slot Kerja Gamma (`cl_rng_gamma`):** Efisiensi pembukaan slot kerja armada dan regu dimodelkan dengan distribusi Gamma di `allocate_water_and_crews`.
7. **Sampler LogNormal & Kategorikal:** Disediakan untuk transformasi beban dan kelas diskret di `src/rng.c`.
8. **Kopling Limpasan Banjir & Kontaminasi Air:** Kedalaman banjir memicu peningkatan probabilitas kehilangan air bersih di `route_drainage_and_flood` dan `allocate_water_supply`.
9. **Kerentanan Klaster Rendah & Gang Padat:** Klaster `2, 3` (rendah) menerima pengali risiko banjir lebih tinggi di `cl_compute_cluster_flood_risk`, sedangkan klaster `0, 1` (gang padat) mengalami hambatan akses di `cl_compute_alley_access_factor`.
10. **Konservasi Neraca Limbah (`cl_waste_ledger_residual`):** Limbah awal, timbulan, olahan, luapan, dan sisa akhir menjaga residu nol di `src/septic.c`.
11. **Konservasi Neraca Air Bersih (`cl_water_ledger_residual`):** Stok awal, pasokan, distribusi, hilang kontaminasi, dan stok akhir menjaga residu nol di `src/water.c`.
12. **Konservasi Neraca Slot Kerja (`cl_slot_ledger_residual`):** Slot awal, dibuka, terpakai, hilang menganggur, dan sisa akhir menjaga residu nol di `src/crews.c`.
13. **Transfer Internal Antar-Stasiun Tanpa Hitung Ganda:** Pengalihan limbah ke stasiun transfer dicatat lewat `internal_xfer_in`/`internal_xfer_out` di `src/septic.c`.
14. **Graf Sanitasi Eksplisit (`eco_graph`):** Relasi struktural `septic_route`, `drain_link`, `water_contamination`, `crew_dispatch`, `capacity_conflict`, dan `no_process_route` dibangun di `cl_build_registry`.
15. **Evaluasi All-Pairs Berarah (`evaluate_all_pairs`):** Seluruh `1.039.380` pasangan `(i, j)` dievaluasi terpisah per arah di `src/pairs.c`.
16. **Audit Bitmap Kunjungan (`visited`):** Array kata `uint64_t` `1020 × 1020` bit memverifikasi `missing_pairs = 0` dan `self_pairs = 0` di `src/pairs.c`.
17. **Kontrol Negatif Lubang (*Hole Control*):** Penghapusan pasangan `(12, 34)` menguji deteksi `missing_pairs = 1` di `tests/selftest.c`.
18. **Uji Sensitivitas Atribut Pasangan:** Perturbasi `septic_load_init` mengubah `score_sum` di `evaluate_all_pairs`.
19. **Tabel Struct-of-Arrays & Nol Alokasi Hot-Loop:** `cl_alloc_worker_scratch` mempra-alokasikan seluruh buffer per worker sehingga `loop_allocs == 0` di `src/pairs.c`.
20. **PRNG `SplitMix64` → `xoshiro256++`:** Generator deterministik independen per skenario di `cl_rng_seed` tanpa `rand()`/`srand()`.
21. **Derau Pasangan Deterministik (`cl_pair_noise`):** Hash `SplitMix64` atas `(i, j, scenario)` menjamin reproduksibilitas lintas thread di `src/rng.c`.
22. **Pencegahan Kontraksi FMA (`-ffp-contract=off`):** Flag C11 menjamin hash identik bit demi bit antara `-O0` dan `-O2`.
23. **Hash Streaming FNV-1a 64-Bit (`cl_fnv1a_t`):** Konsistensi byte CSV dan SVG diverifikasi dengan basis offset `14695981039346656037` di `src/rng.c`.
24. **Pemformatan CSV Deterministik (`cl_format_scenario_row`):** Konversi angka memakai `snprintf` presisi tetap tanpa ketergantungan lokal di `src/output.c`.
25. **Paralelisme POSIX `pthread` Statis (`cl_run_parallel`):** Partisi rentang skenario deterministik dan penggabungan berurut indeks menjamin paritas `1/2/4/8` thread di `src/model.c`.
26. **Common Random Numbers (CRN):** Sel faktorial `id / 9` berbagi `crn_seed` yang sama lintas sembilan kebijakan di `cl_decode_scenario`.
27. **Uji Hipotesis Berpasangan & Lantai SE:** `cl_evaluate_hypotheses` menerapkan lantai `SE >= 1e-6`, ambang `3 SE`, dan bendera `hampa` bila `|t| > 1000` atau `|d| > 50`.
28. **Interaksi Kebijakan Non-Aditif (`cl_evaluate_interaction`):** Pengukuran `interaction_gap` antara `POL_1`, `POL_2`, dan paket gabungan di `src/stats.c`.
29. **Kontrol Negatif Plasebo (`cl_evaluate_placebo`):** Jalur label-nol identik bit demi bit pada aliran PRNG yang sama di `src/stats.c`.
30. **Trade-off Pengosongan Terjadwal (`POL_2`):** Penjadwalan preventif menekan `overflow_waste_unit` namun memperpanjang `alley_wait_tick` pada `D2_SepticBacklog` di `src/septic.c`.
31. **Trade-off Pra-Booking (`POL_5`):** Pra-booking memangkas `desludge_wait_tick` namun meningkatkan `no_show_idle_slot_unit` akibat pembatalan di `src/crews.c`.
32. **Trade-off Ekspansi Armada & Pompa (`POL_4`):** Penambahan armada dan pompa memangkas `flood_wait_tick` namun meningkatkan `dryseason_idle_slot_unit` di `src/crews.c`.
33. **Audit Kesehatan Ekosistem (`cl_compute_ecosystem_health_scores`):** Skor kesehatan komposit memperhitungkan rasio septik, air, drainase, dan regu di `src/sanitation_audit.c`.
34. **Keseimbangan Musim Hujan–Kering (`cl_compute_seasonal_dry_wet_balance`):** Rasio beban hujan puncak terhadap kapasitas kering dihitung di `src/sanitation_audit.c`.
35. **Evaluasi Kriteria Algoritmik (`cl_evaluate_criteria`):** Pemetaan nilai terukur dan ambang SPEC ke status sah dilakukan terprogram di `src/stats.c`.

---

## 10. Kesimpulan dan Batasan

- **Kesimpulan:** Simulasi federasi sanitasi permukiman informal `Cloaca` skala `11e15` (`97.200` skenario, `1.039.380` pasangan berarah/skenario) selesai dalam `~118` detik (`8` thread C11), memenuhi `15/15` kriteria dengan `0` residu neraca dan `0` alokasi hot-loop.
- **Batasan:** Seluruh parameter, distribusi, dan ambang bersifat sintetis dan tidak dikalibrasi terhadap data sanitasi atau hidrologi dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/c/day020c_cloaca_c/SPEC.md) (`spec_lock_hash = 40ac598b3ae1b5c80c067eaed6bd7202e9d7b446f862c4733551188014bccbb9`)
- Hasil biner & audit: [`results.json`](../../outputs/day020c/results.json) (`det_csv_fnv1a = 6e54c30b3a29c1d7`, `run1_hash = 6e54c30b3a29c1d7`)
- Arsip skenario: [`scenarios_all.csv.gz`](../../outputs/day020c/scenarios_all.csv.gz) (`3,8 MB`, `97.200` baris)
- Arsip SVG: [`svgs_all.tar.gz`](../../outputs/day020c/svgs_all.tar.gz) (`488 KB`, `6.555` SVG, `6` tipe)
- Trace sentinel: [`trace_sentinel_020c.csv.gz`](../../outputs/day020c/traces/trace_sentinel_020c.csv.gz) (`306 KB`, `23.040` rekaman)
