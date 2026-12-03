# SPEC.md — `day015c`: Limes — Federasi Berbagi Sumber Daya Pemadam Kebakaran Lahan Antar-Wilayah Sintetis (C11)

> **Cakupan Sintetis**: Seluruh wilayah, regu pemadam, peralatan, tangki air, sekat api, titik api, entitas (`ENT_000`–`ENT_679`), peran (`R000`–`R219`), kelembapan bahan bakar, kelelahan, biaya pengerahan, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau nasihat pemadaman, mitigasi, atau evakuasi dunia nyata, dan tidak menyebut wilayah, badan penanggulangan, kejadian kebakaran, atau regulasi sungguhan.
> **Asal Nama**: `Limes` dipilih dari `reference.md` lokal (belum dipakai proyek mana pun) dan selaras dengan batas pertahanan/sekat api antar-wilayah.

---

## 1. Skala Terkunci (`11e`)

| Besaran | Nilai Terkunci | Catatan |
|---|---:|---|
| Entitas | **680** (`ENT_000`–`ENT_679`) | 34 entitas per ekosistem |
| Peran kanonis | **220** (`R000`–`R219`) | 22 keluarga × 10 peran |
| Ekosistem | **20** (`E00`–`E19`) | 4 awal terkunci + 16 ditetapkan |
| Skenario | **64.800** (`10×9×5×4×4×9`) | Grid faktorial penuh |
| Pasangan berarah/skenario | **461.720** (`680 × 679`) | Interaksi terarah semua-pasangan |
| Langkah waktu | **420** (`0..419`) | Jadwal deterministik |
| Tahap | **110** (`S001`–`S110`) | 8 kelompok (A–H) |
| Kriteria a priori | **15** (`C01`–`C15`) | Dikunci sebelum full run |
| SVG | **≥ 4.370** | `6` jenis grafik, hash unik, ukuran beragam |
| Entri manifest logis | **≥ 70.313** | Dihitung dari manifest/arsip |
| Baris logika C | **≥ 1.850** | Tanpa tabel bangkitan/komentar |

---

## 2. Dua Puluh Ekosistem Pemadaman & Sekat Api (`E00`–`E19`)

Setiap ekosistem memiliki tepat `34` entitas (`680` total):
1. `E00_PeatLands` · 2. `E01_ForestEdges` · 3. `E02_GrassPlains` · 4. `E03_VillageFringes` · 5. `E04_ConiferStands` · 6. `E05_ShrubLands` · 7. `E06_AgriculturalBurns` · 8. `E07_RiverValleys` · 9. `E08_MountainSlopes` · 10. `E09_PowerlineCorridors` · 11. `E10_RoadsideVerges` · 12. `E11_FirebreakNetworks` · 13. `E12_WaterTankStations` · 14. `E13_AirTankerBases` · 15. `E14_HelicopterPads` · 16. `E15_VolunteerBrigades` · 17. `E16_LookoutTowers` · 18. `E17_EvacuationRoutes` · 19. `E18_PlantationBlocks` · 20. `E19_ProtectedReserves`.

---

## 3. Katalog 220 Peran Kanonis (`R000`–`R219`, 22 Keluarga × 10)

22 keluarga peran (`F00`–`F21`), masing-masing `10` jenjang (`0`–`9`), dengan ID, nama unik, jobdesk unik, kapasitas otorisasi (`auth_cap_u`), dan bitmask aksi (`LM_ACT_OFFER`, `LM_ACT_DEPLOY`, `LM_ACT_LEND`, `LM_ACT_FIREBREAK`, `LM_ACT_WATER`, `LM_ACT_ROTATE`, `LM_ACT_QUEUE`):
- `F00` KomandanRegu · `F01` PengaturPengerahan · `F02` JuruCuacaApi · `F03` OperatorTangki · `F04` PengawasSekatApi · `F05` PenjagaMenara · `F06` KoordinatorRelawan · `F07` PilotTangkiUdara · `F08` OperatorHelikopter · `F09` AnalisBahanBakar · `F10` PetugasAksesAir · `F11` PengelolaEvakuasi · `F12` TeknisiPompa · `F13` PengawasKoridor · `F14` PenilaiKelembapan · `F15` KoordinatorPinjam · `F16` PetugasLogistik · `F17` PemantauAsap · `F18` PengaturRotasi · `F19` OperatorBuldoser · `F20` PelindungLahanGambut · `F21` AuditorKesiapsiagaan.

---

## 4. Dimensi Faktorial (`64.800` Skenario) & Tuas 9 Kebijakan

`10 × 9 × 5 × 4 × 4 × 9 = 64.800` skenario:
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**: angin kencang, kekeringan panjang, petir kering, gelombang panas, lonjakan titik api serentak, kegagalan peralatan, asap tebal, putus listrik/komunikasi, api melintasi sekat, kombinasi.
- **9 Rezim Bahan Bakar & Kelembapan (`FUEL_0`–`FUEL_8`)**: dari `F0_MoistGreen` (`9300` bp) hingga `F8_BoneDryCrown` (`3540` bp).
- **5 Rezim Biaya Pengerahan (`COST_0`–`COST_4`)**: `C0_LocalMutual`, `C1_BaseDispatch`, `C2_SurgeOvertime`, `C3_AirSupport`, `C4_CrisisTariff`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `K0_Tight`, `K1_Standard`, `K2_Expanded`, `K3_Surplus`.
- **4 Aturan Pengerahan/Prioritas (`PRIO_0`–`PRIO_3`)**: `Q0_NearestCrew`, `Q1_HighestRisk`, `Q2_LifeAssetFirst`, `Q3_InterRegionPool`.

| Kebijakan | Parameter Model yang Diubah | Arah Efek | Metrik Utama yang Disentuh |
|---|---|---|---|
| `POL_0_NoIntervention` | Baseline (`pol_boost=100%`, `loss_shift=0`) | Kontrol | `deployed_ratio` |
| `POL_1_FirebreakMaintenance` | `pol_boost=107%`, `burn_bp=70%` | Naik `deployed_ratio`, turun `burn_area_ratio` | `deployed_ratio`, `burn_area_ratio` |
| `POL_2_CrewPrePositioning` | `pol_boost=106%`, `rej_pct=78%` | Naik `deployed_ratio`, turun `rejected` | `deployed_ratio` |
| `POL_3_CoordinatedInterRegionLoan` | `pol_boost=105%`, `lend+1900bp`, `resp=72%` | Naik `deployed_ratio`, turun `response_min` | `deployed_ratio`, `response_min` |
| `POL_4_FireWeatherEarlyWarning` | `pol_boost=104%`, `dis_loss_bp-180` | Naik `deployed_ratio`, turun `lost` | `deployed_ratio` |
| `POL_5_PrescribedBurning` | `pol_boost=105%`, `rej_pct=55%` | Naik `deployed_ratio`, turun `rejected` | `deployed_ratio` |
| `POL_6_AntiFatigueCrewRotation` | `pol_boost=105%`, `dis_loss_bp-210`, `fat=68%` | Naik `deployed_ratio`, turun `fatigue_loss_rate` | `deployed_ratio`, `fatigue_loss_rate` |
| `POL_7_SharedWaterTankSupply` | `pol_boost=108%` | Naik `deployed_ratio` | `deployed_ratio` |
| `POL_8_BalancedLimes` | `pol_boost=110%`, `dis_loss_bp-240`, `rej=60%`, `lend+1900bp` | Naik `deployed_ratio`, turun semua risiko | `deployed_ratio`, semua metrik |

---

## 5. Neraca Independen, Statistik & 15 Kriteria (`C01`–`C15`)

1. **Neraca unit kapasitas-pemadaman-jam**: `offered == deployed + lent + rejected + lost + stored` (`unbalanced=0`).
2. **All-pairs bitmap**: `expected_pairs=461720`, `observed_pairs=461720`, `missing_pairs=0`, `self_pairs=0`; kontrol lubang `missing=1`.
3. **Statistik & Anti-Vacuous**: `se_floor=1e-6`, status `hampa` jika `se < 1e-6`, `|t| > 1e3`, atau `|d| > 50`; `constant_columns=0`; `loop_allocs=0`.
4. **Hipotesis tunggal terkunci (CRN `N=40` replikat)**:
   - `C13a`: `POL_1` menurunkan `burn_area_ratio` vs `POL_0` (`diff < 0, t <= -3.0`).
   - `C13b`: `POL_3` menurunkan `response_min` vs `POL_0` (`diff < 0, t <= -3.0`).
   - `C13c`: `POL_6` menurunkan `fatigue_loss_rate` vs `POL_0` (`diff < 0, t <= -3.0`).
   - `C13d` (Plasebo): pengacakan label kebijakan pada `POL_0` (`|t| < 3.0`).
5. **15 Kriteria (`C01`–`C15`)**: `C01_ExactDimensions`, `C02_RoleCoverage`, `C03_AllPairsBitmap`, `C04_ReferenceTrace`, `C05_SuppressionLedger`, `C06_FiniteBounds`, `C07_HandFixtures`, `C08_EcosystemDistinct`, `C09_DeterminismParity`, `C10_OutputVolumes`, `C11_NoConstantColumns`, `C12_AntiVacuous`, `C13_CRNAndHypotheses`, `C14_ArchiveAndSchema`, `C15_ScopePortabilityDocs`.
