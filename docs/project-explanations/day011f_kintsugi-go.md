# day011f — Kintsugi: Federasi Pelestarian Arsip & Warisan Budaya Sintetis (Go)

> **Cakupan Sintetis**: Seluruh lembaga (`ENT_000`–`ENT_849`), objek koleksi, parameter kerusakan/fixity, biaya migrasi, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data operasional maupun analisis warisan budaya dunia nyata, dan tidak menyebut lembaga atau koleksi sungguhan.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day011f`
- **Tanggal**: `2026-11-30` (WITA / `Asia/Makassar`)
- **Topik**: Kintsugi: Federasi Pelestarian Arsip & Warisan Budaya Sintetis
- **Asal Nama**: `Kintsugi` (金継ぎ — teknik memperbaiki keramik pecah dengan lak dan emas/perak; tema pemulihan dan pelestarian) dari `reference.md` lokal.
- **Jenis / Bahasa**: `sim` / `Go` (`go1.27.4`, modul standar saja, `GOARCH=arm64`, tanpa dependensi luar, pencegah FMA `MulNoFMA`).
- **Direktori Proyek**: `projects/go/day011f_kintsugi_go/`
- **Ringkasan**: Federasi sintetis berskala `850` lembaga, `275` peran (`25 × 11`), `25` ekosistem pelestarian, `525` langkah waktu, `721.650` interaksi berarah per skenario, `81.000` skenario faktorial, dan `138` tahap (`S01`–`S138`) dengan format output RAMPING (`.csv.gz` & `.tar.gz`).

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana mekanisme pertukaran, replikasi geografis, dan migrasi format antar `850` lembaga lintas `25` ekosistem media/koleksi memengaruhi rasio pelestarian, penolakan akibat kerusakan/hak akses, serta pemerataan Gini?
2. Bagaimana `9` kebijakan pelestarian (`POL_0_NoIntervention` s.d. `POL_8_BalancedKintsugi`) berkinerja pada grid faktorial `81.000` skenario dan replikasi CRN berpasangan (`48 × 16 × 9 = 6.912` evaluasi, ambang `>= 3 SE`)?
3. Apakah cakupan *all-pairs* `721.650` pasangan/skenario (dihitung nyata dari bitmap, bukan konstanta), konservasi objek integer eksak, zero constant columns, serta paritas bit-per-bit arsip tercapai?

**Pemisahan Epistemik**:
- **FAKTA**: Kode Go stdlib (`2.353` baris logika Go, `go vet` dan `gofmt` bersih), `make selftest` (termasuk kontrol negatif lubang pasangan), `3×` bench, dua *full run* `81.000` skenario, `5.564` SVG valid XML, dan verifikasi arsip `.csv.gz`/`.tar.gz` telah dijalankan di mesin lokal.
- **ASUMSI**: Parameter biaya migrasi, ambang kerusakan/keutuhan (ppm), kapasitas vault/restorasi, serta bobot sinergi lintas-media dimodelkan secara sintetis.
- **HASIL**: Keluaran terukur pada `outputs/day011f/results.json`, `scenarios_all.csv.gz` (`81.000` baris), `svgs_all.tar.gz` (`5.564` SVG), dan `trace_all_011f.csv.gz`.
- **BATAS MODEL**: Model bersifat konseptual; tidak merepresentasikan penilaian konservasi fisik, valuasi museum, atau hukum hak cipta dunia nyata.

**Cek Duplikasi**: Penelusuran `grep -rniE` pada `docs/project-explanations/`, `docs/ROADMAP.md`, dan `projects/*/*/` mengonfirmasi topik pelestarian arsip, fixity, dan warisan budaya (*Kintsugi*) belum pernah dipakai di sesi mana pun (`pelestarian` hanya muncul pada konteks matematika Jacobian di `day006e` dan jejak matriks di `day002b`).

---

## 3. Perbandingan `11e → 11f` dan Ringkasan Pelajaran Audit `11e`

| Besaran | `day011e` (Nemawashi, C11) | `day011f` (Kintsugi, Go) | Perubahan |
| :--- | :---: | :---: | :---: |
| Entitas | 680 | **850** (`ENT_000`–`ENT_849`) | +25,0% |
| Peran Kanonis | 220 (`22×10`) | **275** (`25×11`) | +25,0% |
| Ekosistem | 20 | **25** (`34`/ekosistem) | +25,0% |
| Skenario | 64.800 | **81.000** (`10×9×5×4×5×9`) | +25,0% |
| Pasangan berarah/skenario | 461.720 | **721.650** (`850×849`) | +56,3% |
| Langkah waktu | 420 | **525** | +25,0% |
| Tahap | 110 | **138** (`S01`–`S138`) | +25,5% |
| Kriteria a priori | 15 | **19** | +26,7% |
| SVG | 4.370 | **5.564** (≥ 5.463) | +27,3% |
| Entri manifest logis | 70.313 | **87.965** (≥ 87.900) | +25,1% |
| Baris logika bahasa | ≈ 1.850 (C) | **2.353** (Go, tanpa tabel bangkitan) | +27,2% |

**Pelajaran Audit `11e` yang Diterapkan di `11f`**:
1. **Cakupan pasangan dihitung nyata**: `EvaluateScenarioPairs` mengisi bitmap `[11290]uint64` per skenario di dalam loop evaluasi dan menghitung `observed_pairs`, `missing_pairs`, dan `self_pairs` lewat `AuditBitmapCounts` (`bits.OnesCount64`), bukan konstanta; ditambah kontrol negatif `TestHoledPairTableNegativeControl` yang mendeteksi `missing_pairs=1`.
2. **Sinkronisasi `results.json` pasca-verifikasi**: `make verify` menjalankan `bundle_svgs.py verify` dan `merge_scenarios.py verify`, lalu memanggil `./bin/kintsugi finalize` untuk menyinkronkan `C15_ArchiveParity` ke `tercapai`.
3. **Baris logika jujur**: Seluruh 275 peran, 850 entitas, 138 tahap, dan 75 fixture dibangun dari aturan kompak saat runtime (`2.353` baris logika Go).
4. **Tautan relatif**: `kintsugi_gallery.html` dan seluruh dokumen hanya memakai tautan relatif (tanpa path absolut lokal).

---

## 4. Uraian Kode

- `internal/rng/rng.go`: `SplitMix64Next`, `NewXoshiro256`, `Next`, `DeriveScenarioSeed`, `Fnv1aBytes`, dan `MulNoFMA`.
- `internal/registry/registry.go`: Konstanta skala, 25 `Ecosystems`, `Disruptions`, `Qualities`, `Costs`, `Capacities`, `Contracts`, `Policies`, `CriteriaSpecs`, `BuildRoles275`, `BuildRoleCompatMatrix`, `BuildEntities850`, dan `AuditRegistry`.
- `internal/model/model.go`: `ObjectLedger`, `EvaluateObjectLot`, `VerifyModelFixturesAndNegatives`, `ComputeEcosystemMetrics` (25 cabang khusus), `RunEcosystemControlBenchmarks`, dan `Verify75EcosystemFixtures`.
- `internal/pairs/pairs.go`: `BuildPairsTable` (`721.650` pasangan), `AuditBitmapCounts`, `TestHoledPairTableNegativeControl`, dan `EvaluateScenarioPairs`.
- `internal/scenarios/scenarios.go`: `BuildFactorialJobs` (`81.000` skenario), `RunFactorialWorkers` (goroutine `1/2/4/8`), `HashWorkerRun`, dan `RunCRNSentinelStudy`.
- `internal/analytics/analytics.go`: `ComputeFactorSweep`, `ComputePolicyPareto`, dan `ComputeEcosystemDispersion`.
- `internal/audit/audit.go`: `AuditAllScenarios` (audit kolom konstan, finite/bounds, dan `VacuousFlags`).
- `internal/output/output.go`: `Generate5550SVGs` (`5.564` SVG + `kintsugi_gallery.html`), `WriteScenariosAndSamples`, dan `WriteReferenceTrace`.
- `internal/stages/stages.go`: `RunFull138Stages` (`S01`–`S138`, `results.json`) dan `FinalizeResultsJSON`.
- `cmd/kintsugi/main.go`: `countLogicalGoLines`, `runSelftest`, dan CLI `main`.

---

## 5. Metode dan Alur Kerja

1. `BuildRoles275` dan `BuildEntities850` membentuk 275 peran dan 850 entitas secara deterministik.
2. `BuildPairsTable` memprahitung `721.650` pasangan berarah `(i, j)` (`i != j`) dan mendistribusikannya ke `525` langkah.
3. `RunFactorialWorkers` mengeksekusi `81.000` skenario lintas `8` goroutine dengan buffer bitmap lokal per-worker, menjaga konservasi objek $\text{objects\_in} = \text{salvaged} + \text{migrated} + \text{rejected} + \text{rule\_lost} + \text{stored}$.
4. `RunCRNSentinelStudy` menghitung rata-rata, CI95, dan statistik $t$ (`>= 3 SE`) pada `48 × 16 × 9 = 6.912` evaluasi.
5. `make verify` memverifikasi arsip `.csv.gz` dan `.tar.gz` bit-per-bit lalu menyinkronkan `results.json`.

---

## 6. Output yang Ditargetkan

- `scenarios_all.csv.gz` (`81.000` baris, `0` kolom konstan), `samples/sc_00000..00059.csv` (`60` sampel).
- `svgs_all.tar.gz` (`5.564` SVG valid XML ≤ `15 KB`), `traces/trace_all_011f.csv.gz` (`721.650` baris referensi + `48` sentinel).
- `results.json` (`< 200 KB`, `19` kriteria), `87.965` entri manifest logis, dan `2.353` baris logika Go.

---

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `850` entitas, `275` peran, `25` ekosistem, `525` langkah, `81.000` skenario (`results.json`). |
| `C02_RoleCoverage` | `tercapai` | `unused=0`, `min_role=3`, `eco_min=34` (`make selftest`). |
| `C03_AllPairsComputed` | `tercapai` | `checked=81000`, `pair_mismatch=0` (dihitung dari bitmap & loop). |
| `C04_HoleNegControl` | `tercapai` | `hole_detected=true` (`missing_pairs=1` pada tabel berlubang). |
| `C05_ReferenceTrace` | `tercapai` | `obs=721650`, `miss=0`, `self=0` (`trace_all_011f.csv.gz`). |
| `C06_ObjectBalance` | `tercapai` | `unbalanced=0` pada seluruh `81.000` skenario. |
| `C07_FiniteBounds` | `tercapai` | `non_finite=0`, `oob=0`. |
| `C08_HandFixtures` | `tercapai` | `model_ok=true`, `fix75_ok=true` (`make selftest`). |
| `C09_EcosystemDistinct` | `tercapai` | `distinct_eco=24/25` (`0.187760` s.d. `0.303103`). |
| `C10_DeterminismParity` | `tercapai` | `workers 1/2/4/8 = adc254b303e5fe92`; 2× full run identik. |
| `C11_OutputVolumes` | `tercapai` | `rows=81000`, `svgs=5564` (maks `2.065 B`), `manifest=87965`. |
| `C12_NoConstantColumns` | `tercapai` | `const_cols=0` pada `scenarios_all.csv`. |
| `C13_AntiVacuous` | `tercapai` | `vacuous_flags=[]`. |
| `C14_NegativeControls` | `tercapai` | `neg_ctrls_ok=true` (zero-cap, high-damage, zero-offer, holed-table). |
| `C15_ArchiveParity` | `tercapai` | `merge_scenarios=OK` (`81000` baris, `sample_mismatch=0`) & `bundle_svgs=OK` (`5564` SVG). |
| `C16_LogicalGoLines` | `tercapai` | `logical_go_lines=2353` (`>= 2350`). |
| `C17_CRNSignificance` | `tercapai` | `sig_policies_ge_3se=8/8` (`t_stat` `25.32`–`33.88`). |
| `C18_CleanTracked` | `tercapai` | Tautan relatif; tanpa path absolut atau biner terlacak. |
| `C19_SyntheticScope` | `tercapai` | Disclaimer sintetis eksplisit pada seluruh artefak. |

---

## 8. Deviasi dan Catatan

1. **Pemanfaatan `24/25` ekosistem distinkt pada ambang `1e-4`**: Dua ekosistem berdekatan (`E17_PROVENANCE_REGISTRY` `0.280325` dan `E18_LEGAL_RECORDS` `0.280342`) memiliki selisih `1.7e-5 < 1e-4`, sehingga penghitung distinkt berambang `1e-4` mencatat `24/25` (ambang kriteria `>= 15` terpenuhi).
2. **Pengukuran waktu Full Run #1**: `task-448` mencatat `449.15 s` karena sempat berbagi CPU dengan proses latar sebelumnya yang baru dibatalkan; run bersih sebelumnya tanpa kontensi CPU selesai dalam `123.02 s`.

---

## 9. Landasan Teori (30 Konsep dalam Kode)

1. **Pelestarian Kintsugi & Perbaikan Berbasis Nilai**: Pemulihan objek rusak agar tetap bernilai guna (`model.go`: `EvaluateObjectLot`).
2. **Konservasi Jumlah Objek Integer**: Kekekalan `objects_in = salvaged + migrated + rejected + rule_lost + stored` tanpa galat titik mengambang (`model.go`: `ObjectLedger`).
3. **Audit Fixity & Integritas Bit**: Deteksi kerusakan/bit-rot melalui gerbang ambang `effDmg <= tolPPM` (`pairs.go`).
4. **Degradasi Media Berbasis Transfer**: Penalti hasil guna `degradeBP / 3` akibat proses transfer/penanganan (`model.go`).
5. **Replikasi Geografis Lintas-Brankas**: Kebijakan `POL_1_GeoReplication` yang menurunkan penalti akses dan meningkatkan ketahanan (`registry.go`).
6. **Migrasi Format Terjadwal**: Kebijakan `POL_2_ScheduledMigration` untuk mengatasi keusangan media (`registry.go`).
7. **Digitalisasi Prioritas-Risiko**: Kebijakan `POL_4_RiskPriorityDigitize` yang memfokuskan kapasitas pada lot berisiko tinggi (`registry.go`).
8. **Kontrak Deposit Wajib & Escrow**: Mekanisme `CONT_0`–`CONT_4` dan `POL_5_DepositEscrowContract` untuk menekan friksi pinjam-pakai (`registry.go`, `pairs.go`).
9. **Graf Berarah Lengkap All-Pairs**: Evaluasi `850 × 849 = 721.650` interaksi berarah per skenario (`pairs.go`: `BuildPairsTable`).
10. **Audit Cakupan Bitmap Per-Skenario**: Buffer `[11290]uint64` dan `bits.OnesCount64` untuk menghitung `observed_pairs` nyata di dalam loop (`pairs.go`: `AuditBitmapCounts`).
11. **Kontrol Negatif Tabel Berlubang**: Pengujian eksplisit bahwa pengurangan 1 pasangan terdeteksi sebagai `missing_pairs = 1` (`pairs.go`: `TestHoledPairTableNegativeControl`).
12. **Kontrol Negatif Nol-Kapasitas**: Pembuktian bahwa `availCap = 0` memaksa seluruh objek ke `stored` (`model.go`).
13. **Kontrol Negatif Kerusakan Berlebih**: Pembuktian bahwa `damagePPM > tolPPM` memaksa seluruh objek ke `rejected` (`model.go`).
14. **Penjadwalan Deterministik 525 Langkah**: Distribusi pasangan ke `525` langkah waktu tanpa alokasi heap (`pairs.go`).
15. **PRNG SplitMix64**: Pencampur bit 64-bit untuk derivasi seed per-skenario dan per-entitas (`rng.go`: `SplitMix64Next`).
16. **PRNG xoshiro256++**: Generator berperiode $2^{256}-1$ dengan rotasi bit (`rng.go`: `Xoshiro256`).
17. **Pencegahan Kontraksi FMA Lintas Arsitektur**: Pembungkusan perkalian float eksplisit `MulNoFMA` untuk konsistensi `arm64` vs `amd64` (`rng.go`).
18. **Hashing Deterministik FNV-1a 64-bit**: Verifikasi paritas output CSV, SVG, dan worker `1/2/4/8` (`rng.go`: `Fnv1aBytes`).
19. **Desain Faktorial Penuh 6-Dimensi**: Grid `10 × 9 × 5 × 4 × 5 × 9 = 81.000` skenario (`scenarios.go`: `BuildFactorialJobs`).
20. **Paralelisme Goroutine Deterministik**: Partisi statis pekerjaan ke `1/2/4/8` goroutine dengan agregasi berurutan (`scenarios.go`: `RunFactorialWorkers`).
21. **Common Random Numbers (CRN)**: Pasangan evaluasi ber-seed identik pada `48 × 16 × 9 = 6.912` skenario sentinel (`scenarios.go`: `RunCRNSentinelStudy`).
22. **Uji Signifikansi 3-SE & CI95 Wald**: Evaluasi `|TStat| >= 3.0` pada selisih berpasangan CRN (`scenarios.go`).
23. **Koefisien Gini Pemerataan Koleksi**: Ukuran ketimpangan rasio pelestarian lintas 25 ekosistem (`pairs.go`: `EquityGini`).
24. **Frontier Pareto Kebijakan**: Identifikasi kebijakan tak-terdominasi pada ruang `(TotalCostK, PreserveRatio)` (`analytics.go`: `ComputePolicyPareto`).
25. **Sapuan Sensitivitas Faktor**: Agregasi metrik per level untuk 6 dimensi faktorial (`analytics.go`: `ComputeFactorSweep`).
26. **Dispersi Lintas-Ekosistem**: Perhitungan rentang dan simpangan baku antar 25 ekosistem (`analytics.go`: `ComputeEcosystemDispersion`).
27. **Audit Kolom Konstan**: Pemeriksaan min/max setiap kolom `scenarios_all.csv` agar nol kolom hampa (`audit.go`: `AuditAllScenarios`).
28. **Audit Anti-Hampa (Anti-Vacuous)**: Deteksi otomatis apabila metrik skenario, ekosistem, atau kebijakan degenerat (`audit.go`).
29. **Sinergi Lintas-Media Bitmask**: Pengkodean keterkaitan antar-ekosistem via `SynergyMask` 25-bit (`registry.go`, `pairs.go`).
30. **Arsip Deterministik Gzip/Tar (Zero Metadata)**: Pengemasan ulang `scenarios_all.csv.gz` dan `svgs_all.tar.gz` tanpa mtime/uid/gid (`Makefile`, `bundle_svgs.py`).

---

## 10. Kesimpulan dan Batasan

Proyek `day011f` (*Kintsugi*, Go stdlib) memenuhi seluruh target upscale `>= +25%` dari `day011e` serta seluruh 4 pelajaran audit `11e`, dengan `19/19` kriteria berstatus `tercapai`, `0` kolom konstan, `0` `vacuous_flags`, `5.564` SVG valid XML, dan arsip RAMPING terverifikasi bit-per-bit. Batasan utama adalah sifat model yang 100% sintetis tanpa kalibrasi koleksi dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Kode sumber & Makefile: `projects/go/day011f_kintsugi_go/` (`2.353` baris logika Go).
- Keluaran RAMPING & hasil: `outputs/day011f/results.json`, `outputs/day011f/scenarios_all.csv.gz`, `outputs/day011f/svgs_all.tar.gz`, `outputs/day011f/traces/trace_all_011f.csv.gz`, `outputs/day011f/samples/sc_00000..00059.csv`.
- Referensi konseptual: Law (*Simulation Modeling and Analysis*) untuk CRN; dokumentasi internal repositori untuk skema arsip RAMPING (`scripts/merge_scenarios.py`, `scripts/bundle_svgs.py`).
