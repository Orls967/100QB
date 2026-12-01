# SPEC.md — `day013b`: Satoyama — Federasi Daya Dukung Wisata dan Kuota Kunjungan Sintetis (C11)

> **Cakupan Sintetis**: Seluruh destinasi (`ENT_0000`–`ENT_1699`), penyedia layanan, kuota kunjungan (orang-jam sintetis), daya dukung, kepadatan, no-show, tarif, izin, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau analisis pariwisata dunia nyata, dan tidak menyebut tempat, merek, atau lembaga sungguhan.
> **Asal Nama**: `Satoyama` (里山 — lanskap pedesaan yang menghubungkan hutan, lahan pertanian, dan kehidupan manusia) dipilih dari `reference.md` lokal karena belum dipakai pada `day001a`–`day013a` dan paling sesuai dengan keseimbangan daya dukung wisata lintas ekosistem.

---

## 1. Skala & Upscale dari `day013a` (Semua ≥ +25%, Margin ≥ 2%)

| Besaran | `day013a` (Dujiangyan aktual) | `13a × 1,25` (ceil) | Target `day013b` | Kenaikan |
|---|---:|---:|---:|---:|
| Entitas | 1.360 | 1.700 | **1.700** (`ENT_0000`–`ENT_1699`) | +25,0% |
| Peran kanonis | 440 | 550 | **550** (`50` keluarga × `11` peran) | +25,0% |
| Ekosistem | 40 | 50 | **50** (`34` entitas per ekosistem) | +25,0% |
| Skenario | 135.000 | 168.750 | **168.750** (`10×15×5×5×5×9`) | +25,0% |
| Pasangan berarah/skenario | 1.848.240 | 2.310.300 | **2.888.300** (`1700 × 1699`) | +56,3% |
| Langkah waktu | 825 | 1.032 | **1.032** (`0..1031`) | +25,1% |
| Tahap | 219 | 274 | **274** (`S001`–`S274`) | +25,1% |
| Kriteria a priori | 30 | 38 | **38** (`C01`–`C38`) | +26,7% |
| SVG | 8.700 | 10.875 | **14.800** (valid XML ≤ 15 KB) | +70,1% |
| Entri manifest logis | 144.022 | 180.028 | **183.914** (target ≥ 180.100, +2,1%) | +27,7% |
| Baris logika C | 4.351 | 5.439 | **≥ 5.665** (target ≥ 5.550, +2,1%) | +30,2% |
| Butir teori dokumen | 48 | 60 | **≥ 62** (target ≥ 60) | +29,2% |

---

## 2. Lima Puluh Ekosistem Destinasi & Layanan (`E00`–`E49`)

Setiap ekosistem memiliki `34` entitas, kelas musiman (`0` Stabil, `1` Musiman Sedang, `2` Musiman Kuat), kelas kategori (`0` Alam/Ekologi, `1` Budaya/Pertanian/Kota, `2` Transportasi/Akomodasi/Layanan), daya dukung dasar, toleransi kepadatan, laju no-show dasar, kapasitas pengalihan (*diversion*), dan metrik khusus:

1. `E00_BeachCoast` · 2. `E01_CoralReefDive` · 3. `E02_MangroveTrail` · 4. `E03_VolcanoTrek` · 5. `E04_MountainPeak` · 6. `E05_Waterfall` · 7. `E06_CaveSystem` · 8. `E07_NationalPark` · 9. `E08_WildlifeSafari` · 10. `E09_BirdSanctuary` · 11. `E10_RiceTerraceTour` · 12. `E11_TeaEstateVisit` · 13. `E12_CoffeeFarmTour` · 14. `E13_HistoricTemple` · 15. `E14_OldTownHeritage` · 16. `E15_MuseumDistrict` · 17. `E16_FestivalGrounds` · 18. `E17_CulinaryStreet` · 19. `E18_NightMarket` · 20. `E19_ShoppingDistrict` · 21. `E20_ThemePark` · 22. `E21_CruisePort` · 23. `E22_FerryHub` · 24. `E23_AirportGateway` · 25. `E24_RailStation` · 26. `E25_BusTerminal` · 27. `E26_HotelCluster` · 28. `E27_HomestayNetwork` · 29. `E28_CampingGrounds` · 30. `E29_EcoLodge` · 31. `E30_SpaWellness` · 32. `E31_SportsArena` · 33. `E32_MarathonRoute` · 34. `E33_CyclingRoute` · 35. `E34_SurfBreak` · 36. `E35_FishingVillage` · 37. `E36_IslandHopping` · 38. `E37_LakeResort` · 39. `E38_HotSprings` · 40. `E39_HighlandCamp` · 41. `E40_VillageCultureStay` · 42. `E41_CraftWorkshop` · 43. `E42_ArtGalleryDistrict` · 44. `E43_ConferenceCentre` · 45. `E44_UniversityTown` · 46. `E45_PilgrimageRoute` · 47. `E46_BorderCrossing` · 48. `E47_TouristInformationNetwork` · 49. `E48_EmergencyMedicalPoints` · 50. `E49_WasteSanitationServices`.

---

## 3. Katalog 550 Peran Kanonis (50 Keluarga × 11 Peran, `R000`–`R549`)

50 keluarga peran (`F00`–`F49`) masing-masing dengan 11 jenjang (`0` Koordinator hingga `10` Auditor), otorisasi kuota `auth_ph`, dan bitmask aksi (`ACT_OFFER`, `ACT_SERVE`, `ACT_DIVERT`, `ACT_FILTER`, `ACT_WAITLIST`, `ACT_BUNDLE`, `ACT_AUDIT`):
`F00` PemanduWisata · `F01` PengelolaLoket · `F02` PenjagaDayaDukung · `F03` OperatorTransportasi · `F04` PenyediaAkomodasi · `F05` PetugasKeselamatan · `F06` PemberiIzinKuota · `F07` PenghubungKomunitas · `F08` PengaturReservasi · `F09` PengendaliKepadatan · `F10` PenilaiMutuPengalaman · `F11` PengelolaPengalihan · `F12` KuratorPaketLintas · `F13` PengawasEkologi · `F14` PemantauTerumbu · `F15` PenjagaJalurGunung · `F16` PengaturArusPelabuhan · `F17` KoordinatorBandara · `F18` PengelolaStasiun · `F19` PengawasAkomodasi · `F20` AnalisMusiman · `F21` PenetapHargaDinamis · `F22` PengelolaLuarMusim · `F23` PenjagaSitusWarisan · `F24` KoordinatorFestival · `F25` PengaturKulinerMalam · `F26` PetugasSanitasiLimbah · `F27` TimMedisDarurat · `F28` PetugasPusatInfo · `F29` PengawasPerbatasan · `F30` PengelolaDesaWisata · `F31` KoordinatorOlahraga · `F32` PenjagaDanauPantai · `F33` PengaturWisataAgro · `F34` PengelolaKonferensi · `F35` PengawasKebisinganWarga · `F36` PengendaliNoShow · `F37` ManajerDaftarTunggu · `F38` PialangSlotWaktu · `F39` InspekturKelaikan · `F40` PencatatKunjungan · `F41` AuditorNeracaKuota · `F42` PenegakBatasHarian · `F43` MediatorKonflikWarga · `F44` PengelolaKapasitasParkir · `F45` PemantauJejakSampah · `F46` KoordinatorBahari · `F47` PengaturZiarah · `F48` PengarsipKontrakKuota · `F49` SertifikatorSatoyama.

---

## 4. Grid Faktorial (`168.750` Skenario) & 9 Kebijakan

`10 × 15 × 5 × 5 × 5 × 9 = 168.750` skenario:
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**: `PeakSeason`, `ExtremeWeather`, `TransportDisruption`, `EcosystemDamage`, `SafetyConfidenceCrisis`, `MassEvent`, `ViralSurge`, `MaintenanceBudgetCut`, `LocalResidentConflict`, `CompoundShock`.
- **15 Rezim Kepadatan/Mutu (`QUAL_00`–`QUAL_14`)**: dari `Q00_SereneLowDensity` hingga `Q14_CriticalOvercrowding`.
- **5 Rezim Harga (`PRC_0`–`PRC_4`)**, **5 Kapasitas (`CAP_0`–`CAP_4`)**, **5 Aturan Kontrak (`CON_0`–`CON_4`)**.
- **9 Kebijakan (`POL_0`–`POL_8`)**:
  - `POL_0_NoIntervention` (kontrol)
  - `POL_1_PermittedDailyQuota` (kuota harian berizin)
  - `POL_2_DynamicPricing` (harga dinamis)
  - `POL_3_TimedEntryReservation` (reservasi berjendela waktu)
  - `POL_4_AlternativeDiversion` (pengalihan ke destinasi alternatif)
  - `POL_5_CrossDestBundle` (tiket paket lintas-destinasi)
  - `POL_6_SeasonalRestriction` (pembatasan musiman)
  - `POL_7_OffSeasonIncentive` (insentif luar-musim)
  - `POL_8_BalancedSatoyama` (paket seimbang)

---

## 5. Neraca Kuota Integer & Hipotesis Terkunci

Konservasi eksak dalam orang-jam sintetis (`int64_t`):
$$\text{quota\_offered} = \text{quota\_served} + \text{quota\_diverted} + \text{quota\_rejected} + \text{quota\_noshow} + \text{quota\_waitlisted}$$

**Hipotesis Pra-Run Terkunci**:
- **C24**: `POL_1_PermittedDailyQuota` menurunkan indeks kepadatan berlebih (`overcrowding_idx`) vs `POL_0` (`diff < 0`, `|t| >= 3.0`).
- **C25**: `POL_4_AlternativeDiversion` menaikkan rasio kunjungan terlayani (`served_ratio`) vs `POL_0` (`diff > 0`, `|t| >= 3.0`).
- **C26**: `POL_7_OffSeasonIncentive` menurunkan rasio puncak/rata-rata musiman (`peak_to_mean_ratio`) pada ekosistem musiman kuat vs `POL_0` (`diff < 0`, `|t| >= 3.0`).
- **C27**: Ekosistem musiman kuat memiliki indeks kepadatan puncak lebih tinggi daripada ekosistem stabil (`|t| >= 3.0`).
- **C35**: Tingkat penolakan pada pasangan lintas-ekosistem lebih tinggi daripada dalam-ekosistem (`|t| >= 3.0`).

---

## 6. Skema CSV `scenarios_all.csv` (22 Kolom)

`_file,disruption_id,quality_id,price_id,capacity_id,contract_id,policy_id,quota_offered,quota_served,quota_diverted,quota_rejected,quota_noshow,quota_waitlisted,served_ratio,diverted_ratio,overcrowding_idx,eco_damage_idx,resident_conflict_idx,experience_quality,service_cost_k,equity_gini,satoyama_resilience`

---

## 7. Rancangan 274 Tahap (`S001`–`S274`) & 38 Kriteria (`C01`–`C38`)

- **A (`S001`–`S034`)**: Fondasi, PRNG, 550 peran, 1.700 entitas, 50 ekosistem, selftest.
- **B (`S035`–`S069`)**: Kepadatan-mutu, no-show, kontrol nol-kapasitas & kepadatan ekstrem, neraca integer.
- **C (`S070`–`S104`)**: Aturan 50 ekosistem, benchmark kontrol, 150 fixture.
- **D (`S105`–`S139`)**: `2.888.300` pasangan berarah, bitmap `uint64`, kontrol lubang, trace `.csv.gz`.
- **E (`S140`–`S174`)**: 9 kebijakan, grid `168.750` skenario, `scenarios_all.csv.gz` & `30` sampel, `ecosystems.csv`, audit kolom konstan.
- **F (`S175`–`S208`)**: CRN sentinel, 3-SE, sensitivitas, hipotesis C24–C27 & C35, Gini.
- **G (`S209`–`S241`)**: `14.800` SVG valid XML ≤ 15 KB, galeri HTML relatif, paritas worker `1/2/4/8`.
- **H (`S242`–`S274`)**: Benchmark 3×, `getrusage` memori puncak ≤ 1 GB, reproduksi parsial `small`, verifikasi arsip, 38 kriteria, `results.json`.
