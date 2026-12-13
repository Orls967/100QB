# Taxis (`day017e`): Federasi Jadwal Kereta dan Rotasi Rangkaian Sintetis (S18, C++20, Skala `11e15`)

## 1. Ringkasan Eksekutif & Penegasan Lingkup Sintetis
- **FAKTA**: Proyek `day017e_taxis_cpp` mengimplementasikan simulasi federasi jadwal kereta, rotasi rangkaian dan kru, serta penularan keterlambatan sintetis skala `11e15` (`1.020` entitas, `330` peran, `30` ekosistem, `630` tick, `165` tahap, `97.200` skenario, `1.039.380` pasangan berarah/skenario) dalam C++20 murni (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`).
- **ASUMSI**: Seluruh entitas, kapasitas slot, rangkaian, kru, distribusi permintaan/keterlambatan, dan kebijakan adalah asumsi sintetis; bukan data operator atau panduan penjadwalan kereta dunia nyata.
- **BATAS MODEL**: `load-unit`, `trainset-unit`, `delay-tick-unit`, dan `tick` adalah satuan diskret abstrak.

## 2. Arsitektur, Graf Operasional Eksplisit, dan Pemeriksaan Duplikasi
- **FAKTA**: Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` untuk `train timetable`, `rolling stock`, `delay propagation`, `track capacity`, `crew rostering`, `CommuterLines`, `FreightLines`, `DepotYards`, dan `StationHubs` menghasilkan **nol** kecocokan. Model S18 ini terpisah dari `day017d_antikythera_go` (pusat data), `day017a_polder_rs` (pesisir), dan `day016b_stoa_cpp` (perpustakaan).
- **FAKTA**: Graf operasional eksplisit (`src/registry.cpp`) menghubungkan `CommuterLines`/`FreightLines` → `TrackSegments`/`JunctionSwitches`/`SignalBlocks` → `StationHubs`/`PlatformTracks` (`shared_slot`), `TrainsetPools`/`SpareTrainsets` ↔ `DepotYards`/`MaintenanceBays` (`trainset_rotation`), `CrewRosters`/`RelievingCrews` (`crew_dependency`), `StationHubs`/`InterchangeCorridors` ↔ `CommuterLines`/`ReplacementBuses` (`passenger_connection`), dan `TimetableDesks`/`DelayLedgers` (`delay_contagion`).

## 3. Dimensi, Registry, dan 30 Ekosistem
- **FAKTA**: `build_registry` membangkitkan `330` peran kanonis (`22×15`, min pakai `3×`), `30` ekosistem (`34` entitas/ekosistem, total `1.020` entitas), serta benchmark dan skor komposit independen (`run_ecosystem_benchmarks`, `compute_ecosystem_composite_scores`).
- **FAKTA**: Empat ekosistem awal terkunci (`CommuterLines`, `FreightLines`, `DepotYards`, `StationHubs`) dilengkapi `26` komponen sintetis tambahan.

## 4. Tiga Neraca Independen (Residu Wajib Nol)
- **FAKTA**: Ketiga neraca dihitung dalam `int64_t` di `run_scenario` (`src/model.cpp`):
  1. **Neraca Muatan (`load-unit`)**: `initial_waiting + arrived = carried + abandoned + final_waiting`.
  2. **Neraca Rangkaian (`trainset-unit`)**: `initial_serviceable + restored = failed + withdrawn_for_maintenance + final_serviceable`.
  3. **Neraca Keterlambatan (`delay-tick-unit`)**: `initial_delay + primary_delay + propagated_delay = absorbed_delay + recovered_delay + final_delay`.

## 5. Mekanisme Inti & Grid Skenario (`97.200`)
- **FAKTA**: Grid `10` gangguan × `9` permintaan × `5` keterlambatan × `4` kapasitas × `6` aturan × `9` kebijakan = `97.200` skenario dijalankan `630` tick melalui `allocate_track_slots`, `rotate_trainsets`, `rotate_crews`, `propagate_delay_across_dependencies`, dan `evaluate_all_pairs`.

## 6. Sembilan Kebijakan (`POL_0`–`POL_8`), Trade-off, dan Hipotesis CRN
- **FAKTA**: Kedelapan tuas intervensi (`POL_1`–`POL_8`) hidup dan diuji berpasangan dengan Common Random Numbers (`crn_key()`) serta kontrol plasebo bit-identik di jalur label-nol.
- **HASIL**:
  - `H1_POL2_BufferTradeoff` **tercapai** (`D1 prop_delay = -77,65%`, `t = -321,45`; `carried = -4,31%`, `t = -20,47`).
  - `H2_POL3_HoldContagion` **tercapai** (`conn_ratio = +12,93%`, `t = 1.039,45`; `prop_delay = +1.686,26%`, `t = 101,57`).
  - `H3_POL7_ShortTurnStranding` **tidak tercapai** pada ambang `+5%` (`D1 healthy_carried = +2,04%`, `t = 13,18`; `stranded = +80.164,07%`, `t = 154,72`), sehingga `C13_CRNAndHypotheses` berstatus `sebagian` (`13/15` `tercapai`, `1/15` `belum tercapai` `C15` setelah errata `F-05`, `1/15` `sebagian`).
  - Interaksi `POL_1 × POL_5` = `+46,62` (`SE = 0,80`); plasebo `t = 0,00` (`placebo_significant = false`); `vacuous_flags = []`.

## 7. Audit All-Pairs, Determinisme, dan Portabilitas
- **FAKTA**: `evaluate_all_pairs` mengevaluasi `1.039.380` pasangan berarah per skenario menggunakan bitmap pra-alokasi (`loop_allocs = 0` diuji lewat override `operator new` di `tests/selftest.cpp`).
- **HASIL**: `det_csv_fnv1a` = `c55764c589f509e3`, `run1_hash` = `c55764c589f509e3`, `run2_hash` = `c55764c589f509e3`, `det_svg_fnv1a` = `8e835e597d5a2d59`, `small_csv_fnv1a` = `1628e91bef287ca3` (identik `-O0` vs `-O2`, `workers 1/2/4/8`, dan `/tmp`), `spec_lock_hash` = `37dfac44f754a14483355282a3db956118703e646d3f0ed08edafedd0ace09bc`, runtime `60,104 s` (`67,125 s` & `62,458 s`), `peak_rss = 62,00 MiB`.

| Pemeriksaan | Status | Hasil |
|---|---|---|
| All-Pairs Bitmap (`1.039.380`) | `tercapai` | `pair_failures=0`, `self_pairs=0`, `loop_allocs=0` |
| Tiga Neraca Independen | `tercapai` | `ledger_failures=0` |
| Determinisme & Paritas `1/2/4/8` | `tercapai` | `run1==run2==c55764c589f509e3`, `small==1628e91bef287ca3` |
| Kriteria `C01`–`C15` | `sebagian` | `13/15 tercapai`, `1/15 sebagian` (`C13` `H3` `+2,04%`), `1/15 belum tercapai` (`C15` `logical_lines=2676` < `2775` tanpa `tests/`) |

## 8. Tahapan `S001`–`S165`, Volume Output, dan Perbandingan Kode
- **FAKTA**: `run_stages` menulis artefak `S001`–`S165` (kelompok `A`–`H`) dan `105.660` entri manifest logis (`>= 105.470`), `6.555` SVG valid (`6` jenis grafik), serta `97.200` baris skenario terverifikasi `bundle_svgs.py` dan `merge_scenarios.py`.

## 9. Landasan Teori & Pemetaan Fungsi Nyata (36 Butir)
1. **PRNG SplitMix64 (`SplitMix64::next`)**: pembangkit seed 64-bit independen per skenario.
2. **PRNG xoshiro256++ (`Xoshiro256PP::next`)**: generator utama bebas status bersama antarthreadd.
3. **Transformasi Seragam (`Xoshiro256PP::uniform01`, `intn`)**: sampel seragam IEEE-754 `[0, 1)`.
4. **Distribusi Normal Standar (`Xoshiro256PP::normal`)**: Box-Muller untuk aproksimasi Poisson besar dan komponen stokastik.
5. **Distribusi Poisson (`Xoshiro256PP::poisson`)**: kedatangan muatan `load-unit` per klaster dan tick (`allocate_track_slots`).
6. **Distribusi Log-Normal (`Xoshiro256PP::log_normal`)**: lonjakan berekor kanan (`DEMAND_4`) dan durasi keterlambatan primer (`propagate_delay_across_dependencies`).
7. **Distribusi Beta (`Xoshiro256PP::beta`, `gamma_simple`)**: dukungan distribusi rasio pemanfaatan pada `[0, 1]`.
8. **Distribusi Kategorikal (`Xoshiro256PP::categorical`)**: pemilihan diskret berbobot tanpa `std::*_distribution`.
9. **Hash Pasangan Deterministik (`pair_hash`)**: pencampur bit `(sc_id, i, j)` untuk derau pasangan berarah.
10. **Hash Byte FNV-1a (`fnv1a_update`, `fnv1a_hex`)**: checksum integritas byte CSV dan SVG.
11. **Pemformat CSV Deterministik (`append_fixed`, `append_i64`)**: serialisasi numerik konsisten antara `-O0` dan `-O2`.
12. **Konstruksi Registry (`build_registry`)**: `330` peran (`22×15`), `30` ekosistem, `1.020` entitas `EntitySoA`.
13. **Graf Operasional Eksplisit (`Registry::op_graph`, `eco_route`)**: pengkodean `shared_slot`, `trainset_rotation`, `crew_dependency`, `passenger_connection`, dan `delay_contagion`.
14. **Grid Skenario (`build_full_grid`, `build_small_grid`)**: `97.200` skenario ortogonal dan subset `small`.
15. **Kunci CRN (`ScenarioSpec::crn_key`)**: penyamaan aliran PRNG lintas `POL_0`–`POL_8`.
16. **Konfigurasi Kebijakan (`config_for_policy`)**: pemetaan tuas `POL_1`–`POL_8` termasuk kombinasi `POL_8 = POL_1 + POL_5`.
17. **Fungsi Prioritas Aturan (`rule_priority_score`)**: enam fungsi skor berbeda bentuk untuk `RULE_0`–`RULE_5`.
18. **Intensitas Permintaan (`demand_lambda`)**: fungsi laju Poisson dan pangsa komuter untuk `DEMAND_0`–`DEMAND_8`.
19. **Alokasi Slot Jalur (`allocate_track_slots`)**: alokasi kapasitas segmen/wesel, penyangga `POL_2`, ekspres `POL_4`, jendela barang `POL_6`, dan short-turn `POL_7`.
20. **Kelas Kapasitas (`capacity_class`)**: pemetaan `CAP_0`–`CAP_3` ke batas slot, rangkaian, cadangan hub, dan kru relief.
21. **Rotasi Rangkaian (`rotate_trainsets`)**: kegagalan (`D3`), pemeliharaan berkala, antrean bengkel (`D8`), dan penyebaran cadangan `POL_1`.
22. **Rotasi & Kru Relief (`rotate_crews`)**: ketersediaan kru (`D5`/`D9`), lembur, dan kolam kru `POL_5`.
23. **Penularan Keterlambatan (`propagate_delay_across_dependencies`)**: primer `DELAY_0`–`DELAY_4`, penularan sumber daya/koneksi `POL_3`, penyerapan `POL_2`, dan pemulihan.
24. **Simulasi 630 Tick (`run_scenario`)**: integrasi 3 siklus dengan verifikasi residu nol pada ketiga neraca `int64_t`.
25. **Paralelisme Statis (`run_grid`)**: `std::thread` `1/2/4/8` worker dengan partisi statis dan penggabungan berurut ID.
26. **Audit All-Pairs Bitmap (`evaluate_all_pairs`, `PairWorkspace::reset_bitmap`)**: evaluasi `1.039.380` pasangan berarah dengan `0` alokasi heap.
27. **Pelacak Alokasi Heap (`operator new` di `tests/selftest.cpp`)**: pembuktian empiris `loop_allocs == 0` saat runtime selftest.
28. **Benchmark 30 Ekosistem (`run_ecosystem_benchmarks`)**: verifikasi perbedaan substantif dan fixture tiap ekosistem.
29. **Skor Komposit Ekosistem (`compute_ecosystem_composite_scores`, `count_distinct_ecosystem_scores`)**: metrik komposit lintas 5 lapisan S18.
30. **Fixture Hitung Tangan (`run_hand_fixtures`)**: validasi analitik manual untuk `rule_priority_score`, `allocate_track_slots`, `rotate_trainsets`, `rotate_crews`, dan `propagate_delay_across_dependencies`.
31. **Audit Hasil (`check_results`, `verify_grid_coverage`, `verify_ledger_conservation_invariants`)**: verifikasi finiteness, batas, kolom konstan, keaktifan 8 tuas, lubang, sensitivitas, dan plasebo.
32. **Statistik Berpasangan (`paired_stats`, `analyze_crn`)**: rata-rata selisih, `SE >= 1e-6`, `t-stat`, Cohen's `d`, dan `vacuous_flags`.
33. **Uji Hipotesis & Interaksi (`analyze_crn`)**: evaluasi `H1_POL2_BufferTradeoff`, `H2_POL3_HoldContagion`, `H3_POL7_ShortTurnStranding`, interaksi `POL_1 × POL_5`, dan plasebo.
34. **Generator SVG (`generate_svgs`)**: pembuatan `6.555` SVG valid dalam `6` jenis grafik (`render_line_series` s.d. `render_ledger_stack`).
35. **Tahap & Manifest (`run_stages`)**: penulisan artefak `S001`–`S165` dan `105.660` entri `logical_manifest.csv`.
36. **Serialisasi & Finalisasi (`write_scenarios_and_samples`, `write_traces`, `finalize_results_json`)**: ekspor CSV deterministik, 60 sampel, trace gabungan, dan `results.json`.

## 10. Deviasi & Batas Model
- **Errata audit 2026-12-13 (`F-05` retroaktif, `SIM-10`)**: Penghitung baris semula ikut memindai berkas uji (`tests/selftest.cpp` lewat `Makefile`; selisih bersih `-109` baris logika; `finalize` kini memakai hitungan saat build, bukan `run_meta.txt`). Setelah berkas uji dikecualikan, baris logika produksi menjadi `2.676` (< `2.775`), sehingga `C15_ScopePortabilityDocs` turun jujur menjadi `belum tercapai` tanpa kode pengisi. `results.json` dibangkitkan ulang lewat `finalize` dari artefak run yang sama; seluruh hash, runtime, dan RSS tidak berubah. Ringkasan kriteria menjadi `13/15` `tercapai`, `1/15` `sebagian` (`C13`), `1/15` `belum tercapai` (`C15`) (semula `14/15` + `1/15` `sebagian`).
- **Deviasi Izin Pengguna (`SIM-10`)**: jumlah commit untuk `day017e` ditetapkan wajib **20–22 commit** (1,5× dari batas standar `15`) atas izin eksplisit pengguna.
- **Batas Model**: seluruh parameter slot, rotasi, dan keterlambatan bersifat sintetis.

## 11. Status Akhir & Referensi Artefak
- **Artefak**: [SPEC.md](../../projects/cpp/day017e_taxis_cpp/SPEC.md), [results.json](../../outputs/day017e/results.json), [selftest.cpp](../../projects/cpp/day017e_taxis_cpp/tests/selftest.cpp).
