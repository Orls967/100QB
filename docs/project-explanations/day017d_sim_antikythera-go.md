# Antikythera (`day017d`): Federasi Pusat Data, Pendinginan, dan Jadwal Komputasi Sintetis (S16, Go 1.22+, Skala `11e15`)

## 1. Ringkasan Eksekutif & Penegasan Lingkup Sintetis
- **FAKTA**: Proyek `day017d_antikythera_go` mengimplementasikan simulasi federasi pusat data sintetis skala `11e15` (`1.020` entitas, `330` peran, `30` ekosistem, `630` tick, `165` tahap, `97.200` skenario, `1.039.380` pasangan berarah/skenario) dalam Go `1.22+` murni tanpa dependensi eksternal.
- **ASUMSI**: Seluruh entitas, kapasitas komputasi/pendinginan/tangki termal, tarif waktu-guna, dan respons kebijakan adalah konstruksi sintetis; tidak ada klaim kalibrasi empiris atau panduan operasional pusat data dunia nyata.
- **BATAS MODEL**: `job-unit`, `heat-unit`, `credit-unit`, dan `tick` adalah satuan abstrak diskret; hasil tidak dapat diekstrapolasi langsung ke fasilitas fisik.

## 2. Arsitektur, Graf Operasional Eksplisit, dan Pemeriksaan Duplikasi
- **FAKTA**: Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `DataCenterLoad` di `day013d_pingheng_c` (penyeimbangan beban jaringan listrik nasional) serta modul pendinginan rantai dingin/HVAC di `day010h` dan `day010d`, tetapi **nol** kecocokan untuk `HyperscaleHalls`, `EdgeRooms`, `ColdAisles`, `BackupPower`, atau federasi S16 penjadwalan komputasi + pendinginan + tarif waktu-guna + migrasi lintas-hall.
- **FAKTA**: Graf operasional eksplisit (`internal/registry/registry.go`) menghubungkan `GridInterconnects`/`BackupPower` → `PowerDistributionUnits`/`UPSBanks` → `HyperscaleHalls`/`EdgeRooms` (`power_path`), `ChillerPlants` → `ColdAisles` → `HyperscaleHalls` (`heat_path`), `WorkloadSchedulers` → `BatchQueues`/`LatencySensitiveServices` → `HyperscaleHalls`/`EdgeRooms` (`schedule_dependency`), `MigrationLinks`/`NetworkSpines` antar-hall (`migration_link`), dan `TariffDesks`/`EnergyAuditors` (`tariff_window`).

## 3. Dimensi, Registry, dan 30 Ekosistem
- **FAKTA**: `BuildRegistry` membangkitkan `330` peran kanonis (`22` keluarga × `15` peran, masing-masing dipakai `>= 3×`), `30` ekosistem (`34` entitas/ekosistem, total `1.020` entitas `ENT_0000`–`ENT_1019`), dan `30` benchmark kontrol independen (`RunEcosystemBenchmarks`, `EvaluateAllEcosystems`).
- **FAKTA**: Empat ekosistem awal terkunci (`HyperscaleHalls`, `EdgeRooms`, `ColdAisles`, `BackupPower`) dilengkapi `26` komponen sintetis tambahan.

## 4. Tiga Neraca Independen (Residu Wajib Nol)
- **FAKTA**: Ketiga neraca dihitung dalam bilangan bulat diskret `int64` di `RunScenario` (`internal/model/model.go`) dengan masing-masing komponen berasal dari prosesnya sendiri:
  1. **Neraca Beban Kerja (`job-unit`)**: `initial_queued + arrived = completed + dropped + final_queued`.
  2. **Neraca Panas (`heat-unit`)**: `initial_thermal_store + generated_heat = removed_heat + dissipated_heat + final_thermal_store`.
  3. **Neraca Energi & Kredit (`credit-unit`)**: `initial_budget + budget_inflow = compute_cost + cooling_cost + backup_cost + final_budget`.

## 5. Mekanisme Inti & Grid Skenario (`97.200`)
- **FAKTA**: Grid `10` gangguan × `9` rezim beban × `5` rezim tarif × `4` kelas kapasitas × `6` aturan operasi × `9` kebijakan = `97.200` skenario dijalankan selama `630` tick (`3` siklus × `210` tick) melalui `DispatchWorkloadsByCapacity`, `RemoveHeatThroughCooling`, `SettleEnergyCostByTariff`, dan `EvaluateAllPairs`.

## 6. Sembilan Kebijakan (`POL_0`–`POL_8`), Trade-off, dan Hipotesis CRN
- **FAKTA**: Kedelapan tuas intervensi (`POL_1`–`POL_8`) aktif dan diuji berpasangan dengan Common Random Numbers (`CrnKey`) serta kontrol negatif plasebo bit-identik pada jalur label-nol.
- **HASIL**:
  - `H1_POL2_SetpointTradeoff` **tercapai** (`D1 cooling_energy = -8,56%`, `t = -32,17`; `throttle = +12.370,53%`, `t = 12,69`).
  - `H2_POL3_MigrationRelief` **tercapai** (`peak_temp = -6,66%`, `t = -74,23`; `mig_util = +45.633,27%`, `t = 32,90`).
  - `H3_POL5_PeakShavingReserve` **tercapai** (`D3 cost = -13,26%`, `t = -168,47`; `backup_reserve = -93,26%`, `t = -1.019,84`).
  - Interaksi `POL_1 × POL_4` = `-580,81` (`SE = 13,86`); plasebo `t = 0,00` (`placebo_significant = false`); `vacuous_flags = []` (`14/15` kriteria `tercapai`, `1/15` `belum tercapai`: `C15`).

## 7. Audit All-Pairs, Determinisme, dan Portabilitas
- **FAKTA**: `EvaluateAllPairs` mengevaluasi `1.039.380` pasangan berarah per skenario memakai bitmap pra-alokasi (`0` alokasi hot-loop), dengan audit lubang (`missing_pairs=1`) dan sensitivitas atribut pasangan di `selftest_test.go`.
- **HASIL**: `det_csv_fnv1a` = `7bb0703cd7acb1ba`, `run1_hash` = `7bb0703cd7acb1ba`, `run2_hash` = `7bb0703cd7acb1ba`, `det_svg_fnv1a` = `956f98598aa2bfd6`, `small_csv_fnv1a` = `0048cadfe10f5cc1` (identik `workers 1/2/4/8`, `-gcflags="all=-N -l"`, dan salinan `/tmp`), `spec_lock_hash` = `50a65139279c59879600ff1a7167fd12afb160f98bbee39b941274574ff2a50f`, runtime `65,423 s` (Run 1) & `68,680 s` (Run 2), `peak_rss = 136,9531 MiB`.

| Pemeriksaan | Status | Hasil |
|---|---|---|
| All-Pairs Bitmap (`1.039.380`) | `tercapai` | `pair_failures=0`, `self_pairs=0` |
| Tiga Neraca Independen | `tercapai` | `ledger_failures=0` |
| Determinisme & Paritas `1/2/4/8` | `tercapai` | `run1==run2==7bb0703cd7acb1ba`, `small==0048cadfe10f5cc1` |
| Kriteria `C01`–`C15` | `belum tercapai` (`C15`) | `14/15 tercapai`, `1/15 belum tercapai` (`C15` `logical_lines=2736` < `2775` tanpa `selftest_test.go`), `vacuous_flags=0` |

## 8. Tahapan `S001`–`S165`, Volume Output, dan Perbandingan Kode
- **FAKTA**: `RunStages` menghasilkan artefak `S001`–`S165` (kelompok `A`–`H`) dan `105.660` entri manifest logis (`>= 105.470`), `6.555` SVG valid dalam `6` jenis grafik, serta `97.200` baris skenario terverifikasi `bundle_svgs.py` dan `merge_scenarios.py`.

## 9. Landasan Teori & Pemetaan Fungsi Nyata (36 Butir)
1. **PRNG SplitMix64 (`NewSplitMix64`, `SplitMix64.Next`)**: inisialisasi state 64-bit independen per skenario agar bebas korelasi lintas-worker.
2. **PRNG xoshiro256++ (`NewXoshiro256PP`, `Xoshiro256PP.Next`)**: generator periode `2^256-1` tanpa berbagi state antargoroutine.
3. **Transformasi Seragam (`Xoshiro256PP.Float64`, `Intn`)**: konversi 53-bit presisi IEEE-754 ke `[0, 1)` untuk pengambilan sampel stokastik.
4. **Distribusi Normal Standar (`Xoshiro256PP.Normal`)**: transformasi Box-Muller untuk komponen derau dan aproksimasi Poisson besar.
5. **Distribusi Poisson (`Xoshiro256PP.Poisson`)**: pembangkitan kedatangan beban kerja diskret `job-unit` per klaster dan tick (`DispatchWorkloadsByCapacity`).
6. **Distribusi Log-Normal (`Xoshiro256PP.LogNormal`)**: pemodelan lonjakan berekor kanan pada rezim `LOAD_4_RightTailBurst`.
7. **Distribusi Beta (`Xoshiro256PP.Beta`, `gammaSimple`)**: dukungan sampel fraksi pemanfaatan kontinu pada rentang `[0, 1]`.
8. **Distribusi Kategorikal (`Xoshiro256PP.Categorical`)**: pemilihan diskret berbasis bobot non-negatif.
9. **Hashing Pasangan Deterministik (`PairHash`)**: fungsi pencampur bit 64-bit `(scID, i, j)` untuk derau evaluasi pasangan berarah.
10. **Pelindung Anti-FMA (`MulNoFMA`, `AddMulNoFMA`)**: direktif `//go:noinline` untuk mencegah kontraksi FMA lintas arsitektur pada ekspresi `a*b+c`.
11. **Hash Integritas Byte CSV (`FNV1aUpdate`)**: FNV-1a 64-bit deterministik atas byte keluaran CSV dan SVG.
12. **Konstruksi Registry Deterministik (`BuildRegistry`)**: pembangkitan `330` peran (`22×15`), `30` ekosistem, dan `1.020` entitas dengan cakupan peran `>= 3×`.
13. **Graf Operasional Eksplisit (`Registry.OpGraph`, `EcoRoute`)**: pengkodean rute deterministik `power_path`, `heat_path`, `migration_link`, `schedule_dependency`, dan `tariff_window`.
14. **Pemetaan Grid Skenario (`BuildFullGrid`, `BuildSmallGrid`)**: enumerasi ortogonal `10×9×5×4×6×9 = 97.200` skenario dan subset representatif `small`.
15. **Kunci Common Random Numbers (`ScenarioSpec.CrnKey`)**: penyamaan seed dasar lintas 9 kebijakan `POL_0`–`POL_8` pada sel skenario yang sama.
16. **Konfigurasi Tuas Kebijakan (`ConfigForPolicy`)**: aktivasi independen dan kombinasi (`POL_8 = POL_1 + POL_4`) tanpa pencabangan artifisial.
17. **Tarif Listrik Waktu-Guna (`TickTariff`, `IsCheapWindow`)**: profil datar, dua tingkat, tiga tingkat, lonjakan singkat, fluktuasi klaster, serta pengganda `D3`/`D9`.
18. **Rezim Kedatangan Beban (`RegimeLambda`)**: fungsi intensitas Poisson dan pangsa sensitif-latensi untuk `LOAD_0`–`LOAD_8`.
19. **Fungsi Skor Aturan Operasi (`RuleScore`)**: enam fungsi prioritas berbeda bentuk untuk `RULE_0`–`RULE_5`.
20. **Penjadwalan & Migrasi Beban (`DispatchWorkloadsByCapacity`)**: pemisahan antrean latensi/batch, penggeseran `POL_1`, migrasi `POL_3`, dan pembuangan antrean berlebih.
21. **Kapasitas Kelas Infrastruktur (`CapacityClass`)**: pemetaan `CAP_0`–`CAP_3` menjadi batas komputasi, pendinginan, dan tangki termal.
22. **Pembangkitan & Pembuangan Panas (`RemoveHeatThroughCooling`)**: dinamika `thermalStore`, setpoint `POL_2`, pra-pendinginan `POL_4`, pemulihan panas `POL_7`, dan drift sensor `D7`.
23. **Mekanisme Throttling Termal (`RemoveHeatThroughCooling`)**: penurunan kapasitas efektif komputasi secara kontinu di atas ambang `70.0` temp-unit.
24. **Penyelesaian Kredit & Daya Cadangan (`SettleEnergyCostByTariff`)**: akuntansi biaya grid dan `BackupPower` dengan lantai cadangan `ReserveFloor = 400`.
25. **Simulasi Multi-Siklus (`RunScenario`)**: integrasi `630` tick (`3` siklus) dengan verifikasi residu nol pada ketiga neraca `int64`.
26. **Paralelisme Statis Goroutine (`RunGrid`)**: partisi skenario statis berindeks berurutan dengan `pairs.Workspace` terisolasi per worker.
27. **Audit All-Pairs Bitmap (`EvaluateAllPairs`, `ResetBitmap`)**: evaluasi `1.039.380` pasangan berarah `(i, j)` dengan `0` alokasi heap di hot loop.
28. **Benchmark Kontrol 30 Ekosistem (`RunEcosystemBenchmarks`)**: verifikasi perbedaan substantif dan fixture tiap ekosistem.
29. **Telemetri Lapisan Ekosistem (`EvaluateAllEcosystems`, `ComputeEcosystemDiversity`)**: evaluasi skor komposit lintas 5 lapisan operasional (`Compute`, `Cooling`, `Power`, `Network`, `Control`).
30. **Pemeriksaan Fixture Hitung Tangan (`RunHandFixtures`)**: validasi analitik manual untuk `RuleScore`, `TickTariff`, `SettleEnergyCostByTariff`, dan `RemoveHeatThroughCooling`.
31. **Audit Hasil & Kontrol Plasebo (`CheckResults`, `VerifyPolicyLeversLive`, `VerifyGridCoverage`)**: pemeriksaan finiteness, batas, kolom konstan, keaktifan 8 tuas, dan plasebo bit-identik.
32. **Statistik Berpasangan & SE-Lantai (`pairedStats`, `AnalyzeCRN`)**: perhitungan rata-rata selisih, SE (`>= 1e-6`), `t-stat`, Cohen's `d`, dan deteksi `vacuous_flags`.
33. **Uji Hipotesis & Interaksi (`AnalyzeCRN`)**: pengujian `H1_POL2_SetpointTradeoff`, `H2_POL3_MigrationRelief`, `H3_POL5_PeakShavingReserve`, dan interaksi `POL_1 × POL_4`.
34. **Generator Visualisasi SVG (`GenerateSVGs`)**: pembuatan `6.555` SVG valid dalam `6` jenis grafik (`renderLineSeries` s.d. `renderLedgerStack`) dengan hash unik.
35. **Manajemen Tahap & Manifest (`RunStages`)**: pencatatan artefak `S001`–`S165`, telemetri 30 ekosistem, kelompok `A`–`H`, dan `105.660` entri manifest logis.
36. **Serialisasi & Finalisasi (`WriteScenariosAndSamples`, `WriteTraces`, `FinalizeResultsJSON`)**: ekspor CSV deterministik, 60 sampel, trace gabungan, dan `results.json`.

## 10. Deviasi & Batas Model
- **Errata audit 2026-12-13 (`F-05` retroaktif, `SIM-10`)**: Penghitung baris semula ikut memindai berkas uji (`selftest_test.go`; selisih bersih `-70` baris logika; `finalize` kini menghitung ulang baris dari sumber, bukan dari `run_meta.json`). Setelah berkas uji dikecualikan, baris logika produksi menjadi `2.736` (< `2.775`), sehingga `C15_ScopePortabilityDocs` turun jujur menjadi `belum tercapai` tanpa kode pengisi. `results.json` dibangkitkan ulang lewat `finalize` dari artefak run yang sama; seluruh hash, runtime, dan RSS tidak berubah. Ringkasan kriteria menjadi `14/15` `tercapai`, `1/15` `belum tercapai` (semula `15/15`).
- **Deviasi Izin Pengguna (`SIM-10`)**: batas maksimum commit untuk `day017d` dinaikkan dari `15` menjadi `22` sesuai izin eksplisit pengguna (realisasi tetap hemat).
- **Batas Model**: kapasitas, tarif, ambang throttling, dan efek kebijakan bersifat sintetis; tidak ada klaim validitas empiris.

## 11. Status Akhir & Referensi Artefak
- **Artefak**: [SPEC.md](../../projects/go/day017d_antikythera_go/SPEC.md), [results.json](../../outputs/day017d/results.json), [selftest_test.go](../../projects/go/day017d_antikythera_go/selftest_test.go).
