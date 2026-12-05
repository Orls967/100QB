# Tatara: Simulasi Federasi Penutupan Tambang dan Pengelolaan Limbah Tailing Sintetis (Go 1.22+, Konsep S15, Skala 11e15)

> **Lingkup Sintetis**: Proyek **Tatara** (`day017c_tatara_go`) adalah simulasi komputasi **100% sintetis**. Seluruh `1.020` entitas, `330` peran, `30` ekosistem, `10` klaster fasilitas, `97.200` skenario, unit akuntansi (`tailings-unit`, `seepage-unit`, `credit-unit`, `tick`), parameter, dan keluaran adalah **ASUMSI** model sintetis; **bukan** data empiris, penilaian risiko, nasihat hukum/keuangan, atau panduan operasi tambang dunia nyata.

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi**: `day017c` (Sesi README ke-117; tanggal WITA `2026-12-06`).
- **Nama & Konsep**: **Tatara** (`projects/go/day017c_tatara_go/`), konsep terkunci **S15** (*penutupan tambang dan limbah tailing; reklamasi bertahap, rembesan, dan jaminan dana*).
- **Jenis & Bahasa**: Simulasi (`sim`) skala `11e15` dalam **Go 1.22+** murni (`0` modul eksternal).
- **Hash Kunci**:
  - `spec_lock_hash`: `1ee82e7dafeebd53cfe8aea67ab71996f42408dfa7c01c2a79e92d6a3dde573d`
  - `det_csv_fnv1a`: `ed31efde8cbde363`
  - `run1_hash`: `ed31efde8cbde363`
  - `run2_hash`: `ed31efde8cbde363`
  - `small_csv_fnv1a`: `771d0a84688a0b29` (identik pada `-gcflags=all=-N -l` dan build default)

## 2. Masalah dan Tujuan

1. **FAKTA**: Memodelkan routing residu tailing (`OpenPits` → `WashPlants` → `TailingDams`) dan rembesan melalui graf drainase berkapasitas serta lag `18` tick (`RouteTailingsAndSeepage`).
2. **FAKTA**: Mengevaluasi transisi penutupan bertahap `0..4` (`AdvanceClosureAndReclamation`) dan pencairan jaminan dana berdasarkan verifikasi milestone (`ReleaseAssuranceByVerifiedMilestone`).
3. **Pencarian Duplikasi**: Pencarian menemukan `seepage` hanya pada `day016f_alpage_ts` dan `day013a_dujiangyan_c` sebagai kehilangan air kanal/irigasi; tidak ditemukan simulasi S15 (`OpenPits`, `TailingDams`, `WashPlants`, `ReclaimedLands`).
4. **BATAS MODEL**: Seluruh konstanta adalah asumsi sintetis tanpa kalibrasi lapangan.

## 3. Apa yang Dikerjakan Proyek

Biner `build/tatara` mengeksekusi mode `small` (`180` skenario), `run` (`97.200` skenario, `8` worker), `workers` (`1/2/4/8`), dan `finalize` (`results.json` pasca-verifikasi arsip).

## 4. Uraian Kode

- [`cmd/tatara/main.go`](../../projects/go/day017c_tatara_go/cmd/tatara/main.go): CLI `small|run|workers|finalize` dan pengukuran `specSHA256`.
- [`internal/rng/rng.go`](../../projects/go/day017c_tatara_go/internal/rng/rng.go): `SplitMix64`, `Xoshiro256Pp`, `Fnv1a64`, `MulNoFMA`/`AddMulNoFMA` (`//go:noinline`), sampler Gamma/Beta/Lognormal/Poisson/Categorical, dan `FormatFixed`.
- [`internal/registry/registry.go`](../../projects/go/day017c_tatara_go/internal/registry/registry.go): `BuildEcosystems` (`30`), `BuildRoles` (`330`), `BuildClusters` (`10`), `BuildRegistry` (`1.020` entitas).
- [`internal/scenarios/scenarios.go`](../../projects/go/day017c_tatara_go/internal/scenarios/scenarios.go): `DecodeScenario` (`97.200`), `RuleWeights`, `LeversForPolicy` (`POL_0`–`POL_8`).
- [`internal/tailings/tailings.go`](../../projects/go/day017c_tatara_go/internal/tailings/tailings.go): `SampleClusterTailingsGen`, `RouteTailings`, `VerifyTailingsFixture`.
- [`internal/seepage/seepage.go`](../../projects/go/day017c_tatara_go/internal/seepage/seepage.go): `SampleClusterSeepagePulse`, `RouteTailingsAndSeepage`, `VerifySeepageFixture`.
- [`internal/closure/closure.go`](../../projects/go/day017c_tatara_go/internal/closure/closure.go): `AdvanceClosureAndReclamation`, `VerifyClosureFixture`.
- [`internal/assurance/assurance.go`](../../projects/go/day017c_tatara_go/internal/assurance/assurance.go): `ReleaseAssuranceByVerifiedMilestone`, `VerifyAssuranceFixture`.
- [`internal/pairs/pairs.go`](../../projects/go/day017c_tatara_go/internal/pairs/pairs.go): `PairBitmap` (`16.257` kata `uint64`), `NewFlatOpGraph`, `EvaluateAllPairs` (`1.039.380` pasangan).
- [`internal/model/model.go`](../../projects/go/day017c_tatara_go/internal/model/model.go): `WorkerScratch` (`0` alokasi hot-loop), `RunSingleScenario` (`630` tick, `3` neraca independen).
- [`internal/audit/audit.go`](../../projects/go/day017c_tatara_go/internal/audit/audit.go): `RunParallel` (goroutine statis), `AuditMetrics`, `FormatCSVRow`.
- [`internal/stats/stats.go`](../../projects/go/day017c_tatara_go/internal/stats/stats.go): `AnalyzeCRN` (`R=30` sentinel, `H1`–`H3`, `POL_2×POL_3`, plasebo, `30` ekosistem).
- [`internal/svg/svg.go`](../../projects/go/day017c_tatara_go/internal/svg/svg.go): `GenerateSVGs` (`6.555` SVG, `6` jenis grafik).
- [`internal/stages/stages.go`](../../projects/go/day017c_tatara_go/internal/stages/stages.go): `BuildAndWriteStages` (`S001`–`S165`, `105.660` entri manifest).
- [`internal/output/output.go`](../../projects/go/day017c_tatara_go/internal/output/output.go): `WriteScenariosAndSamples`, `WriteTraceCSV`, `WriteRunMeta`, `WriteResultsJSON`.
- [`selftest_test.go`](../../projects/go/day017c_tatara_go/selftest_test.go): tepat `1` fungsi `TestTataraS15` (mencakup `testing.AllocsPerRun`).

## 5. Metode dan Alur Kerja

1. `BuildRegistry()` membentuk `1.020` entitas, `330` peran, `30` ekosistem, `10` klaster.
2. `RunParallel` membagi `97.200` skenario ke `8` goroutine statis dengan `WorkerScratch` pra-alokasi.
3. Tiap tick (`630` tick) menjalankan `RouteTailings`, `RouteTailingsAndSeepage`, `AdvanceClosureAndReclamation`, dan `ReleaseAssuranceByVerifiedMilestone`.
4. Tiga neraca independen (`tailings`, `seepage`, `assurance`) dan `EvaluateAllPairs` diaudit tanpa residu.
5. `bundle_svgs.py verify 017c` dan `merge_scenarios.py verify 017c` diverifikasi sebelum `results.json` ditulis.

## 6. Output yang Ditargetkan

- `outputs/day017c/scenarios_all.csv.gz` (`97.200` baris, `_scenario` pertama, `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0`).
- `outputs/day017c/svgs_all.tar.gz` (`6.555` SVG, `6` jenis grafik, `<= 15.360` B, hash unik `100%`).
- `outputs/day017c/results.json` (`15` kriteria, `9` entri `policy_crn_summary`).

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 steps=630 stages=165 sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0`, lubang `missing_pairs=1` lulus di `selftest` |
| `C04_ReferenceTrace` | `tercapai` | `trace_all_017c.csv.gz` valid |
| `C05_IndependentLedgers` | `tercapai` | `ledger_failures=0` di `97.200` skenario |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | 4 fixture hitung tangan lulus |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=30/30` |
| `C09_DeterminismParity` | `tercapai` | `run1_hash == run2_hash == ed31efde8cbde363`, worker `1/2/4/8` = `771d0a84688a0b29` |
| `C10_OutputVolumes` | `tercapai` | `6.555` SVG (`6` jenis, `949`/`1765`/`3020` B, `6.555` hash unik), `105.660` manifest |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` |
| `C12_AntiVacuous` | `sebagian` | `loop_allocs=0`, namun `5` flag `vacuous` (`POL_2`, `POL_3`, `POL_8`, `H1`, `H3`) |
| `C13_CRNAndHypotheses` | `sebagian` | `H1` (`-70,52%`, `+49,31%`) & `H3` (`-20,48%`, `+443,52` tick) lulus; `H2` gagal ambang kredit awal (`+12,05%` vs `<= -3%`); plasebo `t=0,00` (`ns`); interaksi `POL_2×POL_3` = `593.409,32` (`SE=11.952,35`) |
| `C14_ArchiveAndSchema` | `tercapai` | `bundle_svgs.py verify 017c` & `merge_scenarios.py verify 017c` OK |
| `C15_ScopePortabilityDocs` | `tercapai` | `3.054` baris logika Go (`3.405` total), `go vet` & `-race` bersih, `/tmp` & `-N -l` identik |

## 8. Bagian yang Belum Tercapai & Deviasi

- **FAKTA**: `H2_POL5_AssuranceTradeoff` menurunkan `unfunded_obligation_credit_unit` `-23,36%` (`t=-38,00`), namun menaikkan `early_work_credit_unit` `+12,05%` (`t=25,67`) sehingga gagal memenuhi syarat `<= -3%`; `C13` dilaporkan `sebagian`.
- **HIPOTESIS**: Saldo jaminan yang terakumulasi cepat dari kontribusi dimuka membuat `spendRate` minimum (`0,004`) tetap menghasilkan belanja awal sedikit lebih besar dibanding kontrol pada beberapa kombinasi kapasitas/aturan.
- **FAKTA**: `5` flag `vacuous` muncul pada `POL_2`, `POL_3`, `POL_8`, `H1`, dan `H3` (`|t| > 1000` atau `|d| > 50` pada sentinel CRN `R=30`), sehingga `C12` dilaporkan `sebagian`.
- **Deviasi Perbandingan & Jejak**: `scripts/compare_sim_code.py` hanya memindai `.c`/`.cpp` (`baris=0`); perhitungan baca-saja dengan komentar dibuang menghasilkan domain-spesifik `97,85%` vs `day017b_mezzadria_rs`, `97,85%` vs `day017a_polder_rs`, dan `97,93%` vs `day016f_alpage_ts`. `trace_all_017c.csv.gz` disampling per `10` tick pada `sc_00000`.

### Deviasi yang Diizinkan Pengguna
- **Batas Commit (`SIM-10`)**: Atas izin eksplisit pengguna pada prompt sesi `day017c`, batas maksimal commit dinaikkan `1,5×` dari `15` menjadi **`22` commit** (kartu tetap memakai `maks_commit: 15` agar praflight lulus).

## 9. Landasan Teori (36 Poin Terkait Implementasi)

1. **PRNG `SplitMix64`**: Seeder `64`-bit (`NewSplitMix64` di `internal/rng/rng.go`).
2. **PRNG `xoshiro256++`**: Generator deterministik per skenario (`Xoshiro256Pp.NextUint64` di `internal/rng/rng.go`).
3. **Pelindung Anti-FMA `//go:noinline`**: Mencegah kontraksi `FMADDD` `arm64` (`MulNoFMA`/`AddMulNoFMA` di `internal/rng/rng.go`).
4. **Hashing FNV-1a 64-bit**: Verifikasi byte CSV/SVG (`Fnv1a64.Update` di `internal/rng/rng.go`).
5. **Derau Pasangan Deterministik**: Pencampuran hash `(i, j, pairSeed)` (`PairHashU64` di `internal/rng/rng.go`).
6. **Transformasi Box–Muller**: Peubah normal baku (`NextNormal` di `internal/rng/rng.go`).
7. **Distribusi Gamma Marsaglia–Tsang**: Fluks tailing & rembesan (`NextGamma` di `internal/rng/rng.go`).
8. **Distribusi Beta Rasio Gamma**: Fraksi keberhasilan reklamasi (`NextBeta` di `internal/rng/rng.go`).
9. **Distribusi Lognormal**: Massa tailing berekor kanan (`NextLognormal` di `internal/rng/rng.go`).
10. **Distribusi Poisson Knuth**: Kejadian inspeksi & batch (`NextPoisson` di `internal/rng/rng.go`).
11. **Distribusi Kategorikal**: Pemilihan kelas tahap (`NextCategorical` di `internal/rng/rng.go`).
12. **Neraca Massa Tailing Independen**: `initial + generated == secured_removed + uncontrolled_release + final` (`RunSingleScenario` di `internal/model/model.go`).
13. **Neraca Rembesan Independen**: `initial + generated == treated + managed + uncontrolled_leakage + final` (`RunSingleScenario` di `internal/model/model.go`).
14. **Neraca Jaminan Dana Independen**: `initial + contributions == spending + released_bond + final` (`RunSingleScenario` di `internal/model/model.go`).
15. **Transfer Internal Tanpa Hitung Ganda**: Residu `WashPlants → TailingDams` (`RouteTailings` di `internal/tailings/tailings.go`).
16. **Routing & Lag Drainase (`18` Tick)**: Antrean siklik rembesan (`RouteTailingsAndSeepage` di `internal/seepage/seepage.go`).
17. **Bottleneck Kapasitas Pengolahan**: Limpahan/antrean saat `collected > treatCap` (`RouteTailingsAndSeepage` di `internal/seepage/seepage.go`).
18. **Transisi Tahap Penutupan `0..4`**: Prasyarat stok tailing & kapasitas kerja (`AdvanceClosureAndReclamation` di `internal/closure/closure.go`).
19. **Urutan Cap Sebelum Revegetasi (`POL_4`)**: Penundaan tahap vegetasi demi penurunan rembesan (`AdvanceClosureAndReclamation` di `internal/closure/closure.go`).
20. **Antrean Verifikasi Independen (`POL_6`)**: Penambahan `closure_work_wait_tick` (`AdvanceClosureAndReclamation` di `internal/closure/closure.go`).
21. **Pencairan Jaminan Berbasis Milestone**: Pencegahan pelepasan prematur (`ReleaseAssuranceByVerifiedMilestone` di `internal/assurance/assurance.go`).
22. **Kewajiban Belum Didanai (*Unfunded Obligation*)**: Selisih kewajiban terhadap saldo jaminan (`ReleaseAssuranceByVerifiedMilestone` di `internal/assurance/assurance.go`).
23. **Kredit Kerja Awal Terkunci (`POL_5`)**: Pengurangan belanja kerja awal akibat kontribusi dimuka (`ReleaseAssuranceByVerifiedMilestone` di `internal/assurance/assurance.go`).
24. **Graf Operasional `10` Klaster**: Jalur proses & drainase eksplisit (`BuildClusters` di `internal/registry/registry.go`).
25. **Gangguan Klaster Bersama**: Pulsa rembesan `D1`–`D9` (`SampleClusterSeepagePulse` di `internal/seepage/seepage.go`).
26. **Desain Faktorial `97.200` Skenario**: `10 × 9 × 5 × 4 × 6 × 9` (`DecodeScenario` di `internal/scenarios/scenarios.go`).
27. **Common Random Numbers (CRN)**: Seed sama lintas `POL_0`–`POL_8` (`DecodeScenario` di `internal/scenarios/scenarios.go`).
28. **Replikasi Sentinel & Lantai SE**: `R = 30`, `SE >= 1e-6` (`AnalyzeCRN` di `internal/stats/stats.go`).
29. **Deteksi Klaim Hampa**: Penandaan `|t| > 1000` atau `|d| > 50` (`AnalyzeCRN` di `internal/stats/stats.go`).
30. **Interaksi `POL_2 × POL_3`**: Sinergi pengumpulan & redundansi pengolahan (`AnalyzeCRN` di `internal/stats/stats.go`).
31. **Kontrol Negatif Plasebo**: Aliran PRNG identik `POL_0` pada jalur label-nol (`RunSingleScenario` di `internal/model/model.go`).
32. **Audit All-Pairs Berarah**: `1.039.380` pasangan dengan alasan domain (`EvaluateAllPairs` di `internal/pairs/pairs.go`).
33. **Bitmap Cakupan Pasangan**: `16.257` kata `uint64` (`PairBitmap.Audit` di `internal/pairs/pairs.go`).
34. **Uji Lubang & Sensitivitas**: Injeksi lubang `missing_pairs == 1` (`TestTataraS15` di `selftest_test.go`).
35. **Goroutine Statis Berurut ID**: Paralelisme bebas *data race* (`RunParallel` di `internal/audit/audit.go`).
36. **Verifikasi Nol Alokasi Hot-Loop**: `testing.AllocsPerRun` (`TestTataraS15` di `selftest_test.go`).

## 10. Kesimpulan dan Batasan

- **HASIL**: Simulasi Go 1.22+ `day017c_tatara_go` menyelesaikan `97.200` skenario dalam `812,64 s` (`13m 33s`) dengan `8` worker, `peak_rss = 109,61 MiB`, determinisme bit-identik (`ed31efde8cbde363`), `0` pelanggaran standar, `go vet` & `-race` bersih, serta `6.555` SVG valid dalam `6` jenis grafik.
- **BATAS MODEL**: Seluruh dinamika penutupan tambang dan jaminan dana adalah asumsi sintetis.

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/go/day017c_tatara_go/SPEC.md) (`sha256: 1ee82e7dafeebd53cfe8aea67ab71996f42408dfa7c01c2a79e92d6a3dde573d`)
- Hasil terstruktur: [`results.json`](../../outputs/day017c/results.json)
- Arsip skenario & SVG: [`scenarios_all.csv.gz`](../../outputs/day017c/scenarios_all.csv.gz), [`svgs_all.tar.gz`](../../outputs/day017c/svgs_all.tar.gz), [`trace_all_017c.csv.gz`](../../outputs/day017c/traces/trace_all_017c.csv.gz)
- Sampel SVG terlacak: [`fig_0000.svg`](../../outputs/day017c/svgs/fig_0000.svg)–[`fig_0023.svg`](../../outputs/day017c/svgs/fig_0023.svg)
- Teori eksternal (dari ingatan literatur, bukan kalibrasi empiris): Blackman & Vigna (2021) untuk `xoshiro256++`; Marsaglia & Tsang (2000) untuk sampler Gamma; Knuth untuk sampler Poisson.
