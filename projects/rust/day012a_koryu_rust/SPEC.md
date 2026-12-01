# SPEC — day012a Koryu (交流): Federasi Pertukaran Talenta & Kapabilitas Keterampilan Sintetis

> **Disclaimer Sintetis**: Seluruh model, entitas, peran, jam-kompetensi, parameter peluruhan, dan benchmark adalah **100% sintetis** untuk studi simulasi federasi pertukaran kapabilitas. Bukan data atau analisis pasar kerja dunia nyata.

## 1. Dimensi & Upscale dari `day011f`
| Besaran | `day011f` (aktual) | Target `day012a` | Faktor |
|---|---:|---:|---:|
| Entitas | 850 | **1.088** (`ENT_0000`–`ENT_1087`) | 1,280× |
| Peran kanonis | 275 (`25×11`) | **352** (`32×11`) | 1,280× |
| Ekosistem | 25 | **32** (`34`/ekosistem) | 1,280× |
| Skenario | 81.000 | **101.250** (`10×9×5×5×5×9`) | 1,250× |
| Pasangan berarah/skenario | 721.650 | **1.182.656** (`1.088×1.087`) | 1,639× |
| Langkah waktu | 525 | **660** | 1,257× |
| Tahap | 138 | **175** (`S001`–`S175`) | 1,268× |
| Kriteria a priori | 19 | **24** | 1,263× |
| SVG | 5.564 | **6.960** (≥ `5.564×1,25 = 6.955`) | 1,251× |
| Entri manifest logis | 87.965 | **≥ 109.957** (`87.965×1,25`) | ≥ 1,250× |
| Baris logika Rust | 2.354 | **≥ 2.943** (`2.354×1,25`) | ≥ 1,250× |

## 2. Katalog 32 Ekosistem Sektor (`E00`–`E31`)
Setiap ekosistem memiliki aturan peluruhan keterampilan (`decay_ppm`), rasio kecocokan dasar (`base_prof_bp`), kapasitas kursi pelatihan/penempatan (`base_seat_cap`), biaya transisi (`base_trans_cost`), dampak lembur (`overtime_risk_bp`), masker sinergi transfer antar-sektor (`synergy_mask: u32`), dan benchmark kontrol independen:
`E00_Agriculture`, `E01_FoodProcessing`, `E02_Fisheries`, `E03_Forestry`, `E04_Mining`, `E05_EnergyUtilities`, `E06_WaterSanitation`, `E07_Construction`, `E08_Manufacturing`, `E09_Automotive`, `E10_Aerospace`, `E11_Shipbuilding`, `E12_Electronics`, `E13_SoftwareEngineering`, `E14_DataScience`, `E15_Cybersecurity`, `E16_Telecom`, `E17_Logistics`, `E18_Aviation`, `E19_Maritime`, `E20_Retail`, `E21_Hospitality`, `E22_Healthcare`, `E23_PublicHealthSupport`, `E24_Education`, `E25_Finance`, `E26_Insurance`, `E27_LegalCompliance`, `E28_PublicAdministration`, `E29_CreativeMedia`, `E30_ResearchLabs`, `E31_EmergencyServices`.

## 3. Katalog 352 Peran Kanonis (`32 keluarga × 11 peran`)
Setiap keluarga sektor memiliki 11 peran fungsional:
`0: WorkforcePlanner`, `1: TalentRecruiter`, `2: CompetencyAssessor`, `3: SkillTrainer`, `4: CredentialVerifier`, `5: ApprenticeshipLiaison`, `6: PlacementCoordinator`, `7: ReskillMentor`, `8: CapacityAllocator`, `9: TransitionFunder`, `10: AuditSteward`.
Setiap peran memiliki `role_id` (`R000`–`R351`), nama unik, jobdesk unik, batas kapasitas/otorisasi, dan bitmask aksi yang diizinkan.

## 4. Grid Faktorial (101.250 Skenario)
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**: BaselineCalm, AutomationWave, SyntheticRecession, DemandSurge, LaborMigration, SectorStrike, HealthShock, BudgetCut, RegionalDisaster, TrainerShortageCombined.
- **9 Rezim Kecakapan/Peluruhan (`REG_0`–`REG_8`)**: UltraStable, SlowDecayHighBase, ModerateBalanced, StandardTurnover, RapidObsolescence, HighAttritionLowBase, SteepSkillCliff, CredentialMismatch, SevereDecayCrisis.
- **5 Rezim Harga/Biaya (`COST_0`–`COST_4`)**: SubsidizedLow, ModerateLow, Standard, Elevated, HighTransitionCost.
- **5 Rezim Kapasitas Pelatihan-Penempatan (`CAP_0`–`CAP_4`)**: Constrained, Tight, Balanced, Expanded, HighThroughput.
- **5 Aturan Kontrak/Sertifikasi (`CONT_0`–`CONT_4`)**: StrictSingleSector, StandardVerify, MutualRecognition, FastTrackEscrow, OpenPortable.
- **9 Kebijakan (`POL_0`–`POL_8`)**:
  0. `POL_0_NoIntervention` (kontrol)
  1. `POL_1_TrainingSubsidy` (subsidi pelatihan)
  2. `POL_2_JointApprenticeship` (magang bersama)
  3. `POL_3_PortableCredentials` (kredensial portabel)
  4. `POL_4_OpenExchange` (bursa terbuka)
  5. `POL_5_PlacementGuarantee` (kontrak jaminan penempatan)
  6. `POL_6_SeatCapacityCoord` (koordinasi kapasitas kursi pelatihan)
  7. `POL_7_CrossSectorRotation` (rotasi lintas sektor)
  8. `POL_8_BalancedKoryu` (paket seimbang)

## 5. Neraca Konservasi Jam-Kompetensi (`i64` Eksak)
Untuk setiap pasangan berarah `(i, j)` (`i != j`), setiap ekosistem, dan setiap skenario:
$$\text{hours\_offered} = \text{hours\_placed} + \text{hours\_reskilled} + \text{hours\_rejected} + \text{hours\_decayed} + \text{hours\_queued}$$
Residu konservasi wajib bernilai `0`.

## 6. 24 Kriteria A Priori (`C01`–`C24`)
1. `C01_ExactDimensions`: 1.088 entitas, 352 peran, 32 ekosistem, 660 langkah, 101.250 skenario.
2. `C02_RoleCoverage`: 352 peran terpakai ≥ 3×, jobdesk unik, 1 peran & 1 ekosistem per entitas.
3. `C03_AllPairsComputed`: `observed_pairs` dihitung nyata dari bitmap di loop = 1.182.656, `missing=0`, `self=0`.
4. `C04_HoleNegControl`: tabel pasangan berlubang 1 pasangan terdeteksi `missing_pairs = 1`.
5. `C05_ReferenceTrace`: trace referensi memuat seluruh 1.182.656 pasangan unik + langkah valid `0..659`.
6. `C06_HoursLedger`: neraca jam-kompetensi lulus (`unbalanced = 0`).
7. `C07_FiniteBounds`: seluruh metrik finite dan dalam batas model.
8. `C08_HandFixtures`: fixture hitung tangan (kecocokan, penolakan, peluruhan, konversi) cocok.
9. `C09_EcosystemDistinct`: benchmark 32 ekosistem berbeda secara substantif (`>= 24/32` distinkt).
10. `C10_DeterminismParity`: dua full run dan worker `1/2/4/8` menghasilkan hash identik.
11. `C11_OutputVolumes`: `>= 101.250` baris skenario, `>= 6.955` SVG valid XML `<= 15 KB`, `>= 109.957` entri manifest.
12. `C12_NoConstantColumns`: 0 kolom konstan di `scenarios_all.csv`.
13. `C13_AntiVacuous`: `vacuous_flags` kosong atau dijelaskan; tidak ada flag selalu-0/1.
14. `C14_NegativeControls`: seluruh kontrol negatif gagal sesuai desain (nol kapasitas, peluruhan ekstrem, nol penawaran, tabel berlubang).
15. `C15_ArchiveParity`: `scenarios_all.csv.gz` & `svgs_all.tar.gz` lolos `verify` bit-per-bit; `results.json` disinkronkan sesudah verify.
16. `C16_LogicalRustLines`: baris logika Rust `>= 2.943` (tanpa berkas bangkitan).
17. `C17_CRNSignificance`: kontras CRN 9 kebijakan dievaluasi terhadap kontrol (`>= 3 SE`).
18. `C18_CleanTracked`: tidak ada `/Users/`, `file://`, `reference.md`, `RULES.md`, `PROMPT.md`, `target/`, atau biner terlacak.
19. `C19_SyntheticScope`: seluruh keluaran dibatasi pada model sintetis.
20. `C20_EcosystemConservation`: total jam-kompetensi masuk = keluar di setiap ekosistem pada setiap skenario (`eco_unbalanced = 0`).
21. `C21_DecaySensitivity`: perubahan satu rezim peluruhan menggeser metrik utama minimal `3 SE` pada replikasi sentinel.
22. `C22_CSVSchemaParity`: jumlah dan urutan kolom CSV konsisten dengan SPEC, tanpa nilai kosong/NaN.
23. `C23_WorkerArchParity`: hash CSV identik pada `1/2/4/8` thread dan antar dua full run (`target_arch` tercatat).
24. `C24_UpscaleVerified`: seluruh besaran skala 12a ≥ `11f × 1,25` dibuktikan dari `results.json` 11f vs 12a.
