# Penjelasan Proyek `day021a_sim_ondol-go`: Ondol — Simulasi Federasi Pemanas Distrik dan Retrofit Gedung Sintetis (Go 1.22+, Skala `11e15`, 165 Tahap)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **Nomor Hari/Sesi**: `day021a` (sesi 139, tanggal WITA `2026-12-10`)
- **Konsep & Nama**: `S37` — **Ondol** (`projects/go/day021a_ondol_go`)
- **Bahasa & Standar**: Go 1.22+ (`go1.27.4 darwin/arm64`), *standard library* murni (`0` baris `require` eksternal), skala `11e15`, `15/15` kriteria `tercapai`, `0` pelanggaran `check_project_standard.py`.
- **Hash Determinisme & Kunci SPEC**:
  - `spec_lock_hash`: `ffb9b5f04d4ab5b1ada6ef299b9f89a676e4e0565d44897cfc73ba681c771307`
  - `det_csv_fnv1a`: `4c40606d90fb344b`
  - `run1_hash`: `4c40606d90fb344b` (`run2_hash = 4c40606d90fb344b`, identik)
  - `worker_parity_fnv1a` (`1/2/4/8` worker) & `small_csv_fnv1a`: `0b956f7339a4267d`
- **Lingkup Sintetis (BATAS MODEL)**: Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran adalah asumsi model sintetis untuk mengevaluasi tiga kendala termal yang saling bergantung, bukan data energi distrik, kinerja bangunan, atau panduan retrofit dunia nyata.

## 2. Pembeda Domain S37 & Pemeriksaan Duplikasi

- **FAKTA (Duplikasi)**: Pencarian pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `day010d_school_heat_atlas_rust` (pendinginan kampus sekolah saat gelombang panas), `day010g_lifeline_resilience_atlas_rust` (retrofit seismik pascagempa), dan `day013d_pingheng_c` (keseimbangan umum multi-sektor energi). Tidak ada sesi sebelumnya yang memodelkan federasi S37 (`DistrictLoops`, `OldBlocks`, `NewBlocks`, `HeatPumps`) dengan tiga kendala saling bergantung: lonjakan beban panas musim dingin pada blok tua berisolasi buruk, rugi pipa/penyangga termal terbatas, dan slot regu retrofit yang menganggur di musim panas tetapi kewalahan saat musim dingin.
- **Pembeda vs Pembanding Go**: Berbeda tegas dari `day020a_bottega_go` (magang & pasar kerja: `72,4%` baris logika domain-spesifik), `day017d_antikythera_go` (pendinginan pusat data: `83,8%` domain-spesifik), dan `day016e_hydria_go` (energi pasang surut: `85,5%` domain-spesifik).

## 3. Arsitektur Paket & Graf Federasi Eksplisit

Proyek dibagi ke dalam `cmd/ondol/main.go` dan 13 paket `internal/`:
- `rng` ([rng.go](../../projects/go/day021a_ondol_go/internal/rng/rng.go)): `SplitMix64Step`, `Xoshiro256pp`, `MulNoFMA` (`//go:noinline`), `PairNoise`, `FNV1a`, `AppendInt64`, `AppendFloatFixed`.
- `registry` ([registry.go](../../projects/go/day021a_ondol_go/internal/registry/registry.go)): `Build()` membangkitkan `330` peran (`22 × 15`), `30` ekosistem (`DistrictLoops`, `OldBlocks`, `NewBlocks`, `HeatPumps`, dan 26 komponen tambahan), `1.020` entitas (`ENT_0000`–`ENT_1019`) dalam `10` klaster deterministik (`CLU_0`–`CLU_9`), serta `RouteMatrix` eksplisit (`RouteThermalLoop`, `RouteRetrofitQueue`, `RouteGridCoupling`, `RouteSubsidyLink`, `RouteCapacityConflict`, `RouteNone`).
- `heating` ([heating.go](../../projects/go/day021a_ondol_go/internal/heating/heating.go)): `DispatchDistrictHeat`, `ComputeOutdoorTemp`, `CapacityParams`, `EffectiveBufferCap`.
- `retrofit` ([retrofit.go](../../projects/go/day021a_ondol_go/internal/retrofit/retrofit.go)): `ScheduleBuildingRetrofit`.
- `peaks` ([peaks.go](../../projects/go/day021a_ondol_go/internal/peaks/peaks.go)): `BalanceThermalPeaks`, `ComputeRulePriority`.
- `pairs` ([pairs.go](../../projects/go/day021a_ondol_go/internal/pairs/pairs.go)): `EvaluateAllPairs` dengan bitmap `1020^2` bit pra-alokasi (`loop_allocs = 0`).
- `model`, `scenarios`, `audit`, `stats`, `output`, `reportsvg`, `stages`: orkestrasi `630` tick, grid `97.200` skenario, audit neraca & anti-hampa, CRN & 15 kriteria, keluaran CSV/trace/manifest, 6 jenis SVG, dan 165 tahap `S001`–`S165`.

## 4. Mekanisme Inti, Neraca Independen & Grid Skenario

- **ASUMSI**: Setiap skenario mensimulasikan `630` tick (`3` siklus `210` tick: `120` tick musim dingin + `90` tick musim panas) atas grid faktorial `10` gangguan (`D0`–`D9`) × `9` beban panas (`HEAT_0`–`HEAT_8`) × `5` cuaca dingin (`CLIM_0`–`CLIM_4`) × `4` kapasitas (`CAP_0`–`CAP_3`) × `6` aturan alokasi (`RULE_0`–`RULE_5`) × `9` kebijakan (`POL_0`–`POL_8`) = `97.200` skenario.
- **FAKTA (Neraca Nol Residu)**: Ketiga neraca independen lulus dengan `ledger_failures = 0` di seluruh `97.200` skenario:
  1. `init_buf_heat_unit + gen_heat_unit = delivered_heat_unit + pipe_loss_heat_unit + final_buf_heat_unit`
  2. `init_backlog_retrofit_unit + req_retrofit_unit = completed_retrofit_unit + deferred_retrofit_unit + final_backlog_retrofit_unit`
  3. `init_free_slot_unit + opened_slot_unit = used_slot_unit + idle_lost_slot_unit + final_free_slot_unit`

## 5. Audit All-Pairs, Determinisme & Portabilitas Go

- **FAKTA**: `EvaluateAllPairs` mengevaluasi `1.039.380` pasangan berarah per skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`). Kontrol lubang (`hole_neg_ctrl_ok = true`) dan sensitivitas atribut (`sensitivity_pair_ok = true`) lulus di `selftest_test.go` (tepat `1` `func TestSelftest`).
- **FAKTA**: `go vet ./...` dan `go test -race ./...` bersih (`0` temuan); `grep -rnE "math/rand" cmd internal` kosong; `grep -rn "go:noinline" internal/` menemukan `MulNoFMA`; hash mode `small` identik (`0b956f7339a4267d`) antara `-gcflags="all=-N -l"` dan build default, serta pada salinan di `/tmp`.

## 6. Hasil CRN 9 Kebijakan, Hipotesis, Interaksi & Plasebo

- **HASIL (`outputs/day021a/results.json`)**:
  - `H1_POL2_PeakNewblockWait`: `passed = true`, pada `D2_BoilerOutage` `POL_2` menurunkan `peak_heat_load_unit` sebesar `8,16%` dan menaikkan `newblock_wait_tick` sebesar `4.855,59%` (`SE = 0,7530`, `t = -74,33`, `vacuous = false`).
  - `H2_POL5_PrebookNoShow`: `passed = true`, `POL_5` menurunkan `retrofit_wait_tick` sebesar `49,21%` dan menaikkan `no_show_idle_slot_unit` sebesar `856,52%` (`SE = 0,0378`, `t = -121,76`, `vacuous = false`).
  - `H3_POL4_ColdSummerIdle`: `passed = true`, `POL_4` menurunkan `cold_wait_tick` sebesar `79,64%` dan menaikkan `summer_idle_slot_unit` sebesar `92,63%` (`SE = 0,0145`, `t = -72,09`, `vacuous = false`).
  - **Interaksi `POL_1 × POL_2`**: Efek gabungan `POL_8` pada sentinel (`-46,50`) lebih kecil besarannya dibanding jumlah efek individu (`-48,60 + -54,83 = -103,43`, interaksi `+56,93`) karena sub-aditivitas peredaman puncak dan batas anggaran bersama.
  - **Plasebo**: Jalur label-nol identik bit-demi-bit dengan kontrol (`mean_diff = 0`, `zero_path_eq = true`).
  - **Audit Anti-Hampa**: `constant_columns = 0`, `vacuous_flags = null` (kosong).

## 7. Ringkasan 15 Kriteria & Metrik Baris Logika

- **HASIL**: `15/15` kriteria berstatus `tercapai` (`C01`–`C15`), `0` `belum tercapai`, `0` `hampa`.

| Kriteria | Status | Nilai Terukur | Ambang SPEC |
|---|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `sc=97200` | `sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` | `unused=0 min>=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0 hole=true sens=true` | `fail=0 self=0 hole=true sens=true` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true` | `trace_valid=true` |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=verified` | `fixtures=verified` |
| `C08_EcosystemDistinctness` | `tercapai` | `distinct=30/30` | `30/30 distinct` |
| `C09_DeterminismParity` | `tercapai` | `run_eq=true parity=true` | `run1==run2 and parity=true` |
| `C10_OutputScaleTargets` | `tercapai` | `rows=97200 svg=6555 types=6 maxB=1394 man=115860` | `rows=97200 svg>=6555 types>=6 maxB<=15360 man>=105470` |
| `C11_NoConstantMetrics` | `tercapai` | `constant_columns=0` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `vacuous_flags=0` | `vacuous_flags=0` |
| `C13_CRNHypothesesAndPlacebo` | `tercapai` | `hyps_ok=true` | `H1,H2,H3 pass & non-vacuous` |
| `C14_ArchiveAndSpecLock` | `tercapai` | `verified=true hash_len=64` | `verified=true hash_len=64` |
| `C15_PortabilityAndLogicLines` | `tercapai` | `port=true allocs=0 non_cat=3102` | `port=true allocs=0 non_cat>=2775` |

- **Hitungan Baris Go**: `logic_lines_total = 3.138`, `logic_lines_catalog = 36`, `logic_lines_non_catalog = 3.102` (`>= 2.775`), `total_lines = 3.610`.
- **Arsip & SVG**: `scenarios_all.csv.gz` (`4,4 MB`), `svgs_all.tar.gz` (`463 KB`, `6.555` SVG, `6` jenis grafik: `bar`, `line`, `scatter`, `heatmap`, `radar`, `fan`, ukuran `446`–`1.394` byte, median `660` byte, `6.555` hash unik), `traces/trace_sentinel_021a.csv.gz` (`70 KB`, `11.880` rekaman), `manifest_entries = 115.860` (`>= 105.470`). Contoh SVG terlacak: [fig_0000_t0.svg](../../outputs/day021a/svgs/fig_0000_t0.svg) s.d. [fig_0005_t5.svg](../../outputs/day021a/svgs/fig_0005_t5.svg).

## 8. Benchmark 30 Ekosistem & Kinerja Runtime

- **FAKTA**: Seluruh `30` ekosistem memiliki tolok ukur kontrol berbeda (`distinct = 30/30`), dipimpin oleh `DistrictLoops`, `OldBlocks`, `NewBlocks`, dan `HeatPumps`.
- **FAKTA**: Full run 1 selesai dalam `60,37` dtk sim (`61,92` dtk total); full run 2 selesai dalam `56,62` dtk sim (`58,07` dtk total) pada 8 worker (`go1.27.4 arm64`, `heap_alloc_mb = 100,78 MB`, `sys_mem_mb = 70,91 MB`), jauh di bawah batas `15` menit.

## 9. Landasan Teori & Mekanisme Kode (36 Butir Unik)

1. **PRNG SplitMix64 Seeder**: `rng.SplitMix64Step` menginisialisasi status 256-bit bebas korelasi awal antar-skenario.
2. **PRNG xoshiro256++ Per Jalur**: `rng.Xoshiro256pp.NextU64` menjamin aliran acak independen per goroutine tanpa kunci mutex.
3. **Pencegahan Kontraksi FMA `arm64`**: `rng.MulNoFMA` bertanda `//go:noinline` mencegah penggabungan `FMADDD` pada aritmetika peka-ULP.
4. **Derau Pasangan Deterministik**: `rng.PairNoise` menggabungkan indeks `(i, j, scenario)` via pencampuran 64-bit dan `MulNoFMA`.
5. **Hash FNV-1a 64-Bit Identik C**: `rng.FNV1a` memakai basis offset `14695981039346656037` dan prima `1099511628211` atas byte mentah CSV.
6. **Pemformatan CSV Bebas Lokal**: `rng.AppendInt64` dan `rng.AppendFloatFixed` menulis angka desimal tetap tanpa alokasi string sementara.
7. **Transformasi Box–Muller Normal**: `rng.Xoshiro256pp.Normal` membangkitkan guncangan suhu luar sintetis `weatherShock`.
8. **Proses Kedatangan Poisson**: `rng.Xoshiro256pp.Poisson` memodelkan permintaan audit retrofit dan kebocoran pipa minor tiap tick.
9. **Durasi Pengerjaan Gamma**: `rng.Xoshiro256pp.Gamma` (Marsaglia–Tsang) memodelkan variasi durasi pemasangan isolasi per blok.
10. **Celah Isolasi Beta**: `rng.Xoshiro256pp.Beta` menetapkan koefisien kehilangan panas awal `OldBlocks` vs `NewBlocks`.
11. **Gangguan Peralatan Weibull**: `rng.Xoshiro256pp.Weibull` menentukan tick gangguan acak pada unit pompa panas/boiler nominal.
12. **Pembangkitan Katalog Ringkas Runtime**: `registry.Build` membentuk `330` peran dari `22` keluarga × `15` peran secara algoritmik.
13. **Cakupan Peran Merata (`>= 3×`)**: `registry.Build` menjamin tiap `role_id` dipakai minimal 3 entitas pada `1.020` entitas.
14. **Graf Federasi Berarah Eksplisit**: `registry.Build` mengisi `RouteMatrix` berdasar sektor sumber–jaringan–beban–retrofit–tata kelola.
15. **Penugasan Klaster Deterministik**: `registry.Build` memetakan entitas ke `CLU_0`–`CLU_9` (termasuk klaster blok tua & klaster utara).
16. **Tata Letak Struct-of-Arrays (SoA)**: `Registry.EntLoss`, `EntCap`, dan `RouteMatrix` mempercepat akses cache pada hot-loop.
17. **Koordinat Grid Faktorial CRN**: `scenarios.DecodeScenario` menurunkan `BaseSeed` dari sel non-kebijakan agar 9 kebijakan berbagi CRN.
18. **Kurva Suhu Luar Musiman**: `heating.ComputeOutdoorTemp` memodelkan 3 siklus `210`-tick dengan profil `CLIM_0`–`CLIM_4`.
19. **Modulasi Pembangkitan & Konservasi Penyangga**: `heating.DispatchDistrictHeat` memodulasi pembangkitan agar `ThermalBuffers` tidak meluap.
20. **Rugi Pipa Bergantung Suhu & Kebocoran**: `heating.DispatchDistrictHeat` menskalakan rugi pipa menurut gradien suhu dan `D3_PipeLeakCluster`.
21. **Peredaman Tarif Puncak Dinamis (`POL_1`)**: `heating.DispatchDistrictHeat` menekan permintaan elastis saat penyangga `< 40%` tetapi mencatat `unmet_heat_unit`.
22. **Penjadwalan Retrofit Blok Tua (`POL_2`)**: `retrofit.ScheduleBuildingRetrofit` memprioritaskan `OldBlocks` (`86%`) yang menurunkan rugi panas jangka panjang tetapi memperpanjang `newblock_wait_tick`.
23. **Peluruhan Koefisien Kehilangan Panas**: `retrofit.ScheduleBuildingRetrofit` menurunkan `OldInsulationGap` dan `NewInsulationGap` untuk tick berikutnya.
24. **Kendala Stok Bahan Isolasi**: `retrofit.ScheduleBuildingRetrofit` membatasi kerja oleh `MaterialDepots` yang tertekan saat `D4_InsulationShortage`.
25. **Fungsi Prioritas Enam Aturan**: `peaks.ComputeRulePriority` mengimplementasikan 6 skor matematis berbeda untuk `RULE_0`–`RULE_5`.
26. **Akuntansi Slot No-Show & Musim Panas**: `peaks.BalanceThermalPeaks` memisahkan `NoShowIdleLost` (`POL_5`) dan `SummerIdleLost` (`POL_4`/`POL_3`).
27. **Pembatasan Rollover Slot Regu**: `model.RunScenario` membatasi slot tersimpan pada `baseCrew` sehingga kelebihan kedaluwarsa menjadi `idle_lost_slot_unit`.
28. **Audit Bitmap All-Pairs Pra-Alokasi**: `pairs.EvaluateAllPairs` menandai `BitmapWords = 16.257` kata `uint64` dengan `loop_allocs = 0`.
29. **Evaluasi Pasangan Tanpa Jalur**: `pairs.EvaluateAllPairs` tetap mengevaluasi pasangan `RouteNone` dengan alasan eksplisit `no_process_route`.
30. **Kontrol Lubang & Sensitivitas Pasangan**: `pairs.EvaluateAllPairs` mendukung `holeI, holeJ` untuk menguji `missing_pairs = 1`.
31. **Paralelisme Goroutine Statis**: `model.RunParallel` membagi `97.200` skenario ke `1/2/4/8` worker dan menggabungkan berurut ID.
32. **Audit Kolom Konstan Terpisah**: `audit.AuditAllScenarios` mengecualikan kolom bukti audit saat memeriksa `constant_columns == 0`.
33. **Invarian Nol Residu Tiga Neraca**: `model.RunScenario` memverifikasi `HeatLedgerOK`, `RetrofitLedgerOK`, dan `SlotLedgerOK` setiap skenario.
34. **Evaluasi Kriteria Berbasis Ambang**: `stats.EvaluateCriteria` menghitung status `C01`–`C15` secara deterministik dari nilai terukur.
35. **Deteksi Anti-Hampa (Vacuous Guard)**: `stats.ComputePolicyCRN` dan `stats.EvaluateHypotheses` menandai `hampa` bila `SE < 1e-6`, `|t| > 1e3`, atau `|d| > 50`.
36. **Enam Struktur Grafik SVG Unik**: `reportsvg.GenerateAll` menghasilkan `bar`, `line`, `scatter`, `heatmap`, `radar`, dan `fan` berhash unik.

## 10. Deviasi & Catatan Kepatuhan

1. **Skrip `scripts/compare_sim_code.py`**: Skrip bawaan hanya memindai `src/*.c` dan `src/*.cpp` sehingga mencetak `0.0%` untuk proyek Go; verifikasi keragaman Go dilakukan terpisah atas berkas `*.go` yang dinormalisasi (`72,4%` vs `day020a`, `83,8%` vs `day017d`, `85,5%` vs `day016e`).
2. **Trace Sentinel**: Gabungan trace sentinel (`360` skenario, `11.880` rekaman) dikompres menjadi `traces/trace_sentinel_021a.csv.gz` (`70 KB`, jauh di bawah batas `5 MB`).
3. **Pertentangan Aturan Commit**: `RULES.md` menyebut 30–50 commit sedangkan standar sesi `day021a` membatasi `<= 15` commit; aturan sesi `day021a` (`<= 15` commit) dipatuhi.

## 11. Penutupan & Verifikasi Akhir

Seluruh pengujian (`make selftest`, `go vet ./...`, `go test -race ./...`, uji salinan `/tmp`, paritas `-gcflags="all=-N -l"`, `make workers`, 2× `make run`, `make verify`, `check_project_standard.py`, `check_docs.py`, dan `pytest -q`) diverifikasi sebelum commit penutup tanpa menyentuh `docs/ROADMAP.md` maupun berkas kerja pengguna lainnya.
