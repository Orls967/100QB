# SPEC.md — `day015d`: Terroir — Federasi Kredit Karbon Hutan, Permanensi, Risiko Pembalikan, dan Kolam Penyangga Sintetis (C11)

> **Cakupan Sintetis**: Seluruh proyek hutan, stok karbon, kredit karbon, pembeli, entitas (`ENT_0000`–`ENT_1019`), peran (`R000`–`R329`), tingkat kelayakan (tambahan, kebocoran, permanensi), risiko pembalikan, kolam penyangga (*buffer pool*), harga kredit, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau nasihat pasar karbon, akuntansi karbon, atau investasi dunia nyata, dan tidak menyebut standar, registri, perusahaan, wilayah, atau regulasi sungguhan.
> **Asal Nama**: `Terroir` dipilih dari `reference.md` lokal (belum dipakai proyek mana pun) untuk merepresentasikan karakteristik lahan dan ekosistem penyimpan karbon hutan sintetis.

---

## 1. Skala Terkunci (`11e15`)

| Besaran | Nilai Terkunci | Catatan |
|---|---:|---|
| Entitas | **1.020** (`ENT_0000`–`ENT_1019`) | 34 entitas per ekosistem |
| Peran kanonis | **330** (`R000`–`R329`) | 22 keluarga × 15 peran |
| Ekosistem | **30** (`E00`–`E29`) | 4 awal terkunci + 26 ditetapkan |
| Skenario | **97.200** (`10×9×5×4×6×9`) | Grid faktorial penuh |
| Pasangan berarah/skenario | **1.039.380** (`1.020 × 1.019`) | Interaksi terarah semua-pasangan |
| Langkah waktu | **630** (`0..629`) | Jadwal deterministik |
| Tahap | **165** (`S001`–`S165`) | 8 kelompok (A–H) |
| Kriteria a priori | **15** (`C01`–`C15`) | Dikunci sebelum full run |
| SVG | **≥ 6.555** | ≥ 6 jenis grafik, hash unik, ukuran beragam |
| Entri manifest logis | **≥ 105.470** | Dihitung dari manifest/arsip |
| Baris logika C | **≥ 2.775** | Tanpa tabel bangkitan/komentar |

---

## 2. Tiga Puluh Ekosistem Karbon Hutan & Permanensi (`E00`–`E29`)

Setiap ekosistem memiliki tepat `34` entitas (`1.020` total) dengan aturan kelayakan/kapasitas, sensitivitas pembalikan, harga, dan benchmark kontrol sendiri:
1. `E00_NaturalForests` · 2. `E01_Plantations` · 3. `E02_Mangroves` · 4. `E03_AgroForestry` · 5. `E04_PeatSwamps` · 6. `E05_BambooGroves` · 7. `E06_DegradedLands` · 8. `E07_RiparianBuffers` · 9. `E08_UrbanForests` · 10. `E09_CommunityForests` · 11. `E10_MountainForests` · 12. `E11_SavannaWoodlands` · 13. `E12_CoastalShelterbelts` · 14. `E13_SeedOrchards` · 15. `E14_TimberConcessions` · 16. `E15_ReforestationNurseries` · 17. `E16_BufferPoolRegistries` · 18. `E17_VerificationAudits` · 19. `E18_FireWatchNetworks` · 20. `E19_IllegalLoggingPatrols` · 21. `E20_CarbonMarketDesks` · 22. `E21_InsuranceReservePools` · 23. `E22_RemoteSensingStations` · 24. `E23_LandTenureRegistries` · 25. `E24_BenefitSharingFunds` · 26. `E25_ProcessingMills` · 27. `E26_BiocharKilns` · 28. `E27_WoodProductsStorage` · 29. `E28_DroughtResponseTeams` · 30. `E29_PestOutbreakResponse`.

---

## 3. Katalog 330 Peran Kanonis (`R000`–`R329`, 22 Keluarga × 15)

22 keluarga peran (`F00`–`F21`), masing-masing `15` jenjang (`0`–`14`), dengan ID, nama unik, jobdesk unik, kapasitas otorisasi (`auth_cap_u`), dan bitmask aksi (`TR_ACT_OFFER`, `TR_ACT_ISSUE`, `TR_ACT_BUFFER`, `TR_ACT_VERIFY`, `TR_ACT_INSURE`, `TR_ACT_PATROL`, `TR_ACT_QUEUE`):
- `F00` PengelolaHutan · `F01` VerifikatorIndependen · `F02` PengelolaKolamPenyangga · `F03` PenilaiRisikoPembalikan · `F04` PetugasRegistriKredit · `F05` PenilaiTambahan · `F06` PembeliKreditKarbon · `F07` AnalisKebocoran · `F08` AuditorPermanensi · `F09` KoordinatorPatroli · `F10` PengawasKebakaran · `F11` PengelolaAsuransi · `F12` AnalisPenginderaanJauh · `F13` PencatatHakLahan · `F14` PengelolaDanaManfaat · `F15` PengukurStokBiomassa · `F16` OperatorKilnBiochar · `F17` PenyimpanProdukKayu · `F18` KoordinatorKekeringan · `F19` PenanganWabahHama · `F20` PerancangDiversifikasi · `F21` AuditorKepatuhanFederasi.

---

## 4. Dimensi Faktorial (`97.200` Skenario) & Tuas 9 Kebijakan

`10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario:
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**: `D0_KebakaranBesar`, `D1_KekeringanPanjang`, `D2_WabahHama`, `D3_Badai`, `D4_PenebanganIlegalMasif`, `D5_HargaKarbonAnjlok`, `D6_SengketaLahan`, `D7_GagalVerifikasiMassal`, `D8_Banjir`, `D9_Kombinasi`.
- **9 Rezim Risiko Pembalikan (`REV_0`–`REV_8`)**: dari `R0_LowBaseline` (`80` bp) hingga `R8_ExtremeCompound` (`720` bp).
- **5 Rezim Harga Karbon (`PRC_0`–`PRC_4`)**: `P0_DepressedFloor`, `P1_SoftCompliance`, `P2_BalancedMarket`, `P3_TightIntegrity`, `P4_PremiumRemoval`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `K0_Tight`, `K1_Standard`, `K2_Expanded`, `K3_Surplus`.
- **6 Aturan Penerbitan/Verifikasi/Kolam (`RULE_0`–`RULE_5`)**: `V0_StandardAudit`, `V1_StrictAdditionality`, `V2_DynamicBuffer`, `V3_VintagePooling`, `V4_FastTrackRegistry`, `V5_JointFederation`.

| Kebijakan | Parameter Model yang Diubah | Arah Efek | Metrik Utama yang Disentuh |
|---|---|---|---|
| `POL_0_Control` | Baseline (`pol_boost=100%`, `buf_add=0`, `dis_shift=0`) | Kontrol | `issued_ratio` |
| `POL_1_HigherBufferContribution` | `pol_boost=103%`, `buf_bp+1400`, `uncov_pct=60%` | Naik `issued_ratio`/`buffered`, turun `uncovered_reversal_ratio` | `issued_ratio`, `uncovered_reversal_ratio` |
| `POL_2_IllegalLoggingPatrol` | `pol_boost=106%`, `dis_loss_bp-160`, `log_pct=62%` | Naik `issued_ratio`, turun `illegal_logging_rate` | `issued_ratio`, `illegal_logging_rate` |
| `POL_3_FireEarlyWarning` | `pol_boost=105%`, `dis_loss_bp-190` | Naik `issued_ratio`, turun `reversed` | `issued_ratio` |
| `POL_4_PeriodicThirdPartyVerification` | `pol_boost=104%`, `rej_pct=72%`, `prob_pct=58%` | Naik `issued_ratio`, turun `problematic_issued_ratio` | `issued_ratio`, `problematic_issued_ratio` |
| `POL_5_SharedReversalInsurance` | `pol_boost=105%`, `dis_loss_bp-170`, `uncov_pct=74%` | Naik `issued_ratio`, turun `uncovered_reversal_ratio` | `issued_ratio` |
| `POL_6_CommunityBenefitSharing` | `pol_boost=107%`, `rej_pct=74%`, `log_pct=58%` | Naik `issued_ratio`, turun `illegal_logging_rate` | `issued_ratio`, `illegal_logging_rate` |
| `POL_7_SpeciesAgeDiversification` | `pol_boost=108%`, `dis_loss_bp-150` | Naik `issued_ratio`, turun `reversed` | `issued_ratio` |
| `POL_8_BalancedTerroir` | `pol_boost=111%`, `buf_bp+1200`, `dis_loss_bp-230`, `rej=65%`, `prob=62%`, `log=64%` | Naik `issued_ratio`, turun semua risiko | `issued_ratio`, semua metrik |

---

## 5. Neraca Independen, Statistik & 15 Kriteria (`C01`–`C15`)

1. **Neraca unit kredit-karbon-tahun**: `offered == issued + buffered + rejected + reversed + stored` (`unbalanced=0`).
2. **All-pairs bitmap**: `expected_pairs=1039380`, `observed_pairs=1039380`, `missing_pairs=0`, `self_pairs=0`; kontrol lubang `missing=1`.
3. **Statistik & Anti-Vacuous**: `se_floor=1e-6`, status `hampa` jika `se < 1e-6`, `|t| > 1e3`, atau `|d| > 50`; `constant_columns=0`; `loop_allocs=0`.
4. **Hipotesis tunggal terkunci (CRN `N=40` replikat)**:
   - `C13a`: `POL_1` menurunkan `uncovered_reversal_ratio` vs `POL_0` (`diff < 0, t <= -3.0`).
   - `C13b`: `POL_4` menurunkan `problematic_issued_ratio` vs `POL_0` (`diff < 0, t <= -3.0`).
   - `C13c`: `POL_6` menurunkan `illegal_logging_rate` vs `POL_0` (`diff < 0, t <= -3.0`).
   - `C13d` (Plasebo): pengacakan seed/label kebijakan pada `POL_0` (`|t| < 3.0`).
5. **15 Kriteria (`C01`–`C15`)**: `C01_ExactDimensions`, `C02_RoleCoverage`, `C03_AllPairsBitmap`, `C04_ReferenceTrace`, `C05_CarbonCreditLedger`, `C06_FiniteBounds`, `C07_HandFixtures`, `C08_EcosystemDistinct`, `C09_DeterminismParity`, `C10_OutputVolumes`, `C11_NoConstantColumns`, `C12_AntiVacuous`, `C13_CRNAndHypotheses`, `C14_ArchiveAndSchema`, `C15_ScopePortabilityDocs`.
