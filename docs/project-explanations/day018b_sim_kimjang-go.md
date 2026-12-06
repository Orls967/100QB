# Kimjang: Simulasi Federasi Makanan Sekolah dan Bank Pangan Sintetis (Go 1.22+, Skala 11e15, 165 Tahap)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day018b` (`projects/go/day018b_kimjang_go/`)
- **Tanggal (WITA):** 2026-12-07
- **Konsep:** S20 — Makanan sekolah dan bank pangan; stok mudah rusak, jadwal distribusi, dan donasi
- **Jenis / Bahasa / Skala:** `sim` / Go 1.22+ (`go1.27.4`, *standard library* murni) / `11e15` (batas keluaran, manifest, baris logika, dan teori 1,5×)
- **Hash Kunci `SPEC.md` (`spec_lock_hash`):** `d151af111713dc1928d71dfa3ba39c8f3c1233c1d6e5f743c1e2c04071e750cf`
- **Hash Determinisme:** `det_csv_fnv1a = 27f0dc7c749d2714`, `run1_hash = 27f0dc7c749d2714`, `run2_hash = 27f0dc7c749d2714`, `small_csv_fnv1a = 47212abcad5cacac`, `worker_parity_fnv1a = 7ab827eef26d8460`

**FAKTA:** Proyek ini membangun simulasi federasi 30 ekosistem makanan sekolah dan bank pangan (`1.020` entitas, `330` peran kanonis, `97.200` skenario faktorial, `1.039.380` pasangan berarah per skenario, `630` tick, `165` tahap, `9.840` SVG valid, `159.935` entri manifest logis, dan `4.172` baris logika Go) tanpa dependensi eksternal.

## 2. Masalah dan Tujuan

**ASUMSI:** Operasi bank pangan dan program makan sekolah menghadapi tiga tekanan simultan: (1) penuaan dan pembusukan stok mudah rusak yang diperparah luapan kapasitas dingin atau kegagalan rantai dingin; (2) penjadwalan pengiriman dengan armada van berpendingin dan kru relawan terbatas menurut kalender distribusi; serta (3) donasi dan surplus pasar yang datang tak teratur dan harus dicocokkan dengan kebutuhan yang bervariasi.

**BATAS MODEL:** Seluruh entitas, parameter, distribusi, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data gizi, penilaian keamanan pangan, atau panduan operasi bank pangan dunia nyata. Pemeriksaan duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan kata *spoilage* pada rantai dingin ikan pesisir (`day010h`), namun nol kecocokan untuk `food bank`, `school meals`, `donation matching`, `SchoolKitchens`, `FoodBanks`, `MarketSurplus`, maupun `Pantries`.

## 3. Apa yang Dikerjakan Proyek

Mesin simulasi menjalankan 630 tick (3 siklus × 210 tick) pada 30 ekosistem untuk tiap skenario di grid 97.200 skenario, mengevaluasi seluruh 1.039.380 pasangan berarah dengan audit bitmap nol alokasi, membandingkan 9 kebijakan melalui *Common Random Numbers* (CRN), dan menghasilkan arsip CSV/SVG terverifikasi bit-per-bit beserta `outputs/day018b/results.json`.

## 4. Uraian Kode

- `internal/rng/rng.go`: `SplitMix64Step`, `SplitMix64Hash`, `NewXoshiro256pp`, `NextPoisson`, `NextZeroInflatedPoisson`, `NextLogNormal`, `NextWeibull`, `NextBeta`, `NextCategorical`, `MulNoFMA` (`//go:noinline`), `PairNoise`, dan `FNV1a`.
- `internal/registry/registry.go`: `Build` membentuk 330 peran (`22×15`), 30 ekosistem (`SchoolKitchens`, `FoodBanks`, `MarketSurplus`, `Pantries` + 26 komponen sintetis), 1.020 entitas (`ENT_0000`–`ENT_1019`), dan graf operasional eksplisit `EcoGraph`.
- `internal/stock/stock.go`: `NewEcoStockState`, `AgeAndSpoilPerishableStock` (4 tingkat kesegaran, `D1`/`D7`/`D9`, `POL_1`/`POL_2`/`POL_7`/`POL_8`), `FoodStockLedgerResidual`.
- `internal/distribution/distribution.go`: `GenerateMealNeed` (`NEED_0`–`NEED_8`), `DispatchPriority` (`RULE_0`–`RULE_5`), `ScheduleFoodDistribution` (`POL_4`/`POL_5`, `D5`/`D6`), `ServeMeals`, `MealDemandLedgerResidual`.
- `internal/donation/donation.go`: `MatchDonationsToNeed` (`DON_0`–`DON_4`, `POL_3`, `D2`/`D4`/`D9`).
- `internal/budget/budget.go`: `NewBudgetState`, `StepProcurementAndBudget` (`POL_2`/`POL_6`/`POL_8`, `D8`), `BudgetLedgerResidual`.
- `internal/ecosystems/ecosystems.go`: `DomainCatalog` (30 ekosistem), `DisruptionCatalog` (10), `PolicyCatalog` (9), `NeedRegimeCatalog` (9), `DonationRegimeCatalog` (5), `RuleCatalog` (6), `EvaluateEcosystemBenchmarks`, `VerifyAllEcosystemFixtures`.
- `internal/pairs/pairs.go`: `NewWorkerScratch` dan `EvaluateAllPairs` (zero-allocation bitmap audit + atribut kedua entitas + derau deterministik).
- `internal/audit/audit.go`: `CheckRegistry`, `VerifyReferenceTrace` (validasi monoton per skenario).
- `internal/scenarios/scenarios.go`: `DecodeScenario` (`97.200` skenario CRN) dan `SmallGrid` (`108` skenario).
- `internal/model/model.go`: `RunScenario` dan `RunParallel` (partisi statis goroutine berurut ID).
- `internal/stats/stats.go`: `ComputePolicyCRN`, `EvaluateHypotheses` (`H1`–`H3` & `POL_1×POL_2`), `CountConstantColumns`.
- `internal/output/output.go`: `FormatFloatFixed`, `FormatScenarioRow`, `WriteScenariosCSV`, `WriteTracesCSV`.
- `internal/svg/svg.go`: `GenerateAll` (9.840 SVG unik dalam 6 tipe grafik).
- `internal/stages/stages.go`: `WriteStages` (`S001`–`S165` + 51.150 sub-entri manifest).
- `cmd/kimjang/main.go`: subperintah `small`, `run`, `workers`, `finalize`.
- `selftest_test.go`: tepat satu fungsi uji `TestKimjangSelftest`.

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  A["Registry 30 Eco / 1020 Ent"] --> B["Scenario Grid 97200 (CRN)"]
  B --> C["630 Tick: MatchDonationsToNeed -> GenerateMealNeed -> ScheduleFoodDistribution -> ServeMeals -> AgeAndSpoilPerishableStock -> StepProcurementAndBudget"]
  C --> D["EvaluateAllPairs (1039380 pairs, bitmap)"]
  D --> E["CSV + 60 Samples + Trace + 9840 SVGs"]
  E --> F["Archive Verify -> results.json"]
```

## 6. Output yang Ditargetkan

Target skala `11e15` (1,5× keluaran/baris/teori): `1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan/skenario (`missing=0, self=0`), residu 3 neraca `= 0`, `>= 9.840` SVG (`>= 6` tipe, `<= 15.360` B), `>= 158.205` entri manifest, `>= 4.170` baris logika Go, `constant_columns == 0`, `loop_allocs == 0`, dan 15 kriteria.

## 7. Status Pencapaian

**HASIL:** Seluruh **15/15 kriteria** pada `outputs/day018b/results.json` berstatus **`tercapai`**:

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true` |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=true` di `TestKimjangSelftest` |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=30/30` |
| `C09_DeterminismParity` | `tercapai` | `run1==run2:true` (`27f0dc7c749d2714`), `parity=true` (`7ab827eef26d8460`) |
| `C10_OutputVolumes` | `tercapai` | `svg=9840 types=6 manifest=159935` |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` |
| `C12_AntiVacuous` | `tercapai` | `loop_allocs=0 vacuous_flags=0` |
| `C13_CRNAndHypotheses` | `tercapai` | `H1` (`-99.98%/+100%`), `H2` (`+6.53%/+80.53%`), `H3` (`-60.00%/+61.25%`), plasebo `t=0` |
| `C14_ArchiveAndSchema` | `tercapai` | `archive_verified=true`, `sample_mismatch=0` |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical_lines=4172`, `vet`/`race`/`/tmp`/portabilitas bersih |

Contoh keluaran SVG terlacak: [fig_00000.svg](../../outputs/day018b/svgs/fig_00000.svg), [fig_00001.svg](../../outputs/day018b/svgs/fig_00001.svg), [fig_00002.svg](../../outputs/day018b/svgs/fig_00002.svg), [fig_00003.svg](../../outputs/day018b/svgs/fig_00003.svg), [fig_00004.svg](../../outputs/day018b/svgs/fig_00004.svg), [fig_00005.svg](../../outputs/day018b/svgs/fig_00005.svg).

## 8. Deviasi dan Catatan Perbandingan Kode

- **Deviasi yang diizinkan pengguna (batas commit):** Batas commit dinaikkan dari standar `SIM-10` (`<= 15`) menjadi `20–22` commit lokal sesuai izin eksplisit pada prompt `day018b`.
- **Perbandingan `scripts/compare_sim_code.py`:** Skrip bawaan hanya memindai `src/*.c`/`*.cpp` (`baris=0` untuk Go/C++ di luar `src/`). Perbandingan baris logika terpisah menunjukkan kode domain-spesifik `84,7%` vs `day017d_antikythera_go`, `99,3%` vs `day017e_taxis_cpp`, dan `59,1%` vs `day018a_meguri_go` (keduanya berbagi kerangka Go `rng`, `pairs`, `output`, dan `cmd` yang seragam).

## 9. Landasan Teori (53 Butir Terhubung ke Kode)

1. **PRNG SplitMix64** — Inisialisasi state 64-bit bebas korelasi (`rng.SplitMix64Step`, `rng.SplitMix64Hash`).
2. **PRNG xoshiro256++** — Generator periode $2^{256}-1$ per skenario (`rng.NewXoshiro256pp`, `NextU64`).
3. **Anti-FMA `arm64`** — Pemisahan `a*b + c` dengan `//go:noinline` mencegah kontraksi `FMADDD` (`rng.MulNoFMA`).
4. **Hash FNV-1a 64-bit** — Basis offset `14695981039346656037` dan prima `1099511628211` atas byte CSV (`rng.FNV1a`).
5. **Proses Kedatangan Poisson** — Pemodelan kedatangan kebutuhan makan $\text{Poisson}(\lambda)$ (`rng.NextPoisson`, `distribution.GenerateMealNeed`).
6. **Poisson Nol-Menggembung (ZIP)** — Campuran nol dan lonjakan surplus pasar pada `DON_2` (`rng.NextZeroInflatedPoisson`).
7. **Massa Donasi Log-Normal** — Distribusi miring kanan $\exp(\mu + \sigma Z)$ untuk ukuran lot (`rng.NextLogNormal`).
8. **Umur Simpan Weibull** — Distribusi ketahanan pangan mudah rusak (`rng.NextWeibull`, `stock.NewEcoStockState`).
9. **Fraksi Pemanfaatan Beta** — Distribusi $\text{Beta}(\alpha, \beta) \in [0,1]$ untuk stok awal (`rng.NextBeta`).
10. **Kategori Jenis Pangan** — Pemilihan `produce`, `dairy`, `protein`, `dry` (`rng.NextCategorical`, `donation.MatchDonationsToNeed`).
11. **Inventaris Berlapis Kesegaran (4-Tier)** — Pelacakan `Fresh`, `Good`, `NearExpiry`, `Critical` (`stock.FreshnessBuckets`).
12. **Kebijakan Rotasi FEFO** — Konsumsi *First-Expired-First-Out* menekan pembusukan (`stock.Consume`, `POL_1`).
13. **Biaya Penanganan Rotasi** — Trade-off non-monoton FEFO menaikkan `handling_cost_credit_unit` (`stock.AgeAndSpoilPerishableStock`).
14. **Degradasi Rantai Dingin Non-Linear** — Penalti pembusukan akibat luapan kapasitas dingin (`ecosystems.ComputeColdPenalty`).
15. **Kegagalan Rantai Dingin Terklaster** — Percepatan penuaan dan pembusukan pada `D1` dan `D9` (`stock.AgeAndSpoilPerishableStock`).
16. **Konservasi Neraca Stok Pangan** — Identitas `init + donated + purchased = distributed + spoiled + final` (`stock.FoodStockLedgerResidual`).
17. **Transfer Internal Netral** — Pemindahan hub→penerima tidak dihitung ganda sebagai donasi/distribusi (`distribution.ScheduleFoodDistribution`).
18. **Konservasi Neraca Kebutuhan Makan** — Identitas `init_wait + arrived = served + unmet + final_wait` (`distribution.MealDemandLedgerResidual`).
19. **Konservasi Neraca Anggaran** — Identitas `init + cash = procurement + logistics + final` (`budget.BudgetLedgerResidual`).
20. **Penjadwalan Kalender Distribusi** — Jendela pengambilan periodik (`DistributionCalendars`, `distribution.ScheduleFoodDistribution`).
21. **Konsolidasi Rute (`POL_5`)** — Penurunan biaya logistik dengan kenaikan `delivery_wait_tick` (`distribution.ScheduleFoodDistribution`).
22. **Kendala Armada & Relawan** — Pembatasan `maxDeliveries` pada `D5_TransportDisruption` dan `D6_VolunteerShortage` (`distribution.go`).
23. **Enam Fungsi Prioritas Operasi** — Perbedaan bentuk `DispatchPriority` untuk `RULE_0`–`RULE_5` (`distribution.DispatchPriority`).
24. **Kesenjangan Ekuitas Antar-Penerima** — Selisih `maxFulfill - minFulfill` lintas ekosistem (`model.RunScenario`, `EquityGapRatio`).
25. **Pencocokan Donasi Ketat (`POL_3`)** — Peningkatan `need_match_ratio` namun penolakan penawaran lambat (`donation.MatchDonationsToNeed`).
26. **Paket Akhir Pekan & Liburan (`POL_4`)** — Perlindungan celah libur yang menguras stok hari sekolah (`distribution.GenerateMealNeed`).
27. **Pengadaan Berbasis Prakiraan (`POL_6`)** — Pembelian proaktif dan risiko *overbuy* saat `D8_ForecastMiss` (`budget.StepProcurementAndBudget`).
28. **Kulkas Komunitas Lokal (`POL_7`)** — Perluasan akses dengan laju pembusukan lokal lebih tinggi (`stock.AgeAndSpoilPerishableStock`).
29. **Substitusi Kebijakan (`POL_1 × POL_2`)** — Redundansi antara rotasi FEFO dan ekspansi gudang dingin (`stats.EvaluateHypotheses`).
30. **Common Random Numbers (CRN)** — Seed sel dasar sama untuk membandingkan 9 kebijakan (`scenarios.DecodeScenario`).
31. **Uji t Berpasangan** — Evaluasi selisih pembusukan dengan lantai `SE >= 1e-6` (`stats.ComputePolicyCRN`).
32. **Ukuran Efek Cohen's d** — Normalisasi efek kebijakan terhadap simpangan baku berpasangan (`stats.ComputePolicyCRN`).
33. **Deteksi Klaim Hampa** — Penandaan `|t| > 1e3` atau `|d| > 50` (`stats.ComputePolicyCRN`).
34. **Kontrol Negatif Plasebo** — Konsumsi PRNG identik kontrol pada jalur label-nol (`model.RunScenario`).
35. **Audit Pasangan Berarah Lengkap** — Evaluasi $N(N-1) = 1.039.380$ pasangan per skenario (`pairs.EvaluateAllPairs`).
36. **Verifikasi Bitmap Pasangan** — Pelacakan bit `observed`, `missing`, dan `self_pairs` (`pairs.WorkerScratch`).
37. **Kontrol Negatif Lubang** — Pengujian sensitivitas `missing_pairs == 1` (`selftest_test.go`).
38. **Derau Pasangan Deterministik** — Fungsi hash `(i, j, scenario)` simetris-terarah (`pairs.EvaluateAllPairs`).
39. **Graf Operasional Eksplisit** — Relasi `donation_match`, `cold_chain_dependency`, `calendar_window`, `spoilage_risk`, `shared_route`, `no_process_route` (`registry.EcoGraph`).
40. **Nol Alokasi Hot-Loop** — Buffer pra-alokasi diverifikasi `testing.AllocsPerRun == 0` (`selftest_test.go`).
41. **Paralelisme Partisi Statis** — Goroutine independen dengan penggabungan terurut ID (`model.RunParallel`).
42. **Paritas Worker 1/2/4/8** — Invariansi hash CSV terhadap jumlah goroutine (`cmd/kimjang/main.go`).
43. **Portabilitas Compiler Go** — Kesamaan hash antara build default dan `-gcflags="all=-N -l"` (`small_csv_fnv1a`).
44. **Pemformatan CSV Deterministik** — Format desimal tetap independen lokal (`output.FormatFloatFixed`).
45. **Validasi Trace Per Skenario** — Urutan tick monoton per `ScenarioCode` (`audit.VerifyReferenceTrace`).
46. **Bundling Deterministik Tar/Gzip** — Arsip `mtime=0`, `uid=0`, urutan leksikografis (`scripts/bundle_svgs.py`).
47. **Verifikasi Arsip CSV Bit-per-Bit** — Rekonstruksi 60 sampel dan verifikasi baris (`scripts/merge_scenarios.py`).
48. **Penyaringan Alergen** — Parameter `AllergenFilterRate` per ekosistem (`ecosystems.DomainCatalog`).
49. **Pengalihan Limbah Pangan** — Parameter `WasteDiversionRate` menekan indeks pembusukan (`ecosystems.EvaluateEcosystemBenchmarks`).
50. **Elastisitas Donor** — Bobot interaksi `RelDonationMatch` pada matriks ekosistem (`ecosystems.BuildEcoInteractionSummary`).
51. **Kesiapan Ekosistem Terdisrupsi** — Skor gabungan efisiensi relawan, kalender, dan penalti dingin (`ecosystems.ComputeEcosystemReadiness`).
52. **Pelacakan Waktu Pemulihan** — Median tick pemulihan pasca-defisit stok (`model.RunScenario`, `MedianRecoveryTick`).
53. **Katalog Spesifikasi Terkunci** — Penguncian SHA-256 `SPEC.md` sebelum eksekusi penuh (`cmd/kimjang/main.go`).

## 10. Kesimpulan dan Batasan

Simulasi `day018b` (`Kimjang`, S20) berhasil dijalankan penuh pada skala `11e15` (`97.200` skenario, `105,70 s` pada 8 worker, `72,14 MiB` RSS) dengan determinisme penuh (`run1 == run2 == 27f0dc7c749d2714`), `15/15` kriteria `tercapai`, `9.840` SVG unik, `159.935` entri manifest logis, dan `4.172` baris logika Go. Seluruh hasil tetap terbatas pada model sintetis dan bukan data empiris bank pangan nyata.

## 11. Referensi dan Jejak Bukti

- Kode sumber: [projects/go/day018b_kimjang_go/](../../projects/go/day018b_kimjang_go/README.md) dan [SPEC.md](../../projects/go/day018b_kimjang_go/SPEC.md)
- Hasil JSON: [results.json](../../outputs/day018b/results.json)
- Ringkasan tahap: [stages_summary.json](../../outputs/day018b/stages/stages_summary.json)
- Arsip skenario & SVG: `outputs/day018b/scenarios_all.csv.gz`, `outputs/day018b/svgs_all.tar.gz`, `outputs/day018b/traces/trace_all_018b.csv.gz`
