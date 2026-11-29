# Penjelasan Proyek `day010f` — Atlas Paparan Kebisingan Perkotaan Kota Senandika (`UrbanNoiseAtlas`, Go Murni 64 Tahap)

> **Ketetapan Pra-Eksekusi & Ruang Lingkup Sintetis**: **Kota Senandika** (`[0, 2400 m] × [0, 2400 m]`, `24` segmen jalan, `8` sumber tetap, `64` titik penerima lintas `4` distrik) menggunakan **model propagasi bunyi dan penjumlahan energi linear dengan konstanta nominal sintetis**. Proyek ini **bukan** peta kebisingan kota nyata, **bukan** pemodelan akustik 3D penuh, dan **tidak membuat klaim dampak kesehatan maupun standar baku mutu legal**. Ambang kriteria `c1`–`c17` dikunci **sebelum** eksekusi penuh `15.360` skenario.

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day010f` (Hari 10, sesi `f`)
- **Tanggal**: `2026-11-29` (WITA)
- **Topik**: Atlas Paparan Kebisingan Perkotaan Sintetis **Kota Senandika** dalam Go Stdlib Murni (`UrbanNoiseAtlas`, 64 Tahap `S01`–`S64`): Propagasi Multi-Sumber, Agregasi Energi Linear & Lantai Bunyi, `8` Blok Waktu Diurnal, Okupansi Berbobot, `5` Paket Mitigasi Beranggaran Setara (`120` unit), `15.360` Skenario Faktorial Paralel, Ensemble CRN `32 × 128`, dan Pemerataan Distrik
- **Jenis**: `sim` (sesi bebas; bebas duplikasi dari `day001`–`day010e`; [`docs/ROADMAP.md`](../../docs/ROADMAP.md) tidak diubah)
- **Cek Duplikasi**: `rg` atas `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` mengonfirmasi nol proyek paparan kebisingan perkotaan maupun propagasi bunyi multi-sumber.
- **Bahasa**: Go murni (`go1.27.4`, `stdlib` saja tanpa modul eksternal).
- **Lokasi Proyek**: [`projects/go/day010f_urban_noise_atlas_go`](../../projects/go/day010f_urban_noise_atlas_go)
- **Metrik Eksekusi Penuh (`WORKERS=4`, setelah optimasi tabel propagasi, berbagi medan `(Ti,Ni,Mi,Wi)` di `RunFactorial`, & SVG paralel)**: `3.103` baris Go efektif, `64` tahap (`S01`–`S64`) + `selftest` + paritas `1/2/4` tuntas dalam **`3.9571 s` median** (`MAD = 0.0552 s`, turun **`-88.41%`** dari median baseline `34.1440 s` `MAD = 0.4120 s`; `S60` `4.8761 s -> 0.0763 s` **`-98.44%`**; `S51` `4.0827 s -> 2.5335 s` **`-37.95%`**; `S41` `3.4668 s -> 0.0675 s` **`-98.05%`**), memancarkan `16.578` berkas keluaran (`15.488` CSV termasuk `15.360` skenario faktorial & `64` trace 8-blok, `1.088` SVG tulisan tangan valid XML maks `7.416 B <= 15.360 B`, [`atlas_index.html`](../../outputs/day010f/atlas_index.html) ber-`2.176` tautan utuh, dan [`results.json`](../../outputs/day010f/results.json)), muatan komitmen `8.28 MiB` (`<= 30 MB`), **`17/17` kriteria `tercapai`**, `vacuous_flags = []`, seluruh `16.575` berkas ilmiah & visual **100% *byte-identical***, determinisme `1b5e1e4c54e1d96b` & `worker_hash = 1c17a2e53472875a` identik lintas `1/2/4` worker dan eksekusi ulang.

## 2. Masalah dan Tujuan

1. **Mengukur paparan gabungan dari banyak sumber jalan dan sumber tetap**: Menggabungkan emisi `24` segmen jalan dan `8` sumber tetap pada `64` titik penerima melalui energi linear ($E = 10^{L/10}$) dengan lantai bunyi eksplisit $L_{\text{floor}} = 35\text{ dB}$, bukan penjumlahan dB langsung.
2. **Menangkap dinamika siang/malam dan bobot okupansi**: Mengevaluasi `8` blok waktu × 3 jam (`L_day_eq`, `L_night`, `L_max`, jam di atas ambang studi `55 dB`, dan indeks paparan berbobot okupansi × populasi).
3. **Membandingkan `5` paket mitigasi beranggaran setara (`120` unit)**: Menguji `M0 Baseline` (`0`), `M1 SpeedControl` (`120`), `M2 LowNoiseSurface` (`120`), `M3 CorridorBarrier` (`120`), dan `M4 CombinedBalanced` (`120`) pada `15.360` skenario dan `32 × 128` replikasi CRN.

## 3. Apa yang Dikerjakan Proyek

- **A — Fondasi (`S01`–`S08`)**: Konfigurasi & satuan, benih SplitMix64, peta `24` jalan + `8` sumber tetap, skema CSV, daftar parameter sintetis, *fixture* jarak titik-ke-segmen, *fixture* agregasi energi linear (+`3.0096 dB` untuk dua sumber sama kuat, `35.0 dB` untuk sumber nol), dan `selftest`.
- **B — Sumber & Propagasi (`S09`–`S18`)**: `8` profil lalu lintas diurnal, `8` sumber tetap, jarak penerima-sumber, redaman jarak (silindris sintetis jalan vs sferis titik + serapan udara `2.5 dB/km`), *screening* bangunan (`<= 4.5 dB`), faktor angin (`±2.2 dB`), peta `64` penerima, kontrol nol sumber, pemeriksaan rentang, dan ringkasan profil.
- **C — Level Bunyi & Okupansi (`S19`–`S28`)**: Daya emisi jalan & tetap, tabel energi linear, penskalaan penjumlahan dB, lantai bunyi `35 dB`, `8` blok waktu, `4` peta okupansi, metrik paparan, *fixture* agregasi diurnal, *fixture* pemerataan distrik, dan audit dimensi.
- **D — Mitigasi Beranggaran Setara (`S29`–`S38`)**: Spesifikasi `5` paket (`M0..M4`), paritas biaya `120.0`, evaluasi masing-masing paket, pemeriksaan arah efek, sensitivitas jarak, dan ringkasan `4` distrik.
- **E — Grid Faktorial `15.360` Skenario (`S39`–`S48`)**: Generator `8 × 4 × 5 × 4 × 3 × 8 = 15.360` skenario paralel, penulisan `15.360` CSV (`out/scenarios/`), agregasi rezim, atribusi sumber jalan vs tetap, peta panas, analisis malam, *trade-off* distrik (`s47_district_tradeoffs.csv`), dan peringkat skenario.
- **F — Ensemble CRN (`S49`–`S56`)**: `32` sentinel × `2` trace (intervensi + baseline `M0` = `64` trace), replikasi CRN `32 × 128 = 4.096` set guncangan berpasangan, CI 95%, kontras `M1..M4 - M0`, sensitivitas lalu lintas & angin, serta konvergensi $1/\sqrt{N}$.
- **G — Atlas & Audit (`S57`–`S64`)**: `1.088` SVG valid XML (`<= 15 KB`, mencakup keluarga `E1..E8`), galeri [`atlas_index.html`](../../outputs/day010f/atlas_index.html), paritas `workers = 1, 2, 4`, kriteria `c1`–`c17`, dan [`results.json`](../../outputs/day010f/results.json).

## 4. Uraian Kode

| Berkas | Peran & Simbol Utama |
|---|---|
| [`main.go`](../../projects/go/day010f_urban_noise_atlas_go/main.go) | CLI (`selftest`, `run`, `workers <N>`, `lines`), penghitung baris Go efektif, cek paritas `1/2/4` |
| [`config.go`](../../projects/go/day010f_urban_noise_atlas_go/config.go) | Konstanta sintetis (`NoiseFloorDB=35`, `StudyThreshDB=55`, `EqualBudgetCap=120`) & 6 faktor grid |
| [`geometry.go`](../../projects/go/day010f_urban_noise_atlas_go/geometry.go) | `BuildKotaSenandika` (`24` jalan, `8` sumber tetap, `64` penerima), `PointToSegmentDist`, `SegmentsIntersect` |
| [`acoustics.go`](../../projects/go/day010f_urban_noise_atlas_go/acoustics.go) | `LinearEnergyFromDB`, `DBFromLinearEnergy`, `SumDBViaLinearEnergy`, `RoadEmissionDB`, `DistanceAttenDB`, `WindCorrectionDB` |
| [`scenario.go`](../../projects/go/day010f_urban_noise_atlas_go/scenario.go) | `RunSimulation`, `BuildFactorialJobs`, `RunFactorial`, `WriteScenarioBatch` (`strconv` buffer) |
| [`report.go`](../../projects/go/day010f_urban_noise_atlas_go/report.go) | `ComputeSourceAttribution`, `ReceiverBandHistogram`, `RankScenariosByDayEq`, `EvaluateDistrictTradeoffs` |
| [`rng.go`](../../projects/go/day010f_urban_noise_atlas_go/rng.go) & [`stats.go`](../../projects/go/day010f_urban_noise_atlas_go/stats.go) | `SplitMix64`, `SampleCRNShock`, `ParallelMap`, `CI95`, `MedianIQR`, `JainEquity`, `GiniCoeff` |
| [`svg.go`](../../projects/go/day010f_urban_noise_atlas_go/svg.go) & [`io.go`](../../projects/go/day010f_urban_noise_atlas_go/io.go) | Renderer SVG `E1..E8`, `ValidateXML`, `BuildGalleryHTML`, `WriteCSV` (`vacuous_flags`), `WriteResultsJSON` |
| [`selftest.go`](../../projects/go/day010f_urban_noise_atlas_go/selftest.go) & [`selftest_test.go`](../../projects/go/day010f_urban_noise_atlas_go/selftest_test.go) | `RunSelftest` & unit tests (`TestSelftest`, `TestWorkerParitySmall`, `TestAcousticsAndAttribution`, `TestCRNPairedConsistency`) |
| [`stages_ad.go`](../../projects/go/day010f_urban_noise_atlas_go/stages_ad.go) & [`stages_eg.go`](../../projects/go/day010f_urban_noise_atlas_go/stages_eg.go) | `64` tahap `S01`–`S64`, `15.360` CSV skenario, `32 × 128` CRN, `1.088` SVG, & audit `c1`–`c17` |

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["Master Seed (SplitMix64)"] --> A["A-B: S01-S18 Geometri 24 Jalan + 8 Tetap + 64 Penerima"]
  A --> B["C-D: S19-S38 Energi Linear, 8 Blok Diurnal & 5 Mitigasi (120u)"]
  B --> C["E: S39-S48 15.360 Skenario Paralel & Atribusi Sumber"]
  C --> D["F: S49-S56 32 Sentinel x 128 CRN & Kontras Berpasangan"]
  D --> E["G: S57-S64 1.088 SVG (<=15KB), Galeri, Parity 1/2/4 & Audit"]
```

## 6. Target Proyek

1. Mensimulasikan paparan kebisingan multi-sumber (`24` segmen jalan + `8` sumber tetap) pada `64` penerima di `4` distrik Kota Senandika across `8 × 4 × 5 × 4 × 3 × 8 = 15.360` skenario faktorial paralel dan `32 × 128` ensemble CRN.
2. Menjamin ketepatan agregasi energi linear, lantai bunyi `35.0 dB`, paritas anggaran `120.0` unit, serta determinisme `1/2/4` worker.
3. Menghasilkan `>= 15.360` CSV skenario, `>= 1.024` SVG valid XML (`<= 15 KB`), `>= 16.500` berkas total, `vacuous_flags = []`, dan `3.000–5.000` baris Go efektif.

## 7. Status Pencapaian

Ringkasan dari [`outputs/day010f/results.json`](../../outputs/day010f/results.json): **17/17 `tercapai`**, **0 `sebagian`**, **0 `belum tercapai`**, `vacuous_flags = []`.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `c1`–`c3` | `tercapai` | `invalid_dist_nan=0`, `err=1.78e-15 dB`, dua sumber sama kuat `+3.0096 dB` |
| `c4`–`c6` | `tercapai` | `mono=true` (sumber & barrier), sumber nol kembali ke `35.00 dB` |
| `c7`–`c9` | `tercapai` | `budget_eq=true (120.0)`, `diurnal_err=0.00e+00 dB`, `equity_ok=true` |
| `c10`–`c11` | `tercapai` | `reps=128`, paritas `1/2/4` worker `1c17a2e53472875a`, `repeat=true` |
| `c12`–`c14` | `tercapai` | `15360` CSV, `1088` SVG (`max=7416 B <= 15360 B`), `16578` berkas, `broken=0`, `flags=0` |
| `c15`–`c17` | `tercapai` | `synthetic=true`, `go_lines=3019`, `selftest_ok=true` |

## 8. Pemisahan Fakta, Asumsi, Hasil, dan Batas Model

- **FAKTA**: Seluruh kode Go berada di [`projects/go/day010f_urban_noise_atlas_go`](../../projects/go/day010f_urban_noise_atlas_go) (`3.019` baris efektif, `go test ./...` & `go vet ./...` lulus) dan seluruh berkas keluaran diaudit tanpa `vacuous_flags`.
- **ASUMSI**: Geometri kota `[0, 2400 m]²`, emisi jalan `RoadEmissionDB`, serapan udara `2.5 dB/km`, *screening* bangunan `<= 4.5 dB`, koreksi angin `±2.2 dB`, lantai bunyi `35.0 dB`, ambang studi `55 dB`, serta biaya `120.0` unit seluruhnya bersifat **asumsi sintetis** ([`s05_synthetic_assumptions.csv`](../../projects/go/day010f_urban_noise_atlas_go/out/s05_synthetic_assumptions.csv)).
- **HASIL**:
  - **Keseluruhan (`15.360` skenario, [`s43_regime_aggregates.csv`](../../projects/go/day010f_urban_noise_atlas_go/out/s43_regime_aggregates.csv))**: Rata-rata `L_day_eq = 62.68 dB` (median `63.10 dB`, IQR `1.93 dB`), `L_night = 59.54 dB`, `occ_exposure_idx = 61.51 dB`, `hours_above_55 = 22.43 h`, disparitas distrik `2.05 dB`.
  - **Atribusi Sumber ([`s44_source_attribution.csv`](../../projects/go/day010f_urban_noise_atlas_go/out/s44_source_attribution.csv))**: Pada `M0`, jalan raya menyumbang `98.09%` energi linear (segmen puncak `R07` `13.31%`), sumber tetap `1.79%` (`F04` `0.81%`), dan lantai bunyi `0.12%`.
  - **Trade-off Mitigasi Beranggaran Setara (tanpa pemenang tunggal)**: `M3` (*CorridorBarrier*) mencapai rata-rata `L_day_eq` terendah (`62.16 dB`, `-25.65%` energi linear) dan disparitas terendah (`1.54 dB`), namun memperbaiki paling sedikit penerima (`38.79 / 64`); `M1` (*SpeedControl*) mencapai `occ_exposure_idx` terendah (`61.17 dB`) dan penerima membaik terbanyak (`60.19 / 64`, `-23.22%` energi); `M2` (*LowNoiseSurface*) memberi jam `> 55 dB` terendah (`22.16 h`, `56.02 / 64` membaik); `M4` (*CombinedBalanced*) memberi penurunan terbesar di `D1_BaratLaut` (`-1.22 dB` pada [`s47_district_tradeoffs.csv`](../../projects/go/day010f_urban_noise_atlas_go/out/s47_district_tradeoffs.csv)).
  - **Okupansi & Angin**: `O1` (*SchoolDaytimeFocus*) mencatat `occ_idx` tertinggi (`62.13 dB`) dibanding `O3` (`61.01 dB`); angin barat-ke-timur `W1` memperlebar disparitas distrik `+51%` (`1.86 -> 2.80 dB`).
- **BATAS MODEL**: Propagasi 2D sintetis tanpa pantulan fasad ganda, tanpa meteorologi inversi suhu, dan tanpa klaim kesehatan/regulasi nyata.

## 9. Landasan Teori & Konsep Terkait Kode (`>= 12`)

1. **Level Sumber Sintetis Jalan & Tetap**: `RoadEmissionDB` (`acoustics.go`), `FixedSource` (`geometry.go`), diaudit di `S19`.
2. **Redaman Jarak Silindris vs Sferis & Serapan Udara**: `DistanceAttenDB` (`acoustics.go`), diaudit di `S12`, `S37`.
3. **Difraksi / Screening Bangunan & Barrier Koridor**: `BaseScrDB` & `CrossBar` (`geometry.go`), `SegmentsIntersect`, diaudit di `S13`.
4. **Koreksi Propagasi Angin Berarah**: `WindCorrectionDB` (`acoustics.go`), diaudit di `S14`, `S55`.
5. **Konversi Energi Linear**: `LinearEnergyFromDB` ($E = 10^{L/10}$) di `acoustics.go` (`S20`).
6. **Penjumlahan Logaritmik via Energi Linear**: `SumDBViaLinearEnergy` ($10\log_{10}(\sum E_s)$) di `acoustics.go` (`S07`, `S21`).
7. **Lantai Bunyi Eksplisit**: `NoiseFloorDB = 35.0 dB` mencegah $\log_{10}(0)$ pada kasus sumber nol (`S16`, `S22`).
8. **Agregasi Waktu Diurnal Berbobot Durasi**: `L_day_eq` (`24 h`) & `L_night` (`9 h` pada `B0, B1, B7`) di `scenario.go` (`S23`, `S26`).
9. **Paparan Berbobot Okupansi & Populasi**: `OccupancyProfiles` × `PopWeightMaps` × jenis penerima (`RecvSchool`, `RecvResidential`, `RecvMixed`) di `scenario.go` (`S24`–`S25`).
10. **Mitigasi Beranggaran Setara (`120` unit)**: `Mitigations` (`M0..M4`) di `config.go` (`S29`–`S36`).
11. **Common Random Numbers (CRN) & Interval Kepercayaan**: `SampleCRNShock` (`rng.go`) & `CI95` (`stats.go`) pada `32 × 128` replikasi (`S51`–`S53`).
12. **Pemerataan Distrik (Disparitas, Jain & Gini) & Paralelisme Deterministik**: `JainEquity`, `GiniCoeff` (`stats.go`) & `ParallelMap` (`rng.go`) lintas `1/2/4` worker (`S47`, `S63`).

## 10. Kesimpulan

- [`projects/go/day010f_urban_noise_atlas_go`](../../projects/go/day010f_urban_noise_atlas_go) (`3.019` baris efektif, `go test ./...` lulus) menuntaskan `64` tahap dengan **`16.578` berkas** (`15.360` CSV skenario, `64` trace, `63` CSV tahap, `1` CSV besar ter-gitignore, `1.088` SVG XML valid maks `7.416 B`, [`atlas_index.html`](../../outputs/day010f/atlas_index.html), dan [`results.json`](../../outputs/day010f/results.json)), `8.28 MiB` muatan commit, `vacuous_flags = []`, paritas `1/2/4` worker `1c17a2e53472875a`, dan **`17/17` kriteria `tercapai`**.

## 11. Referensi dan Jejak Bukti

- **Tabel & Audit Utama**: [`s43_regime_aggregates.csv`](../../projects/go/day010f_urban_noise_atlas_go/out/s43_regime_aggregates.csv), [`s44_source_attribution.csv`](../../projects/go/day010f_urban_noise_atlas_go/out/s44_source_attribution.csv), [`s47_district_tradeoffs.csv`](../../projects/go/day010f_urban_noise_atlas_go/out/s47_district_tradeoffs.csv), [`s53_crn_contrasts.csv`](../../projects/go/day010f_urban_noise_atlas_go/out/s53_crn_contrasts.csv), [`s64_criteria_summary.csv`](../../projects/go/day010f_urban_noise_atlas_go/out/s64_criteria_summary.csv), dan [`outputs/figures/`](../../outputs/figures).
