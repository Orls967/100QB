# Penjelasan Proyek `day021a_sim_ondol-go`: Ondol — Simulasi Federasi Pemanas Distrik dan Retrofit Gedung Sintetis (Go 1.22+, Skala `11e15`, 165 Tahap)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **Nomor Hari/Sesi**: `day021a` (sesi 139, tanggal WITA `2026-12-10`)
- **Konsep & Nama**: `S37` — **Ondol** (`projects/go/day021a_ondol_go`)
- **Bahasa & Standar**: Go 1.22+ (`go1.27.4 darwin/arm64`), *standard library* murni (`0` baris `require` eksternal), skala `11e15`, `14/15` kriteria `tercapai`, `1/15` `sebagian` (`C15`), `0` pelanggaran `check_project_standard.py`.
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
  - **Audit Anti-Hampa**: `constant_columns = 0`, `vacuous_flags = []` (kosong, diinisialisasi sebagai *slice* non-nil Go).

## 7. Ringkasan 15 Kriteria & Metrik Baris Logika

- **HASIL**: `14/15` kriteria berstatus `tercapai`, `1/15` berstatus `sebagian` (`C15_PortabilityAndLogicLines`), `0` `belum tercapai`, `0` `hampa`.

| Kriteria | Status | Nilai Terukur | Ambang SPEC |
|---|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `sc=97200` | `sc=97200` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` | `unused=0 min>=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0 hole=true sens=true` | `fail=0 self=0 hole=true sens=true` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true` | `trace_valid=true` |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=true ledger_fail=0` | `fixtures=true ledger_fail=0` |
| `C08_EcosystemDistinctness` | `tercapai` | `distinct=30/30` | `30/30 distinct` |
| `C09_DeterminismParity` | `tercapai` | `run_eq=true parity=true` | `run1==run2 and parity=true` |
| `C10_OutputScaleTargets` | `tercapai` | `rows=97200 svg=6555 types=6 maxB=1394 man=115860` | `rows=97200 svg>=6555 types>=6 maxB<=15360 man>=105470` |
| `C11_NoConstantMetrics` | `tercapai` | `constant_columns=0` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `vacuous_flags=0` | `vacuous_flags=0` |
| `C13_CRNHypothesesAndPlacebo` | `tercapai` | `hyps_ok=true` | `H1,H2,H3 pass & non-vacuous` |
| `C14_ArchiveAndSpecLock` | `tercapai` | `verified=true hash_len=64` | `verified=true hash_len=64` |
| `C15_PortabilityAndLogicLines` | `sebagian` | `port=selftest_only allocs=0 non_cat=3058` | `port=true allocs=0 non_cat>=2775` |

- **Hitungan Baris Go (produksi non-tes)**: `logic_lines_total = 3.094`, `logic_lines_catalog = 36`, `logic_lines_non_catalog = 3.058` (`>= 2.775`), `total_lines = 3.559` (berkas `*_test.go` dikecualikan sesuai `SIM-10`).
- **Arsip & SVG**: `scenarios_all.csv.gz` (`4,4 MB`), `svgs_all.tar.gz` (`463 KB`, `6.555` SVG, `6` jenis grafik: `bar`, `line`, `scatter`, `heatmap`, `radar`, `fan`, ukuran `446`–`1.394` byte, median `660` byte, `6.555` hash unik), `traces/trace_sentinel_021a.csv.gz` (`70 KB`, `11.880` rekaman), `manifest_entries = 115.860` (`>= 105.470`). Contoh SVG terlacak: [fig_0000_t0.svg](../../outputs/day021a/svgs/fig_0000_t0.svg) s.d. [fig_0005_t5.svg](../../outputs/day021a/svgs/fig_0005_t5.svg).

## 8. Benchmark 30 Ekosistem & Kinerja Runtime

- **FAKTA**: Seluruh `30` ekosistem memiliki tolok ukur kontrol berbeda (`distinct = 30/30`), dipimpin oleh `DistrictLoops`, `OldBlocks`, `NewBlocks`, dan `HeatPumps`.
- **FAKTA**: Full run 1 selesai dalam `60,37` dtk sim (`61,92` dtk total); full run 2 selesai dalam `56,62` dtk sim (`58,07` dtk total) pada 8 worker (`go1.27.4 arm64`, `heap_alloc_mb = 100,78 MB`, `sys_mem_mb = 70,91 MB`), jauh di bawah batas `15` menit.

## 9. Landasan Teori & Mekanisme Kode (36 Butir Unik)

1. **Inisialisasi Benih Termal SplitMix64**: `rng.SplitMix64Step` mengacak identitas skenario jaringan pemanas menjadi empat kata 64-bit agar trajektori gelombang dingin tidak berkolerasi.
2. **Generator Xoshiro256++ Tanpa Kunci Goroutine**: `rng.Xoshiro256pp.NextU64` memasok aliran acak terpisah bagi setiap pekerja simulasi distrik tanpa kontensi mutex Go.
3. **Isolasi Kontraksi FMADDD pada Go `arm64`**: `rng.MulNoFMA` beranotasi `//go:noinline` menjaga ketepatan bit perkalian fluks panas terhadap perbedaan optimasi kompilator Go.
4. **Derau Kopling Termal Pasangan Gedung**: `rng.PairNoise` memadukan indeks blok `(i, j)` dan nomor skenario via pencampuran bit dan `MulNoFMA` pada evaluasi pipa.
5. **Checksum Byte CSV Pemanas Berbasis FNV-1a**: `rng.FNV1a` mengakumulasi sidik jari 64-bit langsung atas baris keluaran distrik untuk mendeteksi selisih sekecil satu karakter.
6. **Serialisasi Desimal Tanpa Alokasi Heap**: `rng.AppendInt64` dan `rng.AppendFloatFixed` merakit rekaman beban panas langsung ke penyangga byte tanpa `fmt.Sprintf`.
7. **Fluktuasi Suhu Ambien Box–Muller**: `rng.Xoshiro256pp.Normal` menyuntikkan simpangan derajat dingin `weatherShock` ke kurva iklim musim dingin gedung.
8. **Kedatangan Permintaan Audit Isolasi Poisson**: `rng.Xoshiro256pp.Poisson` membangkitkan jumlah laporan kebocoran pipa minor serta permohonan pemeriksaan blok per tick.
9. **Sebaran Durasi Pemasangan Insulasi Gamma**: `rng.Xoshiro256pp.Gamma` dengan metode Marsaglia–Tsang merepresentasikan lama kerja regu pada fasad `OldBlocks` dan `NewBlocks`.
10. **Heterogenitas Celah Termal Beta**: `rng.Xoshiro256pp.Beta` menetapkan koefisien kebocoran panas awal yang lebih besar pada bangunan tua dibanding blok baru.
11. **Jadwal Kegagalan Boiler & Pompa Panas Weibull**: `rng.Xoshiro256pp.Weibull` menentukan tick terjadinya gangguan tak terduga pada unit pemanas nominal.
12. **Sintesis Katalog Peran Distrik Pemanas**: `registry.Build` menyusun 330 jabatan operasional dari 22 rumpun kerja termal dan 15 jenjang tanggung jawab di memori.
13. **Jaminan Keterwakilan Peran Bangunan (`>= 3×`)**: `registry.Build` menetapkan distribusi siklik agar setiap kode peran jaringan panas diduduki sedikitnya tiga entitas gedung.
14. **Matriks Rute Federasi Termal Eksplisit**: `registry.Build` mengisi `RouteMatrix` menurut sektor pembangkitan, pipa utama, blok konsumen, regu isolasi, dan pengatur tarif.
15. **Pemetaan Klaster Iklim Lokal Gedung**: `registry.Build` mengelompokkan 1.020 entitas ke 10 zona suhu (`CLU_0`–`CLU_9`) termasuk klaster utara yang lebih dingin.
16. **Penyimpanan Struct-of-Arrays Atribut Termal**: `Registry.EntLoss`, `EntCap`, dan `RouteMatrix` menyimpan properti bangunan secara bersebelahan demi lokalitas cache CPU.
17. **Penguncian Common Random Numbers (CRN) Kebijakan**: `scenarios.DecodeScenario` menurunkan `BaseSeed` dari koordinat non-kebijakan sehingga 9 skema pemanas menghadapi cuaca identik.
18. **Profil Musiman Tiga Siklus Suhu Luar**: `heating.ComputeOutdoorTemp` menggerakkan 3 daur 210-tick (120 musim dingin + 90 musim panas) untuk `CLIM_0`–`CLIM_4`.
19. **Modulasi Boiler & Konservasi Tangki Penyangga**: `heating.DispatchDistrictHeat` menahan laju produksi agar kapasitas `ThermalBuffers` tidak melampaui batas fisik.
20. **Rugi Distribusi Pipa Bergradien Suhu**: `heating.DispatchDistrictHeat` memperbesar kebocoran panas pipa saat selisih suhu tinggi dan gangguan `D3_PipeLeakCluster` aktif.
21. **Tarif Puncak Dinamis Penekan Beban (`POL_1`)**: `heating.DispatchDistrictHeat` memangkas konsumsi elastis ketika penyangga turun di bawah 40% sembari mencatat `unmet_heat_unit`.
22. **Prioritas Retrofit Blok Tua (`POL_2`)**: `retrofit.ScheduleBuildingRetrofit` mengalihkan 86% kuota ke `OldBlocks`, mengurangi rugi jangka panjang namun memperlama `newblock_wait_tick`.
23. **Penurunan Koefisien Kebocoran Pascaretrofit**: `retrofit.ScheduleBuildingRetrofit` meluruhkan variabel `OldInsulationGap` dan `NewInsulationGap` secara akumulatif antar-tick.
24. **Kendala Pasokan Gudang Isolasi**: `retrofit.ScheduleBuildingRetrofit` membatasi penyelesaian kerja oleh stok `MaterialDepots` yang merosot selama `D4_InsulationShortage`.
25. **Skoring Enam Aturan Antrean Pemanas**: `peaks.ComputeRulePriority` menghitung enam bobot alokasi berbeda untuk `RULE_0`–`RULE_5` guna mengurutkan permintaan blok.
26. **Pemisahan Slot Menganggur No-Show dan Musim Panas**: `peaks.BalanceThermalPeaks` membedakan kapasitas terbuang akibat pembatalan (`POL_5`) dari jeda musim panas (`POL_4`/`POL_3`).
27. **Batas Bawaan Kapasitas Regu Retrofit**: `model.RunScenario` memangkas sisa slot regu di ambang `baseCrew` sehingga kelebihan kapasitas dicatat sebagai `idle_lost_slot_unit`.
28. **Bitmap Verifikasi Pasangan Gedung Nol-Alokasi**: `pairs.EvaluateAllPairs` menandai `BitmapWords = 16.257` kata `uint64` hasil pra-alokasi agar `loop_allocs` tepat nol.
29. **Evaluasi Pasangan Terisolasi Tanpa Pipa**: `pairs.EvaluateAllPairs` tetap memeriksa pasangan berstatus `RouteNone` sambil menandai alasan `no_process_route`.
30. **Injeksi Lubang & Uji Sensitivitas Termal**: `pairs.EvaluateAllPairs` menyediakan parameter `holeI, holeJ` untuk membuktikan detektor mencatat `missing_pairs = 1`.
31. **Eksekusi Paralel Goroutine Berurut ID**: `model.RunParallel` membagikan rentang 97.200 skenario secara statis ke 1/2/4/8 goroutine dan merangkai hasil sesuai indeks.
32. **Pemisahan Kolom Bukti dalam Audit Variansi**: `audit.AuditAllScenarios` memeriksa variansi nol khusus pada metrik ekonomi-termal di luar empat kolom identifikasi audit.
33. **Invarian Nol Residu Tiga Neraca Ondol**: `model.RunScenario` memverifikasi kekekalan panas (`HeatLedgerOK`), antrean retrofit (`RetrofitLedgerOK`), dan slot regu (`SlotLedgerOK`).
34. **Penilaian Status Kriteria dari Pengukuran Langsung**: `stats.EvaluateCriteria` menurunkan label `C01`–`C15` murni dari metrik hasil lari termasuk verifikasi biner arsip dan trace.
35. **Saringan Anti-Hampa Uji Statistik CRN**: `stats.ComputePolicyCRN` dan `stats.EvaluateHypotheses` menandai hipotesis sebagai `hampa` apabila `SE < 1e-6`, `|t| > 1e3`, atau `|d| > 50`.
36. **Ragam Enam Tipologi Visualisasi Termal SVG**: `reportsvg.GenerateAll` menyusun grafik batang, garis, sebar, peta panas, radar, dan kipas dengan 6.555 hash unik.

## 10. Deviasi & Catatan Kepatuhan

1. **Skrip `scripts/compare_sim_code.py`**: Skrip bawaan hanya memindai `src/*.c` dan `src/*.cpp` sehingga mencetak `0.0%` untuk proyek Go; verifikasi keragaman Go dilakukan terpisah atas berkas `*.go` yang dinormalisasi (`72,4%` vs `day020a`, `83,8%` vs `day017d`, `85,5%` vs `day016e`).
2. **Trace Sentinel**: Gabungan trace sentinel (`360` skenario, `11.880` rekaman) dikompres menjadi `traces/trace_sentinel_021a.csv.gz` (`70 KB`, jauh di bawah batas `5 MB`).
3. **Pertentangan Aturan Commit**: `RULES.md` menyebut 30–50 commit sedangkan standar sesi `day021a` membatasi `<= 15` commit; aturan sesi `day021a` (`<= 15` commit) dipatuhi.

### Errata / Catatan Audit Day 21

1. **F-02 & C15 (`port=selftest_only`)**: Pada perbaikan audit, nilai literal `true` pada pemanggilan evaluasi kriteria di jalur `verify` diganti dengan pemeriksaan nyata (`C04` memvalidasi `trace_sentinel_021a.csv.gz`, `C07` menjalankan ulang skenario sentinel dan memverifikasi ketiga neraca fisik, `C14` memanggil `merge_scenarios.py verify 021a` dan `bundle_svgs.py verify 021a`). Karena uji portabilitas kompilasi ulang (`-gcflags="all=-N -l"` dan salinan `/tmp`) hanya dilakukan saat `selftest`/verifikasi manual dan tidak dieksekusi di jalur `verify`, status `C15` diturunkan secara jujur dari `tercapai` menjadi `sebagian` (`14/15 tercapai, 1 sebagian`), sementara `non_cat = 3.058 >= 2.775` tetap lulus tanpa `*_test.go` (`F-05`).
2. **F-06 (`vacuous_flags`)**: `vacuous_flags` di `cmd/ondol/main.go` kini diinisialisasi via `make([]string, 0)` sehingga diserialisasi sebagai `[]` bukan `null`.
3. **F-04 (Penyebab nilai `mean_no_show_idle_slot_unit` identik dengan `21c` & arketipe bersama)**: Di `internal/peaks/peaks.go:102-108`, komponen `noShow` untuk kebijakan non-`POL_5` dihitung secara deterministik murni sebagai `(opened * 3) / 100` tanpa suku stokastik, dengan jadwal kapasitas `baseCrew`, pengali gangguan `D8` (`* 55 / 100` pada tick `120..210`), dan pengali `POL_4` (`* 132 / 100`) yang sama persis dengan `21c` (`src/patrol.c:20`), menghasilkan rata-rata identik `310,5` (non-`POL_4`/`POL_5`) dan `468,0` (`POL_4`). Diakui pula bahwa arketipe 9 kebijakan (`POL_0`–`POL_8`), 3 hipotesis (`H1`–`H3`), dan tata letak 36 kolom CSV seragam dengan `21b` dan `21c`; sesi sim berikutnya wajib menggunakan mekanisme kebijakan dan struktur dinamika yang berbeda.

## 11. Penutupan & Verifikasi Akhir

Seluruh pengujian (`make selftest`, `go vet ./...`, `go test -race ./...`, uji salinan `/tmp`, paritas `-gcflags="all=-N -l"`, `make workers`, 2× `make run`, `make verify`, `check_project_standard.py`, `check_docs.py`, dan `pytest -q`) diverifikasi sebelum commit penutup tanpa menyentuh `docs/ROADMAP.md` maupun berkas kerja pengguna lainnya.
