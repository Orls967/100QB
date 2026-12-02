# SPEC.md — `day014b`: Xietong — Federasi Alokasi Spektrum Frekuensi dan Kanal Komunikasi Sintetis (C11)

> **Cakupan Sintetis**: Seluruh operator, kanal, menara, unit kanal-waktu (`ENT_000`–`ENT_679`), peran (`R000`–`R219`), daya pancar, kebersihan sinyal, kontrak, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data atau nasihat regulasi telekomunikasi dunia nyata, dan tidak menyebut operator, regulator, merek, atau pita frekuensi sungguhan.
> **Asal Nama**: `Xietong` (协同 — kerja sama yang terkoordinasi) dipilih dari `reference.md` lokal karena belum dipakai pada `day001a`–`day014a` dan paling sesuai dengan studi kasus koordinasi berbagi spektrum dan penjatahan kanal antar-operator radio.

---

## 1. Skala Baseline (`day014b` = `day011e`, Tanpa Kenaikan)

Basis angka diambil dari `outputs/day011e/results.json`:

| Besaran | `day011e` (aktual) | Target `day014b` | Catatan |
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

## 2. Dua Puluh Ekosistem Spektrum & Kanal (`E00`–`E19`)

Setiap ekosistem memiliki tepat `34` entitas (`680` total), prioritas layanan (`0` Standar, `1` Penting, `2` Kritis/Darurat), syarat kebersihan sinyal SIR minimum (`sir_req_bp`), laju kehilangan guard-band (`guard_bp`), laju pelemahan/derau (`atten_bp`), kapasitas pita dasar (`band_cap_u`), rasio berbagi spektrum (`share_bp`), biaya koordinasi dasar (`coord_bp`), dan metrik khusus:

1. `E00_CellularUrban` (Prioritas 1) — Seluler perkotaan padat; trafik tinggi & interferensi kanal berdekatan (`urban_cell_reuse_bp`).
2. `E01_CellularRural` (Prioritas 1) — Seluler pedesaan jangkauan luas; pelemahan jarak tinggi (`rural_reach_bp`).
3. `E02_FixedWirelessAccess` (Prioritas 0) — Akses nirkabel tetap; kanal terarah (`fwa_link_avail_bp`).
4. `E03_BroadcastRadio` (Prioritas 0) — Penyiaran radio terestrial; proteksi guard-band ketat (`bcast_audio_snr_bp`).
5. `E04_BroadcastTv` (Prioritas 0) — Penyiaran televisi pita lebar; sensitif harmonisa (`tv_mux_fill_bp`).
6. `E05_PublicSafetyRadio` (Prioritas 2) — Radio keselamatan publik; prioritas darurat tinggi (`ps_preempt_bp`).
7. `E06_AviationComms` (Prioritas 2) — Komunikasi navigasi udara; ambang SIR sangat ketat (`avia_clean_ch_bp`).
8. `E07_MaritimeComms` (Prioritas 2) — Komunikasi maritim pesisir/lepas pantai (`maritime_distress_bp`).
9. `E08_RailwaySignaling` (Prioritas 2) — Persinyalan kereta api; keandalan latensi & bebas-interferensi (`rail_signal_lock_bp`).
10. `E09_UtilityTelemetry` (Prioritas 1) — Telemetri utilitas jaringan; kanal sempit terjadwal (`util_poll_bp`).
11. `E10_IoTLowPower` (Prioritas 0) — Jaringan IoT daya rendah; toleran derau sedang (`iot_duty_cycle_bp`).
12. `E11_SatelliteUplink` (Prioritas 1) — Tautan naik satelit; batas daya pancar ketat (`sat_up_eirp_bp`).
13. `E12_SatelliteDownlink` (Prioritas 1) — Tautan turun satelit; rentan derau atmosfer/surya (`sat_down_cnr_bp`).
14. `E13_MicrowaveBackhaul` (Prioritas 1) — Backhaul gelombang mikro titik-ke-titik (`mw_fade_margin_bp`).
15. `E14_WifiUnlicensed` (Prioritas 0) — Pita bebas izin padat; berbagi dinamis tinggi (`wifi_cca_share_bp`).
16. `E15_IndustrialPrivateNetworks` (Prioritas 1) — Jaringan privat industri terisolasi (`ind_slice_iso_bp`).
17. `E16_EmergencyRelief` (Prioritas 2) — Jaringan tanggap darurat bergerak (`relief_rapid_alloc_bp`).
18. `E17_CommunityRadio` (Prioritas 0) — Radio komunitas berdaya rendah (`comm_local_air_bp`).
19. `E18_AmateurRadio` (Prioritas 0) — Pita amatir eksperimental & berbagi sukarela (`amateur_band_plan_bp`).
20. `E19_ScientificSensing` (Prioritas 2) — Penginderaan pasif ilmiah; sensitivitas lantai derau ekstrem (`sci_quiet_zone_bp`).

---

## 3. Katalog 220 Peran Kanonis (`R000`–`R219`, 22 Keluarga × 10)

22 keluarga peran (`F00`–`F21`), masing-masing `10` jenjang (`0` Koordinator Utama s.d. `9` Auditor Spektrum), dengan ID, nama unik, jobdesk unik, kapasitas otorisasi (`auth_cap_u`), dan bitmask aksi (`ACT_OFFER`, `ACT_USE`, `ACT_SHARE`, `ACT_GUARD`, `ACT_AUDIT_SIR`, `ACT_PREEMPT`, `ACT_MEDIATE`):
- `F00` KoordinatorFrekuensi · `F01` OperatorMenara · `F02` AuditorInterferensi · `F03` PemberiIzin · `F04` PengelolaCadangan · `F05` PemantauSpektrum · `F06` PenilaiDayaPancar · `F07` PengaturGuardBand · `F08` PialangKanal · `F09` MediatorSengketa · `F10` PengawasDarurat · `F11` PengelolaBackhaul · `F12` KoordinatorSatelit · `F13` PenjagaTelemetri · `F14` PengaturSiaran · `F15` AnalisDerauSurya · `F16` KuratorPitaBebas · `F17` PengawasSinyalKereta · `F18` KoordinatorMaritim · `F19` PengaturNavigasiUdara · `F20` PenilaiKapasitasPita · `F21` SertifikatorKebersihan.

---

## 4. Dimensi Faktorial (`64.800` Skenario)

`10 × 9 × 5 × 4 × 4 × 9 = 64.800` skenario:
- **10 Profil Gangguan (`DIS_0`–`DIS_9`)**:
  `D0_BaselineCalm`, `D1_SolarStormNoise`, `D2_TrafficSurge`, `D3_TowerFailure`, `D4_LocalJammer`, `D5_NaturalDisaster`, `D6_RegulatoryShift`, `D7_PowerBlackout`, `D8_HarmonicSpill`, `D9_MassLeaseCompound`.
- **9 Rezim Kebersihan Sinyal/Interferensi (`SIG_0`–`SIG_8`)**:
  Dari `S0_UltraCleanSIR` (`sir_bp=9600`, `noise_bp=400`) hingga `S8_SevereInterference` (`sir_bp=2400`, `noise_bp=4200`).
- **5 Rezim Biaya/Harga (`COST_0`–`COST_4`)**:
  `C0_ZeroFee`, `C1_LowCoordFee`, `C2_BalancedLease`, `C3_HighAuctionCost`, `C4_SteepCongestionFee`.
- **4 Kapasitas Pita/Menara (`CAP_0`–`CAP_3`)**:
  `50%`, `75%`, `100%`, `125%`.
- **4 Aturan Kontrak/Izin (`CON_0`–`CON_3`)**:
  `K0_OpenSharing`, `K1_FixedSlot`, `K2_ExclusiveBand`, `K3_StrictPriority`.
- **9 Kebijakan (`POL_0`–`POL_8`)**:
  `POL_0_NoIntervention` (kontrol), `POL_1_ChannelAuction` (lelang kanal), `POL_2_DynamicSpectrumShare` (berbagi spektrum dinamis), `POL_3_TxPowerCap` (batas daya pancar), `POL_4_MandatoryGuardBand` (guard-band wajib), `POL_5_EmergencyPriority` (prioritas layanan darurat), `POL_6_CollectiveLicense` (lisensi bersama/kolektif), `POL_7_CentralFreqCoord` (koordinasi frekuensi terpusat), `POL_8_BalancedXietong` (paket seimbang).

---

## 5. Neraca Unit Kanal-Waktu Independen, Lantai SE & Hipotesis Terkunci

Pada setiap interaksi `(i, j)` dan setiap skenario, berlaku konservasi integer eksak dalam **unit kanal-waktu** (slot frekuensi-jam sintetis, `int64_t`):
$$\text{units\_offered} = \text{units\_used} + \text{units\_shared} + \text{units\_rejected} + \text{units\_lost} + \text{units\_stored}$$
Setiap komponen dihitung independen (guard-band & pelemahan/derau → `units_lost`; interferensi & konflik izin → `units_rejected`; kapasitas pita primer → `units_used`; berbagi dinamis → `units_shared`; cadangan/antrian kapasitas → `units_stored`).

**Lantai SE & Aturan Anti-Hampa**:
- `XT_SE_FLOOR = 1.0e-6`. Setiap uji replikasi sentinel (`N = 48`, dengan `rep_id` masuk ke derau pasangan) yang memiliki `se < XT_SE_FLOOR`, atau `|t_stat| > 1000.0`, atau `|cohen_d| > 50.0` ditandai `hampa` ("deterministik oleh konstruksi").

**Hipotesis Pra-Run Terkunci (Kriteria C13, dengan *Falsifier*)**:
1. **C13a**: `POL_7_CentralFreqCoord` menurunkan `interference_reject_ratio` dibanding `POL_0` (`diff < -0.005`, `|t| >= 3.0`).
2. **C13b**: `POL_4_MandatoryGuardBand` menurunkan `interference_idx` (`diff < -0.005`, `|t| >= 3.0`) DAN menurunkan `used_ratio` (`diff < -0.002`, `|t| >= 3.0`) dibanding `POL_0`.
3. **C13c**: `POL_2_DynamicSpectrumShare` menaikkan `effective_util_ratio` (`diff > 0.005`, `|t| >= 3.0`) DAN menaikkan `dispute_idx` (`diff > 0.002`, `|t| >= 3.0`) dibanding `POL_0`.
4. **C13d (Kontrol Negatif)**: Pada rezim tenang (`D0_BaselineCalm`), `POL_5_EmergencyPriority` **tidak** mengubah `used_ratio` secara signifikan (`|t| < 3.0` atau `|diff| < 0.002`).

---

## 6. Skema CSV `scenarios_all.csv` (22 Kolom)

1. `_scenario` (`sc_00000`..`sc_64799`)
2. `disruption_id` (0..9)
3. `signal_id` (0..8)
4. `cost_id` (0..4)
5. `capacity_id` (0..3)
6. `contract_id` (0..3)
7. `policy_id` (0..8)
8. `units_offered`
9. `units_used`
10. `units_shared`
11. `units_rejected`
12. `units_lost`
13. `units_stored`
14. `used_ratio`
15. `shared_ratio`
16. `rejection_ratio`
17. `loss_ratio`
18. `stored_ratio`
19. `interference_reject_ratio`
20. `interference_idx`
21. `dispute_idx`
22. `spectrum_gini`

---

## 7. Tahapan `S001`–`S110` & 15 Kriteria `C01`–`C15`

- **Kelompok A (`S001`–`S014`)**: Fondasi, PRNG SplitMix64→xoshiro256++, 220 peran, 680 entitas, 20 ekosistem, selftest.
- **Kelompok B (`S015`–`S028`)**: Kebersihan sinyal SIR, guard-band & pelemahan, kontrol negatif, neraca integer independen.
- **Kelompok C (`S029`–`S042`)**: Aturan proses 20 ekosistem, metrik khusus, benchmark kontrol, fixture hitung tangan.
- **Kelompok D (`S043`–`S056`)**: Generator `461.720` pasangan berarah, negosiasi izin/kanal, bitmap `uint64`, trace `.csv.gz`.
- **Kelompok E (`S057`–`S070`)**: 9 kebijakan, grid `64.800` skenario, `scenarios_all.csv.gz` & `60` sampel, `ecosystems.csv`, audit kolom konstan.
- **Kelompok F (`S071`–`S084`)**: Replikasi CRN sentinel (`rep` stokastik), uji 3-SE 9 kebijakan, hipotesis C13a–d.
- **Kelompok G (`S085`–`S097`)**: `4.370` SVG valid XML ≤ 15 KB, galeri HTML relatif, determinisme & paritas worker `1/2/4/8`.
- **Kelompok H (`S098`–`S110`)**: Benchmark 3×, kontrol negatif, verifikasi arsip `.gz`/`.tar.gz`, 15 kriteria `C01`–`C15`, `results.json`.
