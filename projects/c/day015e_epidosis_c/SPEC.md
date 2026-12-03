# SPEC.md — `day015e`: Epidosis — Federasi Bank Benih dan Pertukaran Varietas Sintetis (C11, Konsep `S05`)

> **Cakupan Sintetis**: Seluruh bank benih, aksesi, varietas, viabilitas, regenerasi, permintaan pertukaran, entitas (`ENT_0000`–`ENT_1019`), peran (`R000`–`R329`), benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data empiris biologi benih, bukan panduan penyimpanan benih, dan tidak menyebut bank benih, institusi, lokasi, varietas, standar, atau regulasi dunia nyata.
> **Nama Proyek**: `Epidosis` sesuai pasangan konsep `S05` pada `reference.md` lokal.

---

## 1. Skala Terkunci (`11e15`)

| Besaran | Nilai Terkunci | Catatan |
|---|---:|---|
| Entitas | **1.020** (`ENT_0000`–`ENT_1019`) | 34 entitas per ekosistem |
| Peran kanonis | **330** (`R000`–`R329`) | 22 keluarga × 15 peran |
| Ekosistem | **30** (`E00`–`E29`) | 4 awal terkunci `S05` + 26 kategori model sintetis |
| Skenario faktorial | **97.200** (`10×9×5×4×6×9`) | Grid faktorial penuh |
| Pasangan berarah/skenario | **1.039.380** (`1.020 × 1.019`) | Interaksi terarah semua-pasangan |
| Langkah waktu | **630** (`0..629`) | Jadwal deterministik |
| Tahap | **165** (`S001`–`S165`) | 8 kelompok (A–H) |
| Kriteria a priori | **15** (`C01`–`C15`) | Dikunci sebelum full run |
| SVG | **≥ 6.555** | ≥ 6 jenis grafik, hash unik, ukuran beragam |
| Entri manifest logis | **≥ 105.470** | Dihitung dari manifest/arsip |
| Baris logika C | **≥ 2.775** | Tanpa tabel bangkitan/komentar |

---

## 2. Unit Akuntansi & Tiga Puluh Ekosistem (`E00`–`E29`)

- **Unit Akuntansi (ASUMSI model sintetis)**: `1` unit inventaris = **1 unit lot aksesi sintetis** (bukan jumlah butir benih fisik dunia nyata). Regenerasi berkala memperbarui keadaan viabilitas lot yang sama di tempat (*in-place*) tanpa menciptakan unit inventaris fiktif.
- **Empat Ekosistem Awal Terkunci (`S05`)**:
  1. `E00_CerealBanks` · 2. `E01_TuberBanks` · 3. `E02_FruitBanks` · 4. `E03_WildRelatives`.
- **Dua Puluh Enam Kategori Tambahan (`ASUMSI/modelisasi`, diturunkan transparan dari alur kerja aksesi, uji viabilitas, regenerasi, penyimpanan, dan pertukaran `S05`)**:
  5. `E04_LegumeBanks` · 6. `E05_OilseedBanks` · 7. `E06_ForageBanks` · 8. `E07_MedicinalFloraBanks` · 9. `E08_CryoMeristemVaults` · 10. `E09_FieldGenebanks` · 11. `E10_InVitroCollections` · 12. `E11_PollenVaults` · 13. `E12_ViabilityTestLabs` · 14. `E13_GerminationChambers` · 15. `E14_MoistureControlRooms` · 16. `E15_RegenerationPlots` · 17. `E16_IsolationCages` · 18. `E17_QuarantineGreenhouses` · 19. `E18_AccessionRegistries` · 20. `E19_PassportDataDesks` · 21. `E20_ExchangeClearinghouses` · 22. `E21_DuplicateSafetyVaults` · 23. `E22_ColdChainCouriers` · 24. `E23_PackingDespatchHubs` · 25. `E24_CommunitySeedHouses` · 26. `E25_DrylandSeedStores` · 27. `E26_HighlandSeedStores` · 28. `E27_CoastalSeedStores` · 29. `E28_BackupPowerStations` · 30. `E29_PathogenScreeningLabs`.

---

## 3. Katalog 330 Peran Kanonis (`R000`–`R329`, 22 Keluarga × 15)

22 keluarga peran (`F00`–`F21`), masing-masing `15` jenjang (`0`–`14`), dengan ID, nama unik, jobdesk unik, kapasitas otorisasi (`auth_cap_u`), dan bitmask aksi (`EP_ACT_OFFER`, `EP_ACT_TRANSFER`, `EP_ACT_RETAIN`, `EP_ACT_TEST`, `EP_ACT_REGEN`, `EP_ACT_BACKUP`, `EP_ACT_AUDIT`):
- `F00` KuratorAksesi · `F01` AnalisViabilitas · `F02` KoordinatorRegenerasi · `F03` PetugasPertukaran · `F04` PengelolaGudangDingin · `F05` PencatatPasporAksesi · `F06` TeknisiKrio · `F07` PengawasKelembapan · `F08` AnalisPerkecambahan · `F09` PengelolaKebunLapangan · `F10` PetugasKarantina · `F11` PengelolaDuplikatCadangan · `F12` KoordinatorPengiriman · `F13` PenilaiRisikoKontaminasi · `F14` PengelolaLahanIsolasi · `F15` PencatatSilangVarietas · `F16` TeknisiPengeringan · `F17` PengelolaBankKomunitas · `F18` OperatorListrikCadangan · `F19` PenyaringPatogen · `F20` PemeliharaKerabatLiar · `F21` AuditorKonservasiFederasi.

---

## 4. Dimensi Faktorial (`97.200` Skenario) & Tuas 9 Kebijakan

`10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario:
- **10 Profil Gangguan Sintetis (`DIS_0`–`DIS_9`)**: `D0_PowerOutage`, `D1_MoistureBreach`, `D2_TransitDelay`, `D3_PathogenContam`, `D4_HeatSpike`, `D5_RegenPlotFlood`, `D6_PackingFailure`, `D7_DemandSurge`, `D8_LabBacklog`, `D9_CompoundShock`.
- **9 Rezim Penurunan Viabilitas (`DEC_0`–`DEC_8`)**: `V0_UltraSlow` (`60` bp) hingga `V8_RapidDecay` (`540` bp).
- **5 Rezim Permintaan Pertukaran (`DEM_0`–`DEM_4`)**: `M0_LowBaseline`, `M1_Moderate`, `M2_Standard`, `M3_Elevated`, `M4_AcuteRequest`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `K0_Tight`, `K1_Standard`, `K2_Expanded`, `K3_Surplus`.
- **6 Aturan Penyimpanan/Regenerasi/Pertukaran (`RULE_0`–`RULE_5`)**: `R0_FixedCycle`, `R1_ThresholdTrigger`, `R2_SafetyDuplicate`, `R3_ExchangePriority`, `R4_SharedTesting`, `R5_JointFederation`.

| Kebijakan | Parameter Model yang Diubah | Arah Efek | Metrik Utama yang Disentuh |
|---|---|---|---|
| `POL_0_Control` | Baseline (`pol_boost=100%`, `viab_shift=0`, `fail_pct=100%`) | Kontrol | `exchange_fulfillment_ratio` |
| `POL_1_ShorterRegenInterval` | `pol_boost=104%`, `viab_regen_bp+950`, `decay_pct=78%` | Naik `viable_end_ratio`, naik `exchange_fulfillment_ratio` | `viable_end_ratio`, `exchange_fulfillment_ratio` |
| `POL_2_ThresholdTriggeredRegen` | `pol_boost=105%`, `viab_regen_bp+620`, `rej_pct=78%` | Naik `viable_end_ratio`, naik `exchange_fulfillment_ratio` | `exchange_fulfillment_ratio`, `viable_end_ratio` |
| `POL_3_InterBankDuplicateBackup` | `pol_boost=105%`, `dup_bp+1400`, `dis_loss_bp-140` | Turun `lost`, naik `exchange_fulfillment_ratio` | `exchange_fulfillment_ratio` |
| `POL_4_ExchangeFulfillmentPriority` | `pol_boost=110%`, `rej_pct=68%`, `match_bp+800` | Naik `exchange_fulfillment_ratio` | `exchange_fulfillment_ratio` |
| `POL_5_SharedViabilityTesting` | `pol_boost=104%`, `fail_pct=54%`, `rej_pct=76%` | Turun `dispatched_fail_ratio`, naik `exchange_fulfillment_ratio` | `dispatched_fail_ratio`, `exchange_fulfillment_ratio` |
| `POL_6_DemandAccessionMatching` | `pol_boost=107%`, `rej_pct=64%` | Turun `rejected`, naik `exchange_fulfillment_ratio` | `exchange_fulfillment_ratio` |
| `POL_7_StorageTransitResilience` | `pol_boost=106%`, `dis_loss_bp-210` | Turun `lost`, naik `exchange_fulfillment_ratio` | `exchange_fulfillment_ratio` |
| `POL_8_BalancedEpidosis` | `pol_boost=112%`, `viab_regen_bp+800`, `dis_loss_bp-230`, `rej_pct=62%`, `fail_pct=58%` | Naik semua kinerja, turun kehilangan & gagal | Semua metrik |

---

## 5. Neraca Independen, Statistik & 15 Kriteria (`C01`–`C15`)

1. **Neraca unit lot aksesi sintetis**:
   `offered == transferred_out + retained + rejected + lost + quarantined` (`unbalanced=0`), di mana setiap komponen dihitung secara independen dengan integer 64-bit; `transferred_in` di penerima direkonsiliasi 1:1 dengan `transferred_out` dan kehilangan pengiriman dicatat terpisah pada `transit_lost`.
2. **All-pairs bitmap**: `expected_pairs=1039380`, `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0`; kontrol lubang `missing=1`.
3. **Statistik & Anti-Vacuous**: `se_floor=1e-6`, status `hampa` jika `se < 1e-6`, `|t| > 1e3`, atau `|d| > 50`; `constant_columns=0`; `loop_allocs=0`.
4. **Hipotesis tunggal terkunci (CRN `N=40` replikat, uji-t berpasangan)**:
   - `C13a`: `POL_1` meningkatkan `viable_end_ratio` (proporsi unit aksesi memenuhi ambang viabilitas akhir periode) vs `POL_0` (`diff > 0, t >= 3.0`; falsifier: `diff <= 0` atau `t < 3.0`).
   - `C13b`: `POL_4` meningkatkan `exchange_fulfillment_ratio` (proporsi permintaan pertukaran terpenuhi) vs `POL_0` (`diff > 0, t >= 3.0`; falsifier: `diff <= 0` atau `t < 3.0`).
   - `C13c`: `POL_5` menurunkan `dispatched_fail_ratio` (proporsi unit dikirim lalu gagal ambang viabilitas) vs `POL_0` (`diff < 0, t <= -3.0`; falsifier: `diff >= 0` atau `t > -3.0`).
   - `C13d` (Plasebo): pengacakan seed/label kebijakan pada `POL_0` tanpa mengubah parameter (`|t| < 3.0`).
5. **15 Kriteria (`C01`–`C15`)**: `C01_ExactDimensions`, `C02_RoleCoverage`, `C03_AllPairsBitmap`, `C04_ReferenceTrace`, `C05_AccessionLedger`, `C06_FiniteBounds`, `C07_HandFixtures`, `C08_EcosystemDistinct`, `C09_DeterminismParity`, `C10_OutputVolumes`, `C11_NoConstantColumns`, `C12_AntiVacuous`, `C13_CRNAndHypotheses`, `C14_ArchiveAndSchema`, `C15_ScopePortabilityDocs`.
