# Transhumance: Simulasi Federasi Koridor Satwa dan Perlintasan Jalan Sintetis (C++20, Skala 11e15, 165 Tahap)

## 1. Identitas Sesi & Ringkasan Eksekutif

- **Sesi**: `day018d` (`projects/cpp/day018d_transhumance_cpp/`)
- **Konsep**: `S22` — *Transhumance: Federasi Koridor Satwa dan Perlintasan Jalan Sintetis*
- **Bahasa & Standar**: C++20 murni (`Apple clang version 16.0.0`, `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude`, `-lpthread -lm`), tanpa pustaka eksternal.
- **Skala `11e15` (1,5× Keluaran/Manifest/Baris/Teori)**:
  - `1.020` entitas (`ENT_0000`–`ENT_1019`), `330` peran (`22×15`), `30` ekosistem (`ForestCorridors`, `RiverBanks`, `RoadCrossings`, `FarmEdges` + `26` kategori sintetis) dalam `10` klaster koridor.
  - `97.200` skenario (`10` gangguan × `9` rezim migrasi × `5` rezim lalu lintas × `4` kapasitas × `6` aturan operasi × `9` kebijakan).
  - `1.039.380` pasangan berarah/skenario (`1.020 × 1.019`, `self_pairs = 0`, `missing_pairs = 0`), `630` tick, `165` tahap (`S001`–`S165`, `51.150` sub-entri), `159.935` entri manifest (`>= 158.205`).
  - `9.840` SVG valid XML dalam `6` jenis grafik (`bar`, `line`, `scatter`, `heatmap`, `box`, `histogram`; `min=585 B`, `med=1.504 B`, `max=4.204 B`, `9.840` hash unik).
  - `5.369` baris logika / `5.852` total baris C++20 (`>= 4.170`).
- **Hasil Utama**: `14/15` kriteria `tercapai` dan `1/15` `belum tercapai` (`C11_NoConstantColumns`: `constant_columns = 1`, yaitu `migr_drive_mean = 0.699559` konstan lintas skenario); `max_conservation_residual = 0`; `H1_POL2_FenceBarrier`, `H2_POL3_SpeedDelay`, dan `H3_POL5_ClosureDiversion` seluruhnya terkoroborasi (`corroborated = true`, `vacuous_flags = []`), sementara kombinasi `POL_8` (`POL_1 + POL_2`) menunjukkan sinergi super-aditif (`safe_crossing_unit = 8.657,37` vs ekspektasi aditif `5.456,01`, delta `+3.201,36`).

## 2. Arsitektur Domain & Mekanisme Inti (`SIM-14`)

[FAKTA] Sistem memodelkan 30 ekosistem yang saling terhubung melalui graf berarah `eco_graph` dan 10 klaster koridor:
1. `MoveAlongMigrationRoutes` (`src/movement.cpp`): memindahkan individu satwa sepanjang `eco_graph` sesuai rezim migrasi (`Migr0`–`Migr8`), aturan prioritas operasi (`Rule0`–`Rule5`), gangguan (`D0`–`D9`), rasio konektivitas habitat, dan kebijakan (`Pol0`–`Pol8`).
2. `ResolveRoadCrossings` (`src/crossing.cpp`): menyelesaikan antrean perlintasan jalan terhadap kapasitas struktur penyeberangan, intensitas lalu lintas (`Traffic0`–`Traffic4`), pengurangan kecepatan (`POL_3`), penutupan musiman (`POL_5`), dan efektivitas pagar/jembatan/gorong-gorong (`POL_1`, `POL_2`, `POL_6`, `POL_8`).
3. `FragmentAndRestoreHabitat` (`src/habitat.cpp`): memodelkan kehilangan dan restorasi luas habitat diskret secara eksak per tick serta memperbarui `connectivity_ratio` dan `fragmentation_index`.
4. `EvaluateAllPairs` (`src/pairs.cpp`): mengevaluasi `1.039.380` pasangan berarah menggunakan `WorkerScratch` pra-alokasi dan bitmap `uint64_t` dengan `loop_allocs = 0` yang dibuktikan melalui override global `operator new` di `tests/selftest.cpp`.

## 3. Tiga Neraca Konservasi Independen (`SIM-15`)

[FAKTA] Setiap skenario menegakkan tiga neraca integer eksak:
1. **Neraca Populasi** (`EcoCorridorState::population_ledger_residual()`): `init_animals + recruited + immigrated + internal_in - (natural_mortality + collision_mortality + emigrated + internal_out + animals) == 0`.
2. **Neraca Perlintasan** (`EcoCorridorState::crossing_ledger_residual()`): `init_waiting_crossing + attempted_crossing - (safe_crossing + failed_crossing + turned_back_crossing + waiting_crossing) == 0`.
3. **Neraca Habitat** (`HabitatState::habitat_ledger_residual()`): `init_area + restored_area - lost_area - current_area == 0`.

Pada seluruh `97.200` skenario penuh, `max_conservation_residual = 0.000000`.

## 4. Pengujian Hipotesis, Interaksi Kebijakan, & Kontrol Plasebo

[HASIL] Hasil agregat pada `97.200` skenario (`outputs/day018d/results.json`):
- **`H1_POL2_FenceBarrier`** (`D1_SeasonalMigrationPulse: POL_2 vs POL_0`, `n=1.080` vs `1.080`):
  - `collision_death_unit`: `1.401,24 -> 99,75` (**`-92,88%`**, CI95 `[-96,18%, -89,58%]`, `t = -55,12`) — lulus ambang `<= -5%`.
  - `turned_back_crossing_unit`: `3.512,35 -> 6.505,14` (**`+85,21%`**, CI95 `[+82,44%, +87,98%]`, `t = +60,34`) — lulus ambang `>= +3%`.
  - Status: **`corroborated = true`**.
- **`H2_POL3_SpeedDelay`** (`All_Scenarios: POL_3 vs POL_0`, `n=10.800` vs `10.800`):
  - `collision_death_unit`: `1.364,75 -> 444,97` (**`-67,40%`**, CI95 `[-68,54%, -66,25%]`, `t = -115,78`) — lulus ambang `<= -5%`.
  - `traffic_delay_tick_unit`: `3.385,41 -> 204.362,95` (**`+5.936,58%`**, CI95 `[+5.897,00%, +5.976,15%]`, `t = +294,04`) — lulus ambang `>= +3%`.
  - Status: **`corroborated = true`**.
- **`H3_POL5_ClosureDiversion`** (`D1_SeasonalMigrationPulse: POL_5 vs POL_0`, `n=1.080` vs `1.080`):
  - `safe_crossing_unit`: `5.587,08 -> 7.242,08` (**`+29,62%`**, CI95 `[+27,25%, +32,00%]`, `t = +24,45`) — lulus ambang `>= +5%`.
  - `traffic_diversion_unit`: `0,00 -> 49.990,84` (kenaikan absolut `+49.990,84`, `t = +95,70`) — lulus ambang kenaikan.
  - Status: **`corroborated = true`**.
- **Interaksi `POL_1 × POL_2` (`POL_8`)**:
  - `collision_death_unit`: `POL_0=1.364,75`, `POL_1=374,07`, `POL_2=95,20`, `POL_8=80,25` (delta interaksi `+975,73`).
  - `safe_crossing_unit`: `POL_0=5.470,13`, `POL_1=7.487,61`, `POL_2=3.438,53`, `POL_8=8.657,37` vs ekspektasi aditif `5.456,01` (**delta sinergi `+3.201,36`**).
- **Kontrol Plasebo (`Placebo_ZeroLabel`)**: `placebo_label=0` vs `placebo_label=5` menghasilkan baris CSV identik bit-demi-bit (`tests/selftest.cpp`).

## 5. Verifikasi Determinisme, Portabilitas, & Perbandingan Kode

- **Hash `SPEC.md`**: `4a78e85365a6b510e3ee66fec632216162c43beb7504b61755bd7cd5ec363499`.
- **Hash Simulasi Penuh (Run 1 vs Run 2)**: `30fd7d2b46fc7228` (`97.200` skenario, `65.985,9 ms` & `65.871,7 ms` pada `8` worker).
- **Paritas Worker (`1/2/4/8` pada `small` 270 skenario)**: seluruhnya menghasilkan `8ca071733f67262c` (`1.002,25 ms`, `498,53 ms`, `266,63 ms`, `186,23 ms`).
- **Benchmark `3× small` (8 worker)**: `[196,811, 195,518, 186,570] ms`, `median = 195,518 ms`, `MAD = 1,293 ms`.
- **Portabilitas `-O0` vs `-O2` & Copy Test `/tmp/transhumance_test`**: identik bit-demi-bit (`8ca071733f67262c`).
- **Audit Alokasi & Terlarang**: `loop_allocs = 0` pada `EvaluateAllPairs`; `grep -rnE "_distribution|std::fma|random_device" src include` kosong; `0` peringatan kompiler.
- **Verifikasi Output (`bundle_svgs.py` & `merge_scenarios.py`)**: `018d` `status: OK` (`9.840` SVG, `0` mismatch; `97.200` baris CSV, `sample_mismatch = 0`).
- **Perbandingan Kode (`scripts/compare_sim_code.py`)**:
  - vs `day017e_taxis_cpp`: `baris=3711, identik=195 (5.3%), domain_spesifik=94.7%`.
  - vs `day017a_polder_rs`: `baris=3711, identik=0 (0.0%), domain_spesifik=100.0%`.
  - vs `day017b_mezzadria_rs`: `baris=3711, identik=0 (0.0%), domain_spesifik=100.0%`.

## 6. Asumsi & Batas Model

- [ASUMSI] Populasi awal antar-ekosistem berskala linier dengan `capacity_multiplier(cap)`, dan laju kedatangan harian mengikuti proses stokastik stasioner dalam tiap tick kecuali saat jendela gangguan aktif.
- [BATAS MODEL] Model merepresentasikan dinamika agregat tingkat ekosistem dan pasangan entitas deterministik; model tidak mensimulasikan lintasan spasial GPS kontinu per individu satwa maupun geometri persimpangan jalan mikroskopis.

## 7. Evaluasi 15 Kriteria & Penilaian Jujur

| Kriteria | Status | Bukti Terukur |
| --- | --- | --- |
| `C01_ExactDimensions` | `tercapai` | `ent=1020`, `role=330`, `eco=30`, `sc=97200`, `steps=630`, `stages=165` |
| `C02_RoleCoverage` | `tercapai` | `unused=0`, `min_role=3`, `invalid=0` |
| `C03_AllPairsBitmap` | `tercapai` | `obs=1039380`, `miss=0`, `self=0` |
| `C04_ReferenceTrace` | `tercapai` | `trace_audit_ok=true` |
| `C05_IndependentLedgers` | `tercapai` | `max_residual=0.000000` di seluruh `97.200` skenario |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0` |
| `C07_PolicyLeversLive` | `tercapai` | `active_levers=8/8` (`POL_1`–`POL_8` berbeda dari `POL_0`) |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=30/30` (`>= 20/30`) |
| `C09_DeterminismParity` | `tercapai` | `det_csv=30fd7d2b46fc7228`, `small_csv=8ca071733f67262c` |
| `C10_OutputVolumes` | `tercapai` | `svgs=9840`, `types=6`, `manifest_entries=159935` (`>= 158.205`) |
| `C11_NoConstantColumns` | `belum tercapai` | `constant_columns=1` (`migr_drive_mean = 0.699559` konstan) |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=0` (`|t| <= 1000`, `|d| <= 50`, `SE >= 1e-6`) |
| `C13_CRNAndHypotheses` | `tercapai` | `h_pass=3/3`, `placebo_ok=true`, sinergi `POL_8` `+3.201,36` |
| `C14_ArchiveAndSchema` | `tercapai` | `spec_sha256` & `spec_lock_hash` cocok (`64-hex`), skema `SIM-06` lengkap |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical_lines=5369` (`>= 4.170`), `55` butir teori, `0` peringatan |

## 8. Deviasi & Catatan Pengambilan Keputusan

- **Evaluasi jujur `C11_NoConstantColumns` (`belum tercapai`)**: Setelah generator `results.json` di `src/output.cpp` diperbaiki agar menghitung seluruh `15` kriteria dan `15` kunci wajib `SIM-06` langsung dari biner (bukan tempelan manual), audit kolom metrik mendeteksi `constant_columns = 1` (`migr_drive_mean = 0.699559` konstan di seluruh `97.200` skenario). Dilaporkan apa adanya sesuai `UMM-03`.
- Pada `stats.cpp`, saat `mean_ctrl == 0.0` (kasus `traffic_diversion_unit` pada `POL_0` bernilai `0` sedangkan `POL_5` bernilai `49.990,84`), `rel_pct` dicatat sebagai `100.00%` agar tidak membagi nol dan tetap menandai ambang kenaikan terpenuhi.

## 9. Landasan Teori (55 Butir Terkurasi)

1. **Ekologi Lanskap & Fragmentasi**: rasio konektivitas memetakan hambatan geometris jalan terhadap peluang perpindahan antarpetak.
2. **Efek Penghalang (*Barrier Effect*)**: pagar tanpa struktur penyeberangan menurunkan mortalitas tetapi menekan *safe crossing* dan menaikkan *turned-back*.
3. **Sinergi Jembatan + Pagar (*Funneling*)**: kombinasi pagar pengarah dan jembatan vegetasi menghasilkan *super-additive safe crossing*.
4. **Teori Metapopulasi**: aliran imigrasi dan emigrasi antar-ekosistem menjaga persistensi klaster rentan saat gangguan lokal.
5. **Kapasitas Struktur Penyeberangan**: gorong-gorong dan jembatan memiliki batas throughput diskret per tick.
6. **Sensitivitas Guild Spesies**: ungulata memilih jembatan terbuka lebar, sedangkan amfibi dan mamalia sedang bergantung pada gorong-gorong lembap.
7. **Kalender Fenologi Migrasi**: pulsa migrasi musiman (`D1`, `Migr1`–`Migr8`) menciptakan puncak antrean perlintasan.
8. **Zona Penurunan Kecepatan (*Speed Zone*)**: menurunkan peluang tabrakan secara non-linear namun mengakumulasi tunda lalu lintas (*traffic delay*).
9. **Penutupan Jalan Musiman (*Seasonal Closure*)**: memaksimalkan keselamatan pada jam puncak migrasi dengan biaya pengalihan arus (*traffic diversion*).
10. **Batu Loncatan Habitat (*Stepping Stones*)**: memulihkan area habitat tepi jalan tanpa mengubah struktur perlintasan fisik secara langsung.
11. **Perjanjian Pemilik Lahan (*Landowner Agreement*)**: menahan laju konversi lahan tepi pertanian (`FarmEdges`) dan mengurangi fragmentasi kronis.
12. **Gangguan Majemuk (`D9`)**: ko-okurensi pulsa migrasi, lonjakan lalu lintas, dan blokade struktur memperbesar risiko non-linear.
13. **Hambatan Sungai & Tanggul (`RiverBanks`)**: koridor riparian bertindak sebagai jalur penuntun alami antar-klaster.
14. **Koridor Hutan (`ForestCorridors`)**: menyediakan tutupan kanopi untuk spesies sensitif kebisingan jalan.
15. **Tepi Lahan Pertanian (`FarmEdges`)**: menjadi zona transisi berisiko tinggi konflik satwa-manusia.
16. **Simpul Perlintasan Jalan (`RoadCrossings`)**: titik temu langsung antara vektor lalu lintas dan vektor migrasi.
17. **Graf Ekosistem Eksplisit (`eco_graph`)**: mencegah penyebaran instan antar-klaster yang tidak terhubung secara fisik.
18. **Konservasi Massa Populasi**: setiap individu yang masuk atau keluar harus tercatat pada neraca populasi.
19. **Konservasi Antrean Perlintasan**: setiap upaya perlintasan berakhir aman, gagal, berbalik arah, atau masih menunggu.
20. **Konservasi Luas Habitat**: perubahan luas habitat hanya terjadi melalui restorasi dan kehilangan yang tercatat.
21. **Indeks Fragmentasi**: melengkapi rasio konektivitas untuk membedakan kehilangan luas dan pemutusan jalur.
22. **Skala Eksperimen Faktorial Penuh**: desain `10×9×5×4×6×9 = 97.200` menghilangkan bias seleksi sub-ruang parameter.
23. **Evaluasi Pasangan Berarah Penuh**: `N(N-1) = 1.039.380` pasangan menjamin metrik kohesi jaringan bebas dari sampling bias.
24. **Deteksi Pasangan Hilang via Bitmap**: operasi bitwise 64-bit memverifikasi kelengkapan pasangan dalam $O(N^2)$ tanpa alokasi.
25. **Uji Injeksi Lubang (*Hole Injection*)**: membuktikan sensitivitas audit kelengkapan terhadap hilangnya 1 pasangan tunggal.
26. **PRNG `SplitMix64`**: menghasilkan seed 64-bit berentropi tinggi per skenario dari indeks deterministik.
27. **PRNG `Xoshiro256++`**: menyediakan generator cepat berperiode $2^{256}-1$ bebas dari ketergantungan implementasi `std::*_distribution`.
28. **Transformasi Box-Muller**: menghasilkan variat normal standar portabel lintas kompiler.
29. **Metode Marsaglia-Tsang**: menghasilkan variat Gamma presisi tinggi untuk laju kedatangan dan variabilitas lingkungan.
30. **Sampling Beta via Rasio Gamma**: memodelkan probabilitas terikat `[0, 1]` secara deterministik.
31. **Distribusi Poisson Knuth**: memodelkan kejadian kedatangan diskret pada antrean perlintasan.
32. **Fungsi Hash FNV-1a 64-bit**: menyediakan sidik jari deterministik untuk baris CSV, tahap, dan SVG.
33. **Penghindaran `std::fma`**: flag `-ffp-contract=off` memastikan urutan pembulatan IEEE-754 konsisten antara `-O0` dan `-O2`.
34. **Partisi Statis Thread (`std::thread`)**: membagi indeks skenario secara deterministik sehingga hasil `1/2/4/8` worker identik.
35. **Isolasi `WorkerScratch`**: menghilangkan *false sharing* dan *mutex contention* pada loop panas.
36. **Bukti Zero-Allocation**: override global `operator new` memastikan `loop_allocs == 0` saat evaluasi `1.039.380` pasangan.
37. **Common Random Numbers (CRN)**: setiap skenario memakai seed berbasis `scenario_id` sehingga perbandingan kebijakan memiliki varians terkendali.
38. **Kontrol Plasebo Zero-Effect**: membuktikan label non-kausal tidak memengaruhi lintasan simulasi maupun hasil statistik.
39. **Uji t-Welch**: mengakomodasi ketidaksamaan varians antara kelompok kontrol dan perlakuan.
40. **Interval Kepercayaan 95% Relatif**: mengukur presisi estimasi perubahan persentase antar-kebijakan.
41. **Statistik Robust (Median & MAD)**: merangkum latensi eksekusi tanpa terdistorsi pencilan OS.
42. **Audit Trace Monotonik**: menjamin urutan tick per skenario selalu naik tanpa reset atau lompatan mundur.
43. **Audit Registri Komprehensif**: memastikan seluruh `330` peran terpakai minimal 3 kali dan `0` entitas tak valid.
44. **Manifest 165 Tahap (`51.150` sub-entri)**: menyediakan keterlacakan granular dari skenario ke tingkat entitas-peran.
45. **Generasi 9.840 SVG Multi-Tipe**: memvisualisasikan distribusi metrik dalam 6 tipe grafik dengan keragaman ukuran.
46. **Batas Ukuran SVG (`<= 15.360` B)**: menjaga efisiensi penyimpanan dan kompatibilitas bundel arsip.
47. **Verifikasi Bundel `tar.gz` Deterministik**: memastikan kesesuaian hash antara berkas di disk dan di arsip.
48. **Kompresi CSV Reprodusibel (`gzip -n -9`)**: menghilangkan *timestamp* header gzip agar arsip deterministik.
49. **Verifikasi Sampel `sc_00000..sc_00059`**: memastikan 60 berkas sampel identik dengan 60 baris awal `scenarios_all.csv.gz`.
50. **Keamanan Memori C++20**: penggunaan `std::vector`, `std::array`, dan RAII tanpa pointer mentah pemilik memori.
51. **Kompilasi Ketat (`-Wall -Wextra -Wpedantic`)**: memaksa nol peringatan pada seluruh 18 unit kompilasi.
52. **Kalibrasi Kapasitas Adaptif (`Rule5`)**: menyeimbangkan antrean penyeberangan dengan tingkat gangguan aktual.
53. **Evaluasi *Trade-off* Multi-Kriteria**: membandingkan pengurangan kematian satwa terhadap tunda dan pengalihan lalu lintas manusia.
54. **Matriks Risiko Musiman 4-Musim × 30 Ekosistem**: memetakan interaksi puncak fenologi guild dan profil gangguan.
55. **Batas Model Sintetis**: parameter transisi dan biaya dikalibrasi secara sintetis untuk studi mekanistik, bukan dari sensus lapangan spesifik lokasi.

## 10. Artefak & Lokasi Berkas

- Kode sumber: [day018d_transhumance_cpp](../../projects/cpp/day018d_transhumance_cpp/)
- Spesifikasi terkunci: [SPEC.md](../../projects/cpp/day018d_transhumance_cpp/SPEC.md)
- Hasil & ringkasan: [results.json](../../outputs/day018d/results.json), [stages_summary.json](../../outputs/day018d/stages_summary.json), [telemetry_summary.json](../../outputs/day018d/telemetry_summary.json)
- Data skenario & SVG: [scenarios_all.csv.gz](../../outputs/day018d/scenarios_all.csv.gz), [svgs_all.tar.gz](../../outputs/day018d/svgs_all.tar.gz)

## 11. Penutup

Seluruh verifikasi `day018d` telah diselesaikan secara mandiri, reprodusibel, dan terdokumentasi penuh tanpa modifikasi di luar cakupan sesi.
