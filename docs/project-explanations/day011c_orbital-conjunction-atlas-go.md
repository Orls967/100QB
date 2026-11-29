# Penjelasan Proyek Hari 11 Sesi c (`day011c`): Atlas Manajemen Lalu Lintas Orbit Sintetis (Go)

## 1. Identitas Proyek

- **Kode Sesi**: `day011c` (Hari 11 Sesi c)
- **Jenis & Bahasa**: Simulasi deterministik (*sim*) dalam **Go** (`go 1.22` stdlib murni; dikompilasi dan diuji pada `go1.27.4 darwin/arm64`, 10 CPU)
- **Direktori Proyek**: [`projects/go/day011c_orbital_conjunction_atlas_go/`](../../projects/go/day011c_orbital_conjunction_atlas_go/)
- **Direktori Keluaran Kanonis**: [`outputs/day011c/`](../../outputs/day011c/)
- **Ukuran Kode Efektif**: **`5.538` baris Go efektif** (`go run ./cmd/orbital lines`, berada dalam rentang target `5.500–8.000`)
- **Pembeda dari Sesi Sebelumnya**: Berbeda dari `day010e` (visibilitas stasiun bumi LEO dan *handover* layanan), `day011a` (keamanan rantai pasok perangkat lunak), dan `day011b` (konsorsium sains terbuka), **`day011c`** memodelkan **penilaian konjungsi orbit, koordinasi manuver penghindaran tabrakan (CAM), konsumsi bahan bakar, dan dampak keberlanjutan layanan misi** pada **12 ekosistem orbit sintetis** dengan upscale `> 25%` dari `day011b` di seluruh dimensi utama.
- **Ruang Lingkup Sintetis**: Seluruh orbit, ketidakpastian posisi, kendaraan, aturan interaksi, dan gangguan cuaca antariksa bersifat **sintetis**; tidak ada klaim prediksi konjungsi atau panduan operasional satelit nyata.

## 2. Rumusan Masalah

1. Bagaimana merancang simulasi lalu lintas orbit multi-rezim yang memproses **seluruh `186.192` pasangan berarah (`432 × 431`)** pada setiap skenario secara deterministik tanpa pasangan terlewat (`missing_pairs = 0`, `self_pairs = 0`)?
2. Bagaimana membedakan dampak **4 kebijakan koordinasi** (`CP0_UNCOORDINATED`, `CP1_BILATERAL_CDM`, `CP2_PRIORITY_TIERED`, `CP3_FEDERATED_OPT`) terhadap risiko pasca-CAM, konsumsi bahan bakar (`FB0`–`FB3`), dan kontinuitas layanan misi di bawah variasi cuaca antariksa (`W0`–`W4`), ketidakpastian (`U0`–`U3`), profil konjungsi (`EP0`–`EP7`), dan bauran trafik (`16` tingkat)?
3. Bagaimana memastikan ke-**12 ekosistem orbit** memiliki benchmark, tujuan, metrik primer, dan dinamika non-konstan yang berbeda, serta menghasilkan atlas keluaran `>= 43.000` berkas dan `>= 2.688` grafik SVG valid (`<= 15 KB`) secara bit-identik lintas jumlah *worker* (`1/2/4/8`)?

## 3. Fungsi & Tujuan

- **Audit Struktural & Katalog**: Memvalidasi **432 entitas** (`ENT_000`–`ENT_431`, tepat `36` per ekosistem), **136 peran kanonis** (`RL000`–`RL135` dalam `17` keluarga × `8` peran), serta matriks otoritas `17 × 12` dan matriks kopel transfer `12 × 12`.
- **Simulasi Faktorial Penuh & CRN**: Mengeksekusi `40.960` skenario faktorial (`8 × 5 × 4 × 4 × 4 × 16`) dengan masing-masing `256` langkah waktu, ditambah `32 × 64 × 4 = 8.192` evaluasi *Common Random Numbers* (CRN) berpasangan untuk estimasi kontras kebijakan beserta selang kepercayaan 95%.
- **Verifikasi Paritas & Anti-Vacuous**: Mengunci paritas deterministik antar-worker (`1/2/4/8`) dan antar-eksekusi melalui hash FNV-1a CSV dan SVG, serta mengevaluasi 12 kriteria penutupan dengan gerbang anti-vacuous (`vacuous_flags = []`).

## 4. Arsitektur & Uraian Kode

Proyek dibangun sebagai modul Go stdlib murni dengan pemisahan paket berdomain jelas:

- **Konfigurasi & Primitif Deterministik**: `internal/config/config.go` (`NumEntities=432`, `NumRoles=136`, `NumEcosystems=12`, `NumSteps=256`, `DirectedPairs=186192`, `NumScenarios=40960`, `FpScale=10000`), `internal/rng/rng.go` (`SplitMix64`, aritmetika *fixed-point* `int64`, hash `FNV-1a`), `internal/stats/stats.go`.
- **Katalog & Matriks Relasi**: `internal/catalog/` (`roles_136.go`, `entities_432.go`, `families_17.go`), `internal/registry/registry.go` (`BuildCanonicalRegistry`, `CompatMatrix [136][136]`), `internal/rolematrix/rolematrix.go` (`17 × 12`).
- **Mesin Orbit, Risiko, & Interaksi**: `internal/orbit/orbit.go` (`PropagateSynthetic` + 5 *fixture* hitungan tangan), `internal/risk/risk.go` (`AssessConjunctionRisk`), `internal/maneuver/maneuver.go` (`EvaluateManeuver`), `internal/interaction/` (`PairBitmap [2916]uint64`, `FamilyRulesTable [17][17]`), dan `internal/sim/sim.go` (`SimulateScenario`).
- **Analisis Domain Khusus**: `internal/ecosystems/` (`eco_profiles.go`, `eco_transfer.go` `12 × 12`, `eco_suite.go` `12 × 8`), `internal/benchmark/`, `internal/traffic/`, `internal/fuel/`, `internal/weather/`, `internal/service/`, `internal/uncertainty/`, `internal/debris/`, `internal/launch/`, `internal/servicing/`, `internal/telemetry/`, `internal/conjunction/`, `internal/policy/`, `internal/ephemeris/`, `internal/constellation/`, `internal/recovery/`, `internal/protocol/cdm.go`.
- **Orkestrasi 64 Tahap & Pengujian**: `internal/scenario/`, `internal/crn/`, `internal/audit/`, `internal/svg/`, `internal/ioctx/`, `internal/selftest/`, `internal/stages/` (`S01`–`S64`, `stage_manifest.go`), `cmd/orbital/main.go`, serta 4 berkas uji di `tests/`.

## 5. Metode & Implementasi

1. **Skala & Loop 256 Langkah**: Pada tiap skenario, simulator menginisialisasi `432` entitas dan `PairBitmap` (`2.916` kata `uint64`) untuk mencatat setiap pasangan berarah `(i, j)` dengan `i != j`. Pada setiap dari `256` langkah waktu, penapisan konjungsi, sinkronisasi kovarians, penawaran hak jalan (*right-of-way*), keputusan manuver CAM berbasis anggaran bahan bakar dan prioritas, serta evaluasi pasca-CAM dijalankan hingga seluruh `186.192` pasangan teramati.
2. **Aritmetika Fixed-Point & PRNG Terisolasi**: Seluruh bobot, drift ketinggian, ketidakpastian, bahan bakar, dan risiko dihitung dalam `int64` berskala `10.000` dengan benih skenario `SplitMix64` independen (`Seed ^ ((ScNum+1) * 0x9e3779b97f4a7c15)`), menjamin hasil tidak bergantung pada urutan eksekusi goroutine `workers`.
3. **12 Ekosistem Orbit Sintetis**:
   - `E0_VLEO_DRAG` (`decay_penalty`), `E1_LEO_EQUATORIAL` (`eq_encounter_load`), `E2_LEO_POLAR` (`polar_cross_risk`), `E3_LEO_SSO` (`sso_maneuver_rate`), `E4_LEO_MID_INC` (`plane_cross_freq`), `E5_LEO_TRANSFER` (`transfer_risk`), `E6_MEO_LOWER` (`meo_coord_cost`), `E7_MEO_NAV` (`nav_service_avail`), `E8_GEO_OPS` (`geo_slot_conflict`), `E9_GEO_GRAVEYARD` (`disposal_compliance`), `E10_HEO_ECCENTRIC` (`heo_repeat_enc`), dan `E11_SERVICING_CORR` (`servicing_fuel_eff`).

## 6. Target Kinerja & Skala

- **Upscale vs `day011b`**: Entitas `336 → 432` (`+28,57%`), peran `104 → 136` (`+30,77%`), ekosistem `9 → 12` (`+33,33%`), langkah waktu `192 → 256` (`+33,33%`), skenario `30.720 → 40.960` (`+33,33%`), interaksi berarah/skenario `112.560 → 186.192` (`+65,42%`).
- **Target Artefak**: `>= 40.960` CSV skenario, `>= 2.688` SVG valid XML (`<= 15 KB`), `>= 43.000` total berkas keluaran, `0` tautan rusak pada `atlas_index.html`, `64/64` tahap selesai, `vacuous_flags = []`.

## 7. Status Pencapaian Berbasis Bukti

| Kriteria | Status | Bukti Terukur |
| :--- | :---: | :--- |
| `c1_entities_432_roles_136_ecos_12_steps_256` | `tercapai` | `entities=432`, `roles=136`, `ecosystems=12`, `steps=256` (`results.json`) |
| `c2_all_roles_used_unique_jobdesk` | `tercapai` | `selftest` OK; seluruh 136 peran (`17 × 8`) aktif |
| `c3_all_pairs_186192_per_scenario` | `tercapai` | `all_pairs_failures=0` di seluruh `40.960` skenario |
| `c4_reference_trace_186192_unique` | `tercapai` | `traces/ref_all_pairs_186192.csv` = `186.193` baris (header + 186.192 pasangan) |
| `c5_orbit_fixtures_match_manual` | `tercapai` | 5/5 *orbit fixtures* lulus dalam `go test` & `selftest` |
| `c6_bounded_finite_metrics` | `tercapai` | `VerifyScenarioInvariants` lulus tanpa NaN/Inf/out-of-bounds |
| `c7_maneuvers_respect_fuel_and_policy` | `tercapai` | `EP0_ZERO_MANEUVER_CTRL` menghasilkan `ManeuversDone=0`; `CP3` mengungguli `CP0` |
| `c8_twelve_ecosystems_distinct` | `tercapai` | `12/12` ekosistem memiliki `non_constant=true` (`s46_ecosystems_summary_12.csv`) |
| `c9_deterministic_workers_1_2_4_8` | `tercapai` | `worker_parity_hex=8509107f7ed1b7bc`; 2× full run identik (`83fa8f1f027265af` / `c286b706a7874efd`) |
| `c10_outputs_40960_csv_2688_svg_43000_files` | `tercapai` | `43.779` total berkas (`41.088` CSV, `2.689` SVG maks `7.340 B`) |
| `c11_vacuous_flags_empty` | `tercapai` | 0 bendera vacuous terpicu (`results.json`) |
| `c12_synthetic_scope_only` | `tercapai` | Seluruh model & data sintetis terverifikasi |

## 8. Pemisahan Fakta vs Asumsi / Hipotesis / Batas Model

- **FAKTA**: Seluruh `go vet ./...`, `go test -count=1 ./...` (`1.544 s`), `go test -race ./...` (`24.912 s`), dan `selftest` lulus; dua *full run* `40.960` skenario menghasilkan `43.779` berkas identik (`Det-CSV-FNV1a=83fa8f1f027265af`, `Det-SVG-FNV1a=c286b706a7874efd`, `WorkerParity=8509107f7ed1b7bc`, `AllPairsFailures=0`, `Flags=0`).
- **ASUMSI**: Propagasi orbit memakai model analitik sintetis sederhana dengan skala tetap (`FP_SCALE=10.000`), matriks kopel `12 × 12` konstan, dan biaya delta-v berbasis prioritas peran.
- **HASIL**: Pada evaluasi CRN (`s52_crn_global_contrasts.csv`), dibanding `CP0_UNCOORDINATED`, `CP1_BILATERAL_CDM` menurunkan risiko pasca-CAM rata-rata **`-11,1936`** (`CI95 [-11,3939, -10,9933]`), `CP2_PRIORITY_TIERED` menurunkan **`-22,3872`** sekaligus menghemat bahan bakar **`-10,8729`**, dan `CP3_FEDERATED_OPT` mencapai penurunan risiko terbesar **`-33,5808`**, penghematan bahan bakar **`-14,1562`**, serta kenaikan ketersediaan navigasi **`+0,0016`**.
- **BATAS MODEL**: Tidak memakai integrator numerik astrodinamika penuh (SGP4/HPOP), data TLE/CDM nyata, maupun regulasi ruang angkasa operasional.

## 9. Landasan Teori & Konsep Kunci (18 Konsep)

1. **Conjunction Assessment (CA)** — penyaringan pasangan objek orbit untuk mendeteksi pendekatan jarak dekat.
2. **Time of Closest Approach (TCA)** — titik waktu jarak minimum sintetis antara objek primer dan sekunder.
3. **Collision Avoidance Maneuver (CAM)** — manuver pembakaran propelan untuk memperbesar jarak pisah pasca-TCA.
4. **Conjunction Data Message (CDM)** — struktur pertukaran data peringatan konjungsi terverifikasi checksum (`internal/protocol/cdm.go`).
5. **Covariance Realism & Positive-Definiteness** — validasi matriks ketidakpastian RIC agar dominan diagonal (`internal/uncertainty/`).
6. **Mahalanobis Separation Proxy** — rasio jarak miss terhadap deviasi in-track sebagai proksi probabilitas tabrakan.
7. **Atmospheric Drag Decay (VLEO)** — penurunan ketinggian akibat tarikan atmosfer yang meningkat saat badai antariksa (`W4_SEVERE_DRAG`).
8. **Sun-Synchronous Orbit (SSO) Congestion** — kepadatan lokal tinggi akibat geometri inklinasi ~98°.
9. **Polar & Mid-Inclination Plane Crossing** — konflik silang lintasan berkecepatan relatif tinggi (`EP2_POLAR_CROSSING`, `EP3_HEAD_ON_OPPOSITE`).
10. **GEO Station-Keeping & Slot Drift** — pembatasan pergeseran bujur pada busur geostasioner (`E8_GEO_OPS`).
11. **GEO Graveyard Disposal Compliance** — kepatuhan pemindahan wahana pasca-misi ke orbit kuburan (`E9_GEO_GRAVEYARD`).
12. **HEO Eccentric Repeat Encounters** — konjungsi berulang pada lintasan elips tinggi (`E10_HEO_ECCENTRIC`).
13. **Launch Collision Avoidance (COLA)** — penapisan koridor injeksi dan peluncuran (`E5_LEO_TRANSFER`, `internal/launch/`).
14. **On-Orbit Servicing Proximity Operations** — koordinasi pendekatan wahana servis dan anggaran bahan bakar (`E11_SERVICING_CORR`, `internal/servicing/`).
15. **Delta-v Propellant Budgeting** — keterbatasan anggaran bahan bakar (`FB0`–`FB3`) yang memicu penolakan manuver saat jenuh.
16. **Pareto Frontier (Fuel vs Safety)** — himpunan kebijakan tak terdominasi antara konsumsi bahan bakar dan risiko pasca-CAM (`internal/policy/`).
17. **Common Random Numbers (CRN)** — pengendalian benih identik antar-kebijakan untuk memperkecil varians selisih berpasangan.
18. **Fixed-Point Determinism & Bitmap All-Pairs Audit** — eliminasi non-determinisme floating-point lintas goroutine serta bukti bitmap `2.916 × 64` bit untuk `186.192` pasangan.

## 10. Kesimpulan

Implementasi **`day011c`** dalam Go stdlib murni memenuhi seluruh target skala (`432` entitas, `136` peran, `12` ekosistem, `256` langkah, `40.960` skenario, `186.192` pasangan berarah/skenario), determinisme lintas *worker* (`1/2/4/8`), paritas antar-run, serta menghasilkan `43.779` berkas keluaran kanonis dengan `12/12` kriteria `tercapai` dan `vacuous_flags = []`.

## 11. Jejak Bukti & Verifikasi

- **Benchmark 3× Compute Kernel (`WORKERS=4`, `40.960` skenario/run)**: `run 1 = 18.0261 s`, `run 2 = 17.5257 s`, `run 3 = 18.8770 s` → **median `18.0261 s` (`MAD 0.5003 s`)**.
- **Full Run 1 (`outputs/day011c/`)**: `Elapsed=162.5919 s | Files=43779 | CSV=41088 | SVGs=2689 (max 7340 B) | Det-CSV-FNV1a=83fa8f1f027265af | Det-SVG-FNV1a=c286b706a7874efd | WorkerParity=8509107f7ed1b7bc | AllPairsFailures=0 | Flags=0`
- **Full Run 2 (`/tmp/day011c_run2`)**: `Elapsed=153.8592 s` dengan seluruh hash dan jumlah berkas 100% identik.
- **Pengujian**: `go vet ./...`, `go test -count=1 ./...` (`1.544 s`), `go test -race ./...` (`24.912 s`), `selftest` (`rng=34fa7d6df3b2849e pairs=186192 missing=0 zero_man=0`).
