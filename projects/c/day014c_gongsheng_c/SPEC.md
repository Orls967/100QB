# SPEC.md — `day014c`: Gongsheng — Federasi Alokasi Hunian Sewa dan Layanan Permukiman Perkotaan Sintetis (C11)

> **Cakupan Sintetis**: Seluruh pemilik unit, pengelola gedung, penyewa, bangunan, unit hunian-bulan (`ENT_000`–`ENT_679`), peran (`R000`–`R219`), harga sewa, kelayakan huni, kontrak, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau nasihat kebijakan perumahan atau hukum sewa dunia nyata, dan tidak menyebut kota, lembaga, pengembang, atau program sungguhan.
> **Asal Nama**: `Gongsheng` (共生 — hidup atau berkembang bersama; simbiosis) dipilih dari `reference.md` lokal karena belum dipakai pada `day001a`–`day014b` dan paling sesuai dengan studi kasus alokasi hunian sewa dan layanan permukiman perkotaan yang saling terhubung.

---

## 1. Skala Baseline (`day014c` = `day011e`, Tanpa Kenaikan)

Basis angka diambil dari `outputs/day011e/results.json`:

| Besaran | `day011e` (aktual) | Target `day014c` | Catatan |
|---|---:|---:|---|
| Entitas | 680 | **680** (`ENT_000`–`ENT_679`) | Sama (34 entitas/ekosistem) |
| Peran kanonis | 220 | **220** (`22` keluarga × `10` peran) | Sama |
| Ekosistem | 20 | **20** (`E00`–`E19`) | Sama |
| Skenario | 64.800 | **64.800** (`10×9×5×4×4×9`) | Sama |
| Pasangan berarah/skenario | 461.720 | **461.720** (`680 × 679`) | Sama |
| Langkah waktu | 420 | **420** (`0..419`) | Sama |
| Tahap | 110 | **110** (`S001`–`S110`) | Sama |
| Kriteria a priori | 15 | **15** (`C01`–`C15`) | Sama |
| SVG | 4.370 | **≥ 4.370** (valid XML ≤ 15 KB) | Sama |
| Entri manifest logis | 70.313 | **≥ 70.313** | Sama |
| Baris logika C | — (`11e`: 10.951 mayoritas tabel) | **≥ 1.850** (tanpa tabel bangkitan) | Registry dibangkitkan runtime |
| Butir teori dokumen | ≥ 23 | **≥ 23** | Sama |

---

## 2. Dua Puluh Ekosistem Hunian & Layanan Permukiman (`E00`–`E19`)

Setiap ekosistem memiliki tepat `34` entitas (`680` total), tingkat kerentanan/prioritas sosial (`0` Komersial, `1` Campuran, `2` Prioritas/Darurat), syarat kelayakan huni minimum (`hab_req_bp`), laju kehilangan renovasi/kerusakan (`decay_bp`), laju pembongkaran/kekosongan (`void_bp`), kapasitas unit dasar (`unit_cap_u`), rasio sub-sewa/relokasi (`sublet_bp`), indeks sewa dasar (`rent_bp`), dan metrik khusus:

1. `E00_StudentHousing` (Campuran) — Asrama & hunian mahasiswa musiman (`student_term_fill_bp`).
2. `E01_FamilyApartments` (Campuran) — Apartemen keluarga multi-kamar (`family_size_fit_bp`).
3. `E02_SocialHousing` (Prioritas) — Hunian sosial bersubsidi & daftar tunggu (`social_equity_bp`).
4. `E03_WorkerDormitories` (Campuran) — Asrama pekerja dekat zona industri (`worker_commute_bp`).
5. `E04_SeniorLiving` (Prioritas) — Hunian lansia dengan aksesibilitas tinggi (`senior_access_bp`).
6. `E05_ShortTermRentals` (Komersial) — Sewa jangka pendek berputaran cepat (`str_turnover_bp`).
7. `E06_CoLivingSpaces` (Komersial) — Hunian bersama dengan fasilitas berbagi (`coliv_shared_bp`).
8. `E07_InformalSettlementUpgrading` (Prioritas) — Penataan permukiman informal & sanitasi (`informal_sanit_bp`).
9. `E08_EmergencyShelters` (Prioritas) — Penampungan darurat jangka pendek (`shelter_intake_bp`).
10. `E09_DisasterRelocation` (Prioritas) — Relokasi pasca-bencana terkoordinasi (`reloc_speed_bp`).
11. `E10_RuralHomesteads` (Komersial) — Hunian pinggiran/pedesaan berdensitas rendah (`rural_land_fit_bp`).
12. `E11_CooperativeHousing` (Campuran) — Koperasi hunian milik bersama anggota (`coop_tenure_bp`).
13. `E12_HistoricDistrictHomes` (Komersial) — Bangunan bersejarah dengan aturan renovasi ketat (`historic_pres_bp`).
14. `E13_NewTownDevelopments` (Campuran) — Kawasan hunian baru skala besar (`newtown_infra_bp`).
15. `E14_TransitOrientedHousing` (Campuran) — Hunian terpadu simpul angkutan umum (`tod_access_bp`).
16. `E15_MixedUseBuildings` (Komersial) — Gedung campuran hunian & niaga (`mixed_zoning_bp`).
17. `E16_CommercialConversion` (Campuran) — Konversi bangunan kosong komersial ke hunian (`conv_yield_bp`).
18. `E17_LandBanks` (Campuran) — Bank lahan cadangan untuk pengembangan terjangkau (`landbank_release_bp`).
19. `E18_UtilityConnections` (Prioritas) — Penyedia sambungan air bersih, listrik & sanitasi (`util_hookup_bp`).
20. `E19_RepairAndMaintenancePools` (Campuran) — Gugus pemeliharaan & perbaikan struktur (`repair_uptime_bp`).

---

## 3. Katalog 220 Peran Kanonis (`R000`–`R219`, 22 Keluarga × 10)

22 keluarga peran (`F00`–`F21`), masing-masing `10` jenjang (`0` Koordinator Utama s.d. `9` Auditor Permukiman), dengan ID, nama unik, jobdesk unik, kapasitas otorisasi (`auth_cap_u`), dan bitmask aksi (`ACT_OFFER`, `ACT_OCCUPY`, `ACT_SUBLET`, `ACT_INSPECT`, `ACT_REPAIR`, `ACT_MEDIATE`, `ACT_RELOCATE`):
- `F00` PemilikUnit · `F01` PengelolaGedung · `F02` PenilaiKelayakan · `F03` PetugasAntrian · `F04` MediatorSewa · `F05` InspekturBangunan · `F06` KuratorHunianSosial · `F07` PengaturUtilitas · `F08` KoordinatorRelokasi · `F09` AnalisKeterjangkauan · `F10` PengelolaKonversi · `F11` PenjagaBankLahan · `F12` OperatorAsrama · `F13` PengawasSanitasi · `F14` NegosiatorKontrak · `F15` PencatatTunggakan · `F16` KoordinatorTransit · `F17` PemeliharaStruktur · `F18` PenilaiAksesibilitas · `F19` PengawasKepadatan · `F20` PengelolaKoperasi · `F21` AuditorPermukiman.

---

## 4. Dimensi Faktorial (`64.800` Skenario)

`10 × 9 × 5 × 4 × 4 × 9 = 64.800` skenario:
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**:
  `D0_BaselineCalm`, `D1_UrbanFlood`, `D2_InterestRateHike`, `D3_InMigrationSurge`, `D4_EarthquakeShock`, `D5_MassEvictionWave`, `D6_MaterialCostSpike`, `D7_UtilityOutage`, `D8_RecessionShock`, `D9_EpidemicCompound`.
- **9 Rezim Kelayakan Huni/Kualitas Bangunan (`HAB_0`–`HAB_8`)**:
  Dari `H0_PrimeHabitable` (`hab_bp=9500`, `sanit_bp=9400`) hingga `H8_SevereSubstandard` (`hab_bp=2600`, `sanit_bp=2400`).
- **5 Rezim Biaya/Harga Sewa (`COST_0`–`COST_4`)**:
  `C0_SocialZeroRent`, `C1_SubsidizedLow`, `C2_BalancedMarket`, `C3_HighRentPressure`, `C4_SevereAffordCrisis`.
- **4 Kapasitas Bangunan & Layanan (`CAP_0`–`CAP_3`)**:
  `50%`, `75%`, `100%`, `125%`.
- **4 Aturan Kontrak/Izin (`CON_0`–`CON_3`)**:
  `K0_FlexibleLease`, `K1_StandardAnnual`, `K2_StrictPermit`, `K3_ProtectedTenure`.
- **9 Kebijakan (`POL_0`–`POL_8`)**:
  `POL_0_NoIntervention` (kontrol), `POL_1_RentSubsidy` (subsidi sewa), `POL_2_AffordableQuota` (kuota hunian terjangkau), `POL_3_RentCap` (batas kenaikan sewa), `POL_4_PermitFastTrack` (percepatan izin bangunan), `POL_5_VacantConversion` (konversi bangunan kosong), `POL_6_PriorityQueue` (antrian prioritas rumah tangga rentan), `POL_7_DisputeMediation` (mediasi sengketa sewa), `POL_8_BalancedGongsheng` (paket seimbang).

---

## 5. Neraca Unit Hunian-Bulan Independen, Lantai SE & Hipotesis Terkunci

Pada setiap interaksi `(i, j)` dan setiap skenario, berlaku konservasi integer eksak dalam **unit hunian-bulan** (`int64_t`):
$$\text{units\_offered} = \text{units\_occupied} + \text{units\_sublet} + \text{units\_rejected} + \text{units\_lost} + \text{units\_stored}$$
Setiap komponen dihitung independen (kerusakan/renovasi/pembongkaran → `units_lost`; penolakan kelayakan/izin/kecocokan → `units_rejected`; kapasitas huni langsung → `units_occupied`; pengalihan/sub-sewa → `units_sublet`; cadangan/antrian → `units_stored`).

**Lantai SE & Aturan Anti-Hampa**:
- `GS_SE_FLOOR = 1.0e-6`. Uji replikasi sentinel (`N = 48`) dengan `se < GS_SE_FLOOR`, `|t_stat| > 1000.0`, atau `|cohen_d| > 50.0` ditandai `hampa` ("deterministik oleh konstruksi").

**Hipotesis Tunggal Pra-Run Terkunci & Kontrol Negatif Plasebo (Kriteria C13)**:
1. **C13a (klaim tunggal)**: `POL_4_PermitFastTrack` menurunkan `stored_ratio` (unit tertunda/antrian) dibanding `POL_0` (`diff < -0.005`, `|t| >= 3.0`).
2. **C13b (klaim tunggal)**: `POL_3_RentCap` menurunkan `arrears_idx` (tunggakan sewa sintetis) dibanding `POL_0` (`diff < -0.005`, `|t| >= 3.0`).
3. **C13c (klaim tunggal)**: `POL_5_VacantConversion` menaikkan `occupied_ratio` (`units_occupied / units_offered`) dibanding `POL_0` (`diff > 0.005`, `|t| >= 3.0`).
4. **C13d (kontrol negatif plasebo murni)**: Perbandingan label plasebo A vs B pada `POL_0_NoIntervention` dengan replikat acak independen (`rep_a = 2r+1` vs `rep_b = 2r+2`) memiliki efek ekspektasi nol menurut konstruksi (`|t| < 3.0`, `se >= GS_SE_FLOOR`).

---

## 6. Skema CSV `scenarios_all.csv` (22 Kolom + `_file`)

1. `_scenario` (`sc_00000`..`sc_64799`)
2. `disruption_id` (0..9)
3. `habitability_id` (0..8)
4. `cost_id` (0..4)
5. `capacity_id` (0..3)
6. `contract_id` (0..3)
7. `policy_id` (0..8)
8. `units_offered`
9. `units_occupied`
10. `units_sublet`
11. `units_rejected`
12. `units_lost`
13. `units_stored`
14. `occupied_ratio`
15. `sublet_ratio`
16. `rejection_ratio`
17. `loss_ratio`
18. `stored_ratio`
19. `habitability_reject_ratio`
20. `arrears_idx`
21. `eviction_risk_idx`
22. `housing_gini`

---

## 7. Tahapan `S001`–`S110` & 15 Kriteria `C01`–`C15`

- **Kelompok A (`S001`–`S014`)**: Fondasi, PRNG SplitMix64→xoshiro256++, 220 peran, 680 entitas, 20 ekosistem, selftest.
- **Kelompok B (`S015`–`S028`)**: Kelayakan huni, kerusakan/renovasi, kontrol negatif, neraca integer independen.
- **Kelompok C (`S029`–`S042`)**: Aturan proses 20 ekosistem, metrik khusus, benchmark kontrol, fixture hitung tangan.
- **Kelompok D (`S043`–`S056`)**: Generator `461.720` pasangan berarah, negosiasi sewa/izin, bitmap `uint64`, trace `.csv.gz`.
- **Kelompok E (`S057`–`S070`)**: 9 kebijakan, grid `64.800` skenario, `scenarios_all.csv.gz` & `60` sampel, `ecosystems.csv`, audit kolom konstan.
- **Kelompok F (`S071`–`S084`)**: Replikasi CRN sentinel (`rep` stokastik), uji 3-SE 9 kebijakan, hipotesis tunggal C13a–c & plasebo C13d.
- **Kelompok G (`S085`–`S097`)**: `4.370` SVG valid XML ≤ 15 KB, galeri HTML relatif, determinisme & paritas worker `1/2/4/8`.
- **Kelompok H (`S098`–`S110`)**: Benchmark 3×, kontrol negatif, verifikasi arsip `.gz`/`.tar.gz`, 15 kriteria `C01`–`C15`, `results.json`.
