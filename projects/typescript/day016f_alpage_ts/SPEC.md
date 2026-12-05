# SPEC.md — Alpage (`day016f_alpage_ts`, Konsep S12, Skala 11e15)

## 1. Ruang Lingkup & Penyangkalan Sintetis

Proyek **Alpage** (`day016f_alpage_ts`) adalah simulasi federasi air lelehan gletser, penyimpanan hulu, dan alokasi hilir **100% sintetis** dalam TypeScript (Node >= 20). Seluruh stok salju, pulsa lelehan (`water-unit`), kapasitas reservoir/kanal, permintaan kota/pertanian/ekologis, parameter, dan keluaran adalah **ASUMSI model sintetis**; **bukan** prakiraan hidrologi, **bukan** data iklim/gletser nyata, dan **bukan** nasihat operasi sumber daya air.

### Pembeda dari Tiga Sim Terbaru
- `projects/go/day016e_hydria_go` (Hydria): fase pasang siklik, gelombang Weibull, korosi aset, dan dispatch energi jaringan.
- `projects/python/day016d_logos_py` (Logos): graf bipartit pasangan bahasa, pembelajaran jenuh, dan antrean review mutu.
- `projects/go/day016c_dugnad_go` (Dugnad): jadwal sukarela, kelelahan relawan, dan dispatch panggilan darurat.
- **`projects/typescript/day016f_alpage_ts` (Alpage)**: **pulsa musiman air lelehan asimetris sepanjang tiga siklus abstrak (`630` tick), stok salju sintetis (*snowpack*) dengan *carryover*, routing bertingkat hulu-hilir melalui reservoir induk-anak berkapasitas eksplisit, serta antrean alokasi prioritas kota, pertanian, dan reserve ekologis**.

## 2. Skala `11e15` (Terkunci oleh SIM-10)

| Besaran | Nilai Terkunci |
|---|---:|
| Entitas | `1.020` (`ENT_0000`–`ENT_1019`) |
| Peran kanonis | `330` (`22` keluarga × `15` peran, tiap peran `>= 3` entitas) |
| Ekosistem | `30` (`34` entitas per ekosistem) |
| Skenario faktorial | `97.200` (`10 × 9 × 5 × 4 × 6 × 9`) |
| Pasangan berarah per skenario | `1.039.380` (`1020 × 1019`, `self_pairs == 0`) |
| Langkah waktu | `630` tick (3 siklus pasokan @ 210 tick) |
| Tahap | `165` (`S001`–`S165`, kelompok A–H) |
| Kriteria a priori | `15` (`C01`–`C15`) |
| SVG | `>= 6.555` berkas valid XML, `<= 15.360` byte, `>= 6` jenis grafik |
| Manifest logis | `>= 105.470` entri |
| Baris logika TypeScript | `>= 2.775` (dilaporkan terpisah dari `total_lines`) |

## 3. Mekanisme Inti & Nama Fungsi TypeScript Nyata (SIM-14)

1. **`GenerateSeasonalMeltPulse`** (`src/melt.ts`):
   - Mengubah akumulasi positif berekor kanan (*Lognormal/Gamma*) dan persediaan salju sintetis (*snowpack*) menjadi pulsa lelehan asimetris per siklus (`210` tick) dengan ambang leleh, fraksi *carryover*, dan variasi stokastik rezim `MELT_0`–`MELT_8`.
2. **`RouteCascadeStorage`** (`src/cascade.ts`):
   - Mengalirkan air melalui graf induk-anak hulu-hilir (`UpperReservoirs → LowerReservoirs → AllocationJunctions`) pada 10 klaster dengan kapasitas penyimpanan, lag routing diskret, kehilangan evaporasi, transfer antarreservoir (`POL_5`), pembersihan sedimen (`POL_6`), dan *spill*.
3. **`AllocateByPriorityAndQueue`** (`src/allocation.ts`):
   - Mengalokasikan air ke permintaan kota (`TownIntakes`), pertanian (`ValleyFarms`), dan reserve ekologis (`EcologicalReserveReaches`) dengan fraksi alokasi Beta dan permintaan Poisson/ekor kanan diskret; mencatat kekurangan (`unmet_demand_water_unit`), antrean, dan `median_wait_tick`.
4. **`EvaluateAllPairs`** (`src/pairs.ts`):
   - Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, memakai bitmap `Uint8Array` `1020×1020` pra-alokasi per worker, dengan alasan domain eksplisit: `same_cascade`, `upstream_to_downstream`, `cross_cluster_transfer`, `blocked_by_topology`, `capacity_limited`, `reserve_conflict`.

## 4. Unit Akuntansi & Neraca Air Independen

- **Unit**: `1 water-unit` (volume diskret aman bagi integer presisi JavaScript), `1 tick` (langkah abstrak).
- **Neraca Air Independen** (`src/model.ts`):
  $$\text{initial\_storage\_water\_unit} + \text{melt\_inflow\_water\_unit} = \text{delivered\_water\_unit} + \text{evaporation\_loss\_water\_unit} + \text{spill\_water\_unit} + \text{final\_storage\_water\_unit}$$
Seluruh komponen dihitung independen tanpa residu aritmetis; transfer internal antar-simpul tidak dihitung ganda.

## 5. Grid Faktorial (`97.200` Skenario) & Kebijakan

1. **10 Gangguan (`D0`–`D9`)**: `D0_Nominal`, `D1_LowAccumulation` (-32%), `D2_EarlyMeltShift` (-30 tick), `D3_LateMeltShift` (+30 tick), `D4_CompressedMeltPulse` (lebar 0.75×, puncak 1.33×), `D5_ExtendedRecession` (resesi +30%), `D6_SedimentCapacityLoss` (-25% cap), `D7_TransferBranchOutage` (40 tick), `D8_EvaporationIncrease` (+50% selama 60 tick), `D9_CompoundLowSupplyDemandSurge` (-25% pasokan, +20% permintaan selama 50 tick).
2. **9 Rezim Lelehan (`MELT_0`–`MELT_8`)**: `MELT_0_BroadLow`, `MELT_1_BroadHigh`, `MELT_2_EarlyPeak`, `MELT_3_LatePeak`, `MELT_4_SharpEarlyLongRec`, `MELT_5_SharpLateShortRec`, `MELT_6_Bimodal`, `MELT_7_HighCarryover`, `MELT_8_HeavyRightTail`.
3. **5 Rezim Permintaan (`DEMAND_0`–`DEMAND_4`)**: `DEMAND_0_Balanced`, `DEMAND_1_TownPeak`, `DEMAND_2_FarmSync`, `DEMAND_3_FarmRightTail`, `DEMAND_4_AlternatingRegions`.
4. **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `{0.52, 0.78, 1.06, 1.48}`.
5. **6 Aturan (`RULE_0`–`RULE_5`)**: `BaselineCascade`, `StorageFirst`, `ReserveFirst`, `TownPriority`, `FarmRotation`, `AdaptiveCascade`.
6. **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0` kontrol; `POL_1` prefill hulu carryover; `POL_2` pelepasan berbasis prakiraan sintetis; `POL_3` reserve-first ekologis; `POL_4` rotasi jendela irigasi; `POL_5` transfer antarreservoir; `POL_6` pembersihan sedimen terjadwal; `POL_7` penjadwalan ulang permintaan; `POL_8` paket `POL_1 + POL_3` dengan batas kapasitas & reserve bersama.

## 6. Hipotesis, Trade-off, Interaksi, & Plasebo (Terkunci Sebelum Full Run)

- **Lantai statistik**: `SE >= 1e-6`, `|t| >= 3.0`, status `hampa` bila `|t| > 1e3` atau `|d| > 50`, `R = 30` replikasi CRN.
- **`H1_POL1_LateCarryover`**: pada rezim pulsa terlambat (`MELT_3`/`MELT_5`), `POL_1` menurunkan `unmet_demand_water_unit` `>= 5%` vs `POL_0` (`t <= -3`), tetapi menaikkan `spill_water_unit` pada rezim pulsa awal besar (`MELT_2`/`MELT_4`) `>= 3%` (`t >= 3`).
- **`H2_POL3_ReserveTradeoff`**: pada pasokan rendah, `POL_3` menaikkan `reserve_compliance_ratio` `>= 0.05` (`t >= 3`), tetapi menurunkan `delivered_water_unit` `>= 2%` vs `POL_0` (`t <= -3`).
- **`H3_POL2_ForecastError`**: saat prakiraan tepat, `POL_2` menurunkan `unmet_demand_water_unit` `>= 5%` (`t <= -3`); di bawah `D9` dengan kesalahan fase, menaikkan `spill_water_unit` atau `unmet_demand_water_unit` `>= 3%` (`t >= 3`).
- **Interaksi `POL_1 × POL_3` (`POL_8`)**: menguji sinergi vs saling meniadakan pada `reserve_compliance_ratio` dan `unmet_demand_water_unit` akibat batas penyimpanan bersama.
- **Plasebo (`SIM-13`)**: memakai aliran PRNG `xoshiro256++` dan urutan konsumsi identik dengan `POL_0`; selftest memverifikasi kesamaan metrik bit-demi-bit pada jalur label-nol.

## 7. Lima Belas Kriteria A Priori (`C01`–`C15`)

1. `C01_ExactDimensions` · 2. `C02_RoleCoverage` · 3. `C03_AllPairsBitmap` · 4. `C04_ReferenceTrace` · 5. `C05_IndependentWaterLedger` · 6. `C06_FiniteBounds` · 7. `C07_HandFixtures` · 8. `C08_EcosystemDistinct` · 9. `C09_DeterminismParity` · 10. `C10_OutputVolumes` · 11. `C11_NoConstantColumns` · 12. `C12_AntiVacuous` · 13. `C13_CRNAndHypotheses` · 14. `C14_ArchiveAndSchema` · 15. `C15_ScopePortabilityDocs`.
