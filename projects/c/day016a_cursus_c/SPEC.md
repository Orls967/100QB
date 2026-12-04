# SPEC.md — `day016a`: Cursus — Simulasi Federasi Pos dan Kurir Jarak Terakhir Sintetis (C11, Konsep `S07`)

> **Cakupan Sintetis**: Seluruh paket, hub, ruas rute, jadwal relai, titik serah, loker, waktu tempuh, antrean, entitas (`ENT_0000`–`ENT_1019`), peran (`R000`–`R329`), benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis** (**ASUMSI model sintetis**). Proyek ini **bukan** model layanan pos atau kurir nyata, **tidak** menggunakan lokasi, peta, atau data operasional dunia nyata, dan semua satuan waktu, jarak, kapasitas, serta jadwal adalah satuan simulasi buatan.
> **Nama Proyek**: `Cursus` sesuai pasangan konsep `S07` pada `reference.md` lokal.

---

## 1. Skala Terkunci (`11e15`)

| Besaran | Nilai Terkunci | Catatan |
|---|---:|---|
| Entitas | **1.020** (`ENT_0000`–`ENT_1019`) | `34` entitas per ekosistem |
| Peran kanonis | **330** (`R000`–`R329`) | `22` keluarga × `15` peran, tiap peran ≥ `3` entitas |
| Ekosistem | **30** (`E00`–`E29`) | `4` awal terkunci `S07` + `26` komponen model sintetis |
| Skenario faktorial | **97.200** (`10×9×5×4×6×9`) | Grid faktorial penuh |
| Pasangan berarah/skenario | **1.039.380** (`1.020 × 1.019`) | Evaluasi seluruh pasangan dengan bitmap |
| Langkah waktu | **630** (`0..629`) | Kedatangan paket berkorelasi & musiman |
| Tahap | **165** (`S001`–`S165`) | Tiap tahap menghasilkan artefak manifest |
| Kriteria a priori | **15** (`C01`–`C15`) | Dikunci sebelum full run |
| SVG | **≥ 6.555** | ≥ `6` jenis grafik, masing-masing ≤ `15.360` byte |
| Entri manifest logis | **≥ 105.470** | Dihitung dari manifest tahap, sampel, SVG, & trace |
| Baris logika C | **≥ 2.775** | Dilaporkan terpisah dari total baris C |

---

## 2. Topologi Hub-Spoke Berarah, Mekanisme Relai & Tiga Puluh Ekosistem (`E00`–`E29`)

- **Satuan Simulasi (ASUMSI model sintetis)**: `1` paket = `1` paket sintetis; `1` langkah waktu = `1.0` jam simulasi (`jam sim`); jarak graf `dist_su` memakai satuan sintetis (`su ∈ [6, 96]`).
- **Topologi Hierarkis Hub-Spoke Berarah (ASUMSI model sintetis)**:
  - Setiap entitas memiliki peran pada salah satu dari `4` tingkat alur berarah berdasarkan keluarga perannya (`F00`–`F21`):
    1. `STAGE_ORIGIN_INTAKE` (`F00`–`F05`, `278` entitas): titik terima asal / loket pengiriman awal.
    2. `STAGE_CONSOLIDATION_HUB` (`F06`–`F10`, `232` entitas): hub konsolidasi regional.
    3. `STAGE_RELAY_NODE` (`F11`–`F15`, `232` entitas): titik relai & transfer antar-ruas.
    4. `STAGE_HANDOFF_DELIVERY` (`F16`–`F21`, `278` entitas): titik serah akhir, rute kurir akhir, & loker paket.
  - Setiap entitas terpetakan ke klaster sintetis `cluster ∈ {C00..C11}` (`C08..C11` = klaster rural/antar-pulau berjarak jauh) dan hub induk `hub ∈ {H0..H5}`.
  - Transisi berarah yang sah mengikuti hierarki hub-spoke: `ORIGIN -> CONSOLIDATION`, `CONSOLIDATION -> RELAY`, `RELAY -> HANDOFF`, `CONSOLIDATION -> HANDOFF` (spoke langsung dalam hub sama), atau `ORIGIN -> RELAY` (ekspres jarak dekat pada hub sama).
  - **Mekanisme Relai & Titik Serah Diskret**:
    - Paket yang tiba di hub/titik relai sebelum waktu keberangkatan jadwal berikutnya (`t_arr <= t_dep`) naik ke relai tersebut (`relay_wait = t_dep - t_arr`).
    - Jika `t_arr > t_dep` atau kapasitas ruas/titik serah penuh, paket mengalami *missed handoff* (`missed_handoff`), menunggu siklus keberangkatan berikutnya (`+ T_rel`), dan menambah waktu antrean hub.
    - Total waktu pengiriman = waktu perjalanan ruas + waktu antrean hub + waktu layanan titik serah + waktu tunggu jadwal relai.
  - **Evaluasi Semua-Pasangan (`1.039.380` pasangan berarah per skenario)**: setiap pasangan `(u, v)` (`u != v`) dievaluasi di loop dan dicatat gerbangnya: `wrong_stage`, `no_route`, `capacity_full`, `missed_handoff`, atau `candidate_routed`.
- **Empat Ekosistem Awal Terkunci (`S07`)**:
  1. `E00_UrbanHubs` · 2. `E01_RuralRoutes` · 3. `E02_IslandLinks` · 4. `E03_ParcelLockers`.
- **Dua Puluh Enam Kategori Tambahan (`ASUMSI model sintetis`, komponen simulasi untuk konsolidasi, relai, kapasitas, titik serah, dan audit)**:
  5. `E04_MetroSortCenters` · 6. `E05_SuburbanSpokes` · 7. `E06_RegionalDepots` · 8. `E07_RelayStations` · 9. `E08_NightLinehaul` · 10. `E09_CoastalFerries` · 11. `E10_HighlandCouriers` · 12. `E11_CrossDockBays` · 13. `E12_DropOffCounters` · 14. `E13_SmartLockers` · 15. `E14_BulkConsolidators` · 16. `E15_ExpressRelays` · 17. `E16_OverflowBuffers` · 18. `E17_LastMileVans` · 19. `E18_BikeMessengers` · 20. `E19_PostalBoxes` · 21. `E20_TransitCorridors` · 22. `E21_ScheduleBoards` · 23. `E22_BackupSpokes` · 24. `E23_HandoffScanners` · 25. `E24_PriorityChutes` · 26. `E25_SurgeSortLines` · 27. `E26_RemoteAirstrips` · 28. `E27_VillageAgents` · 29. `E28_ReturnLockers` · 30. `E29_LedgerCheckpoints`.

---

## 3. Distribusi Parameter Sintetis & Proses Kedatangan Paket

Semua bentuk dan nilai parameter berikut adalah **ASUMSI model sintetis** (bukan data empiris atau literatur dunia nyata):

| Ekosistem | Parameter Sintetis | Bentuk Distribusi Model | Parameter Terkunci |
|---|---|---|---|
| `E00_UrbanHubs` | Batch kedatangan paket per langkah | **Poisson** ($\lambda$) | $\lambda = 6.50$ paket/langkah |
| `E01_RuralRoutes` | Durasi perjalanan ruas | **Lognormal** ($\mu_{\log}, \sigma_{\log}$) | $\mu_{\log} = 1.45,\ \sigma_{\log} = 0.38$ jam sim |
| `E02_IslandLinks` | Waktu keberangkatan relai | **Diskret** terjadwal | $\{2.0, 4.0, 6.0, 9.0\}$ jam sim, $p = \{0.25, 0.35, 0.25, 0.15\}$ |
| `E03_ParcelLockers` | Fraksi hunian & waktu pengambilan | **Beta** ($\alpha, \beta$) & **Diskret** | Hunian $\alpha=3.4, \beta=1.9$; ambil $\{1.0, 3.0, 6.0, 12.0\}$ jam, $p=\{0.35,0.35,0.20,0.10\}$ |
| `E04`–`E29` | Parameter spesifik kategori | Variasi Poisson / Lognormal / Beta / Diskret | Parameter unik per indeks `e ∈ [4..29]` di `eco_rules.c` |

- **Proses Kedatangan Paket Berkorelasi & Musiman (ASUMSI model sintetis)**:
  $$D_t = D_{\text{base}} \cdot \max\Big(0.25,\ 1 + 0.20\sin\Big(\frac{2\pi t}{90}\Big) + \phi\,\tilde{D}_{t-1} + 0.12\,\varepsilon_t + \Delta_{\text{dis}}(t)\Big)$$
  dengan periode musiman $P=90$ langkah, koefisien AR(1) $\phi$ dari rezim permintaan (`DEM_0..DEM_4`), inovasi $\varepsilon_t \sim \mathcal{N}(0,1)$ dari `SplitMix64` + `xoshiro256++` per skenario/langkah, satuan paket per langkah.

---

## 4. Sepuluh Profil Gangguan (`DIS_0`–`DIS_9`) & Grid Faktorial (`97.200` Skenario)

Grid `10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario:

| Profil | Pola Sintetis | Amplitudo | Durasi (langkah) | Klaster terdampak | Pemulihan |
|---|---|---:|---:|---:|---|
| `D0_NominalBaseline` | Baseline tanpa gangguan | 0.00 | 0 | 0 | Instan |
| `D1_LocalHubBriefOutage` | Penutupan hub lokal singkat | 0.28 | 36 (`110..145`) | 2 | Linear 12 langkah |
| `D2_PersistentHubQueue` | Kemacetan antrean hub bertahan | 0.38 | 150 (`140..289`) | 4 | Eksponensial |
| `D3_RouteLegClosure` | Gangguan/penutupan ruas rute | 0.45 | 110 (`180..289`) | 5 | Dua fase |
| `D4_RelayDepartureMiss` | Pergeseran/terlewatnya jadwal relai | 0.50 | 120 (`160..279`) | 6 | Bertahap |
| `D5_HandoffCapacityDrop` | Penurunan kapasitas titik serah | 0.42 | 135 (`200..334`) | 5 | Linear |
| `D6_CorrelatedParcelSurge` | Lonjakan paket berkorelasi | 0.52 | 95 (`210..304`) | 7 | Teredam |
| `D7_RuralClusterDisruption` | Gangguan layanan klaster rural | 0.60 | 140 (`170..309`) | 4 | Bertahap |
| `D8_IslandLinkDisruption` | Gangguan jalur antar-pulau sintetis | 0.68 | 160 (`190..349`) | 4 | Dua tahap |
| `D9_CompoundLockerSaturation` | Loker penuh berkepanjangan + kombinasi | 0.82 | 210 (`130..339`) | 10 | Eksponensial lambat |

- **9 Rezim Jadwal/Relai (`SCH_0`–`SCH_8`)**: periode relai dasar $T_{\text{rel}} \in \{1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 5.0, 6.0, 8.0\}$ jam simulasi.
- **5 Rezim Permintaan & Musiman (`DEM_0`–`DEM_4`)**: faktor volume $\{0.75, 0.90, 1.05, 1.25, 1.45\}$ dan koefisien AR(1) $\{0.45, 0.55, 0.65, 0.72, 0.80\}$.
- **4 Tingkat Kapasitas Layanan (`CAP_0`–`CAP_3`)**: pengali kapasitas hub/ruas/titik serah $\{0.75, 1.00, 1.25, 1.50\}$.
- **6 Aturan Rute/Titik Serah (`RULE_0`–`RULE_5`)**: `R0_StandardHubSpoke`, `R1_ShortestRelayWait`, `R2_DeadlineAware`, `R3_LoadBalancedHub`, `R4_RuralIslandPriority`, `R5_JointAdaptive`.

---

## 5. Sembilan Kebijakan, Trade-Off, Interaksi `POL_8`, dan Hipotesis

| Kebijakan | Mekanisme Parameter Terkunci | Trade-off / Efek Utama |
|---|---|---|
| `POL_0_Control` | Baseline (`freq_mult=1.0, w_dl=1.0, res_share=0.0`) | Kontrol |
| `POL_1_HighRelayFreq` | Frekuensi relai lebih tinggi (`freq_mult=1.65`, `hub_eff=0.86`) | Menurunkan waktu tunggu relai & `missed_handoffs_per_1000`, tetapi menurunkan kapasitas efektif hub (beban penanganan naik) |
| `POL_2_DeadlinePriority` | Prioritas tenggat sintetis (`w_dl=2.10`, `non_urgent_pen=1.28`) | Menurunkan proporsi lewat tenggat, tetapi memperbesar `cluster_disparity_idx` |
| `POL_3_DisturbanceReserve` | Kapasitas cadangan aktif saat gangguan (`res_boost=1.24`, `normal_cap=0.90`) | Membantu saat gangguan, mengurangi kapasitas operasi normal |
| `POL_4_HubConsolidation` | Konsolidasi batch di hub (`batch_eff=1.18`, `dwell_add=0.45`) | Meningkatkan efisiensi muatan ruas, menambah waktu tunggu pra-relai |
| `POL_5_BackupRouteReroute` | Pengalihan rute jalur cadangan (`reroute_gain=1.30`) | Meningkatkan `disrupted_on_time_pct` pada klaster terganggu |
| `POL_6_HandoffLockerExpand` | Ekspansi kapasitas titik serah/loker (`handoff_cap=1.28`) | Menurunkan penolakan loker & waktu tunggu akhir |
| `POL_7_QueueAwareSchedule` | Penjadwalan berbasis estimasi antrean (`q_adapt=1.22`) | Menurunkan `queue_load_parcel_hours` |
| `POL_8_PackageFreqAndReserve` | Paket `POL_1 + POL_3` dengan anggaran kapasitas bersama (`cap_budget=1.00`) | Diuji kontras non-aditivitas $\Delta_{\text{int}}$ terhadap `POL_1 + POL_3 - POL_0` |

- **Metrik & Satuan**:
  1. `on_time_delivery_pct` (`%`): `100 * parcels_on_time / parcels_entered`.
  2. `missed_handoffs_per_1000` (`per 1.000 paket`): `1000 * parcels_missed_relay / parcels_entered`.
  3. `median_delivery_hours` (`jam sim`): median waktu tempuh + antrean + layanan + tunggu relai.
  4. `p95_delivery_hours` (`jam sim`): persentil ke-95 waktu pengiriman.
  5. `queue_load_parcel_hours` (`paket-jam`): akumulasi antrean hub & relai per skenario.
  6. `throughput_per_step` (`paket/langkah`): `parcels_delivered / 630`.
  7. `mean_graph_dist_su` (`su`): rata-rata jarak graf sintetis per paket terkirim.
  8. `cluster_disparity_idx` (`0..1`): rentang relatif ketepatan waktu antarklaster.
  9. `disrupted_on_time_pct` (`%`): ketepatan waktu pada klaster rute terganggu (`C08..C11` dan klaster terdampak gangguan).
- **Ledger Integer Independen**:
  - `parcels_entered == parcels_delivered + parcels_lost_rule + parcels_end_queue` (`unbalanced == 0`);
  - `parcels_missed_relay` dan `parcels_in_transit_wait` dicatat independen sebagai penghitung peristiwa/keadaan.
- **Hipotesis Tunggal & Placebo Terkunci (CRN `N=40` replikat, uji-t berpasangan, `se_floor=1e-6`, `|t|<=1e3`, `|d|<=50`)**:
  - `H1`: `POL_1` menurunkan `missed_handoffs_per_1000` dibanding `POL_0` (`diff < 0, t <= -3.0`; falsifier: `diff >= 0` atau `t > -3.0`), dengan trade-off penurunan kapasitas efektif hub (`hub_eff=0.86`) pada `throughput_per_step`.
  - `H2`: `POL_5` meningkatkan `disrupted_on_time_pct` dibanding `POL_0` (`diff > 0, t >= 3.0`; falsifier: `diff <= 0` atau `t < 3.0`).
  - `H3`: `POL_2` menurunkan proporsi lewat tenggat (`100 - on_time_delivery_pct`) dibanding `POL_0` (`diff < 0, t <= -3.0`; falsifier: `diff >= 0` atau `t > -3.0`), dengan potensi memperbesar `cluster_disparity_idx`.
  - `Placebo`: `POL_0` dengan label placebo tanpa perubahan parameter (`|t| < 3.0`).
  - `Interaksi POL_8`: $\Delta_{\text{int}} = (POL\_8 - POL\_0) - [(POL\_1 - POL\_0) + (POL\_3 - POL\_0)]$ pada `on_time_delivery_pct` dan `missed_handoffs_per_1000`, ambang `|t_int| >= 3.0` untuk sinergi/saling meniadakan atau `< 3.0` untuk belum meyakinkan.
- **15 Kriteria (`C01`–`C15`)**: `C01_ExactDimensions`, `C02_RoleCoverage`, `C03_AllPairsBitmap`, `C04_ReferenceTrace`, `C05_ParcelLedger`, `C06_FiniteBounds`, `C07_HandFixtures`, `C08_EcosystemDistinct`, `C09_DeterminismParity`, `C10_OutputVolumes`, `C11_NoConstantColumns`, `C12_AntiVacuous`, `C13_CRNAndHypotheses`, `C14_ArchiveAndSchema`, `C15_ScopePortabilityDocs`.
