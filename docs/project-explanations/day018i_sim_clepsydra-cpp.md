# Penjelasan Proyek `day018i`: Clepsydra — Federasi Desalinasi dan Daur Ulang Air Sintetis (C++20, S26, Skala 11e15)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi**: `day018i` (entri README ke-128, tanggal WITA `2026-12-07`, jenis `sim`, bahasa C++20, konsep **S26**).
- **FAKTA**: Proyek `projects/cpp/day018i_clepsydra_cpp/` mengimplementasikan simulasi federasi S26 dengan `1.020` entitas (`ENT_0000`–`ENT_1019`), `330` peran (`22×15`), `30` ekosistem (`34` entitas/ekosistem), `630` tick dalam tiga musim permintaan sintetis, `165` tahap (`S001`–`S165`), `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah per skenario, `6.600` SVG valid XML (`6` jenis grafik, `min=258 B`, `med=282 B`, `max=364 B`, `6.600` hash unik), `110.345` entri manifest logis, dan `3.012` baris logika C++ (`3.407` total).
- **HASIL**: Dua *full run* menghasilkan `det_csv_fnv1a = f044e7c242df3684`, `run1_hash = f044e7c242df3684`, `run2_hash = f044e7c242df3684`, `det_svg_fnv1a = eaf474b328c75098`, `small_csv_fnv1a = 1cb05157f91c0669`, paritas worker `1/2/4/8` (`1cb05157f91c0669`), dan `spec_lock_hash = bf8151d7ef18478f003ab8ad4e738092391f2da84e291373c8a8604cbf36e3f5`. Seluruh **15/15 kriteria berstatus `tercapai`**.
- **ASUMSI & BATAS MODEL**: Seluruh entitas, parameter, distribusi, kebijakan, dan hasil adalah asumsi model sintetis; bukan data teknik, penilaian kelayakan instalasi, atau panduan pengelolaan air/desalinasi dunia nyata.

## 2. Masalah, Tujuan, dan Tiga Kopling S26

Model memetakan keseimbangan tiga kopling utama:
1. **Air–Energi**: setiap unit air desalinasi (`ProduceAndStoreWater`) dan daur ulang (`treatment_energy_req`) menelan energi dari surya, angin, baterai, atau jaringan (`ScheduleEnergyStep`).
2. **Air–Brine**: produksi membran menghasilkan brine sesuai kebalikan rasio pemulihan Beta yang dibatasi kapasitas outfall dan evaporator (`ScheduleBrineStep`).
3. **Air–Permintaan Musiman**: tangki pulau (`IslandTanks`) menyerap fluktuasi permintaan rumah tangga, hotel, pertanian, dan industri (`AllocateSeasonalDemand`) serta kebocoran jaringan.

## 3. Tiga Neraca Independen dan Alur Sistem

Tiga neraca diskret dihitung independen di `run_scenario` (`src/model.cpp`) dan lulus dengan residu `0` (`ledger_failures = 0`):
- **Neraca air**: `initial_stored_water_unit + desalinated_water_unit + recycled_water_unit == delivered_water_unit + leakage_water_unit + final_stored_water_unit`.
- **Neraca energi**: `initial_energy_reserve_unit + renewable_energy_unit + grid_energy_unit == consumed_energy_unit + curtailed_energy_unit + final_energy_reserve_unit`.
- **Neraca brine**: `initial_brine_stock_unit + produced_brine_unit == discharged_brine_unit + processed_brine_unit + final_brine_stock_unit`.

## 4. Uraian Kode dan Arsitektur

- [SPEC.md](../../projects/cpp/day018i_clepsydra_cpp/SPEC.md): spesifikasi terkunci sebelum run (`bf8151d7ef18478f003ab8ad4e738092391f2da84e291373c8a8604cbf36e3f5`).
- [rng.hpp](../../projects/cpp/day018i_clepsydra_cpp/include/rng.hpp) & [rng.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/rng.cpp): `SplitMix64`, `Xoshiro256Pp`, `Fnv1a`, `pair_hash_noise`, `append_f64`, serta sampler `normal`, `lognormal`, `gamma`, `beta`, `weibull`, `poisson`, `categorical` tanpa `<random>`/`std::fma`.
- [registry.hpp](../../projects/cpp/day018i_clepsydra_cpp/include/registry.hpp) & [registry.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/registry.cpp): `Registry::build`, `330` peran, `1.020` entitas `EntitySoA`, `30` ekosistem, `10` klaster deterministik, dan graf air/energi/brine `edges`.
- [desal.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/desal.cpp), [brine.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/brine.cpp), [energy.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/energy.cpp), [demand.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/demand.cpp): implementasi `ProduceAndStoreWater`, `ScheduleBrineStep`, `ScheduleEnergyStep`, `AllocateSeasonalDemand`.
- [pairs.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/pairs.cpp), [model.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/model.cpp), [audit.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/audit.cpp), [stats.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/stats.cpp), [catalogs.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/catalogs.cpp): `EvaluateAllPairs` (bitmap `1020^2` bit, `loop_allocs=0`), paralelisme `std::thread`, CRN, hipotesis, dan katalog 30 ekosistem.
- [output.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/output.cpp), [report_svg.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/report_svg.cpp), [stages.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/stages.cpp), [main.cpp](../../projects/cpp/day018i_clepsydra_cpp/src/main.cpp), [selftest.cpp](../../projects/cpp/day018i_clepsydra_cpp/tests/selftest.cpp): pelaporan CSV/SVG/JSON dan tepat `1` `int main(` tes dengan override `operator new`.

## 5. Metode, Pembeda Domain, & Cek Duplikasi

- **Pencarian duplikasi**: pencarian `desalination|water reuse|brine|reverse osmosis|SeaPlants|ReuseLoops|IslandTanks|IndustrialUse` di `docs/` dan `projects/` menemukan kecocokan kata kunci umum pada `day017d_antikythera_go` (pendinginan pusat data), `day011d_mottainai_circular_industry_python`, `day013d_pingheng_c`, dan `day013a_dujiangyan_c`; tidak ada simulasi desalinasi S26 sebelumnya.
- **Pembeda tegas**: berbeda dari `day016e_hydria_go` (energi pasang surut/gelombang), `day018g_waterschap_rs` (sedimen sungai & pengerukan), dan `day017d_antikythera_go` (pendinginan pusat data).
- **Perbandingan kode (`compare_sim_code.py`)**: **88,0%** domain-spesifik terhadap `day018d_transhumance_cpp` (`100,0%` vs `day016e_hydria_go` & `day018g_waterschap_rs` karena skrip memindai `*.c`/`*.cpp`; penghitungan ulang lintas bahasa hanya-baca menghasilkan **98,52%** vs `day016e_hydria_go` dan **96,82%** vs `day018g_waterschap_rs`).
- **Portabilitas & determinisme**: `0` peringatan `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, grep terlarang kosong, hash `small` identik `-O0` vs `-O2` (`1cb05157f91c0669`), uji salinan `/tmp` lulus, dan `loop_allocs = 0`.

## 6. Output yang Ditargetkan & Verifikasi Arsip

- [scenarios_all.csv.gz](../../outputs/day018i/scenarios_all.csv.gz): `4,0 MB`, `97.200` baris, lolos `merge_scenarios.py verify 018i` (`sample_mismatch=0`); `60` sampel `samples/sc_00000.csv`–`sc_00059.csv` terlacak.
- [svgs_all.tar.gz](../../outputs/day018i/svgs_all.tar.gz): `163 KB`, `6.600` SVG (`6` jenis grafik), lolos `bundle_svgs.py verify 018i` (`mismatch=0`); `24` SVG pertama terlacak.
- [trace_sentinel_018i.csv.gz](../../outputs/day018i/traces/trace_sentinel_018i.csv.gz): `338 KB` (`< 5 MB`).
- [results.json](../../outputs/day018i/results.json) (`11 KB <= 200 KB`) & [stages_summary.json](../../outputs/day018i/stages_summary.json) (`110.345` entri manifest).

## 7. Status Pencapaian 15 Kriteria

| ID | Status | Bukti |
|---|---|---|
| C01_ExactDimensions | `tercapai` | `ent=1020`, `role=330`, `eco=30`, `sc=97200`, `steps=630`, `stages=165` |
| C02_RoleCoverage | `tercapai` | `unused=0`, `min_role=3` |
| C03_AllPairsBitmap | `tercapai` | `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0` |
| C04_ReferenceTrace | `tercapai` | `trace_valid=true` (`trace_sentinel_018i.csv.gz`) |
| C05_IndependentLedgers | `tercapai` | `ledger_failures=0` (air, energi, brine) |
| C06_FiniteBounds | `tercapai` | `non_finite=0` |
| C07_HandFixtures | `tercapai` | `fixtures=true`, `hole_neg_ctrl_ok=true`, `sensitivity_pair_ok=true` |
| C08_EcosystemDistinct | `tercapai` | `distinct=30/30` |
| C09_DeterminismParity | `tercapai` | `run1_hash == run2_hash == f044e7c242df3684`, parity `1/2/4/8` (`1cb05157f91c0669`) |
| C10_OutputVolumes | `tercapai` | `svg=6600`, `types=6`, `manifest=110345` |
| C11_NoConstantColumns | `tercapai` | `constant_columns=0` |
| C12_AntiVacuous | `tercapai` | `loop_allocs=0`, `vacuous_flags=[]` |
| C13_CRNAndHypotheses | `tercapai` | `H1=true`, `H2=true`, `H3=true`, `placebo_sig=false` |
| C14_ArchiveAndSchema | `tercapai` | `archive_verified=true`, `spec_lock_hash=bf8151d7...` |
| C15_ScopePortabilityDocs | `tercapai` | `logical_lines=3012`, `>=35` butir teori, `0` peringatan |

## 8. Hipotesis, Trade-off, Interaksi, Plasebo, & Batas Model

- **HASIL**:
  - `H1_POL2_ReuseEnergy`: `POL_2` menurunkan `desalinated_water_unit` `-20,00%` (`t=-102,94`) dan menaikkan `treatment_energy_unit` `+139,72%` (`t=83,67`) — **terkoroborasi**.
  - `H2_POL3_RenewableMismatch`: `POL_3` menurunkan `energy_cost_unit` `-26,82%` (`t=-175,77`) dan menaikkan `unmet_demand_unit` `+24,72%` (`t=268,06`) — **terkoroborasi**.
  - `H3_POL5_TariffEquity`: `POL_5` menurunkan `peak_demand_unit` `-16,00%` (`t=-79,28`) dan menaikkan `equity_gap_ratio` `+95,00%` (`t=135,15`) — **terkoroborasi**.
  - **Interaksi `POL_1 × POL_2`** (`POL_8`): `pol1=+283,46`, `pol2=-14907,10`, `pol8=-9347,48`, `expected_additive=-14623,64`, `interaction_gap=+5276,15` (efek gabungan lebih kecil dari jumlah karena substitusi penyangga dan batas anggaran bersama).
  - **Plasebo**: `zero_label_bitwise_equal=true`, `mean_diff=0,0`, `t_stat=0,0`, `significant=false`.
- **BATAS MODEL**: Parameter tekanan RO, rasio pemulihan Beta, kapasitas tangki, dan biaya energi adalah asumsi sintetis; bukan desain teknik instalasi nyata.

## 9. Landasan Teori (`36` Butir Berbasis Kode Nyata)

1. **Kopling air–energi desalinasi**: `ProduceAndStoreWater` (`src/desal.cpp`).
2. **Rasio pemulihan membran Beta**: `Xoshiro256Pp::beta` (`src/rng.cpp`) di `ProduceAndStoreWater`.
3. **Produksi brine berbanding terbalik pemulihan**: `brine_ratio` di `ProduceAndStoreWater` (`src/desal.cpp`).
4. **Daur ulang air limbah & energi pengolahan**: `recycled_water` & `treatment_energy_req` (`src/desal.cpp`).
5. **Kejadian gangguan fouling & penutupan mutu**: `D4` & `D8` di `ProduceAndStoreWater` (`src/desal.cpp`).
6. **Kapasitas tangki & konservasi isi**: `tank_water` di `ProduceAndStoreWater` (`src/desal.cpp`).
7. **Batas pembuangan brine outfall**: `ScheduleBrineStep` (`src/brine.cpp`).
8. **Pengolahan brine evaporatif & biaya energi**: `processed_brine` di `ScheduleBrineStep` (`src/brine.cpp`).
9. **Penjadwalan energi terbarukan diurnial & musiman**: `ScheduleEnergyStep` (`src/energy.cpp`).
10. **Penyimpanan & pelepasan baterai**: `battery_energy` di `ScheduleEnergyStep` (`src/energy.cpp`).
11. **Pemangkasan kelebihan energi (*curtailment*)**: `curtailed_energy` di `ScheduleEnergyStep` (`src/energy.cpp`).
12. **Defisit jaringan & tarif dinamis**: `grid_energy` & `energy_cost` (`src/energy.cpp`).
13. **Permintaan musiman Gamma & Lognormal**: `AllocateSeasonalDemand` (`src/demand.cpp`).
14. **Kebocoran jaringan & pecah pipa**: `leakage_water` & `D7` (`src/demand.cpp`).
15. **Tarif berjenjang & kesenjangan ekuitas**: `POL_5` & `equity_gap` (`src/demand.cpp`).
16. **Pasokan darurat kapal tanker dari cadangan**: `POL_7` di `AllocateSeasonalDemand` (`src/demand.cpp`).
17. **Pelacakan durasi pemulihan kekurangan**: `recovery_sum_ticks` (`src/demand.cpp`).
18. **Neraca air diskret independen**: `w_res` di `run_scenario` (`src/model.cpp`).
19. **Neraca energi diskret independen**: `e_res` di `run_scenario` (`src/model.cpp`).
20. **Neraca brine diskret independen**: `b_res` di `run_scenario` (`src/model.cpp`).
21. **Tata letak Struct-of-Arrays (SoA)**: `EntitySoA` (`include/registry.hpp`).
22. **Evaluasi all-pairs berarah `1020×1019`**: `EvaluateAllPairs` (`src/pairs.cpp`).
23. **Audit bitmap cakupan pasangan**: `WorkerScratch::bitmap` (`src/pairs.cpp`).
24. **Derau pasangan deterministik berbasis hash**: `pair_hash_noise` (`src/rng.cpp`).
25. **Klasifikasi rute domain**: `classify_route` (`src/pairs.cpp`).
26. **Generator `SplitMix64` & `xoshiro256++`**: `Xoshiro256Pp` (`src/rng.cpp`).
27. **Hash FNV-1a 64-bit atas byte CSV**: `Fnv1a::update_bytes` (`src/rng.cpp`).
28. **Pemformat desimal deterministik bebas lokal**: `append_f64` (`src/rng.cpp`).
29. **Common Random Numbers (CRN) 9 kebijakan**: `crn_seed` (`src/scenarios.cpp`).
30. **Paralelisme statis `std::thread` terurut**: `run_parallel` (`src/model.cpp`).
31. **Pengukuran nol alokasi hot-loop**: override `operator new` (`tests/selftest.cpp`).
32. **Uji statistik berpasangan & lantai SE**: `paired_stats` (`src/stats.cpp`).
33. **Deteksi hasil `hampa`**: `evaluate_hypotheses` (`src/stats.cpp`).
34. **Uji interaksi substitusi `POL_1 × POL_2`**: `InteractionCheck` (`src/stats.cpp`).
35. **Katalog parameter 30 ekosistem & 330 peran**: `eco_process_catalog` (`src/catalogs.cpp`).
36. **Generasi 6 jenis grafik SVG paralel**: `generate_all_svgs` (`src/report_svg.cpp`).

## 10. Kesimpulan dan Deviasi

- **Kesimpulan**: Seluruh `15/15` kriteria `tercapai`, 8 tuas kebijakan aktif, seluruh 3 hipotesis terkoroborasi, plasebo non-signifikan dan bit-identik di jalur label-nol, serta seluruh arsip terverifikasi.
- **Deviasi**: Tidak ada penyimpangan terhadap standar `UMM`, `SIM`, `SLB`, atau `CPP`. `scripts/compare_sim_code.py` hanya memindai `*.c`/`*.cpp`, sehingga perbandingan terhadap `day016e_hydria_go` dan `day018g_waterschap_rs` juga dihitung ulang secara hanya-baca untuk `.go`/`.rs`.

## 11. Referensi dan Jejak Artefak

- `det_csv_fnv1a`: `f044e7c242df3684`; `run1_hash`: `f044e7c242df3684`; `run2_hash`: `f044e7c242df3684`; `det_svg_fnv1a`: `eaf474b328c75098`; `small_csv_fnv1a`: `1cb05157f91c0669`.
- [SPEC.md](../../projects/cpp/day018i_clepsydra_cpp/SPEC.md), [results.json](../../outputs/day018i/results.json), [scenarios_all.csv.gz](../../outputs/day018i/scenarios_all.csv.gz), [svgs_all.tar.gz](../../outputs/day018i/svgs_all.tar.gz), [trace_sentinel_018i.csv.gz](../../outputs/day018i/traces/trace_sentinel_018i.csv.gz).
