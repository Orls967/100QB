# SPEC.md — `day011e`: Nemawashi — Simulasi Koordinasi Konsensus & Penyelarasan Lintas-Sektor (C11)

> **Cakupan Sintetis**: Seluruh entitas (`ENT_000`–`ENT_679`), parameter kapasitas, mutu penyelarasan, biaya koordinasi, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** data operasional maupun analisis dampak dunia nyata.
> **Asal Nama**: `Nemawashi` (根回し — penyelarasan awal dengan pihak terkait sebelum keputusan formal) dipilih dari `reference.md` lokal.

---

## 1. Skala & Upscale dari `day011d` (Semua ≥ +25%)

- **Entitas**: `680` (`ENT_000`–`ENT_679`, `+25,00%` dari `544`), tepat `34` entitas per ekosistem.
- **Peran Kanonis**: `220` (`RL000`–`RL219`, `22` keluarga × `10` peran, `+25,00%` dari `176`). Setiap peran dipakai `3`–`4` entitas (`≥ 3`).
- **Ekosistem**: `20` (`E00`–`E19`, `+25,00%` dari `16`).
- **Horison Waktu**: `420` langkah waktu (`0..419`, `+25,00%` dari `336`).
- **Interaksi All-Pairs Berarah**: `680 × 679 = 461.720` pasangan berarah per skenario (`+56,3%` dari `295.392`), `expected_pairs=461720`, `observed_pairs=461720`, `missing_pairs=0`, `self_pairs=0`.
- **Grid Faktorial**: `10 × 9 × 5 × 4 × 4 × 9 = 64.800` skenario (`sc_00000`–`sc_64799`, `+25,00%` dari `51.840`).
- **Tahapan**: `110` tahap (`S01`–`S110`, `+25,00%` dari `88`).
- **Kriteria A Priori**: `15` kriteria (`C01`–`C15`, `+25,00%` dari `12`).
- **Keluaran RAMPING**: `scenarios_all.csv.gz` (`64.800` baris), `samples/sc_00000.csv`..`sc_00059.csv` (`60` sampel), `svgs_all.tar.gz` (`≥ 4.320` SVG valid XML ≤ 15 KB, `24` pertama terlacak), trace gabungan `.csv.gz`, `results.json` `< 200 KB`, `≥ 70.000` entri manifest logis, dan `≥ 8.750` baris sumber C efektif.

---

## 2. Dua Puluh Ekosistem Koordinasi (`E00`–`E19`)

1. `E00_GRID_DISPATCH` (**GridDispatch**): Penyelarasan beban puncak & cadangan putar jaringan listrik (`peak_align_ratio`, `reserve_margin_bp`).
2. `E01_PORT_BERTH` (**PortBerth**): Koordinasi sandar kapal, derek, & antrean kontainer (`berth_sync_eff`, `turnaround_delay_steps`).
3. `E02_RAIL_CORRIDOR` (**RailCorridor**): Penyelarasan slot lintasan kereta & sinyal blok (`slot_adherence_rate`, `headway_conflict_rate`).
4. `E03_WATER_BASIN` (**WaterBasin**): Alokasi pintu air waduk & irigasi-air baku (`basin_balance_idx`, `spill_deficit_ratio`).
5. `E04_URBAN_TRANSIT` (**UrbanTransit**): Sinkronisasi transfer moda bus-rel & kepadatan (`transfer_sync_rate`, `crowd_overflow_idx`).
6. `E05_COLD_FREIGHT` (**ColdFreight**): Penyelarasan jendela bongkar-muat & dok dingin (`dock_align_ratio`, `dwell_breach_rate`).
7. `E06_HOSPITAL_SURGE` (**HospitalSurge**): Koordinasi rujukan IGD, ICU, & ambulans (`triage_route_eff`, `bed_saturation_idx`).
8. `E07_TELECOM_BACKBONE` (**TelecomBackbone**): Penyelarasan rute ulang serat optik & node (`reroute_align_rate`, `packet_drop_proxy`).
9. `E08_AGRI_COOP` (**AgriCoop**): Sinkronisasi jadwal panen, silo, & armada koperasi (`harvest_sync_rate`, `spoilage_risk_idx`).
10. `E09_FACTORY_SHIFT` (**FactoryShift**): Penyelarasan pergantian shift & lini perakitan (`shift_handoff_eff`, `line_idle_ratio`).
11. `E10_AVIATION_GATE` (**AviationGate**): Koordinasi slot landas, gerbang, & kru darat (`gate_turn_sync`, `ground_hold_steps`).
12. `E11_FIRE_RESCUE` (**FireRescue**): Penyelarasan unit pemadam, hidran, & komando insiden (`dispatch_unity_idx`, `response_lag_steps`).
13. `E12_FIN_CLEARING` (**FinClearing**): Sinkronisasi jendela setelmen likuiditas antarbank (`settlement_sync_rate`, `intraday_stall_idx`).
14. `E13_MUNICIPAL_WASTE` (**MunicipalWaste**): Penyelarasan rute truk, transfer, & TPA (`route_balance_eff`, `overflow_bin_ratio`).
15. `E14_CAMPUS_MICROGRID` (**CampusMicrogrid**): Koordinasi surya, baterai gedung, & HVAC (`microgrid_self_sync`, `curtailment_ratio`).
16. `E15_DISTRICT_HEATING` (**DistrictHeating**): Penyelarasan katup uap, boiler, & blok distrik (`thermal_loop_sync`, `pressure_drop_idx`).
17. `E16_CLOUD_COMPUTE` (**CloudCompute**): Sinkronisasi migrasi VM, patching, & rak (`cluster_align_rate`, `sla_jitter_idx`).
18. `E17_DISASTER_LOGISTICS` (**DisasterLogistics**): Penyelarasan konvoi bantuan & gudang regional (`convoy_sync_score`, `bottleneck_hold_rate`).
19. `E18_CONSTRUCTION_SITE` (**ConstructionSite**): Koordinasi derek menara, beton, & izin jalan (`pour_window_sync`, `site_idle_ratio`).
20. `E19_FESTIVAL_CROWD` (**FestivalCrowd**): Penyelarasan arus gerbang, zona, & evakuasi (`crowd_flow_sync`, `choke_risk_idx`).

---

## 3. Katalog 220 Peran Kanonis (22 Keluarga × 10 Peran)

1. `F00` **SponsorInisiatif** (`RL000`–`RL009`)
2. `F01` **FasilitatorNemawashi** (`RL010`–`RL019`)
3. `F02` **PenilaiDampak** (`RL020`–`RL029`)
4. `F03` **PenjagaKapasitas** (`RL030`–`RL039`)
5. `F04` **MediatorKonflik** (`RL040`–`RL049`)
6. `F05` **PerencanaJadwal** (`RL050`–`RL059`)
7. `F06` **PengelolaKontingensi** (`RL060`–`RL069`)
8. `F07` **PenjaminMutuSLA** (`RL070`–`RL079`)
9. `F08` **KoordinatorLintasSektor** (`RL080`–`RL089`)
10. `F09` **PengendaliAnggaran** (`RL090`–`RL099`)
11. `F10` **OperatorEksekusi** (`RL100`–`RL109`)
12. `F11` **PengawasKepatuhan** (`RL110`–`RL119`)
13. `F12` **AnalisRisikoOperasional** (`RL120`–`RL129`)
14. `F13` **ManajerKomunikasi** (`RL130`–`RL139`)
15. `F14` **PenyelarasLogistik** (`RL140`–`RL149`)
16. `F15` **PenjagaKeamanan** (`RL150`–`RL159`)
17. `F16` **PengukurTelemetri** (`RL160`–`RL169`)
18. `F17` **PengelolaKontrak** (`RL170`–`RL179`)
19. `F18` **PemeliharaanSistem** (`RL180`–`RL189`)
20. `F19` **ArsiparisKeputusan** (`RL190`–`RL199`)
21. `F20` **AuditorKeadilan** (`RL200`–`RL209`)
22. `F21` **SertifikasiKonsensus** (`RL210`–`RL219`)

---

## 4. Rancangan 110 Tahap (`S01`–`S110`) & 15 Kriteria A Priori

- **A (`S01`–`S14`)**: Fondasi, konstanta, PRNG SplitMix64→xoshiro256++, 220 peran, 680 entitas, 20 ekosistem, selftest, audit ID.
- **B (`S15`–`S28`)**: Kategori aliran/komitmen, mutu penyelarasan, degradasi/kontaminasi, kontrol nol-kapasitas & nol-konflik, neraca integer eksak.
- **C (`S29`–`S42`)**: Aturan proses 20 ekosistem, metrik khusus, benchmark kontrol, dan fixture hitung tangan.
- **D (`S43`–`S56`)**: Generator `461.720` pasangan berarah, negosiasi/penolakan, bitmap `uint64`, trace referensi `461.720` baris & sentinel `.csv.gz`.
- **E (`S57`–`S70`)**: 9 kebijakan, grid `64.800` skenario, `scenarios_all.csv` & `samples/sc_00000..00059.csv`, hasil 20 ekosistem, audit kolom konstan.
- **F (`S71`–`S84`)**: 48 sentinel, replikasi CRN berpasangan, CI95 (≥ 3 SE), sensitivitas 6 faktor, konvergensi, Gini.
- **G (`S85`–`S97`)**: ≥ 4.320 SVG valid XML ≤ 15 KB, galeri HTML, audit XML/tautan, determinisme & paritas worker `1/2/4/8`.
- **H (`S98`–`S110`)**: Benchmark, kontrol negatif, audit anti-hampa, verifikasi arsip `.gz`/`.tar.gz`, 15 kriteria, `results.json`, laporan akhir.
