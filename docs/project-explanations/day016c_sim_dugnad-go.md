# Penjelasan Proyek `day016c` — Dugnad: Simulasi Federasi Brigade Relawan Darurat Sintetis (Go 1.22+, Konsep `S09`, Skala `11e15`)

## 1. Identitas dan Ringkasan Proyek

- **ID Progres**: `day016c` (sesi README ke-`111`, tanggal WITA `2026-12-05`).
- **Nama Proyek & Konsep**: **Dugnad** (`projects/go/day016c_dugnad_go`), konsep resmi `S09` (*Brigade relawan darurat*), jenis `sim`, bahasa `Go 1.22+` (`go1.27.4 darwin/arm64`, 0 dependensi eksternal).
- **FAKTA**: Proyek ini mensimulasikan federasi brigade relawan darurat sintetis pada skala `11e15` (`1.020` entitas, `330` peran kanonis dalam `22` keluarga, `30` ekosistem, `630` langkah, `165` tahap `S001`–`S165`, `1.039.380` pasangan berarah per skenario, dan `97.200` skenario faktorial `10×9×5×4×6×9`).
- **BATAS MODEL**: Seluruh entitas, jadwal sukarela, tingkat kelelahan, panggilan darurat, benchmark ekosistem, dan hasil bersifat **100% sintetis**; bukan sistem dispatch nyata, bukan ambang fisiologis, dan bukan panduan keselamatan dunia nyata.

## 2. Masalah dan Tujuan

- **Pertanyaan yang dijawab**: Bagaimana kebijakan dispatch lokal, ambang kelelahan/pemulihan, cadangan antarklaster, shift bergilir, tim lintas-keterampilan, antrean prioritas, dan tim terpisah memengaruhi penyelesaian tugas-panggilan, backlog akhir, waktu aktivasi, dan ketidaktersediaan relawan saat panggilan datang bersamaan di bawah gangguan dan rezim kelelahan berbeda.
- **Pembeda dari Tiga Sim Terbaru**:
  - `projects/cpp/day016b_stoa_cpp`: antrean pinjam-antar perpustakaan, ketersediaan salinan fisik, keausan, dan drift katalog.
  - `projects/c/day016a_cursus_c`: pengiriman hub-spoke, jadwal relai, dan titik serah terlewat.
  - `projects/c/day015f_kleroterion_c`: alokasi bipartit berbobot, waktu iskemia sintetis, dan jarak.
  - **`day016c_dugnad_go`**: fokus pada **jadwal sukarela relawan, akumulasi & pemulihan kelelahan sintetis seiring penugasan dan jeda istirahat, serta persaingan panggilan simultan pada graf berarah bertingkat (`LocalPost` → `CoordNode` → `InterClusterAid`)**.
- **Cek Duplikasi**: Pencarian pada `docs/project-explanations/` dan `docs/ROADMAP.md` menemukan `day015c` (*Limes*: pemadaman kebakaran lahan dengan `fatigue_loss_rate` sekunder), `day014b` (*Xietong*: radio darurat), serta `day013b`/`day013c` (sanitasi/likuiditas darurat). Tidak ada proyek sebelumnya yang memodelkan federasi brigade relawan darurat `S09` dengan empat ekosistem awal `FireBrigades`, `FloodTeams`, `RescueBoats`, `FirstAidPosts` dan ledger menit-relawan serta tugas-panggilan simultan.

## 3. Apa yang Dikerjakan Proyek

- **FAKTA**: Biner `build/dugnad` (`cmd/dugnad/main.go`) mengeksekusi mode `small` (`540` skenario), `run` (`97.200` skenario penuh), `workers` (`1/2/4/8`), `bench`, dan `finalize`.
- **Keluaran utama di `outputs/day016c/`**:
  - `scenarios_all.csv.gz` (`6,8 MB`, `97.200` baris dengan kolom pertama `_scenario` dan kolom wajib `observed_pairs`, `missing_pairs`, `self_pairs`).
  - `samples/sc_00000.csv`–`sc_00059.csv` (`60` berkas sampel terlacak).
  - `traces/trace_all_016c.csv.gz` (`229 KB`, trace referensi dan skenario sentinel).
  - `svgs_all.tar.gz` (`719 KB`, berisi `6.555` SVG valid XML dari `6` jenis grafik berbeda) + `24` sampel SVG terlacak (`fig_00000.svg`–`fig_00023.svg`).
  - `stages/manifest_summary.tsv` (`165` tahap `S001`–`S165`, `106.405` entri manifest logis).
  - `results.json` (`11 KB`, `15` kriteria a priori dan `9` ringkasan CRN kebijakan).

## 4. Uraian Kode

| Berkas | Fungsi / Struktur Nyata | Tanggung Jawab |
|---|---|---|
| `internal/rng/rng.go` | `SplitMix64Next`, `NewXoshiro256`, `Poisson`, `Lognormal`, `Gamma`, `MulNoFMA`, `MulAddNoFMA`, `Fnv1aBytes` | PRNG deterministik per skenario, generator distribusi, pencegah FMA `//go:noinline` arm64 (`GO-05`), dan hash FNV-1a 64-bit (`SLB-07`). |
| `internal/registry/registry.go` | `Build`, `Audit` | Membangun `330` peran (`22×15`), `30` ekosistem (`4` terkunci S09 + `26` sintetis), dan `1.020` entitas (`34` per ekosistem, tiap peran `>= 3` entitas). |
| `internal/fatigue/fatigue.go` | `IsOnShift`, `UpdateFatigueAndRecovery`, `ComputeEffectiveAvailability`, `VolunteerLedger` | Jadwal shift (aligned/staggered), akumulasi & pemulihan kelelahan, ketersediaan efektif, dan ledger menit-relawan independen. |
| `internal/dispatch/dispatch.go` | `ComputeCallArrivals`, `ResolveSimultaneousDispatch`, `Disruptions`, `Policies` | Kedatangan berkorelasi (`CompoundPoisson`, `MarkovPoisson`, `Lognormal`, `Gamma`), `10` profil gangguan, `9` kebijakan, dan dispatch graf 3-tingkat. |
| `internal/pairs/pairs.go` | `EvaluateAllPairs`, `Workspace`, `ReasonName` | Evaluasi `1.039.380` pasangan berarah dengan bitmap `1020²` bit pra-alokasi, kontrol lubang, dan alasan penolakan eksplisit. |
| `internal/scenarios/scenarios.go` | `RunOne`, `RunBatch`, `BuildFullGrid`, `RunEcosystemBenchmarks`, `TaskLedger` | Simulasi `630` langkah, pembagian worker goroutine statis, penggabungan terurut ID, dan benchmark `30` ekosistem. |
| `internal/stats/stats.go` | `EvaluateCRN`, `pairedStats`, `MedianAndMAD` | Kontras CRN `R=30` replikasi, `3` hipotesis tunggal, `2` trade-off non-monoton, uji interaksi `POL_8`, dan kontrol negatif plasebo. |
| `internal/output/output.go` | `WriteScenariosCSV`, `WriteReferenceAndSentinelTrace`, `HashResultsFNV1a`, `WriteJSON` | Pemformat CSV deterministik buatan sendiri, penulis sampel/trace, dan generator `results.json`. |
| `internal/svg/svg.go` | `GenerateAll`, `renderBarChart`, `renderPolylineTrend`, `renderScatterTradeoff`, `renderDirectedGraph`, `renderWhiskerCI`, `renderHeatmap` | Menghasilkan `6.555` SVG valid XML dalam `6` struktur/tag berbeda, seluruh hash unik, ukuran `1.007`–`4.698` byte. |
| `internal/stages/stages.go` | `WriteStageManifests`, `StageGroup` | Mencatat `165` tahap (`S001`–`S165`) dan `106.405` entri manifest logis. |
| `internal/audit/audit.go`, `domain_check.go` | `CountGoLines`, `CheckHandFixtures`, `CheckHotLoopAllocs`, `AuditMetricColumns`, `ValidateDomainGrid` | Audit baris logika vs total, fixture hitung tangan, `0` alokasi hot-loop, audit kolom konstan, dan validasi grid. |
| `selftest_test.go` | `TestDugnadSelftest` | Tepat `1` fungsi tes (`GO-04`, `UMM-01`) untuk PRNG, anti-FMA, registry, fixture, all-pairs + lubang, sensitivitas, paritas `1` vs `4`, `0` alokasi, dan plasebo bit-identik. |

## 5. Metode dan Alur Kerja

1. **ASUMSI Model Sintetis**: Parameter gangguan (`D0`–`D9`), rezim kelelahan (`F0`–`F8`), kedatangan (`A0`–`A4`), kapasitas (`CAP0`–`CAP3`), aturan (`R0`–`R5`), kebijakan (`POL_0`–`POL_8`), dan `26` ekosistem tambahan dikunci di `projects/go/day016c_dugnad_go/SPEC.md` (`spec_lock_hash`: `4ff57d2ac65683593ee77ad1c20bbc63bef1ae265054753079dac82e4bc337f7`) sebelum *full run*.
2. **Alur per Skenario (`RunOne`)**:
   - Benih CRN diturunkan per sel lingkungan `(Dis, Fat, Arr, Cap, Rule)` via `DeriveScenarioSeed`.
   - Pada setiap langkah `0..629`: evaluasi shift & kapasitas efektif (`ComputeEffectiveAvailability`), bangkitkan panggilan berkorelasi (`ComputeCallArrivals`), selesaikan persaingan panggilan pada graf 3-tingkat (`ResolveSimultaneousDispatch`), dan perbarui ledger independen (`TaskLedger`, `VolunteerLedger`) serta kelelahan (`UpdateFatigueAndRecovery`).
   - Evaluasi seluruh `1.039.380` pasangan berarah via `EvaluateAllPairs` dengan bitmap `1020²` bit pra-alokasi (`0` alokasi heap).
3. **Verifikasi Arsip & Finalisasi**: `scripts/bundle_svgs.py bundle/verify 016c` dan `scripts/merge_scenarios.py verify 016c` dijalankan terlebih dahulu sebelum `finalize` menulis `outputs/day016c/results.json`.

## 6. Output yang Ditargetkan

- `15` kriteria a priori (`C01`–`C15`) mencakup skala `11e15`, cakupan `330` peran, bitmap all-pairs (`self_pairs=0`), trace valid, ledger seimbang (`residual=0`), metrik finite, fixture hitung tangan, `>=20/30` ekosistem berbeda, determinisme 2 full run & worker `1/2/4/8`, volume output (`97.200` baris, `>=6.555` SVG `<=15.360 B`, `>=105.470` manifest), `0` kolom konstan, `vacuous_flags=[]`, CRN 9 kebijakan + 3 hipotesis + 2 trade-off + interaksi `POL_8` + plasebo, verifikasi arsip bit-per-bit, serta portabilitas Go & `>=2.775` baris logika.

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 steps=630 stages=165 sc=97200` (`results.json`) |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 dup=0 eco_mismatch=0` (`selftest` & `results.json`) |
| `C03_AllPairsBitmap` | `tercapai` | `observed_pairs=1039380 missing=0 self_pairs=0`; lubang `missing=1` & sensitivitas lulus |
| `C04_ReferenceTrace` | `tercapai` | `traces/trace_all_016c.csv.gz` (`229 KB`, `trace_valid=true`) |
| `C05_IndependentLedgers` | `tercapai` | `ledger_failures=0` (`TaskResidual=0`, `VolResidual=0` di seluruh `97.200` skenario) |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=true` (`CheckHandFixtures`) |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=30/30` ekosistem pada benchmark kontrol |
| `C09_DeterminismParity` | `tercapai` | `det_csv_fnv1a=6acfc2b9865d2106`, `run1_hash=6acfc2b9865d2106`, `run2_hash=6acfc2b9865d2106`, `small_csv_fnv1a=372e7403c25c56ab`, `workers 1/2/4/8=372e7403c25c56ab` |
| `C10_OutputVolumes` | `tercapai` | `97.200` baris, `6.555` SVG (`6` jenis, `1.007`–`4.698 B`, `6.555` hash unik), `106.405` entri manifest |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` pada `12` kolom metrik |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=[]`, lantai `SE >= 1e-6` |
| `C13_CRNAndHypotheses` | `tercapai` | `live=8/8`, `H1 t=-10.21`, `H2 t=-41.04`, `H3 t=-20.53`, `INT_POL8 t=-3.47 (subadditive_offset)`, `Placebo t=0.00` |
| `C14_ArchiveAndSchema` | `tercapai` | `bundle_svgs.py verify 016c` OK (`6555` berkas), `merge_scenarios.py verify 016c` OK (`97200` baris, `0` mismatch), `spec_lock_hash` cocok |
| `C15_ScopePortabilityDocs` | `belum tercapai` | `logical_lines=2735` (< `2775`, tanpa `selftest_test.go`; semula `2811`), `total_lines=3089`, `loop_allocs=0`, `go vet` & `go test -race` bersih, `-gcflags='all=-N -l'` & `/tmp` identik (`372e7403c25c56ab`) |

## 8. Catatan Deviasi dan Kegagalan

- **HASIL**: `14/15` kriteria berstatus `tercapai`, `1/15` `belum tercapai` (`C15_ScopePortabilityDocs`), dan `0` kolom `hampa`.
- **Errata audit 2026-12-13 (`F-05` retroaktif, `SIM-10`)**: Penghitung baris semula ikut memindai berkas uji (`selftest_test.go`; selisih bersih `-76` baris logika). Setelah berkas uji dikecualikan, baris logika produksi menjadi `2.735` (< `2.775`), sehingga `C15_ScopePortabilityDocs` turun jujur menjadi `belum tercapai` tanpa kode pengisi. `results.json` dibangkitkan ulang lewat `finalize` dari artefak run yang sama; seluruh hash, runtime, dan RSS tidak berubah. Ringkasan kriteria menjadi `14/15` `tercapai`, `1/15` `belum tercapai` (semula `15/15`).
- **Deviasi skrip `scripts/compare_sim_code.py`**: Skrip bawaan repo hanya memindai `src/*.c` dan `src/*.cpp` sehingga mengembalikan `baris=0, domain_spesifik=0.0%` saat dijalankan langsung pada proyek Go. Sebagai verifikasi tambahan atas baris kode Go yang dinormalisasi terhadap proyek pembanding (`day016b_stoa_cpp`, `day016a_cursus_c`, `day015f_kleroterion_c`), tingkat baris domain-spesifik Go mencapai **`99.18%`** (`19` baris identik dari `2.321` baris).
- **Deviasi `samples/sc_*.csv`**: Kolom `_scenario` pada `scenarios_all.csv` dipisahkan dari `samples/sc_00000.csv`–`sc_00059.csv` agar konsisten dengan `scripts/merge_scenarios.py verify 016c` (`sample_mismatch=0`).

## 9. Landasan Teori (36 Poin Terkait Kode Nyata)

1. **SplitMix64 Seeder** (`rng.SplitMix64Next`): Fungsi pengacak bit 64-bit berperiode penuh untuk menginisialisasi state awal tanpa korelasi antar-seed.
2. **PRNG xoshiro256++** (`rng.Xoshiro256`, `Next`): Generator pseudo-acak berperiode $2^{256}-1$ dengan kualitas statistik tinggi dan state terpisah per skenario.
3. **FNV-1a 64-bit Hashing** (`rng.Fnv1aBytes`): Hash non-kriptografis dengan offset basis `14695981039346656037` dan prima `1099511628211` untuk audit integritas byte CSV dan SVG.
4. **Pencegah Kontraksi FMA pada arm64** (`rng.MulNoFMA`, `rng.MulAddNoFMA`): Atribut `//go:noinline` mencegah instruksi `FMADDD` menyatukan `a*b+c` sehingga hasil titik-ambang konsisten lintas flag optimasi (`-gcflags='all=-N -l'` vs default).
5. **Distribusi Compound Poisson** (`dispatch.ComputeCallArrivals` untuk `FireBrigades`): Penjumlahan ukuran batch diskret $B_k \in \{1..4\}$ sebanyak $N \sim \text{Poisson}(\lambda)$ untuk memodelkan kedatangan panggilan darurat berkelompok.
6. **Markov-Modulated Poisson Process (MMPP)** (`dispatch.ComputeCallArrivals` untuk `FloodTeams`): Proses kedatangan 2-state (*tenang* vs *lonjakan*) dengan matriks transisi $P_{01}, P_{10}$ yang menghasilkan korelasi temporal antar-langkah.
7. **Distribusi Lognormal** (`rng.Lognormal`, `RescueBoats`): Transformasi eksponensial $\exp(\mu + \sigma Z)$ untuk memodelkan waktu aktivasi dan perjalanan graf berarah miring kanan.
8. **Distribusi Gamma Marsaglia–Tsang** (`rng.Gamma`, `FirstAidPosts`): Simulasi waktu layanan per tugas sintetis dengan parameter bentuk $k$ dan skala $\theta$.
9. **Metode Box–Muller** (`rng.Normal`): Pembangkitan variabel normal baku independen dari pasangan seragam untuk Lognormal dan aproksimasi Poisson laju tinggi.
10. **Algoritma Poisson Knuth** (`rng.Poisson`): Pembangkitan cacah kedatangan eksak melalui perkalian seragam hingga melampaui $e^{-\lambda}$ untuk $\lambda \le 25$.
11. **Akumulasi Kelelahan Non-Linear** (`fatigue.UpdateFatigueAndRecovery`): Kenaikan kelelahan sebanding dengan laju beban $\alpha_{\text{load}}$, sensitivitas ekosistem, dan rasio konkurensi panggilan.
12. **Pemulihan Kelelahan Geometris-Linear** (`fatigue.UpdateFatigueAndRecovery`): Peluruhan eksponensial $(1 - \beta_{\text{rec}})$ ditambah pengurangan konstan saat jeda istirahat atau di luar shift.
13. **Ketersediaan Efektif Bergantung Kelelahan** (`fatigue.ComputeEffectiveAvailability`): Kapasitas efektif tim diskalakan oleh faktor $(1 - 0.50 F_t)$ dan diblokir bila $F_t \ge F_{\max}$ atau sedang *off-shift*.
14. **Penjadwalan Shift Bergilir (Staggered Shifts)** (`fatigue.IsOnShift`): Pergeseran fase `70` tick antar-3 kelompok shift (`POL_4`) untuk mengurangi kekosongan serentak saat pergantian shift.
15. **Graf Berarah Bertingkat 3-Tier** (`dispatch.ResolveSimultaneousDispatch`): Eskalasi berjenjang dari `LocalPost` (tier 0) ke `CoordNode` (tier 1) dan `InterClusterAid` (tier 2) pada `10` klaster.
16. **Resolusi Persaingan Panggilan Simultan** (`dispatch.ResolveSimultaneousDispatch`): Alokasi kapasitas terbatas terhadap `callsDue` dengan pemisahan hasil dilayani, ditolak (`CommPenalty`), dibatalkan, dan mengantre.
17. **Hukum Kekekalan Ledger Tugas-Panggilan** (`scenarios.TaskLedger`): Persamaan tertutup `Opened = Completed + Rejected + Cancelled + QueuedEnd` dengan pencatatan terpisah `MultiTeamTasks`.
18. **Hukum Kekekalan Ledger Menit-Relawan** (`fatigue.VolunteerLedger`): Partisi diskret setiap tick-entitas ke tepat satu status: `Assigned`, `Rest`, `Idle`, atau `Unavailable`.
19. **Evaluasi All-Pairs Berarah** (`pairs.EvaluateAllPairs`): Penilaian seluruh $N(N-1) = 1.039.380$ pasangan berarah `(i, j)` dengan perlakuan asimetris antar-entitas.
20. **Audit Cakupan Bitmap $N^2$** (`pairs.Workspace.Bitmap`): Bitset `16.257` word `uint64` pra-alokasi per worker untuk memverifikasi `missing_pairs == 0` dan `self_pairs == 0` tanpa alokasi heap.
21. **Kontrol Negatif Lubang (Hole Test)** (`selftest_test.go`, `injectHoleIdx`): Penghilangan sengaja 1 pasangan untuk membuktikan detektor bitmap melaporkan `missing_pairs == 1`.
22. **Uji Sensitivitas Pasangan** (`selftest_test.go`): Modifikasi atribut entitas membuktikan skor interaksi pasangan bergantung pada kedua entitas, bukan konstanta.
23. **Common Random Numbers (CRN)** (`scenarios.RunOne`, `envCellID`): Penggunaan benih acak identik lintas `9` kebijakan pada sel lingkungan sama untuk menekan varians pembanding.
24. **Uji-t Berpasangan dengan Lantai SE** (`stats.pairedStats`): Penghitungan $t = \bar{d} / \max(\text{SE}, 10^{-6})$ dan ukuran efek Cohen $d$ di atas `R=30` replikasi CRN.
25. **Deteksi Klaim Hampa (Anti-Vacuous)** (`stats.pairedStats`, `audit.AuditMetricColumns`): Penandaan `hampa` bila $|t| > 10^3$ atau $|d| > 50$ serta pemeriksaan `constant_columns == 0`.
26. **Trade-off Non-Monoton Kebijakan** (`stats.EvaluateCRN`): Verifikasi simultan perbaikan metrik utama dan perburukan metrik sekunder pada `POL_1` (aktivasi vs kelelahan) dan `POL_2` (kelelahan vs aktivasi).
27. **Uji Interaksi Faktorial (`POL_8`)** (`stats.EvaluateCRN`): Kontras selisih efek paket `(POL_8 - POL_0)` terhadap penjumlahan aditif `(POL_2 - POL_0) + (POL_3 - POL_0)` yang menunjukkan `subadditive_offset` (`t = -3.47`).
28. **Kontrol Negatif Plasebo Bit-Identik** (`scenarios.RunOne` `IsPlacebo`, `selftest_test.go`): Permutasi label kebijakan dengan aliran PRNG dan urutan konsumsi identik `POL_0`, menghasilkan `t = 0.00` dan kesamaan bit-demi-bit.
29. **Paralelisme Statis Goroutine** (`scenarios.RunBatch`): Partisi blok skenario statis ke `1/2/4/8` goroutine dengan buffer lokal per worker dan penggabungan berurut ID tanpa race (`go test -race`).
30. **Invarian Zero Hot-Loop Allocation** (`audit.CheckHotLoopAllocs`): Pengukuran via `testing.AllocsPerRun` memastikan `0` alokasi heap di dalam loop skenario dan pasangan.
31. **Pemformatan CSV Deterministik** (`output.FormatFixed6`, `AppendScenarioRow`): Penulisan bilangan desimal tetap via `strconv.AppendFloat` bebas lokal OS untuk menjamin hash CSV identik lintas platform.
32. **Statistik Non-Parametrik Median & MAD** (`stats.MedianAndMAD`): Ringkasan lokasi dan sebaran waktu eksekusi benchmark yang tahan terhadap pencilan.
33. **Enam Struktur Grafik SVG Berbeda** (`svg.GenerateAll`): Pembuatan `6.555` berkas SVG valid XML memakai `<rect>` bar, `<polyline>`+`<polygon>`, `<circle>` sebar, graf berarah `<line>`+`<path>`, whisker CI, dan matriks heatmap.
34. **Hash Deterministik Korpus SVG** (`svg.GenerateAll`): Penghitungan FNV-1a berurutan atas seluruh `6.555` berkas SVG (`c599650839f4fb60`) dengan `6.555` hash unik.
35. **Audit Kode Logika vs Total** (`audit.CountGoLines`): Pemisahan baris kode logika Go produksi (`2.735`, tanpa `selftest_test.go`) dari baris kosong dan komentar (`3.089` total).
36. **Kompresi Arsip Deterministik** (`Makefile`, `bundle_svgs.py`, `merge_scenarios.py`): Pembuatan `.csv.gz` (`gzip -n -9`) dan `.tar.gz` (`mtime=0`, UID/GID `0`) yang terverifikasi bit-per-bit.

## 10. Kesimpulan dan Batasan

- **HASIL**: Simulasi **Dugnad** (`day016c_dugnad_go`) berhasil dibangun dalam Go 1.22+ murni (`0` dependensi eksternal), menyelesaikan dua *full run* `97.200` skenario dalam `187,45 s` dan `180,26 s` (`8` worker, puncak RSS `51,83 MB` / `50,86 MB`), dengan hash FNV-1a identik `6acfc2b9865d2106`, `8/8` tuas kebijakan hidup, `3/3` hipotesis & `2` trade-off terkonfirmasi, plasebo `t=0.00`, serta **`14/15` kriteria `tercapai`** dan **`1/15` `belum tercapai`** (`C15`: `2.735` baris logika produksi < `2.775`).
- **BATAS MODEL**: Seluruh angka adalah hasil model matematis sintetis; struktur 26 ekosistem tambahan dan bobot gangguan merupakan asumsi simulasi untuk pengujian mekanisme dispatch dan kelelahan, bukan kalibrasi empiris lapangan.

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: `projects/go/day016c_dugnad_go/SPEC.md` (SHA-256: `4ff57d2ac65683593ee77ad1c20bbc63bef1ae265054753079dac82e4bc337f7`)
- Kode sumber Go: `projects/go/day016c_dugnad_go/cmd/dugnad/main.go`, `projects/go/day016c_dugnad_go/internal/...`, `projects/go/day016c_dugnad_go/selftest_test.go`
- Keluaran & bukti audit: `outputs/day016c/results.json` (`det_csv_fnv1a`: `6acfc2b9865d2106`, `run1_hash`: `6acfc2b9865d2106`), `outputs/day016c/scenarios_all.csv.gz`, `outputs/day016c/svgs_all.tar.gz`, `outputs/day016c/traces/trace_all_016c.csv.gz`
- Standar acuan: `docs/standar/UMUM.md`, `docs/standar/SIM.md`, `docs/standar/SIM_BAHASA.md`, `docs/standar/BAHASA_GO.md`, `docs/PENGEMBANGAN_200QB.md` (baris `S09`).
