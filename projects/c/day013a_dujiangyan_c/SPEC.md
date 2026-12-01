# SPEC.md — `day013a`: Dujiangyan — Federasi Alokasi dan Hak Air Irigasi Sintetis (C11)

> **Cakupan Sintetis**: Seluruh pengguna air (`ENT_0000`–`ENT_1359`), saluran, waduk, pompa, parameter salinitas/kekeruhan, tarif, kontrak giliran, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau analisis hidrologi/tata air dunia nyata, dan tidak menyebut lembaga, sungai, atau wilayah sungguhan.
> **Asal Nama**: `Dujiangyan` (都江堰 — sistem pengendalian banjir dan irigasi kuno yang membagi aliran serta mengatur sedimentasi) dipilih dari `reference.md` lokal karena belum dipakai pada `day001a`–`day012a` dan paling sesuai dengan studi kasus alokasi dan hak air irigasi cekungan.

---

## 1. Skala & Upscale dari `day012a` (Semua ≥ +25%)

Basis angka diambil dari `outputs/day012a/results.json`:

| Besaran | `day012a` (Koryu, aktual) | `12a × 1,25` (ceil) | Target `day013a` | Kenaikan |
|---|---:|---:|---:|---:|
| Entitas | 1.088 | 1.360 | **1.360** (`ENT_0000`–`ENT_1359`) | +25,0% |
| Peran kanonis | 352 | 440 | **440** (`40` keluarga × `11` peran) | +25,0% |
| Ekosistem | 32 | 40 | **40** (`34` entitas per ekosistem) | +25,0% |
| Skenario | 101.250 | 126.563 | **135.000** (`10×12×5×5×5×9`) | +33,3% |
| Pasangan berarah/skenario | 1.182.656 | 1.478.320 | **1.848.240** (`1360 × 1359`) | +56,3% |
| Langkah waktu | 660 | 825 | **825** (`0..824`) | +25,0% |
| Tahap | 175 | 219 | **219** (`S001`–`S219`) | +25,1% |
| Kriteria a priori | 24 | 30 | **30** (`C01`–`C30`) | +25,0% |
| SVG | 6.960 | 8.700 | **≥ 8.700** (valid XML ≤ 15 KB) | +25,0% |
| Entri manifest logis | 109.969 | 137.462 | **≥ 137.500** | +25,0% |
| Baris logika C | 3.474 (Rust) | 4.343 | **≥ 4.350** (tanpa tabel bangkitan) | +25,2% |
| Butir teori dokumen | 38 | 48 | **≥ 48** (target prompt ≥ 47) | +26,3% |

---

## 2. Empat Puluh Ekosistem Cekungan Irigasi (`E00`–`E39`)

Setiap ekosistem memiliki `34` entitas, zona elevasi (`0` Hulu, `1` Tengah, `2` Hilir), toleransi salinitas-kekeruhan dasar (`tol_sal_ppm`, `tol_turb_ntu`), laju kehilangan rembesan-penguapan dasar (`loss_ppm`), kapasitas saluran/pompa/waduk (`cap_kl`), kemampuan daur ulang (`reuse_bp`), dan metrik khusus:

1. `E00_PaddyLowland` (Tengah) — Sawah dataran rendah; kebutuhan volume tinggi, sensitif salinitas sedang (`paddy_flood_coverage_bp`).
2. `E01_PaddyTerraced` (Hulu) — Sawah terasering; rembesan tinggi, aliran balik gravitasi (`terrace_return_bp`).
3. `E02_MaizeBelt` (Tengah) — Sabuk jagung; kebutuhan moderat, toleran kekeruhan (`maize_moisture_idx`).
4. `E03_SugarcaneEstate` (Tengah) — Perkebunan tebu; kebutuhan puncak musiman (`cane_yield_proxy_bp`).
5. `E04_PalmPlantation` (Tengah) — Perkebunan sawit; serapan stabil, retensi kelembapan (`palm_canopy_eff_bp`).
6. `E05_RubberSmallholder` (Hulu) — Karet rakyat; kebutuhan rendah, sensitif erosi (`rubber_tapping_stability_bp`).
7. `E06_CoffeeHighland` (Hulu) — Kopi dataran tinggi; butuh air jernih berkualitas tinggi (`coffee_clarity_bp`).
8. `E07_CocoaAgroforest` (Hulu) — Kakao agroforestri; naungan mengurangi evaporasi (`cocoa_shade_retention_bp`).
9. `E08_TeaTerrace` (Hulu) — Teh terasering; toleransi salinitas sangat ketat (`tea_purity_bp`).
10. `E09_VegetableMarket` (Tengah) — Sentra sayuran pasar; butuh kekeruhan rendah & rotasi cepat (`veg_fresh_supply_bp`).
11. `E10_OrchardCooperative` (Tengah) — Koperasi kebun buah; prioritas hak air musiman (`orchard_bloom_quota_bp`).
12. `E11_AquaculturePonds` (Hilir) — Kolam budidaya perairan; sensitif salinitas & oksigen/aliran (`aqua_exchange_bp`).
13. `E12_LivestockWatering` (Tengah) — Titik minum ternak; toleran kekeruhan sedang, butuh kontinuitas (`livestock_uptime_bp`).
14. `E13_GreenhouseHydroponic` (Tengah) — Rumah kaca hidroponik; butuh salinitas & kekeruhan ultra-rendah (`hydro_ec_compliance_bp`).
15. `E14_UrbanParks` (Tengah) — Taman kota; prioritas rendah saat kemarau, cocok air daur ulang (`park_reuse_share_bp`).
16. `E15_PeriUrbanGardens` (Tengah) — Kebun peri-urban; fleksibel kontrak giliran (`periurban_flex_bp`).
17. `E16_ReservoirOps` (Hulu) — Operasi waduk utama; kapasitas simpan besar, pengendali pelepasan (`reservoir_buffer_bp`).
18. `E17_MainCanalNetwork` (Tengah) — Jaringan saluran primer; penghubung distribusi berkapasitas tinggi (`canal_conveyance_bp`).
19. `E18_PumpingStations` (Tengah) — Stasiun pompa angkat; sensitif kegagalan pompa & tarif energi (`pump_lift_avail_bp`).
20. `E19_GroundwaterWells` (Tengah) — Sumur air tanah; cadangan saat defisit permukaan (`well_drawdown_bp`).
21. `E20_RainwaterHarvest` (Hulu) — Panen air hujan; pasokan musiman bersih (`rain_capture_bp`).
22. `E21_RechargeBasins` (Tengah) — Cekungan imbuhan; menyimpan dan mendaur ulang kelebihan aliran (`recharge_infil_bp`).
23. `E22_WetlandBuffer` (Hilir) — Penyangga lahan basah; penyaring kekeruhan & penyimpan alami (`wetland_filter_bp`).
24. `E23_DeltaDistributaries` (Hilir) — Cabang delta hilir; rentan defisit hulu-hilir & intrusi (`delta_tail_equity_bp`).
25. `E24_EstuarySalinity` (Hilir) — Zona salinitas estuari; pengukur batas intrusi air asin (`estuary_salt_barrier_bp`).
26. `E25_TidalGates` (Hilir) — Pintu pasang-surut; penahan intrusi asin periodik (`tidal_gate_seal_bp`).
27. `E26_HighlandSprings` (Hulu) — Mata air pegunungan; kualitas tertinggi, debit stabil (`spring_head_yield_bp`).
28. `E27_KarstSprings` (Hulu) — Mata air karst; rembesan tinggi, respons cepat (`karst_conduit_bp`).
29. `E28_VolcanicSprings` (Hulu) — Mata air vulkanik; pasokan bersih, suhu/mineral stabil (`volcanic_baseflow_bp`).
30. `E29_DrylandRainfed` (Tengah) — Lahan kering tadah hujan; sangat rentan kemarau (`dryland_deficit_mit_bp`).
31. `E30_WaterUserAssociations` (Tengah) — Perkumpulan petani pemakai air (P3A); mediator giliran & konflik (`wua_compliance_bp`).
32. `E31_HydropowerCoupling` (Hulu) — Kopling PLTA non-konsumtif; pengembalian aliran tinggi (`hydro_return_flow_bp`).
33. `E32_IndustrialIntake` (Hilir) — Pengambilan air industri; tarif progresif tinggi, wajib daur ulang (`ind_recycle_bp`).
34. `E33_MunicipalSupply` (Tengah) — Pasokan air baku perkotaan; prioritas tinggi & lonjakan permintaan (`muni_reliability_bp`).
35. `E34_FloodRetention` (Tengah) — Kolam retensi banjir; menyerap puncak banjir bandang (`flood_peak_shave_bp`).
36. `E35_DroughtReserve` (Hulu) — Cadangan strategis kekeringan; pelepasan hanya saat stres (`drought_release_bp`).
37. `E36_WastewaterReuse` (Hilir) — Pengolahan & guna ulang air limbah domestik/irigasi (`reuse_recovery_bp`).
38. `E37_DesalinationPlants` (Hilir) — Instalasi desalinasi; menekan salinitas tinggi dengan biaya energi (`desal_brine_ctrl_bp`).
39. `E38_FogHarvest` (Hulu) — Penangkap kabut dataran tinggi; volume kecil, kualitas murni (`fog_purity_yield_bp`).
40. `E39_SedimentManagement` (Tengah) — Pengendalian sedimen & pengerukan; menekan kekeruhan & siltasi waduk (`sediment_trap_bp`).

---

## 3. Katalog 440 Peran Kanonis (40 Keluarga × 11 Peran, `R000`–`R439`)

40 keluarga peran (`F00`–`F39`), masing-masing memiliki 11 peran berjenjang (`0` koordinator hingga `10` auditor lapangan), sehingga setiap peran memiliki `role_id`, nama unik, jobdesk unik, kapasitas otorisasi (`auth_kl`), dan bitmask aksi yang diizinkan (`ACT_OFFER`, `ACT_ALLOC`, `ACT_TRADE`, `ACT_FILTER`, `ACT_STORE`, `ACT_REUSE`, `ACT_AUDIT`):
- `F00` HakAirPrimer · `F01` PengaturGiliran · `F02` PenjagaPintuAir · `F03` PengujiSalinitas · `F04` PengujiKekeruhan · `F05` PemeliharaSaluran · `F06` OperatorWaduk · `F07` OperatorPompa · `F08` PenagihTarif · `F09` MediatorHuluHilir · `F10` PengendaliBanjir · `F11` PengelolaCadangan · `F12` KoordinatorP3A · `F13` PencatatDebit · `F14` PengawasRembesan · `F15` PengelolaDaurUlang · `F16` OperatorDesalinasi · `F17` PengaturSumur · `F18` PemantauEstuari · `F19` PengendaliSedimen · `F20` PenilaiPrioritas · `F21` PialangKuota · `F22` PengawasLining · `F23` AnalisKekeringan · `F24` PengaturTidalGate · `F25` PenjagaMataAir · `F26` PengelolaLahanBasah · `F27` PengawasAkuakultur · `F28` KoordinatorPerkebunan · `F29` PengaturSawah · `F30` PengelolaHidroponik · `F31` PenjaminAirBaku · `F32` PengaturIndustri · `F33` KoordinatorPLTA · `F34` PengelolaImbuhan · `F35` PenangkapHujanKabut · `F36` AuditorNeracaAir · `F37` PenegakSanksi · `F38` PengarsipKontrak · `F39` SertifikatorKualitas.

---

## 4. Dimensi Faktorial (`135.000` Skenario)

`10 × 12 × 5 × 5 × 5 × 9 = 135.000` skenario:
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**: `LongDrought`, `FlashFlood`, `ClimateAnomaly`, `PumpFailure`, `ReservoirSiltation`, `SaltwaterIntrusion`, `UrbanDemandSurge`, `OMBudgetCut`, `UpstreamDownstreamConflict`, `CompoundShock`.
- **12 Rezim Kualitas Air (`QUAL_0`–`QUAL_11`)**: dari `Q00_UltraPureSpring` (salinitas 80 ppm, kekeruhan 5 NTU) hingga `Q11_SevereSalineTurbid` (salinitas 3200 ppm, kekeruhan 480 NTU).
- **5 Rezim Harga/Tarif (`TAR_0`–`TAR_4`)**: dari `T0_ZeroTariff` hingga `T4_SteepProgressive`.
- **5 Tingkat Kapasitas Saluran-Waduk-Pompa (`CAP_0`–`CAP_4`)**: faktor kapasitas `45%`, `65%`, `85%`, `100%`, `120%`.
- **5 Aturan Kontrak Giliran (`CON_0`–`CON_4`)**: `OpenAccess`, `FixedTurn`, `PriorityQueue`, `ProportionalShare`, `StrictContract`.
- **9 Kebijakan (`POL_0`–`POL_8`)**:
  - `POL_0_NoIntervention` (kontrol tanpa intervensi)
  - `POL_1_PriorityRights` (hak air berprioritas)
  - `POL_2_OpenRightsTrading` (perdagangan hak air terbuka)
  - `POL_3_ProgressiveTariff` (tarif progresif)
  - `POL_4_RotationSchedule` (rotasi giliran)
  - `POL_5_DroughtReserve` (cadangan kekeringan)
  - `POL_6_CanalLining` (perbaikan/lining saluran)
  - `POL_7_SalinityQuota` (kuota kualitas / salinitas)
  - `POL_8_BalancedDujiangyan` (paket seimbang)

---

## 5. Neraca Volume Air Integer & Hipotesis Terkunci

Pada setiap interaksi `(i, j)` dan setiap skenario, berlaku konservasi integer eksak dalam kilo-liter sintetis (`int64_t`):
$$\text{vol\_offered} = \text{vol\_utilized} + \text{vol\_recycled} + \text{vol\_rejected} + \text{vol\_lost} + \text{vol\_stored}$$

**Hipotesis Pra-Run Terkunci**:
1. **Kriteria C25 (`POL_7_SalinityQuota` vs `POL_0_NoIntervention`)**: Kebijakan kuota kualitas (`POL_7_SalinityQuota`) menurunkan rata-rata dampak intrusi salinitas terabsorpsi (`salt_intrusion_idx`) dan meningkatkan kepatuhan kualitas (`quality_compliance_ratio`) dibandingkan kontrol `POL_0_NoIntervention` (`diff_salt_idx < 0` dengan `|t| >= 3.0`).
2. **Kriteria C26 (Gradien Hulu–Hilir)**: Ekosistem hilir (`E23_DeltaDistributaries`, `E24_EstuarySalinity`, `E25_TidalGates`) mengalami rasio penolakan kualitas yang lebih tinggi daripada ekosistem hulu (`E26_HighlandSprings`, `E27_KarstSprings`, `E28_VolcanicSprings`) dengan signifikansi `|t| >= 3.0` pada replikasi CRN sentinel.

---

## 6. Skema CSV `scenarios_all.csv` (25 Kolom)

1. `_scenario` (string `sc_00000`..`sc_134999`)
2. `disruption_id` (0..9)
3. `quality_id` (0..11)
4. `tariff_id` (0..4)
5. `capacity_id` (0..4)
6. `contract_id` (0..4)
7. `policy_id` (0..8)
8. `expected_pairs` (1848240 — catatan: kolom konstan struktural yang diaudit; tidak dihitung sebagai metrik hasil yang bervariasi, atau kita keluarkan? Tunggu: C12 "kolom konstan di seluruh skenario ditandai `hampa` dan dijelaskan, atau dibuang" — lebih baik `expected_pairs` dicatat di `results.json` dan `all_pairs_audit`, sedangkan `scenarios_all.csv` hanya memuat `observed_pairs`? Atau jika `observed_pairs` selalu 1848240 maka ia juga konstan! Mari cek bagaimana 12a menanganinya: di 12a `constant_columns: 0` karena kolom di `scenarios_all.csv` hanya memuat metrik yang bervariasi + `scenario_id`/faktor, sedangkan `expected_pairs`/`observed_pairs`/`missing_pairs`/`self_pairs` diaudit di `all_pairs_audit` dan `audit_all_scenarios`! Mari pastikan 25 kolom di `scenarios_all.csv` semuanya bervariasi!).
   Daftar 25 kolom yang bervariasi:
   1. `_scenario`
   2. `disruption_id`
   3. `quality_id`
   4. `tariff_id`
   5. `capacity_id`
   6. `contract_id`
   7. `policy_id`
   8. `vol_offered_kl`
   9. `vol_utilized_kl`
   10. `vol_recycled_kl`
   11. `vol_rejected_kl`
   12. `vol_lost_kl`
   13. `vol_stored_kl`
   14. `utilization_ratio`
   15. `recycle_ratio`
   16. `rejection_ratio`
   17. `loss_ratio`
   18. `storage_ratio`
   19. `quality_compliance_ratio`
   20. `salt_intrusion_idx`
   21. `crop_failure_idx`
   22. `upstream_downstream_conflict_idx`
   23. `conveyance_cost_k`
   24. `equity_gini`
   25. `basin_resilience_score`

---

## 7. Rancangan 219 Tahap (`S001`–`S219`) & 30 Kriteria (`C01`–`C30`)

- **Kelompok A (`S001`–`S027`)**: Fondasi, konstanta, PRNG SplitMix64→xoshiro256++, 440 peran, 1.360 entitas, 40 ekosistem, selftest.
- **Kelompok B (`S028`–`S055`)**: Kualitas salinitas/kekeruhan, kehilangan rembesan-penguapan, kontrol nol-kapasitas & salinitas tinggi, neraca integer eksak.
- **Kelompok C (`S056`–`S083`)**: Aturan proses 40 ekosistem, metrik khusus, benchmark kontrol, fixture hitung tangan.
- **Kelompok D (`S084`–`S111`)**: Generator `1.848.240` pasangan berarah, negosiasi hak/kontrak & penolakan, bitmap `uint64`, trace referensi & sentinel `.csv.gz`.
- **Kelompok E (`S112`–`S139`)**: 9 kebijakan, grid `135.000` skenario, `scenarios_all.csv.gz` & `60` sampel, hasil 40 ekosistem, audit kolom konstan.
- **Kelompok F (`S140`–`S166`)**: Replikasi CRN sentinel, uji 3-SE 9 kebijakan, sensitivitas 6 faktor, sensitivitas rezim kualitas, gradien hulu-hilir, Gini.
- **Kelompok G (`S167`–`S193`)**: `≥ 8.700` SVG valid XML ≤ 15 KB, galeri HTML relatif, audit XML/tautan, determinisme & paritas worker `1/2/4/8`.
- **Kelompok H (`S194`–`S219`)**: Benchmark 3×, kontrol negatif, audit anti-hampa, verifikasi arsip `.gz`/`.tar.gz`, 30 kriteria `C01`–`C30`, `results.json`, laporan akhir.
