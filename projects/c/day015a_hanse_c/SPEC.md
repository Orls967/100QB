# SPEC.md — `day015a`: Hanse — Federasi Penjadwalan Dermaga dan Jalur Pelayaran Antar-Pelabuhan Sintetis (C11)

> **Cakupan Sintetis**: Seluruh pelabuhan, terminal, kapal, dermaga, alur pelayaran, entitas (`ENT_000`–`ENT_679`), peran (`R000`–`R219`), tarif, waktu tunggu, demurrage, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau nasihat operasi kepelabuhanan dunia nyata, dan tidak menyebut pelabuhan, perusahaan pelayaran, otoritas, atau regulasi sungguhan.
> **Asal Nama**: `Hanse` dipilih dari `reference.md` lokal (belum dipakai proyek mana pun) dan selaras dengan studi kasus federasi penjadwalan dermaga dan jalur pelayaran antar-pelabuhan.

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
| SVG | **≥ 4.370** | Valid XML, ≤ 15.360 byte |
| Entri manifest logis | **≥ 70.313** | Dihitung dari manifest/arsip |
| Baris logika C | **≥ 1.850** | Tanpa tabel bangkitan/komentar |

---

## 2. Dua Puluh Ekosistem Kepelabuhanan & Alur (`E00`–`E19`)

Setiap ekosistem memiliki tepat `34` entitas (`680` total), tingkat prioritas jadwal (`0` Komersial, `1` Campuran, `2` Kritis/Pasang), syarat kedalaman minimum (`draft_req_bp`), laju kehilangan jadwal (`decay_bp`), laju penutupan cuaca/perawatan (`closure_bp`), kapasitas slot dasar (`slot_cap_u`), rasio pengalihan (`divert_bp`), tarif dasar (`tariff_bp`), dan metrik khusus:

1. `E00_ContainerPorts` (Campuran) — Terminal peti kemas utama (`container_crane_bp`).
2. `E01_BulkTerminals` (Komersial) — Terminal curah kering/cair (`bulk_conveyor_bp`).
3. `E02_FerryLines` (Kritis) — Lintas penyeberangan berjadwal tetap (`ferry_ontime_bp`).
4. `E03_FishingHarbors` (Kritis) — Pelabuhan perikanan tangkap & es (`fish_cold_bp`).
5. `E04_CruiseTerminals` (Komersial) — Terminal penumpang wisata terjadwal (`cruise_window_bp`).
6. `E05_RoRoVehicleTerminals` (Campuran) — Terminal kendaraan roll-on/roll-off (`roro_ramp_bp`).
7. `E06_TankerBerths` (Kritis) — Dermaga muatan cair berisiko tinggi (`tanker_safety_bp`).
8. `E07_ShipyardDocks` (Komersial) — Dok galangan perbaikan & perawatan (`shipyard_bay_bp`).
9. `E08_TugAndPilotage` (Kritis) — Armada kapal tunda dan layanan pandu (`tug_dispatch_bp`).
10. `E09_InlandWaterways` (Campuran) — Alur sungai dan kanal pedalaman (`inland_lock_bp`).
11. `E10_RiverBargeLines` (Campuran) — Konvoi tongkang sungai berangkai (`barge_convoy_bp`).
12. `E11_OffshoreSupplyBases` (Kritis) — Pangkalan pasok lepas pantai (`osv_turn_bp`).
13. `E12_IcebreakerRoutes` (Kritis) — Alur beresiko es dan pengawalan (`ice_escort_bp`).
14. `E13_LighterageAnchorages` (Campuran) — Area labuh jangkar dan alih muat (`anchor_bunch_bp`).
15. `E14_CustomsInspectionYards` (Campuran) — Lapangan pemeriksaan kepabeanan (`customs_clear_bp`).
16. `E15_ColdStorageQuays` (Kritis) — Dermaga gudang beku pelabuhan (`cold_quay_bp`).
17. `E16_HinterlandRailLinks` (Campuran) — Simpul kereta api barang pelabuhan (`rail_slot_bp`).
18. `E17_TruckGateComplexes` (Komersial) — Gerbang truk dan pelataran kontainer (`gate_turn_bp`).
19. `E18_BunkeringStations` (Campuran) — Stasiun pengisian bahan bakar kapal (`bunker_flow_bp`).
20. `E19_SmallCraftMarinas` (Komersial) — Marina kapal kecil dan layanan lokal (`marina_moor_bp`).

---

## 3. Katalog 220 Peran Kanonis (`R000`–`R219`, 22 Keluarga × 10)

22 keluarga peran (`F00`–`F21`), masing-masing `10` jenjang (`0`–`9`), dengan ID, nama unik, jobdesk unik, kapasitas otorisasi (`auth_cap_u`), dan bitmask aksi (`ACT_OFFER`, `ACT_BERTH`, `ACT_DIVERT`, `ACT_PILOT`, `ACT_TUG`, `ACT_INSPECT`, `ACT_QUEUE`):
- `F00` PerencanaDermaga · `F01` PanduPelabuhan · `F02` KoordinatorTunda · `F03` OperatorCrane · `F04` PetugasGerbang · `F05` InspekturKapal · `F06` PengaturJangkar · `F07` PengawasAlur · `F08` PenjadwalSlot · `F09` PengelolaBunker · `F10` PetugasBeaCukai · `F11` OperatorTongkang · `F12` KoordinatorRelPelabuhan · `F13` PengelolaPendingin · `F14` PengawasPasangSurut · `F15` PengelolaGalangan · `F16` PenjagaPemecahEs · `F17` PenghitungDemurrage · `F18` PengaturMuatanCurah · `F19` KoordinatorFeri · `F20` PengelolaMarina · `F21` AuditorPelabuhan.

---

## 4. Dimensi Faktorial (`64.800` Skenario)

`10 × 9 × 5 × 4 × 4 × 9 = 64.800` skenario:
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**: `D0_StormSurge`, `D1_DenseFog`, `D2_DockworkerStrike`, `D3_CraneBreakdown`, `D4_SeasonalCargoSurge`, `D5_ChannelSiltation`, `D6_StrictInspection`, `D7_BunkerShortage`, `D8_FairwayIncident`, `D9_CompoundShock`.
- **9 Rezim Kedalaman Alur/Pasang Surut (`TIDE_0`–`TIDE_8`)**: dari `T0_DeepSpringTide` (`depth_bp=9600`, `tide_bp=9400`) hingga `T8_ShallowNeapSilt` (`depth_bp=3000`, `tide_bp=2600`).
- **5 Rezim Biaya/Tarif (`COST_0`–`COST_4`)**: `C0_FreeBerth`, `C1_BaseTariff`, `C2_PeakSurcharge`, `C3_HighDemurrage`, `C4_CrisisTariff`.
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `K0_Tight`, `K1_Standard`, `K2_Expanded`, `K3_Surplus`.
- **4 Aturan Antrean/Prioritas (`PRIO_0`–`PRIO_3`)**: `Q0_FIFO`, `Q1_ShortestBerth`, `Q2_LinerSchedule`, `Q3_CriticalCargo`.
- **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0_NoIntervention`, `POL_1_WindowedSlotReserve`, `POL_2_DynamicCongestionFee`, `POL_3_LinerPriority`, `POL_4_ReservePortDiversion`, `POL_5_ExtraTugPilot`, `POL_6_VirtualArrival`, `POL_7_SharedBerthPool`, `POL_8_BalancedHanse`.

---

## 5. Neraca Independen & Statistik

1. **Neraca slot sandar-jam**: `offered == used + diverted + rejected + lost + queued` (tiap komponen dihitung terpisah, residu `0`).
2. **All-pairs bitmap**: `expected_pairs = 461720`, `observed_pairs == 461720`, `missing_pairs == 0`, `self_pairs == 0`; kontrol lubang mendeteksi `missing_pairs = 1`.
3. **Statistik & Anti-Vacuous**: `se_floor = 1e-6`; status `hampa` jika `se < 1e-6`, `|t| > 1e3`, atau `|d| > 50`; `constant_columns == 0`; `loop_allocs == 0`.
4. **Hipotesis tunggal terkunci (CRN sentinel, N=40 replikat per kebijakan)**:
   - `C13a`: `POL_1_WindowedSlotReserve` menurunkan waktu tunggu rata-rata kapal vs `POL_0` (`diff_wait < 0`, `t <= -3.0`).
   - `C13b`: `POL_6_VirtualArrival` menurunkan rasio bunching jangkar vs `POL_0` (`diff_bunch < 0`, `t <= -3.0`).
   - `C13c`: `POL_2_DynamicCongestionFee` menurunkan puncak panjang antrean vs `POL_0` (`diff_peak < 0`, `t <= -3.0`).
   - `C13d` (Plasebo): pengacakan label kebijakan antar-pasangan CRN menghasilkan selisih nol menurut konstruksi (`|t| < 3.0`).

---

## 6. Lima Belas Kriteria A Priori (`C01`–`C15`)

1. `C01_ExactDimensions`: 680 entitas, 220 peran, 20 ekosistem, 420 langkah, 110 tahap, 64.800 skenario.
2. `C02_RoleCoverage`: 220 peran terpakai `>=3x` dengan jobdesk unik; 1 peran & 1 ekosistem per entitas.
3. `C03_AllPairsBitmap`: tiap skenario `observed_pairs=461720`, `miss=0`, `self=0`; kontrol lubang & sensitivitas lolos.
4. `C04_ReferenceTrace`: trace referensi memuat pasangan unik, event valid, langkah `0..419`.
5. `C05_SlotLedger`: neraca integer independen `offered == used + diverted + rejected + lost + queued` (`unbalanced=0`).
6. `C06_FiniteBounds`: semua metrik finite dan dalam batas (`non_finite=0`, `oob=0`).
7. `C07_HandFixtures`: fixture hitung tangan (kecocokan kapal-dermaga, penolakan alur tertutup, demurrage, aturan 20 ekosistem) lolos.
8. `C08_EcosystemDistinct`: `>=15/20` ekosistem berbeda secara substantif.
9. `C09_DeterminismParity`: 2× full run dan worker `1/2/4/8` menghasilkan hash FNV-1a identik.
10. `C10_OutputVolumes`: `rows >= 64800`, `svgs >= 4370` (valid XML `<= 15360` byte), `manifest >= 70313`.
11. `C11_NoConstantColumns`: `constant_columns == 0` di `scenarios_all.csv`.
12. `C12_AntiVacuous`: `vacuous_flags` kosong atau dijelaskan; `se >= 1e-6`, `|t| <= 1e3`, `|d| <= 50`.
13. `C13_CRNAndHypotheses`: kontras CRN 9 kebijakan (`>= 3 SE`) + `C13a`, `C13b`, `C13c` + plasebo `C13d` dilaporkan jujur.
14. `C14_ArchiveAndSchema`: `merge_scenarios.py verify` dan `bundle_svgs.py verify` berstatus `OK`; `spec_lock_hash` = SHA-256 penuh `SPEC.md`.
15. `C15_ScopePortabilityDocs`: cakupan sintetis, flag C11 `-ffp-contract=off`, paritas `-O0`, `loop_allocs=0`, baris logika `>= 1850`, teori `>= 23`.
