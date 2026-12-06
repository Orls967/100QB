# SPEC: Waterschap (`day018g_waterschap_rs`) — S25 Sedimen Sungai dan Pengerukan

## 1. Lingkup Sintetis & Pembeda Domain
Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis untuk eksperimen simulasi federasi skala `11e15`; bukan data hidrologi, penilaian teknik sungai, atau panduan pengerukan dunia nyata.

Pembeda tegas dari pembanding:
- **vs Polder (`day017a_polder_rs`)**: Polder memodelkan penangkapan sedimen pesisir dan badai berklaster; Waterschap memodelkan transportasi sedimen tersuspensi di sepanjang graf sungai berarah hilir (hulu → tebing/bendung/perangkap → delta/dataran banjir → pelabuhan/muara dengan percabangan kanal irigasi), pengendapan yang menaikkan muka air banjir dan mengurangi kedalaman alur pelayaran, serta penjadwalan kampanye pengerukan dengan armada, anggaran, izin, dan lokasi pembuangan/pemanfaatan ulang terbatas.
- **vs Mezzadria (`day017b_mezzadria_rs`)**: Mezzadria memodelkan aliran hara N dan pelindian antar-pertanian; Waterschap memodelkan massa sedimen fisik diskret, kapasitas angkut hidraulik, dan operasi armada keruk.
- **vs Meitheal (`day018c_meitheal_rs`)**: Meitheal memodelkan stok obat dan kekosongan apotek; Waterschap memodelkan proses sungai berarah hilir dan neraca ganda (beban tersuspensi, dana keruk, timbunan hasil keruk).

## 2. Dimensi Terkunci (`11e15`, Volume Keluaran 7,8× Sesi 18f)
- Entitas: `1.020` (`ENT_0000`–`ENT_1019`)
- Peran kanonis: `330` (`22` keluarga × `15` peran), setiap peran dipakai minimal `3` entitas
- Ekosistem: `30`, masing-masing `34` entitas (`UpperReaches`, `MidDelta`, `Harbors`, `IrrigationCanals`, ditambah 26 komponen sintetis)
- Klaster ruas sungai deterministik: `10` klaster (`C0`–`C9`), ditetapkan dari posisi graf dan ekosistem (bukan pasangan hash)
- Langkah waktu: `630` tick (tiga musim debit sintetis: Musim I `0..210`, Musim II `210..420`, Musim III `420..630`)
- Tahap wajib: `165` (`S001`–`S165`)
- Pasangan berarah per skenario: `1.039.380` (`1020 × 1019`), kedua arah dievaluasi
- Skenario: `97.200` (`10` gangguan × `9` pasokan sedimen × `5` aliran × `4` kapasitas × `6` aturan × `9` kebijakan)
- Kriteria a priori: `15`
- Output volume (izin pengecualian 7,8× 18f): SVG valid `>= 1.918.800` (40 bagian `p01_`–`p40_`, `<= 15.360` byte/SVG, `>= 6` jenis grafik berbeda struktur/tag, hash unik, `min < med < max`), entri manifest logis `>= 30.849.975`, baris logika Rust `>= 813.150`, butir teori `>= 10.335`.

## 3. Unit Akuntansi & Tiga Neraca Konservasi Independen
Unit diskret sintetis: `sediment-unit` (`i64`), `fund-unit` (`i64`), `spoil-unit` (`i64`), `tick` (`usize`).

1. **Neraca beban tersuspensi** (`sediment-unit`):
   `initial_suspended_load_unit + eroded_load_unit + upstream_inflow_load_unit == deposited_load_unit + exported_load_unit + final_suspended_load_unit`
   Transfer internal antar-ruas dalam federasi tidak dihitung ganda sebagai inflow sistem atau ekspor sistem.
2. **Neraca dana keruk** (`fund-unit`):
   `initial_dredging_fund_unit + levy_income_fund_unit == dredging_cost_fund_unit + monitoring_cost_fund_unit + final_dredging_fund_unit`
3. **Neraca timbunan hasil keruk** (`spoil-unit`):
   `initial_spoil_stock_unit + dredged_spoil_unit == disposed_spoil_unit + reused_spoil_unit + final_spoil_stock_unit`

Setiap komponen dihitung independen dari prosesnya sendiri; residu wajib `0` pada seluruh skenario.

## 4. Mekanisme Inti (`SIM-14`) & Nama Fungsi Rust Nyata
1. `waterschap::transport::erode_and_transport_sediment`:
   Menghitung erosi lahan dan tebing (distribusi Gamma sintetis + efek klaster), masuknya beban dari anak sungai (`TributaryCatchments`), penangkapan oleh `SedimentTraps`/`Reservoirs` (efisiensi Beta), pengambilan air/sedimen oleh `IrrigationCanals`/`PumpStations`, serta pengangkutan berarah hilir di sepanjang graf sungai eksplisit menurut kapasitas angkut `Q_cap(r, t)`.
2. `waterschap::deposition::deposit_and_raise_flood_stage` & `waterschap::flood::update_flood_and_navigation`:
   Bila beban tersuspensi melebihi `Q_cap(r, t)`, kelebihannya mengendap (`deposited_load_unit`), mengurangi kedalaman alur (`channel_depth_deficit_unit`), menaikkan muka air banjir, dan menambah `flood_stage_exceedance_tick` serta `navigation_delay_tick`. Pada debit puncak (`D2` atau `POL_5`), sebagian endapan terbilas kembali menjadi beban tersuspensi dan bergerak ke hilir (`downstream_deposition_unit`).
3. `waterschap::dredging::schedule_dredging_campaigns`:
   Menghitung skor prioritas ruas menurut aturan `RULE_0`–`RULE_5`, memeriksa ketersediaan armada `DredgingFleets`, izin `PermitDesks` (waktu tunggu Weibull sintetis), dan dana `WaterBoards`/`LevyCollectors`. Hasil keruk (`dredged_spoil_unit`) masuk timbunan lalu dialokasikan ke `SpoilDisposalSites` (`disposed_spoil_unit`) atau `BeneficialReuseSites` (`reused_spoil_unit`) sesuai kapasitas dan permintaan; memengaruhi `habitat_disturbance_unit` dan `spoil_handling_cost_unit`.
4. `waterschap::pairs::evaluate_all_pairs`:
   Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)` dengan `i != j` per skenario. Mencatat alasan domain (`sediment_pathway`, `shared_reach`, `flood_dependency`, `dredging_route`, `disposal_link`, `no_process_route`), menghitung interaksi berdasarkan atribut kedua entitas dan derau deterministik hash `(i, j, scenario_id)`, serta mengisi bitmap audit (`observed_pairs`, `missing_pairs`, `self_pairs = 0`).

## 5. Grid Skenario (97.200) & Kebijakan (`POL_0`–`POL_8`)
- **9 Rezim Pasokan Sedimen (`SED_0`–`SED_8`)**:
  - `SED_0` (LowSteady): beban dasar rendah stabil, faktor `0.65`, noise lognormal kecil (`sigma=0.08`).
  - `SED_1` (MedSteady): beban sedang stabil, faktor `1.00`, `sigma=0.12`.
  - `SED_2` (Seasonal): modulasi sinusoidal 3 musim `1.0 + 0.45 * sin(...)`, Gamma(`k=3.0`).
  - `SED_3` (ShortStormPulse): pulsa badai pendek berulang tiap ~90 tick selama 12 tick (`×2.3`).
  - `SED_4` (RightTailPulse): pulsa berekor kanan (lognormal `sigma=0.55`).
  - `SED_5` (ContinuousBankErosion): erosi tebing menerus pada ruas `ErodingBanks` (`×1.45`).
  - `SED_6` (DominantTributary): 65% beban ekstra berasal dari satu anak sungai dominan (`TributaryCatchments` klaster `C1`).
  - `SED_7` (DelayedLoad): beban tertunda dari hulu tiba pada paruh kedua tiap musim.
  - `SED_8` (ClusterCorrelated): shock berkorelasi pada klaster hulu `C0..C2`.
- **5 Rezim Aliran (`FLOW_0`–`FLOW_4`)**:
  - `FLOW_0` (LowSteady): debit rendah stabil (`q_mult=0.72`).
  - `FLOW_1` (MedSeasonal): debit sedang musiman (`q_mult=1.00 ± 0.30`).
  - `FLOW_2` (HighSteady): debit tinggi stabil (`q_mult=1.35`).
  - `FLOW_3` (HeavyTailPeak): debit puncak berekor tebal (lognormal `sigma=0.48`).
  - `FLOW_4` (ClusterCorrelated): lonjakan debit berkorelasi pada klaster ruas `C3..C5`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**:
  Kelas sintetis gabungan `(fleet_units, disposal_cap_per_tick, reuse_cap_per_tick, init_fund_unit, levy_per_tick)`:
  - `CAP_0`: `(4, 180, 70, 22000, 110)`
  - `CAP_1`: `(6, 260, 110, 32000, 155)`
  - `CAP_2`: `(8, 350, 155, 44000, 205)`
  - `CAP_3`: `(11, 460, 210, 58000, 265)`
- **6 Aturan Operasi (`RULE_0`–`RULE_5`)** (fungsi prioritas berbeda bentuk):
  - `RULE_0` (`DepthFirst`): `score = depth_deficit^1.4`
  - `RULE_1` (`FloodRiskFirst`): `score = flood_excess_ratio * 2.2 + bed_load / (cap + 1)`
  - `RULE_2` (`CostFirst`): `score = (depth_deficit + flood_excess) / (unit_dredge_cost + 1.0)`
  - `RULE_3` (`NavigationFirst`): `score = nav_value_weight * depth_deficit^1.2`
  - `RULE_4` (`EcologyFirst`): `score = (depth_deficit * (1.0 - habitat_sens)) / (1.0 + disturbance_penalty)`
  - `RULE_5` (`AdaptiveCampaign`): `score = w_t * flood_excess + (1 - w_t) * depth_deficit` adaptif terhadap musim debit.
- **10 Profil Gangguan (`D0`–`D9`)**:
  - `D0_Nominal`: tanpa gangguan tambahan.
  - `D1_StormSedimentPulse`: pulsa beban `+180%` di klaster hulu `C0..C2` selama `40` tick (`t=120..160`).
  - `D2_FloodPeak`: debit puncak `+140%` selama `30` tick (`t=240..270`) membilas & mengendapkan ulang.
  - `D3_BankCollapse`: runtuhan tebing menambah beban lokal `+2400` sediment-unit pada ruas `ErodingBanks` (`t=180..195`).
  - `D4_DredgerBreakdown`: kapasitas armada turun `50%` selama satu musim (`t=210..420`).
  - `D5_DisposalSiteClosed`: kapasitas pembuangan turun `65%` selama `180` tick (`t=150..330`).
  - `D6_DroughtLowFlow`: debit turun `42%` menurunkan kapasitas angkut selama satu musim (`t=420..630`).
  - `D7_PermitDelay`: izin keruk tertunda `+40` tick pada klaster `C4..C6` (`t=90..130`).
  - `D8_LevyShortfall`: pemasukan iuran turun `45%` selama satu musim (`t=210..420`).
  - `D9_CompoundStormBreakdown`: pulsa badai `D1` (`t=120..160`) + kerusakan armada `D4` (`t=110..320`).

- **9 Kebijakan (`POL_0`–`POL_8`)** (semuanya hidup):
  - `POL_0`: kontrol baseline.
  - `POL_1`: perangkap sedimen hulu (menangkap hingga `34%` beban hulu sebelum terisi penuh; butuh perawatan berkala).
  - `POL_2`: pengerukan pemeliharaan terjadwal (interval rutin tiap 12 tick dengan kapasitas keruk aktif `+55%`, menurunkan `flood_stage_exceedance_tick` tetapi menaikkan `habitat_disturbance_unit` dan biaya).
  - `POL_3`: stabilisasi tebing (mengurangi erosi tebing `38%` setelah jeda konstruksi `60` tick; biaya modal awal dari dana keruk).
  - `POL_4`: pemanfaatan ulang hasil keruk (mengalihkan hingga `65%` timbunan ke `BeneficialReuseSites`, menurunkan `disposed_spoil_unit` tetapi menaikkan `spoil_handling_cost_unit` per unit).
  - `POL_5`: pembilasan debit terkendali (membilas endapan dari alur pelayaran saat kapasitas alur kritis, menurunkan `channel_depth_deficit_unit` tetapi menggeser pengendapan ke hilir sehingga menaikkan `downstream_deposition_unit`).
  - `POL_6`: pengerukan darurat dipicu muka banjir (aktif segera bila rasio muka banjir > ambang, tarif biaya darurat `1.65×`).
  - `POL_7`: kenaikan iuran (`+40%` `levy_income_fund_unit`, menaikkan beban pembayar `levy_burden_index` tidak merata antar-ekosistem).
  - `POL_8`: paket `POL_1 + POL_3` dengan anggaran bersama (uji substitusi/interaksi).

## 6. Hipotesis Terkunci, Falsifier, Interaksi, & Plasebo
1. `H1_POL2_DredgingDisturbance` (pada `D1_StormSedimentPulse`, `POL_2` vs `POL_0`):
   - `flood_stage_exceedance_tick` turun `>= 5%` DAN `habitat_disturbance_unit` naik `>= 3%`.
   - Falsifier: `rel_pct_flood > -5.0` atau `rel_pct_habitat < 3.0` atau `|t| < 3` atau flag `hampa` (`|t| > 1e3` atau `|d| > 50`).
2. `H2_POL5_FlushShift` (seluruh skenario, `POL_5` vs `POL_0`):
   - `channel_depth_deficit_unit` turun `>= 5%` DAN `downstream_deposition_unit` naik `>= 3%`.
   - Falsifier: `rel_pct_deficit > -5.0` atau `rel_pct_downstream < 3.0` atau `|t| < 3` atau flag `hampa`.
3. `H3_POL4_ReuseHandling` (seluruh skenario, `POL_4` vs `POL_0`):
   - `disposed_spoil_unit` turun `>= 5%` DAN `spoil_handling_cost_unit` naik `>= 3%`.
   - Falsifier: `rel_pct_disposed > -5.0` atau `rel_pct_cost < 3.0` atau `|t| < 3` atau flag `hampa`.
4. Interaksi `POL_1 × POL_2`: uji efek gabungan vs penjumlahan efek tunggal (`POL_1` mengurangi beban sehingga kebutuhan pengerukan `POL_2` turun).
5. Plasebo (`SIM-13`): aliran PRNG dan urutan konsumsi identik `POL_0`; jalur label-nol identik bit-demi-bit di `selftest`.

## 7. Metrik & Batas
- `flood_stage_exceedance_tick` (`>= 0`, lebih kecil lebih baik)
- `channel_depth_deficit_unit` (`>= 0`, lebih kecil lebih baik)
- `deposited_load_unit` (`>= 0`)
- `exported_load_unit` (`>= 0`)
- `downstream_deposition_unit` (`>= 0`)
- `dredged_spoil_unit` (`>= 0`)
- `disposed_spoil_unit` (`>= 0`)
- `habitat_disturbance_unit` (`>= 0`, lebih kecil lebih baik)
- `spoil_handling_cost_unit` (`>= 0`, lebih kecil lebih baik)
- `navigation_delay_tick` (`>= 0`, lebih kecil lebih baik)
- `dredging_fund_ratio` (`>= 0`, rasio dana akhir / dana awal + iuran)
- `median_recovery_tick` (`>= 0`, lebih kecil lebih baik)
- `levy_burden_index` (`>= 0`)

Seluruh 13 metrik wajib finite, bervariasi (`constant_columns == 0`), dan memiliki `SE >= 1e-6` pada ringkasan CRN/sentinel.
