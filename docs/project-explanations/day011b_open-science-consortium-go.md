# Hari 011b — Atlas Konsorsium Sains Terbuka Nawasagara (Go, 64 Tahap)

**Implementasi Go murni (standard library saja, `go 1.22+`)**:
- Proyek Go: [proyek Go](../../projects/go/day011b_open_science_consortium_go/README.md) & [spesifikasi 104 peran](../../projects/go/day011b_open_science_consortium_go/SPEC.md)
- Keluaran kanonis: [results.json](../../outputs/day011b/results.json), [galeri SVG](../../outputs/day011b/atlas_index.html), [manifest 30.720 skenario](../../outputs/day011b/large_s48_all_30720.csv)

> **Catatan Ruang Lingkup**: Seluruh aktor, data, benchmark, ekosistem riset, dan hasil dalam proyek ini bersifat **100% sintetis** untuk simulasi konsorsium sains terbuka. Proyek ini tidak membuat klaim tentang mutu riset atau performa disiplin nyata.

---

## 1. Identitas dan Ringkasan Proyek

**FAKTA**:
- **ID Progress**: `day011b` (`day: 11`, `session: "b"`, `topic_no: null`, `type: "sim"`, `language: "go"`).
- **Tanggal**: `2026-11-30` (Asia/Makassar / WITA).
- **Bahasa & Toolchain**: Go murni (`go1.27.4 darwin/arm64`, standard library saja).
- **Skala Upscale dari `day011a` (semua ≥ +25%)**: `336` entitas (`+31,25%`), `104` peran kanonis (`13` keluarga × `8` peran, `+33,33%`), `9` ekosistem riset sintetis (`+28,57%`), `192` langkah waktu, `112.560` interaksi berarah *all-pairs* per skenario (`+72,43%`), dan `30.720` skenario faktorial (`+50,00%`).

---

## 2. Masalah dan Tujuan

**Pertanyaan Utama**: Bagaimana rezim noise bukti, distribusi pendanaan, beban reviewer, kebijakan akses data, anggaran replikasi, dan insentif koordinasi memengaruhi kalibrasi prediksi, cakupan observasi, tingkat replikasi, deteksi kebocoran benchmark, waktu menuju konsensus, dan laju false positive di sembilan ekosistem riset sintetis?

**Tujuan**:
1. Memodelkan **9 ekosistem riset sintetis** (`Climate Systems`, `Ocean & Cryosphere`, `Biodiversity Methods`, `Agriculture Trials`, `Public Health Models`, `Energy Systems`, `Materials Science`, `AI & Computing`, `Disaster Resilience`) dengan benchmark dan keluaran terpisah.
2. Membangun katalog **104 peran kanonis** (`13 × 8`) dan **336 entitas** (`38×3 + 37×6`) dengan setiap peran dipakai minimal 3 entitas.
3. Memproses seluruh **112.560 interaksi berarah** (`336 × 335`, `missing_pairs = 0`, `self_pairs = 0`) di dalam loop `192` langkah pada setiap skenario dengan pembaruan state nyata dan nol alokasi heap di loop panas.
4. Mengeksekusi `30.720` skenario secara deterministik lintas worker `1/2/4/8` dan 2× full run.

---

## 3. Apa yang Dikerjakan Proyek

Simulator memuat katalog `104` peran, `336` entitas, matriks kompatibilitas peran `104 × 104` yang diprahitung, serta grid `30.720` skenario (`8 × 5 × 4 × 4 × 4 × 3 × 4`). Pada tiap skenario, simulator menjalankan `192` langkah waktu untuk memodelkan pembentukan klaim sintetis dengan kebenaran tersembunyi, kualitas metode, noise/bias pengukuran, antrean peer review, replikasi, koreksi, pembaruan keyakinan berbatas, serta seluruh `112.560` interaksi berarah. Hasilnya ditulis ke `30.720` CSV skenario, `9` berkas benchmark ekosistem terpisah, `33` trace, `2.065` SVG, galeri HTML statis, dan `results.json`.

---

## 4. Uraian Kode (Paket & Fungsi Utama)

| Paket / Berkas | Fungsi / Tipe Utama | Tanggung Jawab |
| :--- | :--- | :--- |
| `internal/config/config.go` | `Ecosystems`, `Challenges`, konstanta skala | Mendefinisikan `336` entitas, `104` peran, `9` ekosistem, `192` langkah, `112.560` pasangan, dan `30.720` skenario. |
| `internal/catalog/` | `BuildRoleCatalog104()`, `BuildEntityCatalog336()`, `CanonicalFamilyCharters` | Katalog eksplisit 104 peran, 336 entitas dengan tag disiplin/unit lab, dan 13 piagam keluarga peran. |
| `internal/registry/registry.go` | `BuildCanonicalRegistry()`, `Validate()` | Registry kanonis, distribusi `38×3 + 37×6`, dan prakomputasi `CompatMatrix [104][104]`. |
| `internal/rng/rng.go` | `SplitMix64`, `Fnv1aStr()`, `FpMul()`, `FpDiv()`, `FpClamp()` | PRNG deterministik, hashing FNV-1a 64-bit, dan aritmetika *fixed-point* `FpScale = 10000`. |
| `internal/interaction/` | `PairBitmap`, `FastAudit()`, `ApplyInteraction()`, `FamilyRulesTable` | Bitmap `14,1 KB`, aturan `13 × 13`, protokol 6 tipe event, dan pembaruan state penerima tanpa alokasi loop panas. |
| `internal/protocol/protocol.go` | `EncodeEvent()`, `VerifyPacket()` | Enkode paket bukti universal dan verifikasi checksum FNV-1a. |
| `internal/sim/sim.go` | `SimulateScenario()`, `SimScratch` | Mesin simulasi `192` langkah, partisi `112.560` pasangan, klaim, review, replikasi, dan 9 metrik ekosistem. |
| `internal/benchmark/benchmark.go` | `ComputeEcosystemBenchmarks()`, `RunEcosystemFixtures()` | Ringkasan statistik dan fixture kontrol khusus untuk 9 ekosistem. |
| `internal/ecosystems/` | `EvaluateClimateSystems()`..`EvaluateDisasterResilience()`, `ComputeEcoTransferMatrix()` | Evaluator domain per ekosistem, matriks transfer lintas ekosistem, dan kepatuhan profil target. |
| `internal/evidence/`, `internal/peerreview/`, `internal/replication/`, `internal/integrity/` | `UpdateBeliefBounded()`, `SummarizeReviewLoads()`, `SummarizeReplicationBudgets()`, `AuditConsortiumIntegrity()` | Pembaruan keyakinan berbatas, antrean review, efisiensi anggaran replikasi, dan audit integritas. |
| `internal/funding/`, `internal/consensus/`, `internal/rolematrix/` | `ComputeJainIndex()`, `SummarizeCoordConsensus()`, `BuildFamilyEcoMatrix()` | Indeks keadilan pendanaan Jain, konvergensi konsensus, dan matriks `13 × 9` keluarga peran. |
| `internal/scenario/`, `internal/crn/` | `BuildFactorialJobs()`, `RunFactorial()`, `RunCrnEnsemble()`, `AnalyzeCrnContrasts()` | Eksekusi worker pool partisi tetap (`1/2/4/8`), 32 sentinel, dan ensemble CRN `32 × 64 × 4`. |
| `internal/audit/` | `AuditOutputDirectory()`, `VerifyScenarioInvariants()` | Audit pasca-run terhadap CSV, XML SVG, tautan galeri, berkas kosong, dan invarian 30.720 skenario. |
| `internal/svg/`, `internal/ioctx/`, `internal/stages/`, `cmd/consortium/` | `RenderBarSVG()`, `RunContext`, `RunStagesAD()`, `RunStagesEG()`, `main()` | Generator SVG (`<= 15 KB`), orkestrasi `S01`–`S64`, dan CLI (`selftest`, `lines`, `workers`, `run`, `bench`). |

---

## 5. Metode dan Alur Kerja

1. **Fondasi & Selftest (`S01`–`S08`)**: Validasi `104` peran (semua terpakai), `336` entitas, `9` ekosistem, dan kontrol nol-noise (`CH0_ZERO_NOISE_CTRL` + `N0_IDEAL`).
2. **Kebenaran Sintetis, Bukti, & All-Pairs (`S09`–`S38`)**: Evaluasi 9 fixture ekosistem, pembaruan keyakinan berbatas `[0, 10000]`, serta audit `112.560` pasangan berarah per skenario (`traces/ref_all_pairs_112560.csv`).
3. **Grid `30.720` Skenario & Ekosistem Terpisah (`S39`–`S48`)**: Eksekusi paralel partisi tetap dengan `SimScratch` pakai-ulang, menghasilkan `30.720` CSV skenario dan `ecosystems/e0_benchmark.csv`..`e8_benchmark.csv`.
4. **Ensemble CRN, Atlas SVG, & Audit (`S49`–`S64`)**: Ensemble `32 × 64 × 4 = 8.192` evaluasi CRN, `2.065` SVG valid XML, galeri `atlas_index.html`, paritas `1/2/4/8` worker, dan verifikasi `vacuous_flags = []`.

---

## 6. Output yang Ditargetkan & Hasil

**HASIL** ([results.json](../../outputs/day011b/results.json)):
- **Baris Go Efektif**: `4.504` baris (`4.500–7.000`).
- **Keluaran Total**: `32.902` berkas (`30.835` CSV senilai `27.497.841` byte + `2.065` SVG senilai `5.897.798` byte, `max_svg_bytes = 5.752 <= 15.360` + `atlas_index.html` + `results.json`).
- **All-Pairs Audit**: `0` kegagalan dari `30.720` skenario (`expected_pairs=112560`, `observed_pairs=112560`, `missing_pairs=0`, `self_pairs=0`).
- **Determinisme & Paritas**: `worker_parity_hex = 3cb7ecb21c3bb7f1` (identik `workers 1/2/4/8`); `det_csv_fnv1a = 493d540fd099f82c`, `det_svg_fnv1a = 0069f310ac1ab204`.
- **Benchmark 9 Ekosistem ([s46_ecosystems_summary_9.csv](../../outputs/day011b/s46_ecosystems_summary_9.csv))**:
  - `E0_CLIMATE_SYSTEMS` (`calib_error`): mean `0,1458` (`non_constant = true`)
  - `E1_OCEAN_CRYOSPHERE` (`obs_coverage`): mean `0,8693` (`non_constant = true`)
  - `E2_BIODIVERSITY_METHODS` (`detect_recall`): mean `0,7905` (`non_constant = true`)
  - `E3_AGRICULTURE_TRIALS` (`trial_repro_rate`): mean `0,6951` (`non_constant = true`)
  - `E4_PUBLIC_HEALTH_MODELS` (`param_est_error`): mean `0,1677` (`non_constant = true`)
  - `E5_ENERGY_SYSTEMS` (`model_repro_rate`): mean `0,6450` (`non_constant = true`)
  - `E6_MATERIALS_SCIENCE` (`prop_repl_rate`): mean `0,7600` (`non_constant = true`)
  - `E7_AI_COMPUTING` (`leakage_detect_rate`): mean `0,7253` (`non_constant = true`)
  - `E8_DISASTER_RESILIENCE` (`consensus_step`): mean `56,2003` (`non_constant = true`)
- **Kontras CRN ([s52_crn_global_contrasts.csv](../../outputs/day011b/s52_crn_global_contrasts.csv))**: Kebijakan akses data terbuka (`DP1_EMBARGOED`, `DP2_FAIR_OPEN`, `DP3_LIVE_STREAM`) meningkatkan keterulangan rata-rata `+0,6358` (`CI95 [0,6157, 0,6559]`), mempercepat konsensus (`-99,91` hingga `-105,55` langkah), dan menaikkan transfer pengetahuan lintas ekosistem (`+0,0800` hingga `+0,2400`) dibanding `DP0_CLOSED`.

---

## 7. Status Pencapaian (`c1`–`c12`)

| Kriteria | Status | Bukti |
| :--- | :---: | :--- |
| `c1` 336 entitas, 104 peran, 9 ekosistem, 192 langkah | `tercapai` | `s03_role_catalog_104.csv`, `s04_entities_336.csv`, `s05_ecosystems_map_9.csv` |
| `c2` Semua peran dipakai & jobdesk unik | `tercapai` | `s07_role_fixture.csv`, `TestRegistryAndEntities` |
| `c3` 112.560 interaksi berarah/skenario | `tercapai` | `all_pairs_failures = 0`, `traces/ref_all_pairs_112560.csv` |
| `c4` Event/payload sah & aturan peran | `tercapai` | `TestEvidenceProtocolAndCrn`, `s38` trace |
| `c5` State berhingga & dalam rentang | `tercapai` | `VerifyScenarioInvariants` (`BoundsViolations = 0`) |
| `c6` Fixture hitung tangan cocok | `tercapai` | `s46_hand_computed_fixtures.csv`, `s09_ecosystem_fixtures_9.csv` |
| `c7` Benchmark 9 ekosistem berbeda & non-konstan | `tercapai` | `non_constant = true` untuk `E0`–`E8` di `s46_ecosystems_summary_9.csv` |
| `c8` Deterministik 2× full run & worker `1/2/4/8` | `tercapai` | `worker_parity_hex = 3cb7ecb21c3bb7f1`, `det_csv_fnv1a = 493d540fd099f82c` |
| `c9` `>= 30.720` CSV, `>= 2.048` SVG `<= 15 KB`, `>= 32.800` berkas | `tercapai` | `30.835` CSV, `2.065` SVG (`max 5.752 B`), `32.902` berkas, `0` tautan rusak |
| `c10` `vacuous_flags` kosong | `tercapai` | `vacuous_flags = []` di `results.json` |
| `c11` Klaim dibatasi pada model sintetis | `tercapai` | Catatan ruang lingkup di `SPEC.md`, `README.md`, dan dokumen ini |
| `c12` Test, race, vet, selftest, & docs lulus | `tercapai` | `go vet`, `go test ./...`, `go test -race ./...`, `selftest`, `check_docs.py` |

---

## 8. Hal yang Belum Tercapai / Catatan

**FAKTA**: Tidak ada kriteria gagal atau `vacuous_flags`. Seluruh uji (`go vet`, `go test ./...`, `go test -race ./...`, `selftest`, 2× full run, dan 3× benchmark) lulus tanpa error.

---

## 9. Landasan Teori (16 Konsep dalam Kode)

1. **Registry Peran & Batas Kewenangan (`13 × 8 = 104`)** — `BuildRoleCatalog104()` di `internal/catalog/roles_catalog.go`.
2. **Jobdesk Spesifik Entitas (`336` Entitas)** — `BuildEntityCatalog336()` di `internal/catalog/catalog.go` & `registry.go`.
3. **Interaksi Berarah All-Pairs ($K_{336}$, `112.560` Pasangan)** — dipartisi ke `192` langkah di `SimulateScenario()` (`internal/sim/sim.go`).
4. **Kualitas Bukti & Kebisingan Pengukuran** — `EvidenceQfp` & `noiseLevels` di `internal/sim/sim.go`.
5. **Bias & Deteksi Kebocoran Benchmark** — `FalsePositiveFp` & `E7LeakageDetectFp` di `internal/sim/sim.go`.
6. **Antrean Peer Review & Beban Penelaah** — `SummarizeReviewLoads()` & `ComputeReviewQueueDelay()` di `internal/peerreview/peerreview.go`.
7. **Replikasi Langsung/Konseptual & Efisiensi Anggaran** — `SummarizeReplicationBudgets()` di `internal/replication/replication.go`.
8. **Pembaruan Keyakinan Berbatas** — `UpdateBeliefBounded()` dengan `FpClamp(..., 0, 10000)` di `internal/evidence/evidence.go`.
9. **Konsensus Terverifikasi Lintas Ekosistem** — `SummarizeCoordConsensus()` di `internal/consensus/consensus.go`.
10. **Insentif Koordinasi & Aturan Keluarga (`13 × 13`)** — `FamilyRulesTable` di `internal/interaction/rules.go`.
11. **Pemerataan Pendanaan (Indeks Jain)** — `ComputeJainIndex()` di `internal/funding/funding.go`.
12. **Kebijakan Akses Data (Closed vs FAIR Open vs Live)** — `DataPolicyNames` & `openMult` di `internal/interaction/interaction.go`.
13. **Common Random Numbers (CRN) & CI95** — `RunCrnEnsemble()` & `AnalyzeCrnContrasts()` di `internal/crn/crn.go`.
14. **Determinisme Paralel & Nol Alokasi Loop Panas** — `SimScratch` & partisi worker tetap di `internal/scenario/scenario.go`.
15. **Benchmark Khusus 9 Ekosistem** — `EvaluateClimateSystems()`..`EvaluateDisasterResilience()` di `internal/ecosystems/ecosystems.go`.
16. **Batas Model Sintetis & Audit Invarian** — `VerifyScenarioInvariants()` & `AuditOutputDirectory()` di `internal/audit/`.

---

## 10. Kesimpulan dan Batasan

**HASIL**: `day011b` berhasil meng-upscale `day011a` di semua dimensi (≥ +25%) dalam Go murni dengan `0` kegagalan all-pairs, `0` data race, dan `vacuous_flags = []`.

**BATAS MODEL**: Seluruh klaim riset, kebenaran tersembunyi, noise, dan benchmark ekosistem adalah sintetis dan tidak mewakili disiplin ilmiah nyata.

---

## 11. Referensi dan Jejak Bukti

- Kode sumber & tes: [projects/go/day011b_open_science_consortium_go/](../../projects/go/day011b_open_science_consortium_go/README.md)
- Spesifikasi 104 peran: [SPEC.md](../../projects/go/day011b_open_science_consortium_go/SPEC.md)
- Keluaran & bukti audit: [results.json](../../outputs/day011b/results.json), [s46_ecosystems_summary_9.csv](../../outputs/day011b/s46_ecosystems_summary_9.csv), [s52_crn_global_contrasts.csv](../../outputs/day011b/s52_crn_global_contrasts.csv), [atlas_index.html](../../outputs/day011b/atlas_index.html)
