# SPEC: Pharos (`day018j_pharos_rs`) — S27 Jaringan Stasiun Cuaca dan Asimilasi Data

## 1. Lingkup Sintetis & Pembeda Domain
Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis; bukan data cuaca, prakiraan operasional, atau panduan jaringan observasi dunia nyata.

Pembeda tegas dari pembanding:
- **vs Waterschap (`day018g_waterschap_rs`)**: Waterschap memodelkan transportasi sedimen sungai dan pengerukan; Pharos memodelkan **mutu informasi** jaringan observasi cuaca (pengumpulan terbatas bandwidth, kegagalan & perbaikan sensor, kontrol mutu yang bisa menolak ekstrem benar atau meloloskan data palsu, interpolasi tetangga, serta galat/keterlambatan asimilasi & prakiraan).
- **vs Meitheal (`day018c_meitheal_rs`)**: Meitheal memodelkan stok obat apotek; Pharos memodelkan sensor, relai, asimilasi medan, dan prakiraan.
- **vs Mezzadria (`day017b_mezzadria_rs`)**: Mezzadria memodelkan aliran hara N antar-pertanian; Pharos memodelkan pengamatan cuaca berarah hilir ke model prakiraan.

## 2. Dimensi Terkunci (`11e15`)
- Entitas: `1.020` (`ENT_0000`–`ENT_1019`)
- Peran kanonis: `330` (`22` keluarga × `15`), setiap peran dipakai minimal `3` entitas
- Ekosistem: `30`, masing-masing `34` entitas (`MountainStations`, `CoastBuoys`, `UrbanSensors`, `FarmSensors`, ditambah 26 komponen sintetis)
- Klaster geografis deterministik: `10` klaster (`C0`–`C9`), tetangga interpolasi ditetapkan deterministik dari klaster dan graf jaringan (bukan pasangan hash)
- Langkah waktu: `630` tick (3 musim cuaca sintetis: `0..210`, `210..420`, `420..630`)
- Tahap wajib: `165` (`S001`–`S165`)
- Pasangan berarah per skenario: `1.039.380` (`1020 × 1019`)
- Skenario: `97.200` (`10` gangguan × `9` cuaca × `5` keandalan sensor × `4` kapasitas × `6` aturan × `9` kebijakan)
- Output: `>= 6.555` SVG valid XML (`<= 15.360` byte, `>= 6` jenis grafik, hash unik), manifest logis `>= 105.470`, baris logika Rust `>= 2.775`, butir teori `>= 35`.

## 3. Unit Akuntansi & Tiga Neraca Independen
Unit diskret sintetis (`i64`): `obs-unit`, `sensor-unit`, `bandwidth-unit`, `tick`.

1. **Neraca pengamatan** (`obs-unit`):
   `initial_pending_obs_unit + collected_obs_unit == assimilated_obs_unit + rejected_obs_unit + final_pending_obs_unit`
2. **Neraca sensor** (`sensor-unit`):
   `initial_operational_sensor_unit + deployed_sensor_unit + repaired_sensor_unit == failed_sensor_unit + retired_sensor_unit + final_operational_sensor_unit`
3. **Neraca bandwidth** (`bandwidth-unit`):
   `initial_bandwidth_budget_unit + replenished_bandwidth_unit == transmitted_bandwidth_unit + dropped_bandwidth_unit + final_bandwidth_budget_unit`

Seluruh komponen dihitung independen dari prosesnya masing-masing dengan residu `0`.

## 4. Mekanisme Inti (`SIM-14`) & Nama Fungsi Rust Nyata
1. `pharos::sensing::collect_and_transmit_observations`:
   Menghasilkan pengamatan menurut rezim cuaca `WX_0`–`WX_8` (Gamma/Poisson/Lognormal + korelasi klaster), menghitung pengamatan ekstrem benar vs data palsu/drift (`D5`, `D8`, `POL_7`), lalu mengirimkannya melalui relai dalam batas bandwidth (`D2`, `POL_3`, `POL_6`).
2. `pharos::failure::fail_and_repair_sensors`:
   Menghitung kegagalan sensor menurut rezim keandalan `SENSOR_0`–`SENSOR_4` (Weibull/Poisson + shock daya `D4` & badai `D1` & batch `D3`), menjadwalkan kru perbaikan terbatas (`D6`, `D7`, `POL_2`, `RULE_0`–`RULE_5`), serta memasang atau memensiunkan sensor (`POL_1`).
3. `pharos::assimilation::interpolate_and_assimilate_fields` & `pharos::forecast::update_forecast_and_warning`:
   Menjalankan kontrol mutu (`POL_4` ketat menolak lebih banyak `spurious_assimilated_obs_unit` sekaligus menolak lebih banyak `rejected_valid_extreme_unit`), menginterpolasi dari stasiun tetangga, mengasimilasi ke medan, dan menghitung `forecast_error_unit`, `forecast_delay_tick` (`POL_5` ensemble), `missed_event_unit` (`POL_3`), dan `warning_lead_tick`.
4. `pharos::pairs::evaluate_all_pairs`:
   Mengevaluasi seluruh `1.039.380` pasangan berarah `(i,j)` (`i != j`) per skenario dengan atribut kedua entitas, derau deterministik hash `(i,j,scenario_id)`, alasan domain (`shared_relay`, `interpolation_neighbor`, `assimilation_link`, `repair_route`, `warning_dependency`, `no_process_route`), dan bitmap `1020^2` bit pra-alokasi (`loop_allocs == 0`).

## 5. Grid Skenario (97.200) & Kebijakan (`POL_0`–`POL_8`)
- **9 Rezim Cuaca (`WX_0`–`WX_8`)**: `CalmSteady`, `SmoothSeasonal`, `FrontalPassage`, `ShortConvectiveStorm`, `HeavyTailStorm`, `CoastalFog`, `MountainGradient`, `RegimeShift`, `ClusterCorrelated`.
- **5 Rezim Keandalan Sensor (`SENSOR_0`–`SENSOR_4`)**: `Reliable`, `RareIndependent`, `BatchClustered`, `PowerDriven`, `WeatherCorrelated`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `(bw_per_tick, repair_crews, assim_compute_cap, init_sensors)`:
  - `CAP_0`: `(140, 4, 150, 900)`
  - `CAP_1`: `(195, 6, 210, 1020)`
  - `CAP_2`: `(260, 8, 280, 1140)`
  - `CAP_3`: `(340, 11, 370, 1260)`
- **6 Aturan Operasi (`RULE_0`–`RULE_5`)**: `CoverageFirst`, `ForecastSkillFirst`, `CostFirst`, `WarningLeadFirst`, `RepairFirst`, `AdaptiveDeployment`.
- **10 Profil Gangguan (`D0`–`D9`)**:
  - `D0_Nominal`: tanpa gangguan.
  - `D1_StormFront`: pengamatan ekstrem `+120%` & kegagalan `+60%` di klaster `C0..C2` selama `50` tick (`t=140..190`).
  - `D2_CommsOutage`: bandwidth efektif turun `50%` selama `40` tick (`t=230..270`).
  - `D3_SensorBatchFailure`: `45` sensor gagal bersamaan di `t=180`.
  - `D4_PowerLoss`: daya klaster `C1..C3` turun `45%` selama 1 musim (`t=210..420`).
  - `D5_CalibrationDrift`: proporsi data buruk/spurious naik `+0.14` (`t=100..300`).
  - `D6_BudgetCut`: kapasitas perbaikan turun `45%` selama 1 musim (`t=420..630`).
  - `D7_AccessBlocked`: akses perbaikan stasiun pegunungan (`C0`) tertutup `40` tick (`t=310..350`).
  - `D8_SpuriousData`: aliran data palsu masuk dari simpul terganggu (`t=360..420`).
  - `D9_CompoundStormOutage`: `D1` (`t=140..190`) + `D2` (`t=155..195`).
- **9 Kebijakan (`POL_0`–`POL_8`)** (semuanya hidup):
  - `POL_0`: kontrol baseline.
  - `POL_1`: sensor redundan (`+20%` deployed/redundant sensors, menaikkan cakupan & ketahanan tetapi juga beban data & perbaikan).
  - `POL_2`: perawatan preventif (menurunkan laju kegagalan `35%`, memakai waktu kru).
  - `POL_3`: sampling adaptif (menghemat bandwidth saat tenang `×0.76`, menaikkan kejadian terlewat saat badai mendadak).
  - `POL_4`: kontrol mutu ketat (menolak data palsu lebih agresif `-45%`, namun menolak lebih banyak ekstrem benar `+65%`).
  - `POL_5`: prakiraan ensemble (menurunkan `forecast_error_unit` `-22%`, menaikkan `forecast_delay_tick` `+55%`).
  - `POL_6`: relai mesh (menaikkan ketahanan komunikasi bandwidth `+25%`, biaya tinggi).
  - `POL_7`: sensor komunitas murah (memperluas cakupan `+18%`, derau/data buruk lebih tinggi).
  - `POL_8`: paket `POL_1 + POL_2` dengan anggaran bersama.

## 6. Hipotesis Terkunci, Falsifier, Interaksi, & Plasebo
1. `H1_POL4_QCExtremes` (pada `D1_StormFront`, `POL_4` vs `POL_0`):
   - `spurious_assimilated_obs_unit` turun `>= 5%` DAN `rejected_valid_extreme_unit` naik `>= 3%`.
2. `H2_POL3_AdaptiveMiss` (seluruh skenario, `POL_3` vs `POL_0`):
   - `transmitted_bandwidth_unit` turun `>= 5%` DAN `missed_event_unit` naik `>= 3%`.
3. `H3_POL5_EnsembleDelay` (seluruh skenario, `POL_5` vs `POL_0`):
   - `forecast_error_unit` turun `>= 5%` DAN `forecast_delay_tick` naik `>= 3%`.
4. Interaksi `POL_1 × POL_2` (via `POL_8`) dan plasebo jalur label-nol identik bit-demi-bit dengan kontrol.
