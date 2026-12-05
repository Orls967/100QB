# SPEC.md — Hydria (`day016e_hydria_go`, Konsep S11, Skala 11e15)

## 1. Ruang Lingkup & Penyangkalan Sintetis

Proyek **Hydria** (`day016e_hydria_go`) adalah simulasi federasi energi pasang surut dan gelombang, paparan korosi aset, serta dispatch buffer-jaringan **100% sintetis** dalam Go 1.22+. Seluruh masukan energi (`energy-unit`), kerusakan korosi (`corrosion-point`), kapasitas konverter/kabel/buffer, parameter, benchmark, dan keluaran adalah **ASUMSI model sintetis**; **bukan** rancangan pembangkit, **bukan** data oseanografi nyata, dan **bukan** panduan operasi dunia nyata.

### Pembeda dari Tiga Sim Terbaru & Cek Tumpang Tindih
- `projects/python/day016d_logos_py` (Logos): pasangan bahasa, pembelajaran kompetensi jenuh, dan antrean review mutu.
- `projects/go/day016c_dugnad_go` (Dugnad): jadwal relawan, akumulasi/pemulihan kelelahan, dan dispatch panggilan darurat.
- `projects/cpp/day016b_stoa_cpp` (Stoa): pinjam-antar perpustakaan, salinan fisik, keausan buku, dan drift katalog.
- Tumpang tindih historis: `day013a_dujiangyan_c` memakai `E25_TidalGates` untuk menahan intrusi salinitas irigasi dan `day015a_hanse_c` memakai kedalaman pasang untuk dermaga. **`day016e_hydria_go`** memodelkan **forcing fase pasang siklik deterministik, tinggi gelombang Weibull & burst berklaster, akumulasi korosi melewati ambang ketersediaan, serta aliran energi graf berarah melalui kabel dan buffer ke jaringan**.

## 2. Skala `11e15` (Terkunci oleh SIM-10)

| Besaran | Nilai Terkunci |
|---|---:|
| Entitas | `1.020` (`ENT_0000`–`ENT_1019`) |
| Peran kanonis | `330` (`22` keluarga × `15` peran, tiap peran `>= 3` entitas) |
| Ekosistem | `30` (`34` entitas per ekosistem) |
| Skenario faktorial | `97.200` (`10 × 9 × 5 × 4 × 6 × 9`) |
| Pasangan berarah per skenario | `1.039.380` (`1020 × 1019`, `self_pairs == 0`) |
| Langkah waktu | `630` tick abstrak |
| Tahap | `165` (`S001`–`S165`, kelompok A–H) |
| Kriteria a priori | `15` (`C01`–`C15`) |
| SVG | `>= 6.555` berkas valid XML, `<= 15.360` byte, `>= 6` jenis grafik |
| Manifest logis | `>= 105.470` entri |
| Baris logika Go | `>= 2.775` (dilaporkan terpisah dari `total_lines`) |

## 3. Mekanisme Inti & Nama Fungsi Go Nyata (SIM-14)

1. **`ComputeTidalAndWaveInput`** (`internal/resource/resource.go`):
   - Sumber pasang memakai forcing siklik deterministik $\sin^2(\omega t + \phi)$ yang dimodulasi selubung *spring-neap* dan asimetri *flood-ebb* sesuai rezim `TID_0`–`TID_8`.
   - Sumber gelombang memakai sebaran Weibull($k, \lambda$) ditambah burst berklaster / kondisi tenang-badai bergantian sesuai rezim `WAV_0`–`WAV_4`.
2. **`AdvanceCorrosionAndMaintenance`** (`internal/corrosion/corrosion.go`):
   - Akumulasi `corrosion-point` sintetis per tick bergantung pada paparan air laut/badai dan faktor gangguan `D7_CorrosionAcceleration`.
   - Melewati ambang korosi menurunkan ketersediaan aset atau memicu `forced_outage_ticks`. Inspeksi dan perawatan terjadwal (`POL_1`, `POL_3`, `POL_7`) menurunkan sebagian kerusakan namun mengambil jendela *downtime*.
3. **`DispatchEnergyThroughBufferAndGrid`** (`internal/model/model.go`):
   - Mengalirkan energi konversi lewat graf berarah eksplisit `TidalGates/WaveBuoys → CableLanding → GridBuffers` pada 10 klaster sintetis.
   - Membatasi kapasitas konverter, kapasitas kabel, kapasitas/SoC buffer, batas ramp ekspor (`grid_ramp_p95`), `conversion_loss_energy_unit`, `curtailed_energy_unit`, dan `buffer_shortfall_energy_unit`.
4. **`EvaluateAllPairs`** (`internal/pairs/pairs.go`):
   - Evaluasi seluruh `1.039.380` pasangan `(i, j)`, `i != j`, dengan bitmap `1020²` bit pra-alokasi per worker dan alasan domain eksplisit (`not_connected_cluster`, `wrong_asset_tier`, `corrosion_outage`, `cable_congestion`, `maintenance_window`, `active_flow_link`).

## 4. Unit Akuntansi & Dua Ledger Integer Independen

- **Unit**: `1 energy-unit`, `1 tick`, `1 corrosion-point`.
- **Neraca Energi Independen** (`internal/model/model.go`):
  $$\text{captured\_energy} + \text{initial\_buffer\_energy} = \text{exported\_energy} + \text{curtailed\_energy} + \text{conversion\_loss\_energy} + \text{ending\_buffer\_energy}$$
- **Ledger Perawatan Independen** (`internal/corrosion/corrosion.go`):
  $$\text{planned\_maintenance} = \text{completed\_maintenance} + \text{deferred\_maintenance} + \text{aborted\_maintenance}$$
Seluruh komponen dihitung independen tanpa residu aritmetis.

## 5. Grid Faktorial (`97.200` Skenario) & Kebijakan

1. **10 Gangguan (`D0`–`D9`)**: `D0_Nominal`, `D1_SlackTideExtension`, `D2_PhaseWindowShift`, `D3_ProlongedWaveCalm`, `D4_StormWaveBurst`, `D5_GateActuatorJam`, `D6_CableOutage`, `D7_CorrosionAcceleration`, `D8_GridExportCap`, `D9_CompoundStormGridShock`.
2. **9 Rezim Pasang (`TID_0`–`TID_8`)**: perbedaan fase, panjang jendela slack, modulasi spring-neap, asimetri flood-ebb, dan lebar jendela aktif.
3. **5 Rezim Gelombang (`WAV_0`–`WAV_4`)**: Weibull sempit rendah, Weibull sempit menengah, ekor lebar, burst berklaster, calm/storm bergantian.
4. **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `{0.70, 0.90, 1.12, 1.35}`.
5. **6 Aturan (`RULE_0`–`RULE_5`)**: `TideWindowPriority`, `NetEnergyPriority`, `CorrosionFirst`, `BufferReservePriority`, `CableCongestionAware`, `JointAdaptive`.
6. **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0` kontrol; `POL_1` perawatan jendela pasang rendah; `POL_2` ambang buffer adaptif; `POL_3` inspeksi korosi bertarget; `POL_4` rute kabel cadangan; `POL_5` pembatas ramp ekspor; `POL_6` reserve state-of-charge; `POL_7` perawatan adaptif prediksi korosi; `POL_8` paket `POL_1 + POL_2` dengan batas bersama storage dan maintenance.

## 6. Hipotesis, Trade-off, Interaksi, & Plasebo (Terkunci Sebelum Full Run)

- **Lantai statistik**: `SE >= 1e-6`, `|t| >= 3.0`, status `hampa` bila `|t| > 1e3` atau `|d| > 50`, `R = 30` replikasi CRN.
- **`H1_POL3_CorrosionTradeoff`**: pada skenario paparan korosi tinggi, `POL_3` menurunkan `forced_outage_ticks` `>= 2.0` tick vs `POL_0` (`t <= -3`), tetapi menurunkan `net_export_energy_unit` selama inspeksi (`diff < 0`, `t <= -3`).
- **`H2_POL2_RampLossTradeoff`**: `POL_2` menurunkan `grid_ramp_p95_energy_unit_per_tick` `>= 5%` vs `POL_0` (`t <= -3`), tetapi menaikkan `conversion_loss_energy_unit` `>= 1%` (`t >= 3`).
- **`H3_POL5_CurtailmentTradeoff`**: `POL_5` menurunkan pelanggaran ramp jaringan `>= 10%` vs `POL_0` (`t <= -3`), tetapi menaikkan `curtailed_energy_unit` `>= 2%` (`t >= 3`).
- **Interaksi `POL_8 = POL_1 + POL_2`**: menguji apakah storage menutup energi hilang saat perawatan terjadwal atau batas kapasitas bersama mengurangi penyerapan surplus gelombang.
- **Plasebo (`SIM-13`)**: memakai aliran PRNG `xoshiro256++` dan urutan konsumsi identik dengan `POL_0`; selftest memverifikasi kesamaan metrik bit-demi-bit pada jalur label-nol.

## 7. Lima Belas Kriteria A Priori (`C01`–`C15`)

1. `C01_ExactDimensions` · 2. `C02_RoleCoverage` · 3. `C03_AllPairsBitmap` · 4. `C04_ReferenceTrace` · 5. `C05_IndependentLedgers` · 6. `C06_FiniteBounds` · 7. `C07_HandFixtures` · 8. `C08_EcosystemDistinct` · 9. `C09_DeterminismParity` · 10. `C10_OutputVolumes` · 11. `C11_NoConstantColumns` · 12. `C12_AntiVacuous` · 13. `C13_CRNAndHypotheses` · 14. `C14_ArchiveAndSchema` · 15. `C15_ScopePortabilityDocs`.
