# SPEC.md — `day011d`: Mottainai — Manajemen Simbiosis Industri Sirkular (Python)

> **Cakupan Sintetis**: Seluruh entitas, harga, parameter mutu/kontaminasi, profil proses, emisi sintetis, benchmark, dan hasil dalam proyek ini bersifat **100% sintetis**. Keluaran merupakan metrik model konseptual dan **bukan** data operasional pabrik nyata maupun penilaian siklus hidup (LCA) dunia nyata.

---

## 1. Skala & Upscale dari `day011c` (> +25% pada semua dimensi)

- **Entitas**: `544` (`ENT_000`–`ENT_543`, `+25,93%` dari `432`), tepat `34` entitas per ekosistem.
- **Peran Kanonis**: `176` (`RL000`–`RL175`, `22` keluarga × `8` peran, `+29,41%` dari `136`). Setiap peran digunakan minimal `3` entitas (`3`–`4` entitas/peran).
- **Ekosistem Industri Sirkular**: `16` (`E0`–`E15`, `+33,33%` dari `12`).
- **Horison Waktu**: `336` langkah waktu (`step 0..335`, `+31,25%` dari `256`).
- **Interaksi All-Pairs Berarah**: `544 × 543 = 295.392` pasangan berarah per skenario (`+58,65%` dari `186.192`), `expected_pairs=295392`, `observed_pairs=295392`, `missing_pairs=0`, `self_pairs=0`.
- **Grid Faktorial**: `8 × 9 × 5 × 4 × 4 × 9 = 51.840` skenario (`sc_00000`–`sc_51839`, `+26,56%` dari `40.960`).
- **Tahapan**: `88` tahap (`S01`–`S88`, `+37,50%` dari `64`).
- **Keluaran**: `51.840` CSV skenario, minimal `3.456` SVG valid XML (`≤ 15 KB`), minimal `56.000` berkas total, galeri HTML statis, `results.json`, dan minimal `7.000` baris sumber efektif Python.

---

## 2. Enam Belas Ekosistem Industri Sirkular

1. `E0_STEEL_LOOP` (**SteelLoop**): pemulihan scrap baja & mutu lelehan sekunder (`melt_quality_index`, `scrap_recovery_rate`).
2. `E1_ALU_CYCLE` (**AluCycle**): pemisahan alloy & efisiensi remelting sintetis (`remelt_efficiency`, `alloy_purity_score`).
3. `E2_GLASS_RETURN` (**GlassReturn**): kontaminasi cullet & tingkat pemakaian ulang (`cullet_reuse_rate`, `cullet_contam_ppm`).
4. `E3_POLYMER_SORT` (**PolymerSort**): pemilahan polimer campuran & kehilangan mutu (`polymer_sort_yield`, `resin_quality_loss`).
5. `E4_TEXTILE_FIBER` (**TextileFiber**): pemulihan serat & batas panjang serat sintetis (`fiber_recovery_rate`, `fiber_length_retention`).
6. `E5_BATTERY_LOOP` (**BatteryLoop**): pemulihan komponen & material baterai (`cathode_recovery_rate`, `cell_repurpose_ratio`).
7. `E6_EWASTE_HARVEST` (**EwasteHarvest**): pemulihan komponen elektronik & tingkat penolakan kontaminan (`pcb_harvest_yield`, `hazard_reject_rate`).
8. `E7_BUILD_MINERALS` (**BuildMinerals**): agregat konstruksi daur ulang & substitusi virgin (`recycled_agg_ratio`, `virgin_mineral_saved`).
9. `E8_TIMBER_CASCADE` (**TimberCascade**): penggunaan bertingkat kayu & pemanfaatan ulang (`cascade_tier_depth`, `timber_reuse_rate`).
10. `E9_BIO_CYCLE` (**BioCycle**): pemulihan organik & hasil nutrien/biogas sintetis (`biogas_yield_index`, `nutrient_recovery_rate`).
11. `E10_WATER_REUSE` (**WaterReuse**): kapasitas pemurnian & rasio pemakaian ulang air (`water_reuse_ratio`, `purification_util`).
12. `E11_PACK_RETURN` (**PackReturn**): siklus guna ulang kemasan & tingkat kehilangan (`pack_cycle_count`, `pack_loss_rate`).
13. `E12_WASTE_HEAT_EXCHANGE` (**WasteHeatExchange**): kecocokan sumber-penerima panas buangan industri (`heat_match_eff`, `thermal_recovery_gj`).
14. `E13_CRITICAL_MINERALS` (**CriticalMinerals**): pemulihan material bernilai tinggi & kehilangan proses (`ree_recovery_rate`, `process_loss_ratio`).
15. `E14_REPAIR_MARKET` (**RepairMarket**): kecocokan produk rusak dengan kapasitas perbaikan (`repair_match_rate`, `product_life_ext`).
16. `E15_DEMOLITION_EXCHANGE` (**DemolitionExchange**): pembongkaran selektif & pemanfaatan kembali komponen bangunan (`selective_decon_yield`, `struct_reuse_ratio`).

---

## 3. Sembilan Kebijakan Insentif & Pengelolaan (`POL_0`–`POL_8`)

- `POL_0_NoIncentive` — Kontrol tanpa insentif
- `POL_1_SecondarySubsidy` — Subsidi pemakaian material sekunder
- `POL_2_DisposalFee` — Biaya pembuangan sintetis
- `POL_3_TakeBackContract` — Kontrak take-back
- `POL_4_QualityPriority` — Prioritas mutu
- `POL_5_OpenMarketplace` — Marketplace terbuka
- `POL_6_QualityGuarantee` — Jaminan mutu
- `POL_7_CapacityCoord` — Koordinasi kapasitas
- `POL_8_BalancedPackage` — Paket seimbang

---

## 4. Konservasi Aliran Material & Neraca Audit

Untuk setiap skenario, kategori material, dan ekosistem, berlaku neraca bilangan bulat fixed-point (satuan `kg` atau `unit_eq` skala integer):

$$\text{material\_in} = \text{reused} + \text{recovered} + \text{rejected} + \text{rule\_lost} + \text{stored}$$

Residu neraca diaudit harus bernilai `0` (toleransi `<= 1e-6` pada agregat rasio).
