# SPEC.md — `day015b`: Bocage — Federasi Jaringan Penyerbukan dan Rute Perpindahan Sarang Lebah Sintetis (C11)

> **Cakupan Sintetis**: Seluruh kebun, blok tanaman, koloni lebah, sarang, rute perpindahan, entitas (`ENT_000`–`ENT_679`), peran (`R000`–`R219`), fenologi, mortalitas, biaya sewa, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau nasihat apikultur atau pertanian dunia nyata, dan tidak menyebut wilayah, spesies terlindungi, perusahaan, atau regulasi sungguhan.
> **Asal Nama**: `Bocage` dipilih dari `reference.md` lokal (belum dipakai proyek mana pun) dan selaras dengan lanskap kebun-pagar hidup (*hedgerow*) yang mendukung jaringan penyerbukan.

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
| SVG | **≥ 4.370** | Valid XML, ≤ 15.360 byte, hash unik |
| Entri manifest logis | **≥ 70.313** | Dihitung dari manifest/arsip |
| Baris logika C | **≥ 1.850** | Tanpa tabel bangkitan/komentar |

---

## 2. Dua Puluh Ekosistem Penyerbukan & Rute (`E00`–`E19`)

Setiap ekosistem memiliki tepat `34` entitas (`680` total):
1. `E00_OrchardBlocks` · 2. `E01_WildMeadows` · 3. `E02_ApiaryRoutes` · 4. `E03_GreenhouseCrops` · 5. `E04_BerryFields` · 6. `E05_OilseedFields` · 7. `E06_NutOrchards` · 8. `E07_MelonFields` · 9. `E08_SeedProductionPlots` · 10. `E09_CommunityGardens` · 11. `E10_UrbanRooftops` · 12. `E11_HedgerowCorridors` · 13. `E12_ForestEdges` · 14. `E13_WetlandMargins` · 15. `E14_MountainTerraces` · 16. `E15_FallowStrips` · 17. `E16_QueenRearingYards` · 18. `E17_OverwinteringShelters` · 19. `E18_HoneyProcessingCenters` · 20. `E19_PesticideBufferZones`.

---

## 3. Katalog 220 Peran Kanonis (`R000`–`R219`, 22 Keluarga × 10)

22 keluarga peran (`F00`–`F21`), masing-masing `10` jenjang (`0`–`9`), dengan ID, nama unik, jobdesk unik, kapasitas otorisasi (`auth_cap_u`), dan bitmask aksi (`BC_ACT_OFFER`, `BC_ACT_POLLINATE`, `BC_ACT_RELOCATE`, `BC_ACT_INSPECT`, `BC_ACT_SHELTER`, `BC_ACT_CORRIDOR`, `BC_ACT_QUEUE`):
- `F00` PemeliharaKoloni · `F01` PerencanaRute · `F02` PenilaiMekar · `F03` InspekturPenyakit · `F04` KoordinatorSewa · `F05` PetaniBlok · `F06` PengelolaKoridor · `F07` PenjagaPadangLiar · `F08` OperatorRumahKaca · `F09` PengawasPestisida · `F10` PemantauFenologi · `F11` PenghitungNektar · `F12` PengelolaRatu · `F13` PenjagaMusimDingin · `F14` KoordinatorAngkut · `F15` AnalisKepadatan · `F16` PengelolaKebunBuah · `F17` PetugasKarantina · `F18` PengaturBuffer · `F19` PenjagaLahanBera · `F20` PengolahMadu · `F21` AuditorPenyerbukan.

---

## 4. Dimensi Faktorial (`64.800` Skenario) & Tuas 9 Kebijakan

`10 × 9 × 5 × 4 × 4 × 9 = 64.800` skenario:
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**: hujan berkepanjangan, gelombang panas, embun beku akhir musim, wabah tungau/penyakit koloni, paparan pestisida, mekar terlambat, kekeringan, angin kencang, mekar serempak gagal, kombinasi.
- **9 Rezim Fenologi (`PHEN_0`–`PHEN_8`)**: dari `P0_PeakOverlap` (`9400` bp) hingga `P8_SevereMismatch` (`3400` bp).
- **5 Rezim Biaya Sewa/Angkut (`COST_0`–`COST_4`)**: `C0_SharedCoop`, `C1_BaseLease`, `C2_SeasonalPeak`, `C3_LongHaul`, `C4_CrisisTariff`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `K0_Tight`, `K1_Standard`, `K2_Expanded`, `K3_Surplus`.
- **4 Aturan Penempatan/Rute (`ROUTE_0`–`ROUTE_3`)**: `R0_NearestBlock`, `R1_BloomFollow`, `R2_DensityCap`, `R3_PriorityCrop`.

| Kebijakan | Parameter Model yang Diubah | Arah Efek | Metrik Utama yang Disentuh |
|---|---|---|---|
| `POL_0_NoIntervention` | Baseline (`pol_boost=100%`, `loss_shift=0`) | Kontrol | `served_ratio` |
| `POL_1_RotatingBloomStrips` | `pol_boost=108%`, `gap_factor=70%` | Naik `served_ratio`, turun `nectar_gap_mean` | `served_ratio`, `nectar_gap_mean` |
| `POL_2_ScheduledColonyLease` | `pol_boost=106%`, `rej_pct=75%` | Naik `served_ratio`, turun `rejected` | `served_ratio` |
| `POL_3_PesticideFreeZones` | `pol_boost=105%`, `rej_pct=45%`, `mort=65%` | Naik `served_ratio`, turun `mortality_rate` | `served_ratio`, `mortality_rate` |
| `POL_4_CoordinatedHiveRoutes` | `pol_boost=105%`, `reloc+1900bp`, `dens=68%` | Naik `served_ratio`, turun `excess_density_ratio` | `served_ratio`, `excess_density_ratio` |
| `POL_5_SharedWinterShelters` | `pol_boost=104%`, `dis_loss_bp-210` | Naik `served_ratio`, turun `lost` | `served_ratio` |
| `POL_6_DiseaseQuarantineMonitor` | `pol_boost=104%`, `dis_loss_bp-190`, `mort=75%` | Naik `served_ratio`, turun `mortality_rate` | `served_ratio` |
| `POL_7_PollinatorDiversification` | `pol_boost=107%` | Naik `served_ratio` | `served_ratio` |
| `POL_8_BalancedBocage` | `pol_boost=110%`, `dis_loss_bp-240`, `rej=55%`, `reloc+1900bp` | Naik `served_ratio`, turun semua metrik risiko | `served_ratio`, semua metrik |

---

## 5. Neraca Independen, Statistik & 15 Kriteria (`C01`–`C15`)

1. **Neraca unit layanan penyerbukan-hari**: `offered == served + relocated + rejected + lost + stored` (`unbalanced=0`).
2. **All-pairs bitmap**: `expected_pairs=461720`, `observed_pairs=461720`, `missing_pairs=0`, `self_pairs=0`; kontrol lubang `missing=1`.
3. **Statistik & Anti-Vacuous**: `se_floor=1e-6`, status `hampa` jika `se < 1e-6`, `|t| > 1e3`, atau `|d| > 50`; `constant_columns=0`; `loop_allocs=0`.
4. **Hipotesis tunggal terkunci (CRN `N=40` replikat)**:
   - `C13a`: `POL_1` menurunkan `nectar_gap_mean` vs `POL_0` (`diff < 0, t <= -3.0`).
   - `C13b`: `POL_3` menurunkan `mortality_rate` vs `POL_0` (`diff < 0, t <= -3.0`).
   - `C13c`: `POL_4` menurunkan `excess_density_ratio` vs `POL_0` (`diff < 0, t <= -3.0`).
   - `C13d` (Plasebo): pengacakan label kebijakan pada `POL_0` (`|t| < 3.0`).
5. **15 Kriteria (`C01`–`C15`)**: `C01_ExactDimensions`, `C02_RoleCoverage`, `C03_AllPairsBitmap`, `C04_ReferenceTrace`, `C05_PollinationLedger`, `C06_FiniteBounds`, `C07_HandFixtures`, `C08_EcosystemDistinct`, `C09_DeterminismParity`, `C10_OutputVolumes`, `C11_NoConstantColumns`, `C12_AntiVacuous`, `C13_CRNAndHypotheses`, `C14_ArchiveAndSchema`, `C15_ScopePortabilityDocs`.
