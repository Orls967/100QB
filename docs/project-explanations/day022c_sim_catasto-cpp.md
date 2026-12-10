# Catasto: Simulasi Federasi Pendaftaran Tanah dan Sengketa Batas Sintetis (C++20, Skala `11e15`, Konsep S42)

- **ID Sesi:** `day022c` | **Proyek:** `projects/cpp/day022c_catasto_cpp`
- **Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **SHA-256 `SPEC.md` (`spec_lock_hash`):** `ab2e26970693b1419431a7f1a5558169b0fff76761a669f11348a6b4a5308200`
- **Hash Determinisme:** `det_csv_fnv1a = 44bf1b20204b32dc`, `run1_hash = 44bf1b20204b32dc`, `run2_hash = 44bf1b20204b32dc`, `small_csv_fnv1a = 6ed1bd154ab2aaea`

## 1. Ringkasan Eksekutif & Lingkup Sintetis

**FAKTA:** Proyek `day022c_catasto_cpp` mengimplementasikan simulasi federasi pendaftaran tanah dan sengketa batas sintetis (*Catasto*, konsep **S42**) pada skala `11e15` (`1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario, `1.039.380` pasangan berarah per skenario, `630` tick, dan `165` tahap) dalam **C++20** pustaka standar murni.

**BATAS MODEL:** Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis untuk menelaah interaksi antara kualitas batas, kapasitas mediasi/pengadilan, dan anggaran kantor pertanahan; bukan data pertanahan, hukum agraria, prosedur kantor pertanahan, atau putusan pengadilan dunia nyata.

**HASIL:** Dari `15` kriteria a priori di `outputs/day022c/results.json`, **`12` berstatus `tercapai`**, **`1` berstatus `sebagian`** (`C15_PortabilityAndLogicLines`, karena paritas `-O0` vs `-O2` dan salinan `/tmp` hanya dijalankan di luar jalur biner `finalize` sebagai `selftest_only` meski baris logika non-katalog mencapai `3.117 >= 3.071`), dan **`2` berstatus `belum tercapai`** secara jujur (`C11_NoConstantMetrics` karena `budget_deficit_unit` bernilai `0` pada seluruh skenario; serta `C13_CRNHypothesesPlacebo` karena hanya `H2_POL3_SurveyBiasByTerrain` yang lulus sementara `H1` dan `H3` gagal ambang).

## 2. Pembeda Domain S42 & Audit Duplikasi

**FAKTA:** Pencarian duplikasi pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` untuk kata kunci `pendaftaran tanah`, `sengketa batas`, `sertifikat`, `cadastre`, `land registry`, `mediasi`, `catasto`, `RuralParcels`, `UrbanParcels`, `ForestParcels`, dan `CoastalParcels` tidak menemukan sesi `S42` lain. Kemunculan kata `sertifikat` di `day013d` (sertifikat emisi) dan `mediasi` di `day021b` (mediasi sengketa gembala) berada pada domain yang sama sekali berbeda.

**Pembeda dari pembanding:**
- Terhadap `day021b_allmend_cpp` (C++, `89,3%` baris logika domain-spesifik) dan `day020b_annona_cpp` (C++, `90,6%` baris logika domain-spesifik): *Catasto* tidak memakai struktur modul, skema CSV, maupun dinamika lumbung/padang gembala; seluruh metrik (`overlap_area_ratio`, `boundary_error_ratio`, `court_case_unit`, `smallholder_filing_ratio`, `duplicate_title_unit`) dan graf batas persil dibangun khusus untuk S42.
- Terhadap `day022b_hutong_go` (Go, S47): *Catasto* memodelkan pendaftaran persil, galat batas bergantung medan, eskalasi mediasi ke pengadilan, dan neraca anggaran, alih-alih penjalaran api kota padat.

## 3. Arsitektur Registry & Graf Pertanahan Eksplisit

**FAKTA:** `build_cadastral_registry` (`src/registry.cpp`) membangkitkan tepat `330` peran (`22` keluarga × `15` peran), `30` ekosistem (`RuralParcels`, `UrbanParcels`, `ForestParcels`, `CoastalParcels` ditambah `26` komponen sintetis seperti `LandOffices`, `SurveyorGuilds`, `MediationCenters`, `LandCourts`, `BoundaryMarkers`, `TitleInsurers`), dan `1.020` entitas (`ENT_0000`–`ENT_1019`, `34` entitas per ekosistem). Setiap peran dipakai minimal `3` kali (`unused = 0`, `min_role_usage = 3`), dan setiap entitas terpetakan deterministik ke `10` klaster (`K0`–`K9`).

**ASUMSI:** Topologi interaksi dibentuk oleh graf pertanahan eksplisit (`classify_route_kind`) yang menghubungkan persil bertetangga (`shared_boundary`), tautan kantor pertanahan (`certificate_link`), meja pengaduan (`complaint_route`), pusat mediasi (`mediation_route`), dan pengadilan pertanahan (`court_route`), bukan pasangan acak berbasis hash.

## 4. Tiga Neraca Independen & Akuntansi Diskret

**FAKTA:** Seluruh unit akuntansi (`area-unit`, `case-unit`, `budget-unit`, dan `tick` selama `3` musim = `630` tick) dihitung dari proses masing-masing tanpa residu paksa:
1. **Neraca Luas Terdaftar:** `registered_area_unit = clean_area_unit + disputed_open_area_unit + resolved_area_unit + voided_area_unit` (`ledger_failures = 0` pada `97.200` skenario).
2. **Neraca Perkara:** `opened_case_unit = mediated_resolved_case_unit + court_resolved_case_unit + withdrawn_case_unit + pending_final_case_unit` (eskalasi ke pengadilan adalah transfer internal).
3. **Neraca Anggaran:** `initial_budget_unit + fee_income_unit = survey_cost_unit + mediation_cost_unit + court_cost_unit + admin_cost_unit + final_budget_unit`.

## 5. Mekanisme Inti, Distribusi, & Grid Skenario

**ASUMSI:** Grid faktorial penuh `10` gangguan (`D0`–`D9`) × `9` rezim klaim (`CLM_0`–`CLM_8`) × `5` kualitas data (`DAT_0`–`DAT_4`) × `4` kapasitas (`CAP_0`–`CAP_3`) × `6` aturan penanganan (`RULE_0`–`RULE_5`) × `9` kebijakan (`POL_0`–`POL_8`) menghasilkan `97.200` skenario. Distribusi sintetis meliputi lognormal untuk luas persil, Beta untuk galat batas, Weibull untuk umur patok, Poisson untuk kedatangan klaim, Gamma untuk durasi mediasi, kategorikal untuk metode ukur, serta Lomax berekor berat untuk biaya pengadilan.

## 6. Audit All-Pairs, Bitmap, & Anti-Alokasi Hot-Loop

**FAKTA:** `evaluate_all_pairs` (`src/pairs.cpp`) memindai `1.039.380` pasangan berarah (`1020 × 1019`) per skenario menggunakan `EntitySoA` dan bitmap `16.257` kata `uint64_t` yang dipra-alokasikan per worker. Pengukuran `operator new` di `tests/selftest.cpp` membuktikan `loop_allocs = 0`. Uji lubang sengaja (`inject_hole_i=3, j=17`) menghasilkan `missing_pairs = 1`, dan perubahan atribut entitas menggeser `mean_pair_score` secara terukur. Pada seluruh `97.200` skenario, `self_pairs = 0` dan `missing_pairs = 0`.

## 7. Hasil CRN Kebijakan, Hipotesis H1–H3, Interaksi, & Plasebo

**HASIL:** Kedelapan tuas intervensi (`POL_1`–`POL_8`) aktif mengubah metrik domain dibanding `POL_0_Control` (`mean_court_case_unit = 11,5100`, `mean_boundary_error_ratio = 0,212280`, `mean_survey_cost_unit = 954,13`):
- **`H1_POL2_MediationCourtTime` (`belum tercapai`):** pada `D8`, `POL_2` menurunkan perkara pengadilan sebesar **`47,96%`** (melampaui ambang `>= 10%`), tetapi `resolution_time_tick` justru **turun `30,34%`** (`27,82 -> 19,35` tick, alih-alih naik `>= 5%`) karena pengalihan perkara dari antrean pengadilan yang jauh lebih lambat ke mediasi mempercepat penyelesaian total meski durasi mediasi sendiri dikalikan `1,18x`.
- **`H2_POL3_SurveyBiasByTerrain` (`tercapai`, pembalikan tanda menurut medan):** `POL_3` menurunkan `boundary_error_ratio` pada persil terbuka (`RuralParcels` & `UrbanParcels`) sebesar **`21,44%`** (`>= 8%`), namun menaikkan `boundary_error_ratio` pada `ForestParcels` & `CoastalParcels` sebesar **`26,56%`** (`>= 3%`), $t = -103,53$, $d = -0,9962$, non-hampa.
- **`H3_POL5_FeeWaiverAccessBudget` (`belum tercapai`):** pada `D3`, `POL_5` menaikkan `smallholder_filing_ratio` sebesar **`7,81%`** (`>= 6%`), namun kenaikan `budget_deficit_unit` bernilai **`0,00%`** karena anggaran awal `CAP_0..CAP_3` (`18.000`–`48.000`) tetap bersaldo positif pada seluruh skenario.
- **Interaksi `POL_2 × POL_6`:** `pol2_effect_court = -3,7167`, `pol6_effect_court = +1,5583`, gabungan `-3,7167`, sehingga `interaction_gap_court = -1,5583` (mediasi wajib menyerap tambahan sengketa formal dari `POL_6`).
- **Plasebo Negatif:** pada jalur label-nol identik bit-demi-bit (`zero_label_bit_identical = true`, `mean_diff_court = 0,000000e+00`, `significant = false`).

| Kriteria | Status | Nilai Terukur | Ambang |
|---|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `sc=97200 stages=165` | `exact 11e15 dimensions` |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3` | `unused=0 min>=3` |
| `C03_AllPairsBitmap` | `tercapai` | `pair_fail=0 self=0 hole=true sens=true` | `fail=0 self=0 hole=true sens=true` |
| `C04_ReferenceTrace` | `tercapai` | `trace_valid=true records=23040` | `trace_valid=true` |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` | `ledger_fail=0` |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0` | `non_finite=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=5/5` | `fixtures=5/5` |
| `C08_EcosystemDistinctness` | `tercapai` | `distinct=30/30` | `30/30 distinct` |
| `C09_DeterminismParity` | `tercapai` | `run_eq=true parity=true` | `run1==run2 and parity=true` |
| `C10_OutputScaleTargets` | `tercapai` | `rows=97200 svg=6555 types=6 man=127050` | `rows=97200 svg>=6555 man>=127020` |
| `C11_NoConstantMetrics` | `belum tercapai` | `constant_columns=1` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `vacuous_flags=0 probes=3/3` | `vacuous_flags=0 probes=3/3` |
| `C13_CRNHypothesesPlacebo` | `belum tercapai` | `active=9/9 hyp=1/3 placebo_bit=true` | `9/9 active, 3/3 hyp, placebo_bit=true` |
| `C14_ArchiveAndSpecLock` | `tercapai` | `archive=true hash_len=64` | `archive=true hash_len=64` |
| `C15_PortabilityAndLogicLines` | `sebagian` | `port=selftest_only allocs=0 non_cat=3117` | `port=true allocs=0 non_cat>=3071` |

## 8. Skala Output, Visualisasi SVG, & Performa Runtime

**HASIL:**
- **Arsip CSV & Trace:** `outputs/day022c/scenarios_all.csv.gz` (`3,1 MB`, `97.200` baris), `60` sampel `sc_00000.csv`–`sc_00059.csv`, dan `trace_sentinel_022c.csv.gz` (`410 KB`, `23.040` rekaman).
- **SVG & Manifest:** `6.555` berkas SVG unik (`6` jenis grafik: diagram alir sengketa, peta panas tumpang tindih, kurva antrean pengadilan, bar galat batas per medan, bar biaya survei per kebijakan, dan distribusi benchmark `30` ekosistem) berukuran `634`–`2.100` byte (median `1.181` byte), dibundel ke `svgs_all.tar.gz` (`384 KB`), dengan `127.050` entri manifest logis (`>= 127.020`).
- **Performa:** pada mesin `arm64` (`Apple clang 16.0.0`, `8` worker), Run 1 selesai dalam `63,191` detik (`sim_seconds = 61,689`), Run 2 dalam `61,363` detik (`sim_seconds = 59,785`), puncak memori RSS `33.456.128` byte (`~31,9 MiB`), jauh di bawah batas `15` menit.

## 9. Landasan Teori & Mekanisme Domain (`36` Butir Unik)

1. **Inisialisasi Seed SplitMix64 untuk Aliran Kadastral (`SplitMix64::next`, `src/rng.cpp`)**: Memetakan seed skenario CRN menjadi empat kata keadaan `xoshiro256++` bebas korelasi bit awal.
2. **Generator Utama xoshiro256++ Bebas Keadaan Bersama (`Xoshiro256PP::next`, `src/rng.cpp`)**: Menghasilkan bilangan acak 64-bit independen per worker tanpa kontensi mutex antar-thread.
3. **Pelindung Kontraksi FMA pada Jalur Hash (`mul_no_fma`, `src/rng.cpp`)**: Menahan penyatuan perkalian-penjumlahan titik-ambang dengan atribut `noinline` agar paritas `-O0` dan `-O2` terjaga.
4. **Transformasi Lognormal Luas Persil (`Xoshiro256PP::lognormal`, `src/rng.cpp`)**: Memodelkan distribusi luas bidang tanah yang menceng kanan antara petani kecil dan korporasi.
5. **Transformasi Beta Galat Batas Relatif (`Xoshiro256PP::beta`, `src/rng.cpp`)**: Membatasi fraksi galat pengukuran batas dalam interval `(0, 1)` berbasis dua peubah Gamma independen.
6. **Distribusi Weibull Umur Patok Batas (`Xoshiro256PP::weibull`, `src/rng.cpp`)**: Menangkap keausan patok fisik lintas waktu yang memperbesar ketidakpastian batas antar-musim pendaftaran.
7. **Distribusi Lomax Biaya Perkara Berekor Berat (`Xoshiro256PP::lomax`, `src/rng.cpp`)**: Merepresentasikan lonjakan biaya litigasi pertanahan yang sesekali menguras kas kantor pertanahan.
8. **Pencacahan Kedatangan Klaim Poisson (`Xoshiro256PP::poisson`, `src/rng.cpp`)**: Memodelkan jumlah pendaftaran persil per blok waktu di bawah sembilan rezim kedatangan `CLM_0`–`CLM_8`.
9. **Pemilihan Metode Ukur Kategorikal (`Xoshiro256PP::categorical`, `src/rng.cpp`)**: Mengalokasikan metode rantai-ukur, total station, sketsa komunitas, atau drone/satelit sesuai kebijakan aktif.
10. **Derau Pasangan Deterministik Berbasis Hash (`pair_hash_noise`, `src/rng.cpp`)**: Menyuntikkan gangguan simetris-terarah unik bagi setiap pasangan berarah `(i, j, scenario_id)` tanpa tabel acak raksasa.
11. **Konstruksi 330 Peran Kadastral dari 22 Keluarga (`build_cadastral_registry`, `src/registry.cpp`)**: Menurunkan peran dari aturan keluarga dan tingkat otoritas secara ringkas saat runtime.
12. **Pemetaan 30 Ekosistem & 10 Klaster Deterministik (`eco_terrain_kind`, `src/registry.cpp`)**: Mengelompokkan `1.020` entitas ke klaster geografis-institusional deterministik tanpa pengacakan hash.
13. **Klasifikasi Rute Graf Pertanahan (`classify_route_kind`, `src/registry.cpp`)**: Membedakan jalur proses `shared_boundary`, `certificate_link`, `complaint_route`, `mediation_route`, `court_route`, dan `no_process_route`.
14. **Pendaftaran Persil dan Pembebasan Tarif Petani Kecil (`register_parcel`, `src/parcel.cpp`)**: Mencatat luas persil ke `AreaLedger`, memicu duplikasi sertifikat, serta menghitung tarif dan biaya survei.
15. **Evaluasi Galat Batas Bergantung Medan (`compute_boundary_error`, `src/boundary.cpp`)**: Menggabungkan kualitas arsip `DAT_0`–`DAT_4`, umur patok, metode ukur, dan efek terbalik `POL_3` antara lahan terbuka vs hutan/pesisir.
16. **Deteksi Tumpang Tindih dan Ambang Pengaduan (`detect_overlap`, `src/boundary.cpp`)**: Mengonversi galat batas dan duplikasi sertifikat menjadi rasio tumpang tindih serta memindahkan luas bersih ke `disputed_open_area_unit`.
17. **Penentuan Skor Prioritas Antrean Perkara (`compute_priority_score`, `src/dispute.cpp`)**: Mengimplementasikan enam fungsi prioritas berbeda (`FirstFiled`, `LargestAreaFirst`, `OldestCaseFirst`, `ProtectSmallholders`, `MediationFirst`, `CostMinimizing`).
18. **Mediasi Sengketa dan Durasi Gamma (`open_and_mediate_dispute`, `src/dispute.cpp`)**: Menilai peluang penyelesaian mediasi berdasar kedekatan klaim, keahlian ekosistem, dan kebijakan `POL_2`/`POL_6`.
19. **Eskalasi Internal ke Slot Pengadilan Terbatas (`escalate_to_court`, `src/dispute.cpp`)**: Memindahkan perkara gagal mediasi tanpa pencatatan ganda, memodelkan penarikan perkara, pembatalan sertifikat, dan kerugian pemilik.
20. **Akuntansi Aliran Anggaran Kantor Pertanahan (`apply_tick_budget_flows`, `src/budget.cpp`)**: Memperbarui pendapatan biaya pendaftaran dan empat pos pengeluaran secara independen untuk menjaga residu nol.
21. **Dekoding Koordinat Grid 97.200 Skenario (`decode_scenario`, `src/model.cpp`)**: Memetakan indeks linier skenario ke enam dimensi faktorial (`10 × 9 × 5 × 4 × 6 × 9`) secara deterministik.
22. **Common Random Numbers Lintas Sembilan Kebijakan (`scenario_crn_seed`, `src/model.cpp`)**: Menyamakan aliran acak dasar antar-kebijakan pada sel `(D, CLM, DAT, CAP, RULE)` yang identik untuk memisahkan efek intervensi.
23. **Simulasi Dinamika Tiga Musim 630 Tick (`simulate_scenario`, `src/model.cpp`)**: Mengintegrasikan gangguan musiman (`D1`–`D9`), antrean mediasi/pengadilan, tiga neraca, dan rekam jejak sentinel.
24. **Tabel Entitas Struct-of-Arrays untuk Cache L2 (`build_entity_soa`, `src/pairs.cpp`)**: Menyusun atribut entitas dan matriks rute `1020 × 1020` secara kontigu guna meminimalkan cache miss di hot-loop.
25. **Audit Cakupan All-Pairs Berbasis Bitmap 64-Bit (`evaluate_all_pairs`, `src/pairs.cpp`)**: Memverifikasi `1.039.380` pasangan berarah per skenario, mendeteksi lubang terinjeksi, serta memastikan `self_pairs = 0` dan `loop_allocs = 0`.
26. **Partisi Statis Multi-Thread dengan Penggabungan Terurut (`run_scenario_batch`, `src/scenarios.cpp`)**: Membagi rentang skenario ke `1/2/4/8` `std::thread` dan menggabungkan hasil berurutan menurut `scenario_id`.
27. **Benchmark Pembanding 30 Ekosistem (`run_ecosystem_benchmarks`, `src/scenarios.cpp`)**: Mengisolasi profil kontrol per ekosistem untuk memastikan `30/30` ekosistem memiliki perilaku terukur yang berbeda.
28. **Verifikasi Lima Fixture Hitung Tangan (`run_hand_calculated_fixtures`, `src/audit.cpp`)**: Menguji galat batas, deteksi tumpang tindih, mediasi/eskalasi, biaya perkara, dan konservasi ketiga neraca.
29. **Detektor Statistik Hampa Tiga Probe Terisolasi (`run_vacuous_detector_probes`, `src/audit.cpp`)**: Menjamin kondisi `|t| > 1e3`, `|d| > 50`, atau `se < 1e-6` selalu tertangkap sebagai flag `hampa`.
30. **Audit Kolom Metrik Konstan (`count_constant_metric_columns`, `src/audit.cpp`)**: Memeriksa variasi `15` metrik domain di seluruh `97.200` skenario dengan mengecualikan kolom bukti audit.
31. **Uji Hipotesis Berpasangan CRN dan Pembalikan Medan (`evaluate_hypotheses`, `src/stats.cpp`)**: Menghitung selisih berpasangan, `se`, `t_stat`, dan `cohens_d` untuk `H1`, `H2` (pembalikan tanda medan), dan `H3`.
32. **Uji Interaksi Kebijakan Mediasi dan Dewan Adat (`evaluate_pol2_pol6_interaction`, `src/stats.cpp`)**: Mengukur kesenjangan non-aditif antara gabungan `POL_2 × POL_6` dan penjumlahan efek tunggalnya.
33. **Verifikasi Plasebo Acak Label Sengketa Pertanahan (`evaluate_placebo_control`, `src/stats.cpp`)**: Memastikan pengacakan label kebijakan pertanahan tidak memicu selisih palsu terhadap jumlah perkara pengadilan ketika urutan PRNG pendaftaran dipertahankan.
34. **Generator Enam Tipe Grafik SVG Unik (`generate_svg_suite`, `src/report_svg.cpp`)**: Menghasilkan `6.555` berkas SVG valid dengan ragam struktur tag (`<polygon>`, `<path>`, `<rect>`, `<polyline>`, `<circle>`) dan hash FNV-1a unik.
35. **Eksekusi 165 Tahap dan Manifest Logis (`execute_all_stages`, `src/stages.cpp`)**: Mencatat penyelesaian `S001`–`S165` dan `127.050` entri manifest nyata di seluruh artefak simulasi.
36. **Penghitung Baris Produksi Non-Katalog & Evaluasi Terpadu (`count_production_lines`, `src/output.cpp`)**: Menghitung baris logika produksi (`src/` dan `include/` di luar `tests/`) serta memetakan nilai terukur ke status kriteria tanpa literal boolean.

## 10. Verifikasi, Portabilitas, & Deviasi

**FAKTA:**
- `make selftest` (`tests/selftest.cpp`, `1` `int main(`): lulus (`loop_allocs=0`, `fixtures=5/5`, `probes=3/3`, lubang `missing_pairs=1`, sensitivitas pasangan, paritas `1` vs `4`, plasebo bit-identik).
- Build `-O2` dan `-O0` bersih (`0` peringatan), `grep -rnE "_distribution|std::fma|random_device" src include` kosong, dan uji salinan `/tmp/catasto_test` lulus dengan `small_csv_fnv1a = 6ed1bd154ab2aaea` identik bit-demi-bit antara `-O0` dan `-O2`.
- `merge_scenarios.py verify 022c` (`rows: 97200, sample_mismatch: 0`) dan `bundle_svgs.py verify 022c` (`files: 6555, mismatch: 0`) keduanya keluar `0`.
- `scripts/check_project_standard.py --kind sim --lang cpp projects/cpp/day022c_catasto_cpp`: `0` pelanggaran dan `0` peringatan `SIM-THEORY-DUP`.

**Deviasi yang dicatat:**
1. **Ketidaksesuaian teks prompt lama vs prasyarat aktual:** Teks pemeriksaan awal prompt menyebut `day021o` (sesi `153`) dan "sesi 21p", sedangkan prasyarat Langkah 0 dan metadata repo aktual adalah `day022b` (sesi `156`), sehingga seluruh artefak dan commit merujuk `day022c` (sesi `157`).
2. **Kegagalan jujur `C11` dan `C13` (`H1`, `H3`):** Sesuai prinsip pelaporan jujur tanpa mengubah `SPEC.md` terkunci, `C11` dilaporkan `belum tercapai` (`budget_deficit_unit` konstan `0` karena `initial_budget` tidak pernah habis) dan `C13` dilaporkan `belum tercapai` (`H2` lulus, sedangkan `H1` mencatat penurunan waktu `-30,34%` alih-alih kenaikan dan `H3` mencatat kenaikan defisit `0,00%`).
3. **Status `sebagian` pada `C15`:** Portabilitas `-O0` vs `-O2` dan `/tmp` hanya dijalankan di luar biner `finalize` (`port=selftest_only`), sehingga `C15` dilaporkan `sebagian`.

## 11. Berkas Terlacak & Ringkasan Audit Akhir

- **Berkas terlacak dalam folder proyek:** `35` berkas (`<= 60`).
- **Baris logika produksi (`src/` + `include/`, tanpa `tests/`):** `logic_lines_total = 3.271`, `logic_lines_catalog = 154`, `logic_lines_non_catalog = 3.117` (`>= 3.071`), `total_lines = 3.757`.
- **Kesimpulan:** Implementasi *Catasto* (`day022c`) memenuhi seluruh syarat skala `11e15`, determinisme lintas-worker/optimasi, keragaman kode (`89,3%`–`90,6%` domain-spesifik), dan verifikasi arsip, dengan pelaporan status kriteria apa adanya (`12` `tercapai`, `1` `sebagian`, `2` `belum tercapai`).
