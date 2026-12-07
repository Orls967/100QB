# SPEC — Agora (day018l, Konsep S29, C++20, Skala 11e15)

## 1. Lingkup Sintetis
Seluruh entitas, parameter, distribusi, kapasitas, kebijakan, dan keluaran adalah asumsi model sintetis untuk eksperimen komputasional; bukan data perkotaan, nasihat hukum, atau panduan penegakan dunia nyata.

## 2. Dimensi Terkunci (`11e15`)
- Entitas: `1.020` (`ENT_0000`–`ENT_1019`)
- Peran kanonis: `330` (`22` keluarga × `15` peran; setiap peran dipakai minimal `3` entitas)
- Ekosistem: `30` (`34` entitas per ekosistem):
  `DayMarkets`, `NightMarkets`, `FoodStalls`, `FleaGrounds`, `SpiceStalls`, `ProduceStalls`, `ClothingStalls`, `ToolStalls`, `FoodCarts`, `CraftBooths`, `BookStalls`, `FlowerStalls`, `FishStalls`, `MeatStalls`, `MarketOffices`, `PermitDesks`, `FeeCollectors`, `CleaningCrews`, `SecurityPatrols`, `ParkingAreas`, `PedestrianLanes`, `StorageSheds`, `WholesaleSuppliers`, `VendorAssociations`, `FootTrafficCounters`, `PaymentTerminals`, `WeatherCanopies`, `HealthInspectors`, `FundingPrograms`, `ElectricityHookups`.
- Klaster pasar: `10` klaster deterministik (`CLU_00`–`CLU_09`).
- Graf pasar eksplisit (`Registry::Build`): pedagang mengajukan izin ke `MarketOffices`/`PermitDesks`, lapak di `DayMarkets`/`NightMarkets`/`FleaGrounds` terhubung ke `PedestrianLanes` dan `FootTrafficCounters`, pelanggan mengalir lewat lorong, serta `SecurityPatrols`/`HealthInspectors`/`FeeCollectors` berpatroli dan memungut retribusi.
- Pasangan berarah per skenario: `1.039.380` (`1020 × 1019`, `self_pairs = 0`).
- Langkah waktu: `630` tick dalam 3 musim pasar sintetis (`0..210`, `210..420`, `420..630`).
- Tahap wajib: `165` (`S001`–`S165`).

## 3. Tiga Neraca Konservasi Independen (Residu Wajib = 0)
1. **Neraca lapak (`slot-unit`)**:
   `initial_vacant_stall_slot_unit + released_stall_slot_unit = allocated_stall_slot_unit + withdrawn_stall_slot_unit + final_vacant_stall_slot_unit`
2. **Neraca pelanggan (`customer-unit`)**:
   `initial_browsing_customer_unit + arriving_customer_unit = purchasing_customer_unit + departed_customer_unit + final_browsing_customer_unit`
3. **Neraca izin (`permit-unit`)**:
   `initial_valid_permit_unit + issued_permit_unit = expired_permit_unit + revoked_permit_unit + final_valid_permit_unit`

## 4. Mekanisme Inti C++20 (`include/` & `src/`)
1. `AllocateStallSlots` (`src/slots.cpp`): mengalokasikan lapak tersedia menurut aturan alokasi (`RULE_0`–`RULE_5`), izin valid, dan kecocokan lokasi; lapak selesai/ditarik dilepas kembali.
2. `IssueAndEnforcePermits` (`src/permits.cpp` & `src/enforcement.cpp`): menerbitkan izin baru, mencatat izin kedaluwarsa (`expired_permit_unit`), dan mencabut izin lewat patroli penegakan (`revoked_permit_unit`, `vendor_exit_unit`, `small_vendor_exclusion_ratio`).
3. `TurnOverCustomers` (`src/customers.cpp`): memodelkan kedatangan pelanggan menurut rezim pejalan kaki (`FOOT_0`–`FOOT_8`), pembelian (`purchasing_customer_unit`), kepergian (`departed_customer_unit`), dan retribusi (`fee_revenue_unit`).
4. `EvaluateAllPairs` (`src/pairs.cpp`): mengevaluasi seluruh `1.039.380` pasangan berarah `(i,j)` (`i != j`) dengan alasan domain (`no_process_route`, `shared_lane`, `slot_adjacency`, `permit_link`, `customer_flow`, `enforcement_route`), bergantung pada atribut kedua entitas dan `PairHashNoise(i, j, scenario_id)`.

## 5. Grid Skenario (97.200 Skenario)
`10 gangguan × 9 rezim lalu lintas pejalan × 5 rezim perizinan × 4 kapasitas × 6 aturan × 9 kebijakan = 97.200`.
- **9 Rezim Pejalan (`FOOT_0`–`FOOT_8`)**: sepi stabil, sedang stabil, puncak harian, puncak akhir pekan, pulsa festival pendek, lonjakan berekor kanan, pola malam, pergeseran musim, lalu lintas berkorelasi klaster lorong.
- **5 Rezim Perizinan (`PERMIT_0`–`PERMIT_4`)**: longgar, sedang, ketat berkala, penegakan sporadis berekor panjang, penegakan berkorelasi klaster pasar.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: jumlah lapak (`slot_cap`: `80/110/145/185`), kapasitas lorong (`lane_cap`: `120/165/215/270`), dan kru penegakan (`patrol_cap`: `10/16/22/30`).
- **6 Aturan Operasi (`RULE_0`–`RULE_5`)**: `RevenueFirst`, `FairnessFirst`, `TurnoverFirst`, `SafetyFirst`, `LegalFirst`, `AdaptiveAllocation`.
- **10 Gangguan (`D0`–`D9`)**: `D0_Nominal`, `D1_FestivalCrowd` (50 tick), `D2_RainStorm` (40 tick), `D3_PermitCrackdown` (1 musim, klaster 0..3), `D4_SupplierDisruption` (40 tick), `D5_FeeIncrease` (1 musim), `D6_FireClosure` (30 tick), `D7_CompetingMall` (1 musim), `D8_PowerOutage` (30 tick), `D9_CompoundCrowdRain` (`D1 + D2`).
- **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0_Control`, `POL_1_LotterySlots`, `POL_2_ShiftRotation`, `POL_3_StrictEnforcement`, `POL_4_DynamicFees`, `POL_5_RainCanopies`, `POL_6_ExtendedNightHours`, `POL_7_AssociationSupport`, `POL_8_ComboRotationCanopies`.

## 6. Hipotesis A Priori, Interaksi, & Falsifier
- `H1_POL3_EnforcementExit`: pada `D3_PermitCrackdown`, `POL_3` menaikkan `permit_compliance_ratio` `>= 5%` dan menaikkan `vendor_exit_unit` `>= 3%` vs `POL_0` (`|t| >= 3.0`). Falsifier: salah satu arah/ambang gagal.
- `H2_POL4_PricingExclusion`: `POL_4` menaikkan `fee_revenue_unit` `>= 5%` dan menaikkan `small_vendor_exclusion_ratio` `>= 3%` vs `POL_0` (`|t| >= 3.0`). Falsifier: salah satu syarat gagal.
- `H3_POL2_RotationFriction`: `POL_2` menaikkan `slot_utilization_ratio` `>= 5%` dan menaikkan `setup_disruption_unit` `>= 3%` vs `POL_0` (`|t| >= 3.0`). Falsifier: salah satu arah/ambang gagal.
- Interaksi `POL_1 × POL_2`: diuji via efek undian (`POL_1`) dan rotasi shift (`POL_2`) pada `slot_utilization_ratio` & `revenue_equity_gap_ratio`.
- Plasebo kontrol negatif: jalur label-nol identik bit dengan `POL_0`.
