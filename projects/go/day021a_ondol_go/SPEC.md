# SPEC — Ondol (`day021a_ondol_go`, S37, Skala `11e15`)

## 1. Lingkup Sintetis dan Penafian

Proyek **Ondol** (`S37`) adalah simulasi federasi sintetis **pemanas distrik dan retrofit gedung** dalam bahasa Go 1.22+ (hanya *standard library*, nol dependensi eksternal). Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran merupakan **asumsi model sintetis** untuk menguji tiga kendala yang saling bergantung: (1) lonjakan beban panas musim dingin pada gedung tua berisolasi buruk, (2) keterbatasan kapasitas jaringan pipa/penyangga termal beserta rugi panas, serta (3) slot regu retrofit dan kapasitas cadangan yang menganggur di musim panas tetapi kewalahan saat musim dingin.

Model ini **bukan** data energi distrik, kinerja bangunan, termodinamika gedung nyata, tarif listrik/panas, atau panduan retrofit dunia nyata. Penghuni dan operator dimodelkan sebagai kelompok abstrak. Konstanta yang terinspirasi literatur (misalnya rentang rasio efisiensi pompa panas / *COP-like factor* 2,2–3,6 dan rasio penurunan rugi panas pasca-retrofit 0,58–0,78) ditandai sebagai **dari ingatan literatur** dengan batas model sintetis, bukan kalibrasi empiris terverifikasi. Angka lainnya merupakan asumsi sintetis berskala agar konsisten pada unit diskret `heat-unit`, `retrofit-unit`, dan `crew-slot-unit`.

## 2. Dimensi Terkunci (`11e15`)

- **Entitas**: `1.020` (`ENT_0000`–`ENT_1019`)
- **Peran kanonis**: `330` (`22` keluarga × `15` peran; setiap peran dipakai `>= 3` entitas)
- **Ekosistem**: `30`, masing-masing `34` entitas (4 terkunci: `DistrictLoops`, `OldBlocks`, `NewBlocks`, `HeatPumps`; 26 tambahan)
- **Klaster distrik sintetis**: `10` (`CLU_0` klaster blok tua padat s.d. `CLU_9` klaster utara dingin)
- **Skenario**: `97.200` (`10` gangguan × `9` beban panas × `5` cuaca dingin × `4` kapasitas × `6` aturan × `9` kebijakan)
- **Pasangan berarah per skenario**: `1.039.380` (`1020 × 1019`, `i != j`)
- **Langkah waktu**: `630` tick (`3` siklus musim dingin–panas sintetis @ `210` tick: `120` tick musim dingin + `90` tick musim panas)
- **Tahap**: `165` (`S001`–`S165`)
- **Kriteria**: `15` (`C01`–`C15`)
- **SVG valid**: `>= 6.555` berkas (`<= 15.360` byte per berkas, `>= 6` jenis grafik berbeda)
- **Manifest logis**: `>= 105.470` entri nyata
- **Baris logika Go non-katalog**: `>= 2.775` baris (`logic_lines_non_catalog`)

## 3. Graf Federasi Eksplisit dan 30 Ekosistem

Topologi proses menggunakan graf berarah eksplisit (bukan pasangan acak berbasis hash):
- **Sumber panas**: `BoilerPlants`, `HeatPumps`, `ChpUnits`, `WasteHeatSources`, `PeakBoilers`
- **Penyaluran & penyangga**: `DistrictLoops`, `ThermalBuffers`, `Substations`, `PipeSegments`, `HeatExchangers`
- **Beban & pemantauan gedung**: `OldBlocks`, `NewBlocks`, `SmartMeters`, `ThermostatControls`, `LeakDetectors`
- **Siklus retrofit & pemeliharaan**: `ThermalAuditors`, `RetrofitCrews`, `InsulatedWalls`, `WindowGlaziers`, `RoofRetrofitters`, `MaterialDepots`, `MaintenanceTeams`
- **Tata kelola & prakiraan**: `GridOperators`, `TariffDesks`, `SubsidyOffices`, `TenantCouncils`, `HousingTrusts`, `WeatherForecasters`, `ColdSnapWatchers`, `EnergyCooperatives`

Setiap ekosistem memiliki profil kapasitas, aturan proses, tolok ukur kontrol, dan distribusi sintetis berbeda:
- **Poisson** (`λ_ret`, `λ_leak`): laju permintaan retrofit per tick dan kejadian kebocoran pipa minor.
- **Gamma** (`k_dur`, `θ_dur`): durasi pengerjaan paket isolasi per blok.
- **Beta** (`α_ins`, `β_ins`): faktor kehilangan panas awal dan efisiensi isolasi pasca-retrofit.
- **Weibull** (`k_fail`, `λ_fail`): waktu hingga gangguan unit pompa panas/boiler.
- **Kategorikal**: kelas usia gedung (`OldBlocks` vs `NewBlocks`) dan penetapan klaster distrik (`CLU_0`–`CLU_9`).

## 4. Grid Skenario (`97.200` Skenario)

### 4.1 Rezim Beban Panas (`HEAT_0`–`HEAT_8`)
1. `HEAT_0_LowSteady`: beban dasar rendah stabil (`base=180`, fluktuasi normal kecil `σ=8`).
2. `HEAT_1_MedSteady`: beban sedang stabil (`base=260`, `σ=12`).
3. `HEAT_2_MorningEveningPeak`: puncak ganda pagi-malam periodik (`+0.32` pada fase harian).
4. `HEAT_3_WinterPeak`: puncak musim dingin tinggi (`base=340`, penguatan musim dingin `1.45×`).
5. `HEAT_4_ShortColdBurst`: gelombang dingin singkat berulang (`+95` selama 15 tick tiap siklus).
6. `HEAT_5_RightTailSpike`: lonjakan berekor kanan (eksponensial/pareto terpotong di atas beban dasar).
7. `HEAT_6_WeekendPattern`: pola akhir pekan (pergeseran beban residensial setiap 7 tick).
8. `HEAT_7_SeasonalShift`: pergeseran fase musiman (+15 tick keterlambatan puncak dingin).
9. `HEAT_8_OldClusterCorrelated`: beban berkorelasi pada klaster blok tua padat (`CLU_0`, `CLU_1`, `+40%`).

### 4.2 Rezim Cuaca Dingin (`CLIM_0`–`CLIM_4`)
1. `CLIM_0_MildStable`: suhu luar sintetis hangat stabil (`T_out ≈ 8.0 ± 1.5`).
2. `CLIM_1_ModerateCold`: dingin sedang (`T_out ≈ 1.0 ± 2.5`).
3. `CLIM_2_PeriodicSeasonal`: osilasi musiman penuh (`T_out` turun hingga `-8.0` di puncak musim dingin).
4. `CLIM_3_LongTailFreeze`: gelombang dingin berekor panjang (`T_out` dapat turun ke `-14.0`).
5. `CLIM_4_NorthCorrelatedFreeze`: pembekuan ekstrem berkorelasi pada klaster utara (`CLU_8`, `CLU_9`, `-6.0` tambahan).

### 4.3 Level Kapasitas (`CAP_0`–`CAP_3`)
Kelas gabungan `(plant_cap_unit, buffer_cap_unit, depot_stock_unit, base_crew_slot_unit)`:
- `CAP_0_Constrained`: `(420, 320, 48, 22)`
- `CAP_1_Baseline`: `(540, 460, 64, 30)`
- `CAP_2_Expanded`: `(680, 620, 82, 38)`
- `CAP_3_Abundant`: `(840, 800, 104, 48)`

### 4.4 Aturan Alokasi (`RULE_0`–`RULE_5`)
Setiap aturan memiliki fungsi prioritas skor berbeda dalam `BalanceThermalPeaks` dan `ScheduleBuildingRetrofit`:
- `RULE_0_FirstCome`: bobot antrean FIFO berbasis umur tiket.
- `RULE_1_ColdestBlockFirst`: skor proporsional terhadap defisit suhu / dingin blok.
- `RULE_2_WorstInsulationFirst`: skor proporsional terhadap `insulation_gap_ratio` blok.
- `RULE_3_FairDistrictShare`: alokasi berimbang antarklaster dengan penalti ketimpangan (Jain-style).
- `RULE_4_OldBlockPriority`: bobot `1.65×` untuk `OldBlocks` atas `NewBlocks`.
- `RULE_5_AdaptiveThermal`: kombinasi dinamis defisit suhu, sisa penyangga, dan celah isolasi.

### 4.5 Profil Gangguan (`D0`–`D9`)
- `D0_Nominal`: tanpa gangguan tambahan.
- `D1_ColdSnap`: tick `[40..90)`, `[250..300)`, `[460..510)` (50 tick per siklus), beban panas `+35%` seluruh klaster.
- `D2_BoilerOutage`: tick `[50..90)`, `[260..300)`, `[470..510)` (40 tick per siklus), kapasitas `BoilerPlants` turun `38%`.
- `D3_PipeLeakCluster`: tick `[60..100)`, `[270..310)` (40 tick), rugi pipa klaster `CLU_0, CLU_2` naik `2.2×`.
- `D4_InsulationShortage`: satu musim dingin penuh `[10..120)`, pasokan `MaterialDepots` turun `45%`.
- `D5_PowerTariffSpike`: satu musim dingin `[220..330)`, biaya operasi `HeatPumps` naik `1.9×`, menurunkan kontribusi pompa panas `25%`.
- `D6_HeatPumpIcing`: tick `[30..60)` & `[240..270)` (30 tick), efisiensi `HeatPumps` klaster utara (`CLU_8, CLU_9`) turun `45%`.
- `D7_MildWinterDrop`: tick `[420..450)` (30 tick), kebutuhan panas turun `35%`, menaikkan kapasitas menganggur.
- `D8_CrewStrike`: satu musim `[120..210)`, ketersediaan `RetrofitCrews` & `MaintenanceTeams` turun `45%`.
- `D9_CompoundColdOutage`: gabungan `D1_ColdSnap` + `D2_BoilerOutage` + `D3_PipeLeakCluster` parsial.

## 5. Sembilan Kebijakan (`POL_0`–`POL_8`) dan Kontrol Plasebo

- `POL_0`: kontrol baseline.
- `POL_1`: tarif panas puncak dinamis menurut sisa `ThermalBuffers` (meredam puncak permintaan `14%`, tetapi menaikkan panas tertunda/tak terlayani pada blok berpenghasilan rendah).
- `POL_2`: jadwal retrofit isolasi `OldBlocks` terpusat berkala (menurunkan puncak beban panas melalui pengurangan kehilangan panas `OldBlocks`, tetapi mengalokasikan `72%` slot regu ke paket `OldBlocks` sehingga memperpanjang `newblock_wait_tick`).
- `POL_3`: penambahan kapasitas tangki `ThermalBuffers` (`+45%`) di klaster utama (meredam puncak dan `unmet_heat_unit`, tetapi menaikkan biaya pemeliharaan dan kapasitas penyangga menganggur di musim panas).
- `POL_4`: perluasan kapasitas `HeatPumps` & `PeakBoilers` (`+28%`) dan regu siaga (`+24%` slot musim dingin-panas) sehingga memperpendek `cold_wait_tick`, tetapi menaikkan `summer_idle_slot_unit`.
- `POL_5`: sistem pra-booking jadwal retrofit gedung (mempercepat antrean `retrofit_wait_tick`, tetapi memicu slot hilang akibat penundaan akses/izin penghuni `no_show_idle_slot_unit`).
- `POL_6`: prioritas retrofit `OldBlocks` berisolasi terburuk (memperpendek tunggu blok tua, memperpanjang tunggu blok baru).
- `POL_7`: subsidi isolasi dan tagihan panas (`-30%` hambatan biaya blok rentan, tetapi manfaat tidak merata antarklaster).
- `POL_8`: paket `POL_2 + POL_3` dengan anggaran bersama (skala `0.78×` masing-masing tuas karena kendala anggaran).

**Plasebo**: memakai aliran PRNG (`SplitMix64 -> xoshiro256++`) dan urutan konsumsi yang identik dengan `POL_0`; hanya label kebijakan yang dipermutasi. Pada jalur label-nol di `selftest_test.go`, hasil plasebo identik bit-demi-bit dengan `POL_0`.

## 6. Mekanisme Inti (Nama Fungsi Go Nyata)

1. `heating.DispatchDistrictHeat`: menghitung pembangkitan panas, rugi pipa bergantung suhu luar & kondisi pipa, pengisian/pengurasan penyangga termal, serta penyaluran ke `OldBlocks` dan `NewBlocks`.
2. `retrofit.ScheduleBuildingRetrofit`: mengelola antrean audit & pemasangan isolasi sesuai kapasitas regu, pasokan bahan, dan kebijakan (`POL_2`, `POL_5`, `POL_6`, `POL_7`, `POL_8`), serta menurunkan koefisien kehilangan panas gedung pada tick berikutnya.
3. `peaks.BalanceThermalPeaks`: menyeimbangkan beban puncak musim dingin dengan tarif dinamis (`POL_1`), jadwal pemeliharaan, prioritas aturan alokasi, dan pencatatan `idle_lost_slot_unit` (`no_show_idle_slot_unit` dan `summer_idle_slot_unit`).
4. `pairs.EvaluateAllPairs`: mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)` (`i != j`) per skenario menggunakan bitmap `1020^2` bit pra-alokasi (`loop_allocs == 0`) dan alasan domain eksplisit (`thermal_loop`, `retrofit_queue`, `grid_coupling`, `subsidy_link`, `capacity_conflict`, `no_process_route`).

## 7. Neraca Independen (Residu Wajib `0`)

1. **Neraca Panas (`heat-unit`)**:
   `initial_buffer_heat_unit + generated_heat_unit == delivered_heat_unit + pipe_loss_heat_unit + final_buffer_heat_unit`
2. **Neraca Pekerjaan Retrofit (`retrofit-unit`)**:
   `initial_backlog_retrofit_unit + requested_retrofit_unit == completed_retrofit_unit + deferred_retrofit_unit + final_backlog_retrofit_unit`
3. **Neraca Slot Kerja Regu (`crew-slot-unit`)**:
   `initial_free_slot_unit + opened_slot_unit == used_slot_unit + idle_lost_slot_unit + final_free_slot_unit`

Setiap komponen dihitung dari proses tick-nya sendiri, bukan sebagai residu. Transfer antar-substation dicatat terpisah sebagai `internal_transfer_heat_unit`.

## 8. Metrik, Satuan, dan Batas Model

| Metrik | Satuan | Arah Lebih Baik | Batas Model |
|---|---|---|---|
| `delivered_heat_unit` | `heat-unit` | Kontekstual (memenuhi demand) | `[0, 1e9]` |
| `pipe_loss_heat_unit` | `heat-unit` | Lebih kecil lebih baik | `[0, 1e9]` |
| `unmet_heat_unit` | `heat-unit` | Lebih kecil lebih baik | `[0, 1e9]` |
| `completed_retrofit_unit` | `retrofit-unit` | Lebih besar lebih baik | `[0, 1e7]` |
| `deferred_retrofit_unit` | `retrofit-unit` | Lebih kecil lebih baik | `[0, 1e7]` |
| `peak_heat_load_unit` | `heat-unit` | Lebih kecil lebih baik | `[0, 1e6]` |
| `retrofit_wait_tick` | `tick` | Lebih kecil lebih baik | `[0, 630]` |
| `newblock_wait_tick` | `tick` | Lebih kecil lebih baik | `[0, 630]` |
| `cold_wait_tick` | `tick` | Lebih kecil lebih baik | `[0, 630]` |
| `no_show_idle_slot_unit` | `crew-slot-unit` | Lebih kecil lebih baik | `[0, 1e7]` |
| `summer_idle_slot_unit` | `crew-slot-unit` | Lebih kecil lebih baik | `[0, 1e7]` |
| `insulation_gap_ratio` | rasio `[0,1]` | Lebih kecil lebih baik | `[0.0, 1.0]` |
| `median_recovery_tick` | `tick` | Lebih kecil lebih baik | `[0, 630]` |

## 9. Hipotesis A Priori, Falsifier, Interaksi, dan 15 Kriteria

- **H1 (`H1_POL2_PeakNewblockWait`)**: Pada `D2_BoilerOutage`, `POL_2` menurunkan `peak_heat_load_unit` `>= 5%` dan menaikkan `newblock_wait_tick` `>= 3%` dibanding `POL_0`. *Falsifier*: salah satu arah/ambang gagal atau `SE < 1e-6`.
- **H2 (`H2_POL5_PrebookNoShow`)**: `POL_5` menurunkan `retrofit_wait_tick` `>= 5%` dan menaikkan `no_show_idle_slot_unit` `>= 3%` dibanding `POL_0`. *Falsifier*: salah satu arah/ambang gagal atau `SE < 1e-6`.
- **H3 (`H3_POL4_ColdSummerIdle`)**: `POL_4` menurunkan `cold_wait_tick` `>= 5%` dan menaikkan `summer_idle_slot_unit` `>= 3%` dibanding `POL_0`. *Falsifier*: salah satu arah/ambang gagal atau `SE < 1e-6`.
- **Interaksi `POL_1 × POL_2`**: Efek gabungan tarif dinamis dan retrofit blok tua terpusat pada `peak_heat_load_unit` diuji terhadap penjumlahan efek masing-masing pada sel sentinel.
- **15 Kriteria (`C01`–`C15`)**: dievaluasi oleh satu fungsi deterministik di `internal/stats` dari nilai terukur aktual terhadap ambang `SPEC.md`, menghasilkan `tercapai`, `sebagian`, `belum tercapai`, atau `hampa` (bila `|t| > 1e3` atau `|d| > 50` atau `SE < 1e-6`).
