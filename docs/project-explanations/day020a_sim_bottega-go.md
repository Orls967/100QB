# Bottega: Simulasi Federasi Magang dan Pencocokan Pasar Kerja Sintetis (Go 1.22+, Konsep S34, Skala `11e15`)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day020a` (Hari 20, Sesi a; tanggal WITA `2026-12-09`)
- **Nama Proyek:** `Bottega` (`projects/go/day020a_bottega_go`)
- **Konsep:** `S34` — Magang dan pencocokan pasar kerja; kapasitas magang, keahlian, dan pergantian
- **Jenis & Bahasa:** `sim` — Go 1.22+ murni tanpa dependensi eksternal (`go version go1.27.4 darwin/arm64`)
- **Skala Terkunci (`11e15`):** `1.020` entitas (`ENT_0000`–`ENT_1019`), `330` peran kanonis (`22 × 15`), `30` ekosistem (`34` entitas/ekosistem, `10` klaster), `97.200` skenario, `1.039.380` pasangan berarah per skenario, `630` tick, `165` tahap (`S001`–`S165`), dan `15` kriteria.
- **Ringkasan Eksekusi (`outputs/day020a/results.json`):** `15/15` kriteria berstatus `tercapai`, `0` flag `hampa`, `0` kolom metrik konstan, `det_csv_fnv1a = run1_hash = run2_hash = fd32da2aed4859c5`, `worker_parity_fnv1a = small_csv_fnv1a = bcc72c70d0a3ce16`, `spec_lock_hash = 9fcf7857191f1472f7bacfab8555196e6285965727fc3f8d8cf744da6d5e5add`.

---

## 2. Masalah, Tujuan, dan Ruang Lingkup

### 2.1 Pertanyaan Model (ASUMSI & BATAS MODEL)

Bottega memodelkan tiga kendala sintetis yang saling bergantung pada federasi magang:
1. **Kapasitas kursi magang terbatas** di tempat kerja (`WorkshopApprentices`, `FarmApprentices`, `ClinicApprentices`, `OfficeApprentices`, serta ekosistem pendukung).
2. **Jam mentor terbatas** (`MentorPools`) sehingga pertumbuhan keahlian magang dibatasi kapasitas mentor dan penilai sertifikasi (`SkillCertifiers`).
3. **Pergantian magang (*turnover*)** yang menghilangkan keahlian setengah jadi (`turnover_lost_skill_unit`), sehingga sebagian jam mentor yang telah dialokasikan tidak berujung sertifikasi atau penempatan.

### 2.2 Pembedaan dari Proyek Pembanding

- **Terhadap `day018b_kimjang_go` (S20, Go):** Kimjang memodelkan stok pangan sekolah, pembusukan rantai dingin, dan bank pangan; Bottega memodelkan antrean kursi magang, jam mentor, pertumbuhan keahlian, dan pergantian (`76,8%` baris logika domain-spesifik).
- **Terhadap `day018a_meguri_go` (S19, Go):** Meguri memodelkan penyeimbangan armada sepeda/skuter; Bottega memodelkan pencocokan magang dan sertifikasi keahlian (`77,3%` baris logika domain-spesifik).
- **Terhadap `day019a_xenia_rs` (S30, Rust):** Xenia memodelkan penerimaan pengungsi dan sponsor komunitas; Bottega fokus pada kapasitas kursi magang, jam mentor, ambang keahlian, dan kehilangan keahlian akibat pergantian (`97,6%` baris logika domain-spesifik).
- **Pencarian Duplikasi:** Penelusuran di `docs/project-explanations/`, `docs/ROADMAP.md`, dan `projects/` menemukan `day018e_zunft_cpp` (restorasi warisan budaya & guild pengrajin, memiliki sub-komponen `apprenticeship.cpp`) dan `day018l_agora_cpp` (pedagang kaki lima, memiliki metrik `turnover`), namun tidak ada yang memodelkan S34 pencocokan pasar kerja magang, `WorkshopApprentices`, `FarmApprentices`, `ClinicApprentices`, atau `OfficeApprentices`.

### 2.3 Lingkup Sintetis

**BATAS MODEL:** Seluruh entitas, parameter, distribusi, skenario, kebijakan, dan keluaran adalah model sintetis semata; bukan data pasar kerja, upah, kebijakan ketenagakerjaan, atau panduan pelatihan dunia nyata.

---

## 3. Apa yang Dikerjakan Proyek

1. Membangkitkan registri federasi `1.020` entitas, `330` peran kanonis, `30` ekosistem dalam `10` klaster deterministik, serta graf proses eksplisit `EcoGraph` (`seat_route`, `shared_mentor`, `skill_link`, `placement_link`, `capacity_conflict`, `no_process_route`).
2. Menjalankan simulasi `630` tick (tiga musim perekrutan `210` tick) pada grid `97.200` skenario (`10 × 9 × 5 × 4 × 6 × 9`) secara paralel di `8` worker Go dengan *Common Random Numbers* (CRN).
3. Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)` per skenario dengan *bitmap* kunjungan pra-alokasi (`loop_allocs == 0`).
4. Menghasilkan `scenarios_all.csv.gz` (`3,6 MB`), `60` berkas sampel `samples/sc_00000.csv`–`sc_00059.csv`, `traces/trace_sentinel_020a.csv.gz` (`293 KB`, `23.040` baris trace), `6.555` grafik SVG (`6` jenis grafik, `svgs_all.tar.gz` `483 KB`), dan `outputs/day020a/results.json` (`14 KB`).

---

## 4. Uraian Kode

| Berkas / Paket | Tanggung Jawab & Fungsi Utama |
|---|---|
| [`cmd/bottega/main.go`](../../projects/go/day020a_bottega_go/cmd/bottega/main.go) | Entry point subperintah `small`, `run`, `workers`, `finalize` (`runSmall`, `runFull`, `runWorkers`, `runFinalize`). |
| [`internal/rng/rng.go`](../../projects/go/day020a_bottega_go/internal/rng/rng.go) | PRNG `SplitMix64Step` → `Xoshiro256pp`, `PairNoise`, pelindung `//go:noinline` `MulNoFMA`, `FNV1a`, serta sampler `Poisson`, `Gamma`, `Beta`, `Weibull`, `LogNormal`, `Categorical`. |
| [`internal/registry/registry.go`](../../projects/go/day020a_bottega_go/internal/registry/registry.go) | `Build` membangkitkan `1.020` entitas, `330` peran, `30` ekosistem (`10` klaster), dan `buildExplicitGraph` (`EcoGraph`). |
| [`internal/ecosystems/ecosystems.go`](../../projects/go/day020a_bottega_go/internal/ecosystems/ecosystems.go) | `Profiles`, `EvaluateEcosystemBenchmarks`, `VerifyEcosystemDistinctness`, `VerifyAllEcosystemFixtures` untuk `30` ekosistem. |
| [`internal/seats/seats.go`](../../projects/go/day020a_bottega_go/internal/seats/seats.go) | `AssignApprenticesToSeats`, `DispatchPriority` (`RULE_0`–`RULE_5`), `ComputeApplicantDemand` (`DEM_0`–`DEM_8`), dan neraca magang `ApprenticeLedgerResidual`. |
| [`internal/mentoring/mentoring.go`](../../projects/go/day020a_bottega_go/internal/mentoring/mentoring.go) | `ProgressSkillsAndMentoring` membagi jam mentor terhadap kapasitas, mencatat `NoShowIdleHours`, `OffseasonIdleHours`, dan `MentorLedgerResidual`. |
| [`internal/skills/skills.go`](../../projects/go/day020a_bottega_go/internal/skills/skills.go) | `AdvanceAndCertifySkills` mengonversi jam mentor menjadi keahlian (`Gamma`), memeriksa sertifikasi, dan menghitung `SkillLedgerResidual`. |
| [`internal/turnover/turnover.go`](../../projects/go/day020a_bottega_go/internal/turnover/turnover.go) | `ManageTurnoverAndPlacement` memodelkan penempatan, pergantian `Weibull`, kehilangan keahlian setengah jadi, dan penyesuaian kursi. |
| [`internal/pairs/pairs.go`](../../projects/go/day020a_bottega_go/internal/pairs/pairs.go) | `NewWorkerScratch` & `EvaluateAllPairs` mengevaluasi `1.039.380` pasangan berarah dengan bitmap `Visited` dan `loop_allocs == 0`. |
| [`internal/model/model.go`](../../projects/go/day020a_bottega_go/internal/model/model.go) | `RunScenario` (630 tick + all-pairs) dan `RunParallel` (partisi statis goroutine, penggabungan berurut ID). |
| [`internal/audit/audit.go`](../../projects/go/day020a_bottega_go/internal/audit/audit.go) | `CheckRegistry`, `CheckLedgers`, `CheckAllPairs`, `CheckFiniteAndBounds`, `CheckConstantColumns`, `VerifyReferenceTrace`, `CountGoLines`. |
| [`internal/stats/stats.go`](../../projects/go/day020a_bottega_go/internal/stats/stats.go) | `EvaluatePolicyCRN`, `EvaluateHypotheses`, `EvaluateInteraction`, `EvaluatePlacebo`, dan `EvaluateCriteria` (`C01`–`C15`). |
| [`internal/svg/svg.go`](../../projects/go/day020a_bottega_go/internal/svg/svg.go) | `GenerateAll` merender `6.555` SVG unik pada `6` tipe grafik (`renderBarPolicy`, `renderLineTimeline`, `renderScatterTradeoff`, `renderHeatmapEco`, `renderAreaLedger`, `renderRadarCluster`). |
| [`internal/stages/stages.go`](../../projects/go/day020a_bottega_go/internal/stages/stages.go) | `BuildAllStages` mencatat `165` tahap `S001`–`S165` dalam kelompok `A`–`H`. |
| [`internal/output/output.go`](../../projects/go/day020a_bottega_go/internal/output/output.go) | Pemformat CSV deterministik (`FormatScenarioRow`), `WriteScenariosCSV`, `WriteSamples`, `WriteTraces`, `WriteManifest`, `WriteResultsJSON`. |
| [`selftest_test.go`](../../projects/go/day020a_bottega_go/selftest_test.go) | Satu fungsi `TestBottegaSelftest` yang menguji PRNG, `MulNoFMA`, registri, 30 ekosistem, fixture neraca, lubang `missing_pairs=1`, sensitivitas, `loop_allocs=0`, paritas worker `1` vs `4`, dan plasebo. |

---

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
    A["DecodeScenario (0..97199)"] --> B["RunScenario (630 tick)"]
    B --> C["AssignApprenticesToSeats"]
    C --> D["ProgressSkillsAndMentoring"]
    D --> E["AdvanceAndCertifySkills"]
    E --> F["ManageTurnoverAndPlacement"]
    F --> B
    B --> G["EvaluateAllPairs (1.039.380 pasangan)"]
    G --> H["3 Neraca Independen (Residu=0)"]
    H --> I["CSV.gz + 6.555 SVG + Trace + results.json"]
```

Tiga neraca independen diverifikasi di setiap skenario (`ledger_failures == 0`):
- **Magang:** `initial_waiting_apprentice_unit + applying_apprentice_unit = placed_apprentice_unit + dropped_apprentice_unit + final_waiting_apprentice_unit`
- **Keahlian:** `initial_skill_pool_unit + trained_skill_unit = certified_skill_unit + turnover_lost_skill_unit + final_skill_pool_unit`
- **Jam Mentor:** `initial_free_mentor_hour_unit + offered_mentor_hour_unit = used_mentor_hour_unit + idle_lost_mentor_hour_unit + final_free_mentor_hour_unit`

---

## 6. Output yang Ditargetkan dan Contoh Grafik

Sampel grafik SVG dari `outputs/day020a/svgs/`:
- Bar kebijakan: [`fig_00000.svg`](../../outputs/day020a/svgs/fig_00000.svg)
- Garis linimasa: [`fig_00001.svg`](../../outputs/day020a/svgs/fig_00001.svg)
- Sebaran trade-off: [`fig_00002.svg`](../../outputs/day020a/svgs/fig_00002.svg)
- Peta panas ekosistem: [`fig_00003.svg`](../../outputs/day020a/svgs/fig_00003.svg)
- Area neraca: [`fig_00004.svg`](../../outputs/day020a/svgs/fig_00004.svg)
- Radar klaster: [`fig_00005.svg`](../../outputs/day020a/svgs/fig_00005.svg)

Target keluaran `11e15`: `97.200` baris skenario, `>= 6.555` SVG valid (`<= 15.360` B, `>= 6` tipe), `>= 105.470` entri manifest logis, `>= 2.775` baris logika Go non-katalog, `0` alokasi hot-loop, dan verifikasi arsip bit-demi-bit.

---

## 7. Status Pencapaian (FAKTA & HASIL dari `outputs/day020a/results.json`)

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
| `C09_DeterminismParity` | `tercapai` | `run1==run2=fd32da2aed4859c5`, `worker 1/2/4/8=bcc72c70d0a3ce16` |
| `C10_OutputScaleTargets` | `tercapai` | `rows=97200 svg=6555 types=6 maxB=1843 man=127020` |
| `C11_NoConstantMetrics` | `tercapai` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `vacuous_flags=0` |
| `C13_CRNHypothesesPlacebo` | `tercapai` | `active=9/9 hyp=3/3 placebo_bit=true placebo_sig=false` |
| `C14_ArchiveAndSpecLock` | `tercapai` | `archive=true spec_locked=true` |
| `C15_StandardPortabilityLines` | `tercapai` | `vet_race=true port=true logic_non_cat=3071 files=25` |

**HASIL Hipotesis, Interaksi, & Plasebo:**
- `H1_POL2_PeakUnderqualWait` (pada `D2`): `mentor_load_peak_unit` `-30,65%`, `underqualified_wait_tick` `+59,65%`, `t=-117,12`, `d=-3,56` (`passed=true`, `vacuous=false`).
- `H2_POL5_ReservationNoShow`: `placement_wait_tick` `-48,81%`, `no_show_idle_mentor_hour_unit` `+82004,22%`, `t=-62,11`, `d=-0,60` (`passed=true`, `vacuous=false`).
- `H3_POL4_FarmIdle`: `farm_wait_tick` `-83,14%`, `offseason_idle_mentor_hour_unit` `+50,82%`, `t=-41,31`, `d=-0,40` (`passed=true`, `vacuous=false`).
- **Interaksi `POL_1 × POL_2`:** `pol1_effect=1486,45`, `pol2_effect=3,70`, `combined=22,53`, `interaction_gap=-1467,63` (sub-aditif).
- **Plasebo:** `zero_label_bit_identical=true`, `mean_diff_placed=0`, `t_stat=0`, `significant=false`.

---

## 8. Deviasi dan Catatan Audit

- **Deviasi Perbandingan Kode (`compare_sim_code.py`):** Skrip `scripts/compare_sim_code.py` hanya memindai berkas `src/*.c` dan `src/*.cpp`, sehingga tidak mendukung ekstensi `.go` dan `.rs` secara langsung. Perbandingan baris logika domain-spesifik terhadap `day018b_kimjang_go` (`76,8%`), `day018a_meguri_go` (`77,3%`), dan `day019a_xenia_rs` (`97,6%`) dilakukan menggunakan algoritma normalisasi prefiks yang sama pada berkas `.go`/`.rs`.
- **Metrik Baris & Teori:** `logic_lines_total = 3.177`, `logic_lines_catalog = 106`, `logic_lines_non_catalog = 3.071`, `total_lines = 3.681`; `theory_items_total = 35`, `theory_items_unique = 35`.
- **Tidak ada kriteria yang gagal atau hampa** (`15/15 tercapai`, `vacuous_flags = []`).

---

## 9. Landasan Teori (35 Butir Unik)

1. **Pencocokan Pasar Kerja Dua Sisi (*Two-Sided Matching*):** Calon magang memilih kursi berdasarkan utilitas antrean, jarak, upah, dan keahlian di `seats.AssignApprenticesToSeats`.
2. **Antrean Multi-Kelas Prioritas:** Pemisahan antrean reguler, rujukan sekolah, dan belum memenuhi syarat memungkinkan prioritas berbeda pada `seats.AssignApprenticesToSeats`.
3. **Aturan Penempatan Berbentuk Fungsi Berbeda (`DispatchPriority`):** Enam fungsi skor berbeda bentuk (`FirstCome`, `BestSkillFit`, `MentorAware`, `FairShare`, `SchoolReferralPriority`, `AdaptiveStipend`) di `seats.DispatchPriority`.
4. **Distribusi Kedatangan Poisson (`rng.Xoshiro256pp.Poisson`):** Kedatangan calon per tick disampel dari proses Poisson tak homogen `ComputeApplicantDemand`.
5. **Distribusi Peluang Mundur Beta (`rng.Xoshiro256pp.Beta`):** Peluang calon mundur dari antrean dimodelkan dengan distribusi Beta pada `[0, 1]` di `seats.AssignApprenticesToSeats`.
6. **Distribusi Lama Pelatihan Gamma (`rng.Xoshiro256pp.Gamma`):** Efisiensi konversi jam mentor menuju ambang sertifikasi memakai distribusi Gamma di `skills.AdvanceAndCertifySkills`.
7. **Distribusi Waktu-hingga-Pergantian Weibull (`rng.Xoshiro256pp.Weibull`):** Laju bahaya keluar (*turnover hazard*) magang dimodelkan dengan skala/bentuk Weibull di `turnover.ManageTurnoverAndPlacement`.
8. **Distribusi LogNormal & Kategorikal (`rng.Xoshiro256pp.LogNormal`, `Categorical`):** Disediakan untuk transformasi massa dan pemilihan kelas diskret di `internal/rng/rng.go`.
9. **Konservasi Massa Magang (`ApprenticeLedgerResidual`):** Neraca independen pendaftar, penempatan, mundur, dan antrean akhir menjaga residu nol di `seats.EcoSeatState.ApprenticeLedgerResidual`.
10. **Konservasi Keahlian (`SkillLedgerResidual`):** Keahlian terlatih terbagi eksak menjadi sertifikasi, hilang akibat pergantian, dan kolam akhir di `skills.SkillCohortState.SkillLedgerResidual`.
11. **Konservasi Jam Mentor (`MentorLedgerResidual`):** Jam mentor ditawarkan terbagi eksak menjadi jam terpakai, hilang menganggur, dan sisa bebas di `mentoring.MentorPoolState.MentorLedgerResidual`.
12. **Transfer Internal Tanpa Hitung Ganda:** Perpindahan antar-ekosistem dicatat lewat `InternalTransferIn`/`InternalTransferOut` di `seats.AssignApprenticesToSeats` sehingga tidak menggandakan pendaftar sistem.
13. **Keterkaitan Tiga Kendala (*Coupled Bottlenecks*):** Kursi, jam mentor (`ProgressSkillsAndMentoring`), dan pergantian (`ManageTurnoverAndPlacement`) membentuk umpan balik kapasitas keahlian.
14. **Kerugian Keahlian Setengah Jadi (*Sunk Training Loss*):** Pergantian magang sebelum sertifikasi menghancurkan `TurnoverLostSkill` dari `SkillPool` di `turnover.ManageTurnoverAndPlacement`.
15. **Graf Proses Eksplisit (`EcoGraph`):** Keterhubungan antar-ekosistem ditentukan secara struktural (`seat_route`, `shared_mentor`, `skill_link`, `placement_link`, `capacity_conflict`, `no_process_route`) di `registry.buildExplicitGraph`.
16. **Evaluasi All-Pairs Berarah (`EvaluateAllPairs`):** Seluruh `1.039.380` pasangan `(i, j)` dievaluasi terpisah per arah di `pairs.EvaluateAllPairs`.
17. **Audit Bitmap Kunjungan (`Visited`):** Array kata `uint64` `1020 × 1020` bit memverifikasi `missing_pairs = 0` dan `self_pairs = 0` di `pairs.EvaluateAllPairs`.
18. **Kontrol Negatif Lubang (*Hole Control*):** Penghapusan satu pasangan `(holeI, holeJ)` menguji deteksi `missing_pairs = 1` di `selftest_test.go`.
19. **Uji Sensitivitas Atribut Pasangan:** Perturbasi atribut entitas mengubah `ScoreSum` di `pairs.EvaluateAllPairs` dan diuji di `selftest_test.go`.
20. **Pra-Alokasi Buffer Worker (`WorkerScratch`):** Seluruh slice dan bitmap dialokasikan sekali per worker di `pairs.NewWorkerScratch` sehingga `loop_allocs == 0`.
21. **PRNG `SplitMix64` → `xoshiro256++`:** Generator independen per skenario di `rng.NewXoshiro256pp` menghindari kontensi antar-goroutine.
22. **Derau Pasangan Deterministik Berbasis Hash (`PairNoise`):** Pengacakan deterministik fungsi `(i, j, scenario)` menjamin reproduksibilitas lintas urutan worker di `rng.PairNoise`.
23. **Pencegahan Kontraksi FMA `arm64` (`MulNoFMA`):** Anotasi `//go:noinline` pada `rng.MulNoFMA` mencegah penyatuan `FMADDD` lintas build.
24. **Hash Streaming FNV-1a 64-Bit (`FNV1a`):** Konsistensi byte CSV dan SVG diverifikasi dengan basis offset dan prima standar di `rng.NewFNV1a`.
25. **Pemformatan CSV Deterministik (`FormatScenarioRow`):** Konversi angka memakai `strconv` presisi tetap tanpa ketergantungan lokal di `output.FormatScenarioRow`.
26. **Paralelisme Goroutine Statis (`RunParallel`):** Pembagian rentang skenario deterministik dan penggabungan berurut indeks di `model.RunParallel` menjamin paritas `1/2/4/8` worker.
27. **Common Random Numbers (CRN):** Sel faktorial `id / 9` berbagi `CRNSeed` yang sama lintas sembilan kebijakan di `scenarios.DecodeScenario`.
28. **Uji Statistik Berpasangan & Lantai SE (`EvaluateHypotheses`):** Pengujian arah dan ambang trade-off memakai galat baku minimal `1e-6` dan ambang `3 SE` di `stats.EvaluateHypotheses`.
29. **Deteksi Klaim Hampa (*Anti-Vacuous Audit*):** Flag `hampa` dipicu otomatis jika `|t| > 1000` atau `|d| > 50` di `stats.EvaluateHypotheses`.
30. **Interaksi Kebijakan Non-Aditif (`EvaluateInteraction`):** Pengukuran `InteractionGap = Combined - (POL_1 + POL_2)` di `stats.EvaluateInteraction`.
31. **Kontrol Negatif Plasebo (`EvaluatePlacebo`):** Jalur label-nol memakai aliran PRNG identik bit demi bit dengan kontrol di `stats.EvaluatePlacebo`.
32. **Trade-off Rotasi Mentoring (`POL_2`):** Pembatasan beban per tick menurunkan `mentor_load_peak_unit` sekaligus menaikkan `underqualified_wait_tick` di `mentoring.ProgressSkillsAndMentoring` dan `seats.AssignApprenticesToSeats`.
33. **Trade-off Reservasi & Ketidakhadiran (`POL_5`):** Pra-pencocokan mempercepat penerimaan (`placement_wait_tick` turun) namun meningkatkan `no_show_idle_mentor_hour_unit` di `seats.AssignApprenticesToSeats` dan `mentoring.ProgressSkillsAndMentoring`.
34. **Trade-off Ekspansi Agraris Musiman (`POL_4`):** Penambahan kursi dan jam mentor klaster `0` memangkas `farm_wait_tick` namun meningkatkan `offseason_idle_mentor_hour_unit` di luar musim panen.
35. **Evaluasi Kriteria Algoritmik (`EvaluateCriteria`):** Pemetaan nilai terukur dan ambang SPEC ke status sah dilakukan terprogram di `stats.EvaluateCriteria` tanpa string tetap.

---

## 10. Kesimpulan dan Batasan

- **Kesimpulan:** Simulasi federasi magang sintetis `Bottega` skala `11e15` (`97.200` skenario, `1.039.380` pasangan berarah/skenario) berjalan deterministik dalam `~120` detik (`8` worker Go), memenuhi `15/15` kriteria dengan `0` residu neraca dan `0` alokasi hot-loop.
- **Batasan:** Semua parameter, distribusi, dan ambang merupakan asumsi sintetis; hasil tidak merepresentasikan pasar kerja nyata dan tidak dikalibrasi terhadap data empiris.

---

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: [`SPEC.md`](../../projects/go/day020a_bottega_go/SPEC.md) (`spec_lock_hash = 9fcf7857191f1472f7bacfab8555196e6285965727fc3f8d8cf744da6d5e5add`)
- Hasil biner & audit: [`results.json`](../../outputs/day020a/results.json) (`det_csv_fnv1a = fd32da2aed4859c5`, `run1_hash = fd32da2aed4859c5`)
- Arsip skenario: [`scenarios_all.csv.gz`](../../outputs/day020a/scenarios_all.csv.gz) (`3,6 MB`, `97.200` baris)
- Arsip SVG: [`svgs_all.tar.gz`](../../outputs/day020a/svgs_all.tar.gz) (`483 KB`, `6.555` SVG, `6` tipe)
- Trace sentinel: [`trace_sentinel_020a.csv.gz`](../../outputs/day020a/traces/trace_sentinel_020a.csv.gz) (`293 KB`, `23.040` rekaman)
