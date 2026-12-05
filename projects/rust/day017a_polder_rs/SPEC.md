# SPEC.md — Polder (`day017a_polder_rs`, Konsep S13, Skala 11e15)

## 1. Ruang Lingkup & Penyangkalan Sintetis

Proyek **Polder** (`day017a_polder_rs`) adalah simulasi federasi **rawa dan mangrove penyangga pesisir 100% sintetis** dalam Rust 2021 (`#![forbid(unsafe_code)]`, nol crate eksternal). Seluruh entitas, parameter, distribusi, benchmark, kebijakan, unit akuntansi (`sediment-unit`, `cover-unit`, `tick`), dan keluaran adalah **ASUMSI model sintetis**. Proyek ini **bukan** data empiris, prakiraan, rekomendasi, atau panduan pengelolaan pesisir dunia nyata. Tidak ada klaim kalibrasi lapangan, kutipan data empiris, organisasi, atau lokasi sungguhan.

### Pembeda dari Proyek Pembanding & Pencarian Duplikasi
- Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `day010i` (Archipelago Ecosystems) dan `day010j` (Invasion Biosecurity Atlas) yang memakai `MANGROVE` sebagai salah satu dari 4 habitat trofik/biosekuriti, serta `day010h` (rantai dingin ikan pesisir). Tidak ditemukan simulasi S13 tentang **rawa dan mangrove penyangga pesisir** dengan `MangroveBelts`, `TidalFlats`, `Fishponds`, `SeaWalls`, penangkapan sedimen, peredaman badai terklaster, dan konversi lahan.
- `projects/typescript/day016f_alpage_ts` (Alpage): pulsa air lelehan gletser musiman, penyimpanan bertingkat, dan alokasi hilir.
- `projects/go/day016e_hydria_go` (Hydria): fase pasang/gelombang, korosi aset laut, dan dispatch energi jaringan.
- `projects/python/day016d_logos_py` (Logos): pasangan bahasa, kompetensi, pelatihan, dan antrean review mutu.
- **`projects/rust/day017a_polder_rs` (Polder — S13)**: **vegetasi rawa dan mangrove yang menangkap sedimen, pengaruhnya terhadap perubahan substrat dengan ambang & hysteresis, propagasi paparan badai pada topologi 10 klaster pesisir eksplisit, serta konversi lahan dan pemulihan tutupan berjeda**.

## 2. Skala `11e15` (Terkunci oleh SIM-10)

| Besaran | Nilai Terkunci |
|---|---:|
| Entitas | `1.020` (`ENT_0000`–`ENT_1019`) |
| Peran kanonis | `330` (`22` keluarga × `15` peran, tiap peran `>= 3` entitas) |
| Ekosistem | `30` (`34` entitas per ekosistem) |
| Klaster pesisir | `10` (`CL_0`–`CL_9`, graf keterhubungan eksplisit) |
| Skenario faktorial | `97.200` (`10 × 9 × 5 × 4 × 6 × 9`) |
| Pasangan berarah per skenario | `1.039.380` (`1020 × 1019`, `self_pairs == 0`) |
| Langkah waktu | `630` tick (3 siklus operasi @ `210` tick) |
| Tahap | `165` (`S001`–`S165`, kelompok A–H) |
| Kriteria a priori | `15` (`C01`–`C15`) |
| SVG | `>= 6.555` berkas valid XML, `<= 15.360` byte, `>= 6` jenis grafik |
| Manifest logis | `>= 105.470` entri |
| Baris logika Rust | `>= 2.775` (dilaporkan terpisah dari `counts.total_lines`) |

## 3. Mekanisme Inti & Nama Fungsi Rust Nyata (SIM-14)

1. **`trap_sediment_by_vegetation`** (`src/sediment.rs`):
   - Vegetasi menangkap fraksi sedimen bergerak berdasarkan kelas tutupan (`cover_unit / cover_cap`), faktor kerapatan akar-kanopi ekosistem, dan kecepatan arus sintetis.
   - Sedimen tertangkap menambah `bed_sediment_unit`; resuspensi mengurangi `bed_sediment_unit` saat paparan badai melampaui ambang geser substrat.
   - **Ambang & Hysteresis**: bila `bed_sediment_unit < erosion_collapse_thresh` (`35%` stok awal), entitas masuk status `stressed_substrate = true` (mortalitas meningkat `1.8×`); pemulihan ke status normal mensyaratkan `bed_sediment_unit >= erosion_recovery_thresh` (`55%` stok awal). Bila `bed_sediment_unit > burial_thresh` (`220%` stok awal), rekrutmen terhambat `50%`.
2. **`propagate_clustered_surge`** (`src/surge.rs`):
   - Mempropagasikan paparan badai melalui graf spasial 10 klaster (`CL_0`–`CL_9`) dari zona luar (laut) menuju sabuk mangrove, kanal/rawa, hingga aset darat & tambak.
   - Paparan simpul hilir dipengaruhi posisi tier klaster, tutupan vegetasi hulu (`attenuation = k_cover * cover_frac`), jarak jalur antar-simpul, dan penghalang (`SeaWalls`, `EmbankmentGates`).
   - Gangguan bersama mengenai satu klaster secara serentak (`cluster_shock[cluster_id]`), bukan sampel independen per entitas.
   - `POL_4` menurunkan paparan simpul terlindung (`-28%`) namun memantulkan fraksi energi ke klaster/simpul tetangga (`+18%` beban pantulan).
3. **`advance_conversion_and_recovery`** (`src/land_change.rs`):
   - Konversi lahan (`LandConversionParcels`, `D7_LandConversionCorridor`, `D9_CompoundStormConversion`) mengurangi `cover_unit` dan memecah koridor (`corridor_intact` menurun).
   - Rekrutmen alami dan restorasi (`POL_2`, `POL_7`, `RestorationPlots`) dibatasi kapasitas lahan (`land_budget`) dan memiliki **jeda sintetis (`60` tick)** melalui antrean tunda sebelum propagul matang menjadi tutupan penyangga aktif.
4. **`evaluate_all_pairs`** (`src/pairs.rs`):
   - Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, per skenario memakai bitmap pra-alokasi per worker (`[u64; 16257]`).
   - Nilai pasangan bergantung pada atribut kedua entitas `(i, j)` dan derau deterministik hash `pair_hash_noise(i, j, scenario_id)`.
   - Pasangan yang tidak terhubung langsung tetap dievaluasi dan dicatat alasannya: `blocked_by_topology`, `cross_cluster`, `sediment_path`, `neighbor_reflection`, atau `habitat_corridor`.

## 4. Unit Akuntansi & Tiga Ledger Independen

Unit diskret sintetis (`i64`): `sediment-unit`, `cover-unit`, `water-unit`, `tick`.

1. **Ledger Sedimen Bergerak** (`src/model.rs`):
   `initial_mobile_sediment_unit + incoming_sediment_unit + resuspended_sediment_unit == exported_sediment_unit + trapped_sediment_unit + final_mobile_sediment_unit`
2. **Ledger Substrat** (`src/model.rs`):
   `initial_bed_sediment_unit + trapped_sediment_unit == resuspended_sediment_unit + final_bed_sediment_unit`
3. **Ledger Tutupan Vegetasi** (`src/model.rs`):
   `initial_cover_unit + recruitment_unit == mortality_unit + converted_cover_unit + final_cover_unit`

Seluruh suku dihitung independen per tick dengan batas stok non-negatif; tidak ada sisi yang dihitung sebagai residu sisi lain. Residu wajib `0` pada setiap skenario dan ekosistem.

## 5. Ekosistem (30) & Distribusi Sintetis

- **4 Ekosistem Terkunci**: `MangroveBelts`, `TidalFlats`, `Fishponds`, `SeaWalls`.
- **26 Ekosistem Tambahan**: `RootCanopyCells`, `PropaguleNurseries`, `SeedDispersalCorridors`, `SedimentPlumes`, `FineSedimentSinks`, `ChannelMouths`, `CreekNetworks`, `WaveExposureCells`, `SurgeFrontNodes`, `ShorelineTransects`, `LandConversionParcels`, `RestorationPlots`, `NurseryHabitats`, `JuvenileFishReaches`, `CrustaceanBeds`, `WaterQualityStations`, `SalinityMixingCells`, `ErosionFronts`, `AccretionPlatforms`, `EmbankmentGates`, `CommunitySetbacks`, `CoastalRoadAssets`, `IntakePumps`, `SiltMonitoringPosts`, `FloodStorageBasins`, `HabitatConnectivityNodes`.
- **Distribusi Berbeda per Proses** (`src/rng.rs`):
  - **Massa sedimen**: Lognormal / Gamma berekor kanan (`mu`, `sigma` per rezim `SED_0`–`SED_4`) + komponen zero-inflated spike pada `SED_4`.
  - **Fraksi tutupan & retensi**: Beta(`alpha`, `beta`) melalui rasio dua peubah Gamma independen.
  - **Kelas lahan & transisi konversi**: Kategorikal / diskret berbobot deterministik per klaster.

## 6. Grid Faktorial (`97.200` Skenario)

- **10 Gangguan (`D0`–`D9`)**:
  - `D0_Nominal`: tanpa gangguan tambahan.
  - `D1_ClusteredStorm`: pulsa badai terklaster mengenai klaster `CL_2`–`CL_4` (intensitas `1.65×`, durasi `35` tick).
  - `D2_ProlongedSurge`: paparan lebih rendah (`1.22×`) selama `110` tick di `CL_0`–`CL_5`.
  - `D3_DoubleStormPulse`: dua pulsa (`1.50×`, masing-masing `22` tick, jeda `18` tick) pada siklus 2.
  - `D4_ShortExtremeImpulse`: impuls singkat (`2.20×`, `12` tick) pada `CL_1`–`CL_3`.
  - `D5_LowSedimentSupply`: masukan sedimen turun `-42%` sepanjang siklus 2 (`210` tick).
  - `D6_ExcessSedimentLoad`: suplai `+85%` selama `90` tick yang menekan kapasitas retensi/kanal.
  - `D7_LandConversionCorridor`: konversi berkelompok memutus koridor vegetasi di `CL_3`–`CL_5` (`45` tick).
  - `D8_SalinityStress`: tekanan salinitas `+0.45` di simpul muara selama `60` tick (menaikkan mortalitas & menekan rekrutmen).
  - `D9_CompoundStormConversion`: badai satu klaster (`1.55×`, `30` tick) bersamaan konversi lahan dan suplai sedimen `-35%`.
- **9 Rezim Badai (`STORM_0`–`STORM_8`)**: `STORM_0_Calm` (0 pulsa), `STORM_1_LowBroad` (amplitudo 0.35, lebar 80), `STORM_2_MedLocal` (0.65, lebar 40, 2 klaster), `STORM_3_HighShort` (1.25, lebar 14), `STORM_4_TwinPulse` (0.85, 2×18 tick, jeda 16), `STORM_5_ClusterCorridor` (0.95, 4 klaster terhubung), `STORM_6_ExpTail` (1.05, peluruhan eksponensial `tau=32`), `STORM_7_TripleEscalating` (0.50→0.75→1.10), `STORM_8_CrossClusterLag` (0.90, jeda propagasi 8 tick/klaster).
- **5 Rezim Suplai Sedimen (`SED_0`–`SED_4`)**: `SED_0_LowNarrow` (Lognormal sigma=0.20), `SED_1_MedPos` (Gamma k=3.0), `SED_2_HighClusterCorr` (k=1.8, korelasi klaster rho=0.65), `SED_3_SeasonalOsc` (osilasi per siklus 210 tick), `SED_4_ZeroInflatedPulse` (p_zero=0.62, lonjakan 2.8×).
- **4 Level Kapasitas (`CAP_0`–`CAP_3`)**: `{0.55, 0.80, 1.05, 1.40}` (faktor kapasitas retensi & simpan sintetis).
- **6 Aturan Operasi (`RULE_0`–`RULE_5`)**: `SedimentFirst`, `HabitatFirst`, `ClusterAdaptive`, `ConnectivityFirst`, `ProtectAssetsFirst`, `BalancedRotation`.
- **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0` (kontrol), `POL_1` (zonasi koridor), `POL_2` (restorasi bertahap berjeda), `POL_3` (bypass sedimen), `POL_4` (penghalang surge dengan pantulan tetangga), `POL_5` (gerbang retensi adaptif), `POL_6` (setback & penyimpanan banjir), `POL_7` (koridor propagul & habitat), `POL_8` (paket `POL_1 + POL_2` dengan batas lahan & anggaran bersama).

## 7. Hipotesis, Trade-off, Interaksi, & Plasebo (Terkunci)

- **Lantai statistik**: `SE >= 1e-6`, klaim signifikan `|t| >= 3.0`, status `hampa` bila `|t| > 1e3` atau `|d| > 50`, `R = 30` replikasi sentinel CRN.
- **`H1_POL2_RestorationLag`**: Di bawah badai klaster (`D1`/`STORM_5`), `POL_2` menaikkan `vegetation_cover_unit` minimal `5%` pada siklus ke-3 dan menurunkan `peak_surge_exposure_unit` minimal `3%` vs `POL_0`. Falsifier: salah satu ambang atau arah efek gagal.
- **`H2_POL3_SedimentTradeoff`**: Pada suplai sedang (`SED_1`/`SED_2`), `POL_3` menaikkan `exported_sediment_unit` minimal `5%` dan menurunkan `final_bed_sediment_unit` minimal `3%` vs `POL_0`. Falsifier: salah satu syarat gagal.
- **`H3_POL4_NeighborReflection`**: Pada `D1_ClusteredStorm`, `POL_4` menurunkan paparan simpul terlindung minimal `5%` dan menaikkan paparan simpul tetangga minimal `3%`. Falsifier: salah satu arah atau ambang gagal.
- **Interaksi `POL_1 × POL_2` (`POL_8`)**: Menguji apakah batas lahan/anggaran bersama pada `POL_8` menghasilkan efek non-aditif (sinergi atau saling meniadakan) dibanding penjumlahan efek `POL_1` + `POL_2`.
- **Plasebo (`SIM-13`)**: Memakai aliran PRNG dan urutan konsumsi identik `POL_0`; `selftest` memverifikasi keluaran bit-identik pada jalur label-nol.

## 8. Lima Belas Kriteria A Priori (`C01`–`C15`)

1. `C01_ExactDimensions` · 2. `C02_RoleCoverage` · 3. `C03_AllPairsBitmap` · 4. `C04_ReferenceTrace` · 5. `C05_IndependentLedgers` · 6. `C06_FiniteBounds` · 7. `C07_HandFixtures` · 8. `C08_EcosystemDistinct` · 9. `C09_DeterminismParity` · 10. `C10_OutputVolumes` · 11. `C11_NoConstantColumns` · 12. `C12_AntiVacuous` · 13. `C13_CRNAndHypotheses` · 14. `C14_ArchiveAndSchema` · 15. `C15_ScopePortabilityDocs`.
