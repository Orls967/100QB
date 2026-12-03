# SPEC.md — `day015f`: Kleroterion — Simulasi Federasi Alokasi Donor Darah dan Organ Sintetis (C11, Konsep `S06`)

> **Cakupan Sintetis**: Seluruh unit donor, permintaan penerima, kecocokan, waktu iskemia, jarak graf, hub, klaster, entitas (`ENT_0000`–`ENT_1019`), peran (`R000`–`R329`), benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** sistem klinis, **tidak** menggunakan data donor, pasien, rumah sakit, atau transplantasi dunia nyata, dan **tidak** menetapkan aturan kompatibilitas medis, ambang klinis, atau keputusan kesehatan apa pun.
> **Nama Proyek**: `Kleroterion` sesuai pasangan konsep `S06` pada `reference.md` lokal.

---

## 1. Skala Terkunci (`11e15`)

| Besaran | Nilai Terkunci | Catatan |
|---|---:|---|
| Entitas | **1.020** (`ENT_0000`–`ENT_1019`) | `34` entitas per ekosistem |
| Peran kanonis | **330** (`R000`–`R329`) | `22` keluarga × `15` peran |
| Ekosistem | **30** (`E00`–`E29`) | `4` awal terkunci `S06` + `26` kategori model sintetis |
| Skenario faktorial | **97.200** (`10×9×5×4×6×9`) | Grid faktorial penuh |
| Pasangan berarah/skenario | **1.039.380** (`1.020 × 1.019`) | Evaluasi seluruh pasangan dengan bitmap |
| Langkah waktu | **630** (`0..629`) | Kedatangan permintaan berkorelasi waktu |
| Tahap | **165** (`S001`–`S165`) | `8` kelompok kerja |
| Kriteria a priori | **15** (`C01`–`C15`) | Dikunci sebelum full run |
| SVG | **≥ 6.555** | ≥ `6` jenis grafik, masing-masing ≤ `15.360` byte |
| Entri manifest logis | **≥ 105.470** | Dihitung dari manifest & arsip |
| Baris logika C | **≥ 2.775** | Dilaporkan terpisah dari total baris |

---

## 2. Unit Akuntansi, Jaringan Bipartit & Tiga Puluh Ekosistem (`E00`–`E29`)

- **Unit Akuntansi (ASUMSI model sintetis)**: `1` unit = **1 unit alokasi sintetis** (bukan volume darah mL atau organ biologis nyata).
- **Jaringan Bipartit & Topologi Sintetis (ASUMSI model sintetis)**:
  - Setiap entitas memiliki peran sumber (`SRC`, keluarga genap `F00, F02, ..., F20`, `510` entitas) atau penerima (`RCV`, keluarga ganjil `F01, F03, ..., F21`, `510` entitas), kelas sintetis `syn_class ∈ {0,1,2,3}`, klaster lokasi buatan `cluster ∈ {C00..C11}` (`C08..C11` = klaster berjarak jauh), dan hub sintetis `hub ∈ {H0..H5}`.
  - Matriks jarak graf antar-klaster `dist_su(c_i, c_j)` memakai satuan jarak sintetis (`su` ∈ `[5, 95]`), bukan peta atau lokasi nyata.
  - Evaluasi semua-pasangan (`1.039.380` pasangan berarah per skenario) mencatat gerbang eksplisit untuk setiap pasangan yang bukan kandidat: `wrong_role`, `incompatible_synthetic_class`, `route_unavailable`, `ischemia_expired`, `low_match_score`, `capacity_exhausted`, atau `candidate_selected`.
- **Empat Ekosistem Awal Terkunci (`S06`)**:
  1. `E00_BloodBanks` · 2. `E01_KidneyPools` · 3. `E02_LiverPools` · 4. `E03_CornealBanks`.
- **Dua Puluh Enam Kategori Tambahan (`ASUMSI/modelisasi`, komponen model sintetis untuk alokasi, pengiriman, kapasitas, dan pencatatan)**:
  5. `E04_PlasmaHubs` · 6. `E05_PlateletPools` · 7. `E06_MarrowRegistries` · 8. `E07_TissueVaults` · 9. `E08_CryoStorageUnits` · 10. `E09_CrossmatchLabs` · 11. `E10_TypingCenters` · 12. `E11_AllocationDesks` · 13. `E12_DispatchCenters` · 14. `E13_CourierFleets` · 15. `E14_ColdChainHubs` · 16. `E15_RegionalClusters` · 17. `E16_BufferDepots` · 18. `E17_RecipientQueues` · 19. `E18_TriageNodes` · 20. `E19_IntakeStations` · 21. `E20_PreservationBays` · 22. `E21_RouteSchedulers` · 23. `E22_BackupCorridors` · 24. `E23_AuditLedgers` · 25. `E24_PriorityBoards` · 26. `E25_SurgePools` · 27. `E26_LongHaulRelays` · 28. `E27_LocalTransferNodes` · 29. `E28_QualityCheckpoints` · 30. `E29_ArchiveRegistries`.

---

## 3. Distribusi Parameter Sintetis & Kedatangan Permintaan

Semua parameter berikut adalah **ASUMSI model sintetis** (bukan data biologis atau operasional nyata):

| Ekosistem | Parameter Sintetis | Bentuk Distribusi Model | Parameter Terkunci |
|---|---|---|---|
| `E00_BloodBanks` | Skor kecocokan sintetis | **Beta** ($\alpha, \beta$) | $\alpha=3.2,\ \beta=1.8$ |
| `E01_KidneyPools` | Waktu perjalanan antar-hub | **Lognormal** ($\mu_{\log}, \sigma_{\log}$) | $\mu_{\log}=1.65,\ \sigma_{\log}=0.42$ jam sim |
| `E02_LiverPools` | Waktu menuju batas iskemia model | **Weibull** ($k, \lambda$) | $k=2.10,\ \lambda=9.50$ jam sim |
| `E03_CornealBanks` | Kelas waktu layanan/persiapan | **Diskret** kategoris | $\{2.0, 4.0, 7.0, 11.0\}$ jam sim, $p=\{0.30, 0.38, 0.22, 0.10\}$ |
| `E04`–`E29` | Parameter spesifik kategori | Variasi Beta / Lognormal / Weibull / Diskret | Parameter unik per indeks `e ∈ [4..29]` di `eco_rules.c` |

- **Proses Kedatangan Permintaan Berkorelasi Waktu (ASUMSI model sintetis)**:
  $$D_t = D_{\text{base}} \cdot \max\Big(0.25,\ 1 + 0.22\sin\Big(\frac{2\pi t}{90}\Big) + 0.65\,\tilde{D}_{t-1} + 0.12\,\varepsilon_t + \Delta_{\text{dis}}(t)\Big)$$
  dengan periode musiman $P=90$ langkah, koefisien AR(1) $\phi=0.65$, inovasi $\varepsilon_t \sim \mathcal{N}(0,1)$ deterministik per skenario/langkah (`xoshiro256++` dari `SplitMix64`).

---

## 4. Sepuluh Profil Gangguan (`DIS_0`–`DIS_9`) & Grid Faktorial (`97.200` Skenario)

`10 × 9 × 5 × 4 × 6 × 9 = 97.200` skenario:

| Profil | Pola Sintetis | Amplitudo | Durasi (langkah) | Klaster terdampak | Pemulihan |
|---|---|---:|---:|---:|---|
| `D0_NominalBaseline` | Baseline tanpa gangguan | 0.00 | 0 | 0 | Instan |
| `D1_LocalBriefOutage` | Kejadian lokal singkat | 0.25 | 36 (`120..155`) | 2 | Linear 12 langkah |
| `D2_CorridorCongestion` | Gangguan rute berkepanjangan | 0.35 | 140 (`150..289`) | 4 | Eksponensial |
| `D3_CorrelatedDemandSpike` | Lonjakan permintaan berkorelasi | 0.48 | 90 (`200..289`) | 6 | Teredam |
| `D4_HubCapacityBottleneck` | Hambatan kapasitas validasi/hub | 0.42 | 180 (`100..279`) | 5 | Bertahap |
| `D5_ClusterIsolation` | Pemutusan koridor klaster | 0.60 | 75 (`250..324`) | 3 | Dua fase |
| `D6_IschemiaHeatStress` | Akselerasi peluruhan iskemia sintetis | 0.50 | 120 (`180..299`) | 8 | Bertahap |
| `D7_CourierFleetShortage` | Keterlambatan armada pengiriman | 0.55 | 150 (`160..309`) | 7 | Linear |
| `D8_DualCorridorDemand` | Kombinasi rute + lonjakan permintaan | 0.70 | 160 (`210..369`) | 9 | Dua tahap |
| `D9_FederationCompoundShock` | Kejutan majemuk lintas klaster | 0.85 | 210 (`140..349`) | 12 | Eksponensial lambat |

- **9 Rezim Waktu Iskemia (`ISC_0`–`ISC_8`)**: batas waktu model dasar $L_0 \in \{6.0, 7.5, 9.0, 10.5, 12.0, 14.0, 16.0, 18.5, 22.0\}$ jam simulasi.
- **5 Rezim Volume & Korelasi Permintaan (`DEM_0`–`DEM_4`)**: faktor volume $\{0.75, 0.90, 1.05, 1.25, 1.45\}$ dan koefisien korelasi $\{0.45, 0.55, 0.65, 0.72, 0.80\}$.
- **4 Kapasitas Logistik (`CAP_0`–`CAP_3`)**: pengganda kapasitas hub/rute $\{0.75, 1.00, 1.25, 1.50\}$.
- **6 Aturan Alokasi/Rute (`RULE_0`–`RULE_5`)**: `R0_WeightedLottery`, `R1_NearestHub`, `R2_UrgencyFirst`, `R3_BalancedScore`, `R4_CorridorSpread`, `R5_JointFederation`.

---

## 5. Sembilan Kebijakan, Trade-Off, Interaksi `POL_8`, dan Hipotesis

| Kebijakan | Mekanisme Parameter Terkunci | Trade-off / Efek Utama |
|---|---|---|
| `POL_0_Control` | Baseline (`w_match=1.0, w_urg=1.0, match_thr=0.50`) | Kontrol |
| `POL_1_HighMatchWeight` | `w_match=1.85`, `match_thr=0.65` | Menurunkan `low_match_alloc_ratio`, tetapi **menurunkan** `demand_fulfillment_pct` |
| `POL_2_IschemiaUrgency` | `w_urg=2.10`, prioritas batas waktu | Menurunkan `expired_per_1000`, tetapi memperpanjang `median_wait_hours` non-urgen |
| `POL_3_InterClusterBackup` | Jalur cadangan antarklaster kapasitas terbatas (`cap_share=0.88`) | Membantu `far_cluster_fulfill_pct`, memakai kapasitas rute reguler |
| `POL_4_DistanceCapacityRoute` | Penjadwalan rute berdasar jarak & kapasitas hub (`w_dist=1.60`) | Meningkatkan `far_cluster_fulfill_pct`, menggeser `mean_route_dist_su` |
| `POL_5_SharedValidationPool` | Kapasitas validasi bersama (`val_eff=1.18`) | Menurunkan waktu antrean validasi & penolakan kapasitas |
| `POL_6_WaitTimeQueuePriority` | Prioritas antrean berdasarkan waktu tunggu sintetis (`w_wait=1.55`) | Menurunkan `median_wait_hours` antrean lama |
| `POL_7_DisturbanceReserveCap` | Cadangan kapasitas aktif saat gangguan (`res_boost=1.22`) | Menahan lonjakan `expired_per_1000` saat gangguan |
| `POL_8_PackageMatchAndRoute` | Paket `POL_1 + POL_4` pada anggaran kapasitas bersama sama (`cap_budget=1.00`) | Diuji kontras non-aditivitas $\Delta_{\text{int}}$ terhadap `POL_1 + POL_4 - POL_0` |

- **Metrik & Satuan**:
  1. `demand_fulfillment_pct` (`%`): `100 * units_allocated / total_demand_units`.
  2. `expired_per_1000` (`per 1.000 unit`): `1000 * units_expired / units_available`.
  3. `median_wait_hours` (`jam simulasi`): median waktu tunggu sebelum alokasi.
  4. `mean_route_dist_su` (`su`, satuan sintetis): rata-rata jarak graf per alokasi.
  5. `throughput_per_step` (`unit/langkah`): `units_allocated / 630`.
  6. `cluster_disparity_idx` (`0..1`): rentang relatif pemenuhan antarklaster.
  7. `low_match_alloc_ratio` (`0..1`): proporsi alokasi dengan skor kecocokan `< 0.65`.
  8. `far_cluster_fulfill_pct` (`%`): pemenuhan permintaan pada klaster jauh `C08..C11`.
- **Neraca Integer Independen**: `units_available == units_allocated + units_rejected + units_expired + units_pending + units_end_stock` (`unbalanced == 0`); `transferred_out == transferred_in + transit_lost`.
- **Hipotesis Tunggal Terkunci (CRN `N=40` replikat, uji-t berpasangan, `se_floor=1e-6`, `|t|<=1e3`, `|d|<=50`)**:
  - `H1`: `POL_2` menurunkan `expired_per_1000` vs `POL_0` (`diff < 0, t <= -3.0`; falsifier: `diff >= 0` atau `t > -3.0`).
  - `H2`: `POL_4` meningkatkan `far_cluster_fulfill_pct` vs `POL_0` (`diff > 0, t >= 3.0`; falsifier: `diff <= 0` atau `t < 3.0`).
  - `H3`: `POL_1` menurunkan `low_match_alloc_ratio` vs `POL_0` (`diff < 0, t <= -3.0`; falsifier: `diff >= 0` atau `t > -3.0`).
  - `Placebo`: `POL_0` dengan label kebijakan acak tanpa ubah parameter (`|t| < 3.0`).
- **15 Kriteria (`C01`–`C15`)**: `C01_ExactDimensions`, `C02_RoleCoverage`, `C03_AllPairsBitmap`, `C04_ReferenceTrace`, `C05_AllocationLedger`, `C06_FiniteBounds`, `C07_HandFixtures`, `C08_EcosystemDistinct`, `C09_DeterminismParity`, `C10_OutputVolumes`, `C11_NoConstantColumns`, `C12_AntiVacuous`, `C13_CRNAndHypotheses`, `C14_ArchiveAndSchema`, `C15_ScopePortabilityDocs`.
