# SPEC.md — Mezzadria (`day017b_mezzadria_rs`, Konsep S14, Skala 11e15)

## 1. Ruang Lingkup & Penyangkalan Sintetis

Proyek **Mezzadria** (`day017b_mezzadria_rs`) adalah simulasi federasi **siklus hara tanah antarpertanian 100% sintetis** dalam Rust 2021 (`#![forbid(unsafe_code)]`, nol crate eksternal). Seluruh entitas, parameter, distribusi, benchmark, kebijakan, unit akuntansi (`nutrient-unit`, `amendment-unit`, `carbon-unit`, `tick`), dan keluaran adalah **ASUMSI model sintetis**. Proyek ini **bukan** data empiris, prakiraan agronomi, rekomendasi pemupukan, atau panduan pertanian dunia nyata.

### Pembeda dari Proyek Pembanding & Pencarian Duplikasi
- Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` menemukan `day015b_bocage_c` (`OrchardBlocks`, `NutOrchards` untuk penyerbukan), `day015d_terroir_c` (`SeedOrchards` untuk karbon hutan), `day011d_mottainai_circular_industry_python` (`natural_cellulose_compost` industri), dan `day016f_alpage_ts` (`PastureSprings`). Tidak ditemukan simulasi S14 tentang **siklus hara tanah antarpertanian** (`MixedFarms`, `Orchards`, `Pastures`, `CompostYards`, pupuk kandang, rotasi legum, dan lindi hilir).
- `projects/rust/day017a_polder_rs` (Polder): penangkapan sedimen pesisir, propagasi badai berklaster, dan konversi lahan.
- `projects/go/day016e_hydria_go` (Hydria): pasang/gelombang, korosi aset laut, dan dispatch energi jaringan.
- `projects/typescript/day016f_alpage_ts` (Alpage): pulsa air lelehan gletser, penyimpanan hulu, dan alokasi hilir.
- **`projects/rust/day017b_mezzadria_rs` (Mezzadria — S14)**: **aliran nitrogen sintetis antarpetak dan antardistrik: produksi/pengiriman/aplikasi pupuk kandang & kompos dengan jeda mineralisasi, rotasi legum-serealia-bera dengan fiksasi hara, humifikasi karbon organik tanah dengan hysteresis, dan lindi hara terbawa hujan melalui graf aliran hilir**.

## 2. Skala `11e15` (Terkunci oleh SIM-10)

| Besaran | Nilai Terkunci |
|---|---:|
| Entitas | `1.020` (`ENT_0000`–`ENT_1019`) |
| Peran kanonis | `330` (`22` keluarga × `15` peran, tiap peran `>= 3` entitas) |
| Ekosistem | `30` (`34` entitas per ekosistem) |
| Distrik pertanian | `10` (`DIST_0`–`DIST_9`, rute angkut & graf aliran lindi eksplisit) |
| Skenario faktorial | `97.200` (`10 × 9 × 5 × 4 × 6 × 9`) |
| Pasangan berarah per skenario | `1.039.380` (`1020 × 1019`, `self_pairs == 0`) |
| Langkah waktu | `630` tick (3 siklus tanam sintetis @ `210` tick) |
| Tahap | `165` (`S001`–`S165`, kelompok A–H) |
| Kriteria a priori | `15` (`C01`–`C15`) |
| SVG | `>= 6.555` berkas valid XML, `<= 15.360` byte, `>= 6` jenis grafik |
| Manifest logis | `>= 105.470` entri |
| Baris logika Rust | `>= 2.775` (dilaporkan terpisah dari `counts.total_lines`) |

## 3. Mekanisme Inti & Nama Fungsi Rust Nyata (SIM-14)

1. **`apply_amendments_to_fields`** (`src/nutrient.rs`):
   - Memproduksi amandemen di unit sumber, mengirim antarpertanian sesuai jarak angkut & anggaran (`POL_3`, `POL_6`, `POL_7`), dan mengaplikasikan pupuk kandang + kompos ke petak.
   - Hara tersedia naik melalui **jeda mineralisasi (`30` tick)** pada antrean siklik.
   - Karbon organik tanah (`soc_unit`) naik lewat humifikasi amandemen dengan **ambang & hysteresis**: bila `soc_unit < soc_collapse_thresh` (`40%` stok awal), entitas masuk status `degraded_soil = true` (laju mineralisasi naik `1.5×`, retensi hara turun `25%`); pemulihan mensyaratkan `soc_unit >= soc_recovery_thresh` (`60%` stok awal).
2. **`rotate_crops_and_fix_nitrogen`** (`src/rotation.rs`):
   - Menggeser fase rotasi antar `Cereal`, `Legume`, dan `Fallow` dengan **jeda peralihan (`20` tick)** dan biaya transisi.
   - Fase `Legume` (`POL_1`, `LegumeStrips`) mengikat `fixed_nutrient_unit` ke tanah; monokultur berkepanjangan (`monoculture_streak > 90` tick) menaikkan serapan (`crop_offtake_unit`) dan mempercepat mineralisasi karbon tanah.
   - Tanaman penutup bertahap (`POL_2`) membangun penutup aktif setelah **jeda mapan (`60` tick)**.
3. **`leach_nutrients_by_rain`** (`src/leaching.rs`):
   - Hujan klaster bersama (`RAIN_0`–`RAIN_8`, `D1`–`D4`, `D9`) mengenai satu distrik secara serentak (`district_rain[district_id]`).
   - Hara berlebih di atas kapasitas retensi tanah terlindi (`leached_nutrient_unit`) dan diteruskan melalui graf aliran hilir antardistrik, diredam oleh tutupan tanaman penutup (`POL_2`), penyangga riparian (`POL_4`), dan aplikasi terbagi (`POL_5`).
   - `POL_4` menurunkan paparan lindi di simpul terlindung (`-26%`) namun memusatkan aliran lindi ke tetangga hilir (`+16%`).
4. **`evaluate_all_pairs`** (`src/pairs.rs`):
   - Mengevaluasi seluruh `1.039.380` pasangan berarah `(i, j)`, `i != j`, per skenario memakai bitmap pra-alokasi per worker (`[u64; 16257]`).
   - Nilai pasangan bergantung pada atribut kedua entitas `(i, j)` dan derau deterministik hash `pair_hash_noise(i, j, pair_seed)`.
   - Pasangan yang tidak terhubung langsung tetap dievaluasi dengan alasan domain: `blocked_by_haul_distance`, `cross_district`, `downslope_leachate`, `shared_amendment_route`, atau `rotation_complement`.

## 4. Unit Akuntansi & Tiga Ledger Independen

Unit diskret sintetis (`i64`): `nutrient-unit`, `amendment-unit`, `carbon-unit`, `tick`.

1. **Ledger Hara Tanah** (`src/model.rs`):
   `initial_soil_nutrient_unit + applied_manure_unit + applied_compost_unit + fixed_nutrient_unit == crop_offtake_unit + leached_nutrient_unit + final_soil_nutrient_unit`
2. **Ledger Stok Amandemen** (`src/model.rs`):
   `initial_amendment_stock_unit + produced_amendment_unit + received_amendment_unit == applied_amendment_unit + shipped_amendment_unit + final_amendment_stock_unit`
3. **Ledger Karbon Organik Tanah** (`src/model.rs`):
   `initial_soc_unit + humified_carbon_unit == mineralized_carbon_unit + final_soc_unit`

Seluruh suku dihitung independen tanpa residu aritmetis; residu wajib `0` pada setiap skenario dan ekosistem.

## 5. Ekosistem (30) & Distribusi Sintetis

- **4 Ekosistem Terkunci**: `MixedFarms`, `Orchards`, `Pastures`, `CompostYards`.
- **26 Ekosistem Tambahan**: `ManureLagoons`, `LegumeStrips`, `CoverCropFields`, `TileDrains`, `RiparianBuffers`, `PercolationZones`, `SoilSamplingPlots`, `RotationBlocks`, `FallowParcels`, `HedgerowBelts`, `IrrigationTurnouts`, `FertilizerDepots`, `DairyBarns`, `PoultrySheds`, `MillingYards`, `SeedBanks`, `WeedPatches`, `MicrobialPlots`, `WatertableWells`, `DrainageDitches`, `HaulRoutes`, `ApplicationEquipment`, `CropBuyers`, `GrainStores`, `StrawBaleStacks`, `FarmCooperatives`.
- **Distribusi Berbeda per Proses** (`src/rng.rs`):
  - **Massa hara & lindi**: Lognormal / Gamma berekor kanan (`mu`, `sigma` per rezim).
  - **Fraksi serapan & retensi**: Beta(`alpha`, `beta`) via rasio dua peubah Gamma.
  - **Kejadian aplikasi & panen**: Poisson / diskret per siklus.
  - **Kelas tanaman rotasi**: Kategorikal (`Cereal`, `Legume`, `Fallow`).

## 6. Grid Faktorial (`97.200` Skenario)

- **10 Gangguan (`D0`–`D9`)**: `D0_Nominal`, `D1_ClusteredHeavyRain` (distrik 2–4, tick 240–275), `D2_ProlongedWetSpell` (distrik 0–5, 110 tick), `D3_DoubleRainPulse` (2 pulsa siklus 2), `D4_ShortExtremeStorm` (distrik 1–3, 12 tick), `D5_ManureShortage` (-40% produksi siklus 2), `D6_ExcessManureLoad` (+85% pasokan 90 tick), `D7_RotationBreak` (monokultur paksa distrik 3–5, 45 tick), `D8_DroughtStress` (60 tick, menekan serapan & mineralisasi), `D9_CompoundRainShortageBreak` (hujan klaster + kelangkaan pupuk + putus rotasi).
- **9 Rezim Hujan (`RAIN_0`–`RAIN_8`)**: `RAIN_0_Dry`, `RAIN_1_LightBroad`, `RAIN_2_MedLocal`, `RAIN_3_HeavyShort`, `RAIN_4_TwinPulse`, `RAIN_5_ClusteredDistrict`, `RAIN_6_ExpWetTail`, `RAIN_7_TripleEscalating`, `RAIN_8_CrossDistrictLag`.
- **5 Rezim Pasokan Amandemen (`AMD_0`–`AMD_4`)**: `AMD_0_LowNarrow`, `AMD_1_MedPos`, `AMD_2_HighDistrictCorr`, `AMD_3_SeasonalOsc`, `AMD_4_ZeroInflatedSpike`.
- **4 Level Kapasitas Simpan (`STOR_0`–`STOR_3`)**: `{0.55, 0.80, 1.05, 1.40}`.
- **6 Aturan Operasi (`RULE_0`–`RULE_5`)**: `YieldFirst`, `LeachMinimizing`, `RotationAdaptive`, `CircularFirst`, `CostFirst`, `SeasonalSplit`.
- **9 Kebijakan (`POL_0`–`POL_8`)**: `POL_0` (kontrol), `POL_1` (mandat rotasi legum), `POL_2` (tanaman penutup bertahap berjeda 60 tick), `POL_3` (ekspor pupuk kandang terarah), `POL_4` (penyangga riparian & pantulan drainase), `POL_5` (aplikasi terbagi adaptif), `POL_6` (pemusatan kompos di `CompostYards`), `POL_7` (koridor perdagangan hara koperasi), `POL_8` (paket `POL_1 + POL_2` dengan batas lahan & anggaran bersama).

## 7. Hipotesis, Trade-off, Interaksi, & Plasebo (Terkunci)

- **Lantai statistik**: `SE >= 1e-6`, klaim signifikan `|t| >= 3.0`, status `hampa` bila `|t| > 1e3` atau `|d| > 50`, dihitung pada **`R = 30` replikasi sentinel CRN** dengan derau stokastik nyata.
- **`H1_POL2_CoverCropLag`**: Di bawah `D1_ClusteredHeavyRain`, `POL_2` menurunkan `leached_nutrient_unit` minimal `5%` pada siklus ke-3 dan menaikkan `soil_organic_carbon_unit` minimal `3%` vs `POL_0`. Falsifier: salah satu ambang atau arah efek gagal.
- **`H2_POL3_ManureExportTradeoff`**: Pada pasokan sedang (`AMD_1`/`AMD_2`), `POL_3` menaikkan `amendment_transferred_unit` minimal `5%` dan menurunkan `final_soil_nutrient_unit` di pertanian sumber minimal `3%` vs `POL_0`. Falsifier: salah satu syarat gagal.
- **`H3_POL4_NeighborReflection`**: Pada `D1_ClusteredHeavyRain`, `POL_4` menurunkan `peak_leachate_exposure_unit` simpul terlindung minimal `5%` dan menaikkan paparan simpul tetangga hilir minimal `3%`. Falsifier: salah satu arah atau ambang gagal.
- **Interaksi `POL_1 × POL_2` (`POL_8`)**: Menguji sinergi vs saling meniadakan akibat batas lahan & anggaran bersama.
- **Plasebo (`SIM-13`)**: Aliran PRNG identik `POL_0` pada jalur label-nol (`selftest` verifikasi bit-identik).

## 8. Lima Belas Kriteria A Priori (`C01`–`C15`)

1. `C01_ExactDimensions` · 2. `C02_RoleCoverage` · 3. `C03_AllPairsBitmap` · 4. `C04_ReferenceTrace` · 5. `C05_IndependentLedgers` · 6. `C06_FiniteBounds` · 7. `C07_HandFixtures` · 8. `C08_EcosystemDistinct` · 9. `C09_DeterminismParity` · 10. `C10_OutputVolumes` · 11. `C11_NoConstantColumns` · 12. `C12_AntiVacuous` · 13. `C13_CRNAndHypotheses` · 14. `C14_ArchiveAndSchema` · 15. `C15_ScopePortabilityDocs`.
