# SPEC.md — `day014a`: Shakkei — Federasi Lisensi Konten dan Hak Kreatif Sintetis (C11)

> **Cakupan Sintetis**: Seluruh pemilik hak, karya, platform, unit lisensi (`ENT_0000`–`ENT_1359`), peran (`R000`–`R439`), tarif royalti, wilayah, kontrak, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data, analisis pasar, atau nasihat hukum hak cipta dunia nyata, dan tidak menyebut karya, merek, perusahaan, atau lembaga sungguhan.
> **Asal Nama**: `Shakkei` (借景 — teknik taman yang menjadikan pemandangan di luar taman sebagai bagian dari lanskapnya) dipilih dari `reference.md` lokal karena belum dipakai pada `day001a`–`day013e` dan paling sesuai dengan studi kasus peminjaman, klirens, dan integrasi lisensi karya kreatif lintas platform.

---

## 1. Skala Baseline (`day014a` = `day013a`, Tanpa Kenaikan)

Basis angka diambil dari `outputs/day013a/results.json`:

| Besaran | `day013a` (aktual) | Target `day014a` | Catatan |
|---|---:|---:|---|
| Entitas | 1.360 | **1.360** (`ENT_0000`–`ENT_1359`) | Sama (34 entitas/ekosistem) |
| Peran kanonis | 440 | **440** (`40` keluarga × `11` peran) | Sama |
| Ekosistem | 40 | **40** (`E00`–`E39`) | Sama |
| Skenario | 135.000 | **135.000** (`10×12×5×5×5×9`) | Sama |
| Pasangan berarah/skenario | 1.848.240 | **1.848.240** (`1360 × 1359`) | Sama |
| Langkah waktu | 825 | **825** (`0..824`) | Sama |
| Tahap | 219 | **219** (`S001`–`S219`) | Sama |
| Kriteria a priori | 30 | **30** (`C01`–`C30`) | Sama |
| SVG | 8.700 | **≥ 8.700** (valid XML ≤ 15 KB) | Sama |
| Entri manifest logis | 144.022 | **≥ 137.500** | Sama target |
| Baris logika C | 4.351 | **≥ 4.350** (tanpa berkas bangkitan) | Sama target |
| Butir teori dokumen | ≥ 48 | **≥ 47** | Sama target |

---

## 2. Empat Puluh Ekosistem Lisensi Konten (`E00`–`E39`)

Setiap ekosistem memiliki tepat `34` entitas (`1.360` total), tingkat kepadatan hak (`0` Sederhana, `1` Sedang, `2` Padat), cakupan wilayah (`0` Nasional, `1` Regional, `2` Global), syarat kelengkapan metadata dasar (`meta_req_bp`), laju kedaluwarsa dasar (`expiry_bp`), laju kebocoran/pembajakan dasar (`leak_bp`), kapasitas klirens dasar (`clear_cap_u`), rasio sublisensi dasar (`sublic_bp`), tarif royalti dasar (`royalty_bp`), serta metrik khusus:

1. `E00_MusicRecordings` (Padat, Global) — Hak rekaman master musik (`master_sync_clear_bp`).
2. `E01_MusicPublishing` (Padat, Global) — Hak komposisi & penerbitan musik (`mech_perf_split_bp`).
3. `E02_FilmProduction` (Padat, Regional) — Hak produksi & distribusi film (`theatrical_window_bp`).
4. `E03_StreamingCatalog` (Padat, Global) — Katalog streaming multi-wilayah (`svod_catalog_fill_bp`).
5. `E04_TvBroadcast` (Padat, Nasional) — Hak siar televisi terestrial/kabel (`broadcast_slot_bp`).
6. `E05_RadioNetworks` (Sedang, Nasional) — Jaringan radio & penyiaran audio (`radio_blanket_bp`).
7. `E06_BookPublishing` (Sedang, Regional) — Penerbitan buku cetak & digital (`print_ebook_clear_bp`).
8. `E07_NewspaperSyndication` (Sedang, Nasional) — Sindikasi artikel surat kabar (`syndication_turn_bp`).
9. `E08_ComicsManga` (Padat, Regional) — Lisensi komik & serialisasi grafis (`serial_chapter_bp`).
10. `E09_VideoGames` (Padat, Global) — Hak aset & distribusi gim video (`game_engine_clear_bp`).
11. `E10_MobileApps` (Sedang, Global) — Lisensi komponen & konten aplikasi seluler (`app_store_compat_bp`).
12. `E11_StockPhotography` (Sederhana, Global) — Lisensi foto stok komersial (`stock_photo_tag_bp`).
13. `E12_StockVideo` (Sedang, Global) — Lisensi klip video stok resolusi tinggi (`stock_clip_clear_bp`).
14. `E13_FontsDesign` (Sederhana, Global) — Lisensi tipografi & huruf digital (`font_seat_compliance_bp`).
15. `E14_ArchitectureDesignRights` (Sedang, Nasional) — Hak desain arsitektur & cetak biru (`blueprint_scope_bp`).
16. `E15_SoftwareLicensing` (Sedang, Global) — Lisensi perangkat lunak komersial (`sw_entitlement_bp`).
17. `E16_OpenSourceLicensing` (Sederhana, Global) — Kepatuhan lisensi sumber terbuka (`oss_license_compat_bp`).
18. `E17_EducationalContent` (Sederhana, Regional) — Materi ajar & buku teks terkurasi (`edu_curriculum_bp`).
19. `E18_PodcastNetworks` (Sedang, Global) — Jaringan siniar & hak klip audio (`podcast_ad_insert_bp`).
20. `E19_LiveEventRights` (Padat, Nasional) — Hak pertunjukan langsung & rekaman panggung (`live_venue_clear_bp`).
21. `E20_GameModding` (Sedang, Global) — Hak modifikasi gim & aset komunitas (`mod_ugc_deriv_bp`).
22. `E21_AudioSamples` (Padat, Global) — Klirens cuplikan audio & stem (`sample_loop_clear_bp`).
23. `E22_SoundEffects` (Sederhana, Global) — Pustaka efek suara sintetis (`sfx_royalty_free_bp`).
24. `E23_VoiceoverTalent` (Sedang, Regional) — Hak suara pengisi & narasi (`vo_usage_term_bp`).
25. `E24_TranslationRights` (Sedang, Regional) — Hak penerjemahan lintas bahasa (`trans_territory_bp`).
26. `E25_SubtitleDubbing` (Sedang, Regional) — Hak takarir & sulih suara (`sub_dub_sync_bp`).
27. `E26_MerchandiseLicensing` (Padat, Regional) — Lisensi barang dagangan & ritel (`merch_sku_clear_bp`).
28. `E27_CharacterLicensing` (Padat, Global) — Lisensi karakter fiktif & waralaba (`char_canon_guard_bp`).
29. `E28_BrandCollaboration` (Padat, Regional) — Kolaborasi merek & co-branding (`collab_exclusivity_bp`).
30. `E29_SportsMediaRights` (Padat, Nasional) — Hak siar & cuplikan olahraga (`sports_live_window_bp`).
31. `E30_NewsArchives` (Sedang, Nasional) — Lisensi arsip berita historis (`news_clip_prov_bp`).
32. `E31_AcademicPublishing` (Sederhana, Global) — Penerbitan ilmiah & repositori terbuka (`acad_preprint_bp`).
33. `E32_GeodataMaps` (Sedang, Regional) — Lisensi peta vektor & geodata (`geodata_tile_bp`).
34. `E33_DatasetLicensing` (Sedang, Global) — Lisensi kumpulan data terstruktur (`dataset_prov_bp`).
35. `E34_ModelTrainingData` (Padat, Global) — Lisensi korpus latih model sintetis (`train_optout_clear_bp`).
36. `E35_UserGeneratedContent` (Sedang, Global) — Konten buatan pengguna & klaim pendapatan (`ugc_revshare_bp`).
37. `E36_PublicDomainRestoration` (Sederhana, Global) — Restorasi domain publik & metadata bersih (`pd_clean_meta_bp`).
38. `E37_MuseumImaging` (Sederhana, Nasional) — Citra koleksi museum & resolusi arsip (`museum_noncomm_bp`).
39. `E38_EducationalVideo` (Sederhana, Regional) — Video pembelajaran & kursus daring (`eduvid_inst_bp`).
40. `E39_AdvertisingCreative` (Padat, Regional) — Aset kreatif iklan & kampanye berjangka (`ad_buyout_term_bp`).

---

## 3. Katalog 440 Peran Kanonis (`R000`–`R439`, 40 Keluarga × 11)

40 keluarga peran (`F00`–`F39`), masing-masing `11` jenjang (`0` Koordinator Utama s.d. `10` Auditor Kepatuhan), dengan ID, nama unik, jobdesk unik, kapasitas otorisasi (`auth_cap_u`), dan bitmask aksi (`ACT_OFFER`, `ACT_CLEAR`, `ACT_SUBLIC`, `ACT_AUDIT_META`, `ACT_COLLECT`, `ACT_MEDIATE`, `ACT_ENFORCE`):
- `F00` PemilikHakMaster · `F01` PenerbitMusik · `F02` AgenKlirens · `F03` KuratorKatalog · `F04` PengelolaMetadata · `F05` AuditorRoyalti · `F06` MediatorSengketa · `F07` PengawasWilayah · `F08` PenilaiLisensi · `F09` PengelolaSublisensi · `F10` PenjagaMasaBerlaku · `F11` AnalisPembajakan · `F12` NegosiatorKontrak · `F13` PencatatRegistri · `F14` PengaturKolektif · `F15` PengawasSync · `F16` PengelolaSampel · `F17` KoordinatorTerjemahan · `F18` PengawasDubbing · `F19` PengelolaMerchandise · `F20` PenjagaKarakter · `F21` ManajerKolaborasi · `F22` PengaturHakSiar · `F23` KuratorArsipBerita · `F24` PengelolaJurnal · `F25` PenjagaGeodata · `F26` KuratorDataset · `F27` PengawasDataLatih · `F28` ModeratorUGC · `F29` RestorerDomainPublik · `F30` PengelolaCitraMuseum · `F31` KuratorEdukasi · `F32` PengaturHakIklan · `F33` PengawasHakModding · `F34` KoordinatorSuara · `F35` PengelolaFont · `F36` PenilaiDesainArsitektur · `F37` AuditorKepatuhanOSS · `F38` PengelolaHakAcara · `F39` SertifikatorKejelasanHak.

---

## 4. Dimensi Faktorial (`135.000` Skenario)

`10 × 12 × 5 × 5 × 5 × 9 = 135.000` skenario:
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**:
  `D0_BaselineCalm`, `D1_PiracySurge`, `D2_MajorRightsDispute`, `D3_CopyrightRegShift`, `D4_PlatformOutage`, `D5_CreatorStrike`, `D6_StreamingDemandSpike`, `D7_RegistryFailure`, `D8_FundingCrisis`, `D9_PriceWarCompound`.
- **12 Rezim Mutu Hak/Metadata (`QUAL_0`–`QUAL_11`)**:
  Dari `Q00_VerifiedISRC_Clear` (`completeness=9800 bp`, `clarity=9600 bp`) hingga `Q11_OrphanedCorruptMeta` (`completeness=1800 bp`, `clarity=1500 bp`).
- **5 Rezim Biaya/Harga (`COST_0`–`COST_4`)**:
  `C0_ZeroFee`, `C1_LowFlatFee`, `C2_BalancedRoyalty`, `C3_HighTransactionCost`, `C4_SteepEscalatingFee`.
- **5 Kapasitas Klirens (`CAP_0`–`CAP_4`)**:
  `45%`, `65%`, `85%`, `100%`, `120%`.
- **5 Aturan Kontrak (`CON_0`–`CON_4`)**:
  `K0_OpenStandard`, `K1_FixedTerm`, `K2_TerritoryLocked`, `K3_ProportionalRoyalty`, `K4_StrictExclusive`.
- **9 Kebijakan (`POL_0`–`POL_8`)**:
  `POL_0_NoIntervention` (kontrol), `POL_1_CollectiveLicensing`, `POL_2_AutoClearance`, `POL_3_MandatoryRegistry`, `POL_4_FairRoyaltySplit`, `POL_5_CrossTerritoryLicense`, `POL_6_LimitedTerm`, `POL_7_DisputeMediation`, `POL_8_BalancedShakkei`.

---

## 5. Neraca Unit Lisensi Independen, Lantai SE & Hipotesis Terkunci

Pada setiap interaksi `(i, j)` dan setiap skenario, berlaku konservasi integer eksak dalam **unit lisensi** (hak-pakai-bulan sintetis, `int64_t`):
$$\text{units\_offered} = \text{units\_licensed} + \text{units\_sublicensed} + \text{units\_rejected} + \text{units\_lost} + \text{units\_queued}$$
Setiap komponen dihitung independen (kedaluwarsa & kebocoran → `units_lost`; konflik hak & ketidakcocokan wilayah/izin → `units_rejected`; kapasitas klirens langsung → `units_licensed`; kapasitas sublisensi → `units_sublicensed`; sisa antrian klirens → `units_queued`), lalu diaudit oleh `sh_ledger_is_balanced`.

**Lantai SE & Aturan Anti-Hampa**:
- `SH_SE_FLOOR = 1.0e-6`. Setiap uji replikasi sentinel (`N = 48`, dengan `rep` masuk ke derau stokastik pasangan) yang memiliki `se < SH_SE_FLOOR`, atau `|t_stat| > 1000.0`, atau `|cohen_d| > 50.0` wajib ditandai `hampa` ("deterministik oleh konstruksi").

**Hipotesis Pra-Run Terkunci (dengan *Falsifier*)**:
1. **C25a**: `POL_2_AutoClearance` menurunkan `queued_ratio` dibanding `POL_0_NoIntervention` (`diff < -0.005`, `|t| >= 3.0`). *Falsifier*: `diff >= -0.005` atau `|t| < 3.0`.
2. **C25b**: `POL_3_MandatoryRegistry` menurunkan `rights_conflict_reject_ratio` dibanding `POL_0_NoIntervention` (`diff < -0.005`, `|t| >= 3.0`). *Falsifier*: `diff >= -0.005` atau `|t| < 3.0`.
3. **C25c**: `POL_5_CrossTerritoryLicense` menaikkan `licensed_ratio` (`diff > 0.005`, `|t| >= 3.0`) DAN menaikkan `dispute_idx` (`diff > 0.002`, `|t| >= 3.0`) dibanding `POL_0_NoIntervention`. *Falsifier*: salah satu arah gagal atau tidak signifikan.
4. **C25d (Kontrol Negatif)**: Pada rezim tanpa gangguan (`DIS_0_BaselineCalm`), `POL_7_DisputeMediation` **tidak** menurunkan `dispute_idx` secara signifikan (`|t| < 3.0` atau `diff >= -0.002`). *Falsifier*: jika menurunkan signifikan (`diff < -0.002` dan `|t| >= 3.0`).
5. **C26 (Gradien Struktur)**: Ekosistem berhak-padat (`E01_MusicPublishing`, `E27_CharacterLicensing`) vs berhak-sederhana (`E16_OpenSourceLicensing`, `E36_PublicDomainRestoration`) menunjukkan perbedaan tingkat penolakan konflik hak `|t| >= 3.0`.

---

## 6. Skema CSV `scenarios_all.csv` (25 Kolom)

1. `_scenario` (`sc_00000`..`sc_134999`)
2. `disruption_id` (0..9)
3. `quality_id` (0..11)
4. `cost_id` (0..4)
5. `capacity_id` (0..4)
6. `contract_id` (0..4)
7. `policy_id` (0..8)
8. `units_offered`
9. `units_licensed`
10. `units_sublicensed`
11. `units_rejected`
12. `units_lost`
13. `units_queued`
14. `licensed_ratio`
15. `sublicense_ratio`
16. `rejection_ratio`
17. `loss_ratio`
18. `queued_ratio`
19. `rights_conflict_reject_ratio`
20. `royalty_leakage_idx`
21. `dispute_idx`
22. `owner_platform_conflict_idx`
23. `transaction_cost_k`
24. `royalty_gini`
25. `federation_health_score`

---

## 7. Tahapan `S001`–`S219` & 30 Kriteria `C01`–`C30`

- **Kelompok A (`S001`–`S027`)**: Fondasi, konstanta, PRNG SplitMix64→xoshiro256++, 440 peran, 1.360 entitas, 40 ekosistem, selftest.
- **Kelompok B (`S028`–`S055`)**: Mutu metadata & kejelasan hak, kedaluwarsa & kebocoran, kontrol negatif, neraca integer independen.
- **Kelompok C (`S056`–`S083`)**: Aturan proses 40 ekosistem, metrik khusus, benchmark kontrol, fixture hitung tangan.
- **Kelompok D (`S084`–`S111`)**: Generator `1.848.240` pasangan berarah, negosiasi wilayah/kontrak/royalti & penolakan, bitmap `uint64`, trace `.csv.gz`.
- **Kelompok E (`S112`–`S139`)**: 9 kebijakan, grid `135.000` skenario, `scenarios_all.csv.gz` & `60` sampel, `ecosystems.csv`, audit kolom konstan.
- **Kelompok F (`S140`–`S166`)**: Replikasi CRN sentinel (`rep` stokastik), uji 3-SE 9 kebijakan, sensitivitas mutu hak, hipotesis C25a–d & C26.
- **Kelompok G (`S167`–`S193`)**: `8.700` SVG valid XML ≤ 15 KB, galeri HTML relatif, determinisme & paritas worker `1/2/4/8`.
- **Kelompok H (`S194`–`S219`)**: Benchmark 3×, kontrol negatif, audit anti-hampa, verifikasi arsip `.gz`/`.tar.gz`, 30 kriteria `C01`–`C30`, `results.json`.
