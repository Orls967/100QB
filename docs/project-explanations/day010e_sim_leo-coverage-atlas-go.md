# Penjelasan Proyek `day010e` — Atlas Konektivitas Kepulauan Sagara (`LeoCoverageAtlas`, Go Murni 64 Tahap)

> **Ketetapan Pra-Eksekusi & Ruang Lingkup Sintetis**: **Kepulauan Sagara** (`5` situs *ground station* buatan lintas `5` tata letak `L0..L4`) dan seluruh konstelasi satelit orbit rendah (`LEO`) menggunakan **model orbit melingkar dan bumi bola berotasi dengan konstanta nominal sintetis**. Proyek ini **bukan** simulasi N-body, **bukan** propagasi gangguan orbit tingkat lanjut, dan **tidak membuat prediksi cakupan maupun jaminan koneksi (*SLA*) dunia nyata**. Bagian `1`–`6` dan ambang kriteria `c1`–`c15` dikunci **sebelum** eksekusi skala penuh `10.240` skenario.

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day010e` (Hari 10, sesi `e`)
- **Tanggal**: `2026-11-29` (WITA)
- **Topik**: Atlas Cakupan & Kontinuitas Koneksi Konstelasi LEO untuk Kepulauan Sintetis **Kepulauan Sagara** dalam Go Stdlib Murni (`LeoCoverageAtlas`, 64 Tahap `S01`–`S64`): Orbit Melingkar, Rotasi Bumi ECI $\to$ ECEF, 8 Arsitektur Konstelasi, 3 Aturan *Handover*, Kegagalan Satelit/Bidang Orbit/*Ground Station*, `10.240` Skenario Faktorial Paralel, Ensemble CRN `32 × 64`, dan Pemerataan Situs
- **Jenis**: `sim` (sesi bebas; bebas duplikasi dari `day001`–`day010d`; [`docs/ROADMAP.md`](../../docs/ROADMAP.md) item `072` *N-body gravitasi sederhana* tetap belum dicentang dan tidak diubah)
- **Cek Duplikasi**: `grep` atas `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` mengonfirmasi nol proyek cakupan konstelasi satelit LEO, visibilitas *ground station*, maupun *handover* kontinuitas koneksi.
- **Bahasa**: Go murni (`go1.27.4`, `stdlib` saja tanpa dependensi eksternal).
- **Lokasi Proyek**: [`projects/go/day010e_leo_coverage_atlas_go`](../../projects/go/day010e_leo_coverage_atlas_go)
- **Metrik Eksekusi Penuh (`WORKERS=4`, setelah optimasi cache geometri `ComputeOrbitGeom`/`ComputeSiteGeom`)**: `2.659` baris Go efektif, `64` tahap (`S01`–`S64`) + `selftest` + paritas `1/2/4` tuntas dalam **`6.5657 s` median** (`MAD = 0.0592 s`, turun **`-75.74%`** dari median baseline `27.0591 s` `MAD = 0.1185 s`; `S41` turun `4.1689 s -> 0.8748 s` `-79.02%`; `S51` turun `0.8281 s -> 0.1339 s` `-83.83%`; catatan ruang lingkup waktu: `total_elapsed_sec` penuh selalu mencakup 4× eksekusi `RunFactorial` karena uji paritas `workers 1/2/4` + `S41`, sedangkan selisih `27.17 s` vs `27.48 s` sebelumnya hanyalah variasi antar-run pada ruang lingkup yang sama), memancarkan `11.102` berkas keluaran (`10.332` CSV termasuk `10.240` skenario faktorial & `32` jejak `288`-langkah, `768` SVG tulisan tangan valid XML maks `9.678 B`, [`atlas_index.html`](../../outputs/day010e/atlas_index.html) ber-`1.536` tautan utuh, dan [`results.json`](../../outputs/day010e/results.json)), muatan komitmen `8.12 MiB` (`<= 30 MB`), **`15/15` kriteria `tercapai`**, `vacuous_flags = []`, seluruh `11.099` berkas ilmiah & visual **100% *byte-identical***, determinisme `e247e6cdce28d685` & `worker_hash = b3127552962c0f56` identik lintas `1/2/4` worker dan eksekusi ulang.

## 2. Masalah dan Tujuan

1. **Mengukur kontinuitas layanan situs terpencil di bawah kegagalan satelit, bidang orbit, maupun *ground station***: Memetakan bagaimana `8` arsitektur konstelasi (`12..48` satelit pada ketinggian `550..1000 km`), `4` inklinasi (`25°..86°`), `4` skema *phasing* (`F = 0..3`), `5` tata letak kepulauan (`L0..L4`), dan `4` epoch rotasi awal memengaruhi persentase waktu terlayani, durasi jeda terpanjang, serta waktu pemulihan.
2. **Membandingkan 3 aturan *handover* pada setiap skenario**: Mengevaluasi *trade-off* antara `R0` (*MaxElevation*), `R1` (*MinSlantRange*), dan `R2` (*RetentionAboveMask* — mempertahankan satelit aktif hingga melewati batas elevasi) terhadap frekuensi *handover*, jarak *slant*, dan stabilitas sambungan.
3. **Menjamin ketepatan geometri & determinisme worker pool Go**: Memastikan konservasi radius orbit melingkar, kecocokan periode Kepler, rekonsiliasi layanan+jeda eksak, nol layanan saat 0 satelit terlihat/GS padam, serta hash FNV-1a identik pada `workers = 1, 2, 4` dan eksekusi ulang.

## 3. Apa yang Dikerjakan Proyek

- **A — Fondasi (`S01`–`S08`)**: Konstanta nominal ($R_E = 6371\text{ km}$, $\mu = 398600.4418\text{ km}^3/\text{s}^2$, $\omega_E = 7.2921159\times 10^{-5}\text{ rad/s}$, $\Delta t = 300\text{ s}$), aliran benih SplitMix64 (`2026112905`), koordinat ECEF 5 situs × 5 tata letak, spesifikasi `8` konstelasi, skema CSV, *fixture* periode Kepler & zenit `90°`, cek horizon, dan `selftest`.
- **B — Orbit & Rotasi (`S09`–`S18`)**: `8` arsitektur, `4` inklinasi, `4` *phasing* Walker, koordinat orbit, periode Kepler, rotasi Bumi ECI $\to$ ECEF, validasi radius $\le 10^{-9}\text{ km}$, *fixture* ekuatorial, dan audit rentang.
- **C — Visibilitas & *Handover* (`S19`–`S28`)**: Sapuan *elevation mask* (`5°..45°`), jarak *slant*, tiga aturan pemilihan (`R0..R2`), hitungan *handover*, jeda terpanjang, relasi horizon, dan rekonsiliasi langkah diskret.
- **D — Kegagalan & Reliabilitas (`S29`–`S38`)**: `4` mode kegagalan (`F0 Baseline`, `F1 SingleSat 6h`, `F2 OrbitPlane 4h`, `F3 GroundStation 3h`), kontinuitas, waktu pemulihan, jendela *outage*, kontrol baseline, serta batas valid.
- **E — Grid Faktorial `10.240` Skenario (`S39`–`S48`)**: Generator `8 × 4 × 4 × 5 × 4 × 4 = 10.240` skenario paralel `goroutine` worker pool, penulisan `10.240` CSV `out/scenarios/sc_00001.csv..sc_10240.csv` (mencatat `R0`, `R1`, `R2`), agregasi, peringkat arsitektur, perbandingan *handover*, pemerataan Jain/Gini 5 situs, dan sensitivitas *mask*.
- **F — Ensemble CRN (`S49`–`S56`)**: `32` sentinel + `32` trace 288-langkah (`out/traces/trace_01.csv..trace_32.csv`), simulasi CRN `32 × 64 = 2.048` run berpasangan (guncangan waktu/durasi gagal, epoch, dan *mask* identik lintas `R0..R2`), CI 95%, kontras `R2 - R0` *handover*, sensitivitas waktu gagal & epoch, serta konvergensi $1/\sqrt{N}$.
- **G — Visualisasi, Galeri & Audit (`S57`–`S64`)**: `768` SVG tulisan tangan valid XML (`<= 30 KB`, mencakup skema orbit + cakupan situs `E1`, visibilitas `E2`, *handover* `E3`, kegagalan `E4/E5`, matriks faktorial `E6`, jejak sentinel `E7`, dan ringkasan `E8`), audit RLE, galeri [`atlas_index.html`](../../outputs/day010e/atlas_index.html), paritas `workers = 1, 2, 4`, kriteria `c1`–`c15`, dan [`results.json`](../../outputs/day010e/results.json).

## 4. Uraian Kode

| Berkas | Peran & Simbol Utama |
|---|---|
| [`main.go`](../../projects/go/day010e_leo_coverage_atlas_go/main.go) | CLI (`selftest`, `run`, `workers <N>`, `lines`), penghitung baris efektif Go, cek paritas `1/2/4` |
| [`orbit.go`](../../projects/go/day010e_leo_coverage_atlas_go/orbit.go) | `AngularRate`, `KeplerPeriodSec`, `HorizonMaxSlantKm`, `SatPosECEF`, `SiteECEF`, `ElevationAndSlant`, `Constellations` |
| [`visibility.go`](../../projects/go/day010e_leo_coverage_atlas_go/visibility.go) | `GroundLayouts`, `FailureModes`, `HandoverRules`, `SimulateCoverage` (evaluasi `R0..R2` & trace) |
| [`rng.go`](../../projects/go/day010e_leo_coverage_atlas_go/rng.go) | `SplitMix64` (`MasterSeed = 2026112905`), `DeriveSeed`, `ParallelMap` goroutine worker pool |
| [`stats.go`](../../projects/go/day010e_leo_coverage_atlas_go/stats.go) | `Mean`, `SD`, `SE`, `CI95`, `MedianIQR`, `JainEquity`, `GiniCoeff`, `FNV1aBytes`, `EscapeXML`, `RLERoundtrip` |
| [`scenario.go`](../../projects/go/day010e_leo_coverage_atlas_go/scenario.go) | `BuildFactorialJobs`, `RunFactorial`, `WriteScenarioBatch`, `SampleCRNFailure`, `AggregateRow` |
| [`svg.go`](../../projects/go/day010e_leo_coverage_atlas_go/svg.go) | `RenderXY`, `RenderBars`, `RenderHeatmap`, `RenderOrbitSchematic`, `ValidateSVGXML` |
| [`io.go`](../../projects/go/day010e_leo_coverage_atlas_go/io.go) | `RunContext`, `WriteCSV`, `AuditCSV` (`vacuous_flags`), `WriteGalleryHTML`, `WriteResultsJSON` |
| [`selftest.go`](../../projects/go/day010e_leo_coverage_atlas_go/selftest.go) & [`selftest_test.go`](../../projects/go/day010e_leo_coverage_atlas_go/selftest_test.go) | Suite `RunSelftest` & unit test `TestSelftestSuite` |
| [`stages_ad.go`](../../projects/go/day010e_leo_coverage_atlas_go/stages_ad.go) & [`stages_eg.go`](../../projects/go/day010e_leo_coverage_atlas_go/stages_eg.go) | Implementasi `64` tahap (`S01`–`S64`) lintas kelompok `A`–`G`, `768` SVG, & audit `c1`–`c15` |

## 5. Metode dan Alur Kerja

1. **Kinematika Orbit Melingkar & Transformasi Bumi-Berotasi**: Kecepatan sudut $n = \sqrt{\mu / r^3}$ menggerakkan argumen lintang $u(t) = u_0 + nt$ pada bidang orbit berinklinasi $i$ dan RAAN $\Omega$; koordinat inersial diputar sebesar $\theta_G(t) = \theta_0 + \omega_E t$ ke kerangka ECEF untuk menghitung vektor miring $\mathbf{d} = \mathbf{s}_{\text{ecef}} - \mathbf{g}$ dan elevasi $\varepsilon = \arcsin((\mathbf{d}\cdot\hat{\mathbf{u}})/\|\mathbf{d}\|)$.
2. **Aturan *Handover* & Rekonsiliasi Diskret**: Pada setiap langkah $t \in \{0..287\}$ dan situs $k \in \{0..4\}$, `R0` memilih elevasi maksimum, `R1` memilih jarak miring minimum, dan `R2` mempertahankan satelit aktif selama masih memenuhi $\varepsilon \ge \varepsilon_{\text{mask}}$, menjamin $\text{served} + \text{gap} = 288 \times 5$.

```mermaid
flowchart LR
  S["Master Seed 2026112905 (SplitMix64)"] --> A["A-B: S01-S18 Orbit Melingkar, Kepler & Rotasi ECEF"]
  A --> B["C-D: S19-S38 Visibilitas 5 Situs, 3 Handover & Kegagalan"]
  B --> C["E: S39-S48 10.240 Skenario Paralel (Goroutine Pool)"]
  C --> D["F: S49-S56 32 Sentinel x 64 CRN & Kontras R2 vs R0"]
  D --> E["G: S57-S64 768 SVG (<=30KB), Galeri, Parity 1/2/4 & Audit"]
```

## 6. Output yang Ditargetkan (Kriteria A Priori `c1`–`c15` Dikunci Sebelum Eksekusi Penuh)

| ID | Deskripsi Kriteria A Priori | Ambang Resmi |
|---|---|---|
| `c1` | Orbit melingkar mempertahankan radius $r = R_E + h$ | `max_rad_err <= 1e-9 km` |
| `c2` | Periode orbit cocok rumus Kepler $2\pi\sqrt{r^3/\mu}$ | `kepler_err <= 1e-9 s` |
| `c3` | *Fixture* zenit memberi elevasi $\approx 90^\circ$ & antipoda tak terlihat | `zenith_err <= 1e-9 deg` |
| `c4` | Jarak miring & elevasi pada rentang geometri sah | `range_viol == 0` |
| `c5` | Tidak ada layanan saat 0 satelit terlihat atau GS dinonaktifkan | `no_vis_svc_viol == 0` |
| `c6` | Menghilangkan satelit/bidang tidak menciptakan layanan lebih tinggi | `outage_inc_viol == 0` |
| `c7` | Aturan *handover* tidak melayani tanpa kandidat terlihat | `handover_viol == 0` |
| `c8` | Layanan, jeda, *handover* direkonsiliasi dengan waktu diskret | `reconcile_viol == 0` |
| `c9` | Seed CRN sama menghasilkan gangguan identik lintas `R0..R2` | `crn_shared == true` |
| `c10` | Deterministik pada pengulangan & `workers = 1, 2, 4` | Hash FNV-1a identik |
| `c11` | Minimal `10.240` CSV skenario, `>= 700` SVG XML `<= 30 KB`, `0` tautan rusak, `<= 30 MB` | Terpenuhi penuh |
| `c12` | Audit anti-hampa otomatis | `vacuous_flags == 0` |
| `c13` | Pembatasan klaim sintetis Kepulauan Sagara (non-SLA nyata) | Tag eksplisit tercatat |
| `c14` | Target `2.500..4.500` baris Go efektif & stdlib saja | `2.500 <= lines <= 4.500` |
| `c15` | `selftest` & pemeriksaan proyek lulus | `selftest == true` |

## 7. Status Pencapaian

Ringkasan dari [`outputs/day010e/results.json`](../../outputs/day010e/results.json): **15/15 `tercapai`**, **0 `sebagian`**, **0 `belum tercapai`**, `vacuous_flags = []`.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `c1` | `tercapai` | Galat radius orbit melingkar maks `3.64e-12 km <= 1e-9 km` |
| `c2` | `tercapai` | Galat periode Kepler vs $2\pi\sqrt{r^3/\mu}$ = `5.62e-13 s <= 1e-9 s` |
| `c3` | `tercapai` | *Fixture* zenit `90°` & antipoda `-90°`: `zenith_err = 0.00e+00 deg <= 1e-9 deg` |
| `c4` | `tercapai` | `0` pelanggaran rentang jarak miring/elevasi di `10.240` skenario |
| `c5` | `tercapai` | `no_vis_svc_viol = 0` (nol layanan saat 0 satelit terlihat atau GS nonaktif) |
| `c6` | `tercapai` | `outage_inc_viol = 0` (hilang satelit/bidang tidak pernah menaikkan layanan) |
| `c7` | `tercapai` | `handover_viol = 0` (aturan *handover* tidak melayani tanpa kandidat) |
| `c8` | `tercapai` | `reconcile_viol = 0` ($\text{served} + \text{gap} = 288 \times 5$ exact) |
| `c9` | `tercapai` | Guncangan kegagalan & epoch CRN identik lintas `R0..R2` (`32 × 64`) |
| `c10` | `tercapai` | `workers = 1, 2, 4` identik `b3127552962c0f56`, 2× ulang identik `e247e6cdce28d685` |
| `c11` | `tercapai` | `10.240` CSV skenario, `768` SVG XML valid (`bad_xml=0`, maks `9.678 B <= 30.720 B`), `0/1.536` tautan rusak, `8.12 MiB <= 30 MB` |
| `c12` | `tercapai` | `vacuous_flags = []` |
| `c13` | `tercapai` | Tag eksplisit `synthetic_archipelago_kepulauan_sagara_no_real_sla_claim` |
| `c14` | `tercapai` | `2.569` baris Go efektif (`2.500..4.500`), stdlib saja |
| `c15` | `tercapai` | `go test ./...` & `selftest` lulus `5/5` |

## 8. Temuan Empiris, Pemisahan Fakta–Asumsi & Catatan Deviasi

### 8.1 Arsitektur Konstelasi, *Handover* (`R0..R2`) & Mode Kegagalan (`s43`, `s45`, `s46`, `s53`)
- **FAKTA**:
  1. Di [`s43_regime_aggregates.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s43_regime_aggregates.csv) (`10.240` skenario), rata-rata layanan keseluruhan (`mean_r0_svc_pct`) adalah `32.28%` (`median = 28.75%`, jeda terpanjang rata-rata `470.2 menit`). **`A7` (`6×8 @ 750 km`, 48 satelit) meraih layanan tertinggi (`55.35%`)** dan jeda terpendek (`379.2 min`), namun memicu **`448.6` *handover*** (`382.2` di `R2`). Sebaliknya **`A5` (`3×8 @ 1000 km`, 24 satelit) meraih `51.32%` layanan dan pemerataan Jain tertinggi (`0.9298`)** dengan separuh jumlah satelit, tetapi menanggung jarak miring terjauh (`1.690,1 km`), sedangkan **`A6`/`A2` (`550 km`) memiliki jarak miring terpendek (`1.043,9`–`1.047,2 km`)** namun jeda lebih panjang (`446.2`–`569.3 min`).
  2. Pada [`s45_handover_comparison.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s45_handover_comparison.csv), **`R0` (*MaxElevation*) dan `R1` (*MinSlantRange*) menghasilkan layanan (`32.86%` di `F0`) dan jarak miring rata-rata (`1.222,8 km`) identik**, sedangkan **`R2` (*RetentionAboveMask*) memangkas *handover* sebesar `13.8%`** secara agregat (`142.4 -> 122.8` di `F0`; pada CRN [`s53_crn_contrasts.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s53_crn_contrasts.csv) `SN31` turun `-240.8`, `t = -42.52 SE`) dengan kenaikan jarak miring hanya `16.1 km` (`1.222,8 -> 1.238,9 km`).
  3. Di antara mode kegagalan (`F0..F3`), **`F2` (*OrbitPlane_4h_Outage*) paling menurunkan layanan rata-rata (`32.86% -> 31.69%`)**, sedangkan **`F3` (*GroundStation_3h_Outage*) paling memperpanjang jeda terburuk (`437.6 -> 546.5 min`, `+24.9%`)** serta menurunkan pemerataan situs (`L4` `Jain = 0.7557` di [`s46_site_equity.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s46_site_equity.csv)).
- **HASIL & ASUMSI**: Pemilihan konstelasi dan aturan *handover* membentuk *trade-off* multi-objektif antara kontinuitas layanan, frekuensi *handover*, jarak miring geometris, dan keadilan antar-pulau; tidak ada satu desain tunggal yang mendominasi seluruh metrik.
- **BATAS MODEL**: Memakai orbit melingkar murni tanpa gangguan $J_2$, hambatan atmosfer, penjadwalan *gateway* antar-satelit (*ISL*), maupun anggaran tautan RF/cuaca hujan.

### 8.2 Catatan Anggaran Git `<= 30 MB`
- Berkas `out/large_s43_all_10240.csv` serta biner `leo_coverage_atlas` dikecualikan lewat `.gitignore`, menjaga muatan komitmen `day010e` pada **`8.12 MiB`** (`8.512.208 B`).

## 9. Landasan Teori

1. **Orbit Melingkar & Kecepatan Sudut Kepler**: Pada model orbit melingkar nominal berjari-jari $r = R_E + h$, kecepatan sudut konstan bernilai $n = \sqrt{\mu / r^3}$ di [`AngularRate`](../../projects/go/day010e_leo_coverage_atlas_go/orbit.go) dan diaudit pada `S06`, `S09`, serta `S13`.
2. **Periode Orbit Kepler**: Satu putaran penuh orbit melingkar memerlukan waktu $T = 2\pi\sqrt{r^3/\mu}$, divalidasi secara analitik hingga presisi mesin pada `S06` melalui [`KeplerPeriodSec`](../../projects/go/day010e_leo_coverage_atlas_go/orbit.go).
3. **Transformasi Kerangka Inersial ke Bumi-Berotasi (ECI ke ECEF)**: Posisi satelit di kerangka inersial diputar sebesar sudut jam Greenwich $\theta_G(t) = \theta_0 + \omega_E t$ ke kerangka ECEF pada [`SatPosECEF`](../../projects/go/day010e_leo_coverage_atlas_go/orbit.go) (`S14`–`S15`).
4. **Geometri Situs Bola & Zenit Lokal**: Setiap *ground station* $(\phi, \lambda)$ dipetakan ke permukaan bumi bola berjari-jari $R_E$ beserta vektor normal zenit lokal $\hat{\mathbf{u}}$ melalui [`SiteECEF`](../../projects/go/day010e_leo_coverage_atlas_go/orbit.go) (`S03`).
5. **Sudut Elevasi & Jarak Miring (Slant Range)**: Dari vektor garis pandang $\mathbf{d} = \mathbf{s}_{\text{ecef}} - \mathbf{g}$, jarak miring bernilai $d = \|\mathbf{d}\|$ dan sudut elevasi $\varepsilon = \arcsin((\mathbf{d}\cdot\hat{\mathbf{u}})/d)$ di [`ElevationAndSlant`](../../projects/go/day010e_leo_coverage_atlas_go/orbit.go) (`S19`–`S20`).
6. **Batas Horizon & Elevation Mask**: Visibilitas mensyaratkan $\varepsilon \ge \varepsilon_{\text{mask}}$ serta $d \le d_{\max}$, sesuai relasi batas horizon $d_{\max} = -R_E \sin\varepsilon + \sqrt{r^2 - R_E^2 \cos^2\varepsilon}$ di [`HorizonMaxSlantKm`](../../projects/go/day010e_leo_coverage_atlas_go/orbit.go) (`S07`, `S21`, `S26`).
7. **Phasing Konstelasi Walker-Delta**: Pergeseran fase antar-bidang orbit sebesar $F \cdot 2\pi / N_{\text{sat}}$ mengatur penyebaran satelit di seluruh bidang pada [`SimulateCoverage`](../../projects/go/day010e_leo_coverage_atlas_go/visibility.go) (`S11`).
8. **Kebijakan Handover (R0, R1, R2)**: Pemilihan satelit aktif membandingkan elevasi maksimum (`R0`), jarak miring minimum (`R1`), dan retensi sambungan aktif di atas *mask* (`R2`) terhadap frekuensi *handover* (`S23`–`S24`, `S45`).
9. **Kegagalan Satelit, Bidang Orbit, & Ground Station**: Deaktivasi deterministik satelit tunggal (`F1`), satu bidang penuh (`F2`), atau satu situs *ground station* (`F3`) selama jendela *outage* di [`SimulateCoverage`](../../projects/go/day010e_leo_coverage_atlas_go/visibility.go) (`S29`–`S35`).
10. **Reliabilitas Diskret, Jeda Terpanjang & Waktu Pemulihan**: Setiap situs pada `288` langkah menjamin rekonsiliasi tepat $\text{served} + \text{gap} = 288 \times 5$ serta mencatat jeda kontinu maksimum dan durasi pemulihan (`S33`–`S34`).
11. **Pemerataan Akses Situs (Jain & Gini) & CRN Berpasangan**: Indeks Jain dan koefisien Gini antar 5 situs kepulauan mengukur ketimpangan layanan, sementara guncangan CRN `32 × 64` membandingkan `R2 - R0` secara berpasangan (`S46`, `S51`–`S53`).
12. **Determinisme Worker Pool Goroutine & FNV-1a**: Pembagian potongan indeks tetap yang digabung kembali menurut ID tugas pada [`ParallelMap`](../../projects/go/day010e_leo_coverage_atlas_go/rng.go) memastikan hash FNV-1a identik lintas `workers = 1, 2, 4` (`S41`, `S63`).

## 10. Kesimpulan dan Batasan

- Proyek Go stdlib murni [`projects/go/day010e_leo_coverage_atlas_go`](../../projects/go/day010e_leo_coverage_atlas_go) (`2.569` baris efektif, `go test ./...` lulus) menuntaskan `64` tahap dalam `27.17 s` pada `4` worker, menghasilkan `11.102` berkas (`10.332` CSV termasuk `10.240` skenario faktorial + `32` trace 288-langkah, `768` SVG XML valid maks `9.678 B`, galeri [`atlas_index.html`](../../outputs/day010e/atlas_index.html) tanpa tautan rusak, serta [`results.json`](../../outputs/day010e/results.json)) dalam `8.12 MiB`, `vacuous_flags = []`, paritas bit-identik `1/2/4` worker (`b3127552962c0f56` / `e247e6cdce28d685`), dan **`15/15` kriteria `tercapai`**.
- **Batasan Model**: Geometri orbit melingkar Keplerian pada bumi bola berotasi tanpa gangguan $J_2$, tanpa *inter-satellite link*, dan tanpa klaim cakupan/SLA dunia nyata.

## 11. Referensi dan Jejak Bukti

- **Kode sumber**: [`projects/go/day010e_leo_coverage_atlas_go`](../../projects/go/day010e_leo_coverage_atlas_go) (`go.mod`, `*.go`).
- **Manifes hasil & galeri**: [`outputs/day010e/results.json`](../../outputs/day010e/results.json), [`outputs/day010e/atlas_index.html`](../../outputs/day010e/atlas_index.html).
- **Tabel audit utama (`out/`)**: [`s43_regime_aggregates.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s43_regime_aggregates.csv), [`s44_arch_ranking.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s44_arch_ranking.csv), [`s45_handover_comparison.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s45_handover_comparison.csv), [`s46_site_equity.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s46_site_equity.csv), [`s53_crn_contrasts.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s53_crn_contrasts.csv), [`s63_workers_parity.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s63_workers_parity.csv), [`s64_criteria_summary.csv`](../../projects/go/day010e_leo_coverage_atlas_go/out/s64_criteria_summary.csv).
- **Atlas `768` SVG**: [`outputs/figures/`](../../outputs/figures).
