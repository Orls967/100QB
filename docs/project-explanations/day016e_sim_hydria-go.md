# Penjelasan Proyek `day016e` — Hydria: Simulasi Federasi Energi Pasang Surut, Gelombang, Korosi, dan Integrasi Jaringan Sintetis (Go 1.22+, Konsep `S11`, Skala `11e15`)

## 1. Identitas dan Ringkasan Proyek

- **ID Progres**: `day016e` (sesi README ke-`113`, tanggal WITA `2026-12-05`).
- **Nama Proyek & Konsep**: **Hydria** (`projects/go/day016e_hydria_go`), konsep resmi `S11` (*Energi pasang surut dan gelombang*), jenis `sim`, bahasa `Go 1.22+` (`go1.27.4 darwin/arm64`, 0 dependensi eksternal).
- **FAKTA**: Proyek ini mensimulasikan federasi energi pasang surut dan gelombang sintetis pada skala `11e15` (`1.020` entitas, `330` peran kanonis dalam `22` keluarga, `30` ekosistem, `630` langkah, `165` tahap `S001`–`S165`, `1.039.380` pasangan berarah per skenario, dan `97.200` skenario faktorial `10×9×5×4×6×9`).
- **BATAS MODEL**: Seluruh masukan energi (`energy-unit`), paparan korosi (`corrosion-point`), kapasitas konverter/kabel/buffer, benchmark, dan keluaran bersifat **100% sintetis**; bukan rancangan pembangkit nyata atau panduan operasi dunia nyata.

## 2. Masalah dan Tujuan

- **Pertanyaan yang dijawab**: Bagaimana kebijakan perawatan pada jendela pasang rendah (`POL_1`), ambang buffer adaptif (`POL_2`), inspeksi korosi bertarget (`POL_3`), rute kabel cadangan (`POL_4`), pembatas ramp ekspor (`POL_5`), reserve state-of-charge (`POL_6`), perawatan adaptif berbasis prediksi korosi (`POL_7`), dan paket seimbang (`POL_8`) memengaruhi ekspor energi bersih, curtailment, rugi konversi, `forced_outage_ticks`, dan `grid_ramp_p95`.
- **Pembeda dari Tiga Sim Terbaru**:
  - `projects/python/day016d_logos_py`: graf bipartit pasangan bahasa, pembelajaran jenuh, dan antrean review mutu.
  - `projects/go/day016c_dugnad_go`: jadwal sukarela, kelelahan relawan, dan dispatch panggilan darurat.
  - `projects/cpp/day016b_stoa_cpp`: antrean pinjam-antar perpustakaan, keausan salinan, dan drift katalog.
  - **`day016e_hydria_go`**: forcing fase pasang siklik deterministik, tinggi gelombang Weibull & burst berklaster, akumulasi korosi melewati ambang ketersediaan, dan dispatch graf aset `TidalGates/WaveBuoys → CableLanding → GridBuffers`.
- **Cek Duplikasi**: Pencarian pada `docs/project-explanations/` dan `docs/ROADMAP.md` menemukan `day013a_dujiangyan_c` (`E25_TidalGates` untuk menahan intrusi salinitas irigasi) dan `day015a_hanse_c` (kedalaman pasang untuk penjadwalan dermaga). Keduanya bukan simulasi pembangkitan energi pasang/gelombang, korosi aset pembangkit, dan dispatch buffer-jaringan.

## 3. Apa yang Dikerjakan Proyek

- **FAKTA**: Biner `build/hydria` (`cmd/hydria/main.go`) mengeksekusi mode `small` (`540` skenario), `run` (`97.200` skenario penuh), `workers` (`1/2/4/8`), `bench`, dan `finalize`.
- **Keluaran utama di `outputs/day016e/`**:
  - `scenarios_all.csv.gz` (`4,0 MB`, `97.200` baris dengan kolom pertama `_scenario` dan kolom wajib `observed_pairs`, `missing_pairs`, `self_pairs`).
  - `samples/sc_00000.csv`–`sc_00059.csv` (`60` berkas sampel terlacak).
  - `traces/trace_all_016e.csv.gz` (`242 KB`, trace referensi dan skenario sentinel).
  - `svgs_all.tar.gz` (`624 KB`, `6.555` SVG valid XML dari `6` jenis grafik berbeda) + `24` sampel SVG terlacak (`fig_00000.svg`–`fig_00023.svg`).
  - `stages/manifest_summary.tsv` (`165` tahap `S001`–`S165`, `106.405` entri manifest logis).
  - `results.json` (`10 KB`, `15` kriteria dan `9` ringkasan CRN kebijakan).

## 4. Uraian Kode

| Berkas | Fungsi / Struktur Nyata | Tanggung Jawab |
|---|---|---|
| `internal/rng/rng.go` | `SplitMix64Next`, `NewXoshiro256`, `Weibull`, `MulNoFMA`, `MulAddNoFMA`, `Fnv1aBytes` | PRNG deterministik per skenario, generator Weibull, pencegah FMA `//go:noinline` arm64 (`GO-05`), dan hash FNV-1a 64-bit (`SLB-07`). |
| `internal/registry/registry.go` | `Build`, `Audit` | Membangun `330` peran (`22×15`), `30` ekosistem (`4` terkunci S11 + `26` sintetis), dan `1.020` entitas (`34` per ekosistem). |
| `internal/resource/resource.go` | `ComputeTidalAndWaveInput`, `TidalRegimes`, `WaveRegimes`, `Disruptions` | Forcing pasang siklik (`TID_0`–`TID_8`), gelombang Weibull & burst berklaster (`WAV_0`–`WAV_4`), dan `10` gangguan (`D0`–`D9`). |
| `internal/corrosion/corrosion.go` | `AdvanceCorrosionAndMaintenance`, `MaintLedger` | Akumulasi `corrosion-point`, ambang outage, inspeksi/perawatan terjadwal, dan ledger perawatan independen. |
| `internal/model/model.go` | `DispatchEnergyThroughBufferAndGrid`, `EnergyLedger`, `Policies` | Aliran graf aset berarah 3-tier, batas konverter/kabel/buffer/ramp, dan neraca energi independen. |
| `internal/pairs/pairs.go` | `EvaluateAllPairs`, `Workspace`, `ReasonName` | Evaluasi `1.039.380` pasangan berarah dengan bitmap `1020²` bit pra-alokasi, kontrol lubang, dan alasan fisik. |
| `internal/scenarios/scenarios.go` | `RunOne`, `RunBatch`, `BuildFullGrid`, `RunEcosystemBenchmarks` | Simulasi `630` langkah, pembagian worker statis, penggabungan terurut ID, dan benchmark `30` ekosistem. |
| `internal/stats/stats.go` | `EvaluateCRN`, `pairedStats`, `MedianAndMAD` | Kontras CRN `R=30` replikasi, `H1`–`H3`, interaksi `POL_8`, dan plasebo bit-identik. |
| `internal/audit/*.go` | `CountGoLines`, `CheckHandFixtures`, `CheckHotLoopAllocs`, `AuditMetricColumns`, `BuildEcoDomainProfiles`, `SummarizeFederationEnergy`, `EvaluateGridCoverage` | Audit baris logika vs total, fixture hitung tangan, `0` alokasi hot-loop, audit konservasi & grid. |
| `internal/output/output.go`, `svg/svg.go`, `stages/stages.go` | `WriteScenariosCSV`, `WriteReferenceAndSentinelTrace`, `GenerateAll`, `WriteStageManifests` | Penulis CSV deterministik, `6.555` SVG (`6` jenis), dan manifest `165` tahap (`106.405` entri). |
| `selftest_test.go` | `TestHydriaSelftest` | Tepat `1` fungsi tes (`GO-04`, `UMM-01`) memverifikasi PRNG, anti-FMA, registry, fixture, all-pairs + lubang, sensitivitas, paritas `1` vs `4`, `0` alokasi, dan plasebo bit-identik. |

## 5. Metode dan Alur Kerja

1. **ASUMSI Model Sintetis**: Parameter grid (`10×9×5×4×6×9`), gangguan (`D0`–`D9`), pasang (`TID_0`–`TID_8`), gelombang (`WAV_0`–`WAV_4`), kebijakan (`POL_0`–`POL_8`), dan `26` ekosistem tambahan dikunci di `projects/go/day016e_hydria_go/SPEC.md` (`spec_lock_hash`: `c010c6100ffcbb3469bca1eed149dbe4fb0a0789c8f1e9bed030cbd2dd3671e5`) sebelum *full run*.
2. **Alur per Skenario**: Benih `xoshiro256++` diturunkan per sel lingkungan; pada tiap tick `0..629`, `ComputeTidalAndWaveInput` menghasilkan energi pasang dan gelombang, `AdvanceCorrosionAndMaintenance` memperbarui korosi dan ledger perawatan, dan `DispatchEnergyThroughBufferAndGrid` menyalurkan energi melalui konverter, kabel, dan buffer ke jaringan; di akhir horizon, `EvaluateAllPairs` mengaudit `1.039.380` pasangan berarah pada bitmap `1020²` bit.
3. **Verifikasi Arsip**: `bundle_svgs.py bundle/verify 016e` dan `merge_scenarios.py verify 016e` dijalankan sebelum `finalize` menulis `outputs/day016e/results.json`.

## 6. Output yang Ditargetkan

- `15` kriteria a priori (`C01`–`C15`) untuk skala `11e15` (`97.200` skenario), `330` peran, bitmap all-pairs (`self_pairs=0`), trace valid, dua ledger independen (`residual=0`), metrik finite, fixture hitung tangan, `>=20/30` ekosistem berbeda, determinisme 2 full run & worker `1/2/4/8`, volume output (`>=6.555` SVG `<=15.360 B`, `>=105.470` manifest), `0` kolom konstan, `vacuous_flags=[]`, CRN `8/8` tuas hidup + `H1`–`H3` + plasebo, verifikasi arsip bit-per-bit, serta portabilitas Go (`go vet`, `-race`, `-gcflags='all=-N -l'`, `/tmp`, `>=2.775` baris logika).

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 steps=630 stages=165 sc=97200` (`results.json`) |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 dup=0 eco_mismatch=0` |
| `C03_AllPairsBitmap` | `tercapai` | `observed_pairs=1039380 missing=0 self_pairs=0`; kontrol lubang `missing=1` & sensitivitas lulus |
| `C04_ReferenceTrace` | `tercapai` | `traces/trace_all_016e.csv.gz` (`242 KB`, `trace_valid=true`) |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` (`EnergyResidual=0`, `MaintResidual=0` di seluruh `97.200` skenario) |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=true` (`CheckHandFixtures`) |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=30/30` ekosistem |
| `C09_DeterminismParity` | `tercapai` | `det_csv_fnv1a=18e772e59142d16a`, `run1_hash=18e772e59142d16a`, `run2_hash=18e772e59142d16a`, `small_csv_fnv1a=c78b214b104d602f`, `workers 1/2/4/8=c78b214b104d602f` |
| `C10_OutputVolumes` | `tercapai` | `97.200` baris, `6.555` SVG (`6` jenis, `1.007`–`4.702 B`, `6.555` hash unik), `106.405` entri manifest |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` pada `10` kolom metrik |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=[]`, lantai `SE >= 1e-6` |
| `C13_CRNAndHypotheses` | `sebagian` | `live=8/8`, `H2 t=-8.92 (loss t=59.35)` & `H3 t=-3.22 (curt t=4.92)` & `Placebo t=0.00` lulus; `H1` menurunkan outage `-180.03` tick (`t=-110.21`) namun total ekspor horizon naik (`+39614.13`, `t=40.24`) |
| `C14_ArchiveAndSchema` | `tercapai` | `bundle_svgs.py verify 016e` OK (`6555` berkas), `merge_scenarios.py verify 016e` OK (`97200` baris, `0` mismatch), `spec_lock_hash` cocok |
| `C15_ScopePortabilityDocs` | `belum tercapai` | `logical_lines=2696` (< `2775`, tanpa `selftest_test.go`; semula `2782`), `total_lines=3047`, `loop_allocs=0`, `go vet` & `go test -race` bersih, `-gcflags='all=-N -l'` & `/tmp` identik (`c78b214b104d602f`) |

## 8. Jika Belum Tercapai, Deviasi, dan Penyebabnya

- **Errata audit 2026-12-13 (`F-05` retroaktif, `SIM-10`)**: Penghitung baris semula ikut memindai berkas uji (`selftest_test.go`; selisih bersih `-86` baris logika). Setelah berkas uji dikecualikan, baris logika produksi menjadi `2.696` (< `2.775`), sehingga `C15_ScopePortabilityDocs` turun jujur menjadi `belum tercapai` tanpa kode pengisi. `results.json` dibangkitkan ulang lewat `finalize` dari artefak run yang sama; seluruh hash, runtime, dan RSS tidak berubah. Ringkasan kriteria menjadi `13/15` `tercapai`, `1/15` `sebagian` (`C13`), `1/15` `belum tercapai` (`C15`) (semula `14/15` + `1/15` `sebagian`).

- **HASIL (`C13_CRNAndHypotheses` = `sebagian`, `UMM-03`)**:
  - **Fakta**: Pada `H1_POL3_CorrosionTradeoff`, `POL_3_TargetedCorrInspect` berhasil menurunkan `forced_outage_ticks` sebesar `-180,03` tick (`t = -110,21`, jauh melampaui ambang `-2` tick). Namun, alih-alih menurunkan `net_export_energy_unit` secara keseluruhan, `POL_3` justru menaikkan ekspor total horizon sebesar `+39.614,13 energy-unit` (`t = +40,24`), sehingga syarat falsifier penurunan ekspor total tidak terpenuhi.
  - **Penjelasan**: Pencegahan `180` tick *forced outage* (saat ketersediaan jatuh ke `0,25`) menghemat energi bersih jauh lebih besar daripada kehilangan energi selama jendela inspeksi terjadwal (`avail=0,35`). Sesuai `UMM-03`, status `sebagian` dilaporkan apa adanya tanpa mengubah ambang SPEC setelah run.
- **Deviasi `scripts/compare_sim_code.py`**: Skrip bawaan repo hanya memindai `src/*.c` dan `src/*.cpp` (`baris=0, domain_spesifik=0.0%`). Pembandingan langsung baris logika Go yang dinormalisasi terhadap proyek pembanding menghasilkan **`97,39%`** vs `day016d_logos_py` (`60/2.298` identik), **`99,17%`** vs `day016b_stoa_cpp` (`19/2.298` identik), dan **`44,78%`** vs `day016c_dugnad_go` (`1.269/2.298` identik, karena keduanya memakai Go dan berbagi struktur boilerplate Go serta PRNG/FNV-1a).
- **Deviasi `samples/sc_*.csv`**: Kolom `_scenario` pada `scenarios_all.csv` dipisahkan dari `samples/sc_00000.csv`–`sc_00059.csv` agar konsisten dengan `scripts/merge_scenarios.py verify 016e`.

## 9. Landasan Teori (36 Poin Terkait Kode Nyata)

1. **SplitMix64 Seeder** (`rng.SplitMix64Next`): Pengacak bit 64-bit berperiode penuh untuk menurunkan benih skenario bebas korelasi.
2. **PRNG xoshiro256++** (`rng.Xoshiro256`, `Next`): Generator pseudo-acak berperiode $2^{256}-1$ dengan state terpisah per skenario dan pekerja.
3. **FNV-1a 64-bit Hashing** (`rng.Fnv1aBytes`): Hash deterministik atas byte CSV dan SVG (`offset=14695981039346656037`, `prime=1099511628211`).
4. **Pencegah Kontraksi FMA arm64** (`rng.MulNoFMA`, `rng.MulAddNoFMA`): Atribut `//go:noinline` mencegah penyatuan instruksi `FMADDD` agar hash konsisten antara `-gcflags='all=-N -l'` dan build default (`GO-05`).
5. **Distribusi Weibull Invers** (`rng.Weibull`): Transformasi $\lambda(-\ln U)^{1/k}$ untuk membangkitkan tinggi gelombang sintetis berekor ringan hingga lebar (`WAV_0`–`WAV_4`).
6. **Forcing Pasang Siklik Deterministik** (`resource.ComputeTidalAndWaveInput`): Gelombang semi-diurnal $\sin^2(\omega t + \phi)$ yang dimodulasi selubung *spring-neap* dan asimetri *flood-ebb* (`TID_0`–`TID_8`).
7. **Jendela Slack Tide** (`resource.ComputeTidalAndWaveInput`): Ambang daya rendah tempat arus pasang turun dan perawatan `POL_1` dijadwalkan untuk meminimalkan kehilangan produksi.
8. **Burst Gelombang Berklaster** (`resource.ComputeTidalAndWaveInput`): Transisi 2-state tenang/badai yang menciptakan korelasi temporal pada tinggi gelombang (`WAV_3`, `D4_StormWaveBurst`).
9. **Akumulasi Korosi Paparan Laut** (`corrosion.AdvanceCorrosionAndMaintenance`): Penambahan `corrosion-point` sebagai fungsi laju korosi ekosistem, faktor gangguan, dan tegangan gelombang.
10. **Ambang Kegagalan & Forced Outage** (`corrosion.AdvanceCorrosionAndMaintenance`): Penurunan tajam ketersediaan aset (`0.25`) saat `corrosion-point` melampaui ambang `28.0`.
11. **Perawatan Terjadwal vs Korektif** (`corrosion.AdvanceCorrosionAndMaintenance`): Trade-off antara *downtime* inspeksi singkat (`avail=0.35–0.45`) dan pencegahan *outage* panjang.
12. **Hukum Kekekalan Ledger Perawatan** (`corrosion.MaintLedger`): Persamaan tertutup `Planned = Completed + Deferred + Aborted` (`residual = 0`).
13. **Graf Aset Berarah 3-Tier** (`model.DispatchEnergyThroughBufferAndGrid`): Aliran energi melalui `TidalGates/WaveBuoys → CableLanding → GridBuffers`.
14. **Batas Kapasitas Konverter & Kabel** (`model.DispatchEnergyThroughBufferAndGrid`): Pemangkasan daya di atas kapasitas konverter/kabel menjadi `curtailed_energy_unit`.
15. **Rugi Konversi & Siklus Buffer** (`model.DispatchEnergyThroughBufferAndGrid`): Kehilangan energi proporsional `lossRate + ExtraLossRate` pada konversi dan penyimpanan (`POL_2`).
16. **State-of-Charge (SoC) & Cadangan Buffer** (`model.DispatchEnergyThroughBufferAndGrid`): Pengendalian level penyimpanan antara batas minimum `ReserveSoCFrac` (`POL_6`) dan `effBufCap`.
17. **Pembatasan Ramp Ekspor Jaringan** (`model.DispatchEnergyThroughBufferAndGrid`): Penekanan lonjakan ekspor antar-tick (`RampLimitEnergy`, `POL_5`) dengan konsekuensi kenaikan curtailment saat buffer penuh.
18. **Hukum Kekekalan Neraca Energi** (`model.EnergyLedger`): Persamaan tertutup `Captured + InitialBuffer = Exported + Curtailed + ConvLoss + EndingBuffer` (`residual = 0`).
19. **Evaluasi All-Pairs Berarah** (`pairs.EvaluateAllPairs`): Penilaian seluruh $1.039.380$ pasangan `(i, j)`, `i != j`, dengan alasan fisik (`not_connected_cluster`, `wrong_asset_tier`, `corrosion_outage`, `cable_congestion`, `maintenance_window`, `active_flow_link`).
20. **Audit Bitmap $1020^2$** (`pairs.Workspace.Bitmap`): Bitset `16.257` word `uint64` pra-alokasi per worker untuk menjamin `missing_pairs=0` dan `self_pairs=0`.
21. **Kontrol Negatif Lubang (Hole Test)** (`selftest_test.go`, `injectHoleIdx`): Penghilangan sengaja 1 pasangan membuktikan `missing_pairs == 1`.
22. **Uji Sensitivitas Pasangan** (`selftest_test.go`): Perubahan atribut korosi/klaster/efisiensi entitas mengubah `PairScoreIndex`.
23. **Common Random Numbers (CRN)** (`scenarios.RunOne`, `envCellID`): Benih identik lintas `9` kebijakan pada sel lingkungan sama untuk memperkecil varians kontras.
24. **Uji-t Berpasangan & Lantai SE** (`stats.pairedStats`): Penghitungan $t = \bar{d}/\max(\text{SE}, 10^{-6})$ dan ukuran efek Cohen $d$ di atas `R=30` replikasi.
25. **Audit Anti-Vacuous** (`stats.pairedStats`, `audit.AuditMetricColumns`): Deteksi `hampa` ($|t| > 10^3$ atau $|d| > 50$) dan verifikasi `constant_columns == 0`.
26. **Trade-off Non-Monoton Buffer (`POL_2`)** (`stats.EvaluateCRN`): Penurunan `grid_ramp_p95` (`t = -8.92`) disertai kenaikan `conversion_loss` (`t = +59.35`).
27. **Trade-off Ramp Limiter (`POL_5`)** (`stats.EvaluateCRN`): Penurunan pelanggaran ramp (`t = -3.22`) disertai kenaikan curtailment (`t = +4.92`).
28. **Uji Interaksi `POL_8 = POL_1 + POL_2`** (`stats.EvaluateCRN`): Kontras deviasi efek paket terhadap ekspektasi aditif (`t = -1.16`, `inconclusive`).
29. **Kontrol Negatif Plasebo Bit-Identik** (`selftest_test.go`, `IsPlacebo`): Permutasi label dengan aliran `xoshiro256++` identik `POL_0` (`t = 0.00`).
30. **Paralelisme Statis Goroutine** (`scenarios.RunBatch`): Partisi blok skenario statis dan penggabungan terurut ID tanpa data race (`go test -race`).
31. **Invarian Zero Hot-Loop Allocation** (`audit.CheckHotLoopAllocs`): Pengukuran `testing.AllocsPerRun == 0` pada `RunOne`.
32. **Pemformatan CSV Deterministik** (`output.FormatFixed6`, `AppendScenarioRow`): Penulisan bilangan tetap bebas lokal OS via `strconv.AppendFloat`.
33. **Statistik Non-Parametrik Median & MAD** (`stats.MedianAndMAD`): Ringkasan lokasi dan sebaran runtime benchmark.
34. **Enam Struktur Grafik SVG Berbeda** (`svg.GenerateAll`): Pembuatan `6.555` berkas SVG valid XML dengan `<rect>`, `<polyline>`+`<polygon>`, `<circle>`, graf aset `<line>`+`<path>`, whisker CI, dan heatmap.
35. **Audit Baris Logika vs Total** (`audit.CountGoLines`): Pemisahan `2.696` baris logika Go produksi (tanpa `selftest_test.go`) dari baris kosong dan komentar (`3.047` total).
36. **Kompresi Arsip Deterministik** (`Makefile`, `bundle_svgs.py`, `merge_scenarios.py`): Pembuatan `.csv.gz` (`gzip -n -9`) dan `.tar.gz` (`mtime=0`) terverifikasi bit-per-bit.

## 10. Kesimpulan dan Batasan

- **HASIL**: Simulasi **Hydria** (`day016e_hydria_go`) selesai dibangun dalam Go 1.22+ murni (`0` dependensi eksternal), menyelesaikan dua *full run* `97.200` skenario dalam `93,49 s` dan `87,13 s` (`8` worker, RSS `50,89 MB` / `52,56 MB`), hash FNV-1a identik `18e772e59142d16a`, `8/8` tuas kebijakan hidup, `H2` & `H3` & plasebo (`t=0.00`) lulus, serta **`13/15` kriteria `tercapai`**, **`1/15` `sebagian`** (`C13`, dilaporkan jujur sesuai `UMM-03`), dan **`1/15` `belum tercapai`** (`C15`: `2.696` baris logika produksi < `2.775`).
- **BATAS MODEL**: Seluruh parameter pasang, gelombang, korosi, dan `26` ekosistem tambahan adalah konstruksi sintetis untuk studi mekanistik dispatch dan keandalan aset.

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: `projects/go/day016e_hydria_go/SPEC.md` (SHA-256: `c010c6100ffcbb3469bca1eed149dbe4fb0a0789c8f1e9bed030cbd2dd3671e5`)
- Kode sumber Go: `projects/go/day016e_hydria_go/cmd/hydria/main.go`, `projects/go/day016e_hydria_go/internal/...`, `projects/go/day016e_hydria_go/selftest_test.go`
- Keluaran & bukti audit: `outputs/day016e/results.json` (`det_csv_fnv1a`: `18e772e59142d16a`, `run1_hash`: `18e772e59142d16a`), `outputs/day016e/scenarios_all.csv.gz`, `outputs/day016e/svgs_all.tar.gz`, `outputs/day016e/traces/trace_all_016e.csv.gz`
- Standar acuan: `docs/standar/UMUM.md`, `docs/standar/SIM.md`, `docs/standar/SIM_BAHASA.md`, `docs/standar/BAHASA_GO.md`, `docs/PENGEMBANGAN_200QB.md` (baris `S11`).
