# SPEC.md — `day011f`: Kintsugi — Federasi Pelestarian Arsip & Warisan Budaya Sintetis (Go)

> **Cakupan Sintetis**: Seluruh lembaga (`ENT_000`–`ENT_849`), objek koleksi, parameter kerusakan/fixity, biaya migrasi, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data operasional maupun analisis warisan budaya dunia nyata, dan tidak menyebut lembaga atau koleksi sungguhan.
> **Asal Nama**: `Kintsugi` (金継ぎ — teknik memperbaiki keramik pecah dengan lak dan emas/perak; tema pemulihan dan pelestarian) dipilih dari `reference.md` lokal.

---

## 1. Skala & Upscale dari `day011e` (Semua ≥ +25%)

- **Entitas**: `850` (`ENT_000`–`ENT_849`, `+25,0%` dari `680`), tepat `34` entitas per ekosistem.
- **Peran Kanonis**: `275` (`RL000`–`RL274`, `25` keluarga × `11` peran, `+25,0%` dari `220`), tiap peran dipakai `3`–`4` entitas (`≥ 3`).
- **Ekosistem Pelestarian**: `25` (`E00`–`E24`, `+25,0%` dari `20`).
- **Horison Waktu**: `525` langkah waktu (`0..524`, `+25,0%` dari `420`).
- **Interaksi All-Pairs Berarah**: `850 × 849 = 721.650` pasangan berarah per skenario (`+56,3%` dari `461.720`). `observed_pairs`, `missing_pairs`, dan `self_pairs` dihitung nyata dari bitmap per-skenario di loop evaluasi.
- **Grid Faktorial**: `10 × 9 × 5 × 4 × 5 × 9 = 81.000` skenario (`sc_00000`–`sc_80999`, `+25,0%` dari `64.800`).
- **Tahapan**: `138` tahap (`S01`–`S138`, `+25,5%` dari `110`).
- **Kriteria A Priori**: `19` kriteria (`C01`–`C19`, `+26,7%` dari `15`).
- **Keluaran RAMPING**: `scenarios_all.csv.gz` (`81.000` baris, `0` kolom konstan), `60` sampel `samples/sc_00000..00059.csv`, `svgs_all.tar.gz` (`≥ 5.463` SVG valid XML ≤ `15 KB`, `24` pertama terlacak), `traces/trace_all_011f.csv.gz`, `results.json` `< 200 KB` (disinkronkan sesudah `verify`), `≥ 87.900` entri manifest logis, dan `≥ 2.350` baris logika Go.

---

## 2. Dua Puluh Lima Ekosistem Pelestarian (`E00`–`E24`)

1. `E00_PAPER_MANUSCRIPT` (**PaperManuscript**): Deacidifikasi, kelembapan naskah kertas, & integritas lembaran (`paper_integrity_idx`, `acid_reject_rate`).
2. `E01_PHOTO_NEGATIVE` (**PhotoNegative**): Peluruhan selulosa asetat/nitrat & stabilitas emulsi dingin (`emulsion_retain_rate`, `vinegar_syndrome_risk`).
3. `E02_FILM_REEL` (**FilmReel**): Penyusutan seluloid, penyambungan rol, & transfer optik (`reel_transfer_yield`, `splice_loss_rate`).
4. `E03_MAGNETIC_TAPE` (**MagneticTape**): *Sticky-shed syndrome*, pemanggangan pita, & pemulihan sinyal (`tape_signal_recovery`, `binder_shed_rate`).
5. `E04_VINYL_SHELLAC` (**VinylShellac**): Kerapuhan shellac, pembersihan alur, & pemindahan akustik (`groove_fidelity_idx`, `warping_reject_rate`).
6. `E05_OPTICAL_DISC` (**OpticalDisc**): Delaminasi lapisan reflektif & *bit-rot* ECC (`ecc_recovery_rate`, `disc_rot_loss`).
7. `E06_BORN_DIGITAL_DOCS` (**BornDigitalDocs**): Normalisasi PDF/A, checksum SHA-256, & keusangan format (`fixity_pass_rate`, `format_drift_rate`).
8. `E07_WEB_ARCHIVE` (**WebArchive**): Validasi WARC, kelengkapan aset tertaut, & replay (`warc_replay_score`, `link_rot_ratio`).
9. `E08_SOURCE_CODE_HERITAGE` (**SourceCodeHeritage**): Rekonstruksi repositori, graf dependensi, & build (`repro_build_rate`, `dep_missing_rate`).
10. `E09_SCIENTIFIC_DATASETS` (**ScientificDatasets**): Skema metadata FAIR, kalibrasi biner, & sitasi (`fair_schema_score`, `bit_corrupt_rate`).
11. `E10_MAPS_ATLASES` (**MapsAtlases**): Penguatan linen peta lipat, georeferensi, & pemindaian (`map_flat_integrity`, `fold_tear_loss`).
12. `E11_ARCH_DRAWINGS` (**ArchitectureDrawings**): Pelestarian cetak biru amonia/kalkir & vektorisasi (`blueprint_contrast_idx`, `trace_tear_rate`).
13. `E12_TEXTILE_ARTIFACTS` (**TextileArtifacts**): Stabilitas serat tekstil, pengendalian cahaya UV, & konsolidasi (`fiber_tensile_retain`, `uv_fade_loss`).
14. `E13_CERAMICS_ARCHAEOLOGY` (**CeramicsArchaeology**): Desalinasi pecahan tembikar, penyambungan Kintsugi, & katalog (`shard_rejoin_rate`, `salt_effloresce_rej`).
15. `E14_ORAL_HISTORIES` (**OralHistories**): Transkripsi multibahasa, pembersihan derau, & persetujuan penutur (`transcript_align_rate`, `consent_hold_rate`).
16. `E15_LANGUAGE_CORPORA` (**LanguageCorpora**): Anotasi UTF-8/IPA, keseimbangan dialek, & lisensi (`corpus_coverage_idx`, `encoding_corrupt_rate`).
17. `E16_NEWSPAPER_MICROFILM` (**NewspaperMicrofilm**): Redoks blemish mikrofilm perak-halida & OCR (`microfilm_ocr_yield`, `blemish_reject_rate`).
18. `E17_PROVENANCE_REGISTRY` (**ProvenanceRegistry**): Rantai kepemilikan tak-terputus & bukti akuisisi (`custody_chain_score`, `gap_reject_rate`).
19. `E18_LEGAL_RECORDS` (**LegalRecords**): Redaksi privasi, masa retensi, & otentikasi segel (`seal_authenticity_idx`, `redaction_hold_rate`).
20. `E19_NATURAL_HISTORY` (**NaturalHistorySpecimens**): Stabilitas spesimen basah/kering & taksonomi (`specimen_preserve_idx`, `pest_damage_loss`).
21. `E20_HERBARIUM_SEEDBANK` (**HerbariumSeedbank**): Viabilitas benih kriogenik/kering & lembar herbarium (`seed_viability_rate`, `moisture_breach_loss`).
22. `E21_SOFTWARE_GAME_PRES` (**SoftwareGamePreservation**): Emulasi perangkat keras lama & bypass media rusak (`emulation_boot_rate`, `rom_checksum_fail`).
23. `E22_SATELLITE_IMAGERY` (**SatelliteImagery**): Kalibrasi radiometrik pita lama & ortorektifikasi (`band_calib_score`, `telemetry_drop_rate`).
24. `E23_MUSIC_SCORES_REC` (**MusicScoresRecordings**): Partitur rapuh, sinkronisasi rekaman, & hak cipta (`score_legibility_idx`, `rights_clearance_hold`).
25. `E24_COMMUNITY_HERITAGE` (**CommunityHeritageItems**): Tata kelola akses komunitas adat/lokal & repatriasi digital (`community_consent_rate`, `access_veto_rate`).

---

## 3. Katalog 275 Peran Kanonis (25 Keluarga × 11 Peran)

`F00` KuratorKoleksi · `F01` KonservatorFisik · `F02` ArsiparisDigital · `F03` AuditorFixity · `F04` PenilaiKerusakan · `F05` SpesialisMigrasiFormat · `F06` PenjagaPenyimpanan · `F07` PengelolaHakAkses · `F08` LogistikSeni & Transit · `F09` KontraktorDeposit · `F10` PendanaPelestarian · `F11` PengujiMediaAnalog · `F12` SpesialisReplikasiGeo · `F13` PencatatProvenance · `F14` KoordinatorKomunitas · `F15` PengelolaEmulasi · `F16` PengendaliIklimMikro · `F17` PengawasBencanaKoleksi · `F18` AnalisRisikoHilang · `F19` PemeliharaPeralatan · `F20` MediatorRepatriasi · `F21` PengukurMutuMetadata · `F22` AuditorNeracaObjek · `F23` PemeriksaKepatuhan · `F24` SertifikasiKonsensusArsip.

---

## 4. Sepuluh Profil Gangguan, Sembilan Rezim Mutu, & Sembilan Kebijakan

- **10 Gangguan (`DIS_0`–`DIS_9`)**: `DIS_0_Nominal`, `DIS_1_BanjirGudang`, `DIS_2_KebakaranLokal`, `DIS_3_PemotonganDana`, `DIS_4_KeusanganFormat`, `DIS_5_SeranganSiber`, `DIS_6_KonflikAkses`, `DIS_7_BencanaIklim`, `DIS_8_KegagalanVendor`, `DIS_9_KrisisStafKombinasi`.
- **9 Rezim Kerusakan/Mutu (`QUAL_0`–`QUAL_8`)**: `QUAL_0_Pristine` .. `QUAL_8_SevereDecay`.
- **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0_NoIntervention`, `POL_1_GeoReplication`, `POL_2_ScheduledMigration`, `POL_3_PeriodicFixityAudit`, `POL_4_RiskPriorityDigitize`, `POL_5_DepositEscrowContract`, `POL_6_CrossInstExchange`, `POL_7_StorageCapCoord`, `POL_8_BalancedKintsugi`.
