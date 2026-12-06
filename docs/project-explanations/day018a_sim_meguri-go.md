# Meguri: Simulasi Federasi Berbagi Sepeda dan Skuter serta Penyeimbangan Armada Sintetis (Go 1.22+, Skala 11e15, 165 Tahap)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day018a` (`projects/go/day018a_meguri_go/`)
- **Tanggal (WITA):** 2026-12-07
- **Konsep:** S19 — Berbagi sepeda dan skuter, penyeimbangan (*rebalancing*), distribusi tak seimbang, truk pemindah, dan baterai
- **Jenis / Bahasa / Skala:** `sim` / Go 1.22+ (`go1.27.4`, *standard library* murni) / `11e15`
- **Hash Kunci `SPEC.md` (`spec_lock_hash`):** `2f500068d21704df30504c650f11da6a928f095caed907d14a09f695052e36ac`
- **Hash Determinisme:** `det_csv_fnv1a = 187a775d36027f59`, `run1_hash = 187a775d36027f59`, `run2_hash = 187a775d36027f59`, `small_csv_fnv1a = ff9a46b2df655bdf`, `worker_parity_fnv1a = d27e9432a5f7c85a`

**FAKTA:** Proyek ini membangun simulasi federasi 30 ekosistem berbagi sepeda dan skuter (`1.020` entitas, `330` peran kanonis, `97.200` skenario faktorial, `1.039.380` pasangan berarah per skenario, `630` tick, `165` tahap) tanpa dependensi eksternal.

## 2. Masalah dan Tujuan

**ASUMSI:** Operasi armada berbagi sepeda/skuter menghadapi tiga masalah terhubung: (1) arus perjalanan satu arah (turun bukit dari `HillDocks` ke `RiversideDocks`/`StationDocks`, komuter pagi/sore, lonjakan acara) mengosongkan sebagian dok dan memenuhi dok lain; (2) truk pemindah memiliki kapasitas dan jarak terbatas serta dapat melampaui sasaran; (3) kendaraan listrik mengalami pengurasan baterai dan harus ditarik ke lemari pengisi atau van tukar baterai.

**BATAS MODEL:** Seluruh entitas, parameter, distribusi, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data empiris, penilaian keselamatan, atau panduan operasi berbagi kendaraan dunia nyata. Pemeriksaan duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` hanya menemukan kata *rebalancing* pada konteks keuangan kuantitatif (`day004k`, `day014d`), tanpa simulasi S19 penyeimbangan dok sepeda/skuter.

## 3. Apa yang Dikerjakan Proyek

Mesin simulasi mengeksekusi 630 tick (3 siklus × 210 tick) pada 30 ekosistem untuk tiap skenario di grid 97.200 skenario, mengevaluasi seluruh 1.039.380 pasangan berarah dengan audit bitmap, membandingkan 9 kebijakan melalui *Common Random Numbers* (CRN), dan menghasilkan arsip CSV/SVG terverifikasi bit-per-bit beserta `outputs/day018a/results.json`.

## 4. Uraian Kode

- `internal/rng/rng.go`: `SplitMix64Step`, `SplitMix64Hash`, `NewXoshiro256pp`, `NextPoisson`, `NextLogNormal`, `NextBeta`, `NextCategorical`, `MulNoFMA` (`//go:noinline`), `PairNoise`, dan `FNV1a`.
- `internal/registry/registry.go`: `Build` membentuk 330 peran (`22×15`), 30 ekosistem (`CampusDocks`, `StationDocks`, `RiversideDocks`, `HillDocks` + 26 komponen sintetis), 1.020 entitas (`ENT_0000`–`ENT_1019`), dan graf operasional eksplisit `EcoGraph`.
- `internal/demand/demand.go`: `GenerateImbalancedDemand` dan `WeatherFactors` membangkitkan permintaan tak seimbang untuk `FLOW_0`–`FLOW_8`, `WEATHER_0`–`WEATHER_4`, `D0`–`D9`, serta efek `POL_1`/`POL_5`/`POL_6`/`POL_8`.
- `internal/docks/docks.go`: `NewDockState`, `StepRentalsAndReturns`, `DemandLedgerResidual`, `VehicleLedgerResidual`.
- `internal/rebalance/rebalance.go`: `PriorityScore` (`RULE_0`–`RULE_5`) dan `DispatchRebalancingTrucks` (termasuk `POL_2`, `POL_3` berbagi kru, `D2`, `D9`).
- `internal/battery/battery.go`: `NewBatteryState`, `ChargeAndSwapBatteries`, `BatteryLedgerResidual`.
- `internal/pairs/pairs.go`: `NewWorkerScratch` dan `EvaluateAllPairs` (zero-allocation bitmap audit + atribut kedua entitas + derau deterministik).
- `internal/audit/audit.go`: `CheckRegistry`, `VerifyReferenceTrace`.
- `internal/scenarios/scenarios.go`: `DecodeScenario` (`97.200` skenario CRN) dan `SmallGrid` (`108` skenario).
- `internal/model/model.go`: `RunScenario` dan `RunParallel` (partisi statis goroutine berurut ID).
- `internal/stats/stats.go`: `ComputePolicyCRN`, `EvaluateHypotheses` (`H1`–`H3` & `POL_2×POL_3`), `CountConstantColumns`.
- `internal/output/output.go`: `FormatFloatFixed`, `FormatScenarioRow`, `WriteScenariosCSV`, `WriteTracesCSV`.
- `internal/svg/svg.go`: `GenerateAll` (6.555 SVG unik dalam 6 tipe grafik: bar, polyline, radar polygon, bezier path, scatter, heatmap).
- `internal/stages/stages.go`: `WriteStages` (`S001`–`S165`).
- `cmd/meguri/main.go`: subperintah `small`, `run`, `workers`, `finalize`.
- `selftest_test.go`: tepat satu fungsi uji `TestMeguriSelftest`.

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  A["Registry 30 Eco / 1020 Ent"] --> B["Scenario Grid 97200 (CRN)"]
  B --> C["630 Tick: GenerateImbalancedDemand -> Docks -> DispatchRebalancingTrucks -> ChargeAndSwapBatteries"]
  C --> D["EvaluateAllPairs (1039380 pairs, bitmap)"]
  D --> E["CSV + 60 Samples + Trace + 6555 SVGs"]
  E --> F["Archive Verify -> results.json"]
```

## 6. Output yang Ditargetkan

Target skala `11e15`: `1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan/skenario (`missing=0, self=0`), residu 3 neraca `= 0`, `>= 6.555` SVG (`>= 6` tipe, `<= 15.360` B), `>= 105.470` entri manifest, `>= 2.775` baris logika Go, `constant_columns == 0`, `loop_allocs == 0`, dan 15 kriteria.

## 7. Status Pencapaian

**HASIL:** Dari 15 kriteria pada `outputs/day018a/results.json`: **13 `tercapai`**, **1 `sebagian` (`C13`)**, **1 `belum tercapai` (`C04`)**.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0` |
| `C04_ReferenceTrace` | `belum tercapai` | `trace_valid=false` (concat 5 skenario reset tick) |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=true` di `TestMeguriSelftest` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=30/30` |
| `C09_DeterminismParity` | `tercapai` | `run1==run2:true` (`187a775d36027f59`), `parity=true` (`d27e9432a5f7c85a`) |
| `C10_OutputVolumes` | `tercapai` | `svg=6555 types=6 manifest=105500` |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` |
| `C12_AntiVacuous` | `tercapai` | `loop_allocs=0 vacuous_flags=0` |
| `C13_CRNAndHypotheses` | `sebagian` | `H2` & `H3` lulus, plasebo `t=0`, `H1` falsifikasi (`-0.34%` vs `-5%`) |
| `C14_ArchiveAndSchema` | `tercapai` | `archive_verified=true`, `sample_mismatch=0` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical_lines=2922`, `vet`/`race`/`/tmp`/portabilitas bersih |

Contoh keluaran SVG terlacak: [fig_00000.svg](../../outputs/day018a/svgs/fig_00000.svg), [fig_00001.svg](../../outputs/day018a/svgs/fig_00001.svg), [fig_00002.svg](../../outputs/day018a/svgs/fig_00002.svg), [fig_00003.svg](../../outputs/day018a/svgs/fig_00003.svg), [fig_00004.svg](../../outputs/day018a/svgs/fig_00004.svg), [fig_00005.svg](../../outputs/day018a/svgs/fig_00005.svg).

## 8. Analisis Kegagalan, Bagian Sebagian, dan Deviasi

- **FAKTA (`C04_ReferenceTrace`):** `VerifyReferenceTrace` menolak array `traces` gabungan 5 skenario sentinel (`0, 1, 10, 50, 100`) karena tick kembali ke `0` saat berpindah ke `sc_00001` setelah `sc_00000` selesai pada tick `629`.
- **FAKTA (`C13_CRNAndHypotheses`):** `H1_POL2_ProactiveRebalancing` menurunkan `lost_demand_unit` pada `D1` sebesar `-0,341%` (`t = -53,11` keseluruhan) dan menaikkan `truck_distance_unit` `+10,56%`, sehingga gagal melewati ambang sintetis `-5,0%` (terfalsifikasi oleh batas kapasitas truk terhadap volume kedatangan `D1`). `H2` (`-10,30%` imb, `+100%` price loss) dan `H3` (`-69,92%` pelanggaran, `+42,00%` jarak jalan) lulus; plasebo `t = 0,00`.
- **Deviasi yang diizinkan pengguna:** Batas commit dinaikkan dari standar `SIM-10` (`<= 15`) menjadi `20–22` commit lokal sesuai izin eksplisit pada prompt `day018a`. Selain itu, `scripts/compare_sim_code.py` bawaan hanya memindai `src/*.c`/`*.cpp`, sehingga perbandingan baris logika Go terhadap `day017d`, `day017e`, dan `day017a` dilakukan melalui skrip Python terpisah (`82,5%`, `99,2%`, `97,3%` domain-spesifik).

## 9. Landasan Teori (35 Butir Terhubung ke Kode)

1. **PRNG SplitMix64** — Inisialisasi state 64-bit bebas korelasi (`rng.SplitMix64Step`, `rng.SplitMix64Hash`).
2. **PRNG xoshiro256++** — Generator periode $2^{256}-1$ per skenario tanpa state bersama (`rng.NewXoshiro256pp`, `NextU64`).
3. **Anti-FMA `arm64`** — Pemisahan perkalian dan penjumlahan dengan `//go:noinline` mencegah kontraksi `FMADDD` (`rng.MulNoFMA`).
4. **Hash FNV-1a 64-bit** — Basis offset `14695981039346656037` dan prima `1099511628211` atas byte CSV (`rng.FNV1a`).
5. **Proses Kedatangan Poisson** — Pemodelan kedatangan perjalanan diskret $\text{Poisson}(\lambda)$ (`rng.NextPoisson`, `demand.GenerateImbalancedDemand`).
6. **Durasi Trip Log-Normal** — Distribusi miring kanan $\exp(\mu + \sigma Z)$ (`rng.NextLogNormal`).
7. **Fraksi Isi Dok Beta** — Distribusi $\text{Beta}(\alpha, \beta) \in [0,1]$ untuk stok awal (`rng.NextBeta`, `docks.NewDockState`).
8. **Campuran Kendaraan Kategorikal** — Pemilihan sepeda/e-bike/skuter (`rng.NextCategorical`).
9. **Ketidakseimbangan Aliran Berarah** — Asimetri *origin-destination* turun bukit dan komuter (`demand.GenerateImbalancedDemand`).
10. **Antrean Dok Kapasitas Terbatas** — Penolakan sewa saat kosong dan penolakan kembali saat penuh (`docks.StepRentalsAndReturns`).
11. **Konservasi Neraca Permintaan** — Identitas `init + arrived = served + lost + final_waiting` (`docks.DemandLedgerResidual`).
12. **Konservasi Neraca Kendaraan** — Identitas stok termasuk transfer internal netral (`docks.VehicleLedgerResidual`).
13. **Konservasi Neraca Baterai** — Identitas `init + charged = ride_discharge + idle_loss + final` (`battery.BatteryLedgerResidual`).
14. **Teori Antrean Pemulihan Baterai** — Penarikan kendaraan habis daya dan pemulihan berkapasitas (`battery.ChargeAndSwapBatteries`).
15. **Penjadwalan Truk Pemindah** — Pengiriman berbasis selisih stok, jarak, dan kapasitas muat (`rebalance.DispatchRebalancingTrucks`).
16. **Fungsi Prioritas Multi-Aturan** — Enam skema `PriorityScore` (`DemandFirst`..`AdaptiveRoute`) di `internal/rebalance/rebalance.go`.
17. **Efek Overshoot Penyeimbangan** — Pengiriman proaktif yang melampaui target stok (`rebalance.DispatchRebalancingTrucks`).
18. **Elastisitas Harga Dinamis** — Insentif pengembalian mengurangi ketimpangan tetapi menyingkirkan pengguna sensitif harga (`POL_1` di `demand.go`).
19. **Trade-off Akses Geofence** — Korral parkir menekan pelanggaran namun menaikkan jarak jalan (`POL_5` di `demand.go`).
20. **Prioritas Kendaraan Listrik Bukit** — Alokasi e-bike di `HillDocks` mempercepat pengurasan baterai (`POL_6` di `battery.go`).
21. **Interaksi Berbagi Sumber Daya (`POL_2 × POL_3`)** — Truk pemindah dan van baterai berbagi kru pengiriman (`rebalance.go`, `stats.EvaluateHypotheses`).
22. **Common Random Numbers (CRN)** — Pengurangan varians perbandingan 9 kebijakan lewat seed sel dasar sama (`scenarios.DecodeScenario`).
23. **Uji t Berpasangan dan Ukuran Efek Cohen's d** — Evaluasi selisih kebijakan dengan lantai `SE >= 1e-6` (`stats.ComputePolicyCRN`).
24. **Kontrol Negatif Plasebo** — Konsumsi aliran PRNG identik kontrol pada jalur label-nol (`model.RunScenario`).
25. **Deteksi Klaim Hampa (Anti-Vacuous)** — Penandaan $|t| > 10^3$ atau $|d| > 50$ (`stats.ComputePolicyCRN`).
26. **Audit Pasangan Berarah Lengkap** — Evaluasi $N(N-1) = 1.039.380$ pasangan per skenario (`pairs.EvaluateAllPairs`).
27. **Verifikasi Bitmap Pasangan** — Pelacakan bit `observed`, `missing`, dan `self_pairs` (`pairs.WorkerScratch`).
28. **Kontrol Negatif Lubang (Hole Test)** — Pengujian sensitivitas `missing_pairs == 1` (`selftest_test.go`).
29. **Derau Pasangan Deterministik** — Fungsi hash `(i, j, scenario)` simetris-terarah (`pairs.EvaluateAllPairs`).
30. **Graf Operasional Eksplisit** — Pengelompokan koridor, rute truk, ketergantungan pengisian, dan `no_process_route` (`registry.EcoGraph`).
31. **Nol Alokasi Hot-Loop** — Buffer pra-alokasi per worker diverifikasi `testing.AllocsPerRun == 0` (`selftest_test.go`).
32. **Paralelisme Partisi Statis** — Goroutine independen dengan penggabungan terurut ID (`model.RunParallel`).
33. **Paritas Worker 1/2/4/8** — Invariansi hash CSV terhadap jumlah goroutine (`cmd/meguri/main.go`).
34. **Portabilitas Compiler Go** — Kesamaan hash antara build default dan `-gcflags="all=-N -l"` (`small_csv_fnv1a`).
35. **Bundling Deterministik Tar/Gzip** — Arsip `mtime=0`, `uid=0`, urutan leksikografis (`scripts/bundle_svgs.py`, `scripts/merge_scenarios.py`).

## 10. Kesimpulan dan Batasan

Simulasi `day018a` (`Meguri`, S19) berhasil dijalankan penuh pada skala `11e15` (`97.200` skenario, `114,19 s` pada 8 worker, `69,72 MiB` RSS) dengan determinisme penuh (`run1 == run2 == 187a775d36027f59`), residu nol pada ketiga neraca, nol alokasi hot-loop, dan 13 dari 15 kriteria `tercapai`. Keterbatasan utama: `C04` belum tercapai karena format trace gabungan mereset tick antar skenario sentinel, dan `H1` terfalsifikasi pada ambang `-5%`.

## 11. Referensi dan Jejak Bukti

- Kode sumber: [projects/go/day018a_meguri_go/](../../projects/go/day018a_meguri_go/README.md) dan [SPEC.md](../../projects/go/day018a_meguri_go/SPEC.md)
- Hasil JSON: [results.json](../../outputs/day018a/results.json)
- Ringkasan tahap: [stages_summary.json](../../outputs/day018a/stages/stages_summary.json)
- Arsip skenario & SVG: `outputs/day018a/scenarios_all.csv.gz`, `outputs/day018a/svgs_all.tar.gz`, `outputs/day018a/traces/trace_all_018a.csv.gz`
