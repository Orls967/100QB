# SPEC.md — Kimjang (`day018b`, Konsep S20, Skala `11e15` [1,5× Output/Baris/Teori], Go 1.22+)

**Judul Proyek:** Kimjang: Federasi Makanan Sekolah dan Bank Pangan Sintetis  
**Kode Konsep:** S20 (Makanan sekolah dan bank pangan)  
**Lingkup Sintetis:** Seluruh entitas, parameter, distribusi, kebijakan, dan keluaran adalah asumsi model sintetis untuk studi metodologi simulasi; bukan data gizi, penilaian keamanan pangan, nasihat operasional, atau panduan operasi bank pangan dunia nyata.

---

## 1. Dimensi Terkunci (Skala `11e15` + 1,5× Batas Keluaran/Baris/Teori)

| Besaran | Nilai |
|---|---:|
| Entitas (`ENT_0000`–`ENT_1019`) | 1.020 |
| Peran kanonis (`22` keluarga × `15`) | 330 |
| Ekosistem (`34` entitas/ekosistem) | 30 |
| Skenario faktorial (`10 × 9 × 5 × 4 × 6 × 9`) | 97.200 |
| Pasangan berarah per skenario (`1020 × 1019`) | 1.039.380 |
| Langkah waktu (`tick` abstrak, 3 siklus × 210) | 630 |
| Tahap (`S001`–`S165`, kelompok `A`–`H`) | 165 |
| Kriteria a priori | 15 |
| SVG valid (`>= 6` tipe, `<= 15.360` B) | ≥ 9.840 |
| Entri manifest logis | ≥ 158.205 |
| Baris logika Go | ≥ 4.170 |
| Butir teori dokumen | ≥ 53 |

---

## 2. Mekanisme Inti (Fungsi Go 1.22+ Nyata)

1. `stock.AgeAndSpoilPerishableStock` (`internal/stock/stock.go`): menua stok mudah rusak melintasi 4 tingkat kesegaran (`Fresh`, `Good`, `NearExpiry`, `Critical`), membusukkan stok melewati umur simpan (`Weibull`), dipercepat kegagalan rantai dingin (`D1`, `D9`) dan luapan di luar kapasitas gudang dingin.
2. `distribution.ScheduleFoodDistribution` (`internal/distribution/distribution.go`): menjadwalkan pengiriman dari `FoodBanks`/`ColdStorageRooms` ke `SchoolKitchens`/`Pantries` menurut `DistributionCalendars`, kapasitas `RefrigeratedVans` dan `VolunteerShifts`, jarak, serta `DispatchPriority` (`RULE_0`–`RULE_5`).
3. `donation.MatchDonationsToNeed` (`internal/donation/donation.go`): membangkitkan donasi dan surplus pasar tak teratur (`DON_0`–`DON_4`), mencocokkan jenis/kesegaran/lokasi terhadap kebutuhan dan ruang simpan; penawaran yang tak cocok atau terlambat diterima (`POL_3`) hilang.
4. `pairs.EvaluateAllPairs` (`internal/pairs/pairs.go`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, menggunakan `WorkerScratch` pra-alokasi (`loop_allocs == 0`), bitmap kunjungan, atribut kedua entitas, graf `EcoGraph`, dan derau deterministik hash `(i, j, skenario)`. Pasangan tanpa jalur proses dicatat sebagai `no_process_route`.

---

## 3. Unit Akuntansi & Tiga Neraca Independen

Unit diskret sintetis: `food-unit`, `meal-unit`, `credit-unit`, dan `tick` abstrak.

1. **Neraca Stok Pangan** (`stock.EcoStockState.FoodStockLedgerResidual`):
   `initial_food_stock_unit + donated_food_unit + purchased_food_unit + internal_in = distributed_food_unit + spoiled_food_unit + internal_out + final_food_stock_unit` (`sum(internal_in) == sum(internal_out)`, residu wajib `0`).
2. **Neraca Kebutuhan Makan** (`distribution.MealDemandState.MealDemandLedgerResidual`):
   `initial_waiting_meal_demand_unit + arrived_meal_demand_unit = served_meal_unit + unmet_meal_demand_unit + final_waiting_meal_demand_unit` (residu wajib `0`).
3. **Neraca Anggaran** (`budget.BudgetState.BudgetLedgerResidual`):
   `initial_budget_credit_unit + donation_cash_credit_unit = procurement_spend_credit_unit + logistics_spend_credit_unit + final_budget_credit_unit` (residu wajib `0`).

---

## 4. Ekosistem & Graf Operasional Eksplisit

30 ekosistem (`34` entitas/ekosistem): `SchoolKitchens`, `FoodBanks`, `MarketSurplus`, `Pantries`, `ColdStorageRooms`, `DryGoodsStores`, `ProduceCrates`, `DonorNetworks`, `GroceryPartners`, `FarmGleaners`, `DeliveryRoutes`, `VolunteerShifts`, `NutritionistDesks`, `MenuPlanners`, `AllergenControls`, `StudentRegistries`, `WeekendPackPrograms`, `HolidayGapMeals`, `FoodSafetyInspectors`, `ExpiryAuditors`, `RefrigeratedVans`, `PackingLines`, `CommunityFridges`, `CashDonationFunds`, `ProcurementDesks`, `SurplusBrokers`, `DistributionCalendars`, `DemandForecasters`, `WasteDiversionBins`, `PartnerCoordinators`.

Graf `EcoGraph` menghubungkan `DonorNetworks`/`GroceryPartners`/`MarketSurplus` → `FoodBanks`/`ColdStorageRooms` (`donation_match`), hub → penerima/logistik (`cold_chain_dependency`), logistik → penerima/hub (`calendar_window`), inspeksi/audit/limbah → rantai dingin (`spoilage_risk`), dan klaster sama (`shared_route`); sisanya dicatat `no_process_route`.

---

## 5. Grid Skenario (`97.200` Skenario)

- **9 Rezim Kebutuhan (`NEED_0`–`NEED_8`):** `LowStable`, `HighStable`, `SchoolWeekdays`, `HolidaySurge`, `RightTailSpike`, `SchoolDominant`, `PantryDominant`, `DelayedPulse`, `ClusterCorrelated` (`Poisson`).
- **5 Rezim Donasi (`DON_0`–`DON_4`):** `LowSteady`, `ModerateVar`, `ZeroInflatedGlut` (`ZIP(0.65, 13.5)`), `Seasonal`, `ClusterCorrelated`, dikalikan massa `LogNormal`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`):** pengali kapasitas sintetis `{0.76, 1.00, 1.28, 1.55}` untuk gudang dingin, stok, armada van, dan relawan.
- **6 Aturan Operasi (`RULE_0`–`RULE_5`):** `FreshnessFirst`, `NeedFirst`, `CostFirst`, `EquityFirst`, `SpoilageMinimizing`, `AdaptiveCalendar` dengan fungsi `DispatchPriority` berbeda bentuk.
- **10 Profil Gangguan (`D0`–`D9`):** `D0_Nominal`, `D1_ColdChainFailure` (tick `180..210`, klaster 0–1), `D2_DonationDrought` (tick `210..420`, `0.35×`), `D3_DemandSurge` (tick `100..150`, `1.65×`), `D4_SurplusGlut` (tick `120..150`, `2.80×`), `D5_TransportDisruption` (tick `200..240`, armada=1), `D6_VolunteerShortage` (tick `210..420`), `D7_SupplierRecall` (tick `240..260`, klaster 2), `D8_ForecastMiss` (tick `210..420`, `1.85×` pengadaan), `D9_CompoundColdChainSurgeDrought` (tick `300..340`).
- **9 Kebijakan (`POL_0`–`POL_8`):** `POL_0` kontrol, `POL_1` rotasi FEFO + redistribusi dini, `POL_2` tambahan gudang dingin, `POL_3` pencocokan donasi ketat, `POL_4` paket akhir pekan & liburan, `POL_5` konsolidasi rute, `POL_6` pengadaan berbasis prakiraan, `POL_7` kulkas komunitas, `POL_8` paket `POL_1 + POL_2` beranggaran bersama.

---

## 6. Hipotesis A Priori, Falsifier, Interaksi, dan Plasebo

1. `H1_POL1_RotationHandling`: pada `D1`, `POL_1` menurunkan `spoiled_food_unit` ≥ 5% dan menaikkan `handling_cost_credit_unit` ≥ 3% vs `POL_0`. Falsifier: salah satu arah atau ambang gagal.
2. `H2_POL3_MatchingLoss`: `POL_3` menaikkan `need_match_ratio` ≥ 5% dan menaikkan `lost_donation_offer_unit` ≥ 3% vs `POL_0`. Falsifier: salah satu syarat gagal.
3. `H3_POL5_RouteConsolidation`: `POL_5` menurunkan `logistics_cost_credit_unit` ≥ 5% dan menaikkan `delivery_wait_tick` ≥ 3% vs `POL_0`. Falsifier: salah satu syarat gagal.
4. **Interaksi `POL_1 × POL_2`:** efek gabungan `POL_8` dibanding jumlah `POL_1 + POL_2` (`InteractionGap = POL_8 - (POL_1 + POL_2)`).
5. **Kontrol Negatif Plasebo:** jalur label-nol memakai aliran PRNG identik dengan `POL_0` (identik bit demi bit pada seed sama).

---

## 7. Metrik & 15 Kriteria

Metrik: `served_meal_unit`, `unmet_meal_demand_unit`, `spoiled_food_unit`, `distributed_food_unit`, `handling_cost_credit_unit`, `logistics_cost_credit_unit`, `need_match_ratio`, `lost_donation_offer_unit`, `delivery_wait_tick`, `equity_gap_ratio`, `cold_storage_utilization_ratio`, `median_recovery_tick`, `pair_interaction_score`.  
Kriteria `C01`–`C15` dievaluasi dengan status sah (`tercapai`, `sebagian`, `belum tercapai`, `hampa`, `belum diketahui`).
