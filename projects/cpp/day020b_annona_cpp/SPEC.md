# SPEC.md — Annona (`day020b`, Konsep S35, Skala `11e15`, C++20)

**Judul Proyek:** Annona: Federasi Koperasi Komoditas dan Lumbung Sintetis  
**Kode Konsep:** S35 (Koperasi komoditas dan lumbung; stok penyangga, harga musiman, dan distribusi)  
**Lingkup Sintetis:** Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data harga komoditas, stok pangan, kebijakan pangan, atau panduan koperasi dunia nyata. Anggota dan pedagang direpresentasikan sebagai kelompok abstrak tanpa kalibrasi empiris.

---

## 1. Dimensi Terkunci (Skala `11e15`)

| Besaran | Nilai Wajib |
|---|---:|
| Entitas (`ENT_0000`–`ENT_1019`) | 1.020 |
| Peran kanonis (`22` keluarga × `15` peran) | 330 |
| Ekosistem (`34` entitas per ekosistem) | 30 |
| Skenario faktorial (`10 × 9 × 5 × 4 × 6 × 9`) | 97.200 |
| Pasangan berarah per skenario (`1020 × 1019`) | 1.039.380 |
| Langkah waktu (`tick` abstrak, 3 musim × 210) | 630 |
| Tahap (`S001`–`S165`, kelompok `A`–`H`) | 165 |
| Kriteria a priori | 15 |
| SVG valid (`>= 6` tipe grafik, `<= 15.360` B) | ≥ 6.555 |
| Entri manifest logis | ≥ 105.470 |
| Baris logika C++ non-katalog | ≥ 2.775 |
| Butir teori dokumen unik | ≥ 35 |

---

## 2. Mekanisme Inti (Fungsi C++20 Nyata)

1. `annona::stock::ProcureAndHoldBuffer` (`src/stock.cpp`, `src/spoilage.cpp`):
   Stok penyangga dipasok oleh panen musiman (`HRV_0`–`HRV_4`, dimodulasi `Gamma`/`LogNormal`), ditahan di lumbung, dan menyusut akibat pembusukan (`Weibull(k, lambda)` waktu hingga pembusukan) menurut kelembapan dan lama simpan (`D8_MoistureSpoilage`).
2. `annona::pricing::SetSeasonalPrice` (`src/pricing.cpp`):
   Harga musiman bergerak menurut rasio sisa stok terhadap permintaan aktif (`PriceBoards`, `MarketScouts`); lonjakan harga memengaruhi kedatangan pesanan (`Poisson`) dan peluang pesanan gugur (`Beta(alpha, beta)`).
3. `annona::distribution::DistributeToMembers` (`src/distribution.cpp`):
   Stok didistribusikan ke anggota kecil, pedagang besar, dan depo ekspor menurut enam aturan prioritas (`RULE_0`–`RULE_5`: `FirstCome`, `OldestOrderFirst`, `StockAware`, `FairShare`, `SmallholderPriority`, `AdaptivePrice`) dan ruang simpan tersedia; ruang simpan yang tidak terpakai dicatat sebagai `idle_lost_storage_unit` (`no_show_idle_storage_unit` dan `offseason_idle_storage_unit`).
4. `annona::pairs::EvaluateAllPairs` (`src/pairs.cpp`):
   Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, memakai tabel struct-of-arrays (`WorkerScratch`), bitmap kunjungan `1020 × 1020` bit (`loop_allocs == 0`), atribut kedua entitas, graf eksplisit `EcoGraph`, dan derau deterministik `SplitMix64` `(i, j, scenario)`. Pasangan tanpa jalur proses dicatat sebagai `no_process_route`.

---

## 3. Unit Akuntansi & Tiga Neraca Independen

Unit diskret sintetis: `order-unit`, `stock-unit`, `storage-unit`, dan `tick` abstrak. Semua komponen dihitung dari prosesnya sendiri (bukan residu) dan diuji beresidu nol:

1. **Neraca Pesanan** (`OrderLedgerResidual`):
   `initial_unmet_order_unit + arriving_order_unit = fulfilled_order_unit + lapsed_order_unit + final_unmet_order_unit`
   Transfer internal antar-lumbung dalam federasi tidak dihitung ganda sebagai kedatangan atau pemenuhan sistem.
2. **Neraca Stok** (`StockLedgerResidual`):
   `initial_buffer_stock_unit + procured_stock_unit = distributed_stock_unit + spoiled_stock_unit + final_buffer_stock_unit`
3. **Neraca Ruang Simpan** (`StorageLedgerResidual`):
   `initial_free_storage_unit + opened_storage_unit = used_storage_unit + idle_lost_storage_unit + final_free_storage_unit`

---

## 4. Ekosistem (30) & Graf Lumbung Eksplisit (`10` Klaster)

Empat ekosistem awal terkunci: `GrainStores`, `OilStores`, `TuberStores`, `ExportDepots`.  
26 komponen sintetis: `RiceMills`, `CornDryers`, `PalmPressers`, `CassavaProcessors`, `SweetPotatoCurers`, `WarehouseInspectors`, `FumigationCrews`, `MoistureLabs`, `PriceBoards`, `MarketScouts`, `TransportTrucks`, `PortTerminals`, `CustomsDesks`, `CreditUnions`, `MemberRegistries`, `HarvestForecasters`, `SeedSuppliers`, `FarmerGroups`, `Wholesalers`, `RetailKiosks`, `ReliefAgencies`, `PestWatchers`, `BaggingLines`, `WeighStations`, `AuditCommittees`, `LoanOfficers`.

Pengelompokan deterministik ke `10` klaster (`0..9`):
- `0` Lumbung Biji-bijian (`GrainStores`, `RiceMills`, `CornDryers`)
- `1` Lumbung Minyak (`OilStores`, `PalmPressers`, `BaggingLines`)
- `2` Lumbung Umbi (`TuberStores`, `CassavaProcessors`, `SweetPotatoCurers`)
- `3` Depo & Pelabuhan Ekspor (`ExportDepots`, `PortTerminals`, `CustomsDesks`)
- `4` Pemasok & Panen (`SeedSuppliers`, `FarmerGroups`, `HarvestForecasters`)
- `5` Pengujian & Inspeksi (`WarehouseInspectors`, `FumigationCrews`, `MoistureLabs`)
- `6` Harga & Pasar (`PriceBoards`, `MarketScouts`, `WeighStations`)
- `7` Anggota & Penyalur (`MemberRegistries`, `Wholesalers`, `RetailKiosks`)
- `8` Angkutan & Bantuan (`TransportTrucks`, `ReliefAgencies`, `PestWatchers`)
- `9` Kredit & Audit (`CreditUnions`, `AuditCommittees`, `LoanOfficers`)

Tipe tepi graf `EcoGraph`: `no_process_route`, `shared_store`, `supply_route`, `price_link`, `storage_link`, dan `capacity_conflict`.

---

## 5. Grid Skenario (`97.200` Skenario) & Kebijakan (`POL_0`–`POL_8`)

- **9 Rezim Permintaan (`DEM_0`–`DEM_8`):** `LowStable`, `ModerateStable`, `HolidayPeak`, `LeanSeasonPeak`, `ReliefPulse`, `RightTailSpike`, `WeeklyMarketWave`, `SeasonalShift`, `ClusterCorrelated` (`Poisson`).
- **5 Rezim Panen (`HRV_0`–`HRV_4`):** `LooseStable`, `TightStable`, `SeasonalHarvest`, `HeavyTailCropFailure`, `CorrelatedProducerFailure`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):** pengali kapasitas sintetis `{0.75, 1.00, 1.28, 1.56}` untuk ruang simpan, stok penyangga awal, dan anggaran.
- **6 Aturan Distribusi (`RULE_0`–`RULE_5`):** `FirstCome`, `OldestOrderFirst`, `StockAware`, `FairShare`, `SmallholderPriority`, `AdaptivePrice`.
- **10 Profil Gangguan (`D0`–`D9`):**
  - `D0_Nominal`: tanpa gangguan.
  - `D1_HarvestGlut`: panen melimpah 50 tick (`140..190`).
  - `D2_DroughtShortfall`: kemarau menurunkan pasokan 45% & menaikkan harga selama 40 tick (`220..260`).
  - `D3_PestOutbreak`: hama memangkas stok klaster `0` & `2` selama 40 tick (`180..220`).
  - `D4_PortCongestion`: pelabuhan macet selama satu musim (`210..420`).
  - `D5_PriceCollapse`: harga jatuh selama satu musim (`210..420`).
  - `D6_FloodRoadCut`: banjir memutus jalan klaster `1` & `8` selama 30 tick (`300..330`).
  - `D7_ReliefSurge`: lembaga bantuan memesan serentak selama 30 tick (`100..130`).
  - `D8_MoistureSpoilage`: kelembapan tinggi mempercepat pembusukan selama satu musim (`420..630`).
  - `D9_CompoundDroughtPest`: kemarau bersamaan dengan hama (`210..260`).
- **9 Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0`: kontrol baseline.
  - `POL_1`: harga musiman dinamis menurut sisa stok (meredam lonjakan harga, menaikkan pesanan gugur).
  - `POL_2`: pelepasan stok penyangga terjadwal (menurunkan puncak harga, memperpanjang tunggu petani kecil).
  - `POL_3`: lumbung penyangga tambahan di sentra utama (menurunkan pesanan gugur & puncak harga, menaikkan biaya & ruang hilang).
  - `POL_4`: perluasan depo ekspor (memperpendek tunggu ekspor, menaikkan ruang simpan menganggur di luar musim).
  - `POL_5`: sistem pra-pesanan (menurunkan tunggu pesanan, menaikkan ruang hilang tidak diambil).
  - `POL_6`: prioritas anggota kecil (memperpendek tunggu anggota kecil, memperpanjang tunggu pedagang besar).
  - `POL_7`: subsidi angkutan ke lumbung (menurunkan pesanan gugur secara tidak merata).
  - `POL_8`: paket `POL_2 + POL_3` dengan anggaran bersama.

---

## 6. Hipotesis A Priori, Falsifier, Interaksi, & Plasebo

1. `H1_POL2_PricePeakSmallholderWait`: pada `D2_DroughtShortfall`, `POL_2` menurunkan `price_peak_unit` ≥ 5% dan menaikkan `smallholder_wait_tick` ≥ 3% dibanding `POL_0`. Falsifier: salah satu arah atau ambang gagal.
2. `H2_POL5_ReservationNoShow`: `POL_5` menurunkan `order_wait_tick` ≥ 5% dan menaikkan `no_show_idle_storage_unit` ≥ 3% dibanding `POL_0`. Falsifier: salah satu syarat gagal.
3. `H3_POL4_ExportIdle`: `POL_4` menurunkan `export_wait_tick` ≥ 5% dan menaikkan `offseason_idle_storage_unit` ≥ 3% dibanding `POL_0`. Falsifier: salah satu arah atau ambang gagal.
4. **Interaksi `POL_1 × POL_2`:** dievaluasi dengan membandingkan efek gabungan terhadap jumlah efek tunggal (`InteractionGap`).
5. **Kontrol Negatif Plasebo:** jalur label-nol memakai aliran PRNG identik dengan `POL_0` (identik bit demi bit pada seed sama).

---

## 7. Metrik & 15 Kriteria

Metrik: `fulfilled_order_unit`, `lapsed_order_unit`, `distributed_stock_unit`, `spoiled_stock_unit`, `price_peak_unit`, `order_wait_tick`, `smallholder_wait_tick`, `grain_wait_tick`, `export_wait_tick`, `no_show_idle_storage_unit`, `offseason_idle_storage_unit`, `supply_access_gap_ratio`, `median_recovery_tick`, `pair_interaction_score`.  
Status kriteria (`C01`–`C15`) dihitung secara algoritmik dari nilai terukur terhadap ambang SPEC (`tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`). Ambang `SE >= 1e-6`, signifikansi `>= 3 SE`, dan tanda `hampa` jika `|t| > 1e3` atau `|d| > 50`.
