# SPEC.md — Meitheal (`day018c`, Konsep S21, Skala `11e15` [1,5× Output/Baris/Teori], Rust 2021)

**Judul Proyek:** Meitheal: Federasi Stok Obat Esensial dan Kekosongan Apotek Sintetis  
**Kode Konsep:** S21 (Stok obat esensial dan kekosongan apotek)  
**Lingkup Sintetis:** Seluruh entitas, parameter, distribusi, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data medis atau farmasi, penilaian kebutuhan obat, atau panduan operasi apotek dunia nyata.

---

## 1. Dimensi Terkunci (Skala `11e15` + 1,5× Batas Keluaran/Baris/Teori)

| Besaran | Nilai |
|---|---:|
| Entitas (`ENT_0000`–`ENT_1019`) | 1.020 |
| Peran kanonis (`22` keluarga × `15`) | 330 |
| Ekosistem (`34` entitas/ekosistem) | 30 |
| Klaster pasokan sintetis | 10 |
| Skenario faktorial (`10 × 9 × 5 × 4 × 6 × 9`) | 97.200 |
| Pasangan berarah per skenario (`1020 × 1019`) | 1.039.380 |
| Langkah waktu (`tick` abstrak, 3 siklus × 210) | 630 |
| Tahap (`S001`–`S165`, kelompok `A`–`H`) | 165 |
| Kriteria a priori | 15 |
| SVG valid (`>= 6` tipe, `<= 15.360` B) | ≥ 9.840 |
| Entri manifest logis | ≥ 158.205 |
| Baris logika Rust | ≥ 4.170 |
| Butir teori dokumen | ≥ 53 |

---

## 2. Mekanisme Inti (Fungsi Rust 2021 Nyata)

1. `ordering::place_replenishment_orders` (`src/ordering.rs`): tiap lokasi memesan ulang menurut titik pesan, stok pengaman (`POL_1`/`POL_8`), prakiraan (`POL_7`), dan `OperationRule` (`RULE_0`–`RULE_5`); pesanan menempuh waktu tunggu (`CAP_0`–`CAP_3` + `D5`) dan ukuran batch (`LogNormal`).
2. `supply::propagate_supplier_disruption` (`src/supply.rs`): gangguan pemasok tunggal (`D1`, `D9`, `SUPPLY_2`) menjalar secara berjenjang ke kelompok lokasi pada klaster pasokan yang sama.
3. `expiry::age_and_expire_stock` (`src/expiry.rs`): stok menua per batch (`Fresh` → `MidLife` → `NearExpiry` → kedaluwarsa), dipercepat kegagalan rantai dingin (`D4`, `D9`) dan penarikan batch (`D2`).
4. `pairs::evaluate_all_pairs` (`src/pairs.rs`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, dengan `WorkerScratch` pra-alokasi (`loop_allocs == 0`), bitmap kunjungan, atribut kedua entitas, graf `eco_graph`, dan derau deterministik hash `(i, j, skenario)`. Pasangan tanpa jalur proses dicatat sebagai `no_process_route`.

---

## 3. Unit Akuntansi & Tiga Neraca Independen

Unit diskret sintetis: `stock-unit`, `prescription-unit`, `order-unit`, dan `tick` abstrak.

1. **Neraca Stok Obat** (`stock::EcoMedState::stock_ledger_residual`):
   `initial_stock_unit + received_stock_unit + internal_in = dispensed_stock_unit + expired_stock_unit + internal_out + final_stock_unit` (`sum(internal_in) == sum(internal_out)`, residu wajib `0`).
2. **Neraca Resep** (`stock::EcoMedState::rx_ledger_residual`):
   `initial_waiting_prescription_unit + arrived_prescription_unit = filled_prescription_unit + unfilled_prescription_unit + final_waiting_prescription_unit` (residu wajib `0`).
3. **Neraca Pesanan** (`ordering::OrderLedger::residual`):
   `initial_open_order_unit + placed_order_unit = delivered_order_unit + cancelled_order_unit + final_open_order_unit` (residu wajib `0`).

---

## 4. Ekosistem & Graf Operasional Eksplisit

30 ekosistem (`34` entitas/ekosistem): `RuralPharmacies`, `ClinicStores`, `HospitalWards`, `DistributorHubs`, `SingleSourceSuppliers`, `ManufacturingBatches`, `ColdChainStores`, `ColdChainVans`, `EmergencyOrderDesks`, `PrescriptionQueues`, `ShortageMonitors`, `RegionalWarehouses`, `CustomsClearance`, `QualityReleaseLabs`, `SubstitutionPanels`, `PharmacistRosters`, `ClinicDemandForecasters`, `HospitalFormularies`, `PriceControlDesks`, `ImportPermits`, `ShelfLifeAuditors`, `DonationPools`, `LastMileCouriers`, `StockTransferDesks`, `RecallManagers`, `MobileClinicTeams`, `BufferStockReserves`, `OutbreakSignals`, `TenderCommittees`, `PaymentSettlementDesks`.

Graf `eco_graph` memetakan `SingleSourceSuppliers`/`ManufacturingBatches` → `DistributorHubs`/`RegionalWarehouses` → `RuralPharmacies`/`ClinicStores`/`HospitalWards` (`allocation_quota`), jalur terpisah `EmergencyOrderDesks` (`emergency_lane`) dan `StockTransferDesks` (`transfer_route`), ketergantungan rantai dingin/kedaluwarsa (`expiry_dependency`), klaster pasokan sama (`shared_supplier`), dan sisanya `no_process_route`.

---

## 5. Grid Skenario (`97.200` Skenario)

- **9 Rezim Permintaan (`DEMAND_0`–`DEMAND_8`):** `LowStable`, `HighStable`, `SeasonalOsc`, `OutbreakSpike`, `RightTailSpike`, `RuralDominant`, `HospitalDominant`, `DelayedPulse`, `ClusterCorrelated` (`Poisson`).
- **5 Rezim Keandalan Pasokan (`SUPPLY_0`–`SUPPLY_4`):** `Reliable`, `RareIndependent`, `ClusteredSupplier`, `LongBatchDelay`, `QuotaConstrained`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):** pengali kapasitas `{0.78, 1.00, 1.26, 1.52}` dan waktu tunggu dasar `{7, 5, 4, 3}` tick.
- **6 Aturan Operasi (`RULE_0`–`RULE_5`):** `FillRateFirst`, `ShelfLifeFirst`, `CostFirst`, `EquityFirst`, `BufferFirst`, `AdaptiveReorder`.
- **10 Profil Gangguan (`D0`–`D9`):** `D0_Nominal`, `D1_SupplierOutage` (tick `180..220`, klaster `0..4`), `D2_BatchQualityRecall` (tick `240..260`, klaster `2`), `D3_DemandSurge` (tick `100..150`, `1.65×`), `D4_ColdChainFailure` (tick `150..180`, klaster `0..2`), `D5_CustomsDelay` (tick `210..420`, `+4` tick), `D6_RuralTransportDisruption` (tick `140..180`, `0.75×`), `D7_ForecastBias` (tick `210..420`), `D8_TenderFailure` (tick `210..420`, `0.65×`), `D9_CompoundOutageSurgeColdChain` (tick `280..330`).
- **9 Kebijakan (`POL_0`–`POL_8`):** `POL_0` kontrol, `POL_1` stok pengaman lebih besar, `POL_2` pemasok kedua, `POL_3` jalur cepat pesanan darurat, `POL_4` transfer antar-apotek, `POL_5` redistribusi FEFO, `POL_6` protokol substitusi, `POL_7` pemesanan berbasis prakiraan, `POL_8` paket `POL_1 + POL_2` beranggaran bersama.

---

## 6. Hipotesis A Priori, Falsifier, Interaksi, dan Plasebo

1. `H1_POL1_BufferExpiry`: pada `D1`, `POL_1` menurunkan `unfilled_prescription_unit` ≥ 5% dan menaikkan `expired_stock_unit` ≥ 3% vs `POL_0`. Falsifier: salah satu arah atau ambang gagal.
2. `H2_POL3_EmergencyPremium`: `POL_3` menurunkan `shortage_duration_tick` ≥ 10% dan menaikkan `emergency_premium_credit_unit` ≥ 3% vs `POL_0`. Falsifier: salah satu syarat gagal.
3. `H3_POL4_TransferDepletion`: `POL_4` menurunkan `unfilled_prescription_unit` lokasi penerima ≥ 5% dan menaikkan `stockout_tick` lokasi pemberi ≥ 3% vs `POL_0`. Falsifier: salah satu arah atau ambang gagal.
4. **Interaksi `POL_1 × POL_2`:** efek gabungan `POL_8` dibanding jumlah `POL_1 + POL_2` (`InteractionGap = POL_8 - (POL_1 + POL_2)`).
5. **Kontrol Negatif Plasebo:** jalur label-nol memakai aliran PRNG identik dengan `POL_0` (identik bit demi bit pada seed sama).

---

## 7. Metrik & 15 Kriteria

Metrik: `filled_prescription_unit`, `unfilled_prescription_unit`, `expired_stock_unit`, `stockout_tick`, `shortage_duration_tick`, `emergency_premium_credit_unit`, `order_lead_time_tick`, `buffer_stock_utilization_ratio`, `supplier_dependence_ratio`, `transfer_handling_unit`, `fill_rate_equity_gap_ratio`, `median_recovery_tick`, `pair_interaction_score`.  
Kriteria `C01`–`C15` dievaluasi dengan status sah (`tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`).
