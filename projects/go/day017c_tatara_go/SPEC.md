# SPEC.md — Tatara (`day017c_tatara_go`, Konsep S15, Skala 11e15)

## 1. Ruang Lingkup & Penyangkalan Sintetis

Proyek **Tatara** (`day017c_tatara_go`) adalah simulasi federasi **penutupan tambang dan pengelolaan limbah tailing 100% sintetis** dalam Go 1.22+ (`0` modul eksternal). Seluruh `1.020` entitas, `330` peran, `30` ekosistem, `10` klaster fasilitas, `97.200` skenario, unit akuntansi (`tailings-unit`, `seepage-unit`, `credit-unit`, `tick`), parameter, dan keluaran adalah **ASUMSI model sintetis**. Proyek ini **bukan** data empiris, penilaian risiko lingkungan, nasihat hukum/keuangan, atau panduan operasi tambang dunia nyata.

### Pembeda dari Proyek Pembanding & Pencarian Duplikasi
- Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `seepage` hanya pada `day016f_alpage_ts` dan `day013a_dujiangyan_c` sebagai kehilangan air kanal/irigasi. Tidak ditemukan simulasi S15 tentang penutupan tambang, pengelolaan tailing, reklamasi bertahap, atau jaminan dana penutupan (`OpenPits`, `TailingDams`, `WashPlants`, `ReclaimedLands`).
- `projects/rust/day017b_mezzadria_rs` (Mezzadria): siklus hara tanah antarpertanian, rotasi legum, dan lindi hara.
- `projects/rust/day017a_polder_rs` (Polder): vegetasi rawa/mangrove, penangkapan sedimen, badai pesisir, dan konversi lahan.
- `projects/typescript/day016f_alpage_ts` (Alpage): pulsa air lelehan gletser, penyimpanan bertingkat, dan alokasi hilir.
- **`projects/go/day017c_tatara_go` (Tatara — S15)**: **urutan penutupan sel tambang & fasilitas tailing (`OpenPits` → `WashPlants` → `TailingDams` → `ReclaimedLands`), routing & pengolahan rembesan melalui graf drainase berkapasitas/lag, serta pencairan kredit jaminan dana berdasarkan verifikasi milestone bertahap**.

## 2. Skala `11e15` (Terkunci)

| Besaran | Nilai Terkunci |
|---|---:|
| Entitas | `1.020` (`ENT_0000`–`ENT_1019`) |
| Peran kanonis | `330` (`22` keluarga × `15` peran, tiap peran `>= 3` entitas) |
| Ekosistem | `30` (`34` entitas per ekosistem) |
| Klaster fasilitas | `10` (`CL_0`–`CL_9`, graf operasional eksplisit) |
| Skenario faktorial | `97.200` (`10 × 9 × 5 × 4 × 6 × 9`) |
| Pasangan berarah per skenario | `1.039.380` (`1020 × 1019`, `self_pairs == 0`) |
| Langkah waktu | `630` tick (3 siklus penutupan sintetis @ `210` tick) |
| Tahap | `165` (`S001`–`S165`, kelompok A–H) |
| Kriteria a priori | `15` (`C01`–`C15`) |
| SVG | `>= 6.555` berkas valid XML, `<= 15.360` byte, `>= 6` jenis grafik |
| Manifest logis | `>= 105.470` entri |
| Baris logika Go | `>= 2.775` (dilaporkan terpisah dari `counts.total_lines`) |
| Batas commit | `<= 22` (izin pengguna `1,5×` dari batas standar `15`, dicatat di Deviasi) |

## 3. Mekanisme Inti & Nama Fungsi Go 1.22+ Nyata (SIM-14)

1. **`RouteTailingsAndSeepage`** (`internal/tailings/` & `internal/seepage/`):
   - `OpenPits` dan `WashPlants` membangkitkan residu (`generated_tailings_unit`) dan merutekannya ke `TailingDams` (transfer internal tidak dihitung ganda dalam neraca sistem).
   - Rembesan (`generated_seepage_unit`) bergerak melalui graf drainase menuju `SeepageCollectionDrains` dan `WaterTreatmentCells` dengan kapasitas pengumpulan, kapasitas pengolahan, serta lag drainase (`18` tick).
   - Bila masukan rembesan melampaui kapasitas pengolahan (`treatment_cap`), antrean/limpahan naik dan sebagian keluar sebagai `uncontrolled_leakage_unit`.
2. **`AdvanceClosureAndReclamation`** (`internal/closure/`):
   - Setiap sel bertransisi bertahap: `0: Operation → 1: Stabilization → 2: Capping → 3: Revegetation → 4: PostClosureMonitoring`.
   - Transisi hanya terjadi jika stok tailing aktif & rembesan berada di bawah ambang tahap serta kapasitas kerja kru (`ClosureWorkCrews`) tersedia; `POL_4` mendahulukan penutupan/cap sebelum revegetasi.
   - Mencatat waktu tunggu pekerjaan (`closure_work_wait_tick`) dan tutupan reklamasi (`reclamation_cover_unit`).
3. **`ReleaseAssuranceByVerifiedMilestone`** (`internal/assurance/`):
   - Mengelola `contributions_credit_unit`, `closure_spending_credit_unit`, `released_bond_credit_unit`, dan kewajiban belum didanai (`unfunded_obligation_credit_unit`).
   - Pelepasan dana (`released_bond_credit_unit`) hanya terjadi setelah milestone tahap diverifikasi (`IndependentInspectors`, `BondReviewPanels`); `POL_6` memperketat verifikasi (mengurangi pelepasan prematur namun menambah waktu tunggu).
4. **`EvaluateAllPairs`** (`internal/pairs/`):
   - Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, per skenario memakai bitmap pra-alokasi per worker (`[16257]uint64`).
   - Hasil bergantung pada atribut kedua entitas `(i, j)` dan derau deterministik hash `(i, j, pairSeed)` dengan pelindung anti-FMA `//go:noinline` `MulNoFMA`.
   - Pasangan tanpa jalur proses tetap dievaluasi dengan alasan domain: `tailings_transfer`, `seepage_path`, `treatment_capacity`, `closure_dependency`, `assurance_milestone`, atau `no_process_route`.

## 4. Unit Akuntansi & Tiga Neraca Independen

Unit diskret sintetis (`int64`): `tailings-unit`, `seepage-unit`, `credit-unit`, `tick`.

1. **Neraca Massa Tailing**:
   `initial_tailings_unit + generated_tailings_unit == secured_removed_tailings_unit + uncontrolled_release_tailings_unit + final_tailings_stock_unit`
2. **Neraca Rembesan**:
   `initial_seepage_unit + generated_seepage_unit == treated_seepage_unit + managed_discharge_unit + uncontrolled_leakage_unit + final_seepage_stock_unit`
3. **Neraca Jaminan Dana**:
   `initial_assurance_credit_unit + contributions_credit_unit == closure_spending_credit_unit + released_bond_credit_unit + final_assurance_credit_unit`

Seluruh komponen dihitung independen tanpa residu aritmetis; residu wajib `0`.

## 5. Ekosistem (30) & Distribusi Sintetis

- **4 Ekosistem Terkunci**: `OpenPits`, `TailingDams`, `WashPlants`, `ReclaimedLands`.
- **26 Ekosistem Tambahan**: `PitClosureCells`, `TailingsBeachZones`, `TailingsPoreWaterStores`, `SeepageCollectionDrains`, `SeepageMonitoringWells`, `WaterTreatmentCells`, `EffluentVerificationStations`, `CoverMaterialStockpiles`, `CappingWorkfronts`, `RevegetationPlots`, `SlopeStabilityCells`, `DiversionChannels`, `StormwaterContactPonds`, `NonContactWaterChannels`, `ClosureWorkCrews`, `PermitMilestoneDesks`, `AssuranceFundTrusts`, `BondReviewPanels`, `IndependentInspectors`, `LongTermMonitoringRoutes`, `ReclamationMaterialYards`, `WashResidueCells`, `TailingsReprocessingLines`, `EmergencyStoragePonds`, `ClosureCostAuditors`, `PostClosureStewardshipDesks`.
- **Distribusi**: Lognormal/Gamma untuk massa tailing & pulsa rembesan; Beta untuk fraksi keberhasilan penutupan/revegetasi & retensi; Poisson/diskret untuk kejadian inspeksi & pelepasan batch; Kategorikal untuk kelas tahap & prioritas kerja.

## 6. Grid Faktorial (`97.200` Skenario)

- **10 Gangguan (`D0`–`D9`)**: `D0_Nominal`, `D1_SeepageCollectionPulse` (klaster 2–4, +85% selama 30 tick), `D2_TreatmentOutage` (-45% kapasitas pengolahan selama 40 tick), `D3_CappingWorkDelay` (penutup terlambat siklus 2), `D4_RevegetationFailure` (-40% keberhasilan reklamasi), `D5_TailingsGenerationSurge` (+65% residu selama 50 tick), `D6_StorageCapacityLoss` (-28% kapasitas penampung), `D7_AssuranceContributionShortfall` (-40% kontribusi siklus 2), `D8_InspectionRouteOutage` (verifikasi terhenti 30 tick), `D9_CompoundSeepageTreatmentFundingShock` (rembesan naik + outage pengolahan + shortfall dana).
- **9 Rezim Tailing (`TAIL_0`–`TAIL_8`)**: `TAIL_0_LowStable`, `TAIL_1_HighStable`, `TAIL_2_ShortBatch`, `TAIL_3_RightTailBatch`, `TAIL_4_MixedSize`, `TAIL_5_FastSettling`, `TAIL_6_SlowSettling`, `TAIL_7_DelayedPulse`, `TAIL_8_Reclaimable`.
- **5 Rezim Rembesan (`SEEP_0`–`SEEP_4`)**: `SEEP_0_LowSteady`, `SEEP_1_StepPulse`, `SEEP_2_LongLag`, `SEEP_3_HighRetentionSlow`, `SEEP_4_ClusterCorrelated`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `{0.55, 0.80, 1.05, 1.40}`.
- **6 Aturan Operasi (`RULE_0`–`RULE_5`)**: `ContainmentFirst`, `SeepageFirst`, `TreatmentFirst`, `ClosureMilestoneFirst`, `AssuranceFirst`, `AdaptiveRiskQueue`.
- **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0` (kontrol), `POL_1` (percepatan penutupan prioritas tinggi), `POL_2` (kapasitas pengumpulan rembesan), `POL_3` (redundansi pengolahan), `POL_4` (cap sebelum revegetasi), `POL_5` (kontribusi jaminan dimuka), `POL_6` (verifikasi independen lebih sering), `POL_7` (pemindahan terjadwal residu reklamasi), `POL_8` (paket `POL_2 + POL_5` dengan anggaran/kapasitas bersama).

## 7. Hipotesis, Trade-off, Interaksi, & Plasebo (Terkunci)

- **Lantai statistik**: `SE >= 1e-6`, klaim signifikan `|t| >= 3.0`, status `hampa` bila `|t| > 1e3` atau `|d| > 50`, dihitung pada **`R = 30` replikasi sentinel CRN** dengan derau stokastik nyata.
- **`H1_POL2_SeepageCapacity`**: Pada `D1_SeepageCollectionPulse`, `POL_2` menurunkan `uncontrolled_leakage_unit` minimal `5%`, tetapi menaikkan antrean/limpahan saat kapasitas pengolahan menjadi bottleneck (`CAP_0`/`CAP_1`). Falsifier: salah satu arah atau ambang gagal.
- **`H2_POL5_AssuranceTradeoff`**: `POL_5` menurunkan `unfunded_obligation_credit_unit` minimal `5%`, tetapi mengurangi kredit kerja awal (`early_work_credit_unit`) minimal `3%` vs `POL_0`. Falsifier: salah satu syarat gagal.
- **`H3_POL6_VerificationDelay`**: `POL_6` menurunkan pelepasan bond sebelum milestone terverifikasi minimal `5%`, tetapi menaikkan `closure_work_wait_tick` minimal `1` tick. Falsifier: salah satu arah atau ambang gagal.
- **Interaksi `POL_2 × POL_3`**: Menguji apakah manfaat pengumpulan (`POL_2`) meningkat saat redundansi pengolahan (`POL_3`) tersedia dibanding saat pengolahan terbatas.
- **Plasebo (`SIM-13`)**: Aliran PRNG identik `POL_0` pada jalur label-nol (`selftest_test.go` verifikasi bit-identik).

## 8. Lima Belas Kriteria A Priori (`C01`–`C15`)

1. `C01_ExactDimensions` · 2. `C02_RoleCoverage` · 3. `C03_AllPairsBitmap` · 4. `C04_ReferenceTrace` · 5. `C05_IndependentLedgers` · 6. `C06_FiniteBounds` · 7. `C07_HandFixtures` · 8. `C08_EcosystemDistinct` · 9. `C09_DeterminismParity` · 10. `C10_OutputVolumes` · 11. `C11_NoConstantColumns` · 12. `C12_AntiVacuous` · 13. `C13_CRNAndHypotheses` · 14. `C14_ArchiveAndSchema` · 15. `C15_ScopePortabilityDocs`.
