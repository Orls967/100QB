# Changelog

Semua perubahan penting pada project **100QB** dicatat di sini, per hari.
Format mengikuti [Keep a Changelog](https://keepachangelog.com/id/1.1.0/).

## [audit-2026-12-13] — 2026-12-13

### Perbaikan `F-05` Retroaktif (`SIM-10`) pada `16c`, `16e`, `17d`, `17e`

- **Temuan** (audit keseluruhan, `docs/analisis/audit_keseluruhan_2026-12-13.md`): penghitung baris logika keempat proyek ikut memindai berkas uji (`selftest_test.go` / `tests/selftest.cpp`), sehingga `C15_ScopePortabilityDocs` berstatus `tercapai` padahal baris produksi < `2.775`. Pola sama dengan `F-05` (`21b`/`21c`) yang belum diterapkan surut.
- **Kode**: `CountGoLines` (`16c`, `16e`, `17d`) melewati `*_test.go` dan folder `tests/`; `17d` `FinalizeResultsJSON` menghitung ulang baris dari sumber; `17e` `Makefile` tidak lagi memindai `tests/*.cpp` dan `finalize_results_json` memakai hitungan saat build.
- **Hasil** (`results.json` dibangkitkan ulang lewat `finalize`, hash/runtime/RSS tidak berubah): `16c` `2811 → 2735` (`15/15 → 14/15`, `1` `belum tercapai`); `16e` `2782 → 2696` (`14+1s → 13/15`, `1` `sebagian`, `1` `belum tercapai`); `17d` `2806 → 2736` (`15/15 → 14/15`, `1` `belum tercapai`); `17e` `2785 → 2676` (`14+1s → 13/15`, `1` `sebagian`, `1` `belum tercapai`). Tanpa kode pengisi.
- **Dokumen**: errata di dokumen penjelasan dan bagian "Status Kriteria & Catatan Audit" di README keempat proyek.

## [day024g] — 2026-12-13

### Ringkasan Sesi 24g — `Xunhuan` (`day024g_xunhuan_leungli`, Konsep Q45, Quant Penuh 50.000× `24f`) & Audit Ulang Sesi `22a`–`24f`

- **Bagian A — Proyek Baru:** `projects/typescript/day024g_xunhuan_leungli` (TypeScript strict di `Node v24.21.0`, `arm64`, `0` dependensi runtime, hanya `devDependencies` terpin eksak `typescript@5.8.2` & `@types/node@22.13.10`, `27` berkas terlacak `<= 60`, `logic_lines_total = 4.827`, `catalog = 34`, `non_catalog = 4.793`, `theory_items_total = theory_items_unique = 24`, `1` `test(` di `tests/selftest.test.ts`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day024g/results.json`):** `30.375.000.000.000.000.000.000.000` (`3,0375 × 10^{25}`) sel Lapis A **diklasifikasikan secara eksak** lewat solusi `22.500` kelas tak berdimensi `z*`, pemetaan invariansi lokasi-skala OU `b* = θ + z*/s` (`rows_share_class_solution = true`), aritmetika indeks bilangan bulat, dan verifikasi langsung `±3` indeks (`30.375.000.000` baris × `10^{15}` titik `x`, `50.000×` `day024f` dari resolusi `Δx = 10^{-15}` dan sumbu penempatan, `BigInt` melampaui `2^64`), diverifikasi **brute force sel demi sel** dengan polinomial Taylor lokal pada `243.000.000.000` sel (`2.430` jendela × `10^8` sel), ditambah Lapis B LCP Brennan–Schwartz (`12 × 4`) serta Lapis C kebijakan ambang OU MC (`576` konvergensi + `24 × 10^6` lintasan jangkar; `seed = 2026121345`; arsip terlacak `ou_classes.csv.gz` `1.304.227` B, `ou_atlas.csv.gz` `4.653.844` B, `ou_rows_sample.csv.gz` `721.032` B, `bruteforce.csv.gz` `84.380` B, `threshold_numeric.csv.gz` `2.065` B, `mc_policy.csv.gz` `27.470` B). Runtime `1.626,86` dtk (`4` worker; kelas `28,22 s`, klasifikasi `502,97 s` = `66,23 ns/baris` 1-inti, brute force `651,19 s` = `10,72 ns/sel` 1-inti, B `0,031 s`, C `394,44 s`, jangkar `0,264 s`, puncak RSS `690,41` MB, `loop_allocs = 0` proksi GC), `spec_sha256 = ebf7235d6d38db2cd25327a14801852697a40422c8e71ca011d90573e8744638`, `grid_checksum_fnv1a = 50114ad210a6ba50` (identik 2× full run & `6/6` arsip `MTIME=00000000`; paritas worker `1/2/4/8` & `--jitless` vs JIT = `b9b4960abd1f8cc3`).
- **Kriteria (`criteria_summary`):** **`13/14` `tercapai`, `1/14` `belum tercapai` (`K09`: `H7`)**, `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 1,773e-14`, `A2 = 4,340e-15`, `A3 = 2,065e-13`, `A4 = 6,651e-8`, `A5 = 0,9480`, `A6 = 2,1618`, `A7 = 1,6348`, `A8 = 0`, `A9 = 0`, `A10 = 7,201e-13`), `9/10` hipotesis (`H1 = 0` jendela gagal / `62` sel selisih pada `243` miliar sel BF, `H2 = 0`, `H3 = 0`, `H4 = 1,0`, `H5 = 11/12`, `H6 = 0` pada `22.500` kelas, `H8 = 1,0` pada `33,75` juta deret, `H9 = 0` pada `30,375` juta baris `PLB_TIMESCALE`, `H10 = 10/12`), dan klaim utama (`K12`, `main_claim_failed = false`) `tercapai`; `H7 = 33/2.196` (`1,50%`) dilaporkan apa adanya karena akar ganda cembung *smooth fit* membuat $V_{\mathrm{ext}} > x - c$ pada kedua sisi $b^*$ (`total_fuzzy_misclass = 115.300.000.002`), sementara pita tak-terbedakan `fuzzy_count / fuzzy_pred` masuk `[1/3; 3]` pada `2.187/2.196` (`99,59%`, median `1,0078×`, `7.863.998.511` sel). Dari `3,0375e25` sel: `48,6860%` `jual`, `51,3140%` `tahan`, `574.249.762` baris luar kisi, `n_boundary_fixed = 1.141.668.745`, `mc_total_trunc_count = 4.609.070` (`mc_max_trunc_bias_bound = 2,464e-11`).

### Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24f` (`docs/analisis/day022_fixes.md`, Bagian 14)

- Verifikasi `O-01` (`day024f`: `13/14` `tercapai`, `1/14` `belum tercapai` (`K09`/`H7`) bukan bug melainkan sifat geometris akar ganda cembung *smooth fit* $V_{\mathrm{ext}} > \psi$ di kedua sisi $b^*$ dengan pita `fuzzy_count / fuzzy_pred` lulus `2.426/2.426`, `cells_classified = 607500000000000000000` `BigInt` cocok `cells_classified_str`, `H1 = 0`, `n_boundary_fixed = 6.902`, `loop_allocs = 0` & `--jitless` `3c90ab32b3d2cfc8` terukur nyata, `1.924,42 s` = `32,07 mnt` vs perkiraan `35–85 mnt`; rekomputasi Python 50-digit `/tmp` cocok `<= 2,06e-16` & `n_stop_diff = 0` pada `6/6` baris + `<= 4,44e-12` pada `2` baris Lapis B Brennan–Schwartz; `day024e` bebas regresi `d594ce62b5cf1c64`), `O-02` (`24e`/`24f` sinkron `0` sisa templat & `0` duplikasi teori), `O-03` (`14/14` penuh `22g`–`24c` ke `/tmp/repro_24g` + `24d` `make verify` `63d519276f8f3e59` + `24e` `npm run verify` `70bad68a378f64b2` + `24f` `npm run verify` `3c90ab32b3d2cfc8` identik 100%), `O-04`/`O-05` (`23/23` proyek `22a`–`24f` `0` pelanggaran standar, `23/23` dokumen sinkron, README `154`–`177` berurutan, `104/104` commit `Orls967`, `0` `claude`/`co-authored`), `O-06` (`24f` bersama `22d`/`22i`/`24c`/`24d`/`24e` dipertahankan demi integritas checksum), dan `O-07` (`day022_fixes.md` Bagian 1–13 cocok 100%). Seluruh `spec_sha256` tetap utuh.

## [day024f] — 2026-12-13

### Ringkasan Sesi 24f — `Onggi` (`day024f_onggi_russian`, Konsep Q13, Quant Penuh 50.000× `24e`) & Audit Ulang Sesi `22a`–`24e`

- **Bagian A — Proyek Baru:** `projects/typescript/day024f_onggi_russian` (TypeScript strict di `Node v24.21.0`, `arm64`, `0` dependensi runtime, hanya `devDependencies` terpin eksak `typescript@5.8.2` & `@types/node@22.13.10`, `26` berkas terlacak `<= 60`, `logic_lines_total = 4.390`, `catalog = 44`, `non_catalog = 4.346`, `theory_items_total = theory_items_unique = 24`, `1` `test(` di `tests/selftest.test.ts`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day024f/results.json`):** `607.500.000.000.000.000.000` (`6,075 × 10^20`) sel Lapis A **diklasifikasikan secara eksak** lewat batas bebas tertutup `b*`, aritmetika indeks bilangan bulat, dan verifikasi langsung `±3` indeks (`121.500.000` baris parameter × `5 × 10^{12}` titik `y = ln ψ`, `50.000×` `day024e` dari resolusi `Δy = 10^{-12}`, `BigInt` melampaui `2^64`), diverifikasi **brute force sel demi sel** pada `243.000.000.000` sel (`2.430` jendela × `10^8` sel), ditambah Lapis B LCP perpetual (`12 × 4`) & jatuh tempo terhingga (`12 × 9`) serta Lapis C kebijakan ambang MC (`576` konvergensi + `24 × 10^6` lintasan jangkar; `seed = 2026121313`; arsip terlacak `russian_atlas.csv.gz` `7.765.545` B, `russian_rows_sample.csv.gz` `1.027.420` B, `bruteforce.csv.gz` `76.011` B, `free_boundary.csv.gz` `4.282` B, `mc_policy.csv.gz` `20.788` B). Runtime `1.924,42 dtk` (`4` worker; klasifikasi `80,85 s` = `2,66 µs/baris` 1-inti, brute force `682,00 s` = `11,23 ns/sel` 1-inti, B `1,45 s`, C `849,74 s`, jangkar `16,58 s`, puncak RSS `1.718,48 MB`, `loop_allocs = 0` proksi GC), `spec_sha256 = 5b2e07cae37432bdb235f11aa8a41ff738ff18a8be542418a764b88fdaecc712`, `grid_checksum_fnv1a = d2d3f686b872dcce` (identik 2× full run & `5/5` arsip; paritas worker `1/2/4/8` & `--jitless` vs JIT = `3c90ab32b3d2cfc8`).
- **Kriteria (`criteria_summary`):** **`13/14` `tercapai`, `1/14` `belum tercapai` (`K09`: `H7`)**, `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 8,527e-14`, `A2 = 5,684e-14`, `A3 = 1,957e-16`, `A4 = 3,553e-15`, `A5 = 0,980`, `A6 = 2,359`, `A7 = 2,587`, `A8 = 0`, `A9 = 0`, `A10 = 3,735e-12`), `9/10` hipotesis (`H1 = 0` berselisih pada `243` miliar sel BF, `H2 = 0`, `H3 = 1,0`, `H4 = 1,0`, `H5 = 11/12`, `H6 = 12/12`, `H8 = 0`, `H9 = 0` pada `23,1` juta kelas `PLB_REPARAM`, `H10 = 12/12`), dan klaim utama (`K12`, `main_claim_failed = false`) `tercapai`; `H7 = 0/2.426` dilaporkan apa adanya karena akar ganda cembung *smooth fit* membuat $V_{\mathrm{ext}} > \psi$ pada kedua sisi $b^*$ sehingga uji literal $V_{\mathrm{ext}} \le \psi$ salah di seluruh sisi kanan (`fuzzy_misclass = 121.300.071.672`), sementara pita tak-terbedakan `fuzzy_count / fuzzy_pred` masuk `[1/3; 3]` pada `2.426/2.426` (`100%`, `115.630.345` sel). Dari `6,075e20` sel: `90,41%` `berhenti`, `9,59%` `lanjut`, `22.290` baris $b^* > e^5$, `n_boundary_fixed = 6.902`, `trunc_count = 0`.

### Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24e` (`docs/analisis/day022_fixes.md`, Bagian 13)

- Verifikasi `O-01` (`day024e`: `10/14` `tercapai`, `4/14` `belum tercapai` bukan bug melainkan fenomena matematis singularitas $T^{-\gamma}$ pada PDE dan ledakan rasio Cauchy beda hingga mentah, `cells_classified` `BigInt` cocok `cells_classified_str`, `H1 = 0` pada `243e9` sel BF, `n_boundary_fixed = 0`, `loop_allocs = 0` & `--jitless` `70bad68a378f64b2` terukur nyata, `8,79 ns/sel` V8, `erfcCody <= 1e-15`; rekomputasi Python `/tmp` cocok eksak `6/6` baris Lapis A dan `2` permukaan PDE; `day024d` bebas regresi `d31bca0dfcb45bf6`), `O-02` (`24d`/`24e` sinkron `0` sisa templat & `0` duplikasi teori), `O-03` (`14/14` penuh `22g`–`24c` ke `/tmp/repro_24f` + `24d` `make verify` `63d519276f8f3e59` + `24e` `npm run verify` `70bad68a378f64b2` identik 100%), `O-04`/`O-05` (`22/22` proyek `22a`–`24e` `0` pelanggaran standar, `22/22` dokumen sinkron, README `154`–`176` berurutan, `99/99` commit `Orls967`), `O-06` (`24e` `8,79 ns/sel` V8 bersama `22d`/`22i`/`24c`/`24d` dipertahankan demi integritas checksum), dan `O-07` (`day022_fixes.md` Bagian 1–12 cocok 100%). Seluruh `spec_sha256` tetap utuh.

## [day024e] — 2026-12-13

### Ringkasan Sesi 24e — `Nunchi` (`day024e_nunchi_dupire`, Konsep Q08, Quant Penuh 50.000× `24d`) & Audit Ulang Sesi `22a`–`24d`

- **Bagian A — Proyek Baru:** `projects/typescript/day024e_nunchi_dupire` (TypeScript strict di `Node v24.21.0`, `arm64`, `0` dependensi runtime, hanya `devDependencies` terpin eksak `typescript@5.8.2` & `@types/node@22.13.10`, `27` berkas terlacak `<= 60`, `logic_lines_total = 5.033`, `catalog = 71`, `non_catalog = 4.962`, `theory_items_total = theory_items_unique = 24`, `1` `test(` di `tests/selftest.test.ts`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day024e/results.json`):** `12.150.000.000.000.000` (`1,215 × 10^16`) sel Lapis A **diklasifikasikan secara eksak** lewat pengakaran ruang-`u` + aritmetika interval integer (`81.000` permukaan, `121.500.000` baris, `50.000×` `day024d`, `2.500.000.000×` `day024c`, menggunakan `BigInt`), diverifikasi **brute force sel demi sel** pada `243.000.000.000` sel (`2.430` baris), ditambah Lapis B PDE Dupire maju (`12` permukaan `S12` × `2` resolusi) dan Lapis C kurva penguatan noise (`92.160` replikasi; `seed = 2026121308`; arsip terlacak `dupire_atlas.csv.gz` `9.911` B, `dupire_rows_sample.csv.gz` `660.707` B, `bruteforce.csv.gz` `43.496` B, `pde.csv.gz` `3.335` B, `noise_amp.csv.gz` `38.995` B). Runtime `770,69 dtk` (`4` worker; klasifikasi `155,60 s` = `5,12 µs/baris` 1-inti, brute force `534,21 s` = `8,79 ns/sel` 1-inti, B `1,58 s`, C `0,05 s`, jangkar `5,75 s`, puncak RSS `260,36 MB`, `loop_allocs = 0` proksi GC), `spec_sha256 = d3f9c0fa6f9fd1e6b27e9b7f49447e52dad76fac96309317dd350cbba91168fd`, `grid_checksum_fnv1a = d594ce62b5cf1c64` (identik 2× full run & `5/5` arsip; paritas worker `1/2/4/8` & `--jitless` vs JIT = `70bad68a378f64b2`).
- **Kriteria (`criteria_summary`):** **`10/14` `tercapai`, `4/14` `belum tercapai` (`K08`, `K09`, `K11`, `K12`)**, `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 1,421e-14`, `A2 = 2,000e-12`, `A3 = 5,557e-15`, `A4 = 7,916e-16`, `A5 = 5,312e-5`, `A6 = 4,560e-13`, `A7 = 2,942e-14`, `A8 = 0,8187`, `A9 = 0`, `A10 = 3,025e-14`) dan `6/10` hipotesis (`H1 = 0` berselisih pada `243` miliar sel BF, `H2 = 0` sel kalender, `H3 = 0`, `H4 = 0`, `H5 = 1,000000`, `H9 = 0` cermin) `tercapai`; `4/10` hipotesis `belum tercapai` dilaporkan apa adanya: `H6 = 9/12` (singularitas jangka pendek $v_{\mathrm{loc}} \propto T^{-\gamma}$ menurunkan orde CN pada `3/12` permukaan), `H7 = 116/288`, `H8 = 115/288`, `H10 = 12/96` (ledakan rasio Cauchy pada beda hingga mentah saat $\sqrt{6}\varepsilon/h^2 \ge \partial_{kk} c - \partial_k c$, `15.100` `fd_invalid`, memicu syarat gagal (b) dan (d)). Dari `1,215e16` sel: `98,9078%` `ok`, `1,0922%` `butterfly`, `0%` `kalender`; `21.218.391 / 29.726.834` (`71,38%`) baris $c_2 > 4$ bebas `butterfly`; `n_boundary_fixed = 0`.

### Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24d` (`docs/analisis/day022_fixes.md`, Bagian 12)

- Verifikasi `O-01` (`day024d`: `14/14` `tercapai`, `0` kemelesetan `H2` pada `60,75` juta seri, `H8 = 48/48` dengan `0` Lee dan `171`/`176` degenerat, `cells_layer_a` dari penghitung blok nyata, `loop_allocs = 0` & paritas `63d519276f8f3e59` terukur nyata di `run`, flag `Makefile` tepat `CPP-02`; rekomputasi Python `/tmp` pada `6` seri Lapis A cocok eksak `neg_count`/`neg_runs`, `|Δg_min_grid| <= 4,80e-13`, `|Δdet_gmin| <= 7,17e-14`, dan `2` irisan SSVI `|Δc1|,|Δc2|,|Δmass| <= 3,81e-12`; `day024c` bebas regresi `1ad394ac9747791c`), `O-02` (`24c`/`24d` `0` sisa templat, seluruh angka cocok `results.json`), `O-03` (`14/14` penuh `22g`–`24c` ke `/tmp/repro_24e` + `24d` `make verify` grid mini `63d519276f8f3e59` identik 100%), `O-04`/`O-05` (`21/21` proyek `22a`–`24d` `0` pelanggaran standar, `21/21` dokumen sinkron, README `154`–`175` berurutan, seluruh commit `Orls967`), `O-06` (`24d` `3,79 ns/sel` bebas alokasi bersama `22d`/`22i`/`24c` dipertahankan demi integritas checksum), dan `O-07` (`day022_fixes.md` Bagian 1–11 cocok 100%). Seluruh `spec_sha256` tetap utuh.

## [day024d] — 2026-12-13

### Ringkasan Sesi 24d — `Bojagi` (`day024d_bojagi_svi`, Konsep Q09, Quant Penuh 50.000× `24c`) & Audit Ulang Sesi `22a`–`24c`

- **Bagian A — Proyek Baru:** `projects/cpp/day024d_bojagi_svi` (C++20 `Apple clang 16.0.0`, `arm64`, pustaka standar murni + `std::thread`, flag `CPP-02`, `35` berkas terlacak `<= 60`, `logic_lines_total = 4.692`, `catalog = 19`, `non_catalog = 4.673`, `theory_items_total = theory_items_unique = 24`, `1` `int main(` tes di `tests/selftest.cpp`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day024d/results.json`):** `243.000.000.000` sel Lapis A (`60.750.000` seri, `2.700` blok, `50.000×` `day024c`, `2.500.000×` sim terbesar `97.200`), `3.024` irisan SSVI Lapis B (`252` permukaan, `11.088.000` uji kalender), serta `64 + 1.536` kalibrasi quasi-eksplisit dan `576` run konvergensi MC Lapis C (`seed = 2026121309`; arsip terlacak `svi_atlas.csv.gz` `102.830` B, `svi_sample.csv.gz` `604.733` B, `ssvi.csv.gz` `102.873` B, `calib.csv.gz` `84.444` B, `convergence.csv.gz` `6.430` B). Runtime `260,36 dtk` (`4` worker; A `230,44 s` = `3,79 ns/sel` ekuivalen 1 inti, B `2,56 s`, C kalibrasi `7,46 s`, C MC `0,90 s`, jangkar `6,81 s`, RSS `39,67 MB`, `loop_allocs = 0`), `spec_sha256 = 6982fbe30b38e6064245f4e95c83b23095f24b00600d308185994582350890da`, `grid_checksum_fnv1a = d31bca0dfcb45bf6` (identik 2× full run & `5/5` arsip; paritas worker `1/2/4/8` & `-O0/-O2` = `63d519276f8f3e59`).
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`**, `0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 4,180e-11`, `A2 = 3,886e-16`, `A3 = 1,103e-15`, `A4 = 7,688e-16`, `A5 = 7,405e-14`, `A6 = 1,9587`, `A7 = 0,7628`, `A8 = 1,542e-9`, `A9 = 0`, `A10 = 2,942e-14`) dan `10/10` hipotesis (`H1`/`H2`/`H5`/`H6`/`H9` `0` pelanggaran/kemelesetan, `H3 = 1,000000`, `H4 = 1,000000`, `H7 = 12/12`, `H8 = 0` Lee & `48/48`, `H10 = 10/12`) `tercapai`. Dua klaim yang diuji terbantahkan: `29.921.596 / 54.000.000` (`55,41%`) seri aman-Lee tetap berarbitrase butterfly, dan `497 / 840` (`59,17%`) irisan SSVI dengan `c2 > 4` (`c1 < 4`) tetap bebas arbitrase; `25.838` seri berarbitrase hanya di luar rentang grid.

### Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24c` (`docs/analisis/day022_fixes.md`, Bagian 11)

- Verifikasi `O-01` (`day024c`: `14/14` `tercapai`, ambang SPEC cocok dengan prompt, penyebut `H4 = 80/96` dari `16` pasangan `(c, L)` dekat-uang × `6`, pelanggaran konsep `133/480` = `M1` `65/240` + `M2` `68/240`, puncak global `M1` `122,98 bp` pada `σ=0,015, a=0,03` vs irisan acuan `60,38 bp`, `loop_allocs = 0` dan paritas `f30a32ef40f755a5` terukur nyata di `run`; rekomputasi Python `/tmp` pada `6` seri Lapis A cocok 12 digit signifikan pada `price`/`wal`/`mod_dur`/`principal_sum` dengan selisih `eff_conv <= 1,57e-7` akibat amplifikasi beda kedua `O(ε/Δy²)`, serta `2` sel Lapis B `512` lintasan independen `max |z| = 1,14 <= 3,0`; `day024b` bebas regresi `7d71f3774d9c8d11`), `O-02` (`day024b`/`day024c` `0` sisa templat, `22`/`24` butir teori unik cocok), `O-03` (`14/14` uji reproduksi `22g`–`24c` ke `/tmp/repro_24d` identik bit-demi-bit), `O-04`/`O-05` (`20/20` proyek `22a`–`24c` `0` pelanggaran standar, `20/20` dokumen sinkron, seluruh `87` commit `Orls967`), `O-06` (profil CPU `24c` `33,69 s` didominasi `math.archExp`/`pow`/`Atan`/`log` dengan `loop_allocs = 0`, dipertahankan bersama `22i`/`22d` demi integritas checksum), serta `O-07` (perbaikan 1 salah ketik label baris README pada `G-04`: `154 = 21p`). Seluruh `spec_sha256` tetap utuh.

## [day024c] — 2026-12-13

### Ringkasan Sesi 24c — `Hanok` (`day024c_hanok_psa`, Konsep Q40, Quant Penuh 50× Sim) & Audit Ulang Sesi `22a`–`24b`

- **Bagian A — Proyek Baru:** `projects/go/day024c_hanok_psa` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `21` berkas terlacak `<= 60`, `logic_lines_total = 3.472`, `catalog = 130`, `non_catalog = 3.342`, `theory_items_total = theory_items_unique = 24`, `1` `TestHanokSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day024c/results.json`):** `4.860.000` sel Lapis A (`108.000` seri, `50×` sim terbesar `97.200`), `810` sel OAS Hull–White Lapis B (`2.048` lintasan antitetik × `360` bulan × `3` kurva), dan `12` sel konvergensi MC Lapis C (`seed = 2026121340`; arsip terlacak `psa_summary.csv.gz` `116.907` B, `psa_sample.csv.gz` `814.145` B, `oas.csv.gz` `65.365` B, `convergence.csv.gz` `5.553` B). Runtime `33,693 dtk` (`4` worker; A `4,240 s`, B `15,745 s`, C `10,400 s`, jangkar `2,871 s`, RSS `441,08 MB`, `loop_allocs = 0`), `spec_sha256 = 244c7387c0d5b0610d5d66257da33252641189be5b3d6440155ec8d4683204a5`, `grid_checksum_fnv1a = 1ad394ac9747791c` (identik 2× full run; paritas worker `1/2/4/8` = `f30a32ef40f755a5`).
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`**, `0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 1,368e-13`, `A2 = 1,843e-14`, `A3 = 2,442e-15`, `A4 = 1,028e-13`, `A5 = 0,9448`, `A6 = 1,7524`, `A7 = 3,997e-15`, `A8 = 1,763e-12`, `A9 = 0,5537`, `A10 = 0`) dan `10/10` hipotesis (`H1`–`H3`/`H9` `0` pelanggaran, `H4 = 80/96 = 83,33%`, `H5 = 239/270 = 88,52%`, `H6 = 60/60 = 100%`, `H7 = 179/180 = 99,44%`, `H8 = 251/270 = 92,96%`, `H10 = 12/12` `slope ∈ [-0,6086; -0,3478]`) `tercapai`; usulan monotonitas tabel konsep dibantah dengan `133/480` pelanggaran "tidak turun saat L turun" dan `347/480` pelanggaran "turun saat L turun" karena bentuk punuk biaya opsi.

### Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24b` (`docs/analisis/day022_fixes.md`, Bagian 10)

- Verifikasi `O-01` (`day024b`: `14/14` `tercapai`, ambang SPEC cocok dengan prompt, rekomputasi Python `/tmp` atas `6` sel terpilih lewat ID cocok eksak hingga `3,870e-14` dan independen NumPy `max |z| = 1,93 <= 3,0`, paritas worker `1/2/4/8` = `b07ec2c9762cbe0d` & full `7d71f3774d9c8d11`; `day024a`: `14/14` `tercapai`, `H4 = 106/108`, `H5 = 78/81`, `H8 = 12/12`, `A7 = 2,2097`), `O-02` (penyelarasan pecahan tereduksi `53/54`, `26/27` → `106/108`, `78/81` + errata di `day024a_quant_kaizen-hazard.md`; `0` sisa templat di `24a`/`24b`), `O-03` (`13/13` uji reproduksi `22g`–`24b` ke `/tmp/repro_24c` identik bit-demi-bit), `O-04`/`O-05` (`19/19` proyek `22a`–`24b` `0` pelanggaran standar, `19/19` dokumen sinkron, seluruh commit `Orls967`), `O-06` (`22i` `36,75 s` & `22d` `110,35 s` dipertahankan demi integritas checksum), serta `O-07` (`day022_fixes.md` Bagian 1–9 cocok 100%). Seluruh `spec_sha256` tetap utuh.

## [day024b] — 2026-12-13

### Ringkasan Sesi 24b — `Jeong` (`day024b_jeong_fdr`, Konsep Q24, Quant Penuh) & Audit Ulang Sesi `22a`–`24a`

- **Bagian A — Proyek Baru:** `projects/go/day024b_jeong_fdr` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.520`, `catalog = 34`, `non_catalog = 1.486`, `theory_items_total = theory_items_unique = 22`, `1` `TestJeongSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day024b/results.json`):** `288` sel × `1.000` replikasi (`288.000` replikasi; `cells.csv.gz` & `repl_sample.csv.gz` terlacak), `seed = 2026121324`, `3,566 dtk` (`2` worker, RSS `12,55 MB`), `spec_sha256 = 83bc30f66ac1da85aa4566868aece69c7edaf3105281f405e9a3e95eb752d928`, `grid_checksum_fnv1a = 7d71f3774d9c8d11` (identik 2× full run; paritas worker `1/2/4/8` = `b07ec2c9762cbe0d`).
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`**, `0` `sebagian`, `0` `belum_tercapai`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1`–`A4`/`A8`/`A10` `0`, `A5 = 2,220e-16`, `A6 = 0,1202`, `A7 = 1,5708`, `A9 = 0,7360`) dan `10/10` hipotesis (`H1`/`H2`/`H7`/`H10` `0` pelanggaran, `H3`–`H6`/`H8` `1,0000`, `H9 = 1`) `tercapai`.

### Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`24a` (`docs/analisis/day022_fixes.md`, Bagian 9)

- Verifikasi `N-01` (`day024a`: `14/14` `tercapai`; rekomputasi Python `/tmp` atas `6` sel × `400` replikasi cocok hingga `3,344e-13 <= 1e-9`), `N-02` (`0` sisa `Wuxing`/`entropik` di dokumen `24a`), `N-03` (`12/12` uji reproduksi `22g`–`24a` ke `/tmp` identik), `N-04`/`N-05` (`18/18` proyek `22a`–`24a` `0` pelanggaran standar, `18/18` dokumen sinkron, tabel jarak waktu commit `23a`–`24a`), `N-06` (`22i` `36,75 s` tanpa optimasi berisiko ubah checksum; `22d` tak diubah), serta `N-07` (`day022_fixes.md` Bagian 1–8 cocok 100%). Seluruh `spec_sha256` tetap utuh.

## [day024a] — 2026-12-13

### Ringkasan Sesi 24a — `Kaizen` (`day024a_kaizen_hazard`, Konsep Q33, Quant Penuh) & Audit Ulang Sesi `22a`–`23f`

- **Bagian A — Proyek Baru:** `projects/go/day024a_kaizen_hazard` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.690`, `catalog = 26`, `non_catalog = 1.664`, `theory_items_total = theory_items_unique = 22`, `1` `TestKaizenSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day024a/results.json`):** `180` sel × `400` replikasi (`72.000` dataset; `cells.csv.gz` `9.168` byte, `curves.csv.gz` `11.178` byte, keduanya terlacak), `seed = 2026121333`, `1,969 dtk` (`2` worker, RSS `11,66 MB`), `spec_sha256 = 35ff07f53e7442ae1264e32bc249f0d5e33d9fb61525cabce3c7ecbe0a1a67fe`, `grid_checksum_fnv1a = 59ea51f237b41cde` (identik 2× full run; paritas worker `1/2/4/8` = `630c8cfb9428e588`).
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`**, `0` `sebagian`, `0` `belum_tercapai`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 1,110e-16`, `A2 = 4,441e-16`, `A3 = 3,331e-16`, `A4 = 2,220e-16`, `A5 = 4,601e-8`, `A6 = 0,6034`, `A7 = 2,2097`, `A8 = 0`, `A9 = 1,3213`, `A10 = 0`) dan `10/10` hipotesis (`H1`/`H2`/`H9` `0` pelanggaran, `H4 = 0,9815`, `H5 = 0,9630`, `H3`/`H6`/`H7`/`H8`/`H10` `1,0000`) `tercapai`.

### Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23f` (`docs/analisis/day022_fixes.md`, Bagian 8)

- Verifikasi `M-01` (`day023f`: `14/14` `tercapai`; rekomputasi Python `/tmp` atas `18` sel dasar max error `4,641e-10 <= 1e-8` dan `6` sel aditivitas max error `1,463e-09 <= 1e-8`), `M-02` (`0` sisa `Tulou`/`bonus-malus`/`Loimaranta` di dokumen `23f`), `M-03` (`11/11` uji reproduksi `22g`–`23f` ke `/tmp` identik), `M-04`/`M-05` (`17/17` proyek `22a`–`23f` `0` pelanggaran standar, `17/17` dokumen sinkron, tabel jarak waktu commit `23a`–`23f`), `M-06` (`22i` `36,75 s` tanpa optimasi berisiko ubah checksum; `22d` tak diubah), serta `M-07` (`day022_fixes.md` Bagian 1–7 cocok 100%). Seluruh `spec_sha256` tetap utuh.

## [day023f] — 2026-12-12

### Ringkasan Sesi 23f — `Wuxing` (`day023f_wuxing_entropic`, Konsep Q49, Quant Penuh) & Audit Ulang Sesi `22a`–`23e`

- **Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23e` (`docs/analisis/day022_fixes.md`, Bagian 7):** Verifikasi `L-01` (`day023e`: `12/14` `tercapai`, `H6 = 13/18 = 72,22%` jujur sifat model; rekomputasi Python `/tmp` cocok hingga `4,923e-11 <= 1e-8`), `L-02` (`0` sisa `Dougong`/`HMM`/`Baum-Welch` di dokumen `23e`), `L-03` (`10/10` uji reproduksi `22g`–`23e` ke `/tmp` identik), `L-04`/`L-05` (`14/14` proyek quant pasca-standar `0` pelanggaran, `16/16` dokumen sinkron, tabel jarak waktu commit `23a`–`23e`), `L-06` (`22i` `36,75 s` tanpa optimasi berisiko ubah checksum), serta `L-07` (`day022_fixes.md` cocok 100%). Seluruh `spec_sha256` tetap utuh.
- **Bagian A — Proyek Baru:** `projects/go/day023f_wuxing_entropic` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.803`, `catalog = 136`, `non_catalog = 1.667`, `theory_items_total = theory_items_unique = 22`, `1` `TestWuxingSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day023f/results.json`):** `756` sel (`408` sel dasar, `336` sel aditivitas, `9` sel penyeberangan CVaR Gaussian, `3` sel ekor berat $t_3$; `cells.csv.gz` `15.238` byte, `additive.csv.gz` `6.783` byte, keduanya terlacak), `seed = 2026121249`, `3,190 dtk` (`2` worker, RSS `12,56 MB`), `spec_sha256 = fa35ed65508131f879e23a578a0f72622a9efd88971e00ff27ee745f4fe32e75`, `grid_checksum_fnv1a = 8a309e4c76dd228d` (identik 2× full run; paritas worker `1/2/4/8` = `b1c7f6ec9eb3b8c8`).
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`**, `0` `sebagian`, `0` `belum_tercapai`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1_ratio = 0,0146`, `A2 = 6,051e-13`, `A3 = 8,059e-9`, `A4 = 1,243e-13`, `A5 = 1,210e-7`, `A6 = 8,080e-7`) dan `10/10` hipotesis (`H1`–`H3`, `H5`–`H7`, `H9`–`H10` `0` pelanggaran, `H4 max_err = 1,116e-8`, `H8` rasio `19,37 >= 5`) `tercapai`.

---

## [day023e] — 2026-12-12

### Ringkasan Sesi 23e — `Tulou` (`day023e_tulou_bonusmalus`, Konsep Q37, Quant Penuh) & Audit Ulang Sesi `22a`–`23d`

- **Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23d` (`docs/analisis/day022_fixes.md`, Bagian 6):** Verifikasi `K-01` (`day023d`: `14/14` `tercapai`, rekomputasi Python `/tmp` pada `6` dataset cocok eksak `max_ll=4,936e-8`, `max_errA=4,405e-11`, `max_it=0`), `K-02` (`0` sisa `Koinonia`/`Glosten`/`spread` di dokumen `23d`), `K-03` (`9/9` uji reproduksi `22g`–`23d` ke `/tmp` identik), `K-04`/`K-05` (`13/13` proyek quant pasca-standar `0` pelanggaran, `15/15` dokumen sinkron, tabel jarak waktu commit `23a`–`23d`), `K-06` (`22i` `36,75 s` tanpa optimasi berisiko ubah checksum), serta `K-07` (`day022_fixes.md` cocok 100%). Seluruh `spec_sha256` tetap utuh.
- **Bagian A — Proyek Baru:** `projects/go/day023e_tulou_bonusmalus` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.755`, `catalog = 223`, `non_catalog = 1.532`, `theory_items_total = theory_items_unique = 22`, `1` `TestTulouSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day023e/results.json`):** `570` sel (`480` sel $\lambda$, `72` sel portofolio, `18` sel plasebo `k = 0`; `lambda.csv.gz` `12.630` byte, `portfolio.csv.gz` `13.837` byte, keduanya terlacak), `seed = 2026121237`, `0,180 dtk` (`2` worker, RSS `9,38 MB`), `spec_sha256 = 2a26a820eea1a9c8e01bdb37aec0cacfebd3f3d609b73dc2670dae9f650f3cc9`, `grid_checksum_fnv1a = 6bf85e4de1636976` (identik 2× full run; paritas worker `1/2/4/8` = `50ee5aee995b4c2d`).
- **Kriteria (`criteria_summary`):** **`12/14` `tercapai`**, **`2/14` `belum_tercapai`** (`K09` & `K12` karena `H6 = 13/18 = 72,22% < 75%`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 1,329e-13`, `A2 = 0`, `A3 = 3,644e-12`, `A4 = 7,922e-12`) dan `9/10` hipotesis (`H1`–`H5`, `H7`–`H10` `0` pelanggaran) `tercapai`.

---

## [day023d] — 2026-12-12

### Ringkasan Sesi 23d — `Dougong` (`day023d_dougong_baumwelch`, Konsep Q43, Quant Penuh) & Audit Ulang Sesi `22a`–`23c`

- **Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23c` (`docs/analisis/day022_fixes.md`, Bagian 5):** Verifikasi `J-01` (`day023c`: `14/14` `tercapai`, rekomputasi independen Python pada `24` sel cocok hingga `4,973e-11 <= 1e-9`, `22` sel `mu=0,05` melebar sementara), `J-02` (`0` sisa `Mesta`/`Gittins`/`bandit` di dokumen `23c`), `J-03` (`8/8` uji reproduksi `22g`–`23c` ke `/tmp` identik), `J-04` (`12/12` proyek quant pasca-standar `0` pelanggaran, tabel jarak waktu commit `23a`–`23c`), `J-05` (menambahkan `spec_sha256` penuh ke dokumen `23c`), `J-06` (`22i` `36,75 s` tanpa optimasi berisiko ubah checksum), serta `J-07` (`day022_fixes.md` cocok 100%). Seluruh `spec_sha256` tetap utuh.
- **Bagian A — Proyek Baru:** `projects/go/day023d_dougong_baumwelch` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.929`, `catalog = 160`, `non_catalog = 1.769`, `theory_items_total = theory_items_unique = 22`, `1` `TestDougongSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day023d/results.json`):** `39` sel (`36` sel HMM + `3` sel plasebo iid; `936` dataset; `cells.csv.gz` `2.410` byte, `datasets.csv.gz` `39.726` byte, keduanya terlacak), `seed = 2026121243`, `2,089 dtk` (`2` worker, RSS `12,42 MB`), `spec_sha256 = 231ac6ce382b93900e75ce0209012d1db37b4ba9a715d5ea79866ed23a14ede5`, `grid_checksum_fnv1a = 8d1436f18fad24c4` (identik 2× full run; paritas worker `1/2/4/8` = `f7276195d60185d8`).
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`**, `0` `sebagian`, `0` `belum_tercapai`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 2,665e-15`, `A3 = 3,553e-15`, `A4 = 1,332e-15`, `A8 = 1,3112`) dan `10/10` hipotesis (`H1 = 0`, `H2 = 853/864 = 98,73%`, `H3 = 0`, `H4 = 12/12`, `H5 = 0`, `H6 = 142/144 = 98,61%`, `H7 = 11/12`, `H8 = 0`, `H9 = 72/72`, `H10 = 0/24`) `tercapai`.

---

## [day023c] — 2026-12-12

### Ringkasan Sesi 23c — `Koinonia` (`day023c_koinonia_glosten`, Konsep Q28, Quant Penuh) & Audit Ulang Sesi `22a`–`23b`

- **Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23b` (`docs/analisis/day022_fixes.md`, Bagian 4):** Verifikasi `I-01` (`day023b`: `14/14` `tercapai`, rekomputasi independen Python cocok hingga `4,849e-11` pada `24` sel indeks dan `4,93e-10` pada `6` sel kebijakan `N=24`), `I-02` (`0` sisa `Pnyx`/`lelang` di dokumen `23b`), `I-03` (`7/7` uji reproduksi `22g`–`23b` ke `/tmp` identik bit-demi-bit), `I-04`/`I-05` (`13/13` proyek `22a`–`23b` `0` pelanggaran standar, dokumen sinkron, dan tabel jarak waktu commit `23a`–`23b`), `I-06` (`23b` `1,98 s`, `22i` `36,75 s` tanpa optimasi berisiko ubah checksum), serta `I-07` (`day022_fixes.md` cocok 100%). Seluruh `spec_sha256` tetap utuh.
- **Bagian A — Proyek Baru:** `projects/go/day023c_koinonia_glosten` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.613`, `catalog = 42`, `non_catalog = 1.571`, `theory_items_total = theory_items_unique = 22`, `1` `TestKoinoniaSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day023c/results.json`):** `858` sel (`13 × 11 × 3 × 2`, `t = 0..300`; `cells.csv.gz` `38.416` byte, `paths.csv.gz` `231.640` byte, keduanya terlacak), `seed = 2026121228`, `0,631 dtk` (`2` worker, RSS `13,72 MB`), `spec_sha256 = 89eafc3f7def12c0d32de59f0f08670977c4ac2ef150f8591eeb1a9d5ce6ec93`, `grid_checksum_fnv1a = 5141ab3182642bfe` (identik 2× full run; paritas worker `1/2/4/8` = `1e4d170ff41d2155`).
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`**, `0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 0`, `A2 = 1,110e-16`, `A3 = 1,665e-15`, `A4 = 1,521e-14`, `A6 = 9,075e-17`, `A7 = 1,229e-16`, `A8 = 1,776e-15`) dan `10/10` hipotesis (`H1`–`H5`, `H7`, `H9`–`H10` `0` pelanggaran, `H4 max_err = 3,886e-15`, `H6 = 770/792 = 97,22%`, `H8 = 33/33 = 100%`) `tercapai`.

---

## [day023b] — 2026-12-12

### Ringkasan Sesi 23b — `Mesta` (`day023b_mesta_gittins`, Konsep Q50, Quant Penuh) & Audit Ulang Sesi `22a`–`23a`

- **Bagian B — Audit Ulang dan Verifikasi Lanjutan Sesi `22a`–`23a` (`docs/analisis/day022_fixes.md`, Bagian 3):** Verifikasi `H-01` (`day023a`: rekomputasi independen Python/NumPy pada `12` run gagal `H1` cocok hingga `1,23e-5` dan pada $T = 5.000$ tetap berosilasi `0,0010–0,0116`, membuktikan siklus batas permanen kisi diskret pada $n\cdot\alpha \ge 15$; `H9` `26/84` terkonfirmasi pada `S1`/`S2` $\lambda \ge 0,10$), `H-02` (`0` sisa `Forum`/`LMSR` di dokumen `23a`), `H-03` (`6/6` uji reproduksi `22g`–`23a` ke `/tmp` identik bit-demi-bit), `H-04`/`H-05` (`12/12` proyek `22a`–`23a` `0` pelanggaran standar, dokumen sinkron, dan tabel jarak waktu commit `22k`–`23a`), `H-06` (profil `22i` `81,9%` IEEE-754 tanpa optimasi berisiko ubah checksum), serta `H-07` (`day022_fixes.md` cocok 100%). Seluruh `spec_sha256` tetap utuh.
- **Bagian A — Proyek Baru:** `projects/go/day023b_mesta_gittins` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.943`, `catalog = 43`, `non_catalog = 1.900`, `theory_items_total = theory_items_unique = 22`, `1` `TestMestaSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day023b/results.json`):** `17.304` sel (`16.872` sel indeks + `432` sel kebijakan; `index.csv.gz` `401.888` byte, `policy.csv.gz` `12.131` byte, keduanya terlacak), `seed = 2026121250`, `1,980 dtk` (`2` worker, RSS `21,94 MB`), `spec_sha256 = 038f619dd3925634ec461aeee9171a0b7eeb5c667795a6acf78a0815aa010d65`, `grid_checksum_fnv1a = 9770b726adb36fa9` (identik 2× full run; paritas worker `1/2/4/8` = `145fd454b229af48`).
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`**, `0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 6,095e-14`, `A4 = 1,081e-5`) dan `10/10` hipotesis (`H1`–`H5` `0` pelanggaran, `H6 max_gap_gi = 1,207e-5`, `H7 max_gap_gr = 0,07495`, `H10 max_diff = 1,776e-15`) `tercapai`.

---

## [day023a] — 2026-12-12

### Ringkasan Sesi 23a — `Pnyx` (`day023a_pnyx_bidding`, Konsep Q31, Quant Penuh) & Audit Ulang Sesi `22a`–`22k`

- **Bagian B — Audit Ulang, Uji Regresi, dan Penyesuaian Sesi `22a`–`22k` (`docs/analisis/day022_fixes.md`, Bagian 2):** Verifikasi `G-01` (`day022k`: Welford SE identik `2,95e-17`, `z = -2,8085` vs `2,807034`, uji `R=100.000` `z = +0,7868`; `H8` `8/192` terdegenerasi `n=2` `spike==uniform`), `G-02` (`day022i`: `0` pelanggaran `A4` pada `43.092` set konvergen; uji regresi `200.000` penyelesaian pada `2.000` set tetap membuktikan `0` regresi sejati dan `220/220` `oldConvNewFail` adalah konvergensi palsu kode lama; 2 set `H10` diidentifikasi `L28_S01_T00_R02` & `L28_S01_T00_R03`), `G-03` (`5/5` reproduksi penuh `22g`–`22k` identik bit-demi-bit), `G-04`/`G-05` (`11/11` proyek `22a`–`22k` `0` pelanggaran standar & dokumen sinkron), `G-06` (profil CPU `22i` `81,9%` panggilan IEEE-754), dan `G-07` (koreksi 2 pembulatan `0,01 s` di `day022_fixes.md`). Seluruh `spec_sha256` tetap utuh.
- **Bagian A — Proyek Baru:** `projects/go/day023a_pnyx_bidding` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.997`, `catalog = 48`, `non_catalog = 1.949`, `theory_items_total = theory_items_unique = 22`, `1` `TestPnyxSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day023a/results.json`):** `896` sel, `2.688` run (`grid.csv.gz` `45.895` byte, `runs.csv.gz` `109.852` byte, keduanya terlacak), `seed = 2026121231`, `9,917 dtk` (`2` worker, RSS `9,38 MB`), `spec_sha256 = 9cb212dfbc61d085694c4f98f938a40bdf35cd0e605c2202e0876c6c8313d303`, `grid_checksum_fnv1a = 26bf4f681a096f08` (identik 2× full run; paritas worker `1/2/4/8` in-run `6a608fe0d33262d9`, CLI `83c748fb5f55ee1b`).
- **Kriteria (`criteria_summary`):** **`11/14` `tercapai`**, **`3/14` `belum tercapai`** (`K06` via `H1 = 331/384 = 0,8620 < 0,95` karena kegagalan menetap pada `53` run kisi diskret di rezim $n\cdot\alpha \ge 15$; `K10` via `H9 = 26/84` akibat siklus batas dari titik awal acak Dirichlet pada $\lambda \ge 0,10$; `K12` jujur memicu syarat gagal `(b)`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1 = 4,91e-9`, `A4/H5 = 1,25e-11`), `H2` (`0,9167`), `H3` (`0,9922`), `H4` (`0,9167`), `H6` (`0,9797`), `H7` (`0`), `H8` (`0,9895`), dan `H10` (`0,9935`) `tercapai`.

---

## [day022k] — 2026-12-11

### Ringkasan Sesi 22k — `Forum` (`day022k_forum_lmsr`, Konsep Q30, Quant Penuh) & Perbaikan Sesi `22d`–`22j`

- **Bagian B (Perbaikan, Optimasi, dan Penyesuaian `22d`–`22j`, dicatat di `docs/analisis/day022_fixes.md`):** Memperbaiki logaritma matriks Denman–Beavers bentuk produk + pivot penuh di `day022g` (`9/14 -> 12/14`), stabilisasi `erfcx` domain-log + Newton 2D + `diagnostics.json` + optimasi `80,21 s -> 36,75 s` di `day022i` (`8/14 -> 9/14`), arah ketidaksamaan `H8` (`0 -> 1,0`) dan `git mv` berkas penjelasan `22i`/`22j` di `day022j` (`12/14 -> 13/14`), margin aman $T$ untuk `A9` di `day022h` (`12/14 -> 13/14`), stabilisasi Silverstein `A11` + `find_cell` `H12` + optimasi `4x4`/Ziggurat `155,40 s (8w) -> 110,35 s (4w)` di `day022d` (`7/14`, `1` `hampa`), koreksi kondisi gagal `K12` di `day022f` (`12/14 -> 13/14`), serta sinkronisasi jumlah berkas di `day022e` (`14/14`). Seluruh `spec_sha256` tetap utuh.
- **Bagian A — Proyek Baru:** `projects/go/day022k_forum_lmsr` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.920`, `catalog = 53`, `non_catalog = 1.867`, `theory_items_total = theory_items_unique = 22`, `1` `TestForumSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022k/results.json`):** `2.304` sel, `2.304.000` lintasan (`grid.csv.gz` `109.310` byte, terlacak), `seed = 2026121130`, `5,061 dtk` (`2` worker, RSS `12,59 MB`), `spec_sha256 = 625a78172bef8a4558eb11a5182e432fa0a499722055fd4882ead82e603f62a1`, `grid_checksum_fnv1a = 449105f8fe567dd2` (identik 2× full run; paritas worker `1/2/4/8` in-run `286d063becc38d6b`, CLI `bb1db92dc65156b9`).
- **Kriteria (`criteria_summary`):** **`12/14` `tercapai`**, **`2/14` `belum tercapai`** (`K09` pada `H6` `184/192 = 0,9583 < 0,98` akibat kopling CRN 1 dari 24 aliran acak `(n=6, alpha=0,3)` lintas 8 nilai $b$; `K10` pada `H8` dengan `8` seri eksak pada $n=2$ karena prior `spike == uniform`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh `10/10` jangkar dan seluruh syarat utama LMSR (`H1`–`H5`, `H7`, `H9`, `H10`, `K12`) `tercapai`.

---

## [day022j] — 2026-12-11

### Ringkasan Sesi 22j — `Piaohao` (`day022j_piaohao_diamond`, Konsep Q32, Quant Penuh)

- **Proyek:** `projects/go/day022j_piaohao_diamond` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.640`, `catalog = 401`, `non_catalog = 1.239`, `theory_items_total = theory_items_unique = 20`, `1` `TestPiaohaoSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022j/results.json`):** `9.801` sel kontrak, `117.612` konfigurasi, `58.806` kasus sunspot (`grid.csv.gz` `316.625` byte, `configs.csv.gz` `709.516` byte, keduanya terlacak), `seed = 2026121132`, `3,805 dtk` (`2` worker, RSS `65,03 MB`), `spec_sha256 = 2e700696c16ea6e9382a3d3472a5801fc3a0bb1db47ae1de550ca2599f239880`, `grid_checksum_fnv1a = ef1071e8b7460799` (identik 2× full run; paritas worker `1/2/4/8` = `a0ebf074a8025e44`).
- **Kriteria (`criteria_summary`):** **`13/14` `tercapai`**, **`1/14` `belum tercapai`** (`K08` karena `H7` saat $W=0, n_e=0$ memberi `wait(0)=R>0` pada `286` konfigurasi / `572` pelanggaran; `H8`/`K09` kini `tercapai` dengan `mono_prop = 1,0` setelah perbaikan arah ketidaksamaan nonincreasing $s^*$ terhadap $\pi$ pada `F-03`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`.

---

## [day022i] — 2026-12-11

### Ringkasan Sesi 22i — `Hyangyak` (`day022i_hyangyak_kmv`, Konsep Q35, Quant Penuh)

- **Proyek:** `projects/go/day022i_hyangyak_kmv` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 1.979`, `catalog = 274`, `non_catalog = 1.705`, `theory_items_total = theory_items_unique = 20`, `1` `TestHyangyakSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022i/results.json` & `diagnostics.json`):** `43.200` set, `26.827.200` penyelesaian titik tetap (`grid.csv.gz` `11.715.777` byte, tak terlacak karena `> 8 MiB`; `diagnostics.json` terlacak), `seed = 2026121135`, `36,746 dtk` (`4` worker, RSS `87,41 MB`; turun dari `80,206 dtk` lewat optimasi `F-08`), `spec_sha256 = a156e2087c4f93010c598c50c6f297751cdaf7f7217955ada4ffd137e43a15f2`, `grid_checksum_fnv1a = e96fc4e6adf9b410` (identik 2× full run; paritas worker `1/2/4/8` = `44e450930e97ed36`).
- **Kriteria (`criteria_summary`):** **`9/14` `tercapai`**, **`5/14` `belum tercapai`** (`K03`, `K06`, `K07`, `K11`, `K12`; setelah perbaikan `F-02`, `A5 = 4,44e-5`, `H2 = 1,0`, `H8 = 0` dan `K10` kini `tercapai`, Newton 2D log-domain lulus `43.200/43.200` dengan `max_err = 1,49e-9`, dan `diagnostics.json` mengonfirmasi seluruh `108/108` set lambat sah konvergen dalam `1.002`–`5.701` iterasi), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`.

---

## [day022h] — 2026-12-11

### Ringkasan Sesi 22h — `Dehesa` (`day022h_dehesa_definetti`, Konsep Q38, Quant Penuh)

- **Proyek:** `projects/typescript/day022h_dehesa_definetti` (TypeScript `Node v24.21.0`, `arm64`, `"strict": true`, `0` dependensi runtime, `logic_lines_total = 1.301`, `catalog = 52`, `non_catalog = 1.249`, `theory_items_total = theory_items_unique = 20`, `1` `test(` di `tests/selftest.test.ts`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022h/results.json`):** `720` set, `922.320` evaluasi permukaan nilai (`value_surface.csv.gz` `8.019.906` byte, FNV-1a `01bea919d811825c`), `seed = 2026121138`, `3,845 dtk` (`2` worker, RSS `223,47 MB`), `spec_sha256 = e46e13cd02c4fa2587d56d11492c6b8baabb37291ac06efcd9c8b9352691ad04`, `grid_checksum_fnv1a = 42cd668aa4bbcb92` (identik 2× full run; paritas worker `1/2/4/8` = `e89194165d5857ff`).
- **Kriteria (`criteria_summary`):** **`13/14` `tercapai`**, **`1/14` `belum tercapai`** (`K08` karena `H5 = 0,7667` non-monoton terhadap `theta` pada `delta/lambda <= 0,025` sebagai sifat model sejati; `A9 = 9,999999999868e-7 <= 1e-6` dan `K05` kini `tercapai` setelah margin ke atas `1+1e-12` pada $T$ di `F-04`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`.

---

## [day022g] — 2026-12-11

### Ringkasan Sesi 22g — `Tanomoshi` (`day022g_tanomoshi_migration`, Konsep Q34, Quant Penuh)

- **Proyek:** `projects/go/day022g_tanomoshi_migration` (Go `go1.27.4`, `arm64`, stdlib murni, `0` baris `require` eksternal, `logic_lines_total = 2.353`, `catalog = 409`, `non_catalog = 1.944`, `theory_items_total = theory_items_unique = 20`, `1` `TestTanomoshiSelftest` di `selftest_test.go`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022g/results.json`):** `768` sel (`R = 300`, `230.400` matriks estimasi + `768` pembulatan + `768` populasi), `53.361` matriks kisi `3×3` (`14.710` embeddable), `seed = 2026121134`, `2,885 dtk` (`2` worker, RSS `15,45 MB`), `spec_sha256 = d3d26a4905031f9815a1648e46401e617fc4890d052e1b11c1d49db7774ffa61`, `grid_checksum_fnv1a = 53eeac84480c13f6` (identik 2× full run; paritas worker `1/2/4/8` = `7f1f5c2896e02e7c`).
- **Kriteria (`criteria_summary`):** **`12/14` `tercapai`**, **`2/14` `belum tercapai`** (`K07`, `K12` karena sifat batas kerucut generator tridiagonal `G1`/`G4` di $N = 1.000.000$; setelah perbaikan `F-01` Denman–Beavers bentuk produk + Gauss–Jordan berpivot penuh, `A1 = 4,65e-11`, `A7 = 4,29e-10`, `H9`, `K02`, `K05`, dan `K11` seluruhnya `tercapai` tanpa sentinel), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Dari `148.372` kegagalan estimasi, `93,39%` (`138.569`) disebabkan luar-diagonal negatif, `6,16%` (`9.134`) $\det \le 0$, dan `0,45%` (`669`) logaritma tak nyata.

---

## [day022f] — 2026-12-11

### Ringkasan Sesi 22f — `Autarkeia` (`day022f_autarkeia_immunization`, Konsep Q39, Quant Penuh)

- **Proyek:** `projects/typescript/day022f_autarkeia_immunization` (TypeScript `Node v24.21.0`, `0` dependensi runtime, `"strict": true`, `logic_lines_total = 1.626`, `catalog = 0`, `non_catalog = 1.626` di luar `tests/`, `theory_items_total = theory_items_unique = 22`, `1` `test(` di `tests/selftest.test.ts`, `19` berkas terlacak, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022f/results.json`):** `720` sel, `434.880` skenario deterministik (`scenarios.csv.gz` `2,39 MB`, FNV-1a `3de88386a3a23b22`), `720.000` tarikan MC, `seed = 2026121139`, `2,18 dtk` (`2` worker, RSS `173,6 MiB`), `spec_sha256 = 1fb4b84414175e9e6452f06fded5164e9b507f835b5be7e6b02fbfb786dc0bc4`, `grid_checksum_fnv1a = c497b7625c1968cb` (identik 2× full run; paritas worker `1/2/4/8` = `91318f842c88856e`).
- **Kriteria (`criteria_summary`):** **`13/14` `tercapai`**, **`1/14` `belum tercapai`** (`K10` karena `H6`: akurasi detektor `KRD` pada `<= 100bp` mencapai `0,9609 >= 0,95`, namun `acc50 = 0,9597 < acc200 = 0,9656`; `K12` kini `tercapai` setelah perbaikan `fail_c` mengikuti `SPEC.md` `acc100 < 0,95` pada `F-06`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`.

---

## [day022e] — 2026-12-11

### Ringkasan Sesi 22e — `Lagom` (`day022e_lagom_spt`, Konsep Q23, Quant Penuh)

- **Proyek:** `projects/python/day022e_lagom_spt` (Python `3.11.18`, `numpy 2.4.6`, `scipy 1.17.1`, `logic_lines_total = 983`, `catalog = 0`, `non_catalog = 983` di luar `tests/`, `theory_items_total = theory_items_unique = 22`, `1` `test_lagom_selftest`, `16` berkas terlacak / `files=15` di `results.json`, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022e/results.json`):** `480` sel (`R = 500`, `seed = 2026121123`, `66,58 dtk` pada `8` worker, RSS `100,3 MiB`), `spec_sha256 = 8d9a6347f1e18cbd1266b3cc2a7f1f32efe31448b235379c4e62af819e3de63f`, `grid_checksum_fnv1a = 47c7589fc3f1dd60` (identik 2× full run; paritas worker `1/2/4/8` = `4fcc7bacdd3be5fd`).
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`** (`0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`). Jangkar `A1`–`A8` (`8/8` `tercapai`; `A1` orde `0,53`, galat `8,32e-4`), hipotesis `H1`–`H10` (`10/10` `tercapai`: stabil `kappa=0,15` `Delta_EW=+0,7498`, momentum `kappa=-0,03` `Delta_EW=-0,5744`, netral GBM `kappa=0` `t=2,803`), `0` pelanggaran standar dan `0` peringatan duplikasi teori.

---

## [day022d] — 2026-12-11

### Ringkasan Sesi 22d — `Utsuroi` (`day022d_utsuroi_marchenko`, Konsep Q19, Quant Penuh)

- **Proyek:** `projects/cpp/day022d_utsuroi_marchenko` (C++20 `Apple clang 16.0.0`, `arm64`, stdlib murni, `logic_lines_total = 2.734`, `catalog = 0`, `non_catalog = 2.734` di luar `tests/`, `theory_items_total = theory_items_unique = 24`, `1` `int main(` di `tests/selftest.cpp`, `35` berkas terlacak, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022d/results.json`):** `672` sel (`576` nontrivial, `96` plasebo `rho = 0`), `R(N) = 800/500/240/80`, `seed = 2026121119`, `110,35 dtk` (`4` worker, RSS `26,0 MiB`; turun dari `155,40 dtk` pada `8` worker lewat optimasi `F-08`), `spec_sha256 = a4b364b3fad9b82edef165556bb3bda76b11fe76c7a30183590f3295841d26c1`, `grid_checksum_fnv1a = 1cc53cd1bae9dee0` (identik 2× full run; paritas worker `1/2/4/8` & `-O0/-O2` = `16d2134932a4a93e`).
- **Kriteria (`criteria_summary`):** **`7/14` `tercapai`**, **`1/14` `sebagian`** (`K14`: `o0_o2=selftest_only`), **`5/14` `belum tercapai`** (`K06`: `A11` kini `tercapai` `L1=0,0216` setelah perbaikan `F-05`, namun `A10` `max_z=5,55` terbentur selisih 1-df internal `SPEC.md`; `K07`: `H10` `1,00`; `K09`: `H4` `hampa`; `K10`: `H12` kini `tercapai` `d08=3,95` namun `H13` invarian ortogonal; `K12`: `fail_b=0`, `fail_c=1`), **`1/14` `hampa`** (`K13`: `vacuous_flags` hanya `H4`).

---

## [day022c] — 2026-12-11

### Ringkasan Sesi 22c — `Catasto` (`day022c_catasto_cpp`, Konsep S42, Sim Skala `11e15` Ukuran `day020a`)

- **Proyek:** `projects/cpp/day022c_catasto_cpp` (C++20 `Apple clang 16.0.0`, `arm64`, stdlib murni, `logic_lines_total = 3.271`, `catalog = 154`, `non_catalog = 3.117` di luar `tests/`, `theory_items_total = theory_items_unique = 36`, `1` `int main(` di `tests/selftest.cpp`, `35` berkas terlacak, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022c/results.json`):** `97.200` skenario (`scenarios_all.csv.gz`), `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), `3` neraca independen (luas terdaftar, perkara, anggaran) residu nol, `6.555` SVG unik (`6` tipe grafik, `svgs_all.tar.gz`), `23.040` rekaman trace sentinel (`trace_sentinel_022c.csv.gz`), `127.050` entri manifest logis, runtime full run `61,36 dtk` (8 worker, RSS `31,9 MiB`), `spec_lock_hash = ab2e26970693b1419431a7f1a5558169b0fff76761a669f11348a6b4a5308200`, `det_csv_fnv1a = run1_hash = run2_hash = 44bf1b20204b32dc`, paritas worker `1/2/4/8` & `-O0/-O2` bit-identik `6ed1bd154ab2aaea`.
- **Kriteria & CRN:** **`12/15` `tercapai`**, **`1/15` `sebagian`** (`C15`: portabilitas `-O0`/`-O2` & `/tmp` hanya diuji di selftest `selftest_only`), **`2/15` `belum tercapai`** secara jujur (`C11`: `budget_deficit_unit` konstan `0`; `C13`: `H2` pembalikan tanda medan lulus `+21,44%` terbuka vs `+26,56%` hutan/pesisir, sedangkan `H1` dan `H3` gagal ambang).

---

## [day022b] — 2026-12-11

### Ringkasan Sesi 22b — `Hutong` (`day022b_hutong_go`, Konsep S47, Sim Skala `11e15` Ukuran `day020a`)

- **Proyek:** `projects/go/day022b_hutong_go` (Go `1.22+` / `go1.27.4 darwin/arm64`, stdlib murni `0` `require` eksternal, `logic_lines_total = 3.167`, `catalog = 44`, `non_catalog = 3.123` di luar `*_test.go`, `theory_items_total = theory_items_unique = 36`, `1` `TestSelftest`, `23` berkas terlacak, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022b/results.json`):** `97.200` skenario (`42` kolom domain kebakaran S47 termasuk `_file`, `scenarios_all.csv.gz`), `1.039.380` pasangan berarah/skenario (`101.027.736.000` total, `missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), `3` neraca independen (bangunan, air, penghuni) residu nol, `6.555` SVG unik (`6` tipe grafik, `svgs_all.tar.gz`), `23.040` rekaman trace sentinel (`trace_sentinel_022b.csv.gz`), `127.020` entri manifest logis, runtime full run `0,18 dtk` (8 worker), `spec_sha256 = 77a5daee6a759b990e998f0b9b1ccda3a2c3b77915f4cf181e25bc99f0ac2c8a`, `det_csv_fnv1a = run1_hash = run2_hash = 49e2fc1cbbb3bbff`, paritas worker `1/2/4/8` & `-gcflags="all=-N -l"` bit-identik `2bc1d5cf08e73726`.
- **Kriteria & CRN:** **`15/15` `tercapai`** (seluruhnya terukur nyata di `verify` tanpa literal boolean), `8/8` tuas kebijakan aktif, `3/3` hipotesis `tercapai` dan non-hampa (`H1` pelebaran gang `-38,73%` delay $t = +691,08$; `H2` tangki komunal `-95,37%` kekurangan air $t = +433,38$; `H3` pembalikan tanda kepadatan `POL_3`: menurunkan rugi total `CAP_3` `0,3057 → 0,1490` / `+49,82%` $t = +308,51$, namun menaikkan rugi total `CAP_0` `0,0091 → 0,0258` / `+183,5%`), interaksi `POL_1 × POL_6` $t = -34,88$, plasebo $t = -0,7944$, `vacuous_flags = []`, `0` pelanggaran standar, dan `0` peringatan `SIM-THEORY-DUP`.

---

## [day022a] — 2026-12-11

### Ringkasan Sesi 22a — `Isegoria` (`day022a_isegoria_kyle`, Konsep Q27, Quant Setengah)

- **Proyek:** `projects/python/day022a_isegoria_kyle` (Python `3.11.18`, `numpy 2.4.6`, `scipy 1.17.1`, `logic_lines_total = 1.249`, `catalog = 3`, `non_catalog = 1.246`, `theory_items_total = theory_items_unique = 24`, `tests_count = 1`, `16` berkas terlacak, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day022a/results.json`):** `90` sel nontrivial + `90` sel plasebo (`R = 400`, `seed = 2026121101`, `0,74 dtk` pada 8 worker, puncak RSS `95,05 MB`), `spec_sha256 = 1d0351446045a39599e4898260a7b22116c142881e79b96e590be964629a2502`, `grid_checksum_fnv1a = 6623c719dc32e628` (identik pada 2× full run; paritas worker `1/2/4/8` = `27f983ac75c8869d`).
- **Kriteria (`criteria_summary`):** **`9/10` `tercapai`**, `1/10` `belum tercapai` (`K07_H4PlaceboControl`: sinyal derau $v' \perp v$ menimbulkan kerugian dampak harga $-\lambda \beta^2 \Sigma_0 = -0,2572$, $t = -8,3526$), `0` `hampa`, `vacuous_flags = []`. Jangkar `A1`–`A5` (`A3 = 8,47e-13`, `A4 = 1,41e-14`), hipotesis `H1`–`H3` (`N=32` vs `N=1` laba MC $t = +6,48$), dan bagian unik `QNT-06` ($p = 0,2558$, $R^2 = 0,9960$, `p_spread = 0`) seluruhnya `tercapai`.

---

## [day021p] — 2026-12-10

### Ringkasan Sesi 21p — `Jiaozi` (`day021p_jiaozi_ts`, Konsep S46, Sim Skala `11e15` Ukuran `day020a`)

- **Proyek:** `projects/typescript/day021p_jiaozi_ts` (TypeScript `5.8.2`, `@types/node 22.13.10`, `ES2022`/`NodeNext`/`strict: true`, `0` dependensi runtime, Node `v24.21.0 arm64`, `logic_lines_total = 4.862`, `catalog = 29`, `non_catalog = 4.833` dari `src/` tanpa `tests/`, `theory_items_total = theory_items_unique = 36`, `1` `test()` `node:test`, `27` berkas terlacak, `dist/` tak terlacak, `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Hasil Biner (`outputs/day021p/results.json`):** `97.200` skenario (`40` kolom domain moneter S46, `scenarios_all.csv.gz` `8,3 MB`), `1.039.380` pasangan berarah/skenario (`101.027.736.000` total, `missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), `3` neraca independen (token, cadangan, pembayaran) residu nol, `6.555` SVG unik (`6` struktur grafik, `663`–`3.526` B, `svgs_all.tar.gz` `735 KB`), `23.040` rekaman trace sentinel (`321 KB`), `127.020` entri manifest logis, runtime full run `78,88 dtk` / `81,36 dtk` (8 worker, puncak RSS `255,3 MB`), `det_csv_fnv1a = run1_hash = run2_hash = 3f60d780ac0a93ed`, paritas worker `1/2/4/8` & `node --no-opt` bit-identik `ed755094d8d69011`.
- **Kriteria & CRN:** `15/15` kriteria `tercapai` (seluruhnya terukur nyata di `make verify` tanpa literal boolean), `8/8` tuas kebijakan aktif, `3/3` hipotesis trade-off moneter `tercapai` dan non-hampa (`H1` demurrage `+36,69%` velocity / `-12,60%` trust; `H2` tarif berjenjang `-26,35%` run peak / `+22,64%` small-holder discount; `H3` kliring `+24,36%` acceptance / `+76,11%` lag), interaksi `POL_2 × POL_5` bersifat `sub_additive_substitution` (`+46.661,1`), plasebo bit-identik & tak signifikan (`t = +0,231`), `vacuous_flags = []`, `0` pelanggaran standar dan `0` peringatan `SIM-THEORY-DUP`.

---

## [day021-fixes] — 2026-12-10

### Perbaikan Audit Day 21 (`21a`–`21o`, bukan sesi baru)

- **Standar & Guard (`fb1b3998f8`):** memperketat `scripts/check_project_standard.py`, `docs/standar/QUANT.md` (`QNT-18`, `QNT-19`), `docs/standar/SIM.md` (`SIM-10` baris logika produksi non-tes), `scripts/preflight.py`, dan `tests/test_standar_gate.py` (`13 passed`), serta memperbarui `docs/standar/STANDAR.lock` (`versi_standar`: `8c9a0e68c766f9c1c646c40e3fafead95932770ab4249e54e3b4ca4a54f96499` → `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`).
- **Perbaikan Quant (`21f`–`21o`, `1341c2f479`..`329cc65f8e`):** menegakkan status `hampa` pada `21o` `H8_Placebo_P0` (`F-01`), mengganti seluruh argumen literal `true`/cek paritas trivial di jalur `run` dengan verifikasi nyata atau label jujur `selftest_only` (`F-02`; `21n` `12/14` → `11/14`, `21o` `9/14` → `8/14`), memperbaiki identitas jangkar `QNT-13` pada `21j` `K03`, `21l` `K04`, dan `21m` `A4` (`F-03`), memformat jangkar ilmiah di `21o` (`F-10`), menghapus *dead code* `forwardPair` di `21m` (`F-11`), menghilangkan `se`/`t_stat`/`cohen_d` dari plasebo analitik `21m`/`21n` (`F-12`), dan menambah catatan errata `F-07`/`F-09`.
- **Perbaikan Sim (`21a`–`21c`, `e23fd4bf5e`):** mengecualikan `tests/`/`*_test.go` dari `logic_lines_non_catalog` tanpa *padding* (`F-05`: `21a` `3.058`, `21b` `2.733 < 2.775`, `21c` `2.716 < 2.775`), menginisialisasi `vacuous_flags = []` di `21a` (`F-06`), mengganti cek `C04`/`C07`/`C14`/`C15` menjadi verifikasi nyata (`F-02`/`F-08`; `21a` `14/15` + `1 sebagian`, `21b`/`21c` `14/15` + `1 belum tercapai`), menulis ulang butir teori Bagian 9 hingga `0` peringatan `SIM-THEORY-DUP` (`F-04`), dan mencatat penyebab nilai `no_show` identik di errata.
- **Arsip & Verifikasi:** laporan rinci di `docs/analisis/day021_fixes.md` (tetap menjaga `docs/analisis/day021_review.md`); seluruh 15 proyek Day 21 mencatat `0` pelanggaran `check_project_standard.py`, `check_docs.py` `0` pelanggaran, `build_book_data.py --check` `0` galat, dan seluruh 15 checksum serta 18 arsip identik bit-demi-bit.

---

## [day021o] — 2026-12-10

### Ringkasan Sesi 21o — `Symposion` (`day021o_symposion_varswap`, Konsep Q10, Quant Penuh)

- **Proyek:** `projects/cpp/day021o_symposion_varswap` (C++20 stdlib murni, `0` pustaka eksternal, `-ffp-contract=off`, `logic_lines_total = 1.743`, `catalog = 6`, `non_catalog = 1.737`, `theory_items_total = theory_items_unique = 18`, `tests_count = 1`, `loop_allocs = 0`).
- **Hasil Biner (`outputs/day021o/results.json`):** `500` sel replikasi + `20` kombinasi MC QE (`R = 48, M = 2000`, `13,77 dtk`, 8 worker), `spec_sha256 = e3e2cfdb5aa81de73073329fb9afdb8c2d9987e7460a7402b76c903649f3c093`, `grid_checksum_fnv1a = 0xc481b485acd75ed8` (paritas `1/2/4/8` worker & `-O0/-O2` bit-identik: `0x2cb0c2448213781a`).
- **Kriteria (`criteria_summary`):** `9/14 tercapai`, `2 sebagian` (`K05`: `fine=3.78e-6` di `P2 T=2.0`; `K08`: `max_rel=0.2657, mono=true`), `3 belum_tercapai` (`K03`: `A3=1.97e-7`; `K07`: `H1` `P2/P3 T=2.0` `-0.075/0.491` akibat ekor `L=3`; `K12`: `fail=true`), `0 hampa` (`P0` tercatat di `vacuous_flags`).

---

## [day021n] — 2026-12-10

### Ringkasan Sesi 21n — `Cynefin` (`day021n_cynefin_kou`, Konsep Q06, Quant Penuh)

- **Proyek:** `projects/go/day021n_cynefin_kou` (Go 1.22+ stdlib murni, `0` `require` eksternal, `logic_lines_total = 2.300`, `catalog = 8`, `non_catalog = 2.292`, `theory_items_total = theory_items_unique = 20`, `tests_count = 1`, `route = gil_pelaez`).
- **Hasil Biner (`outputs/day021n/results.json`):** `540` sel grid (`360` nontrivial + `180` plasebo $\lambda = 0$) $\times R = 480$ replikasi CRN (`259.200` sel-replikasi, `1,88 dtk`, 8 worker), `spec_sha256 = 26daaa54e8e266e8495d6d88ae25a65f02b20a53b4e415b67c498cb3d26bead0`, `grid_checksum_fnv1a = 0x1f218cbcf9cf7fae` (paritas `1/2/4/8` worker bit-identik pada mode `small`: `0x5edfdb004de6a22f`).
- **Kriteria (`criteria_summary`):** `12/14 tercapai`, `2 sebagian` (`K02`: paritas PIDE `4.82e-4` meski COS/Transform/Merton `3.03e-11`; `K07`: `H1` Put `K=75` `t = -1.37` belum signifikan sedangkan `H2` Call `K=125` `t = -13.87` dan `H10` Digital `K=125` `t = -17.39`), `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`.

---

## [day021m] — 2026-12-10

### Ringkasan Sesi 21m — `Oikos` (`day021m_oikos_quanto`, Konsep Q11, Quant Penuh Skala 3×)

- **Proyek:** `projects/typescript/day021m_oikos_quanto` (TypeScript Node 24, `0` runtime dependencies, skala **3×** dari `day021l`: `logic_lines_total = 3.019`, `catalog = 4`, `non_catalog = 3.015`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`, `dist/` tidak terlacak).
- **Hasil Biner (`outputs/day021m/results.json`):** `108` sel grid $\times$ `R = 96` replikasi (`10.368` sel-replikasi, `2,34 dtk`, 4 worker), `grid_checksum_fnv1a = 0x7de6e3bc8fe8eed3` (paritas `1/2/4/8` worker bit-identik pada mode `small`: `0xef2039b95097c9fd`).
- **Kriteria (`criteria_summary`):** `14/14 tercapai`, `0 sebagian`, `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`. `8` jangkar (`A1`–`A8`: PDE 2D ADI `0.01387`, Girsanov `z=0.66`, `cegaQ=-5.98 < 0 < cegaC=8.23`) dan `10` hipotesis Bonferroni ($z_{\text{crit}}=2.8070$, defisit hedging `FLIP` `-9.04` dengan `t=88.89`) seluruhnya `tercapai`.

---

## [day021l] — 2026-12-10

### Ringkasan Sesi 21l — `Harmonia` (`day021l_harmonia_riskparity`, Konsep Q16, Quant Penuh)

- **Proyek:** `projects/ruby/day021l_harmonia_riskparity` (Ruby 3.3+ stdlib murni, `0` gem eksternal, `logic_lines_total = 1.040`, `catalog = 4`, `non_catalog = 1.036`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`, `Process.fork` + `IO.pipe`).
- **Hasil Biner (`outputs/day021l/results.json`):** `36` sel grid (`3` struktur $\times$ `3` $N$ $\times$ `4` $T$, `R = 32`, `6,00 dtk`, 4 worker), `spec_sha256 = 980d0aa55b0817ee331d0f11cd837e60ab34d248b300178f2084a20523e2244c`, `grid_checksum_fnv1a = 0x9fb09adb7cc007a4` (paritas `1/2/4/8` worker bit-identik pada mode `small`: `0x6cad068ced286da6`).
- **Kriteria (`criteria_summary`):** `13/14 tercapai`, `1 sebagian` (`K05`: `multi_diff = 1.70e-9 <= 1e-8`, `conv = 144/144`), `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`. `ERC` lebih stabil bobotnya dibanding `GMV` (`t = 22.94`), menurunkan `rc_max_dev` & varians OOS dibanding `EW` (`min_t = 61.06`), dan bebas bias pada plasebo `ISO_PLB`.

---

## [day021k] — 2026-12-10

### Ringkasan Sesi 21k — `Phronesis` (`day021k_phronesis_lsmc`, Konsep Q07, Quant Penuh)

- **Proyek:** `projects/python/day021k_phronesis_lsmc` (Python 3.11+ `.venv`, stdlib + `numpy`/`scipy` saja, `logic_lines_total = 1.178`, `catalog = 19`, `non_catalog = 1.159`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`, `OMP/OPENBLAS/MKL_NUM_THREADS=1`).
- **Hasil Biner (`outputs/day021k/results.json`):** `17` sel grid (`12` utama + `3` sapuan $N_{\text{train}}$ + `2` plasebo, `R = 32`, `14,82 dtk`, 4 worker), `spec_sha256 = 654f4e9947b16f305850e44df073591465b68c1485241e4f775ff9a06d477596`, `grid_checksum_fnv1a = 0xa4a530b515cd69c6` (paritas `1/2/4/8` worker bit-identik pada mode `small`: `0x50935a9b9f450ccf`).
- **Kriteria (`criteria_summary`):** `14/14 tercapai`, `0 sebagian`, `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`. *Duality gap* `BERM_PUT` ($S_0=36$) menyempit `0.0614 -> 0.0326` ($t = 22.66$), mengapit PDE `4.4421` oleh `[4.4414, 4.4740]`; bias *in-sample* meluruh `+0.2365 -> +0.0112` ($t = 13.05$); plasebo `PLB_CALL` bebas bias palsu.

---

## [day021j] — 2026-12-10

### Ringkasan Sesi 21j — `Eunomia` (`day021j_eunomia_barrier`, Konsep Q01, Quant Penuh)

- **Proyek:** `projects/cpp/day021j_eunomia_barrier` (C++20 stdlib + `std::thread`, 0 pustaka eksternal, `-ffp-contract=off`, `logic_lines_total = 1.829`, `catalog = 29`, `non_catalog = 1.800`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`, `loop_allocs == 0`, 0 peringatan).
- **Hasil Biner (`outputs/day021j/results.json`):** `48` sel grid (`8` kontrak $\times$ `6` $m$, `R = 32`, `2,62 dtk`, 4 worker), `spec_sha256 = 8f8c6a25773bc34e51da7892fd2240e004eea63463b3ff19b403c5886497297f`, `grid_checksum_fnv1a = 0x379b816711ae8f37` (paritas `1/2/4/8` worker dan `-O0` vs `-O2` bit-identik di mode `small`: `0xcde4338cb15a1b20`).
- **Kriteria (`criteria_summary`):** `13/14 tercapai`, `0 sebagian`, `1 belum tercapai` (`K06`: `p_bgk = 1.5073` pada `DOC_H90` super-konvergen melampaui batas atas `[0.85, 1.15]`, sedangkan `UOC_H125` `p_bgk = 1.0099`), `0 hampa`, `0 belum diketahui`.

---

## [day021i] — 2026-12-10

### Ringkasan Sesi 21i — `Meraki` (`day021i_meraki_shrinkage`, Konsep Q18, Quant Penuh)

- **Proyek:** `projects/go/day021i_meraki_shrinkage` (Go 1.22+ stdlib murni, `0` `require` eksternal, `logic_lines_total = 1.579`, `catalog = 17`, `non_catalog = 1.562`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`, `go test -race` & `go vet` bersih).
- **Hasil Biner (`outputs/day021i/results.json`):** `45` sel grid (`3` struktur $\times$ `3` $p$ $\times$ `5` $c$, `R = 32`, `0,34 dtk`, 4 worker), `spec_sha256 = 320f6dc53ad507696a272311dda088040b82c19463ab15e44843cf107fd5e8fb`, `grid_checksum_fnv1a = 0xee089103ca3f1903` (deterministik penuh & paritas worker `1/2/4/8` identik pada mode `small`: `0x9d6f51361312eb01`).
- **Kriteria (`criteria_summary`):** `13/14 tercapai`, `0 sebagian`, `1 belum tercapai` (`K05`: `PRIAL` `TOEPLITZ` `97,38%`, namun `FACTOR` `68,49% < 80%` akibat *spike* rank-1), `0 hampa`, `0 belum diketahui`. Konsistensi $\hat{\delta}_{\text{LW}}$ (`bias50 = 0,0010`, `t = 5,48`), keunggulan GMV OOS (`t = 12,64`), ketahanan SPD pada $c \in \{1, 2\}$, dan plasebo `ISO_PLB` (`delta_lw = 0,9829`) seluruhnya `tercapai`.

---

## [day021h] — 2026-12-10

### Ringkasan Sesi 21h — `Techne` (`day021h_techne_breeden`, Konsep Q14, Quant Penuh)

- **Proyek:** `projects/typescript/day021h_techne_breeden` (TypeScript `ES2022` Node `v24.21.0`, `0` runtime dependencies, `logic_lines_total = 1.364`, `catalog = 6`, `non_catalog = 1.358`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`, `dist/` tidak terlacak).
- **Hasil Biner (`outputs/day021h/results.json`):** `120` sel grid (`2` model $\times$ `5` $\sigma_\varepsilon$ $\times$ `4` $\Delta K$ $\times$ `3` estimator, `R = 32`, `0,08 dtk` / `0,06 dtk`, 4 worker), `spec_sha256 = 34d73223e9a96f3dd1d258b37da2881dd9028e0ee02b3111ce9efa205968bdab`, `grid_checksum_fnv1a = 0xdb4cacc100cf1824` (deterministik penuh & paritas worker `1/2/4/8` identik pada mode `small`: `0x454787783e51b63d`).
- **Kriteria (`criteria_summary`):** `14/14 tercapai`, `0 sebagian`, `0 belum tercapai`, `0 hampa`, `0 belum diketahui`. Rasio amplifikasi `FD_RAW` `1,0244`, hukum pangkat (`slope_eps = 1,0012`, `slope_dk = -2,0036`), `CONVEX_PROJ` `neg_rate = 0`, `TIKHONOV` menurunkan $L_2$ hingga `33x` (`t = 73,69`), dan plasebo $\sigma_\varepsilon=0$ (`slope = 1,9981`).

---

## [day021g] — 2026-12-10

### Ringkasan Sesi 21g — `Nomos` (`day021g_nomos_leland`, Konsep Q12, Quant Penuh)

- **Proyek:** `projects/ruby/day021g_nomos_leland` (Ruby 4.0.9 stdlib murni, `0` gem eksternal, `logic_lines_total = 944`, `catalog = 13`, `non_catalog = 931`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`).
- **Hasil Biner (`outputs/day021g/results.json`):** `50` baris grid (`25` sel $(k,N) \times 2$ strategi, `R = 32`, `M = 200`, `9,91 dtk` / `9,61 dtk`, 4 worker), `spec_sha256 = c31ae449f3d3e52450d59596d5388170e758c43448baa1966948b1ae158a5368`, `grid_checksum_fnv1a = 0x85b31d5f86e6a200` (deterministik penuh & paritas worker `1/2/4/8` identik pada mode `small`: `0x758b9d951911c99d`).
- **Kriteria (`criteria_summary`):** `14/14 tercapai`, `0 sebagian`, `0 belum tercapai`, `0 hampa`, `0 belum diketahui`. Pada $k=0.01, N=52$ (interior), `HEDGE_LELAND` memberi `mean_int = +0,0095` vs `-1,0695` pada `HEDGE_BS` (`t = 181,80`), skala $TC_{\text{pv}}$ ($\alpha_N = 0,4871$, $\alpha_k = 0,9187$), rezim $Le = 2,533 > 1$ (`long` NaN, `t = 4,77`), serta audit interior vs penuh (`-0,6386`).

---

## [day021f] — 2026-12-10

### Ringkasan Sesi 21f — `Metis` (`day021f_metis_rannacher`, Konsep Q03, Quant Penuh)

- **Proyek:** `projects/python/day021f_metis_rannacher` (Python 3.11.18 `stdlib` + `numpy`/`scipy`, `logic_lines_total = 1.191`, `catalog = 5`, `non_catalog = 1.186`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`, `OMP_NUM_THREADS=1` & `OPENBLAS_NUM_THREADS=1`).
- **Hasil Biner (`outputs/day021f/results.json`):** `106` sel grid (`R = 32` kontrak sintetis `PCG64`, `7,20 dtk` / `6,90 dtk`, 4 worker), `spec_sha256 = 623c4c2ac7273991a5db386441148a6d412c0fca6f90dec7d57c01e2da7f3e1c`, `grid_checksum_fnv1a = 0x9efa1c0c5650ba20` (deterministik penuh & paritas worker `1/2/4/8` identik pada mode `small`: `0x2ef43de49d2a8c27`).
- **Kriteria (`criteria_summary`):** `14/14 tercapai`, `0 sebagian`, `0 belum tercapai`, `0 hampa`, `0 belum diketahui`. Redaman `tv_excess_gamma` `RAN_4` vs `CN_PURE` pada $\lambda \ge 4$ mencapai `99,98%` (`t_stat = 31,74`), konvergensi temporal `RAN_4 = 1,8774` vs `IE_PURE = 0,9973`, MC+LRM cocok (`max_z = 1,904`), dan plasebo `PLB_SMOOTH` bersih (`1,03e-7`).

---

## [day021e] — 2026-12-10

### Ringkasan Sesi 21e — `Chronos` (`day021e_chronos_lookback`, Konsep Q02, Quant Penuh)

- **Proyek:** `projects/cpp/day021e_chronos_lookback` (C++20 tanpa dependensi eksternal, `logic_lines_total = 1.654`, `catalog = 51`, `non_catalog = 1.603`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`, `loop_allocs = 0`, 0 peringatan compiler).
- **Hasil Biner (`outputs/day021e/results.json`):** `88` sel grid (`N = 16.384`, `R = 32`, `38,93 dtk` / `41,59 dtk`, 8 worker), `spec_sha256 = 74b19500d2cd1a9ccef76a74a7a7a0a752189f7c6ff1c1ccfa7f940be5c8b9d5`, `grid_checksum_fnv1a = 0xe4f98694202a0409` (deterministik penuh & paritas worker `1/2/4/8` serta `-O0` vs `-O2` identik pada mode `small`: `0x6c5192853577b0f9`).
- **Kriteria (`criteria_summary`):** `14/14 tercapai`, `0 sebagian`, `0 belum tercapai`, `0 hampa`, `0 belum diketahui`. GSG vs kuadratur refleksi 2D (`1.066e-13` float, `2.096e-13` fixed & `r=0`), `H1_SqrtDtScaling` (`float=0.4793`, `fix=0.4650`), `H2_BridgeUnbiased` (`min_ratio = 56.23x`, `max |z| = 1.862`), `H3_BGKCorrection` (`min_reduction = 93.78%`), plasebo Eropa (`0` diff bit-demi-bit) dan simetri refleksi (`z = 0.722`) seluruhnya `tercapai`.

---

## [day021d] — 2026-12-10

### Ringkasan Sesi 21d — `Kosmos` (`day021d_kosmos_sobol`, Konsep Q04, Quant Penuh)

- **Proyek:** `projects/go/day021d_kosmos_sobol` (Go 1.22+ tanpa dependensi eksternal, `logic_lines_total = 2.253`, `catalog = 42`, `non_catalog = 2.211`, `theory_items_total = theory_items_unique = 15`, `tests_count = 1`, `go vet` & `-race` bersih).
- **Hasil Biner (`outputs/day021d/results.json`):** `178` sel grid (`N = 16.384`, `R = 32`, `25,15 dtk` / `26,65 dtk`, 8 worker), `spec_sha256 = a90401259bc9a7a35753e1e46af4b22de14b7d8bc881096b746968856169128a`, `grid_checksum_fnv1a = 0xd03ef1a0d479a06d` (deterministik penuh & paritas worker `1/2/4/8` identik pada mode mini `0x30ae4200f83f4839`).
- **Kriteria (`criteria_summary`):** `13/14 tercapai`, `1/14 sebagian` (`C13 H3_EffectiveDim`: syarat kontras `d=64` tercapai `1.49 <= 3.0` dan `12175.09 >= 30.0`, namun Spearman `log gain` vs `-d_eff` = `0.4149 < 0.80`), `0 belum tercapai`, `0 hampa`, `0 belum diketahui`. `H1_BridgeAsian` (`gain = 311.97`) dan `H2_ConstructionOrder` (`ratio = 43.58`) tercapai; plasebo `ODD` (`max |z| = 2.15`) dan `PLACEBO_IID` (`0.6891 <= 1.26`) tercapai.

---

## [Standar Quant] — 2026-12-10 · Perkuat standar quant (`QNT-11`–`QNT-17`)

- **`docs/standar/QUANT.md`**: Menambahkan `7` aturan wajib baru (`QNT-11` s.d. `QNT-17`) yang mengadopsi pelajaran audit Day 18 (evaluasi status dari nilai terukur, `results.json` murni dari program proyek, kunci jangkar lengkap, uji `hampa` dan `vacuous_flags`, volume jujur `logic_lines_*` dan `theory_items_*`, asal data snapshot/sintetis, serta skema `results.json` quant lengkap) ditambah bagian non-wajib `Panduan Pemilihan Bahasa (rekomendasi)`.
- **`scripts/check_project_standard.py` & `scripts/preflight.py`**: Menambahkan pemeriksaan otomatis murah untuk `QNT-11` s.d. `QNT-17` pada cabang `quant` serta mewajibkan `QNT-11` s.d. `QNT-17` di `_required_rule_ids` khusus `quant` (tanpa mengubah perilaku `sim`), beserta kasus uji baru di `tests/test_standar_gate.py`.
- **`docs/standar/TEMPLATE_PROMPT_QUANT.md`, `docs/standar/README.md`, & `docs/standar/STANDAR.lock`**: Memperbarui template prompt quant dengan blok `Pelajaran Day 18 (wajib)` dan skema `results.json`, mencatat kepatuhan proyek quant sesi `>=101` (`day014g`: `9`, `day014h`: `12`, `day018h`: `9` pelanggaran; proyek lama tidak diubah), menambahkan tabel status konsep `Q01`–`Q50` (`1` dipakai, `49` belum dipakai), dan mengunci ulang `STANDAR.lock` (`8cfda5083bc0b7bcb9fd96485622ca2bbbf097fe308e5b55a350a652a8d635cd` → `8c9a0e68c766f9c1c646c40e3fafead95932770ab4249e54e3b4ca4a54f96499`).

---

## [day021c] — 2026-12-10

### Ringkasan Sesi 21c — `Iriai` (`day021c_iriai_c`, Konsep S40, Skala `11e15`)

- **Proyek:** `projects/c/day021c_iriai_c` (C11 tanpa pustaka eksternal, `logic_lines_total = 2.805`, `catalog = 27`, `non_catalog = 2.778`, `total_lines = 3.161`, 0 peringatan kompilasi, portabel `-O0` vs `-O2`).
- **Hasil Biner (`outputs/day021c/results.json`):** `97.200` skenario (`54,74 dtk` / `55,30 dtk` sim, 8 worker), `det_csv_fnv1a = run1_hash = run2_hash = 415259a475ea55d0`, `worker_parity_fnv1a = small_csv_fnv1a = b5dd3adbc824e639`, `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), residu 3 neraca (`Wood`, `FuelOrder`, `RangerSlot`) = `0`.
- **Kriteria:** `15/15 tercapai`, `0 belum tercapai`, `0 hampa`, `constant_columns = 0`. `H1_POL2_PoachHearthWait`, `H2_POL5_PrebookNoShow`, dan `H3_POL4_PatrolOffseasonIdle` seluruhnya didukung (`interaction = +4.745,10`, plasebo identik bit demi bit pada jalur label-nol).
- **Arsip:** `scenarios_all.csv.gz` (`4,9 MB`), `svgs_all.tar.gz` (`470 KB`, `6.555` SVG, `6` jenis, `6.555` hash unik), `traces/trace_sentinel_021c.csv.gz` (`68 KB`, `11.880` rekaman), `manifest_entries = 115.860`.

---

## [day021b] — 2026-12-10

### Ringkasan Sesi 21b — `Allmend` (`day021b_allmend_cpp`, Konsep S38, Skala `11e15`)

- **Proyek:** `projects/cpp/day021b_allmend_cpp` (C++20 tanpa pustaka eksternal, `logic_lines_total = 2.805`, `catalog = 30`, `non_catalog = 2.775`, `total_lines = 3.181`, 0 peringatan kompilasi, portabel `-O0` vs `-O2`).
- **Hasil Biner (`outputs/day021b/results.json`):** `97.200` skenario (`46,33 dtk` / `45,33 dtk` sim, 8 worker), `det_csv_fnv1a = run1_hash = run2_hash = e8df5b589c76685c`, `worker_parity_fnv1a = small_csv_fnv1a = 700815802816568c`, `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), residu 3 neraca (`Forage`, `HerdDay`, `PatrolSlot`) = `0`.
- **Kriteria:** `15/15 tercapai`, `0 belum tercapai`, `0 hampa`, `constant_columns = 0`. `H1_POL2_TrampleSmallFlockWait`, `H2_POL5_PrebookNoShow`, dan `H3_POL4_TrespassWinterIdle` seluruhnya didukung (`interaction = -1.373,53`, plasebo identik bit demi bit pada jalur label-nol).
- **Arsip:** `scenarios_all.csv.gz` (`4,0 MB`), `svgs_all.tar.gz` (`468 KB`, `6.555` SVG, `6` jenis, `6.555` hash unik), `traces/trace_sentinel_021b.csv.gz` (`48 KB`, `11.880` rekaman), `manifest_entries = 115.860`.

---

## [day021a] — 2026-12-10

### Ringkasan Sesi 21a — `Ondol` (`day021a_ondol_go`, Konsep S37, Skala `11e15`)

- **Proyek:** `projects/go/day021a_ondol_go` (Go 1.22+ tanpa dependensi eksternal, `logic_lines_total = 3.138`, `catalog = 36`, `non_catalog = 3.102`, `total_lines = 3.610`, `go vet` & `go test -race` bersih, portabel `-gcflags="all=-N -l"` vs default).
- **Hasil Biner (`outputs/day021a/results.json`):** `97.200` skenario (`60,37 dtk` / `56,62 dtk` sim, 8 worker), `det_csv_fnv1a = run1_hash = run2_hash = 4c40606d90fb344b`, `worker_parity_fnv1a = small_csv_fnv1a = 0b956f7339a4267d`, `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), residu 3 neraca (`Heat`, `Retrofit`, `CrewSlot`) = `0`.
- **Kriteria:** `15/15 tercapai`, `0 belum tercapai`, `0 hampa`, `constant_columns = 0`. `H1_POL2_PeakNewblockWait`, `H2_POL5_PrebookNoShow`, dan `H3_POL4_ColdSummerIdle` seluruhnya didukung (`interaction = +56,925`, plasebo identik bit demi bit pada jalur label-nol).
- **Arsip:** `scenarios_all.csv.gz` (`4,4 MB`), `svgs_all.tar.gz` (`463 KB`, `6.555` SVG, `6` jenis, `6.555` hash unik), `traces/trace_sentinel_021a.csv.gz` (`70 KB`, `11.880` rekaman), `manifest_entries = 115.860`.

---

## [day020c] — 2026-12-09

### Ringkasan Sesi 20c — `Cloaca` (`day020c_cloaca_c`, Konsep S36, Skala `11e15`)

- **Proyek:** `projects/c/day020c_cloaca_c` (C11 tanpa dependensi eksternal, `logic_lines_total = 3.271`, `catalog = 485`, `non_catalog = 2.786`, `total_lines = 4.078`, 0 peringatan kompilasi, portabel `-O0` vs `-O2`).
- **Hasil Biner (`outputs/day020c/results.json`):** `97.200` skenario (`124,28 dtk` / `118,13 dtk`, 8 thread), `det_csv_fnv1a = run1_hash = run2_hash = 6e54c30b3a29c1d7`, `worker_parity_fnv1a = small_csv_fnv1a = fb60241f18f6073f`, `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), residu 3 neraca (`Waste`, `Water`, `CrewSlot`) = `0`.
- **Kriteria:** `15/15 tercapai`, `0 belum tercapai`, `0 hampa`, `constant_columns = 0`. `H1_POL2_OverflowAlleyWait`, `H2_POL5_PrebookNoShow`, dan `H3_POL4_FloodDryIdle` seluruhnya didukung (`interaction_gap = 3616,675`, plasebo identik bit demi bit pada jalur label-nol).
- **Arsip:** `scenarios_all.csv.gz` (`3,8 MB`), `svgs_all.tar.gz` (`488 KB`, `6.555` SVG, `6` jenis, `6.555` hash unik), `traces/trace_sentinel_020c.csv.gz` (`306 KB`, `23.040` rekaman), `manifest_entries = 127.020`.

---

## [day020b] — 2026-12-09

### Ringkasan Sesi 20b — `Annona` (`day020b_annona_cpp`, Konsep S35, Skala `11e15`)

- **Proyek:** `projects/cpp/day020b_annona_cpp` (C++20 tanpa pustaka eksternal, `logic_lines_total = 3.190`, `catalog = 401`, `non_catalog = 2.789`, `total_lines = 4.092`, 0 peringatan kompilasi, portabel `-O0` vs `-O2`).
- **Hasil Biner (`outputs/day020b/results.json`):** `97.200` skenario (`111,26 dtk` / `113,19 dtk`, 8 thread), `det_csv_fnv1a = run1_hash = run2_hash = f8b0754c08f80ef1`, `worker_parity_fnv1a = small_csv_fnv1a = a3e8009956712db6`, `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), residu 3 neraca (`Order`, `Stock`, `Storage`) = `0`.
- **Kriteria:** `15/15 tercapai`, `0 belum tercapai`, `0 hampa`, `constant_columns = 0`. `H1_POL2_PricePeakSmallholderWait`, `H2_POL5_ReservationNoShow`, dan `H3_POL4_ExportIdle` seluruhnya didukung (`interaction_gap = 3250,50`, plasebo identik bit demi bit pada jalur label-nol).
- **Arsip:** `scenarios_all.csv.gz` (`3,6 MB`), `svgs_all.tar.gz` (`484 KB`, `6.555` SVG, `6` jenis, `6.555` hash unik), `traces/trace_sentinel_020b.csv.gz` (`265 KB`, `23.040` rekaman), `manifest_entries = 127.020`.

---

## [day020a] — 2026-12-09

### Ringkasan Sesi 20a — `Bottega` (`day020a_bottega_go`, Konsep S34, Skala `11e15`)

- **Proyek:** `projects/go/day020a_bottega_go` (Go 1.22+ tanpa dependensi eksternal, `logic_lines_total = 3.177`, `catalog = 106`, `non_catalog = 3.071`, `total_lines = 3.681`, `go vet` & `go test -race` bersih, portabel `-gcflags="all=-N -l"` vs default).
- **Hasil Biner (`outputs/day020a/results.json`):** `97.200` skenario (`121,88 dtk` / `119,91 dtk`, 8 worker), `det_csv_fnv1a = run1_hash = run2_hash = fd32da2aed4859c5`, `worker_parity_fnv1a = small_csv_fnv1a = bcc72c70d0a3ce16`, `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), residu 3 neraca (`Apprentice`, `Skill`, `Mentor`) = `0`.
- **Kriteria:** `15/15 tercapai`, `0 belum tercapai`, `0 hampa`, `constant_columns = 0`. `H1_POL2_PeakUnderqualWait`, `H2_POL5_ReservationNoShow`, dan `H3_POL4_FarmIdle` seluruhnya didukung (`interaction_gap = -1467,625`, plasebo identik bit demi bit pada jalur label-nol).
- **Arsip:** `scenarios_all.csv.gz` (`3,6 MB`), `svgs_all.tar.gz` (`483 KB`, `6.555` SVG, `6` jenis, `6.555` hash unik), `traces/trace_sentinel_020a.csv.gz` (`293 KB`, `23.040` rekaman), `manifest_entries = 127.020`.

---

## [day019d] — 2026-12-08

### Ringkasan Sesi 19d — `Kairos` (`day019d_kairos_rs`, Konsep S33, Skala `11e15`)

- **Proyek:** `projects/rust/day019d_kairos_rs` (Rust 2021 tanpa crate eksternal, `#![forbid(unsafe_code)]`, `logic_lines_total = 2.801`, `catalog = 0`, `non_catalog = 2.801`, 0 peringatan `clippy`, 0 `mul_add`).
- **Hasil Biner (`outputs/day019d/results.json`):** `97.200` skenario (`64,09 detik`, 8 worker), `det_csv_fnv1a = run1_hash = run2_hash = c550f7c293bac128`, `worker_parity_fnv1a = small_csv_fnv1a = affe946cb1f29b91`, `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`), residu 3 neraca (`PatientLedger`, `CallLedger`, `AmbulanceLedger`) = `0`.
- **Kriteria:** `15/15 tercapai`, `0 belum tercapai`, `0 hampa`, `constant_columns = 0`. `H1_POL5_CriticalReserveLowWait`, `H2_POL2_DiversionTransport`, dan `H3_POL3_NurseTriageUnder` seluruhnya didukung (`er_crowding_non_additivity = 20.540123`, plasebo identik bita ke kontrol).
- **Arsip:** `scenarios_all.csv.gz` (`5,3 MB`), `svgs_all.tar.gz` (`219 KB`, 6.600 SVG, 6 jenis, 6.600 hash unik), `manifest.txt.gz` (`254 KB`, 105.500 entri logis nyata).

---

## [day019c] — 2026-12-08

### Ringkasan Sesi 19c — `Hanami` (`day019c_hanami_rs`, Konsep S32, Skala `11e15` Volume 5×)

- **Proyek:** `projects/rust/day019c_hanami_rs` (Rust 2021 tanpa crate eksternal, `#![forbid(unsafe_code)]`, `logic_lines_total = 17.897`, `catalog = 15.118`, `non_catalog = 2.779`, 0 peringatan `clippy`, 0 `mul_add`).
- **Hasil Biner (`outputs/day019c/results.json`):** `97.200` skenario (`58,98 detik`, 8 worker), `det_csv_fnv1a = run1_hash = run2_hash = ee1f47d622e793c0`, `worker_parity_fnv1a = small_csv_fnv1a = 50a1bd3987a4392d`, `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`), residu 3 neraca = `0`.
- **Kriteria:** `14/15 tercapai`, `1/15 belum tercapai` (`C11_NoConstantMetricColumns`: `median_recovery_tick` konstan), `0 hampa`. `H1_POL1_QuotaCrowdTurnaway`, `H2_POL3_DispersalSpillover`, dan `H3_POL5_RotationVisits` seluruhnya didukung.
- **Arsip 5×:** `scenarios_all.csv.gz` (`4,8 MB`), `svgs_all.tar.gz` (`979 KB`, 32.800 SVG, 6 jenis, 32.800 hash unik), `manifest.txt.gz` (`1,4 MB`, 527.500 entri logis nyata), `traces/trace_sentinel.csv.gz` (`5,7 KB`).

---

## [day019b] — 2026-12-08

### Ringkasan Sesi 19b — `Komorebi` (`day019b_komorebi_cpp`, Konsep S31, Skala `11e15`)

- **Proyek:** `projects/cpp/day019b_komorebi_cpp` (C++20 tanpa pustaka eksternal, 2.780 baris logika non-katalog, 0 peringatan, `-O0 == -O2`).
- **Hasil Biner (`outputs/day019b/results.json`):** `97.200` skenario (`64,91 detik`, 8 worker), `det_csv_fnv1a = run1_hash = run2_hash = 941acfd431ebbb53`, `worker_parity_fnv1a = small_csv_fnv1a = 5a3bb54a4f0fa9df`, `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`, `loop_allocs = 0`), residu 3 neraca = `0`.
- **Kriteria:** `15/15 tercapai`, `0 hampa`; `H1_POL2_PeakFlexWait`, `H2_POL5_ReservationNoShow`, dan `H3_POL4_HighwayIdle` seluruhnya didukung dan non-hampa.
- **Arsip:** `scenarios_all.csv.gz` (`5,1 MB`), `svgs_all.tar.gz` (`313 KB`, 6.600 SVG, 6 jenis, 6.600 hash unik), `manifest.txt.gz` (`254 KB`, 105.500 entri logis nyata), `traces/trace_sentinel.csv.gz` (`4,5 KB`).

---

## [day019a] — 2026-12-08

### Ringkasan Sesi 19a — `Xenia` (`day019a_xenia_rs`, Konsep S30, Skala `11e15`)

- **Proyek:** `projects/rust/day019a_xenia_rs` (Rust 2021 tanpa crate eksternal, `#![forbid(unsafe_code)]`, 2.796 baris logika non-katalog, 0 peringatan `clippy`, 0 `mul_add`).
- **Hasil Biner (`outputs/day019a/results.json`):** `97.200` skenario (`59,43 detik`, 8 worker), `det_csv_fnv1a = run1_hash = run2_hash = 88203f2e830c67f1`, `worker_parity_fnv1a = small_csv_fnv1a = 2931955441e2f6a4` (identik `release` vs `dev`), `1.039.380` pasangan berarah/skenario (`missing_pairs = 0`, `self_pairs = 0`), residu 3 neraca = `0`.
- **Kriteria:** `13/15 tercapai`, `2/15 hampa` (`C12_AntiVacuousAudit`, `C13_CRNAndHypotheses`) karena `H3_POL3_DispersalAccess` memiliki `se_min = 1.00e-9 < 1e-6` (`tb = 85000000.00`). `H1_POL4_NeedWaitTradeoff` dan `H2_POL5_JobLanguageTradeoff` didukung dan non-hampa.
- **Arsip:** `scenarios_all.csv.gz` (`5,1 MB`), `svgs_all.tar.gz` (`319 KB`, 6.600 SVG, 6 jenis, 6.600 hash unik), `manifest.txt.gz` (`254 KB`, 105.500 entri logis nyata), `traces/trace_sentinel.csv.gz` (`5,0 KB`).

---

## [Perbaikan Day 18] — 2026-12-08 · Perbaikan Temuan Audit Sesi `day018d`–`day018l` & Guard Standar

### Diperbaiki
- **`day018d` (`day018d_transhumance_cpp`)**: Generator `src/output.cpp` diperbaiki agar mengeluarkan seluruh `15` kunci wajib `SIM-06` (`spec_sha256` & `spec_lock_hash`, `run_completed_without_errors`, `tests_count`, `runtime`, `counts` dengan `manifest_entries=159.935`, `policy_crn_summary`, `vacuous_flags`, `schema_audit`) serta evaluasi dinamis `C01`–`C15` langsung dari biner (*full run* `66,41 s`, `det_csv_fnv1a=30fd7d2b46fc7228`). Hasil jujur: `14/15` `tercapai`, `1/15` `belum tercapai` (`C11_NoConstantColumns`: `constant_columns=1`, `migr_drive_mean=0.699559`).
- **`day018j` (`day018j_pharos_rs`)**: Generator `src/output.rs` dilengkapi seluruh kunci wajib `SIM-06`, evaluasi kriteria dinamis + status `hampa` (`SIM-08`), manifest nyata `105.500` entri (`manifest.txt.gz`, `324 KB`), serta kompresi `trace_sentinel.csv` (`2,48 MiB`) menjadi `trace_sentinel.csv.gz` (`321 KB`, pelacakan berkas mentah dihentikan lewat `git rm --cached` + `.gitignore`). *Full run* (`88,98 s`, `det_csv_fnv1a=c898a0511e703ea6`): `13/15` `tercapai`, `2/15` `hampa` (`C12`, `C13` karena `H3` `|t_a|=1486,96 > 1000`).
- **`day018k` (`day018k_madang_rs`)**: Generator `src/output.rs` diubah ke evaluasi dinamis `C01`–`C15`, hash `small_csv_fnv1a` nyata, dan manifest `105.500` entri (`manifest.txt.gz`, `324 KB`). *Full run* (`50,67 s`, `det_csv_fnv1a=cd07f49b85f28a47`): `15/15` `tercapai` (`vacuous_flags=[]`).
- **`day018l` (`day018l_agora_cpp`)**: Generator `src/output.cpp` diubah ke evaluasi dinamis `C01`–`C15` + status `hampa` (`SIM-08`), manifest `105.500` entri (`manifest.txt.gz`, `323 KB`), dan dokumen diselaraskan. *Full run* (`68,12 s`, `det_csv_fnv1a=2cc89da14ecdc9c5`): `13/15` `tercapai`, `2/15` `hampa` (`C12`, `C13` karena `H2` `t_b=45540,13`/`d_b=438,21` & `H3` `t_a=2226,57`).
- **`day018e`, `day018f`, `day018g` (tanpa full run)**: Generator dan dokumen Bagian 8 diperbarui untuk melaporkan terpisah `logic_lines_total`, `logic_lines_catalog`, `logic_lines_non_catalog`, `theory_items_total`, dan `theory_items_unique` (hitung ulang statis) serta evaluasi kriteria dinamis di `18e/src/output.cpp`.
- **`scripts/check_project_standard.py`**: Ditambahkan guard murah (`< 5 s`) untuk mendeteksi status kriteria identik tanpa nilai terukur (`UMM-03`), ketiadaan `manifest_entries`/`logical_manifest_entries` (`SIM-10`), `C12=tercapai` saat `vacuous_flags` tidak kosong (`SIM-08`), dan berkas terlacak non-`.gz` `> 1 MiB` termasuk di `outputs/dayXXX/` (`UMM-06`).

## [Hari 018l] — 2026-12-07 · Agora: Federasi Pasar Terbuka dan Pedagang Kaki Lima Sintetis (C++20, Sim S29, Skala 11e15)

### Ditambahkan (`day018l`)
- Proyek C++20 murni tanpa dependensi eksternal (`projects/cpp/day018l_agora_cpp/`, `2.782` baris logika / `3.110` total, `0` peringatan `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, grep terlarang bersih, `loop_allocs=0` lewat override `operator new`, paritas `workers 1/2/4/8`, `-O0` vs `-O2`, dan `/tmp` bit-identik `15982d767da4b5e3`):
  - **Skala 11e15 & Model Pasar Terbuka & PKL**: `1.020` entitas (SoA), `330` peran (`22×15`), `30` ekosistem (`DayMarkets`, `NightMarkets`, `FoodStalls`, `FleaGrounds` + `26` komponen sintetis), `10` klaster & graf lorong eksplisit, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`153.617 B` manifest), `3` neraca independen (`max_abs_residual=0`), `8/8` tuas hidup, `H1..H3` lulus (`vacuous_flags_count=2` karena `n=10.800` CRN), dan plasebo bit-identik (`0`).
  - **Output & Verifikasi (`outputs/day018l/`)**: *full run* (`68,12 s`, `8` worker, `det_csv_fnv1a=2cc89da14ecdc9c5`, `det_svg_fnv1a=020b656cdedebef0`, `small_csv_fnv1a=15982d767da4b5e3`), `6.600` SVG valid XML dalam `6` jenis grafik, `105.500` entri manifest (`manifest.txt.gz`), `13/15` `tercapai`, `2/15` `hampa` (`C12_AntiVacuous` & `C13_CRNAndHypotheses`), serta [day018l_sim_agora-cpp.md](project-explanations/day018l_sim_agora-cpp.md) (`36` butir teori).

## [Hari 018k] — 2026-12-07 · Madang: Federasi Telemedisin Pedesaan dan Rujukan Sintetis (Rust 2021, Sim S28, Skala 11e15)

### Ditambahkan (`day018k`)
- Proyek Rust 2021 murni tanpa crate eksternal (`projects/rust/day018k_madang_rs/`, `#![forbid(unsafe_code)]`, `2.785` baris logika / `3.059` total, `cargo clippy --all-targets -- -D warnings` `0` peringatan, `0` `#[allow]`, `0` `.mul_add(`, `1` `#[test]` di `tests/selftest.rs`, paritas `workers 1/2/4/8`, `dev` vs `release`, dan `/tmp` bit-identik `beda7a5f54a9bc2b`):
  - **Skala 11e15 & Model Telemedisin Pedesaan & Rujukan**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`VillageClinics`, `HealthPosts`, `ReferralHospitals`, `MobileUnits` + `26` ekosistem sintetis), `10` klaster & graf layanan eksplisit, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`153.617 B` manifest), `3` neraca independen (`max_abs_residual=0`), `8/8` tuas hidup, `H1..H3` lulus (`vacuous_flags=[]`), substitusi `POL_1×POL_2` (`0,5138`), dan plasebo bit-identik (`0.0`).
  - **Output & Verifikasi (`outputs/day018k/`)**: *full run* (`50,67 s`, `8` worker, `det_csv_fnv1a=cd07f49b85f28a47`, `det_svg_fnv1a=f801255372d0f324`, `small_csv_fnv1a=beda7a5f54a9bc2b`), `6.600` SVG valid XML dalam `6` jenis grafik, `105.500` entri manifest (`manifest.txt.gz`), `15/15` kriteria `tercapai`, serta [day018k_sim_madang-rs.md](project-explanations/day018k_sim_madang-rs.md) (`36` butir teori).

## [Hari 018j] — 2026-12-07 · Pharos: Federasi Jaringan Stasiun Cuaca dan Asimilasi Data Sintetis (Rust 2021, Sim S27, Skala 11e15)

### Ditambahkan (`day018j`)
- Proyek Rust 2021 murni tanpa crate eksternal (`projects/rust/day018j_pharos_rs/`, `#![forbid(unsafe_code)]`, `2.981` baris logika, `cargo clippy --all-targets -- -D warnings` `0` peringatan, `0` `#[allow]`, `0` `.mul_add(`, `1` `#[test]` di `tests/selftest.rs`, paritas `workers 1/2/4/8`, `dev` vs `release`, dan `/tmp` bit-identik `f899054c895bdb39`):
  - **Skala 11e15 & Model Jaringan Stasiun Cuaca dan Asimilasi Data**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`MountainStations`, `CoastBuoys`, `UrbanSensors`, `FarmSensors` + `26` ekosistem sintetis), `10` klaster, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`153.617 B` manifest), `3` neraca independen (`max_abs_residual=0`), `8/8` tuas hidup, `H1..H3` lulus, interaksi `POL_1×POL_2` (`interaction_gap=-3702,53`), dan plasebo bit-identik (`0.0`).
  - **Output & Verifikasi (`outputs/day018j/`)**: *full run* (`88,98 s`, `8` worker, `det_csv_fnv1a=c898a0511e703ea6`, `small_csv_fnv1a=f899054c895bdb39`), `6.600` SVG valid XML dalam `6` jenis grafik, `105.500` entri manifest (`manifest.txt.gz`), `trace_sentinel.csv.gz`, `13/15` kriteria `tercapai` & `2/15` `hampa` (`C12_AntiVacuous` & `C13_CRNAndHypotheses`), serta [day018j_sim_pharos-rs.md](project-explanations/day018j_sim_pharos-rs.md) (`36` butir teori).

## [Hari 018i] — 2026-12-07 · Clepsydra: Federasi Desalinasi dan Daur Ulang Air Sintetis (C++20, Sim S26, Skala 11e15)

### Ditambahkan (`day018i`)
- Proyek C++20 murni tanpa dependensi eksternal (`projects/cpp/day018i_clepsydra_cpp/`, `3.012` baris logika / `3.407` total, `0` peringatan `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, grep terlarang bersih, `loop_allocs=0` via override `operator new`, paritas `workers 1/2/4/8`, `-O0` vs `-O2`, dan `/tmp` bit-identik):
  - **Skala 11e15 & Model Desalinasi + Daur Ulang Air**: `1.020` entitas (SoA), `330` peran (`22×15`), `30` ekosistem (`SeaPlants`, `ReuseLoops`, `IslandTanks`, `IndustrialUse` + `26` komponen sintetis), `10` klaster & graf air/energi/brine eksplisit, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`110.345` entri manifest), `3` neraca independen (`ledger_failures=0`), `8/8` tuas hidup, `H1..H3` terkoroborasi, interaksi `POL_1×POL_2` (`interaction_gap=+5276,15`), dan plasebo bit-identik.
  - **Output & Verifikasi (`outputs/day018i/`)**: dual *full run* (`78,00 s` & `76,50 s`, `8` worker, `peak_rss=58,80 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=f044e7c242df3684`, `small_csv_fnv1a=1cb05157f91c0669`), `6.600` SVG valid XML dalam `6` jenis grafik (`min=258 B`, `med=282 B`, `max=364 B`, `6.600` hash unik), `scenarios_all.csv.gz` (`4,0 MB`), `svgs_all.tar.gz` (`163 KB`), `trace_sentinel_018i.csv.gz` (`338 KB`) lolos `verify 018i`, `15/15` kriteria `tercapai`, serta [day018i_sim_clepsydra-cpp.md](project-explanations/day018i_sim_clepsydra-cpp.md).

## [Hari 018h] — 2026-12-07 · Eranos: Kredibilitas Bühlmann–Straub, Estimasi Parameter Struktural, dan Efek Heterogenitas (Ruby, Quant Q36)

### Ditambahkan (`day018h`)
- Proyek Ruby stdlib murni (`projects/ruby/day018h_eranos_credibility/`, `ruby 4.0.9`, `# frozen_string_literal: true`, `ruby -wc` bersih, tepat `1` tes `test_selftest`, `SplitMix64` → `xoshiro256++` termasker 64-bit, paralel `Process.fork` + pipa):
  - **Anchor Eksak (`A1`–`A7`)**: kesetaraan Bayes–kredibilitas (`F1`, `F2` galat `0.0`), enumerasi 5-titik Bernoulli (`quad_err=0.0`, `golden_err=7.61e-10`), ketakbiasan `ŝ²` & `â_raw` (`8.33e-17`), sifat saldo (`0.0`), limit & invariansi (`<=1.42e-14`), dan konvergensi Gauss–Hermite `F3` vs trapesium (`err64=2.48e-13`).
  - **Monte Carlo & Output (`outputs/day018h/`)**: `162` sel (`R=2.000`, sentinel `R=10.000`, dual *full run* `287,57 s` & `290,01 s`, `grid_checksum_fnv1a=0xa9be25743c355ffb`, `csv_checksum_fnv1a=0xf195ca26f21a6128`, paritas `1/2/4/8` `0x14248e07e676652e`), `15` SVG valid XML + `gallery.html`, `12/14` `tercapai`, `1/14` `sebagian` (`C10`), `1/14` `belum tercapai` (`C08`), serta [day018h_quant_eranos-credibility.md](project-explanations/day018h_quant_eranos-credibility.md).

## [Hari 018g] — 2026-12-07 · Waterschap: Federasi Sedimen Sungai dan Pengerukan Sintetis (Rust 2021, Sim S25, Skala 11e15 7,8×)

### Ditambahkan (`day018g`)
- Proyek Rust 2021 murni tanpa crate eksternal (`projects/rust/day018g_waterschap_rs/`, `#![forbid(unsafe_code)]`, `835.543` baris logika / `835.854` total, `cargo clippy --all-targets -- -D warnings` `0` peringatan, `grep mul_add` kosong, `loop_allocs=0`, paritas `workers 1/2/4/8`, `release` vs `dev`, dan uji `/tmp` bit-identik):
  - **Skala 11e15 (7,8× SVG/Manifest/Baris/Teori) & Model Sedimen Sungai dan Pengerukan**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`UpperReaches`, `MidDelta`, `Harbors`, `IrrigationCanals` + `26` komponen sintetis), `10` klaster ruas & graf sungai berarah hilir `river_edges`, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`30.885.945` entri manifest), `3` neraca independen (`ledger_failures=0`), `8/8` tuas hidup, interaksi `POL_1×POL_2` (`interaction_gap=-893,75`), dan plasebo bit-identik.
  - **Output & Verifikasi (`outputs/day018g/`)**: dual *full run* (`152,83 s` & `86,79 s` hash-only, `8` worker, `peak_rss=87,19 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=36d4a3f0d5461e88`, `small_csv_fnv1a=6449acebd31898e6`), `1.918.800` SVG valid XML dalam `6` jenis grafik (`min=253 B`, `med=283 B`, `max=364 B`, `1.918.800` hash unik), `scenarios_all.csv.gz` (`5,4 MB`) & `40` arsip `outputs/day018g01/svgs_all.tar.gz`–`outputs/day018g40/svgs_all.tar.gz` (`~1,23–1,24 MB` masing-masing) lolos `verify` (`sample_mismatch=0`, `mismatch=0`), `14/15` kriteria `tercapai`, `1/15` `sebagian` (`C13`), serta [day018g_sim_waterschap-rs.md](project-explanations/day018g_sim_waterschap-rs.md) (`10.335` butir teori).

## [Hari 018f] — 2026-12-07 · Gye: Federasi Pool Asuransi Mutual Petani Sintetis (C++20, Sim S24, Skala 11e15 5×)

### Ditambahkan (`day018f`)
- Proyek C++20 murni tanpa dependensi eksternal (`projects/cpp/day018f_gye_cpp/`, `125.345` baris logika / `125.837` total, `0` peringatan `-Wall -Wextra -Wpedantic -ffp-contract=off`, grep terlarang bersih, `loop_allocs=0` lewat override `operator new`, paritas `workers 1/2/4/8`, `-O0` vs `-O2`, dan `/tmp` bit-identik):
  - **Skala 11e15 (5× SVG/Manifest/Baris/Teori) & Model Pool Asuransi Mutual Petani**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`RiceFarms`, `OrchardFarms`, `DairyFarms`, `VegetableFarms` + `26` komponen sintetis), `10` klaster zona & graf eksplisit `pool_graph`, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`3.955.875` entri manifest), `3` neraca independen (`max_conservation_residual=0`), `8/8` tuas hidup, interaksi `POL_2×POL_6` (`substitution_index=+10,02`), dan plasebo bit-identik.
  - **Output & Verifikasi (`outputs/day018f/`)**: dual *full run* (`112,69 s` & `114,49 s`, `8` worker, `peak_rss=39,86 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=7baf4113097384a8`, `small_hash=34d451de53f272a0`), `246.000` SVG valid XML dalam `6` jenis grafik (`min=387 B`, `med=806 B`, `max=1.311 B`, `246.000` hash unik), `scenarios_all.csv.gz` (`4,9 MB`) & enam arsip `outputs/day018f1/svgs_all.tar.gz`–`outputs/day018f6/svgs_all.tar.gz` (`2,7 MB` masing-masing) lolos `verify` (`sample_mismatch=0`), `13/15` kriteria `tercapai`, `1/15` `hampa` (`C12`), `1/15` `belum tercapai` (`C13`), serta [day018f_sim_gye-cpp.md](project-explanations/day018f_sim_gye-cpp.md).

## [Hari 018e] — 2026-12-07 · Zunft: Federasi Restorasi Warisan Budaya dan Guild Pengrajin Sintetis (C++20, Sim S23, Skala 11e15 5×)

### Ditambahkan (`day018e`)
- Proyek C++20 murni tanpa dependensi eksternal (`projects/cpp/day018e_zunft_cpp/`, `22.163` baris logika / `22.640` total, `0` peringatan `-Wall -Wextra -Wpedantic -ffp-contract=off`, grep terlarang bersih, `loop_allocs=0` lewat override `operator new`, paritas `workers 1/2/4/8`, `-O0` vs `-O2`, dan `/tmp` bit-identik):
  - **Skala 11e15 (5× SVG/Manifest/Baris/Teori) & Model Restorasi Warisan/Guild**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`StoneWorks`, `TimberWorks`, `TextileRooms`, `ArchiveLabs` + `26` komponen sintetis), `10` klaster guild & graf eksplisit `eco_graph`, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`791.645` entri manifest), `3` neraca independen (`max_conservation_residual=0`), `8/8` tuas hidup, interaksi `POL_1×POL_2` (`delta_skill=+2.342,99`), dan plasebo bit-identik.
  - **Output & Verifikasi (`outputs/day018e/`)**: dual *full run* (`98,94 s` & `104,44 s`, `8` worker, `run1_hash=run2_hash=933a67e20b2fc26c`, `small_hash=4c0412036ff015b5`), `49.200` SVG valid XML dalam `6` jenis grafik (`min=371 B`, `med=938 B`, `max=2.469 B`, `49.200` hash unik), `scenarios_all.csv.gz` (`3,7 MB`) & `svgs_all.tar.gz` (`5,0 MB`) lolos `verify 018e` (`sample_mismatch=0`), `15/15` kriteria `tercapai`, serta [day018e_sim_zunft-cpp.md](project-explanations/day018e_sim_zunft-cpp.md).

## [Hari 018d] — 2026-12-07 · Transhumance: Federasi Koridor Satwa dan Perlintasan Jalan Sintetis (C++20, Sim S22, Skala 11e15 1,5×)

### Ditambahkan (`day018d`)
- Proyek C++20 murni tanpa dependensi eksternal (`projects/cpp/day018d_transhumance_cpp/`, `4.985` baris logika / `5.439` total, `0` peringatan `-Wall -Wextra -Wpedantic -ffp-contract=off`, grep terlarang bersih, `loop_allocs=0` lewat override `operator new`, paritas `workers 1/2/4/8`, `-O0` vs `-O2`, dan `/tmp` bit-identik):
  - **Skala 11e15 (1,5× Keluaran/Manifest/Baris/Teori) & Model Koridor Satwa**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`ForestCorridors`, `RiverBanks`, `RoadCrossings`, `FarmEdges` + `26` kategori sintetis), `10` klaster koridor & graf `eco_graph`, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`159.935` entri manifest), `3` neraca independen (`max_conservation_residual=0`), `8/8` tuas hidup, interaksi `POL_1×POL_2` (`delta_safe=+3.201,36`), dan plasebo bit-identik.
  - **Output & Verifikasi (`outputs/day018d/`)**: *full run* (`66,41 s`, `8` worker, `det_csv_fnv1a=30fd7d2b46fc7228`, `small_hash=8ca071733f67262c`), `9.840` SVG valid XML dalam `6` jenis grafik, `159.935` entri manifest, `14/15` kriteria `tercapai` & `1/15` `belum tercapai` (`C11_NoConstantColumns`: `migr_drive_mean` konstan), serta [day018d_sim_transhumance-cpp.md](project-explanations/day018d_sim_transhumance-cpp.md).

## [Hari 018c] — 2026-12-07 · Meitheal: Federasi Stok Obat Esensial dan Kekosongan Apotek Sintetis (Rust 2021, Sim S21, Skala 11e15 1,5×)

### Ditambahkan (`day018c`)
- Proyek Rust 2021 murni tanpa crate eksternal (`projects/rust/day018c_meitheal_rs/`, `#![forbid(unsafe_code)]`, `4.181` baris logika / `4.493` total, `cargo clippy --all-targets -- -D warnings` `0` peringatan, `grep mul_add` kosong, paritas `workers 1/2/4/8`, `release` vs `dev`, dan `/tmp` bit-identik):
  - **Skala 11e15 (1,5× Keluaran/Manifest/Baris/Teori) & Model Stok Obat/Pemasok Tunggal**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`RuralPharmacies`, `ClinicStores`, `HospitalWards`, `DistributorHubs` + `26` kategori sintetis), `10` klaster pasokan & graf `eco_graph`, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`159.935` entri manifest), `3` neraca independen (`ledger_failures=0`), `8/8` tuas hidup, interaksi `POL_1×POL_2` (`gap=+962,21`), dan plasebo bit-identik (`t=0,00`).
  - **Output & Verifikasi (`outputs/day018c/`)**: dual *full run* (`63,97 s` & `62,81 s`, `8` worker, `peak_rss=58,84 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=40a7d43b270ff7a1`, `small_csv_fnv1a=5476dc98424c649d`), `9.840` SVG valid XML dalam `6` jenis grafik (`min=319 B`, `med=485 B`, `max=1.054 B`, `9.840` hash unik), `scenarios_all.csv.gz` (`2,8 MB`) & `svgs_all.tar.gz` (`492 KB`) lolos `verify 018c` (`sample_mismatch=0`), `14/15 tercapai` & `1/15 sebagian` (`C13` `H1` lulus, `H2`/`H3` terfalsifikasi), serta [day018c_sim_meitheal-rs.md](project-explanations/day018c_sim_meitheal-rs.md).

## [Hari 018b] — 2026-12-07 · Kimjang: Federasi Makanan Sekolah dan Bank Pangan Sintetis (Go 1.22+, Sim S20, Skala 11e15 1,5×)

### Ditambahkan (`day018b`)
- Proyek Go 1.22+ murni tanpa dependensi eksternal (`projects/go/day018b_kimjang_go/`, `4.172` baris logika / `4.706` total, `go vet` & `go test -race` bersih, paritas `workers 1/2/4/8`, `-gcflags="all=-N -l"`, dan `/tmp` bit-identik):
  - **Skala 11e15 (1,5× Keluaran/Manifest/Baris/Teori) & Model Pangan Mudah Rusak**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`SchoolKitchens`, `FoodBanks`, `MarketSurplus`, `Pantries` + `26` kategori sintetis), graf operasional eksplisit `EcoGraph`, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick (`3` siklus), `165` tahap (`159.935` entri manifest), `3` neraca independen (`ledger_failures=0`), `8/8` tuas hidup, interaksi `POL_1×POL_2` (`gap=+90,39`), dan plasebo bit-identik (`t=0,00`).
  - **Output & Verifikasi (`outputs/day018b/`)**: dual *full run* (`105,70 s` & `101,67 s`, `8` worker, `peak_rss=72,14 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=27f0dc7c749d2714`, `small_csv_fnv1a=47212abcad5cacac`), `9.840` SVG valid XML dalam `6` jenis grafik (`min=329 B`, `med=491 B`, `max=1.053 B`, `9.840` hash unik), `scenarios_all.csv.gz` (`3,5 MB`) & `svgs_all.tar.gz` (`526 KB`) lolos `verify 018b` (`sample_mismatch=0`), `15/15 tercapai`, serta [day018b_sim_kimjang-go.md](project-explanations/day018b_sim_kimjang-go.md).

## [Hari 018a] — 2026-12-07 · Meguri: Federasi Berbagi Sepeda dan Skuter serta Penyeimbangan Armada Sintetis (Go 1.22+, Sim S19, Skala 11e15)

### Ditambahkan (`day018a`)
- Proyek Go 1.22+ murni tanpa dependensi eksternal (`projects/go/day018a_meguri_go/`, `2.922` baris logika / `3.385` total, `go vet` & `go test -race` bersih, paritas `workers 1/2/4/8`, `-gcflags="all=-N -l"`, dan `/tmp` bit-identik):
  - **Skala 11e15 & Model Berbagi Sepeda/Skuter/Truk/Baterai**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`CampusDocks`, `StationDocks`, `RiversideDocks`, `HillDocks` + `26` kategori sintetis), graf operasional eksplisit `EcoGraph`, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick (`3` siklus), `165` tahap (`105.500` entri manifest), `3` neraca independen (`ledger_failures=0`), `8/8` tuas hidup, interaksi `POL_2×POL_3` (`gap=8,49`), dan plasebo bit-identik (`t=0,00`).
  - **Output & Verifikasi (`outputs/day018a/`)**: dual *full run* (`114,19 s` & `115,21 s`, `8` worker, `peak_rss=69,72 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=187a775d36027f59`, `small_csv_fnv1a=ff9a46b2df655bdf`), `6.555` SVG valid XML dalam `6` jenis grafik (`min=328 B`, `med=486 B`, `max=1.052 B`, `6.555` hash unik), `scenarios_all.csv.gz` (`2,6 MB`) & `svgs_all.tar.gz` (`346 KB`) lolos `verify 018a` (`sample_mismatch=0`), `13/15 tercapai`, `1/15 sebagian` (`C13` `H1` `-0,34%` vs `-5%`), `1/15 belum tercapai` (`C04` reset tick pada trace gabungan), serta [day018a_sim_meguri-go.md](project-explanations/day018a_sim_meguri-go.md).

## [Hari 017e] — 2026-12-06 · Taxis: Federasi Jadwal Kereta dan Rotasi Rangkaian Sintetis (C++20, Sim S18, Skala 11e15)

### Ditambahkan (`day017e`)
- Proyek C++20 murni (`projects/cpp/day017e_taxis_cpp/`, `2.785` baris logika / `3.195` total, `0` peringatan `-Wall -Wextra -Wpedantic -ffp-contract=off`, grep terlarang bersih, `loop_allocs=0` lewat override `operator new`, paritas `workers 1/2/4/8`, `-O0` vs `-O2`, dan `/tmp` bit-identik):
  - **Skala 11e15 & Model Jadwal Kereta/Rotasi/Keterlambatan**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`CommuterLines`, `FreightLines`, `DepotYards`, `StationHubs` + `26` kategori sintetis), `10` klaster graf operasional eksplisit, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick (`3` siklus), `165` tahap (`105.660` entri manifest), `3` neraca independen (`ledger_failures=0`), `8/8` tuas hidup, interaksi `POL_1×POL_5` (`+46,62`), dan plasebo bit-identik (`t=0,00`).
  - **Output & Verifikasi (`outputs/day017e/`)**: *full run* (`60,10 s` / `67,13 s` / `62,46 s`, `8` worker, `peak_rss=62,00 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=c55764c589f509e3`, `small_csv_fnv1a=1628e91bef287ca3`), `6.555` SVG valid XML dalam `6` jenis grafik (`min=382 B`, `med=722 B`, `max=2.645 B`, `6.555` hash unik), `scenarios_all.csv.gz` (`2,5 MB`) & `svgs_all.tar.gz` (`618 KB`) lolos `verify 017e` (`sample_mismatch=0`), `14/15 tercapai` & `1/15 sebagian` (`C13` `H3` `+2,04%` vs `>= +5%`), serta [day017e_sim_taxis-cpp.md](project-explanations/day017e_sim_taxis-cpp.md).

## [Hari 017d] — 2026-12-06 · Antikythera: Federasi Pusat Data, Pendinginan, dan Jadwal Komputasi Sintetis (Go 1.22+, Sim S16, Skala 11e15)

### Ditambahkan (`day017d`)
- Proyek Go 1.22+ murni tanpa dependensi eksternal (`projects/go/day017d_antikythera_go/`, `2.806` baris logika / `3.242` total, `go vet` & `go test -race` bersih, paritas `workers 1/2/4/8`, `-gcflags="all=-N -l"`, dan `/tmp` bit-identik):
  - **Skala 11e15 & Model Pusat Data/Pendinginan/Tarif/Migrasi**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`HyperscaleHalls`, `EdgeRooms`, `ColdAisles`, `BackupPower` + `26` kategori sintetis), `10` klaster graf operasional eksplisit, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick (`3` siklus), `165` tahap (`105.660` entri manifest), `3` neraca independen (`ledger_failures=0`), `8/8` tuas hidup, interaksi `POL_1×POL_4` (`-580,81`), dan plasebo bit-identik (`t=0,00`).
  - **Output & Verifikasi (`outputs/day017d/`)**: dual *full run* (`65,42 s` & `68,68 s`, `8` worker, `peak_rss=136,95 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=7bb0703cd7acb1ba`, `small_csv_fnv1a=0048cadfe10f5cc1`), `6.555` SVG valid XML dalam `6` jenis grafik (`min=385 B`, `med=722 B`, `max=2.644 B`, `6.555` hash unik), `scenarios_all.csv.gz` (`3,2 MB`) & `svgs_all.tar.gz` (`636 KB`) lolos `verify 017d` (`sample_mismatch=0`), `15/15 tercapai` (`H1..H3` lulus, `vacuous_flags=0`), serta [day017d_sim_antikythera-go.md](project-explanations/day017d_sim_antikythera-go.md).

## [Hari 017c] — 2026-12-06 · Tatara: Federasi Penutupan Tambang dan Pengelolaan Limbah Tailing Sintetis (Go 1.22+, Sim S15, Skala 11e15)

### Ditambahkan (`day017c`)
- Proyek Go 1.22+ murni tanpa dependensi eksternal (`projects/go/day017c_tatara_go/`, `3.054` baris logika / `3.405` total, `go vet` & `go test -race` bersih, paritas `workers 1/2/4/8`, `-gcflags='all=-N -l'`, dan `/tmp` bit-identik):
  - **Skala 11e15 & Model Penutupan Tambang/Tailing/Rembesan/Jaminan**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`OpenPits`, `TailingDams`, `WashPlants`, `ReclaimedLands` + `26` kategori sintetis), `10` klaster operasional eksplisit, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick, `165` tahap (`105.660` entri manifest), `3` neraca independen (`ledger_failures=0`), `8/8` tuas hidup, dan plasebo bit-identik (`t=0,00`).
  - **Output & Verifikasi (`outputs/day017c/`)**: dual *full run* (`812,64 s`, `8` worker, `peak_rss=109,61 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=ed31efde8cbde363`, `small_csv_fnv1a=771d0a84688a0b29`), `6.555` SVG valid XML dalam `6` jenis grafik (`min=949 B`, `med=1.765 B`, `max=3.020 B`, `6.555` hash unik), `scenarios_all.csv.gz` & `svgs_all.tar.gz` lolos `verify 017c`, `13/15 tercapai` & `2/15 sebagian` (`C12` `5` flag, `C13` `H2` `+12,05%`), serta [day017c_sim_tatara-go.md](project-explanations/day017c_sim_tatara-go.md).

## [Hari 017b] — 2026-12-06 · Mezzadria: Federasi Siklus Hara Tanah Antarpertanian Sintetis (Rust 2021, Sim S14, Skala 11e15)

### Ditambahkan (`day017b`)
- Proyek Rust 2021 murni tanpa crate eksternal (`projects/rust/day017b_mezzadria_rs/`, `#![forbid(unsafe_code)]`, `3.555` baris logika / `3.938` total, `cargo clippy --all-targets -- -D warnings` `0` peringatan, `make selftest` tunggal lulus, paritas `workers 1/2/4/8`, kode domain-spesifik `71,54%` vs `day017a_polder_rs`, dan uji `/tmp` serta `dev` vs `release` bit-identik):
  - **Skala 11e15 & Model Siklus Hara/Rotasi/Lindi**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`MixedFarms`, `Orchards`, `Pastures`, `CompostYards` + `26` kategori sintetis), `10` distrik pertanian eksplisit, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick (`3` siklus), `165` tahap (`105.660` entri manifest), `3` ledger independen (`ledger_failures=0`), `8/8` tuas hidup, interaksi `POL_1×POL_2` (`-22.612,90`), dan plasebo bit-identik (`t=0,00`).
  - **Output & Verifikasi (`outputs/day017b/`)**: dual *full run* (`524,57 s` & `519,05 s`, `8` worker, `peak_rss=95,66 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=4b78c9594ca895b4`, `small_csv_fnv1a=12f301465df8142b`), `6.555` SVG valid XML dalam `6` jenis grafik (`min=960 B`, `med=1.764 B`, `max=3.014 B`, `6.555` hash unik), `scenarios_all.csv.gz` (`5,5 MB`) & `svgs_all.tar.gz` (`799 KB`) lolos `verify 017b` (`sample_mismatch=0`), `13/15 tercapai` & `2/15 sebagian` (`C12` `2` flag `H2`/`H3`, `C13` `H1` lindi siklus 3 `-1,82%` vs `-5%`), serta [day017b_sim_mezzadria-rs.md](project-explanations/day017b_sim_mezzadria-rs.md).

## [Hari 017a] — 2026-12-06 · Polder: Federasi Rawa dan Mangrove Penyangga Pesisir Sintetis (Rust 2021, Sim S13, Skala 11e15)

### Ditambahkan (`day017a`)
- Proyek Rust 2021 murni tanpa crate eksternal (`projects/rust/day017a_polder_rs/`, `#![forbid(unsafe_code)]`, `3.621` baris logika / `4.045` total, `cargo clippy --all-targets -- -D warnings` `0` peringatan, `make selftest` tunggal lulus, paritas `workers 1/2/4/8`, dan uji portabilitas `/tmp` serta `dev` vs `release` bit-identik):
  - **Skala 11e15 & Model Rawa/Mangrove Penyangga Pesisir**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`MangroveBelts`, `TidalFlats`, `Fishponds`, `SeaWalls` + `26` kategori sintetis), `10` klaster pesisir eksplisit, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick (`3` siklus), `165` tahap (`105.660` entri manifest), `3` ledger independen (`ledger_failures=0`), `8/8` tuas hidup, interaksi `POL_1×POL_2` (`-154185.05`), dan plasebo bit-identik (`t=0.00`).
  - **Output & Verifikasi (`outputs/day017a/`)**: dual *full run* (`311,89 s` & `306,79 s`, `8` worker, `peak_rss=98,45 MiB`, `run1_hash=run2_hash=det_csv_fnv1a=50f7dc3c62973aa6`, `small_csv_fnv1a=386b315bc9f0ead2`), `6.555` SVG valid XML dalam `6` jenis grafik (`min=954 B`, `med=1.759 B`, `max=3.023 B`, `6.555` hash unik), `scenarios_all.csv.gz` (`7,1 MB`) & `svgs_all.tar.gz` (`853 KB`) lolos `verify 017a` (`sample_mismatch=0`), `13/15 tercapai` & `2/15 sebagian` (`C12` `2` flag `|t|>1000`, `C13` `H2` `+1,93% < 5%`), serta [day017a_sim_polder-rs.md](project-explanations/day017a_sim_polder-rs.md).

## [Hari 016f] — 2026-12-05 · Alpage: Simulasi Federasi Air Lelehan Gletser, Penyimpanan Hulu, dan Alokasi Hilir Sintetis (TypeScript, Sim S12, Skala 11e15)

### Ditambahkan (`day016f`)
- Proyek TypeScript murni tanpa dependensi runtime (`projects/typescript/day016f_alpage_ts/`, `3.219` baris logika / `3.721` total, Node `v24.21.0`, `make selftest` tunggal `node:test` lulus, paritas `workers 1/2/4/8` `node:worker_threads`, dan uji portabilitas `/tmp` `npm ci` lulus):
  - **Skala 11e15 & Model Lelehan Gletser/Kaskade/Alokasi**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`AlpineBasins`, `ReservoirChains`, `ValleyFarms`, `TownIntakes` + `26` kategori sintetis), `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` tick (`3` siklus), `165` tahap (`105.470` entri manifest), *WaterLedger* integer independen (`max_ledger_residual=5.0683e-9`), `8/8` tuas hidup, `3/3` hipotesis CRN (`H1` `t=17.92`, `H2` `t=22.90`, `H3` `t=-44.88`), interaksi `POL_1×POL_3` (`-0.01120`), dan plasebo bit-identik.
  - **Output & Verifikasi (`outputs/day016f/`)**: dual *full run* (`543,76 s` & `555,76 s`, `WORKERS=10`, `run1_hash=run2_hash=det_csv_fnv1a=361521f2008410f4`, `small_csv_fnv1a=8540d88e8af6c0ac`), `6.555` SVG valid XML dalam `6` jenis grafik (`max=6.623 B`), `scenarios_all.csv.gz` & `svgs.tar.gz` lolos `verify 016f` (`sample_mismatch=0`), **`15/15` kriteria lulus**, serta [day016f_sim_alpage-ts.md](project-explanations/day016f_sim_alpage-ts.md).

## [Hari 016e] — 2026-12-05 · Hydria: Simulasi Federasi Energi Pasang Surut, Gelombang, Korosi, dan Integrasi Jaringan Sintetis (Go 1.22+, Sim S11, Skala 11e15)

### Ditambahkan (`day016e`)
- Proyek Go 1.22+ murni tanpa dependensi eksternal (`projects/go/day016e_hydria_go/`, `2.782` baris logika / `3.153` total, `make selftest` tunggal lulus, `go vet` & `go test -race` bersih, paritas `workers 1/2/4/8`, `-gcflags='all=-N -l'`, dan `/tmp` bit-identik):
  - **Skala 11e15 & Model Energi Pasang/Gelombang/Korosi**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`E00_TidalGates`, `E01_WaveBuoys`, `E02_CableLanding`, `E03_GridBuffers` + `26` kategori sintetis), `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` langkah, `165` tahap (`106.405` entri manifest), dua ledger independen (`ledger_failures=0`), `8/8` tuas kebijakan hidup termasuk *trade-off* non-monoton `POL_2` & `POL_5`, dan plasebo bit-identik (`t=0.00`).
  - **Output & Verifikasi (`outputs/day016e/`)**: dual *full run* (`93,49 s` & `87,13 s`, `8` worker, `rss=50,89 MB` / `52,56 MB`, `hash=18e772e59142d16a`, `small_csv_fnv1a=c78b214b104d602f`), `6.555` SVG valid XML dalam `6` jenis grafik ber-hash unik (`min=1.007 B`, `med=1.727 B`, `max=4.702 B`), `scenarios_all.csv.gz` (`4,0 MB`) & `svgs_all.tar.gz` (`624 KB`) lolos `verify 016e`, **`14/15 tercapai` & `1/15 sebagian`** (`C13` dilaporkan jujur karena `H1` menaikkan ekspor total horizon), `0 hampa`, serta [day016e_sim_hydria-go.md](project-explanations/day016e_sim_hydria-go.md).

## [Hari 016d] — 2026-12-05 · Logos: Simulasi Federasi Kapasitas Bahasa, Pelatihan, dan Tinjauan Mutu Sintetis (Python 3.11+ + NumPy, Sim S10, Skala 11e15r)

### Ditambahkan (`day016d`)
- Proyek Python 3.11+ + NumPy murni (`projects/python/day016d_logos_py/`, `2.784` baris logika / `3.283` total, `OMP_NUM_THREADS=1`, `OPENBLAS_NUM_THREADS=1`, `make selftest` tunggal lulus, paritas `workers 1/2/4/8` `spawn` & uji `/tmp` bit-identik, plus `report.ipynb` baca-saja `SLB-06`):
  - **Skala 11e15r & Model Kapasitas Bahasa/Pelatihan/Review**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`E00_CourtInterpreters`, `E01_HealthInterpreters`, `E02_SchoolLiaison`, `E03_DocumentOffices` + `26` kategori sintetis), `9.720` skenario (`10×6×3×2×3×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` langkah, `165` tahap (`19.687` entri manifest), dua ledger independen (`ledger_failures=0`), `8/8` tuas kebijakan hidup termasuk *trade-off* non-monoton `POL_2` & `POL_5`, uji interaksi `POL_8` (`t=-5.90`), dan plasebo bit-identik (`t=0.00`).
  - **Output & Verifikasi (`outputs/day016d/`)**: dual *full run* (`78,65 s` & `80,95 s`, `8` worker, `rss=115,05 MB` / `115,25 MB`, `hash=362cff89ad13d01f`, `small_csv_fnv1a=c589eb31fbf684a3`), `6.555` SVG valid XML dalam `6` jenis grafik ber-hash unik (`min=998 B`, `med=1.638 B`, `max=4.697 B`), `scenarios_all.csv.gz` (`363 KB`) & `svgs_all.tar.gz` (`577 KB`) lolos `verify 016d`, **`15/15 tercapai`**, `0 hampa`, serta [day016d_sim_logos-py.md](project-explanations/day016d_sim_logos-py.md).

## [Hari 016c] — 2026-12-05 · Dugnad: Simulasi Federasi Brigade Relawan Darurat Sintetis (Go 1.22+, Sim S09, Skala 11e15)

### Ditambahkan (`day016c`)
- Proyek Go 1.22+ murni tanpa dependensi eksternal (`projects/go/day016c_dugnad_go/`, `2.811` baris logika / `3.187` total, `make selftest` tunggal lulus, `go vet` & `go test -race` bersih, paritas `workers 1/2/4/8`, `-gcflags='all=-N -l'`, dan `/tmp` bit-identik):
  - **Skala 11e15 & Model Brigade Relawan Darurat**: `1.020` entitas, `330` peran (`22×15`), `30` ekosistem (`FireBrigades`, `FloodTeams`, `RescueBoats`, `FirstAidPosts` + `26` kategori sintetis), `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` langkah, `165` tahap (`106.405` entri manifest), `0` alokasi hot-loop, ledger independen (`ledger_failures=0`), `8/8` tuas kebijakan hidup termasuk *trade-off* non-monoton `POL_1` & `POL_2`, uji interaksi `POL_8`, dan plasebo bit-identik (`t=0.00`).
  - **Output & Verifikasi (`outputs/day016c/`)**: dual *full run* (`187,45 s` & `180,26 s`, `workers=8`, `rss=51,83 MB` / `50,86 MB`, `hash=6acfc2b9865d2106`, `small_csv_fnv1a=372e7403c25c56ab`), `6.555` SVG valid XML dalam `6` jenis grafik ber-hash unik (`min=1.007 B`, `med=1.770 B`, `max=4.698 B`), `scenarios_all.csv.gz` (`6,8 MB`) & `svgs_all.tar.gz` (`719 KB`) lolos `verify 016c`, **`15/15 tercapai`**, `0 hampa`, serta [day016c_sim_dugnad-go.md](project-explanations/day016c_sim_dugnad-go.md).

## [Hari 016b] — 2026-12-05 · Stoa: Simulasi Federasi Pinjam-Antar Perpustakaan Sintetis (C++20, Sim S08, Skala 11e15)

### Ditambahkan (`day016b`)
- Proyek C++20 murni (`projects/cpp/day016b_stoa_cpp/`, `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `2.789` baris logika / `3.236` total, `make selftest` tunggal lulus, paritas `workers 1/2/4/8` & `-O0` bit-identik):
  - **Skala 11e15 & Model Antrean Tahanan/Keausan/Drift**: `1.020` entitas, `330` peran, `30` ekosistem (`PublicLibraries`, `SchoolShelves`, `ArchiveRooms`, `MobileLibraries` + `26` kategori sintetis), `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan berarah/skenario (`self_pairs=0`), `630` langkah, `165` tahap (`105.555` entri manifest), `0` alokasi hot-loop, neraca independen (`ledger_failures=0`), `8/8` tuas kebijakan hidup termasuk *trade-off* non-monoton `POL_2`.
  - **Output & Verifikasi (`outputs/day016b/`)**: dual *full run* (`57,3229 s` & `54,1832 s`, `workers=8`, `rss=23,97 MB`, `hash=5845aefc4e74f563`, `small_csv_fnv1a=b4b21409391d10e4`), `6.555` SVG valid XML dalam `6` jenis grafik ber-hash unik (`min=1.392 B`, `med=1.810 B`, `max=5.179 B`), `scenarios_all.csv.gz` (`5,4 MB`) & `svgs_all.tar.gz` (`1,1 MB`) lolos `verify 016b`, **`15/15 tercapai`**, `0 hampa`, serta [day016b_sim_stoa-cpp.md](project-explanations/day016b_sim_stoa-cpp.md).

## [Hari 016a] — 2026-12-05 · Cursus: Simulasi Federasi Pos dan Kurir Jarak Terakhir Sintetis (C11, Sim S07, Skala 11e15)

### Ditambahkan (`day016a`)
- Proyek C11 murni (`projects/c/day016a_cursus_c/`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `2.777` baris logika / `3.092` total, `make selftest` tunggal lulus, paritas `workers 1/2/4/8` & `-O0` bit-identik):
  - **Skala 11e15 & Model Hub-Spoke/Relai**: `1.020` entitas, `330` peran, `30` ekosistem (`UrbanHubs`, `RuralRoutes`, `IslandLinks`, `ParcelLockers` + `26` kategori sintetis), `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan terarah/skenario, `630` langkah, `165` tahap (`106.530` entri manifest), `0` alokasi hot-loop, neraca paket independen (`unbalanced=0`).
  - **Output & Verifikasi (`outputs/day016a/`)**: dual *full run* (`40,8570 s` & `39,7299 s`, `workers=8`, `rss=22,22 MB`, `hash=9266656f2908ed25`), `6.555` SVG valid XML dalam `6` jenis grafik ber-hash unik (`min=1.365 B`, `med=2.825 B`, `max=6.948 B`), `scenarios_all.csv.gz` (`4,8 MB`) & `svgs_all.tar.gz` (`966 KB`) lolos `verify 016a`, **`14/15 tercapai`** (`C13` `belum tercapai` dilaporkan apa adanya), `0 hampa`, serta [day016a_sim_cursus-c.md](project-explanations/day016a_sim_cursus-c.md).

## [Hari 015f] — 2026-12-04 · Kleroterion: Simulasi Federasi Alokasi Donor Darah dan Organ Sintetis (C11, Sim S06, Skala 11e15)

### Ditambahkan (`day015f`)
- Proyek C11 murni (`projects/c/day015f_kleroterion_c/`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `2.775` baris logika / `3.125` total, `make selftest` tunggal lulus, paritas `workers 1/2/4/8` & `-O0` bit-identik):
  - **Skala 11e15 & Model Bipartit**: `1.020` entitas (`510` sumber, `510` penerima), `330` peran, `30` ekosistem, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan terarah/skenario, `630` langkah, `165` tahap (`105.930` entri manifest), `0` alokasi hot-loop, neraca independen (`unbalanced=0`), `8/8` kebijakan CRN signifikan (`>= 3 SE`), `3` hipotesis + plasebo lulus, dan uji interaksi `POL_8`.
  - **Output & Verifikasi (`outputs/day015f/`)**: dual *full run* (`44,5273 s` & `41,0921 s`, `workers=8`, `rss=29,67 MB`, `hash=1da9b4fd9ce08c8e`), `6.555` SVG valid XML dalam `6` jenis grafik ber-hash unik (`min=1.373 B`, `med=1.757 B`, `max=2.376 B`), `scenarios_all.csv.gz` (`5,5 MB`) & `svgs_all.tar.gz` (`456 KB`) lolos `verify 015f`, **`15/15 tercapai`**, `0 hampa`, serta [day015f_sim_kleroterion-c.md](project-explanations/day015f_sim_kleroterion-c.md).

## [Hari 015e] — 2026-12-04 · Epidosis: Federasi Bank Benih dan Pertukaran Varietas Sintetis (C11, Sim S05, Skala 11e15)

### Ditambahkan (`day015e`)
- Proyek C11 murni (`projects/c/day015e_epidosis_c/`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `2.776` baris logika / `3.131` total, `make selftest` tunggal lulus, paritas `workers 1/2/4/8` & `-O0` bit-identik):
  - **Skala 11e15 & Tuas Kebijakan**: `1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan terarah/skenario, `630` langkah, `165` tahap (`105.990` entri manifest), `0` alokasi hot-loop, neraca independen (`unbalanced=0`), `8/8` kebijakan CRN signifikan (`>= 3 SE`).
  - **Output & Verifikasi (`outputs/day015e/`)**: dual *full run* (`158,3289 s` & `155,2646 s`, `workers=8`, `rss=31,58 MB`, `hash=c2aa41bf68eff804`), `6.555` SVG valid XML dalam `6` jenis grafik ber-hash unik (`min=2.139 B`, `med=2.650 B`, `max=4.792 B`), `scenarios_all.csv.gz` (`5,0 MB`) & `svgs_all.tar.gz` (`1,2 MB`) lolos `verify 015e`, **`15/15 tercapai`**, `0 hampa`, serta [day015e_sim_epidosis-c.md](project-explanations/day015e_sim_epidosis-c.md).

## [Hari 015d] — 2026-12-04 · Terroir: Federasi Kredit Karbon Hutan, Permanensi, Risiko Pembalikan, dan Kolam Penyangga Sintetis (C11, Sim S04, Skala 11e15)

### Ditambahkan (`day015d`)
- Proyek C11 murni (`projects/c/day015d_terroir_c/`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `2.777` baris logika / `3.132` total, `make selftest` tunggal lulus, paritas `workers 1/2/4/8` & `-O0` bit-identik):
  - **Skala 11e15 & Tuas Kebijakan**: `1.020` entitas, `330` peran, `30` ekosistem, `97.200` skenario (`10×9×5×4×6×9`), `1.039.380` pasangan terarah/skenario, `630` langkah, `165` tahap (`105.990` entri manifest), `0` alokasi hot-loop, neraca independen (`unbalanced=0`), `8/8` kebijakan CRN signifikan (`>= 3 SE`).
  - **Output & Verifikasi (`outputs/day015d/`)**: dual *full run* (`186,7533 s` & `189,9414 s`, `workers=8`, `rss=30,61 MB`, `hash=c724dfa2fdcdc2d5`), `6.555` SVG valid XML dalam `6` jenis grafik ber-hash unik (`min=2.133 B`, `med=2.632 B`, `max=4.811 B`), `scenarios_all.csv.gz` (`3,9 MB`) & `svgs_all.tar.gz` (`1,2 MB`) lolos `verify 015d`, **`15/15 tercapai`**, `0 hampa`, serta [day015d_sim_terroir-c.md](project-explanations/day015d_sim_terroir-c.md).

## [Hari 015c] — 2026-12-04 · Limes: Federasi Berbagi Sumber Daya Pemadam Kebakaran Lahan Sintetis (C11, Sim S03)

### Ditambahkan (`day015c`)
- Proyek C11 murni (`projects/c/day015c_limes_c/`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `1.979` baris logika / `2.250` total, `make selftest` tunggal lulus, paritas `workers 1/2/4/8` & `-O0` bit-identik):
  - **Skala 11e & Tuas Kebijakan**: `680` entitas, `220` peran, `20` ekosistem, `64.800` skenario (`10×9×5×4×4×9`), `461.720` pasangan terarah/skenario, `420` langkah, `110` tahap (`71.588` entri manifest), `0` alokasi hot-loop, neraca independen (`unbalanced=0`), `8/8` kebijakan CRN signifikan (`>= 3 SE`).
  - **Output & Verifikasi (`outputs/day015c/`)**: dual *full run* (`54,6026 s` & `54,4322 s`, `workers=8`, `rss=17,92 MB`, `hash=fad4826c2ddc7347`), `4.370` SVG valid XML dalam `6` jenis grafik ber-hash unik (`min=489 B`, `med=860 B`, `max=2.092 B`), `scenarios_all.csv.gz` (`2,6 MB`) & `svgs_all.tar.gz` (`342 KB`) lolos `verify 015c`, **`15/15 tercapai`**, `0 hampa`, serta [day015c_sim_limes-c.md](project-explanations/day015c_sim_limes-c.md).

## [Hari 015b] — 2026-12-04 · Bocage: Federasi Jaringan Penyerbukan dan Rute Sarang Lebah Sintetis (C11, Sim S02)

### Ditambahkan (`day015b`)
- Proyek C11 murni (`projects/c/day015b_bocage_c/`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `1.928` baris logika / `2.195` total, `make selftest` tunggal lulus, paritas `workers 1/2/4/8` & `-O0` bit-identik):
  - **Skala 11e & Tuas Kebijakan**: `680` entitas, `220` peran, `20` ekosistem, `64.800` skenario (`10×9×5×4×4×9`), `461.720` pasangan terarah/skenario, `420` langkah, `110` tahap (`71.588` entri manifest), `0` alokasi hot-loop, neraca independen (`unbalanced=0`), `8/8` kebijakan CRN signifikan (`>= 3 SE`).
  - **Output & Verifikasi (`outputs/day015b/`)**: dual *full run* (`48,8640 s` & `48,5584 s`, `workers=8`, `rss=17,98 MB`, `hash=b52b2c87a5810ffe`), `4.370` SVG valid XML ber-hash unik (`med=837 B`, `max=837 B`), `scenarios_all.csv.gz` (`2,5 MB`) & `svgs_all.tar.gz` (`185 KB`) lolos `verify 015b`, **`15/15 tercapai`**, `0 hampa`, serta [day015b_sim_bocage-c.md](project-explanations/day015b_sim_bocage-c.md).

## [Hari 015a] — 2026-12-04 · Hanse: Federasi Penjadwalan Dermaga dan Jalur Pelayaran Sintetis (C11, Sim S01)

### Ditambahkan (`day015a`)
- Proyek C11 murni (`projects/c/day015a_hanse_c/`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, `1.851` baris logika / `2.118` total, `make selftest` tunggal lulus, paritas `workers 1/2/4/8` & `-O0` bit-identik):
  - **Skala 11e & Audit Bitmap**: `680` entitas, `220` peran, `20` ekosistem, `64.800` skenario (`10×9×5×4×4×9`), `461.720` pasangan terarah/skenario, `420` langkah, `110` tahap (`71.588` entri manifest), `0` alokasi hot-loop, neraca integer independen (`unbalanced=0`).
  - **Output & Verifikasi (`outputs/day015a/`)**: dual *full run* (`43,7298 s` & `43,8169 s`, `workers=8`, `rss=18,05 MB`, `hash=b0198c1aad1edd64`), `4.370` SVG valid XML (`<= 500 B`), `scenarios_all.csv.gz` (`2,7 MB`) & `svgs_all.tar.gz` (`85 KB`) lolos `verify`, `14 tercapai`, `1 sebagian` (`C13`), `0 hampa`, serta [day015a_sim_hanse-c.md](project-explanations/day015a_sim_hanse-c.md).

## [Hari 014h] — 2026-12-03 · Uji Sekuensial SPRT Wald, Biaya Mengintip, dan Alpha-Spending (Rust Murni, Quant)

### Ditambahkan (`day014h`)
- Proyek Rust edisi 2021 (`rustc 1.93.1`, `std` saja, tanpa dependensi eksternal, tanpa `unsafe`) `projects/rust/day014h_sprt_peeking/` (`cargo build --release` 0 warning, `cargo test --release` `selftest` tunggal lulus `0.28s`, paritas `workers 1/2/4` bit-identik):
  - **Anchor Eksak (`A1`–`A5`)**: Gambler's Ruin vs DP 12 pasang (`oc=3,89e-15`, `asn=1,99e-13`); Wald vs eksak (`oc_err=0,0042`, `asn_err=4,53`); identitas Wald (`2,27e-13`) & perubahan ukuran (`2,22e-16`); mengintip DP vs $2^{20}$ (`0,00`) & AMR 1969 (`max_diff=0,0155`); *alpha-spending* Pocock/OBF (`excess=0,00`).
  - **Kegagalan iid & Multi-Strategi (`outputs/day014h/`)**: dual *full run* (`2,143s` & `2,088s`, `workers=4`, `reps=20.000`, `checksum=0x257c88774d4960f2`), `9 tercapai`, `1 belum tercapai` (`C08` karena `H2=false`), `0 hampa`, `9` SVG valid XML ($\le 4.060$ B), `index.html`, serta [day014h_quant_sprt-peeking.md](project-explanations/day014h_quant_sprt-peeking.md).

## [Hari 014g] — 2026-12-03 · Deteksi Titik Perubahan Bayesian Online (BOCPD) vs CUSUM dengan Anchor Enumerasi Eksak (Ruby Murni, Quant)

### Ditambahkan (`day014g`)
- Proyek Ruby murni (`ruby 4.0.9`, stdlib saja, tanpa gem eksternal) `projects/ruby/day014g_bocpd_change_point/` (`ruby -wc` bersih, `rake test` `test_selftest` tunggal lulus `57 assertions`, paritas `workers 1/2/4/8` bit-identik):
  - **7 Anchor Eksak (`A1`–`A7`)**: NIG vs kuadratur 2D Gauss–Legendre (`8,75e-10`) & prediktif Student-$t$ (`1,33e-15`); paritas 3 jalur BOCPD–Fearnhead–BruteForce $2^{T-1}$ (`<= 7,11e-15`); DP vs brute-force 200 aliran (`3,55e-15`, `0` ketidakcocokan); prior geometrik A4 (`2,50e-16`); Brook–Evans/Nyström (`1,50e-11`, `max|z| = 1,811 <= 3,227`); batas A6 (`0,00`); invariansi & pembalikan waktu A7 (`<= 7,11e-15`).
  - **Frontier Delay–$\text{ARL}_0$ & Salah-Spesifikasi (`outputs/day014g/`)**: benchmark 3× median `43,18 s` (MAD `0,17 s`), dua *full run* (`355,39 s` & `351,83 s`, `workers=8`, `r_grid=1000`, `r_sentinel=5000`) identik bit-per-bit (`checksum = 0x7916983bfc0a5613`), `grid_results.csv` (`105` baris), `results.json` (`12 tercapai`, `2 belum tercapai`: `C08` karena `z_bs=4,12` & `C10` karena `H1=false`, `H3=false`, `0 hampa`), `14` SVG valid XML (`<= 9.084 B`), `index.html`, serta [day014g_quant_bocpd-change-point.md](project-explanations/day014g_quant_bocpd-change-point.md).

## [Hari 014f] — 2026-12-03 · Volatilitas Lokal-Stokastik (LSV) dengan Metode Partikel & Risiko Model Eksotik (Python, Quant)

### Ditambahkan (`day014f`)
- Proyek Python murni (`numpy` + `scipy` + stdlib saja, 0 dependensi baru) `projects/python/day014f_lsv_particle_calibration/` (`compileall` bersih, `pytest -q` `test_selftest` tunggal lulus, paritas `workers 1/2/4` bit-identik `0xdefb5c408c92a7bc`):
  - **Anchor A1–A7 & Kalibrasi Partikel**: Gil–Pelaez vs Lewis (`1,73e-12`), *parity* (`7,11e-15`), batas $\xi\to 0$ BS (`2,54e-9`); A2 QE vs Fourier (`max|z| = 1,728 <= 3,4029`); A3 kalibrasi LSV vs PDE Crank–Nicolson `max_rms = 0,0585`; A4 kontrak log (`max|z| = 1,825`); A5 martingale (`max|z| = 1,763`); A6 (`2,08e-17`).
  - **Risiko Model Eksotik (`outputs/day014f/`)**: `153,275 s` (`workers=4`, `checksum = 0x9d78b9cc927d6459`), `12 tercapai`, `2 belum tercapai` (`C08`, `C10` karena *up-and-out barrier* naik dengan $\eta$, $t = -118,51$, dan laju $N$ jenuh di lantai diskretisasi), `0 hampa`, *forward skew* berkorelasi `r = 0,9957` dengan *barrier*, `12` SVG valid XML (`<= 7.267 B`), `lsv_gallery.html`, serta [day014f_quant_lsv-particle-calibration.md](project-explanations/day014f_quant_lsv-particle-calibration.md).

## [Hari 014e] — 2026-12-03 · Estimasi Varians Terintegrasi di Bawah Derau Mikrostruktur (Go Murni, Quant)

### Ditambahkan (`day014e`)
- Proyek Go murni (`go 1.22`, stdlib saja, tanpa cgo, tanpa dependensi eksternal) `projects/go/day014e_realized_variance_noise/` (`go build ./...` & `go vet ./...` bersih, `go test -v ./...` `TestSelftest` tunggal lulus, paritas `workers 1/2/4/8` bit-identik `0xc42f7a78c9519d94`):
  - **7 Anchor Eksak (`A1`–`A7`) & Peta Estimator-Optimal**: aljabar matriks berpita $O(n \cdot b)$ untuk `RV`, `RV_sparse`, `TSRV`, `MSRV`, `PA`, `RK_Parzen`, `RK_TH`; `20` uji A2 Bonferroni ($\alpha = 0{,}01$, $z_{\text{crit}} = 3{,}4808$) lulus (`max|z| = 2,223`); `0/30` ketidakcocokan peringkat eksak vs MC; uji salah-spesifikasi (`hetero`, `ar1`, `tick`) mencatat `4/9` pergeseran pemenang.
  - **Grid & Hipotesis (`outputs/day014e/`)**: `126,143 s` (`workers=8`) & `205,232 s` (`workers=4`) bit-identik (`0x437d407923ab4576`), `grid_results.csv` (`353 KB`, `2.160` baris), `results.json` (`13 tercapai`, `1 belum tercapai`: `C10` karena `H2=false`, `0 hampa`), `14` SVG valid XML (`<= 8.669 B`), `rv_gallery.html`, serta [day014e_quant_realized-variance-noise.md](project-explanations/day014e_quant_realized-variance-noise.md).

## [Hari 014d] — 2026-12-03 · Asuransi Portofolio Dinamis (CPPI, TIPP, OBPI) dengan Risiko Gap Eksak (Rust Murni, Quant)

### Ditambahkan (`day014d`)
- Proyek Rust edisi 2021 stdlib murni (`#![forbid(unsafe_code)]`, 0 crate eksternal) `projects/rust/day014d_cppi_portfolio_insurance/` (`cargo clippy --all-targets -- -D warnings` 0 warning, `cargo test --release` `selftest` lulus, paritas `workers 1/2/4/8` bit-identik `0x3f62f6036fd8e6f2`):
  - **7 Anchor Eksak (`A1`–`A7`) & Anggaran Risiko Gap $m^*(\varepsilon)$**: A1 (`2,054e-14`), A2 (`max|z|=1,562`), A3 (`0/24` *outlier*), A4 (`max|z|=3,007`, `FAIL` jujur pada ekor `3,0`), A5 (*parity* `1,42e-14`), A6 (`1,488e-14`), A7 konvergensi diskret; biseksi $m^*(\varepsilon)$ residu `9,738e-14` (`0/36` *falsification* MC $R=200\text{k}$).
  - **Grid Faktorial & Hipotesis (`outputs/day014d/`)**: `27,959 s` (`workers=8`) & `42,518 s` (`workers=4`) bit-identik (`0x92dd6bc629633464`), `grid_results.csv` (`445 KB`, `2.205` baris), `results.json` (`13/14 PASS`, `1 FAIL`: `C04`, `0 HAMPA`), `14` SVG valid XML (`<= 7.237 B`), `cppi_gallery.html`, serta [day014d_quant_cppi-portfolio-insurance.md](project-explanations/day014d_quant_cppi-portfolio-insurance.md).

## [Hari 014c] — 2026-12-03 · Gongsheng: Federasi Alokasi Hunian Sewa dan Layanan Permukiman Perkotaan Sintetis (C11, 110 Tahap)

### Ditambahkan (`day014c`)
- Proyek C11 (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthreads`) `projects/c/day014c_gongsheng_c/` (`2.372` baris logika C, `2.701` total, `0` warning, `make selftest`, paritas `-O0`, & `workers 1/2/4/8` lulus):
  - **Skala baseline `day011e` (tanpa kenaikan)**: `680` entitas (`ENT_000`–`ENT_679`, `34`/ekosistem), `220` peran (`R000`–`R219`, `22 × 10`), `20` ekosistem permukiman (`E00_StudentHousing` s.d. `E19_RepairAndMaintenancePools`), `420` langkah waktu, `461.720` interaksi berarah/skenario (`680 × 679`, dihitung nyata dari bitmap `observed_pairs=461720`, `missing=0`, `self=0`, ledger 5 komponen independen `unbalanced=0`), `110` tahap (`S001`–`S110`), `15` kriteria a priori, dan `64.800` skenario faktorial (`10 × 9 × 5 × 4 × 4 × 9`).
  - **Output RAMPING (`outputs/day014c/`)**: `3×` bench median **`1,9766 s`** (`MAD 0,0066 s`); dual full run (`58,8717 s` & `56,9916 s`, `10` worker, `peak_rss_mb = 17,92 MB`, `macOS arm64`) identik (`det_csv_fnv1a = 9d967e34fb830768`, `det_svg_fnv1a = c332c2c14e5ca9a6`, `worker_parity = 243a0b898dd8a400`), `scenarios_all.csv.gz` (`3,6 MB`, `64.800` baris × `23` kolom), `60` sampel, `svgs_all.tar.gz` (`184 KB`, `4.370` SVG valid XML maks `1.192 B`), `trace_all_014c.csv.gz` (`6,1 KB`), `ecosystems.csv`, `audits.json`, `results.json` (`15/15` `tercapai`), `70.361` entri manifest logis, serta [day014c_gongsheng-c.md](project-explanations/day014c_gongsheng-c.md).

## [Hari 014b] — 2026-12-03 · Xietong: Federasi Alokasi Spektrum Frekuensi dan Kanal Komunikasi Sintetis (C11, 110 Tahap)

### Ditambahkan (`day014b`)
- Proyek C11 (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthreads`) `projects/c/day014b_xietong_c/` (`2.420` baris logika C, `2.755` total, `0` warning, `make selftest`, paritas `-O0`, & `workers 1/2/4/8` lulus):
  - **Skala baseline `day011e` (tanpa kenaikan)**: `680` entitas (`ENT_000`–`ENT_679`, `34`/ekosistem), `220` peran (`R000`–`R219`, `22 × 10`), `20` ekosistem spektrum (`E00_CellularUrban` s.d. `E19_ScientificSensing`), `420` langkah waktu, `461.720` interaksi berarah/skenario (`680 × 679`, dihitung nyata dari bitmap `observed_pairs=461720`, `missing=0`, `self=0`, ledger 5 komponen independen `unbalanced=0`), `110` tahap (`S001`–`S110`), `15` kriteria a priori, dan `64.800` skenario faktorial (`10 × 9 × 5 × 4 × 4 × 9`).
  - **Output RAMPING (`outputs/day014b/`)**: `3×` bench median **`2,0888 s`** (`MAD 0,0256 s`); dual full run (`61,6841 s` & `58,0700 s`, `10` worker, `peak_rss_mb = 18,23 MB`, `macOS arm64`) identik (`det_csv_fnv1a = b915ca37142c0f00`, `det_svg_fnv1a = e081b35ae810ce63`, `worker_parity = b97481d1cfd13f28`), `scenarios_all.csv.gz` (`3,6 MB`, `64.800` baris × `23` kolom), `60` sampel, `svgs_all.tar.gz` (`177 KB`, `4.370` SVG valid XML maks `1.189 B`), `trace_all_014b.csv.gz` (`5,9 KB`), `ecosystems.csv`, `audits.json`, `results.json` (`14/15` `tercapai`, `1` `sebagian`: `C13`), `70.361` entri manifest logis, serta [day014b_xietong-c.md](project-explanations/day014b_xietong-c.md).

## [Hari 014a] — 2026-12-03 · Shakkei: Federasi Lisensi Konten dan Hak Kreatif Sintetis (C11, 219 Tahap)

### Ditambahkan (`day014a`)
- Proyek C11 (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthreads`) `projects/c/day014a_shakkei_c/` (`4.355` baris logika C pada `make lines`, `4.969` total; `4.259` tercatat di `results.json` pra-edit paralelisasi akhir; `0` warning, `make selftest`, paritas `-O0`, & `workers 1/2/4/8` lulus):
  - **Skala baseline `day013a` (tanpa kenaikan)**: `1.360` entitas (`ENT_0000`–`ENT_1359`, `34`/ekosistem), `440` peran (`R000`–`R439`, `40 × 11`), `40` ekosistem kreatif (`E00_MusicRecordings` s.d. `E39_AdvertisingCreative`), `825` langkah waktu, `1.848.240` interaksi berarah/skenario (`1360 × 1359`, dihitung nyata dari bitmap `observed_pairs=1848240`, `missing=0`, `self=0`, ledger 5 komponen independen `unbalanced=0`), `219` tahap (`S001`–`S219`), `30` kriteria a priori, dan `135.000` skenario faktorial (`10 × 12 × 5 × 5 × 5 × 9`).
  - **Output RAMPING (`outputs/day014a/`)**: `3×` bench median **`11,0836 s`** (`MAD 0,0720 s`); dual full run (`577,0902 s` & `575,6949 s`, `10` worker, `peak_rss_mb = 45,78 MB`, `macOS arm64`) identik (`det_csv_fnv1a = acaff06610e166aa`, `det_svg_fnv1a = 275c76f8d79ea959`, `worker_parity = a661b1a299039cf7`), `scenarios_all.csv.gz` (`9,5 MB`, `135.000` baris × `26` kolom), `60` sampel, `svgs_all.tar.gz` (`409 KB`, `8.700` SVG valid XML maks `1.341 B`), `trace_all_014a.csv.gz` (`11 KB`), `ecosystems.csv`, `audits.json`, `results.json` (`28/30` `tercapai`, `1` `sebagian`: `C25`, `1` `belum tercapai`: `C16`), `144.024` entri manifest logis, serta [day014a_shakkei-c.md](project-explanations/day014a_shakkei-c.md).

## [Hari 013d] — 2026-12-02 · Pingheng: Federasi Pertukaran Energi dan Kapasitas Jaringan Listrik Sintetis (C11, 429 Tahap)

### Ditambahkan (`day013d`)
- Proyek C11 (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthreads`) `projects/c/day013d_pingheng_c/` (`9.409` baris logika C, `10.826` total, `0` warning, `make selftest`, paritas `-O0`, & `workers 1/2/4/8` lulus):
  - **Upscale ≥ +25% dari `day013c` aktual**: `2.700` entitas (`ENT_0000`–`ENT_2699`, `36`/ekosistem), `900` peran (`75 × 12`), `75` ekosistem sistem tenaga (`CoalFleet` s.d. `MeteringAudit`), `1.620` langkah waktu, `7.287.300` interaksi berarah/skenario (`2700 × 2699`, evaluasi non-degenerat per pasangan dengan `nondeg_rel_diff = 0,348709`, bitmap `observed_pairs = 7.287.300`, `missing = 0`, `self = 0`, ledger 5 komponen independen `ledger_failures = 0`), `429` tahap (`S001`–`S429`), `60` kriteria a priori (dengan `SE_FLOOR_REL = 1e-9`), dan `281.250` skenario faktorial (`10 × 25 × 5 × 5 × 5 × 9`).
  - **Output RAMPING (`outputs/day013d/`)**: `3×` bench median **`20,661 s`** (`MAD 0,193 s`, RSS `19,17 MB`); dual full run (`2624,53 s` & `finalize 2852,20 s`, `peak_rss_mb = 77,08 MB <= 1024 MB`, `macOS arm64`) identik (`det_csv_fnv1a = de225c576ecb08ed`, `det_svg_fnv1a = de225c576ecb5e8a`), `scenarios_all.csv.gz` (`15 MB`, `281.250` baris × `20` kolom), `30` sampel, `svgs_all.tar.gz` (`565 KB`, `24.600` SVG XML valid maks `1.990 B`), `trace_all_013d.csv.gz` (`12 KB`), `ecosystems.csv`, `audits.json`, `results.json` baku (`54 tercapai`, `3 belum tercapai`: `C30, C31, C49`, `3 hampa`: `C29, C33, C47`), `306.289` entri manifest logis, serta [day013d_pingheng-c.md](project-explanations/day013d_pingheng-c.md).

## [Hari 013c] — 2026-12-02 · Nagare: Federasi Likuiditas, Agunan, dan Kliring Antar-Lembaga Keuangan Sintetis (C11, 343 Tahap)

### Ditambahkan (`day013c`)
- Proyek C11 (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthreads`) `projects/c/day013c_nagare_c/` (`7.192` baris logika C, `8.420` total, `0` warning, `make selftest`, paritas `-O0`, & `workers 1/2/4/8` lulus):
  - **Upscale ≥ +25% dari `day013b` aktual**: `2.160` entitas (`ENT_0000`–`ENT_2159`, `36`/ekosistem), `720` peran (`R000`–`R719`, `60 × 12`), `60` ekosistem segmen (`E00_OvernightRepo` s.d. `E59_ResolutionAuthorities`), `1.290` langkah waktu, `4.663.440` interaksi berarah/skenario (`2160 × 2159`, dihitung nyata dari bitmap), `343` tahap (`S001`–`S343`), `48` kriteria a priori (dengan `SE_FLOOR_REL = 1e-9` & `N=48` replikasi stokastik nyata), dan `225.000` skenario faktorial (`10 × 20 × 5 × 5 × 5 × 9`).
  - **Output RAMPING (`outputs/day013c/`)**: Dual full run (`276,29 s` & `278,66 s`, `peak_rss_mb = 40,92 MB <= 1 GB`) identik (`scenarios_hash = ad57cd540fc80974`, `global_hash = 5987e7e90a2a4dd1`), `scenarios_all.csv.gz` (`6,8 MB`, `225.000` baris × `20` kolom), `30` sampel, `svgs_all.tar.gz` (`999 KB`, `19.000` SVG XML valid), `trace_all_013c.csv.gz` (`14 KB`), `ecosystems.csv`, `audits.json`, `telemetry_summary.json`, `telemetry_breakdowns.json`, `results.json` (`43/48` `tercapai`, `5` `gagal` dilaporkan jujur: `C25`, `C26`, `C29`, `C39`, `C40`), `244.439` entri manifest logis, serta [day013c_nagare-c.md](project-explanations/day013c_nagare-c.md).

## [Hari 013b] — 2026-12-02 · Satoyama: Federasi Daya Dukung Wisata dan Kuota Kunjungan Sintetis (C11, 274 Tahap)

### Ditambahkan (`day013b`)
- Proyek C11 (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthreads`) `projects/c/day013b_satoyama_c/` (`5.685` baris logika C, `6.485` total, `0` warning, `make selftest`, paritas `-O0`, & `workers 1/2/4/8` lulus):
  - **Upscale ≥ +25% dari `day013a` aktual**: `1.700` entitas (`ENT_0000`–`ENT_1699`, `34`/ekosistem), `550` peran (`R000`–`R549`, `50 × 11`), `50` ekosistem destinasi/layanan (`E00_BeachCoast` s.d. `E49_WasteSanitationServices`), `1.032` langkah waktu, `2.888.300` interaksi berarah/skenario (`1700 × 1699`, dihitung nyata dari bitmap), `274` tahap (`S001`–`S274`), `38` kriteria a priori, dan `168.750` skenario faktorial (`10 × 15 × 5 × 5 × 5 × 9`).
  - **Output RAMPING (`outputs/day013b/`)**: `3×` bench median **`0,5946 s`** (`MAD 0,0045 s`); `2×` full run (`551,4259 s` & `554,3616 s`, `peak_rss_mb = 45,64 MB <= 1 GB`, `target_arch=aarch64`) identik (`det_csv_fnv1a = adc788785537bf26`, `det_svg_fnv1a = da91e6d8360e6254`, `worker_parity = 08660e2538780af8`, `scenarios_all.csv.gz` SHA-256 `d2531e85e5f31a9dcf4b29561a62f4b766bd20145abe5b496699600dc2282f93`), `scenarios_all.csv.gz` (`10 MB`, `168.750` baris, `0` kolom konstan), `30` sampel, `svgs_all.tar.gz` (`0,96 MB`, `14.800` SVG valid XML maks `1.718 B`), `trace_all_013b.csv.gz` (`12 KB`), `ecosystems.csv`, `audits.json`, `results.json` (`13 KB`, `38/38` `tercapai`), `183.910` entri manifest logis, `124` berkas terlacak baru (`<= 150`), serta [day013b_satoyama-c.md](project-explanations/day013b_satoyama-c.md).

## [Hari 013a] — 2026-12-02 · Dujiangyan: Federasi Alokasi dan Hak Air Irigasi Sintetis (C11, 219 Tahap)

### Ditambahkan (`day013a`)
- Proyek C11 (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, libc/libm + `pthreads`) `projects/c/day013a_dujiangyan_c/` (`4.351` baris logika C, `4.938` total, `0` warning, `make selftest`, paritas `-O0`, & `workers 1/2/4/8` lulus):
  - **Upscale ≥ +25% dari `day012a` aktual**: `1.360` entitas (`ENT_0000`–`ENT_1359`, `34`/ekosistem), `440` peran (`R000`–`R439`, `40 × 11`), `40` ekosistem cekungan (`E00_PaddyLowland` s.d. `E39_SedimentManagement`), `825` langkah waktu, `1.848.240` interaksi berarah/skenario (`1360 × 1359`, dihitung nyata dari bitmap), `219` tahap (`S001`–`S219`), `30` kriteria a priori, dan `135.000` skenario faktorial (`10 × 12 × 5 × 5 × 5 × 9`).
  - **Output RAMPING (`outputs/day013a/`)**: `3×` bench median **`0,3648 s`** (`MAD 0,0077 s`); `2×` full run (`258,8378 s` & `272,6168 s`, `target_arch=aarch64`) identik (`det_csv_fnv1a = c36e41715a3e9de5`, `det_svg_fnv1a = 467ca9d3e7759e82`, `worker_parity = 1a49344db49b0ae2`, `scenarios_all.csv.gz` SHA-256 `7ee9522b4d8ae70edcd42d3702e150499d65ff1d8f60f50be821e7e0f40bcb97`), `scenarios_all.csv.gz` (`9,8 MB`, `135.000` baris, `0` kolom konstan), `60` sampel, `svgs_all.tar.gz` (`0,57 MB`, `8.700` SVG valid XML maks `1.712 B`), `trace_all_013a.csv.gz` (`9,8 KB`), `results.json` (`11 KB`, `29/30` `tercapai`, `1` `belum tercapai`: `C26_UpstreamDownstream` `t=2,65`), `144.022` entri manifest logis, serta [day013a_dujiangyan-c.md](project-explanations/day013a_dujiangyan-c.md).

## [Hari 012a] — 2026-12-01 · Kōryū: Federasi Pertukaran Talenta & Kapabilitas Keterampilan Sintetis (Rust, 175 Tahap)

### Ditambahkan (`day012a`)
- Proyek Rust stdlib murni `projects/rust/day012a_koryu_rust/` (`#![forbid(unsafe_code)]`, `3.474` baris logika Rust, `cargo fmt --check`, `cargo clippy -- -D warnings`, `make selftest` & `workers 1/2/4/8` lulus):
  - **Upscale ≥ +25% dari `day011f` aktual**: `1.088` entitas (`ENT_0000`–`ENT_1087`, `34`/ekosistem), `352` peran (`R000`–`R351`, `32 × 11`), `32` ekosistem sektor (`E00_Agriculture` s.d. `E31_EmergencyServices`), `660` langkah waktu, `1.182.656` interaksi berarah/skenario (`1088 × 1087`, dihitung nyata dari bitmap), `175` tahap (`S001`–`S175`), `24` kriteria a priori, dan `101.250` skenario faktorial (`10 × 9 × 5 × 5 × 5 × 9`).
  - **Output RAMPING (`outputs/day012a/`)**: `3×` bench median **`0,1727 s`** (`MAD 0,0010 s`); `2×` full run (`138,645 s` & `132,858 s`, `target_arch=aarch64`) identik (`det_csv_fnv1a = 496109948adcde2c`, `det_svg_fnv1a = 937284e44975c6ba`, `worker_parity = 815749ff3829f032`, `scenarios_all.csv.gz` SHA-256 `0fb25b3f9a6d3e1b128f81e6087e4cc880d0f9013cf289576edc9c5a10f9fb25`), `scenarios_all.csv.gz` (`6,8 MB`, `101.250` baris, `0` kolom konstan), `60` sampel, `svgs_all.tar.gz` (`314 KB`, `6.960` SVG valid XML maks `2.950 B`), `trace_all_012a.csv.gz` (`6,1 KB`), `results.json` (`8,5 KB`, `24/24` `tercapai`), `109.969` entri manifest logis, serta [day012a_koryu-rust.md](project-explanations/day012a_koryu-rust.md).

## [Hari 011f] — 2026-11-30 · Kintsugi: Federasi Pelestarian Arsip & Warisan Budaya Sintetis (Go, 138 Tahap)

### Ditambahkan (`day011f`)
- Proyek Go stdlib murni `projects/go/day011f_kintsugi_go/` (`2.353` baris logika Go, `gofmt`, `go vet`, `make selftest` & `workers 1/2/4/8` lulus):
  - **Upscale ≥ +25% dari `day011e`**: `850` entitas (`ENT_000`–`ENT_849`, `34`/ekosistem), `275` peran (`RL000`–`RL274`, `25 × 11`), `25` ekosistem pelestarian (`E00_PAPER_MANUSCRIPT` s.d. `E24_COMMUNITY_HERITAGE`), `525` langkah waktu, `721.650` interaksi berarah/skenario (`850 × 849`, dihitung nyata dari bitmap), `138` tahap (`S01`–`S138`), `19` kriteria a priori, dan `81.000` skenario faktorial (`10 × 9 × 5 × 4 × 5 × 9`).
  - **Output RAMPING (`outputs/day011f/`)**: `3×` bench median **`11,7334 s`** (`MAD 1,0121 s`); `2×` full run identik (`det_csv_fnv1a = f5bd35d2b625ef2e`, `det_svg_fnv1a = 27d87179359b7bfe`, `worker_parity = adc254b303e5fe92`), `scenarios_all.csv.gz` (`81.000` baris, `0` kolom konstan), `60` sampel, `svgs_all.tar.gz` (`5.564` SVG valid XML maks `2.065 B`), `trace_all_011f.csv.gz`, `results.json` (`19/19` `tercapai`), `87.965` entri manifest logis, serta [day011f_kintsugi-go.md](project-explanations/day011f_kintsugi-go.md).

## [Hari 011e] — 2026-11-30 · Nemawashi: Simulasi Koordinasi Konsensus & Penyelarasan Lintas-Sektor (C11, 110 Tahap)

### Ditambahkan (`day011e`)
- Proyek C11 (`-std=c11 -O2 -Wall -Wextra -ffp-contract=off`, libc/libm + `pthreads`) `projects/c/day011e_nemawashi_c/` (`11.195` baris C efektif, `make selftest` & `workers 1/2/4/8` lulus):
  - **Upscale ≥ +25% dari `day011d`**: `680` entitas (`ENT_000`–`ENT_679`, `34`/ekosistem), `220` peran (`RL000`–`RL219`, `22` keluarga × `10` peran), `20` ekosistem (`E00_GRID_DISPATCH` s.d. `E19_FESTIVAL_CROWD`), `420` langkah waktu, `461.720` interaksi berarah/skenario (`680 × 679`, `missing=0`, `self=0`), `110` tahap (`S01`–`S110`), `15` kriteria a priori, dan `64.800` skenario faktorial (`10 × 9 × 5 × 4 × 4 × 9`).
  - **Output RAMPING (`outputs/day011e/`)**: `3×` bench median **`6,3688 s`** (`MAD 0,1867 s`); `2×` full run (`53,20 s` & `52,25 s`) identik (`det_csv_fnv1a = 378215ebfdfb52ca`, `det_svg_fnv1a = 0618d8ad1227e975`, `worker_parity = dcbd1b4533b4a312`), `scenarios_all.csv.gz` (`3,6 MB`, `64.800` baris, `0` kolom konstan), `60` sampel `samples/sc_00000..00059.csv`, `svgs_all.tar.gz` (`273 KB`, `4.370` SVG valid XML maks `2.056 B`), `trace_all_011e.csv.gz` (`4,3 MB`), `results.json` (`5,8 KB`), `70.313` entri manifest logis, serta [day011e_nemawashi-c.md](project-explanations/day011e_nemawashi-c.md).

## [Perapihan lanjutan] — 2026-11-30 · Item 3–9

### Diubah
- Arsip `scenarios_all.csv.gz` (13 sesi, 10b–11d) dan `svgs_all.tar.gz` (14 kumpulan SVG) dibuat deterministik dan diverifikasi bit-per-bit (`scripts/merge_scenarios.py`, `scripts/bundle_svgs.py`); SVG terlacak tinggal 8.245 berkas total.
- `results.json` 10b–11d: blok `schema_audit` dan `run_completed_without_errors` (aditif). Kolom konstan lintas semua skenario dicatat sebagai kandidat hampa (10e, 10i, 11b, 11c, 11d).
- Trace/large_s48 CSV besar menjadi `.csv.gz` (49,2 MB → 7,6 MB); `results.json` day004b/c/d diminify tanpa kehilangan (21,2 → 16,0 MB).
- 6 berkas duplikat besar 8f (cpp/go/rust) dilepas dari pelacakan; duplikat kecil 8d–8h dipertahankan sebagai bukti paritas.
- `target/` dan `build/` proyek selesai dihapus dari disk (tak terlacak, dapat dibangkitkan ulang); `projects/` 2247 MB → 920 MB.
- Sisa audit Day 1 (F-001..F-008) di-commit; peringatan 8c: kode warmup sudah diubah tetapi `data/` dan `results.json` belum dibangkitkan ulang (`make run` lama).

## [Perapihan] — 2026-11-30 · Pelepasan pelacakan CSV skenario per-berkas

### Diubah
- `175.386` CSV di `outputs/day010i,010j,011a–011d/scenarios/` dan `81.566` CSV di `projects/*/day010b–010h/out/scenarios/` dilepas dari pelacakan git (`git update-index --force-remove`); berkas di disk TIDAK dihapus. Jumlah berkas terlacak turun dari `285.278` menjadi `28.326`.
- Hanya `sc_00000`–`sc_00059` per sesi yang tetap dilacak sebagai sampel; sisanya masuk `.gitignore` dan dibangkitkan ulang deterministik oleh `make run` / `rake run` (hash FNV-1a tercatat di `results.json`).
- Riwayat git TIDAK ditulis ulang (berkas lama tetap ada di riwayat; ukuran pack tidak berubah).

## [Hari 011d] — 2026-11-30 · Mottainai: Manajemen Simbiosis Industri Sirkular (Python, 88 Tahap)

### Ditambahkan (`day011d`)
- Proyek Python (`Python 3.11.18` + `NumPy 2.4.6` lokal) `projects/python/day011d_mottainai_circular_industry_python/` (`7.072` baris Python efektif, `compileall`, `39/39` unit test `pytest -q`, dan `selftest` lulus):
  - **Upscale > +25% dari `day011c`**: `544` entitas (`ENT_000`–`ENT_543`, `34` per ekosistem), `176` peran kanonis (`RL000`–`RL175` dalam `22` keluarga × `8` peran), `16` ekosistem industri sirkular (`E0_STEEL_LOOP` s.d. `E15_DEMOLITION_EXCHANGE`), `336` langkah waktu, `295.392` interaksi berarah per skenario (`544 × 543`, `missing_pairs=0`, `self_pairs=0`), `88` tahap (`S01`–`S88`), dan `51.840` skenario faktorial (`8 × 9 × 5 × 4 × 4 × 9`).
  - **Benchmark & Keluaran Kanonis (`outputs/day011d/`)**: `3×` benchmark mode kecil mencatat median **`60,1764 s`** (`MAD 0,4971 s`); `2×` full run (`214,82 s` & `335,79 s`) menghasilkan **`56.092`** berkas identik (`51.840` CSV skenario, `4.096` SVG valid XML maks `2.064 B`, `traces/reference_trace_sc00000.csv` `295.392` baris + `48` trace sentinel, `16` berkas ekosistem, `88` artefak tahap, `mottainai_gallery.html` `0` tautan rusak, `results.json`), `12/12` kriteria `tercapai`, `vacuous_flags = []`, paritas `workers 1/2/4/8` (`c92b805653e5ecc3`), `det_csv_fnv1a = 3ac894d0e1f5a0cd`, `det_svg_fnv1a = ebb7ff4eb326211e`, serta [day011d_sim_mottainai-circular-industry-python.md](project-explanations/day011d_sim_mottainai-circular-industry-python.md).

## [Hari 011c] — 2026-11-30 · Atlas Manajemen Lalu Lintas Orbit Sintetis (Go, 64 Tahap)

### Ditambahkan (`day011c`)
- Proyek Go stdlib murni `projects/go/day011c_orbital_conjunction_atlas_go/` (`5.538` baris Go efektif, `go vet`, `go test -count=1 ./...` `1.544 s`, `go test -race ./...` `24.912 s`, dan `selftest` lulus):
  - **Upscale > +25% dari `day011b`**: `432` entitas (`ENT_000`–`ENT_431`, `36` per ekosistem), `136` peran kanonis (`RL000`–`RL135` dalam `17` keluarga × `8` peran), `12` ekosistem orbit sintetis (`E0_VLEO_DRAG` s.d. `E11_SERVICING_CORR`), `256` langkah waktu, `186.192` interaksi berarah per skenario (`432 × 431`, `all_pairs_failures = 0`), dan `40.960` skenario faktorial (`8 × 5 × 4 × 4 × 4 × 16`).
  - **Benchmark & Keluaran Kanonis (`outputs/day011c/`)**: `3×` kernel `40.960` skenario mencatat median **`18,0261 s`** (`MAD 0,5003 s`) pada `WORKERS=4`; `2×` full run (`162,5919 s` & `153,8592 s`) menghasilkan **`43.779`** berkas identik (`41.088` CSV, `2.689` SVG valid XML maks `7.340 B`, `traces/ref_all_pairs_186192.csv` `186.193` baris, `atlas_index.html` 0 tautan rusak, `results.json`), `12/12` kriteria `tercapai`, `vacuous_flags = []`, paritas `workers 1/2/4/8` (`8509107f7ed1b7bc`), `det_csv_fnv1a = 83fa8f1f027265af`, `det_svg_fnv1a = c286b706a7874efd`, serta [day011c_orbital-conjunction-atlas-go.md](project-explanations/day011c_orbital-conjunction-atlas-go.md).

## [Hari 011b] — 2026-11-30 · Atlas Konsorsium Sains Terbuka Nawasagara (Go, 64 Tahap)

### Ditambahkan (`day011b`)
- Proyek Go stdlib murni `projects/go/day011b_open_science_consortium_go/` (`4.504` baris Go efektif, `go vet`, `go test ./...`, `go test -race ./...`, dan `selftest` lulus):
  - **Upscale ≥ +25% dari `day011a`**: `336` entitas (`ENT_000`–`ENT_335`), `104` peran kanonis (`RL000`–`RL103` dalam `13` keluarga × `8` peran), `9` ekosistem riset sintetis (`38×3 + 37×6`), `192` langkah waktu, `112.560` interaksi berarah per skenario (`336 × 335`, `all_pairs_failures = 0`), dan `30.720` skenario faktorial (`8 × 5 × 4 × 4 × 4 × 3 × 4`).
  - **Keluaran Kanonis (`outputs/day011b/`)**: `32.902` berkas (`30.835` CSV, `2.065` SVG valid XML maks `5.752 B`, `33` trace termasuk `ref_all_pairs_112560.csv`, `9` berkas benchmark ekosistem terpisah, `atlas_index.html` 0 tautan rusak, `results.json`), `12/12` kriteria `tercapai`, `vacuous_flags = []`, deterministik lintas `workers 1/2/4/8` (`3cb7ecb21c3bb7f1`) dan 2× full run (`det_csv_fnv1a = 493d540fd099f82c`, `det_svg_fnv1a = 0069f310ac1ab204`), serta [day011b_open-science-consortium-go.md](project-explanations/day011b_open-science-consortium-go.md).

## [Hari 011a] — 2026-11-30 · Federasi Respons Insiden Keamanan Perangkat Lunak Sintetis (C++20, 64 Tahap)

### Ditambahkan (`day011a`)
- Proyek C++20 stdlib murni `projects/cpp/day011a_software_security_federation_cpp/` (`4.506` baris C++20 efektif, `-Wall -Wextra -Wpedantic -Werror`, `make test` & `selftest` lulus):
  - **256 Entitas, 78 Peran (13 × 6), 7 Ekosistem Sintetis**: `E0_SOURCE_FORGE` (37), `E1_REGISTRY_INDEX` (37), `E2_BUILD_FOUNDRY` (37), `E3_DEPENDENCY_GRAPH` (37), `E4_IMAGE_HARBOR` (36), `E5_DISCLOSURE_SENTINEL` (36), `E6_PRODUCTION_FRONTLINE` (36), dengan setiap peran dipakai minimal 3 entitas.
  - **Interaksi All-Pairs Berarah**: Tepat `65.280` pasangan berarah (`256 × 255`, `missing_pairs = 0`, `self_pairs = 0`) diproses di dalam loop `144` langkah waktu pada setiap skenario (`all_pairs_failures = 0`).
  - **Grid Faktorial `20.480` Skenario & CRN `32 × 128 × 8`**: `22.130` berkas keluaran kanonis di `outputs/day011a/` (`20.480` CSV skenario, `1.537` SVG valid XML maks `5.071 B`, `33` trace, `atlas_index.html` 0 tautan rusak, `results.json`), `vacuous_flags = []`, `7/7` kriteria `tercapai`, deterministik lintas `workers 1/2/4` (`67f8cecee8851dd5`) dan 2× full run (`det_csv_fnv1a = 7dc41afc71fbae19`, `det_svg_fnv1a = 97dc763301b3da6e`), serta [day011a_software-security-federation-cpp.md](project-explanations/day011a_software-security-federation-cpp.md).

## [Hari 010j] — 2026-11-29 · Atlas Biosekuriti Invasi Kepulauan Nawasagara (Rust + Python Independen, 64 Tahap) + Audit/Optimasi `day010i`

### Ditambahkan (`day010j`)
- Dua implementasi independen stdlib murni untuk **Atlas Biosekuriti Invasi Kepulauan Nawasagara** (mempertahankan `16` peran kanonis dan `128` entitas baseline `day010i` + `64` entitas baru = `192` entitas unik pada `4` ekosistem sintetis; `128` langkah; `8` strategi biosekuriti `B0`–`B7`; `16.384` skenario faktorial; `32 × 128 × 8 = 32.768` evaluasi CRN; `1.184` SVG valid XML):
  - **Rust**: `projects/rust/day010j_invasion_biosecurity_atlas_rust/` (`4.652` baris efektif, `cargo test --offline` 3/3 lulus, median **`10,1880 s`** `MAD 0,0110 s` pada `WORKERS=4`).
  - **Python**: `projects/python/day010j_invasion_biosecurity_atlas_python/` (`3.025` baris efektif, `unittest` 3/3 lulus, median **`300,0628 s`** `MAD 0,0413 s` pada `WORKERS=4`).
- Paritas lintas bahasa **100% byte demi byte** di seluruh **`17.717`** berkas non-metadata (`det_csv_fnv1a = 7f0d76720821ef65`, `det_svg_fnv1a = 987709ef2c7b66e2`, `worker_parity_hex = 234f0ecefd9b6689`, `vacuous_flags = []`, `17/17` kriteria `tercapai`, bukti di `outputs/day010j/parity_proof.json`).

### Diperbaiki & Dioptimalkan (`day010i`)
- Audit `day010i` Go + C++20 memperbaiki kriteria `c8` (`zero_conn_ctrl`) agar membandingkan kontribusi `RoleNutrientTransport` pada `C3_Open` (`97,8385`) vs `C0_Isolated` (`85,5633`) sehingga `16/16` kriteria `tercapai`.
- Optimasi bucket indeks entitas per ekosistem (`ecoIDs`/`ecoCnt`) dan jalur cepat `FpMulDiv`/`fp_mul_div` memangkas median waktu penuh Go **-59,8%** (`76,7853 s` → `30,8325 s`, `S51 -59,0%`) dan C++20 **-45,5%** (`68,1972 s` → `37,2000 s`, `S51 -44,8%`) sambil mempertahankan paritas byte `16.610` berkas (`3051ad98dc73d026`).

## [Hari 010i] — 2026-11-29 · Atlas Ekosistem Kepulauan Nawasagara (Go + C++20 Independen, 64 Tahap) + Optimasi `day010h`

### Ditambahkan (`day010i`)
- Dua implementasi independen stdlib murni untuk **Kepulauan Nawasagara** (`4` ekosistem sintetis: *Mangrove*, *Seagrass*, *Coral*, *Coastal Forest*; `16` peran kanonis dengan baseline `PREY`/`PREDATOR` dari `day008b_wator_cpp`; `128` entitas-kohort; `120` langkah; *fixed-point* `int64` `FP_SCALE = 10_000`; `15.360` skenario; `32 × 128` CRN):
  - **Go**: `projects/go/day010i_archipelago_ecosystems_go/` (`3.181` baris efektif, `go vet` & `go test -race` lulus, median **`76.0836 s`** MAD `0.4281 s` pada `WORKERS=4`).
  - **C++20**: `projects/cpp/day010i_archipelago_ecosystems_cpp/` (`3.003` baris efektif, `-Wall -Wextra -Werror -pedantic`, `make test` `3/3` lulus, median **`67.6572 s`** MAD `0.1762 s` pada `WORKERS=4`).
  - **Paritas Lintas Bahasa & Keluaran Kanonis**: **100% *byte-identical*** pada `16.610/16.610` berkas non-metadata (`tree_manifest_sha256 = 9a0983001060b8d9...`, `Det-CSV-FNV1a = 815811dac17b1f16`, `Det-SVG-FNV1a = b597520d131a7a17`, paritas `1/2/4 = 3051ad98dc73d026`), `17/17` kriteria `tercapai`, `vacuous_flags = []`, tersimpan tunggal di `outputs/day010i/` (`16.611` berkas + `parity_proof.json`) dan [day010i_four-ecosystem-agent-atlas.md](project-explanations/day010i_four-ecosystem-agent-atlas.md).

### Dioptimalkan (`day010h`)
- Tabel kosinus diurnal `OnceLock` (`thermal.rs`), pra-komputasi urutan pasar `P0` & eliminasi alokasi `Vec` per langkah (`sim.rs`), serta penghapusan `selftest` ganda (`main.rs`, `4.195` baris efektif): median `total_elapsed_sec` (`WORKERS=4`, `5×` run) turun dari **`15.0076 s` (`MAD 0.0295 s`)** menjadi **`6.8583 s` (`MAD 0.0155 s`, `-54.3%`)**, tahap terlama `S52` `2.7890 s -> 1.2868 s` (`-53.9%`); seluruh `15.360` CSV skenario, `64` trace, dan `1.088` SVG tetap **100% *byte-identical*** (`Det-CSV-FNV1a = 0f11893dfabc5ae2`, paritas `1/2/4 = 623374bf91732aa3`).

## [Hari 010h] — 2026-11-29 · Atlas Rantai Dingin Hasil Laut Teluk Nirmala (`CoastalFishColdChainAtlas`, Rust Murni 64 Tahap) + Optimasi `day010g`

### Ditambahkan (`day010h`)
- Proyek Rust edition 2021 stdlib murni `projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/` (kota pesisir sintetis **Teluk Nirmala**, `4` pendaratan, `3` hub dingin, `16` pasar di `4` distrik, horizon `72` jam, `0` crate eksternal, `cargo fmt --check`, `cargo test --offline` 3/3, `cargo build --release --offline` 0 warning, total **`4.152` baris Rust efektif**, **`16/16` kriteria `tercapai`**, `vacuous_flags = []`, muatan komitmen **`9.17 MiB`** $\le 30\text{ MB}$):
  - **Suhu Lot, FEFO & Neraca Massa (`S01`–`S38`)**: Galat *fixture* termal `0.00e0` (`c2`), mutu monoton & ideal `exp=0` (`c3`), neraca massa maks `7.28e-12 kg` (`c4`), urutan FEFO `[1, 2, 0]` (`c6`), paritas anggaran `120.0` unit (`c8`).
  - **Grid Faktorial `15.360` Skenario & Ensemble CRN `32 × 128` (`S39`–`S64`)**: Eksekusi paralel (`15.24 s`–`15.50 s` pada `4` worker); `K4` meraih paparan terendah (`45.64 °C·h`) & mutu tertinggi (`84.28`), `K3` meraih pemenuhan tertinggi (`94.834%`) & kerusakan terendah (`4.619%`), `K2` unggul pada listrik normal `W0` (`87.14`), dan `P2` meraih disparitas distrik terendah (`2.33%`, `Jain = 0.9993`); paritas `1/2/4` worker (`623374bf91732aa3`) & 2× ulang (`0f11893dfabc5ae2`) identik, menghasilkan **`16.574` berkas** (`15.484` CSV + `1.088` SVG valid XML maks `7.212 B` + [`atlas_index.html`](../outputs/day010h/atlas_index.html) `0/2.176` tautan rusak + [`results.json`](../outputs/day010h/results.json)) dan [day010h_coastal-fish-cold-chain-atlas-rust.md](project-explanations/day010h_coastal-fish-cold-chain-atlas-rust.md).

### Dioptimalkan (`day010g`)
- Prekomputasi `node_road_loc`/`edge_road_loc` (`city.rs`), antrean BFS & state pemulihan berbasis array stack (`cascade.rs`, `recovery.rs`), `precompute_fragility` CRN di `S53` (`hazard.rs`, `stages_eg.rs`), serta buffer pakai-ulang di `S44` (`scenario.rs`, `4.588` baris efektif): median `reported_total_sec` (`WORKERS=4`, `5×` run) turun dari **`2.3473 s` (`MAD 0.0612 s`)** menjadi **`1.8338 s` (`MAD 0.0787 s`, `-21.88%`)**, `S43` `0.1952 s -> 0.1256 s` (`-35.66%`), `S60` `0.1215 s -> 0.0840 s` (`-30.86%`), `S53` `0.3697 s -> 0.2619 s` (`-29.16%`); seluruh `16.576` berkas ilmiah & SVG tetap **100% *byte-identical*** (`Det-CSV-FNV1a = 738a56040617c310`, paritas `1/2/4` = `b06d2071e2153e9f`).

## [Hari 010g] — 2026-11-29 · Atlas Ketahanan Gempa & Pemulihan Jaringan Infrastruktur Kota Wanasagara (`LifelineResilienceAtlas`, Rust Murni 64 Tahap) + Optimasi `day010f`

### Ditambahkan (`day010g`)
- Proyek Rust edition 2021 stdlib murni `projects/rust/day010g_lifeline_resilience_atlas_rust/` (kota sintetis **Kota Wanasagara**, `60` simpul & `84` sisi lintas jaringan jalan, listrik, air, dan `12` fasilitas kritis di `4` distrik, `0` crate eksternal, `cargo fmt --check`, `cargo test --offline` 5/5, `cargo build --release --offline` 0 warning, total **`4.565` baris Rust efektif**, **`16/16` kriteria `tercapai`**, `vacuous_flags = []`, muatan komitmen **`9.91 MiB`** $\le 30\text{ MB}$):
  - **Guncangan, Kerentanan & Kaskade (`S01`–`S38`)**: Galat intensitas pusat `0.00e0` (`c1`), fragilitas monoton `[0,1]` (`c2`), kontrol guncangan nol `0` gagal (`c3`), fasilitas utuh `12/12` & listrik padam `0/12` (`c4`–`c5`), paritas anggaran `120.0` unit (`c8`).
  - **Grid Faktorial `15.360` Skenario & Ensemble CRN `32 × 128` (`S39`–`S64`)**: Eksekusi paralel `std::thread::scope` (`2.24 s`–`2.72 s` pada `4` worker); kopling penuh `D0` (`1335.43 hr`) `2.59×` dari `D3` (`515.18 hr`); `R3` meraih kerugian terendah (`735.50 hr`, `-43.4%`) namun `Jain = 0.7098`, `R2` meraih gagal jalan terendah (`12.58%`) & ekuitas tertinggi (`Jain = 0.7808`), `C0` unggul pada kerugian total (`952.60 hr`) & `C2` tercepat pada `t90` (`45.18 hr`); paritas `1/2/4` worker (`b06d2071e2153e9f`) & ulang (`738a56040617c310`) identik, menghasilkan **`16.579` berkas** (`15.489` CSV + `1.088` SVG valid XML maks `10.542 B` + [`atlas_index.html`](../outputs/day010g/atlas_index.html) `0/2.176` tautan rusak + [`results.json`](../outputs/day010g/results.json)) dan [day010g_lifeline-resilience-atlas-rust.md](project-explanations/day010g_lifeline-resilience-atlas-rust.md).

### Dioptimalkan (`day010f`)
- Prekomputasi tabel propagasi (`DistAtten`, `MitigScr`, `WindBase` di `geometry.go`), berbagi medan `(Ti, Ni, Mi, Wi)` lintas `(Oi, Pi)` di `RunFactorial` (`scenario.go`), serta paralelisasi SVG `E3..E6` (`stages_eg.go`, `3.103` baris efektif): median `reported_total_sec` (`WORKERS=4`, `5×` run) turun dari **`34.1440 s` (`MAD 0.4120 s`)** menjadi **`3.9571 s` (`MAD 0.0552 s`, `-88.41%`)**, `S60` `4.8761 s -> 0.0763 s` (`-98.44%`), `S51` `4.0827 s -> 2.5335 s` (`-37.95%`), `S41` `3.4668 s -> 0.0675 s` (`-98.05%`); seluruh `16.575` berkas ilmiah & SVG tetap **100% *byte-identical*** (`Det-CSV-FNV1a = 1b5e1e4c54e1d96b`, paritas `1/2/4` = `1c17a2e53472875a`).

## [Hari 010f] — 2026-11-29 · Atlas Paparan Kebisingan Perkotaan Kota Senandika (`UrbanNoiseAtlas`, Go Murni 64 Tahap) + Optimasi `day010e`

### Ditambahkan (`day010f`)
- Proyek Go stdlib murni `projects/go/day010f_urban_noise_atlas_go/` (kota sintetis **Kota Senandika**, `24` segmen jalan, `8` sumber tetap, `64` titik penerima pada `4` distrik, `8` blok waktu × 3 jam, `0` modul eksternal, `go test ./...` & `go vet ./...` lulus, total **`3.019` baris Go efektif**, **`17/17` kriteria `tercapai`**, `vacuous_flags = []`, muatan komitmen **`8.28 MiB`** $\le 30\text{ MB}$):
  - **Propagasi, Energi Linear & Lantai Bunyi (`S01`–`S38`)**: Galat sumber tunggal `1.78e-15 dB` (`c2`), dua sumber sama kuat `+3.0096 dB` (`c3`), lantai bunyi sumber nol `35.00 dB` (`c6`), paritas anggaran `120.0` unit (`c7`), serta galat agregasi diurnal `0.00e+00 dB` (`c8`).
  - **Grid Faktorial `15.360` Skenario & Ensemble CRN `32 × 128` (`S39`–`S64`)**: Eksekusi paralel (`31.73 s`–`32.87 s` pada `4` worker); pada `M0`, jalan menyumbang `98.09%` energi linear; `M3` mencatat `L_day_eq` (`62.16 dB`, `-25.65%`) dan disparitas terendah (`1.54 dB`), `M1` unggul pada indeks okupansi (`61.17 dB`) dan penerima membaik (`60.19/64`), sedangkan `M2` mencatat jam `> 55 dB` terendah (`22.16 h`); paritas `1/2/4` worker (`1c17a2e53472875a`) & 2× ulang (`1b5e1e4c54e1d96b`) identik, menghasilkan **`16.578` berkas** (`15.488` CSV + `1.088` SVG valid XML maks `7.416 B` + [`atlas_index.html`](../outputs/day010f/atlas_index.html) `0/2.176` tautan rusak + [`results.json`](../outputs/day010f/results.json)) dan [day010f_sim_urban-noise-atlas-go.md](project-explanations/day010f_sim_urban-noise-atlas-go.md).

### Dioptimalkan (`day010e`)
- Cache geometri 2 tingkat (`ComputeOrbitGeom` pada `(arch, inc, phase, epoch)` & `ComputeSiteGeom` pada `(layout)` + prekomputasi `S51` + `strconv.AppendFloat` di `scenario.go`, `2.659` baris efektif): median `reported_total_sec` (`WORKERS=4`, `5×` run) turun dari **`27.0591 s` (`MAD 0.1185 s`)** menjadi **`6.5657 s` (`MAD 0.0592 s`, `-75.74%`)**, `S41` `4.1689 s -> 0.8748 s` (`-79.02%`), `S51` `0.8281 s -> 0.1339 s` (`-83.83%`); seluruh `11.099` berkas ilmiah & visual tetap **100% *byte-identical*** (`Det-CSV-FNV1a = e247e6cdce28d685`, paritas `1/2/4` = `b3127552962c0f56`).

## [Hari 010e] — 2026-11-29 · Atlas Konektivitas Kepulauan Sagara (`LeoCoverageAtlas`, Go Murni 64 Tahap) + Audit/Optimasi `day010d`

### Ditambahkan (`day010e`)
- Proyek Go stdlib murni `projects/go/day010e_leo_coverage_atlas_go/` (kepulauan sintetis **Kepulauan Sagara**, `5` situs *ground station* lintas `5` tata letak, orbit melingkar & bumi bola berotasi `288` langkah 5 menit, `0` modul eksternal, `go test ./...` lulus, total **2.569 baris Go efektif**, **`15/15` kriteria `tercapai`**, `vacuous_flags = []`, muatan komitmen **`8.12 MiB`** $\le 30\text{ MB}$):
  - **Fondasi Orbit, Visibilitas & Rekonsiliasi (`S01`–`S38`)**: Galat radius maks `3.64e-12 km` (`c1`), periode Kepler `5.62e-13 s` (`c2`), zenit `90°` `0.00e+00 deg` (`c3`), `0` pelanggaran tanpa-visibilitas/GS-padam (`c5`) & *handover* (`c7`), serta rekonsiliasi diskret `served + gap = 288 × 5` tepat (`c8`).
  - **Grid Faktorial `10.240` Skenario & Ensemble CRN `32 × 64` (`S39`–`S64`)**: Eksekusi paralel goroutine worker pool (`27.17 s` pada `4` worker) melintasi `8 × 4 × 4 × 5 × 4 × 4 = 10.240` skenario; `A7` (`6×8 @ 750km`) meraih layanan tertinggi (`55.35%`) namun `448.6` *handover*, `A5` (`3×8 @ 1000km`) meraih `51.32%` & `Jain = 0.9298` dengan separuh satelit, `R2` (*RetentionAboveMask*) memangkas *handover* `13.8%` (`-240.8`, `t = -42.52 SE` di `SN31`), dan `F3` (*GroundStation_3h_Outage*) memperpanjang jeda terburuk `+24.9%`; paritas `1/2/4` worker (`b3127552962c0f56`) & 2× ulang (`e247e6cdce28d685`) identik, menghasilkan **`11.102` berkas** (`10.332` CSV + `768` SVG valid XML maks `9.678 B` + [`atlas_index.html`](../outputs/day010e/atlas_index.html) `0/1.536` tautan rusak + [`results.json`](../outputs/day010e/results.json)) dan [day010e_sim_leo-coverage-atlas-go.md](project-explanations/day010e_sim_leo-coverage-atlas-go.md).

### Diaudit & Dioptimalkan (`day010d`)
- Audit fisika `c11` (`12` kasus `W7 + B2 + R1 + H0` `> 80 °C`) membuktikan konsekuensi sah asumsi pasif tanpa peneduh/ventilasi malam (`max_rel_residual = 1.76e-16`), sehingga `c11` tetap `belum tercapai` disertai analisis mitigasi terpisah `out/s65_c11_mitigation_audit.csv` (`R2` peneduh `61.04 °C`, ventilasi malam `3×` `76.16 °C`).
- Optimasi kopel jarang terurut menaik (`model.rs`), `std::fmt::Write` (`scenario.rs`), & buffer ulang `hash_worker_run` (`main.rs`): median `reported_total_sec` (`WORKERS=4`, `5×` run, mencakup `selftest` + paritas `1/2/4` + `S01`–`S64`) turun **`1.8900 s -> 1.5198 s` (`-19.59%`)**, `S51 -24.27%`, `S41 -24.68%`; seluruh `11.097` berkas ilmiah tetap **100% *byte-identical*** (`SHA256 = 1aeb88c17872f467...`).

## [Hari 010d] — 2026-11-29 · Ketahanan Termal Kampus Sekolah Kampus Arunika (`SchoolHeatAtlas`, Rust Murni 64 Tahap) + Optimasi `day010c`

### Ditambahkan (`day010d`)
- Proyek Rust edition 2021 stdlib murni `projects/rust/day010d_school_heat_atlas_rust/` (kampus sintetis **Kampus Arunika**, `12` ruang pada `3` bangunan selama `672` langkah 15 menit, `0` crate eksternal, `0` peringatan kompiler, total **3.190 baris Rust efektif** di `src/`, **`15/16` kriteria `tercapai`** dengan **`c11` jujur `belum tercapai`** (`12` skenario pasif ekstrem `> 80 °C`), `vacuous_flags = []`, muatan komitmen **`9.30 MiB`** $\le 30\text{ MB}$):
  - **Fondasi Neraca Energi, *Fixture* & Kontrol (`S01`–`S38`)**: Residu neraca energi maks `3.26e-14` (`c1`), peluruhan 1-zona cocok `0.00e0` (`c2`), peniadaan kopel simetris antar-zona `2.11e-10 kJ` (`c3`), kontrol nol gain & suhu seragam `0.00e0` (`c4`), daya HVAC saat listrik padam `0.00e0 W` (`c6`), biaya sintetis `R1..R3` setara `100.0` (`c8`), serta *fixture* Jain/Gini exact (`c9`).
  - **Grid Faktorial `10.240` Skenario & *Trade-off* Kebijakan/Retrofit (`S39`–`S48`)**: Eksekusi paralel `std::thread::scope` (`2.03–2.20 s` pada `4` thread vs `4.12 s` pada `1` thread); **`R2` (*SolarShade_CoolRoof*) menurunkan `occ_dh_over` `33.97%–40.68%`**, sedangkan `R1` tanpa peneduh menaikkan `8.58%–11.41%`; **`H3`/`H2` unggul saat listrik normal (`8.663,8` occ-DH)**, sementara **`H4` (*ShelterRelief_Hubs*) memenangkan `DAY_OUTAGE_P1` (`69.337,8` vs `79.385,7`)** dan pembatasan daya berat `25%` (`70.923,2` vs `130.103,9`).
  - **Ensemble CRN `32 × 64`, `768` SVG & Paritas (`S49`–`S64`)**: `32` trace 672-langkah + `10.240` run CRN berpasangan SplitMix64 (`SN03`/`SN07` `H4 - H2 t = -22.90 / -35.63 SE`), paritas `1/2/4` thread (`0c20ad6ef4640673`) & 2× eksekusi identik (`2d8ed0d50f6cf2e3`), total **`11.102` berkas** (`10.332` CSV + `768` SVG valid XML maks `11.635 B` + [`atlas_index.html`](../outputs/day010d/atlas_index.html) `0/1.536` tautan rusak + [`results.json`](../outputs/day010d/results.json)) dan [day010d_sim_school-heat-atlas-rust.md](project-explanations/day010d_sim_school-heat-atlas-rust.md).

### Dioptimalkan (`day010c`)
- Audit dan percepatan `projects/ruby/day010c_irrigation_atlas_ruby/` (`2.979 -> 3.290` baris efektif, `ruby -w` bersih, `rake selftest 5/5`) tanpa mengubah hasil ilmiah:
  - Menambahkan `PORTFOLIO_FAST`, `CANAL_CAPS_CACHE`, dan solver flat `Engine.simulate_fast12`, tuple ringkas `S42` (`StagesE`), serta penulisan `10.240` CSV paralel `S43` (`IOAudit::RunContext#write_scenario_batch`).
  - **Benchmark `5×` Run (`WORKERS=4`)**: median `reported_total_sec` turun dari **`7.9655 s` (`MAD 0.1640 s`)** menjadi **`6.2683 s` (`MAD 0.1412 s`, `-21.31%`)**, `S42` `3.1506 s -> 2.5871 s` (`-17.89%`), `S51` `1.7332 s -> 1.3639 s` (`-21.31%`), `S43` `1.2127 s -> 0.5119 s` (`-57.79%`); seluruh `11.107` berkas ilmiah murni (CSV skenario, trace, tahap ilmiah, SVG, HTML) tetap **100% *byte-identical***.

## [Hari 010c] — 2026-11-29 · Atlas Irigasi & Stres Air Tanaman Lembah Sagara (`IrrigationAtlas`, Ruby Murni 64 Tahap) + Optimasi `day010b`

### Ditambahkan (`day010c`)
- Proyek Ruby stdlib murni `projects/ruby/day010c_irrigation_atlas_ruby/` (lembah sintetis **Lembah Sagara**, `12 × 10 ha` lahan pada `3` cabang kanal dan `1` waduk selama `120` hari, lolos bersih `ruby -w` di bawah `ruby 4.0.9`, total **2.979 baris Ruby efektif** di `bin/irrigation_atlas` + `16` berkas `lib/irrigation_atlas/*.rb`, **`16/16` kriteria `tercapai`**, `vacuous_flags = []`, muatan komitmen **`7.89 MiB`** $\le 30\text{ MB}$):
  - **Fondasi Neraca Air, Cuaca Setara-Total & 3 *Fixture* Manual (`S01`–`S38`)**: Residu neraca ganda maks `7.59e-15` (`c1`), kontrol nol air `6.06e-15` (`c2`), `3` *fixture* hitung tangan tepat hingga `5.68e-13` (`c3`), utilizasi kanal & kuota `<= 1.000000` (`c4`), kemonotonan kuota & penalti fase kritis `P2/P0 >= 10.00x` (`c6`), kontrol basah stres nol tepat `Y_idx = 1.0` (`c7`), serta *fixture* Jain `[0.250, 1.000]` dan Gini exact (`c9`).
  - **Grid Faktorial `10.240` Skenario & Pemetaan Rezim (`S39`–`S48`)**: Eksekusi paralel `Process.fork` (`7.11 s` dengan `4` pekerja vs `18.86 s` pada `1` pekerja) melintasi `8 × 4 × 4 × 5 × 4 × 4 = 10.240` skenario dengan `0` kelebihan anggaran kuota `<= 5.82e-11 m^3` (`c8`); rata-rata keseluruhan `P3` (`0.807293`) sedikit di atas `P2` (`0.806329`), sedangkan `P2` memimpin produktivitas air (`0.1531`) dan unggul di `W1` kuota ketat `120k–300k m^3`, `P4` tertinggi pada `Jain` (`0.9658`) & `et0 = 1.3x`, serta efek bentuk hujan identik-total mencapai `-0.8768` pada `PairD` (`600 mm`).
  - **Ensemble CRN `40 × 128` & Artefak Visual (`S49`–`S64`)**: `40` jejak temporal 120 hari + `5.120` simulasi CRN berpasangan SplitMix64 (`P1..P4` vs `P0` `min |t| = 57.79 SE`, `POOLED_SCARCE_CRIT` `P3 vs P1 t = +88.87 SE`, `P3 vs P2 t = +13.44 SE`, `c10`); `2×` `WORKERS=4` & `WORKERS=1` identik bit demi bit (`8213c4fd588c6b80`) dan probe `1/2/4` pekerja identik `8b518b8c4f97f139` (`c11`, `c16`); total **`11.112` berkas** (`10.342` CSV + `768` SVG valid XML maks `9.681 B` + [`atlas_index.html`](../outputs/day010c/atlas_index.html) `0/1.544` tautan rusak + [`results.json`](../outputs/day010c/results.json)) serta [day010c_sim_irrigation-atlas-ruby.md](project-explanations/day010c_sim_irrigation-atlas-ruby.md).

### Dioptimalkan (`day010b`)
- Audit dan percepatan `projects/ruby/day010b_urban_flood_atlas_ruby/` (`3.113 -> 3.345` baris efektif, `ruby -w` bersih, `rake selftest 5/5`) tanpa mengubah makna ilmiah maupun hasil:
  - Menambahkan `precompute_routing`, `STATIC_ROUTING_CACHE`, dan solver flat `Network.simulate_fast16` (pengelompokan IEEE-754 identik, berbagi struktur per `(cid, rep)` di `S51`, keluar dini pada *dry tail*), indeks faktorial $O(1)$ pada `StagesG`, generasi + validasi REXML `768` SVG paralel via `Process.fork`, serta cache `@made_dirs` dan jalur CSV polos di `IOAudit`.
  - **Benchmark `5x` Run (`WORKERS=4`)**: median `reported_total_sec` turun dari **`14.4594 s` (`MAD 0.0645 s`)** menjadi **`8.0762 s` (`MAD 0.0612 s`, `-44.15%`)**, *wall-clock* `14.6087 s -> 8.2755 s` (`-43.35%`), tahap dominan `S51` `5.6694 s -> 3.6001 s` (`-36.50%`), `S44` `3.4063 s -> 2.0051 s` (`-41.14%`), SVG `S57`–`S61` `2.9161 s -> 0.6188 s` (`-78.78%`).
  - Seluruh `5.983` berkas keluaran deterministik tetap **100% *byte-identical*** (`SHA256 = 6c2438eb2a8548bfe01f4b20c3ebb41155db3a99b1c9b58068467ba78d37ca16`, `Det-CSV-FNV1a = 906a3717ce6c655f`, `worker_hash = f873534898690334`), dan **`c17` tetap berstatus `belum tercapai`** secara jujur (`shock_G3vsG1 = -0.75%`, `D6_G3vsG1_t = +21.74 SE`, `diff = +9.217,6 m^3`).

## [Hari 010b] — 2026-11-29 · Atlas Genangan Perkotaan Kota Arunika (`UrbanFloodAtlas`, Ruby Murni 64 Tahap)

### Ditambahkan (`day010b`)
- Proyek Ruby stdlib murni `projects/ruby/day010b_urban_flood_atlas_ruby/` (kota sintetis **Kota Arunika**, tanpa gem eksternal, lolos bersih `ruby -w` di bawah `ruby 4.0.9`, total **3.113 baris Ruby efektif** di `bin/urban_flood_atlas` + `16` berkas `lib/urban_flood_atlas/*.rb`, **17/18** kriteria `tercapai`, **1** `belum tercapai` jujur (`c17`), `vacuous_flags = []`):
  - **Fondasi Satuan, Hujan Berpasangan & 4 Topologi DAG (`S01`–`S38`)**: Kontrol hujan nol tepat `0.0` (`c2`), `3` *fixture* hitung tangan DAG kecil cocok tepat `0.00e+00` (`c3`), `4` pasangan hujan setara total (`144, 180, 216, 288 mm`, selisih volume `0.00e+00`, `c4`), kemonotonan hujan `4.606x` (`c5`), kedap `L0..L3` (`c6`), kapasitas hijau (`c7`), batas kapasitas cabang $\le 1.000000$ (`c8`), serta indeks pemerataan Jain/Gini tepat pada *fixture* (`[0.250, 1.000]`, `c11`).
  - **Grid Faktorial `5.120` Skenario & Kebijakan Hijau (`S39`–`S48`)**: Eksekusi paralel `Process.fork` untuk `4 × 8 × 4 × 8 × 5 = 5.120` skenario dengan sisa imbangan volume maks `2.21e-14` (`c1`), anggaran hijau sama `3.20` (`max_err = 4.44e-16`, `c10`), perbedaan puncak hujan karena bentuk hingga `+230.829,2 m^3` (`PairC`), pengurangan genangan oleh `G2` (`UpstreamPriority`) `-34.28%` secara keseluruhan vs keunggulan `G1` (`Uniform`, *win rate* `53.1%`) saat outlet Timur tertutup, serta `87` fenomena *peak-shaving* terdeteksi di grid penuh (`c9`).
  - **Ensemble Ketidakpastian CRN & Temuan Hipotesis `c17` (`S49`–`S56`)**: `32` jejak temporal 288 langkah + `8 × 256 × 4 = 8.192` replikasi CRN SplitMix64 (residu maks `2.99e-14`, efektivitas intervensi `min |t| = 167.57 SE`, `c16`), mematahkan hipotesis `c17` (`G3` vs `G1` di `D6` `+9.217,6 m^3`, `t = +21.74 SE`, dicatat jujur `belum tercapai`).
  - **Atlas Visual, Determinisme & Galeri (`S57`–`S64`)**: `4×` eksekusi skala penuh (`WORKERS=1, 2, 4, 4`) & probe `1/2/4` pekerja identik bit demi bit (`906a3717ce6c655f` / `f873534898690334`, `c13`), Zlib *roundtrip* `0` galat (`c14`), total `5.985` berkas (`5.215` CSV + `768` SVG XML valid $\le 11.691\text{ B}$), [`atlas_index.html`](../outputs/day010b/atlas_index.html) (`1.544` tautan, `0` rusak), [`results.json`](../outputs/day010b/results.json), serta [day010b_sim_urban-flood-atlas-ruby.md](project-explanations/day010b_sim_urban-flood-atlas-ruby.md).

## [Hari 010a] — 2026-11-29 · Atlas Automata Seluler (`ca_atlas`, Ruby Murni 85 Tahap)

### Ditambahkan (`day010a`)
- Proyek Ruby stdlib murni `projects/ruby/day010a_ca_atlas_ruby/` (tanpa gem eksternal, lolos bersih `ruby -w` di bawah `ruby 4.0.9`, total **4.947 baris Ruby** di `bin/ca_atlas` + 19 berkas `lib/ca_atlas/*.rb`, **20/22** kriteria `tercapai`, **2** `sebagian` jujur (`c6`, `c21`), `vacuous_flags = []`):
  - **Fondasi & Struktur Eksak `E8` (`S01`–`S08`)**: SplitMix64 (`20261129`) $\to$ `Random.new`, paritas *bitset* `Integer` (8-term & minimisasi ANF/QM) vs `Array` pada `10.000` kasus acak (`0` selisih, `c22`), kelas simetri $V_4$ Burnside = enumerasi orbit = `88` (`160` refleksi, `136` komplemen, `c1`), matriks transfer de Bruijn $B(2,2)$ & entropi topologis DFA minimal via iterasi pangkat tergeser (`tol=1e-10`), serta himpunan Hedlund/surjektif $\mathbb{Z}$ (`30`) vs injektif $\mathbb{Z}$ (`6`).
  - **Atlas `E1` & Teorema Eksak (`S09`–`S52`)**: `512` SVG (`seed` + `rand`) + `256` CSV metrik ($k=1..8$ entropi blok, Zlib, Derrida, siklus/GoE $N=8$); klasifikasi Wolfram *a priori* cocok `11/12 = 91.7%` terhadap kanonik (`c10`, aturan 90 nilpoten di $W=128$ & aturan 110 dicatat sebagai `HIPOTESIS`); aturan 90 = Pascal mod 2 hingga $t=1023$ (`0` selisih, `c2`); aditivitas $\mathbb{F}_2$ pada `10.000` uji (`c3`); pra-bayangan matriks transfer vs *brute force* 256 aturan $N=4..14$ (`8.384.512` keadaan, `0` selisih, `c5`); fluks lalu lintas aturan 184 `max_err = 3.89e-16` vs aturan 30 `0.118` (`c4`); cakupan $2^N$ & paritas refleksi siklus $N=4..14$ (`0` selisih, `c7`); kolom tengah aturan 30 $T=2^{14}$ (`p = 0.50519 ± 0.00391`, `z = 1.33`, `c8`); penyebaran kerusakan Derrida (`c9`, `gap = 0.577`).
  - **Keluarga `E2`–`E7` (`S53`–`S76`)**: `E2` `64` kode + `64` SVG; `E3` seluruh `2.187` aturan 3-warna (`11/16` bin, `H_hist = 3.237` bit, `c15`) + `400` SVG subset deterministik; `E4` `3.300` aturan berstrata $\lambda$ (Spearman `0.823`, beda tengah-rendah `42.5 SE`, `c11`); `E5` Conway Life *bit-sliced* (`blinker`, `block`, `glider`, R-pentomino `t_pop=1103, pop=116`, Acorn `t_pop=5206, pop=633`, tanpa lilitan, `c12`) + `126` B/S terpilih + `85` B/S acak + peta fase; `E6` semut klasik `RL` jalan raya `P=104, disp=(-2,2), onset=9977` + `254` kata panjang $\le 7$ (`34` jalan raya, `14` siklus, `18` simetris, `188` kacau) + `40/40` reversibel (`c13`); `E7` Fredkin `2.560` uji + Margolus `48` uji (`0` kegagalan, `c14`).
  - **Optimasi, Determinisme & Galeri (`S77`–`S85`)**: Tangga `V0..V4` (`[12.45M, 14.61M, 1.535B, 3.255B, 2.432B, 3.459B]` sel/s, `c21`), *speedup* Life *bit-sliced* `5.6x`, *roundtrip* Zlib tepat `12/12`; paritas `workers=1/2/4` (`41fe71eb3ddebb94`) & `WORKERS=1` vs 2× `WORKERS=4` identik `c13a5b4b4e541ec6` (`c16`); total `1.845` berkas (`1.505` SVG valid XML $\le 26.8\text{ KB}$, `7.59 MB`), galeri statis [`atlas_index.html`](../outputs/day010a/atlas_index.html) (`3.010` tautan, `0` rusak), [`results.json`](../outputs/day010a/results.json), serta [day010a_sim_ca-atlas-ruby.md](project-explanations/day010a_sim_ca-atlas-ruby.md).

## [Hari 009c] — 2026-11-27 · Metode Lattice Boltzmann (D2Q9/D3Q19) di C++20 Murni

### Ditambahkan (`day009c`)
- Proyek C++20 murni `projects/cpp/day009c_lbm_cpp/` (`-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror`, hanya STL + `std::thread`, total **6.367 baris C++** di 12 header + 16 berkas `.cpp`, **18/22** kriteria `tercapai`, **4** `belum tercapai` jujur (`c9`, `c10`, `c11`, `c18`), `vacuous_flags = []`):
  - **Fondasi, Kolisi & Konservasi (`S01`–`S16`)**: `D2Q9`/`D3Q19`/`D3Q27` isotropi orde-4 (`max_err = 2.22e-16`), ortogonalitas MRT $9\times 9$ & $19\times 19$, konservasi periodik $10^4$ langkah (`dm = 6.54e-13, dp = 3.47e-15`, `c1`); viskositas gelombang geser keempat operator cocok hingga `0.347%` (`<= 0.5%`, `c2`); peta stabilitas 25 titik (`BGK=22, TRT=15, MRT=25`, `c12`); invariansi Galileo teramati merosot bersama angin (`BGK = 6.69%`, `TRT = 6.78%`, `ratio = 0.986`, `c9` `belum tercapai`).
  - **Validasi Analitik & Benchmark 2D/3D (`S17`–`S46`)**: Taylor–Green 2D orde difusif `2.0107 ± 0.1022` & $0$ pelanggaran kemonotonan (`c3`), skala kompresibilitas `Ma^p` dengan `p = 1.8004 ± 0.0221` (`c8`), Poiseuille TRT $\Lambda=3/16$ (`L2 = 1.91e-11`, `BGK_var = 1.54e8x`, `c4`), Couette (`1.32e-13`, `c5`), saluran Zou–He (`1.15%`, `c6`), laju bunyi $c_s$ (`0.020%`, `c7`); *cavity* `Re=100` pusat `(0.6165, 0.7367)` berjarak `0.0024` dari Ghia namun residu berhenti di `2.04e-6` (`c10` `belum tercapai`); silinder `Re=100` `St = 0.1938` sementara `Re=20` *blockage* `10%` memberi `Cd = 2.671` & `Lr/D = 1.349` (`c11` `belum tercapai`); 3D `D3Q19` gelombang geser (`0.293%`) & saluran persegi vs deret Fourier (`0.0209%`, `c13`).
  - **Skema `AA-Pattern`, Paralelisme, Optimasi & Keluaran (`S47`–`S65`)**: Paritas bit-identik `Push = Pull = AA` (2D & 3D), `AoS = SoA = Tile` (`c14`), serta `threads 1/2/4/8` (`c31b194e69b752bb`, `c15`); tangga optimasi `V0`–`V6` (`[34.89, 33.86, 82.24, 14.82, 105.77, 210.34, 277.42]` MLUPS, `copy_bw = 134.02 GB/s`, `c17`); skala sel $N \ge 256^2$ `slope = 0.815 ± 0.237` akibat konflik *stride* $N=512$ (`c18` `belum tercapai`); kompresi *delta+RLE lossless* hingga `80.91×`; 2× eksekusi penuh identik `5562910a5be3645a` (`c16`); total `107` CSV (`76.4 KB`) + `48` SVG valid XML `outputs/figures/day009c_*.svg` + `outputs/day009c/results.json` (`156` berkas, `c19`), dan [day009c_sim_lattice-boltzmann-cpp.md](project-explanations/day009c_sim_lattice-boltzmann-cpp.md).

## [README & Skrip] — 2026-11-27 · Nomor Sesi Berurutan & Baseline Fleksibel

### Diubah
- **`scripts/update_readme.py` & `README.md`**: mengganti kolom `Topik No` menjadi `No. Sesi` berurutan (`001`, `002`, ...) dengan `BASELINE_TOTAL = 100` yang fleksibel serta penghitungan jenis otomatis via `collections.Counter`; menghapus label `bonus` dari keluaran tabel sambil tetap menerima nilai lama pada `meta.json`; menambahkan bagian **"🎯 Tentang nama 100QB dan target"** serta memperbarui kalimat pembuka dan lencana `baseline-100 sesi`.

## [Hari 009b] — 2026-11-27 · Genetika Populasi (Ruby Murni, 65 Tahap)

### Ditambahkan (`day009b`)
- Proyek Ruby stdlib murni `projects/ruby/day009b_popgen_ruby/` (tanpa gem eksternal, lolos bersih `ruby -w` di bawah `ruby 4.0.9`, total **5.156 baris Ruby** di `bin/popgen` + 24 berkas `lib/popgen/*.rb`, **20/23** kriteria `tercapai`, **3** `belum tercapai` jujur (`c8`, `c9`, `c14`), `vacuous_flags = []`):
  - **Sampler Eksak & Rantai Markov `Rational` (`S01`–`S10`)**: SplitMix64 → `Random.new(seed)` deterministik; Binomial dua cabang (inversi $np<10$ + BTPE Kachitvichyanukul–Schmeiser 1988 $np\ge 10$) tervalidasi di 12 pasangan $(n,p)$ (`min chi2 p = 0.0803`, `c18`), Multinomial/Poisson Knuth+PTRS/Eksponensial; matriks transisi WF `Rational` vs `Float` cocok hingga `1.776e-13` (`c1`).
  - **Dinamika Forward WF, Moran & Seleksi (`S11`–`S30`)**: Peluruhan heterozigositas $N \in \{50, 200\}$ (`max z = 1.55`, `c4`); fiksasi netral (`max z = 1.19`, `c2`), waktu fiksasi vs rantai (`max z = 1.38`) & difusi (`8.87%`, `c5`); proses Moran tertutup `1.11e-15`, arah $r>1/r<1$ (`>= 35.4 SE`), kontrol `r=1` (`c3`); seleksi $N=2000$ (`max z = 2.74`, `c11`); stasioner $N=20$ mutasi+seleksi (`TV = 0.01426 <= 0.02932`, `c16`).
  - **Koalesen Kingman, Pulau, Sapuan, LD, ARG-Lite & Inbreeding (`S31`–`S65`)**: $T_{\text{MRCA}}, L, S, \mathrm{Var}(S)$ untuk $n \in \{5,20,100\}$ (`max z = 1.95`, `c6`); SFS Wald $\chi^2$ `p = 0.2875` (`c7`); Tajima's $D$ (`mean_D = -0.1064`, `Var(D) = 0.7949`, `c8` `belum tercapai`); partisi Ewens $n=6$ `p = 0.8164` & $\mathbb{E}[K_n]$ (`max z = 2.11`), namun $\mathbb{E}[H]$ pada $\theta=0.5$ `42.87%` (`c9` `belum tercapai`); model pulau $F_{ST}$ (`min step = 12.4 SE`, kontrol $M=80$ `-0.0001`, `c10`); sapuan selektif (`43.9 SE`, pemulihan `>= 7.9 SE`, `c12`); peluruhan LD & $\sigma_d^2$ vs Ohta–Kimura (`20.11% <= 25%`, `c13`); ARG-lite marginal `max z = 1.49` & ekor $\rho=8 \to 32$ `2.7 SE` (`c14` `belum tercapai`); HWE (`min p = 0.2014`) & *selfing* (`z = 0.45`, `c15`).
  - **Determinisme & Optimasi (`S62`–`S65`)**: 2× `rake run` identik `711328ecfbfdb734` dan `workers = 1, 2, 4` identik bit demi bit `8e12879dfcfa8dc0` (`c17`); tangga optimasi `V0..V4` (`[1.50, 0.05, 0.87, 2.09, 0.87, 2.07, 2.50]` ms, `c23`), kompresi delta+RLE *lossless* hingga `7.50x`, `109` CSV + `45` SVG valid XML `outputs/figures/day009b_*.svg` + `outputs/day009b/results.json` (`155` berkas), serta [day009b_sim_popgen-ruby.md](project-explanations/day009b_sim_popgen-ruby.md).

## [Hari 009a] — 2026-11-27 · Dinamika Molekuler Fluida Lennard-Jones (C11, 60 Tahap)

### Ditambahkan (`day009a`)
- Proyek C11 murni `projects/c/day009a_md_lj_c/` (`-std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off -fno-fast-math`, hanya `libc` + `libm` + `pthread`, total **8.818 baris C** modular di 13 header `include/*.h` + 21 berkas `src/*.c`, **22/23** kriteria `tercapai`, **1** `belum tercapai` (`c8` sebagai temuan ilmiah jujur), `vacuous_flags = []`):
  - **Fondasi, 5 Potensial & Daftar Tetangga (`S01`–`S18`)**: LJ-shift, LJ+tail, WCA, Morse, dan Yukawa cocok terhadap beda hingga $-dU/dr$ hingga `3.245e-10` (`c2`); kesetaraan gaya brute = cell = Verlet = SoA = threaded = cell-sorted hingga `1.869e-15` (`c1`); skala waktu $N \ge 500$ memberi slope brute `1.801 ± 0.019`, cell `0.973 ± 0.180`, Verlet `1.000 ± 0.011` (`c17`); tangga optimasi `V0`–`V5` (`[1142, 956, 264, 296, 165, 213] µs`, `c18`); `0` luapan daftar dan `0` bangun-ulang Verlet terlambat (`c23`).
  - **Integrator Simplektik & Termostat (`S19`–`S34`)**: reversibilitas Velocity Verlet `6.072e-14` (`c4`), orde $\Delta t$ `1.8708 ± 0.0246` vs Euler `106.740x` lebih buruk (`c5`), kekekalan momentum `6.354e-13` setelah $10^5$ langkah NVE (`c3`); ekuipartisi `max z = 2.33` (`c6`), KS Maxwell `min p = 0.0941` (`c7`); `Var(K)` NVE (`40.9 SE`) dan Berendsen (`99.6 SE`) jauh di bawah kanonik sementara Nosé–Hoover rantai-1 terukur `0.590 ± 0.047` (`c8` `belum tercapai`, temuan non-ergodisitas $M=1$).
  - **Termodinamika, Transport & Pelelehan (`S35`–`S60`)**: isoterm $T=1.5$ monoton naik (`min_step_z = 9.21 SE`) & $T=2.0$ tanpa loop vdW (`c15`); densitas rendah cocok dengan Mayer $B_2(T)\rho$ dalam `0.92 SE` (`c9`); jalur energi $g(r)$ cocok `0.043%` (`c10`); difusi Einstein vs Green–Kubo selisih `1.90%` dan $D(\rho)$ turun monoton (`min_step_z = 22.74 SE`, `c11`); $g(r)$ cair `|g(tail)-1| = 0.0165`, `g(r<0.8)=0` (`c12`); viskositas geser titik tripel $\eta = 3.2379 \pm 0.2997$ (`c13`); pelelehan fcc $Q_6$: `0.5086 → 0.0526` (`256.1 SE`) vs padat dingin `0.5301` (`c14`); determinisme 2× `make run` identik `c94cdec2512e7713` dan 1/2/4/8 thread identik bitwise `ea58c86a4fb8e20f` (`c16`); kompresi delta+RLE *lossless* hingga `7.60x`.
  - **Output**: `117` CSV ringkas (`205 KB`) + `49` SVG tulis tangan valid XML `outputs/figures/day009a_*.svg` + `outputs/day009a/results.json` (`167` berkas total, `c19`), dan [day009a_sim_md-lj-c.md](project-explanations/day009a_sim_md-lj-c.md).

## [Hari 008j] — 2026-11-26 · Diagonalisasi Eksak Rantai Spin-½ Heisenberg/XXZ (Rust ≤ 499 Baris): Lanczos, Keterikatan & Penskalaan CFT

### Ditambahkan (`day008j`)
- Proyek Rust 2021 murni `projects/rust/day008j_heisenberg_ed_rust/` tanpa *crate* eksternal dengan total **494 baris** pasca-`cargo fmt` (`Cargo.toml`: 7, `src/main.rs`: 487; $\le 499$ baris, **12/13** kriteria `tercapai` dan `c7_marshall` + sub-cek `sum_r` bertanda `belum dijalankan` per aturan pangkas batas baris, `vacuous_flags = []`):
  - **Lanczos *On-the-Fly* & Validasi Silang**: konvergensi hingga $N=24$ ($\dim S^z=0 = 2\,704\,156$) dalam maksimal `92` iterasi; selisih maksimum terhadap diagonalisasi Jacobi dense untuk semua $N \le 12, \Delta \in \{0,0.5,1,2\}$ sebesar `4.09e-14` (`c1`); selisih terhadap solusi eksak fermion bebas Jordan–Wigner ($\Delta=0, N=4..24$) sebesar `7.99e-15` (`c2`).
  - **Identitas & CFT**: $|\langle S_{\text{tot}}^2 \rangle| \le 4.47\times 10^{-11}$, selisih $\langle S_0\cdot S_1\rangle - E_0/N \le 7.25\times 10^{-12}$, dan kemonotonan $E_0(\Delta)$ terjaga di seluruh $N$ (`c3`); fit OLS $E_0/N = e_\infty + c_2/N^2$ ($N=10..24, \Delta=1$) memberi $e_\infty = -0.443112 \pm 0.000007$ dan $c_2 = -0.8420 \pm 0.0013$ (`c4`), sementara celah singlet–triplet meluruh dengan kemiringan log–log `-0.9576 ± 0.0012` pada $\Delta=1$ vs tercelah `0.6100` pada $\Delta=2, N=20$ (`c5`).
  - **Entropi Keterikatan & Tolok Ukur**: dekomposisi Schmidt per blok $S^z_A$ pada $N=20, \Delta=1$ menghasilkan kemiringan Calabrese–Cardy `0.3533 ± 0.0030` (galat jejak $\sum\lambda_i - 1 \le 1.32\times 10^{-13}$, `c6`); kecepatan `871.69 ± 2.32` iter/s (`11.22M` state/detik di $N=16$, `c12`); estimasi puncak memori `1908.4 MiB` (`c13`).
  - **Output**: 5 CSV di `out/` + 6 SVG tulis tangan `outputs/figures/day008j_*.svg` + `outputs/day008j/results.json` (identik 0-byte antar dua eksekusi `make run`, `csv_fnv1a = b21b281060c3f526`), dan [day008j_sim_heisenberg-ed-rust.md](project-explanations/day008j_sim_heisenberg-ed-rust.md).

## [Hari 008i] — 2026-11-26 · Tumpukan Pasir Abelian (Sandpile C11 ≤ 999 Baris): Grup Sandpile, Elemen Identitas Fraktal & SOC

### Ditambahkan (`day008i`)
- Proyek C11 murni `projects/c/day008i_sandpile_c/` dengan total **903 baris** (`Makefile + src/*.c + src/*.h ≤ 999` baris, tanpa pustaka luar selain `libc` + `libm`, **12/12** kriteria `c1`–`c12` `tercapai`, `vacuous_flags = []`):
  - **Sifat Abelian & Aljabar Grup Sandpile**: `0` selisih hash FNV-1a atas tinggi, odometer, dan *sink* pada `600 × 100` urutan runtuh acak + gelombang sinkron (`c1`); determinan Bareiss `__int128` cocok persis dengan enumerasi pembakaran Dhar pada $n=2$ (`192`) dan $n=3$ (`100 352`), menghitung eksak $|G_4| = 557\,568\,000$, $|G_5| = 32\,565\,539\,635\,200$, $|G_6| = 19\,872\,369\,301\,840\,986\,112$, serta mendeteksi batas aman `__int128` di `n=6` (`n=7` luapan, `c2`); elemen identitas fraktal $e = s(2c_{\max} - s(2c_{\max}))$ lolos tes rekuren, simetri $D_4$, $s(e+e)=e$, $s(e+r)=r$ (`200/200` pada $n=24$ dan `100 352/100 352` pada $n=3$), dan orde elemen membagi $|G|$ (`15/15`, `c3`).
  - **Geometri Fraktal, SOC & Distribusi Tinggi**: kemiringan jari-jari tumpukan pusat $R(N)$ untuk $N=10^3..10^6$ sebesar `0.493878 ± 0.000505` (`c5`, kekekalan massa `max_abs_diff = 0`, `c4`); eksponen longsoran $2\cdot 10^6$ kejadian $\tau_s(128) = 1.0840 \pm 0.0045$ (`L=64`: `1.0663 ± 0.0075`, rasio ekor $s\ge 4096$ sebesar `7.07x`, `c6`); tinggi rata-rata kuartal-tengah `2.124406 ± 0.000167` vs `2.125` dan `P(0..3)` cocok dengan literatur Priezzhev dalam `max|dP| = 0.000368` (`c7`); kecepatan `114.31M ± 0.57M` runtuhan/detik (`c12`).
  - **Output**: `8` CSV ringkas (`64 KB`), `6` SVG tulis tangan `outputs/figures/day008i_*.svg`, `outputs/day008i/results.json` (identik 0-byte antar dua run, `c8`), dan [day008i_sim_sandpile-c.md](project-explanations/day008i_sim_sandpile-c.md).

## [Hari 008h] — 2026-11-26 · Jaringan Antrean Terminal Bandara Berbasis Agen & Validasi DTMC Eksak Lintas 8 Bahasa (48 Tahap)

### Ditambahkan (`day008h`)
- Proyek oktalingual `projects/c/day008h_airport_queue_octalingual/` dan notebook `days/day008h_sim_airport-queue-octalingual.ipynb` dengan **48 tahap (`s01`–`s48`)** dan **101 berkas keluaran identik per bahasa** (**17/22** kriteria `tercapai`, `1` `sebagian` `c15`, `4` `belum tercapai` `c9`/`c11`/`c12`/`c13` sebagai temuan jujur, `vacuous_flags = []`):
  - **Paritas Bit-Identik & Konservasi**: `0` selisih byte di 8 bahasa pada `S01`, `S05`, `S06`, dan `S40` (`3` hari = `25 920` slot); `0` pelanggaran invarian (`S15`, `little_diff = 0`); *independent queue replay* (`S41`) cocok eksak (`max_diff = 0`).
  - **Validasi DTMC Eksak & Kalibrasi (`C`, `365d`)**: `S09` `rel_err_L = 1.74e-11`; `S10` `9/9` dalam 3 SE; `S11` `4/4` dalam 3 SE di 8/8 bahasa; stasiun terpadat `SECURITY` (`util = 0.6284`, `loss_frac = 0.1133`).
  - **Kecepatan (`slot-pax/detik` median)**: C++20 `61.27M`, C11 `58.49M`, Rust `57.71M`, Go `50.61M`, TS (`node --experimental-strip-types`) `3.42M`, ipynb `566.9k`, Python `542.1k`, Ruby `331.2k`.
  - **Output**: `96` SVG bahasa + `8` pasang grafik gabungan PNG+SVG `outputs/figures/day008h_*.{png,svg}`, `outputs/day008h/results.json`, dan [day008h_sim_airport-queue-octalingual.md](project-explanations/day008h_sim_airport-queue-octalingual.md).

## [Hari 008g] — 2026-11-26 · Simulasi Epidemi Berbasis Agen SEIR Berlapis Lintas 8 Bahasa (39 Tahap)

### Ditambahkan (`day008g`)
- Proyek oktalingual `projects/c/day008g_epidemic_abm_octalingual/` dan notebook `days/day008g_sim_epidemic-abm-octalingual.ipynb` dengan **39 tahap (`s01`–`s39`)** dan **72 berkas keluaran identik per bahasa** (**14/18** kriteria `tercapai`, `1` `sebagian` `c12`, `3` `belum tercapai` `c6`/`c9`/`c11` sebagai temuan jujur, `vacuous_flags = []`):
  - **Paritas Bit-Identik & Konservasi**: `0` selisih byte di 8 bahasa pada `S01`, `S05`, `S06`, dan `S34` (`N=2000, 60d`); `0` pelanggaran invarian (`S12`); *in-process replay* (`S33`) dan *independent count replay* (`S37`) cocok eksak (`max_diff = 0`).
  - **Baseline & Efek Intervensi (`N=100000, 180d`)**: $R_{0,\text{ana}} = 1.7839$, serangan akhir tanpa intervensi `0.6820` vs dengan intervensi `0.0056` ($z = 453.5\text{ SE}$); puncak RS turun dari `250/250` (`396` penolakan) menjadi `7/250` (`0` penolakan).
  - **Kecepatan (`person-days/detik` median)**: C++20 `217.0M`, C11 `211.6M`, Rust `206.8M`, Go `163.1M`, TS (`node --experimental-strip-types`) `23.1M`, ipynb `3.36M`, Python `3.20M`, Ruby `2.03M`.
  - **Output**: `80` SVG per bahasa + `6` pasang grafik gabungan PNG+SVG `outputs/figures/day008g_*.{png,svg}`, `outputs/day008g/results.json`, dan [day008g_sim_epidemic-abm-octalingual.md](project-explanations/day008g_sim_epidemic-abm-octalingual.md).

## [Hari 008f] — 2026-11-26 · Jaringan Rantai Pasok 3 Pabrik/4 Gudang/10 Toko Lintas 8 Bahasa (40 Tahap)

### Diperbaiki (`day008f` — Bagian A Anti-Hampa)
- Mengkalibrasi ulang `projects/c/day008f_supply_chain_octalingual/` di seluruh 8 bahasa (`fill_rate = 0,920166`, `bo_event_frac = 0,073244`, `carrier_util = 0,848972` di `s09_calibration.csv`; store *fill rate* `0,868–0,883` di `s22_service.csv`), mengganti seluruh statistik konstan di `s21`/`s25`/`s31` dengan hitungan nyata dari data, menambahkan detektor `vacuous_flags` dan uji `>= 3 SE` di `compare.py`, serta mengeksekusi ulang seluruh 8 bahasa (paritas bit-identik 0 selisih, `vacuous_flags = []`).

### Diperbaiki (Bagian A — `day008e`)
- Menyelaraskan `outputs/day008e/results.json` dengan konvensi `day008d` (`run_completed_without_errors` terpisah dari `criteria`, tiap kriteria `{status, measured, threshold}`, info lingkungan/toolchain lengkap) serta melacak `rust/Cargo.lock` pada `day008d` dan `day008e` (`d053c0f`).

### Ditambahkan (Bagian C — `day008f`)
- Proyek oktalingual `projects/c/day008f_supply_chain_octalingual/` dan notebook `days/day008f_sim_supply-chain-octalingual.ipynb` dengan **40 tahap (`s01`–`s40`)** dan **103 berkas keluaran identik per bahasa** (**14/16** `tercapai`, `1` `sebagian` cabang langka `c5`, `1` `belum tercapai` saturasi kurir `c10` pada `S=1200`):
  - **Paritas Bit-Identik & Konservasi**: `0` selisih byte di 8 bahasa pada `S01`, `S04`, `S05`, `S06`, dan `S34`; `0` pelanggaran invarian (`S11`); *in-process replay* (`S33`) dan *ledger replay* (`S38`) cocok eksak (`0` selisih).
  - **Kecepatan (`ns/event` median $\pm$ MAD)**: Rust `62,80`, C11 `98,50`, C++20 `104,94`, Go `128,96`, TS `1424,23`, ipynb `6596,50`, Python `6749,13`, Ruby `15048,00`.
  - **Output**: `80` SVG per bahasa + `6` pasang grafik gabungan PNG+SVG `outputs/figures/day008f_*.{png,svg}`, `outputs/day008f/results.json`, dan [day008f_sim_supply-chain-octalingual.md](project-explanations/day008f_sim_supply-chain-octalingual.md).

## [Hari 008e] — 2026-11-26 · Solver Poisson 2D Lintas 8 Bahasa (19 Tahap Identik: C, C++, Rust, Go, Ruby, Python, TS, ipynb)

### Ditambahkan (`day008e`)
- Proyek oktalingual `projects/c/day008e_poisson_solvers_octalingual/` dan notebook `days/day008e_sim_poisson-solvers-octalingual.ipynb` dengan 19 tahap (`s01`–`s19`) yang identik di **8 bahasa** (**11/12** kriteria `c1`–`c12` `tercapai`, `c6` `sebagian` pada `pcg_ssor` $\omega=1$):
  - **Paritas Bit-Identik & Anchor Analitik**: `0` selisih pada `s01` dan `s17` di seluruh 8 bahasa (`8/8`); galat nilai eigen maks `3,165e-13`; orde diskritisasi `2,001445`; $\rho_{\text{emp}}$ Jacobi (`0,9951847`) dan GS (`0,9903927`) pada $N=31$ cocok hingga `< 4e-8` relatif; faktor kontraksi MG V(2,1) `0,07011662` ($N=63$) dan rasio FMG `0,473908`.
  - **Kecepatan (`ns/unknown-iter` median, `rbgs` / `mg` pada `N=63`)**: C++ `0,856 / 5,156`, C `0,954 / 5,493`, Rust `1,412 / 8,723`, Go `1,848 / 13,464`, TS (`node --experimental-strip-types`) `5,718 / 31,756`, ipynb `124,15 / 807,52`, Python `125,10 / 811,68`, Ruby `232,15 / 1299,91`.
  - **Output**: `24` SVG per bahasa + `4` pasang grafik gabungan PNG+SVG `outputs/figures/day008e_*.{png,svg}`, `outputs/day008e/results.json`, dan [day008e_sim_poisson-solvers-octalingual.md](project-explanations/day008e_sim_poisson-solvers-octalingual.md).

## [Hari 008d] — 2026-11-26 · Jalan Acak Kisi Pólya Lintas 8 Bahasa (12 Tahap Identik: C, C++, Rust, Go, Ruby, Python, TS, ipynb)

### Ditambahkan (`day008d`)
- Proyek oktalingual `projects/c/day008d_lattice_walks_octalingual/` dan notebook `days/day008d_sim_lattice-walks-octalingual.ipynb` dengan 12 tahap (`s01`–`s12`) yang identik di **8 bahasa** (**10/10** kriteria `c1`–`c10` `tercapai`):
  - **Paritas Bit-Identik & Anchor Eksak**: `0` selisih pada `s01` dan `s02` di seluruh 8 bahasa; `39/39` MSD, `12/12` peluang kembali, dan `6/6` Gambler's Ruin berada dalam $\le 4\text{ SE}$ di setiap bahasa; renewal eksak $F_3(10^4) = 0{,}337668$ (`0,00287` dari konstanta Watson `0,340537`).
  - **Kecepatan (`ns/langkah` median, `d=2`)**: Rust `1,683`, C++ `1,715`, C `1,719`, Go `23,696`, TS (`node --experimental-strip-types`) `34,213`, ipynb `565,98`, Python `570,43`, Ruby `956,90`.
  - **Output**: `24` SVG per bahasa + `3` pasang grafik gabungan PNG+SVG `outputs/figures/day008d_*.{png,svg}`, `outputs/day008d/results.json`, dan [day008d_sim_lattice-walks-octalingual.md](project-explanations/day008d_sim_lattice-walks-octalingual.md).

## [Hari 008c] — 2026-11-26 · Model Vicsek (Aktif-Materi) di C++20 dengan Cell List O(N) vs Brute Force O(N^2)

### Diperbaiki (Bagian A — `day008a`)
- Menghapus path absolut pada sel keluaran `days/day008a_sim_ising-trilingual.ipynb` menjadi path relatif `outputs/figures` (`35f7a2c`).

### Ditambahkan (Bagian C — `day008c`)
- Proyek C++20 murni `projects/cpp/day008c_vicsek_cpp/` (`427` baris sumber di `src/`, `5/5` tes unit lulus, paralel `std::thread`):
  - **Paritas & Skala**: Cell list cocok bit-identik (`0` selisih) dengan brute force pada `N=1000, 500 langkah` (`c1`), dan lebih cepat `108×` pada `N=16000` dengan kemiringan log–log `1,0745` vs `2,0518` (`c5`, `c6`).
  - **Kurva $\phi(\eta)$ & Temuan Jujur**: Turun monoton (`c4`), titik tengah $\phi=0{,}5$ bergeser `2,887 -> 2,611 -> 2,281` untuk `L=16,32,64`; `c3` berstatus `belum tercapai` karena $L=64$ pada $\eta=0$ hanya mencapai $\phi=0{,}7471$ dalam 2000 langkah termalisasi.
  - **Output**: 4 SVG mandiri `outputs/figures/day008c_*.svg`, `outputs/day008c/results.json`, dan [day008c_sim_vicsek-cpp.md](project-explanations/day008c_sim_vicsek-cpp.md).

## [Hari 008b] — 2026-11-26 · Simulasi Wa-Tor (Ikan vs Hiu) di C++20, Fit Lotka–Volterra RK4 & Efek Ukuran Hingga

### Ditambahkan (`day008b`)
- Proyek C++20 murni `projects/cpp/day008b_wator_cpp/` (`438` baris sumber di `src/`, `4/4` tes unit lulus, paralel `std::thread` untuk 40 replika):
  - **Wa-Tor 200×200 (5000 langkah)**: Pembaruan 2-fase acak Fisher–Yates dengan invarian lulus tiap langkah (`c1`), determinisme bit-identik (`c2`), osilasi periode `99` langkah (`acf = 0,6902`, `c3`), serta fit OLS ke model kontinu Lotka–Volterra RK4 berperiode `88,46` (`rasio = 1,119 <= 2,0`, `c4`).
  - **Efek Ukuran Hingga & SVG Mandiri**: Proporsi kepunahan (40 replika, Wilson 95%) turun dari `1,00` ($W=20, 40$) menjadi `0,65` ($W=80$) dan `0,10` ($W=160$, `c5`), disertai 4 berkas SVG mandiri `outputs/figures/day008b_*.svg` (`c6`), `outputs/day008b/results.json`, dan [day008b_sim_wator-cpp.md](project-explanations/day008b_sim_wator-cpp.md).

## [Hari 008a] — 2026-11-26 · Model Ising 2D Lintas Tiga Bahasa (C11, C++20, Python): Metropolis, Wolff, Swendsen–Wang, FSS & Paritas Bit-Identik

### Diperbaiki (Bagian A — `day006e`)
- Menambahkan eksperimen tindak lanjut SBC `target_accept = 0.95` pada `days/day006e_sim_bayesian-sv-nuts.ipynb` dan mengeksekusi ulang bersih dua kali (`533,2 s <= 600 s`, `SHA-256` identik `f6033b51f2b4dbb8...`): replikasi berdivergensi turun dari `139/200` ke `76/200`, p-nilai $\chi^2_{19}$ menjadi `mu = 0,6838`, `phi = 0,1047`, `sigma_eta = 0,2943` (subset tanpa divergensi `n=124` `mu p=0,2624` dilabeli bias seleksi `HIPOTESIS`, bukan koreksi), serta memisahkan `FAKTA` vs `HIPOTESIS` pada [day006e_sim_bayesian-sv-nuts.md](project-explanations/day006e_sim_bayesian-sv-nuts.md).

### Ditambahkan (Bagian C — `day008a`)
- Proyek tiga bahasa `projects/c/day008a_ising_trilingual/` (`SPEC.md`, `c/`, `cpp/`) dan notebook `days/day008a_sim_ising-trilingual.ipynb` (`14/14` kriteria `c1`–`c14` `tercapai`):
  - **Paritas Bit-Identik & RNG Lintas Bahasa**: `SplitMix64` + `xoshiro256++` + `FNV-1a` menghasilkan `0` selisih pada 3000 langkah dan hash akhir identik di C, C++, dan Python untuk Metropolis (`7458071e0380ee91`), Wolff (`52911df0a1ba8509`), dan Swendsen–Wang (`50d1e256b6df3e61`).
  - **Anchor Eksak & Paralelisme**: Enumerasi $L=4, 5$ cocok hingga `2,92e-16`; hasil `1, 2, 4, 8` *thread* (`pthread` / `std::thread`) identik bit-demi-bit; Onsager (AGM) pada $T \in \{2{,}0, 2{,}6, 3{,}2\}$ dan Yang pada $T < T_c$ semuanya dalam $\le 1\text{ SE}$.
  - **Finite-Size Scaling & Kecepatan**: Perpotongan Binder $U_4$ dalam $\le 0{,}0047$ dari $T_c = 2{,}269185$, $\hat{\gamma}/\hat{\nu} = 1{,}7682 \pm 0{,}0061$, $\hat{\beta}/\hat{\nu} = 0{,}1122 \pm 0{,}0030$, $\hat{z}_{\text{Metropolis}} = 1{,}8625$, $\hat{z}_{\text{Wolff}} = 0{,}4118$, $\hat{z}_{\text{SW}} = 0{,}1998$; kecepatan C/C++/Python terukur median $\pm$ MAD (7 ulang).
- Output `outputs/day008a/results.json`, 8 pasang grafik PNG+SVG `outputs/figures/day008a_*.{png,svg}`, `projects/c/day008a_ising_trilingual/README.md`, dan [day008a_sim_ising-trilingual.md](project-explanations/day008a_sim_ising-trilingual.md).

## [Hari 007a] — 2026-11-25 · Kekacauan Deterministik: Eksponen Lyapunov Peta Logistik & Lorenz, Konstanta Feigenbaum & Dimensi Kaplan–Yorke (C++20, Bonus 10 Menit)

### Ditambahkan (`day007a`)
- Proyek C++20 murni `projects/cpp/day007a_chaos_lyapunov_cpp/` (nol pustaka eksternal, `-O3 -std=c++20 -Wall -Wextra -Werror -fno-fast-math -ffp-contract=off`, `4/4` tes unit lulus):
  - **Peta Logistik & Feigenbaum**: Sapuan $\lambda(r)$ pada `1600` titik $r \in [2{,}5, 4{,}0]$ (`200.000` iterasi pasca-transien), pencarian akar Newton siklus superstabil $n = 1\dots 8$ menghasilkan $\delta_8 = 4{,}669191$ dan $r_\infty = 3{,}5699457$ (`c2 = tercapai`), serta dokumentasi jujur perangkap titik tetap $x = 0$ ($\ln 4 = 1{,}386294$) pada orbit *binary64* $10^7$ iterasi di $r = 4$ ($\hat{\lambda}(4) = 1{,}004447$, `c1 = belum tercapai` sebagai temuan artefak *floating-point*).
  - **Spektrum Lyapunov Lorenz & Dimensi Kaplan–Yorke**: Integrasi RK4 persamaan variasional 12-komponen + ortonormalisasi Gram–Schmidt Benettin ($T = 2000, \Delta t = 0{,}005$) menghasilkan $(\lambda_1, \lambda_2, \lambda_3) = (0{,}90968, -0{,}00083, -14{,}57551)$, jumlah kontraksi Liouville $\sum \lambda_i = -13{,}666660$ (`err = 6,2e-6` terhadap $-41/3$, `c3 = tercapai`, `c4 = tercapai`), dimensi Kaplan–Yorke $D_{\mathrm{KY}} = 2{,}06235$ (`c5 = tercapai`), dan pertumbuhan pemisahan $\delta_0 = 10^{-9}$ berkemiringan `0,9359`.
- Output `outputs/day007a/results.json`, CSV ringkasan, 4 berkas SVG mandiri `outputs/figures/day007a_*.svg` (+ PNG bifurkasi), `projects/cpp/day007a_chaos_lyapunov_cpp/README.md`, dan [day007a_sim_chaos-lyapunov-cpp.md](project-explanations/day007a_sim_chaos-lyapunov-cpp.md).

## [Hari 006e] — 2026-11-24 · HMC/NUTS dari Nol untuk Volatilitas Stokastik Bayesian, Kontras Funnel & Kalibrasi SBC (Notebook Python, Bonus)

### Ditambahkan (`day006e`)
- Notebook tereksekusi penuh `days/day006e_sim_bayesian-sv-nuts.ipynb` (NumPy + SciPy murni tanpa pustaka MCMC eksternal; diverifikasi berjalan bersih dua kali berturut-turut dari nol dalam `295,5 s` dan `318,2 s` dengan sidik jari numerik `SHA-256` identik persis):
  - **Model SV Non-Terpusat, Gradien Adjoin Resolven & Multinomial NUTS**: Transformasi tanpa batas + log-Jacobian eksak, *backpropagation* manual lewat operator adjoin resolven AR(1) (`8,88×` lebih cepat via `lfilter` vs loop Python; galat FD `9,58e-9`), integrator *leapfrog* simplektik (`4,44e-16` reversibilitas, kemiringan energi `1,9985`), *dual averaging* + matriks massa diagonal berjendela ala Stan, dan Multinomial NUTS dengan kriteria *generalized U-turn* serta pencabangan progresif terbias (`1819,6 ESS/s` pada Gaussian 50-D).
  - **Diagnostik *Neal's Funnel*, SBC 200 Replikasi & Aplikasi Rezim**: Pada SV sintetis $T = 1000$, parameterisasi non-terpusat mencapai `split-Rhat <= 1,0040`, `ESS bulk >= 1047,8`, liputan jalur $h_t$ 90% sebesar `90,5%`, dan lonjakan efisiensi `136,8×` pada $\sigma_\eta$ atas parameterisasi terpusat (`c4 = sebagian` jujur karena `15/4000` divergensi di ekor $\phi \to 1$); pada `200` replikasi SBC ($T=250, L=99$), seluruh kurva ECDF-diff berada di dalam pita simultan 99% (`<= 0,055 < 0,110`; $\chi^2_{19}$ lulus pada $\phi$ `p=0,6169` dan $\sigma_\eta$ `p=0,7599`, `mu` `p=0,0011` → `c6 = sebagian`), dilengkapi evaluasi *log predictive score* 1-langkah di 30 jendela lonjakan 4-rezim vs EWMA ($\lambda = 0{,}94$) dan tabel ablasi $(\varepsilon, M)$.
- Output `outputs/day006e/results.json` (`8/10` kriteria `tercapai`, `2/10` `sebagian` sebagai temuan jujur), 6 pasang grafik PNG+SVG `outputs/figures/day006e_*.{png,svg}`, dan [day006e_sim_bayesian-sv-nuts.md](project-explanations/day006e_sim_bayesian-sv-nuts.md).

## [Hari 006d] — 2026-11-24 · Rekayasa Performa Solver PDE Heston 2D ADI Craig–Sneyd: Tangga Optimasi Terukur & Roofline (C++20, Bonus)

### Diperbaiki (Bagian A — `day006c`)
- Menjalankan ulang tes penuh (`cargo test --release` 4/4, `go test` 3/3, `unittest` 4/4) dan pipeline `run_all.sh` (`3` detik, exit `0`) pada `projects/rust/day006c_percolation_polyglot/`, menghasilkan 5 pasang grafik `outputs/figures/day006c_perc_*.{png,svg}` dan memperbarui `outputs/day006c/results.json` serta [day006c_sim_percolation-polyglot.md](project-explanations/day006c_sim_percolation-polyglot.md) (`c1`–`c7` `tercapai`, sementara `timing` `789` detik dan `c_wall_clock = belum tercapai` dipertahankan utuh beserta `rerun_note`).

### Ditambahkan (Bagian C — `day006d`)
- Proyek C++20 murni `projects/cpp/day006d_heston_adi_cpp/` (`899` baris C++ di `src/` + `tests/`, nol pustaka eksternal, `-O3 -std=c++20 -fno-fast-math -ffp-contract=off` serta biner pembanding `-mcpu=native`):
  - **Kuadratur Semi-Analitik & Akurasi PDE**: Gauss–Legendre 16-titik komposit (200 panel) untuk Gil–Pelaez (*call* & *put*) dan Lewis ($\mathrm{Im}(z) = -1/2$) dengan fungsi karakteristik Heston *little trap* (paritas `4,55e-13` Set A dan `1,71e-13` Set B; cocok dengan `qb100` Python `8,802660962859`); solver ADI Craig–Sneyd $\theta = 1/2$ mencapai galat `2,54e-3` pada `401×201, M=200` (`6,07e-4` pada `801×401, M=400`) dengan orde konvergensi 3-level `2,28` pada rezim Feller dilanggar (Set A) dan `2,01` pada Set B (`8/8` unit test lulus).
  - **Tangga Optimasi `V0`–`V5` & Analisis Roofline**: Pada `801×401, M=200` di Apple M4 (`STREAM triad` 10T `86,34 GB/s`, puncak register tanpa FMA 10T `90,83 GFLOP/s`), waktu median turun dari `3,2755 ± 0,0282 s` (`50,99 ns`/sel-langkah, `V0`) menjadi `0,2622 ± 0,0214 s` (`4,08 ns`/sel-langkah, `12,98 GFLOP/s`, `V5` `T=10`, **speedup `12,49×`**; `13,33×` pada `401×201`) dengan medan akhir **identik bit-demi-bit** dari `V2` hingga `V5` (`T ∈ {1, 2, 4, 10}`) maupun pada `-mcpu=native`, disertai pelaporan jujur regresi `V2` vs `V1` (`0,856×`) ketika *working set* melampaui cache L2 `16 MiB` (`12,48 MiB` → `17,48 MiB`).
- Output `outputs/day006d/results.json` (`9/9` kriteria `c1`–`c9` `tercapai`), CSV mentah + laporan vektorisasi, 6 pasang grafik PNG+SVG `outputs/figures/day006d_*.{png,svg}`, `projects/cpp/day006d_heston_adi_cpp/README.md`, dan [day006d_sim_heston-adi-cpp.md](project-explanations/day006d_sim_heston-adi-cpp.md).

## [Hari 006c] — 2026-11-24 · Perkolasi Bond Kisi Persegi Poliglot: Newman–Ziff, Dualitas-Diri Eksak & Orkestrator Deterministik (Python + Rust + Go, Bonus 10 Menit)

### Diperbaiki (Tahap 1 — `day006b`)
- `outputs/day006b/results.json`, `docs/project-explanations/day006b_sim_saw-polyglot.md`, `projects/rust/day006b_saw_polyglot/py/saw_analysis.py`, dan `README.md`: mengganti path absolut menjadi relatif, menetapkan `c10_ten_minute_wall_clock = belum tercapai` (`666` detik sesi penuh vs `420` detik pipeline komputasi), menambah poin landasan teori bertautan kode relatif (`12` poin), serta memperbarui tabel progres `README.md`.

### Ditambahkan (Tahap 2 — `day006c`)
- Proyek poliglot `projects/rust/day006c_percolation_polyglot/` (Rust murni `#![forbid(unsafe_code)]` tanpa *crate* `percolate`, orkestrator Go pustaka standar `orchestrate`, serta modul Python `percolation.py`, `finalize.py`, `test_percolation.py`):
  - **Inti Rust & Orkestrator Go Terverifikasi**: Union-Find ganda dengan simpul maya kiri–kanan, Fisher–Yates `Xoshiro256Pp`, serta kolam pekerja pipa JSON deterministik (`cargo clippy`, `cargo test --release` `4/4` termasuk enumerasi eksak $2 \times 3$ `64/128 = 1/2`, `go vet`, dan `go test` `3/3` termasuk invarian `1` vs `4` *worker* lulus pada menit `7:31`).
  - **Disiplin Kunci Waktu (`LOCK` 9:00)**: Eksekusi pipeline penuh `run_all.sh` dihentikan secara patuh saat `dl.sh` mengunci pada menit ke-9; status jujur dicatat pada `outputs/day006c/results.json` dan [day006c_sim_percolation-polyglot.md](project-explanations/day006c_sim_percolation-polyglot.md) (`c7 = tercapai`, `c1`–`c2 = sebagian`, `c3`–`c6 = belum diketahui`, `c_wall_clock = belum tercapai`).

### Diperbaiki (rerun pasca-sesi — day006d Bagian A)
- Menjalankan ulang seluruh tes (`cargo test --release` 4/4, `go test` 3/3, `unittest` 4/4) dan `run_all.sh` penuh (`3` detik, exit `0`), menghasilkan 5 pasang grafik `outputs/figures/day006c_perc_*.{png,svg}` dan memperbarui `outputs/day006c/results.json`: `c1`–`c7` `tercapai` (`\hat{\nu} = 1,3406 \pm 0,0079`, `\hat{D} = 1,8678 \pm 0,0077`, maks `|Z| = 1,4839` di $p=1/2$), sementara `timing` (`789` detik) dan `c_wall_clock = belum tercapai` dipertahankan dari sesi asli beserta `rerun_note`.

## [Hari 006b] — 2026-11-24 · Self-Avoiding Walk (SAW) Poliglot di Kisi Persegi: Enumerasi Eksak, Pivot Monte Carlo & Eksponen Kritis (Python + Rust + Go, Bonus 10 Menit)

### Ditambahkan (`day006b`)
- Proyek poliglot tiga bahasa `projects/rust/day006b_saw_polyglot/` (Rust murni `#![forbid(unsafe_code)]` tanpa *crate* + orkestrator konkuren Go pustaka standar + referensi *brute-force*, regresi statistik & visualisasi Python):
  - **Enumerasi Eksak & Orkestrasi**: DFS bereduksi simetri $D_4$ ($\times 8$) dan peta panas titik ujung $n = 14$ di Rust, dipadukan dengan pemecahan awalan $K = 7$ ($543$ tugas berbobot $4$) pada kolam proses pekerja Rust persisten di Go (`c_12 = 324.932` cocok persis dengan Python *brute-force*; `c_18 = 124.658.732` identik antara Rust 1-proses serta Go `1` vs `10` *worker*, `0` ketidakcocokan terhadap A001411).
  - **Pivot Madras–Sokal & Eksponen Kritis**: PRNG `xoshiro256++` + `StampSet` menghasilkan `100/100` sampel lintasan $N=300$ bebas tabrakan serta taksiran $\hat{\mu} = 2{,}6290 \pm 0{,}0176$, $\hat{\gamma} = 1{,}3834 \pm 0{,}0959$, dan $\hat{\nu} = 0{,}7447 \pm 0{,}0010$ (`9/10` kriteria `c1`–`c9` `tercapai`; `c10_ten_minute_wall_clock = belum tercapai` di `666` detik sesi penuh / `420` detik pipeline komputasi).
- Output `outputs/day006b/results.json`, 4 pasang grafik PNG+SVG `outputs/figures/day006b_*.{png,svg}`, `projects/rust/day006b_saw_polyglot/README.md`, dan [day006b_sim_saw-polyglot.md](project-explanations/day006b_sim_saw-polyglot.md).

## [Hari 005j] — 2026-11-23 · Perbaikan day005i + Laboratorium Model Faktor, PCA BBP, GRS, Shanken, Risk Parity, Black–Litterman, Markowitz QP & Backtest Portofolio (Ruby, Bonus)

### Diperbaiki (Bagian A — `day005i`)
- `projects/ruby/day005i_garch_family/`: meningkatkan replikasi `c6_sandwich_se_restores_t5_coverage` menjadi $R=1000$ ($T \in \{500, 1000, 2500\}$, plus $T=10{.}000$ di `bin/run_extras`: `cov_sw = 0,9380`, `se = 0,0076`, rasio `1,791x`) dengan ambang teoretis *a priori* `|cov_sw - 0,95| <= 3 SE` (`c6` jujur **`belum tercapai`** di $T=2500$: `cov_sw = 0,9130 +- 0,0089`, `z = 4,15`), menaikkan `c19_structural_break_spurious_igarch` dari `25` ke `300` replikasi beserta distribusi lengkap `mean/sd/se/min/p05/p25/median/p75/p95/max`, serta menambahkan benchmark intraday sepadan-informasi (`RV-Naif = 0,02595`, `EWMA-RV = 0,01533`, `GARCH-X = 0,01739` vs `HAR-RV = 0,01175`, seluruh DM $p \le 9{,}33\times 10^{-7}$). `37` berkas RuboCop & `44` tes (`258` asersi) bersih.

### Ditambahkan (Bagian C — `day005j`)
- Project Ruby murni bervolume sangat tinggi `projects/ruby/day005j_factor_portfolio_lab/` ($\ge 3{,}3$, nol gem numerik, `36` modul di `lib/factor_portfolio_lab/`, `83` unit/integrasi tes dengan `712` asersi, `42` kriteria `c1`–`c42`, `26` grafik SVG di `outputs/figures/day005j_*.svg`, `bin/run` selesai dalam `364,21s` dengan 10 pekerja paralel + YJIT ON):
  - **Bagian 1–3 (`SpikedStudy`, `GrsStudy`, `FmStudy`)**: verifikasi BBP $R=500$ ($\ell=0{,}3$ tetap di tepi MP `2,168` vs `2,250`, $\ell=2{,}0$ alignment `0,832` vs teori `0,833`), GRS $R=5000$ (*size* exact `0,0522` vs Wald `0,8482` di $N=50, T=120$), serta Fama–MacBeth + Shanken $R=1000$ (`c_Sh = 0,405`, cakupan intersep `0,848 -> 0,903`, faktor `>= 0,959`).
  - **Bagian 4–6 (`RiskParity`, `BlackLitterman`, `Markowitz`)**: Newton Spinu `6` iterasi (`rc_max_dev <= 5,55e-17`) sepakat dengan CCD (`max_w_diff <= 5,39e-15`), Black–Litterman *importance sampling* $R=500{.}000$ (`max_mu_diff = 5,41e-5`, `ESS = 288.497`), dan QP Markowitz `45` titik (*long-only* `max_kkt = 4,44e-16`, *capped 12%* `9,98e-12`).
  - **Bagian 7–12 (`Resampling`, `BacktestStudy`, `Attribution`, `Stress`, `Robustness`, `Complexity`)**: Michaud $R=500$ (`HHI 0,809 -> 0,221`, `L1 1,702 -> 1,410`), *backtest* rolling dua-rezim `8` strategi $R=300$ pada $c \in \{0, 5, 20\}$ bps, atribusi Euler (`err = 2,08e-17`) & salah spesifikasi $K$, *reverse stress test* Mahalanobis tertutup (`-0,1500` eksak), kekokohan Student-$t(4)$, dan skalabilitas $N \in \{10..200\}$ (`slope_invert = 3,17`).
- Status kriteria `39/42` `tercapai` dan `3` `belum tercapai` (`c30`, `c32`, `c33` dilaporkan jujur); `83` tes (`712` asersi) & `rubocop` (`51` berkas) bersih.
- Output `outputs/day005j/results.json`, `26` grafik SVG `outputs/figures/day005j_*.svg`, `projects/ruby/day005j_factor_portfolio_lab/README.md`, serta [day005j_quant_factor-portfolio-lab.md](project-explanations/day005j_quant_factor-portfolio-lab.md).

## [Hari 005i] — 2026-11-23 · Perbaikan day005h/day005g + Sistem Volatilitas GARCH, QMLE Sandwich, VaR/ES, DCC, HAR-RV & Salah Spesifikasi (Ruby, Bonus)

### Diperbaiki (Bagian A — `day005h` & `day005g`)
- `projects/ruby/day005h_backtest_overfitting/`: mendiagnosis bias negatif sistematis Lo $\hat{\eta}(q)$ pada `c3` (normalisasi keliru terhadap parameter populasi $\mathrm{SR}_1 = 0{,}05$ alih-alih $\widehat{\mathrm{SR}}_1 = 0{,}04864$ pada sampel yang sama, sehingga setelah diperbaiki terukur `0,6157` vs `0,6200` di $q=5$ dan `0,5541` vs `0,5559` di $q=21$ serta menyentuh `[0,6203; 0,5540]` di sapuan sampel $T = 20.000$), mengukur galat standar cakupan *stationary bootstrap* (`0,91375 +- 0,00993`, hanya `+0,38 SE` di atas `0,91` akibat peredaman autokorelasi blok $\tilde{\phi} = 0{,}27$), dan menandai `c3` jujur sebagai **`sebagian`** (`10/11` `tercapai`, `32` tes, `20,66s`).
- `projects/ruby/day005g_mlmc_heston/`: menurunkan batas atas reduksi variansi antitetik Giles–Szpruch khusus skema Euler tanpa koreksi kuadratik Milstein pada $\ell = 1..6$ (`part4_multi_model`: 1D GBM Euler tepat `1,0000`, 1D CIR *Full-Truncation* meluruh `1,0900 -> 1,0611`, 2D Heston $\rho = -0,7$ meluruh `1,2744 -> 1,1869 <= 2/(1+\rho^2) = 1,3423`) dengan tetap mempertahankan ambang CIR `<= 1,04` (`c6` jujur **`belum tercapai`** karena penolakan/pemotongan batas Feller $v_n^+=0$; `22` tes, `90,26s`).

### Ditambahkan (Bagian C — `day005i`)
- Project Ruby murni bervolume besar `projects/ruby/day005i_garch_family/` ($\ge 3{,}3$, nol gem numerik, `26` modul di `lib/garch_family/`, `44` unit/integrasi tes dalam `6` berkas dengan `258` asersi, `22` kriteria `c1`–`c22`, `13` grafik SVG, `bin/run` selesai dalam `70,14s` dan `bin/run_extras` `30,08s`):
  - **Bagian 1 (`MomentsStudy`)**: Verifikasi `15` konfigurasi `Garch11`/`GjrGarch11`/`Egarch11` (`max_var_z = 1,95`, kurtosis `1,95`, ACF kuadrat `2,35`), prediksi multi-horizon (`max_rel_err = 0,57%`), dan paritas skor analitik vs beda hingga `< 1e-5`.
  - **Bagian 2 (`Optim`, `Inference`, `Mle`)**: BFGS ber-skala, kovariansi *Sandwich* Bollerslev–Wooldridge, studi QMLE $T \in \{500, 1000, 2500\}$ (`R=400`, Normal `400/400` & Student-$t(5)$ `400/400`: SE naif gagal `cov = 0,720`, *Sandwich* menaikkan rasio `1,676x` ke `cov = 0,908`; `extras` $T=10\mathrm{k}$ `150/150` `0,700 -> 0,900`).
  - **Bagian 3 (`InnovationStudy`)**: Student-$t$ MLE ($\hat{\nu}_{\mathrm{med}} = 5,048$, efisiensi MSE `2,47x` pada $\alpha$) serta uji batas $1/\nu = 0$ campuran $\frac{1}{2}\chi^2_0 + \frac{1}{2}\chi^2_1$ (`zero = 0,577`, ukuran `0,0433`, kuasa `1,000`).
  - **Bagian 4 (`RiskBacktest`)**: Backtest *rolling* OOS 1% & 5% ($T_{\mathrm{oos}} = 3000$): VaR/ES 1% (`garch_n: 1,80%, Z2 = -0,949` vs `garch_t: 0,87%, Z2 = +0,143`, `garch_fhs: 1,03%, Z2 = -0,031`), serta MC `R=500` ukuran `0,046` & kuasa 1% `0,774`.
  - **Bagian 5 (`ModelComparison`)**: Patton QLIKE anchor, seleksi AIC/BIC (`+7,28`), NIC (`1,668x`), Diebold–Mariano (`p = 0,076` pada `1k` OOS `c13 = sebagian`; `0,0075` pada `4k` `extras`), serta ukuran (`0,035`) & kuasa (`0,980`) uji batas $\gamma = 0$.
  - **Bagian 6 (`Dcc`)**: DCC(1,1) 2-tahap (`CCC` `0,0`, `min_det = 0,444`, `corr = 0,963`, `200/200` `a = 0,0512, b = 0,8907`; portofolio `DCC p_cc = 0,812` vs `Uncorr 2,9e-23`).
  - **Bagian 7 (`HarRv`)**: Intraday $M \in \{13..390\}$ *infill* (`max_z = 1,66`, penyusutan MSE `34,59x`), Corsi HAR-RV mengungguli GARCH harian (`QLIKE 0,0117` vs `0,0319`, DM `p = 3,64e-8`).
  - **Bagian 8–9 (`MisspecPortfolio`)**: *Break* $\omega$ menciptakan persistensi semu IGARCH `0,9977` yang pulih ke `0,8435` saat dipisah (CUSUM `100%` di `1511,8`), dan portofolio 5-aset GJR-DCC + stres krisis (`euler_err = 8,67e-19`, `OOS p_uc = 0,0695`, `div_drop = 0,313`, `var1_amp = 3,23x`).
- Status kriteria `21/22` `tercapai` dan `c13 = sebagian`; `44` tes (`258` asersi) & `rubocop` (`37` berkas) bersih.
- Output `outputs/day005i/results.json`, `13` grafik SVG `outputs/figures/day005i_*.svg`, `projects/ruby/day005i_garch_family/README.md`, serta [day005i_quant_garch-family.md](project-explanations/day005i_quant_garch-family.md).

## [Hari 005h] — 2026-11-23 · Perbaikan day005g + Backtest, Statistik Sharpe, Bias Seleksi, Pengujian Ganda & PBO (Ruby, Bonus)

### Diperbaiki (Bagian A — `day005g`)
- `projects/ruby/day005g_mlmc_heston/`: melaporkan fakta terukur *speedup* MLMC Heston (`0,1837x` pada $\varepsilon = 0{,}01$, i.e. `5,44x` lebih lambat dari MC standar; `0,4978x` pada $\varepsilon = 0{,}005$ dalam `bin/run_extras`) bersama perbandingan kemiringan biaya terhadap prediksi teori Giles (asimtotik `2,172`, pra-asimtotik diskret `2,475`, terukur `2,471`) dan titik silang ekstrapolasi ($\varepsilon^* \approx 5{,}05\times 10^{-4}$..$1{,}59\times 10^{-3}$; kontrol Feller OK $\xi=0{,}25$ memberi `speedup = 2,557x`), memperketat ambang `c2`/`c3` ke nilai teori/Feller serta `c6` ke target literatur `>= 2,0x` (status jujur **`belum tercapai`** di `1,253x`/`1,216x` disertai diagnosis skema Euler tanpa koreksi kuadratik Milstein), dan menambah `11` tes unit (`21` tes, `34` asersi).

### Ditambahkan (Bagian C — `day005h`)
- Project Ruby murni mandiri `projects/ruby/day005h_backtest_overfitting/` ($\ge 3{,}3$, nol gem numerik, `SplitMix64`, `Process.fork` + `IO.pipe` + `Marshal` deterministik, JSON penuh, 6 grafik SVG):
  - **Bagian 1**: Generator sintetis, pustaka `300` strategi kausal (`SMA`, `MOM`, `MRZ`), mesin backtest beserta invarian ekuitas/biaya/tanpa *look-ahead*, dan *anchor* eksak `AR(1)` (`z = 0,65`) & `GBM` *buy-and-hold* (`z = 0,55`).
  - **Bagian 2**: Inferensi Sharpe ($R = 20\mathrm{k}$ MC Gaussian, `Student-t(5)`, `Lognormal(0,45)`), faktor koreksi autokorelasi Lo $\eta(q)$ ($q \in \{5, 21\}$), dan *stationary bootstrap* Politis–Romano (`AR(1)` $\phi=0{,}3$: cakupan `0,846 -> 0,914`).
  - **Bagian 3**: $\mathbb{E}[\max Z_i]$ Gauss–Legendre 160-titik vs Euler–Mascheroni (`< 0,018` di $N=300$), penyusutan $N_{\mathrm{eff}} = 231{,}5$ dari korelasi pustaka ($\bar{\rho} = 0{,}229$), serta kalibrasi `DSR > 0,95` (`0,1%` lolos palsu vs `100%` uji naif di $R=2\mathrm{k}$).
  - **Bagian 4**: Pengujian ganda (`Unadjusted`, `Bonferroni`, `Holm`, `Benjamini–Hochberg`, `Romano–Wolf`) di $R = 2\mathrm{k}$ ($N = 300, \pi_0 = 0{,}90, \alpha = 0{,}05$): `Bonf FWER = 0,041`, `BH FDR = 0,0405` (vs teori `0,045`), plus dependensi $\rho = 0{,}4$ & `bin/run_extras` `RW FWER = 0,046 / Power = 0,601`.
  - **Bagian 5**: Enumerasi CSCV eksak seluruh `12.870` pembagian $\binom{16}{8}$ (*anchor* *noise* `0,464 +- 0,036` vs `0,50`, sinyal `0,000`, `0,462 +- 0,035` di $N=300$ `extras`), dan studi biaya $c \in \{0, 5, 20\}$ bps (runtuhnya `MOM(1)` digantikan `SMA(10,40)`).
  - **Bagian 6**: Validasi label tumpang-tindih $h = 10$ (`Naive Shuffled K-Fold` bocor `+0,3741` vs `Purged + Embargoed` `-0,0037 +- 0,0095`, `z = 0,39`).
- Runner utama `day005h` selesai dalam `20,62s` (`Ruby 4.0.9`, YJIT `ON`, `10` *worker*; `11/11` kriteria `tercapai`), `31` tes unit/integrasi (`13.163` asersi) dan `rubocop` (`26` berkas, `0` pelanggaran) lulus bersih.
- Output `outputs/day005h/results.json`, 6 grafik SVG `outputs/figures/day005h_*.svg`, `projects/ruby/day005h_backtest_overfitting/README.md`, serta [day005h_quant_backtest-overfitting.md](project-explanations/day005h_quant_backtest-overfitting.md).

## [Hari 005g] — 2026-11-23 · Perbaikan day005f + Multilevel Monte Carlo (Giles) untuk CIR & Heston (Ruby, Bonus)

### Diperbaiki (Bagian A — `day005f`)
- `projects/ruby/day005f_cdo_tranche/`: meng-commit `base_corr.rb` deterministik (kuadratur 2D eksak dengan substitusi $u = \sqrt{w}$ dan uji konvergensi `< 1e-8`: `1,09e-9`), memperkuat `c4` dengan arah *skew* dan monotonisitas EL *tranche* ternormalisasi serta sensitivitas $(\nu, \rho)$, memperkuat `c5` dengan pemindaian grid $\rho \in [0{,}01, 0{,}94]$ untuk seluruh 5 *tranche* (`0-3%`: 1, `3-7%`: 1, `7-10%`: 0, `10-15%`: 2 akar, `15-30%`: 1), dan menambah 6 unit tes baru (`16` tes, `48` asersi).

### Ditambahkan (Bagian C — `day005g`)
- Project Ruby murni mandiri `projects/ruby/day005g_mlmc_heston/` (topik cadangan sesuai Langkah 0.6 karena Hull–White telah dikerjakan penuh di `day002i`; nol gem numerik, `SplitMix64`, `Process.fork` + `IO.pipe` + `Marshal` deterministik, JSON penuh, 5 grafik SVG):
  - **Bagian 1**: Validasi *anchor* Heston CF (*little trap* + Gil–Pelaez 96-titik: batas BS $\xi=0$ galat `4,26e-14`, *put-call parity* `7,11e-15`, konvergensi kuadratur `8,23e-10`) dan momen eksak CIR.
  - **Bagian 2**: Regresi laju kuat $\beta$ & lemah $\alpha$: GBM Euler (`0,982`) vs Milstein (`1,945`), Heston *Full-Truncation* Feller OK (`1,276`) vs Feller dilanggar (`0,821`).
  - **Bagian 3**: Hukum kompleksitas Giles ($\varepsilon \in \{0{,}08..0{,}01\}$): kemiringan biaya log-log `GBM Milstein = 1,876` (teori `2,000`, *speedup* `14,90x`), `Heston MLMC = 2,471` (pra-asimtotik Giles `2,475`, asimtotik `2,172`) vs `Std MC = 3,000`, dengan fakta terukur Heston `speedup = 0,1837x` (`5,44x` lebih lambat pada $\varepsilon=0{,}01$; *crossover* ekstrapolasi $\varepsilon^* \approx 5{,}05 \times 10^{-4}$..$1{,}59 \times 10^{-3}$), serta kecocokan harga dalam `0,65 SE`.
  - **Bagian 4**: *Antithetic coupling* Giles–Szpruch pada Heston (`level 3` = `1,253x`, `level 4` = `1,216x`, status `belum tercapai` terhadap target literatur `>= 2,0x` karena skema dasar Euler *full-truncation* tanpa suku kuadratik Milstein).
- Runner utama `day005g` selesai dalam `74,50s` (`Ruby 4.0.9`, YJIT `ON`, `10` *worker*; `7/8` `tercapai`, `c6 = belum tercapai`), `21` tes unit/integrasi (`34` asersi) dan `rubocop` lulus bersih.
- Output `outputs/day005g/results.json`, 5 grafik SVG `outputs/figures/day005g_*.svg`, `projects/ruby/day005g_mlmc_heston/README.md`, serta [day005g_quant_mlmc-heston.md](project-explanations/day005g_quant_mlmc-heston.md).

## [Hari 005f] — 2026-11-23 · Perbaikan day005e + Valuasi Tranche CDO: LHP Vasicek, Rekursi ASB & Exponential Twisting (Ruby, Bonus)

### Diperbaiki (Bagian A — `day005e`)
- `projects/ruby/day005e_copula_tail_dependence/`: mendesain ulang `c2_tail_dependence_convergence` dengan $\chi_{\mathrm{Gauss}}(u)$ eksak berhingga via integral ortan bivariat ($\le 3$ SE di $u \in \{0{,}9, 0{,}99, 0{,}999\}$ + monoton turun hingga $1-10^{-10}$) dan SE binomial untuk $t$/Clayton/Gumbel (`11/11` kriteria `tercapai`), mengembalikan `.rubocop.yml` ke `ClassLength: 120` dengan memecah `Runner` menjadi `Criteria`, `Figures`, dan `RunnerParts`, serta menambahkan kriteria `c10_non_gaussian_euler_allocation` dan `c11_aic_selects_t_copula`.

### Ditambahkan (Bagian C — `day005f`)
- Project Ruby murni mandiri `projects/ruby/day005f_cdo_tranche/` (topik cadangan sesuai Langkah 0.6 karena Dupire/SSVI telah dikerjakan penuh di `day003a` dan Heston di `day002e`; nol gem numerik, `SplitMix64`, `Process.fork` + `IO.pipe` + `Marshal` deterministik, JSON penuh, 5 grafik SVG) pada portofolio CDO sintetis 125-nama 5Y:
  - **Bagian 1**: Rekursi DP Andersen–Sidenius–Basu vs binomial eksak (`max_err = 7,18e-16`) dan *brute-force* $2^{12}$, bentuk tertutup LHP Vasicek via ortan bivariat (`max_err = 2,52e-10`), serta studi granularitas $N \in \{25, 50, 125, 500\}$ ($O(1/N)$).
  - **Bagian 2**: Valuasi 6 *tranche* standar homogen vs heterogen 5-sektor dengan konservasi PV proteksi (`6,94e-18`).
  - **Bagian 3**: Kalibrasi *base correlation* terhadap pasar Student-$t(\nu=4)$ via kuadratur 2D eksak (`[0,455; 0,438; 0,432; 0,424; 0,410]`) dan diagnosis kegagalan akar *compound correlation* pada *tranche senior*.
  - **Bagian 4**: *Conditional MC + Exponential Twisting* dua-tahap Glasserman–Li ($R=100\mathrm{k}$: `max |is_z| = 2,64`, penghematan variansi `309,1x` pada *super-senior* `30-100%`; `353,5x` pada `extras` $R=400\mathrm{k}$).
  - **Bagian 5**: *Model risk* *spread* `15-30%` & `30-100%` di bawah Gaussian vs Student-$t(\nu=4)$ vs *random recovery* prosiklis (`27,44` vs `74,31` vs `63,46 bps` pada `15-30%`).
- Runner utama `day005f` selesai dalam `24,59s` (`Ruby 4.0.9`, YJIT `ON`, `10` *worker*; `c1`–`c9 = tercapai` semua), `10` tes unit/integrasi (`31` asersi) dan `rubocop` lulus bersih.
- Output `outputs/day005f/results.json`, 5 grafik SVG `outputs/figures/day005f_*.svg`, `projects/ruby/day005f_cdo_tranche/README.md`, serta [day005f_quant_cdo-tranche.md](project-explanations/day005f_quant_cdo-tranche.md).

## [Hari 005e] — 2026-11-23 · Perbaikan day005d + Kopula, Ketergantungan Ekor & Alokasi Modal Euler (Ruby, Bonus)

### Diperbaiki (Bagian A — `day005d`)
- `projects/rust/day005d_merton_jump_diffusion/`: menambahkan kalibrasi kuotasi IV berderau $N(0, 10\text{ bps})$ ($R=200$, perbandingan 1-maturitas $T=0{,}25$ vs 2-maturitas $\{0{,}25, 1{,}0\}$ dan $\mathrm{Corr}(\hat{\lambda}, \hat{\delta}_J)$), studi multi-start `24` titik acak (`23/24` global), uji kuantitatif skew jangka pendek orde pertama $O(T)$ pada $T \in \{0{,}01, 0{,}02, 0{,}05\}$ (`max_rel_err = 0,082%`), serta pembanding BS variansi-sama ($\sigma_{\mathrm{eq}} = 28{,}37\%$, `ES99 = 9,248` vs `4,017` BS-ATM vs `28,156` Merton).

### Ditambahkan (Bagian C — `day005e`)
- Project Ruby murni mandiri `projects/ruby/day005e_copula_tail_dependence/` ($\ge 3{,}3$, nol gem numerik, `SplitMix64`, `Process.fork` + `IO.pipe` + `Marshal` deterministik, JSON penuh, 7 grafik SVG) pada data sintetis:
  - **Bagian 1**: Kopula Gaussian, Student-$t$, Clayton, Gumbel ($R=200\mathrm{k}$: `max |tau_z| = 1,66`, `spearman_err = 8,83e-5`), konvergensi $\chi(u)$ ($u \in \{0{,}9, 0{,}99, 0{,}999\}$), serta ortan bivariat Gauss–Legendre (`max_err = 5,55e-17`).
  - **Bagian 2**: Alokasi modal Euler ES99 ($d=5$: `sum_err = 0`, `fd_err = 5,50e-12`, `max_mc_z = 0,53`; perbandingan vs kopula $t_4$ dan Clayton).
  - **Bagian 3**: CML vs inversi $\tau$ ($R=500$, $n \in \{250, 1000, 5000\}$), salah spesifikasi $t_4$ vs Gaussian (`LRT = 155,35`, bias ES99 `-7,44%`), dan perbandingan efek marginal vs kopula.
  - **Bagian 4**: *Importance sampling* pergeseran-rerata + *conditional MC* ($R=100\mathrm{k}$: `max |is_z| = 2,45`, penghematan variansi `2.604x`–`5.165.715x`).
- Runner utama `day005e` selesai dalam `9,20s` (`Ruby 4.0.9`, YJIT `ON`, `10` *worker*; `c1, c3–c9 = tercapai`, `c2 = belum tercapai` dilaporkan dengan diagnosis bias berhingga Gaussian), `12` tes unit/integrasi (`62` asersi) dan `rubocop` lulus bersih.
- Output `outputs/day005e/results.json`, 7 grafik SVG `outputs/figures/day005e_*.svg`, `projects/ruby/day005e_copula_tail_dependence/README.md`, serta [day005e_quant_copula-tail-dependence.md](project-explanations/day005e_quant_copula-tail-dependence.md).

## [Hari 005d] — 2026-11-23 · Jump-Diffusion Merton: Seri Eksak, PIDE Crank–Nicolson, Kalibrasi & Risiko Ekor (Rust, Bonus)

### Ditambahkan
- Project Rust stable mandiri `projects/rust/day005d_merton_jump_diffusion/` (topik cadangan `ROADMAP 075` karena topik utama telah dikerjakan penuh di `day002b`; *zero external crates*, `xoshiro256++`, `std::thread::scope` deterministik blok tetap `64`, JSON 17-digit, 4 grafik SVG) pada data sintetis:
  - **Bagian 1**: Seri eksak Merton (1976), *put-call parity*, dan simulasi MC paralel ($R=400\mathrm{k}$: `martingale_z = 0,49`, `max |call_z| = 1,10`, `max |put_z| = 0,75`).
  - **Bagian 2**: Pemecah PIDE Crank–Nicolson + 4 *half-step* Rannacher dengan algoritma Thomas $O(N)$ dan integral lompatan *predictor-corrector* (`401x200`: `max_abs_err = 0,00303`, konvergensi `15,43x`).
  - **Bagian 3**: *Implied volatility smile* ($T \in \{0{,}25; 1; 2\}$: *skew* `35,40%` di $K=80$ vs `22,55%` ATM) dan kalibrasi Nelder–Mead 4D (`price_rmse = 1,15e-8`, `214` iterasi).
  - **Bagian 4**: Risiko ekor *put* OTM (`K=70` rasio `191,14x` BS) dan *short put* 1 bulan ($K=90$, $R=200\mathrm{k}$: `ES99 = 28,156` vs `4,017` BS).
- Runner utama `day005d` selesai dalam `0,49s` pada `10` *worker* (`c1`–`c7 = tercapai` semua), `9` unit test + `2` integration test lolos.
- Output `outputs/day005d/results.json`, 4 grafik SVG `outputs/figures/day005d_*.svg`, `projects/rust/day005d_merton_jump_diffusion/README.md`, serta [day005d_quant_merton-jump-diffusion.md](project-explanations/day005d_quant_merton-jump-diffusion.md).

## [Hari 005c] — 2026-11-23 · Perapihan dokumen day004j + Kriteria Kelly & Risiko Drawdown (Rust, Bonus)

### Diperbaiki (Bagian A — `day004j`)
- `docs/project-explanations/day004j_quant_deep-hedging.md`: mengklarifikasi ketidakabsahan pembandingan delta cabang *entropic* ($\lambda = 10$) terhadap delta BS beserta perbandingan $\rho_{10}(\mathrm{NN}_{\mathrm{ent}}) = 0{,}000329$ vs $\rho_{10}(\Delta_{\mathrm{BS}}) = 0{,}000159$, merinci pembagian waktu runner (`986,90s` vs `1305,62s`: `part2 359s`, `part3 591s`, `part4 35s`) serta saran perbaikan anggaran, dan menandai eksponen skala pita (`1,7131`, rasio `0,1300`) sebagai FAKTA sedangkan dugaan `tanh` sebagai HIPOTESIS.

### Ditambahkan (Bagian C — `day005c`)
- Project Rust stable mandiri `projects/rust/day005c_kelly_drawdown/` (*zero external crates*, `xoshiro256++`, `std::thread::scope` deterministik blok tetap `64`, JSON 17-digit, 7 grafik SVG) pada data sintetis:
  - **Bagian 1**: Kelly biner diskret ($p=0{,}55, b=1$: $f^* = 0{,}10$, $f_{\mathrm{be}} = 0{,}198668$), simulasi $N=1000, R=100{,}000$ (`max_z_log = 2,07`), serta perbandingan terhadap aproksimasi kontinu.
  - **Bagian 2**: Peluang sentuh GBM eksak horizon tak hingga ($P_\infty(0{,}5 \mid f^*) = 0{,}257028$; kasus $r=0$: $P=x$) dan hingga, serta estimator jembatan Brownian tanpa bias pada `72` kombinasi ($R=10^6$: `72/72` dalam `3 SE`, `max |z| = 2,80`).
  - **Bagian 3**: Kelly fraksional $c(2-c)$ (`max_err = 4,44e-16`), peta $(c, T)$, dan akar numerik vs tertutup (`diff = 1,11e-16`).
  - **Bagian 4**: Kerugian galat estimasi $1/(2T_{\mathrm{est}})$ (`max |z| = 1,41`, invarian terhadap $\mu,\sigma$), penyusutan optimal $c^* = 0{,}2381$ (`+0,07561 ± 0,00036` vs plug-in penuh; peluang sentuh 20-thn `5,82%` vs `53,71%`), dan ekor berat Student-$t(\nu=4)$ (`g(2f*) = 0,02408 < 0,03000`, `ruin = 0,387%`).
- Runner utama `day005c` selesai dalam `50,47s` pada `10` *worker* (`c1, c3, c4, c5, c7, c8 = tercapai`, `c2` & `c6 = belum tercapai` dilaporkan dengan diagnosis).
- Output `outputs/day005c/results.json`, 7 grafik SVG `outputs/figures/day005c_*.svg`, `projects/rust/day005c_kelly_drawdown/README.md`, serta [day005c_quant_kelly-drawdown.md](project-explanations/day005c_quant_kelly-drawdown.md).

## [Hari 005b] — 2026-11-23 · Harga Opsi Eropa Black–Scholes & Put-Call Parity (Rust, Bonus)

### Ditambahkan
- Project Rust stable mandiri `projects/rust/day005b_black_scholes/` (*edition 2021*, tanpa crate eksternal, deterministik):
  - Fungsi harga opsi Eropa *call* & *put* Black–Scholes (termasuk *dividend yield* kontinu $q$) dan residual *put-call parity* di `src/lib.rs`.
  - Pendekatan CDF normal standar via rumus rasional Abramowitz & Stegun (7.1.26) dengan galat $\Phi(x) \le 7{,}5 \times 10^{-8}$.
  - Validasi input tanpa *panic* (`BsError`) serta penanganan batas $T = 0$ dan $\sigma = 0$ tanpa pembagian nol.
  - Tiga tes unit (kasus acuan $S=100, K=100, r=0{,}05, q=0, \sigma=0{,}20, T=1$; *put-call parity*; validasi & kasus batas) dan contoh CLI di `src/main.rs`.
- Dokumentasi `projects/rust/day005b_black_scholes/README.md` serta [day005b_quant_black-scholes.md](project-explanations/day005b_quant_black-scholes.md).

## [Hari 005a] — 2026-11-23 · Perbaikan day004h/day004j/day004k + Model SABR (Rust, Bonus)

### Diperbaiki (Bagian A — `day004h`, `day004j`, `day004k`)
- `projects/rust/day004k_amm_lvr`: mengganti `c6` dengan *anchor* kuantitatif LVR lompatan Merton $(\lambda/2)(e^{m+s^2/2}-2e^{m/2+s^2/8}+1) = 0{,}007061$ (`z = 0,22`), memperketat `c4` dengan $\Delta \in \{0{,}25\text{s}; 0{,}5\text{s}\}$ dan ekstrapolasi Richardson ($p_{\mathrm{OLS}} = 0{,}464$, `0,07992 ± 0,00021` vs `0,07988`, `z = 0,21`), serta uji sapuan $\varphi \in \{0{,}0005; 0{,}003; 0{,}01\}$.
- `projects/rust/day004j_deep_hedging`: mengimplementasikan *persistent worker pool* + penyimpanan `StepCache` (`1,47x` lebih cepat pada 20 iterasi dan bit-identik), melatih cabang entropik & biaya hingga `10.000` iterasi, menguji hipotesis aktivasi `tanh` vs `ReLU`/`Softplus` dan fitur $(\delta_{t-1} - \delta_{\mathrm{BS}})$ di `run_extras`, serta menyelaraskan ambang `c10_runtime_under_600s` ke `600s`.
- `projects/rust/day004h_rough_bergomi`: memindahkan eksperimen tambahan ke `run_extras` (`run` kembali `123,25s < 300s`, `c9 = tercapai`), menganalisis 10 *seed* `true_rmse_grid` (median vs IQR), menghitung indeks ekor Hill ($\hat{\alpha}_{S_T} \approx 17$, $\hat{\alpha}_{\mathrm{payoff}^2} \approx 2{,}2..3{,}2$), dan menguji kalibrasi estimator BS bersyarat ($|\mathrm{bias}_H| = 0{,}0108$ dan $0{,}0228 < 0{,}03$).

### Ditambahkan (Bagian C — `day005a`)
- Project Rust stable mandiri `projects/rust/day005a_sabr/` (*zero external crates*, `xoshiro256++`, `std::thread::scope` deterministik blok tetap `64`, JSON 17-digit, 7 grafik SVG) pada data sintetis:
  - **Bagian 1**: CEV $\nu=0$ tiga cara (rumus tertutup $\chi'^2$ non-sentral, PDE Crank–Nicolson 1D, MC transisi eksak & Euler) cocok (`max_pde_rel_err = 1,67e-8`, `max_z <= 1,78`), serta verifikasi massa absorpsi $T=10$ (`0,000514` vs `0,000475`) dan martingal.
  - **Bagian 2**: Ekspansi Hagan (2002) dengan Taylor stabil $z/x(z)$ dan *anchor* $\nu \to 0$ vs CEV eksak (`0,001..1,90 bps`).
  - **Bagian 3**: Referensi $\rho = 0$ kondisional CEV MC ($R = 10^6$), konvergensi Euler *Absorbing* vs *FullTruncation* ($n \in \{100, 200, 400, 800\}$, $R = 2\times 10^6$), *smile* referensi $\rho = -0{,}3$ ($T=1$: `max_abs = 7,00 bps` pada strike likuid), dan peta galat $(\nu, \rho, \beta)$.
  - **Bagian 4**: Kepadatan implisit Hagan Breeden–Litzenberger negatif pada sayap bawah ($T=5$: massa negatif `0,00156`; $T=10$: `0,10195`, `min_q = -88,59`) dan dampaknya pada digital/*butterfly* *floor* `0,5%`.
  - **Bagian 5**: Kalibrasi Nelder–Mead + korelasi Hessian numerik, non-identifiabilitas $\beta \in \{0, 0{,}5, 1\}$, lindung nilai harian CRN ($R = 20.000$) dengan delta Bartlett (`SD = 6,318 bps`) vs naif (`6,598 bps`, `var_diff = -3,62 ± 0,18 bps²`) vs Black ATM vs CEV, serta salah spesifikasi $\beta \in \{0{,}3; 0{,}5; 0{,}8\}$.
- Runner utama `day005a` selesai dalam `222,91s` pada `8` worker (`c1..c5, c7, c8 = tercapai`, `c6 = belum tercapai` pada $T=5$).
- Output `outputs/day005a/results.json`, `outputs/day005a/extras.json`, 7 grafik SVG `outputs/figures/day005a_*.svg`, `projects/rust/day005a_sabr/README.md`, serta [day005a_quant_sabr.md](project-explanations/day005a_quant_sabr.md).

## [Hari 004k] — 2026-11-22 · Perbaikan day004h/day004i/day004j + AMM, LVR & Likuiditas Terkonsentrasi (Rust, Bonus)

### Diperbaiki (Bagian A — `day004h`, `day004i`, `day004j`)
- `projects/rust/day004i_pairs_trading`: menyelaraskan simulasi null Johansen (`q95_h0_drift = 18,000 ± 0,097`) dengan DGP aplikasi ber-*drift* (`0,05*dt`), melaporkan ukuran & *power* baik pada `q95_h0_drift` (`size = 4,87%`, `power = 81,56%`) maupun pada kuantil literatur `15,41` (`size = 10,99%`, `power = 93,46%`), serta menulis ulang §8 dokumen penjelasan.
- `projects/rust/day004h_rough_bergomi`: menguraikan `rmse_at_true` pada grid `(n, R) ∈ {100, 250, 500} × {20k, 80k, 200k}` (membuktikan fluktuasi `0,012..0,076` berasal dari ekor berat $\exp(\eta\widetilde{W})$ alih-alih diskretisasi $n$) dan menambahkan kalibrasi ruang harga berbobot vega (`fit_vega_price`: $\hat{H} = 0,1775$).
- `projects/rust/day004j_deep_hedging`: melatih hingga konvergen (`10.000` iterasi, penskalaan input, bias keluaran `0,5`, *batch* `1024`/`4096`), menambahkan diagnostik residual $\delta = \delta_{\mathrm{BS}} + \mathrm{NN}$, grid pita halus `401` titik dengan SE 3 *seed*, kesepakatan kebijakan DP berbobot frekuensi kunjungan, serta metrik terukur `c1`–`c2`.

### Ditambahkan (Bagian C — `day004k`)
- Project Rust stable mandiri `projects/rust/day004k_amm_lvr/` (*zero external crates*, `xoshiro256++`, `std::thread::scope` deterministik blok tetap `64`, JSON 17-digit, dan 8 grafik SVG) pada data sintetis:
  - **Bagian 1**: CPMM $x\cdot y = L^2$, *impermanent loss* $\mathrm{IL}(r)$, *anchor* martingal GBM ($R = 10^6$, `max_z = 2,31`), LVR *pathwise* Itô (`0,0065501` vs `0,0065516`), dan sapuan $\sigma \in \{0{,}3; 0{,}5; 0{,}8; 1{,}2\}$.
  - **Bagian 2**: Arbitrase per blok (biaya pada input) via kuadratur Gauss–Legendre 64-titik vs MC pada $12$ kombinasi $(\Delta, \varphi)$ (`max_z = 1,65`), limit kontinu gerak Brownian terefleksi ($\Delta = 1\text{s}$ biaya LP `0,07761` vs limit `0,07988`), dan titik impas aliran *noise trader* Poisson.
  - **Bagian 3**: Likuiditas terkonsentrasi $[P_a, P_b]$ ($\pm 5\%, \pm 10\%, \pm 30\%$, penuh), efisiensi modal $\mathrm{CE}$, waktu keluar ODE GBM, serta perbandingan CRN 5 strategi 30 hari (*delta-hedged ±10%* `Sharpe = 2,009`).
  - **Bagian 4**: Salah spesifikasi lompatan Merton (`0,08678` > `0,07973`), volatilitas stokastik CIR (`0,07968` vs `0,07968`, `corr = 0,923`), *drift* $\mu \in \{-0{,}5; +0{,}5\}$ (`LVR/int V dt = 0,08001` & `0,07999`), dan ukuran blok `600s`.
- Seluruh runner `day004k` selesai dalam `86,58s` pada `8` worker (`c1..c9 = tercapai` semua).
- Output `outputs/day004k/results.json`, 8 grafik SVG `outputs/figures/day004k_*.svg`, `projects/rust/day004k_amm_lvr/README.md`, serta [day004k_quant_amm-lvr.md](project-explanations/day004k_quant_amm-lvr.md).

## [Hari 004j] — 2026-11-22 · Perbaikan day004h/day004i + Deep hedging dari nol (Rust, Bonus)

### Diperbaiki (Bagian A — `day004i` & `day004h`)
- `projects/rust/day004i_pairs_trading`: mengaudit kuantil Johansen (`q95 = 17,997`) via fungsional Brownian asimtotik (`T=5000, R=20000`: Case 1 `12,334`, Case 2 `20,266`, Case 3 drift-nol `17,987`, Case 3 drift-non-nol `15,407` vs Osterwald–Lenum `15,41`) dan sapuan $T \in \{250..5000\}$ (`18,21..18,14`), mengganti uji ukuran tautologis dengan simulasi *out-of-sample* independen (`EG = 4,77%`, `Johansen = 4,87%`, `power = 81,57%`), serta mengembalikan toleransi `c1` ke `< 1e-8` dengan polesan Newton dan cek skor/Hessian (`mle_max_diff = 8,17e-9`, `rel_score = 3,02e-9`).
- `projects/rust/day004h_rough_bergomi`: mendiagnosis bias kalibrasi `c8` melalui uji *self-consistency* (`H_hat = 0,100001, rmse = 1,18e-7`), replikasi dengan bank CRN berbeda per replikasi (`rep_diff_crn`: `bias_H = +0,1027 ± 0,0514`), dan uji $R_{\mathrm{calib}} = 80.000$ (`H_hat = 0,1657`), serta memperbarui bagian "Batasan" dokumen penjelasan.

### Ditambahkan (Bagian C — `day004j`)
- Project Rust stable mandiri `projects/rust/day004j_deep_hedging/` (*zero external crates*, `xoshiro256++`, `std::thread::scope` deterministik blok tetap `64`, JSON 17-digit, dan 8 grafik SVG) pada data sintetis:
  - **Bagian 1**: MLP $2 \times 32$ (`tanh`, keluaran $\delta \in \mathbb{R}$), BPTT manual 30 langkah, cek gradien vs Richardson (`< 1e-6`) untuk MSE, risiko entropik, dan CVaR 95%, Adam buatan sendiri (`< 1e-6`), dan determinisme `1` vs `8` *worker* bit-identik.
  - **Bagian 2**: Dunia Black–Scholes tanpa biaya ($R = 100.000$): `p0_MSE = 0,039831` vs `BS = 0,039878`, `SD_BS = 0,006244` vs aproksimasi `0,006307`, namun lantai optimisasi 360 iterasi membuat `c3` (`L2 = 0,0880 > 0,03`) dan `c4` (`slope_NN = -0,141`) berstatus `belum tercapai`.
  - **Bagian 3**: Biaya transaksi proporsional $c \in \{0{,}0005; 0{,}001; 0{,}002\}$, $\lambda \in \{10, 50\}$: pita *no-trade* NN (`eksponen c = 0,2925` vs Whalley–Wilmott `1/3`), *anchor* DP eksak $n=10$ (`DP_indiff = 0,04191` vs `NN_sim = 0,04202`), dan keunggulan NN (`rho10 = 0,002137`) atas BS (`0,002393`).
  - **Bagian 4**: Simulator Heston QE (`z(E[S_T]=1) = 0,51`; `z(MC vs Fourier) = 0,31`) dan perbandingan 5 strategi (`NN+v_t` memangkas `SD` dari `0,01563` menjadi `0,01356`).
  - **Bagian 5**: Uji salah spesifikasi (`BS -> Heston`, `BS -> BS(0,3)`, biaya salah) dan ablasi (lebar `4`, tanpa $\delta_{t-1}$ yang menghilangkan pita *no-trade* dan menaikkan `rho10` ke `0,00519`).
- Seluruh runner penuh selesai dalam `132,64s` pada `8` worker (`c1, c2, c5..c10 = tercapai`; `c3, c4 = belum tercapai`).
- Output `outputs/day004j/results.json`, 8 grafik SVG `outputs/figures/day004j_*.svg`, `projects/rust/day004j_deep_hedging/README.md`, serta [day004j_quant_deep-hedging.md](project-explanations/day004j_quant_deep-hedging.md).

## [Hari 004i] — 2026-11-22 · Perbaikan day004h + Cointegration & trading OU optimal (Rust, Bonus)

### Diperbaiki (Bagian A — `day004h`)
- `projects/rust/day004h_rough_bergomi`: mengganti skema hybrid $\kappa=1$ menjadi titik optimal $L^2$ Bennedsen–Lunde–Pakkanen (`BlpOptimal`) serta membandingkan tiga skema (`RightEndpoint`, `BlpOptimal`, `VarianceMatching`) pada $n \in \{50, 100, 250, 500\}$. Dengan `BlpOptimal`, bias variansi turun dari `+4,94%..+3,23%` menjadi `-0,062%..-0,039%`, sehingga `c3`, `c4`, dan `c6` kini seluruhnya `tercapai`. Menambahkan uji martingal Cholesky + kuantil bootstrap (`[0,9732; 0,9998; 1,0271]`), ambang Bonferroni a priori pada `c2` (`z <= 4,12` untuk `1275` pasangan), serta pemisahan 3 kondisi kalibrasi (`same-scheme-same-n`: `bias_H = +0,0719`, mengonfirmasi `c8 = belum tercapai` akibat *ridge* identifiabilitas datar).

### Ditambahkan (Bagian C — `day004i`)
- Project Rust stable mandiri `projects/rust/day004i_pairs_trading/` (*zero external crates*, `xoshiro256++`, `std::thread::scope` berurutan blok tetap, JSON 17-digit, dan 7 grafik SVG) pada data sintetis:
  - **Bagian 1**: Transisi OU eksak vs Euler, MLE AR(1) tertutup vs numerik (`diff = 2,12e-6`), dan replikasi $R=20.000$ bias Kendall/Marriott–Pope (rasio `1,04..1,09`).
  - **Bagian 2**: Waktu lintasan pertama tertutup vs BVP beda hingga vs MC ($R=200.000$), ambang optimal Bertram $a^* = -0{,}01574$ (`0,445 SD`, `R(a*) = 0,2044`), serta verifikasi MC 200 tahun (`z = 0,64`).
  - **Bagian 3**: Simulasi Dickey–Fuller ($T=1000, R=10^6$: `q05 = -2,8641`), Engle–Granger ($R=20.000$: `q05 = -3,3531`), regresi palsu (`93,26%` $|t|>1{,}96$), dan Johansen trace bivariat (`q95 = 17,997`, *power* 2 thn `81,81%`, `c5 = belum tercapai`).
  - **Bagian 4**: *Backtest* bergulir ($W \in \{1, 2, 5\}$, $R=2.000\times 10$ thn) dengan akuntansi MTM harian, filter EG pada pasangan *spurious* (`-0,00061 ± 0,00038`), *structural break* ($\theta: 16 \to 2$), dan kurva biaya.
- Seluruh runner penuh selesai dalam `3,67s` pada `8` worker (`c1..c4, c6..c8 = tercapai`; `c5 = belum tercapai`).
- Output `outputs/day004i/results.json`, 7 grafik SVG `outputs/figures/day004i_*.svg`, `projects/rust/day004i_pairs_trading/README.md`, serta [day004i_quant_pairs-trading.md](project-explanations/day004i_quant_pairs-trading.md).

## [Hari 004h] — 2026-11-22 · Perbaikan day004g + Volatilitas kasar: model rough Bergomi (Rust, Bonus)

### Diperbaiki (Bagian A — `day004g`)
- `projects/rust/day004g_market_making`: memperbaiki orde ekstrapolasi Richardson di `c4` menggunakan orde empiris $p = 1{,}017$ dengan propagasi SE CRN (`CE_Rich = 66,2684 ± 0,0295`, $z = 0{,}23$); menambahkan simulator waktu-kontinu *Lewis–Shedler thinning* bebas-$\Delta t$ (`CE_cont = 66,2763`, cocok dengan Forward Kolmogorov pada $\mathbb{E}[\mathrm{exec}]$ $z=0{,}59$ dan $\operatorname{Var}(q_T)$ $z=0{,}60$, `c5 = tercapai`) serta audit $\Delta t \in \{10^{-3}; 5\times 10^{-4}; 2{,}5\times 10^{-4}; 1{,}25\times 10^{-4}\}$; memperbaiki `exact_as_hjb` agar memakai tabel penuh $(t, q)$ sehingga reduksi $\varepsilon = 0$ pulih (`66,3191` vs `66,3191`); dan menyelaraskan `c1`–`c9` antara `results.json` dan dokumen penjelasan.

### Ditambahkan (Bagian C — `day004h`)
- Project Rust stable mandiri `projects/rust/day004h_rough_bergomi/` (*zero external crates*, `xoshiro256++`, `std::thread::scope` berurutan blok tetap, JSON 17-digit, dan 7 grafik SVG) yang mengimplementasikan:
  - **Bagian 1**: Kovarians Volterra eksak (${}_2F_1$ vs Gauss–Legendre bebas singularitas, `max_rel_err = 2,12e-10`), referensi Cholesky $2n\times 2n$ ($n=50, R=200.000$), dan bias skema hybrid $\kappa = 1$ titik kanan ($n \in \{50, 100, 250, 500\}$, $H=0{,}1$ dan $H=0{,}5$).
  - **Bagian 2**: Uji martingal variansi/harga & *variance swap* ($T \in \{0{,}25; 0{,}5; 1\}$), serta pembanding MC log-Euler vs estimator bersyarat Black–Scholes (`VRF = 2,16..308,4`, paritas put-call `2,45e-14`).
  - **Bagian 3**: *Smile* $13 \times 5$ ($R=100.000, n=250$), regresi *skew* ATM $\ln\psi(T)$ vs $\ln T$ (`slope(H=0,1) = -0,3850 ± 0,0128`; `slope(H=0,5) = -0,0404 ± 0,0253`), dan pembanding Markov $H=0{,}5$ di $T=0{,}1$.
  - **Bagian 4**: Pasar sintetis ($R=200.000, n=500$), kalibrasi Nelder–Mead CRN ($\hat{H} = 0{,}1629$), profil $H$, korelasi Hessian $H$–$\eta$ (`0,7915`), 30 replikasi (`bias_H = +0,0652`), serta salah spesifikasi horizon ($T \ge 0{,}5$ vs $T \le 0{,}1$).
- Seluruh runner penuh selesai dalam `104,42s` pada `8` worker (`c1, c2, c5, c7, c9 = tercapai`; `c3, c4, c6, c8 = belum tercapai` akibat bias variansi $+3{,}2\%$–$+4{,}9\%$ skema hybrid titik kanan).
- Output `outputs/day004h/results.json`, 7 grafik SVG `outputs/figures/day004h_*.svg`, `projects/rust/day004h_rough_bergomi/README.md`, serta [day004h_quant_rough-bergomi.md](project-explanations/day004h_quant_rough-bergomi.md).

## [Hari 004g] — 2026-11-22 · Market making optimal: Guéant–Lehalle–Tapia, HJB, dan salah spesifikasi (Rust, Bonus)

### Ditambahkan
- Project Rust stable mandiri `projects/rust/day004g_market_making/` (*zero external crates*, `xoshiro256++`, `std::thread::scope`, JSON 17-digit, dan 7 grafik SVG) yang mengimplementasikan:
  - **Bagian 1**: Solver eksak sistem-$v$ (Jacobi siklik, *scaling-and-squaring*, RK4+Richardson dengan galat relatif maks `2,80e-11`), solver HJB FD nonlinier independen bentuk $\theta$ (orde konvergensi $\Delta t$ `1,001–1,003`), verifikasi simetri/monotonisitas kuotasi, celah spektral (`1,277564`) & batas stasioner, hampiran *closed-form*, serta sensitivitas $Q \in \{10, 20, 40\}$.
  - **Bagian 2**: Simulator Monte Carlo CRN ($R = 200.000$ lintasan, $\mathrm{CE}_{\mathrm{Rich}} = 66{,}2880$ vs eksak `66,2616`, $z = 2{,}20$), pembanding ODE Forward Kolmogorov (`c5 = belum tercapai` karena efek diskretisasi eksekusi simultan Bernoulli pada $\Delta t = 5\times 10^{-4}$ yang meredam $\operatorname{Var}(q_T)$ menjadi `60,6586` vs `62,0174`), dan perbandingan 4 strategi (`glt_optimal`, `avellaneda_stoikov`, `symmetric_fixed`, `tight_fixed_0.1`).
  - **Bagian 3**: Studi salah spesifikasi (*adverse selection* $\varepsilon \in \{0; 0{,}02; 0{,}05; 0{,}1\}$, salah $\sigma \in \{0{,}5\sigma, \sigma, 1{,}5\sigma\}$, salah intensitas $A/k \pm 30\%$, dan *drift* $\mu \in \{-0{,}2; -0{,}05; 0; 0{,}05; 0{,}2\}$).
- Seluruh runner penuh selesai dalam `47,05s` pada `8` worker (`c1..c4, c6..c8 = tercapai`, `c5 = belum tercapai`).
- Output `outputs/day004g/results.json`, 7 grafik SVG `outputs/figures/day004g_*.svg`, `projects/rust/day004g_market_making/README.md`, serta [day004g_quant_market-making.md](project-explanations/day004g_quant_market-making.md).

## [Hari 004f] — 2026-11-22 · Audit tail day004e + port lengkap day004a–4e & valuasi proyek baterai AFNS (Rust, Bonus)

### Diperbaiki (Bagian A)
- `projects/go/day004e_power_storage`: menambahkan audit *expanded-tail* `[-1000, 5000] EUR/MWh` (`expanded_tail_38`) dengan *common random numbers* kondisional pada bin interior `fine_33`, uji unit overflow/representasi tail/CRN/determinisme worker, serta menjaga seluruh hasil asli `17/33` bin tidak berubah. Massa tail atas turun dari `1,400%` menjadi `0,000%` dan bawah dari `0,431%` menjadi `0,00616%`, dengan kesepakatan aksi evaluasi `100%` (`48.000/48.000`) terhadap `DP-33` (`selisih = 0,00 EUR/hari`).

### Ditambahkan (Bagian C)
- Project Rust stable mandiri `projects/rust/day004f_energy_transition/` (*zero external crates*, `xoshiro256++`, `std::thread::scope`, JSON 17-digit, dan 7 grafik SVG) yang memport penuh `day004a`–`day004e` serta menambahkan **Panel F** (valuasi proyek baterai 10 tahun didiskontokan kurva AFNS, sensitivitas fit `4b/4c/4d`, durasi, konveksitas, KRD, PV01, dan *hedge* dua obligasi).
- Seluruh runner penuh selesai dalam `587,02s` pada `8` worker dengan `all_technical_passed = true` (`NPV_base = 734.424,80 EUR`, durasi `5,14y`).
- Output `outputs/day004f/results.json`, 7 grafik SVG `outputs/figures/day004f_*.svg`, `projects/rust/day004f_energy_transition/README.md`, serta [day004f_rust-afns-energy-storage.md](project-explanations/day004f_rust-afns-energy-storage.md).

## [Hari 004e] — 2026-11-22 · Harga listrik negatif dan arbitrase baterai (Go, Bonus)

### Ditambahkan
- Project Go 1.22+ mandiri `projects/go/day004e_power_storage/` (*standard library* saja, tanpa impor `day004d`, `MainSeed = 2026112205`, `KernelSeed = 2026112215`, `EvalSeed = 2026112225`, `VerifySeed = 2026112235`, `xoshiro256++`, paralelisme deterministik per chunk, JSON 17-digit, dan 5 grafik SVG):
  - **Verifikasi Teknis (`c1..c8 = tercapai`, `0,70s` pada 8 worker)**: distribusi stasioner eksak 3-rezim (`residual = 1,04e-17`), momen *compound Poisson* & transisi satu langkah cocok terhadap MC `200k` dalam `4 MCSE`, Bellman 4 jam cocok terhadap enumerasi *brute force* `625` lintasan (`diff = 1,14e-13`), residual Bellman nol pada grid 17 & 33 bin, nol pelanggaran SoC/daya, nol pelanggaran dominasi *perfect foresight*, dan determinisme bit-identik `1` vs `8` worker.
  - **Model Pasar Listrik Sintetis (`N = 2.000` hari evaluasi, *burn-in* `60` hari = `48.000` jam)**: `5.608` jam harga negatif (`11,68%` di `1.240/2.000` hari), `2.061` jam `scarcity`, `1.029` jam `oversupply`, `204` jump non-nol (`8` jam multi-jump $N>1$), rentang harga `[-354,69, 1041,92] EUR/MWh`.
  - **Evaluasi Berpasangan CRN 5 Strategi (`4 MWh` baterai, degradasi `2 EUR/MWh`, nilai terminal `45 * 0.9 * soc`)**:
    - `stochastic_dp_33bin`: mean `236,09 ± 4,73 EUR/hari` (median `192,98`, VaR 5% `27,59`, ES 5% `+4,87`, EFC `0,932`, regret `252,30 ± 4,56`).
    - `stochastic_dp_17bin`: mean `231,90 ± 4,75 EUR/hari` (median `189,54`, VaR 5% `22,55`, ES 5% `-1,85`, EFC `1,020`, regret `256,49 ± 4,60`).
    - `threshold_policy` (`P <= 0` charge, `P >= 200` discharge): mean `116,01 ± 4,41 EUR/hari` (median `77,55`, VaR/ES 5% `0,00`, EFC `0,175`, regret `372,38 ± 4,40`).
    - `perfect_foresight_dp` (batas atas bersyarat): mean `488,39 ± 7,16 EUR/hari` (EFC `2,505`); `no_battery` (`0,00 EUR/hari`).
    - Selisih berpasangan 95%: `DP-33 - Threshold = +120,08 ± 3,47` (`[113,29, 126,88]`), `DP-17 - Threshold = +115,89 ± 3,49` (`[109,06, 122,73]`), dan `DP-33 - DP-17 = +4,19 ± 1,26 EUR/hari` (`[1,72, 6,66]`).
- Output `outputs/day004e/results.json`, 5 grafik SVG `outputs/figures/day004e_*.svg`, serta dokumen penjelasan [day004e_quant_power-storage.md](project-explanations/day004e_quant_power-storage.md).

### Diperbarui
- `README.md` (tabel progres baris `4e` Go via `scripts/update_readme.py`), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Hari 004d — pemeliharaan A] — 2026-11-22 · Audit penyajian interval & ringkasan robust `day004d`

### Diperbaiki
- `projects/go/day004d_afns_interval_calibration`: menambahkan `physically_valid_covered_count` (memisahkan interval `kp11` yang mencakup nilai benar tetapi berbatas bawah non-positif: `Basic 0/100`, `Studentized 4/100`, `Wald 6/100`), ringkasan lebar robust (`q25_width`, `q75_width`, `iqr_width`, `p95_width`, `max_width`), median lebar per strata `kp11_hat`, `technical_scope_note` pada `acceptance_criteria`, uji unit `TestSummarizeMethodRobustAndPhysicalCounts`, serta klarifikasi pada README dan dokumen penjelasan (mempertahankan seluruh hasil simulasi mentah & cakupan identik bit-demi-bit).

## [Hari 004d] — 2026-11-22 · AFNS — interval bootstrap yang peka bias dan batas parameter (Go, Bonus)

### Ditambahkan
- Project Go 1.22+ mandiri `projects/go/day004d_afns_interval_calibration/` (`zero external modules`, `MainSeed = 2026112204`, `xoshiro256++` + `SplitMix64`, paralelisme goroutine deterministik per *chunk*, `FastLogLikelihood` *steady-state* Riccati, penulis JSON 17 digit & 4 grafik SVG):
  - **Verifikasi Teknis (`c1..c5 = tercapai`, `369,51s` pada 8 worker)**: jangkar Gaussian gabungan $T=5$ (3 tenor) cocok terhadap Kalman + *RTS smoother* (`ll_diff = 5,68e-13`, `fast_ll_diff = 5,54e-13`, `mean_diff = 3,16e-16`, `cov_diff = 6,39e-17`), skor FD vs Richardson ($\le 3,38\cdot 10^{-7}$), determinisme bit-identik `1` vs `8` worker pada fixture cepat, serta `100/100` outer dan `10.000/10.000` refit bootstrap dalam bernilai *finite* (`0` interval invalid).
  - **Perbandingan Berpasangan 5 Metode Interval 95% (`H=20y`, $R=100 \times B=100$ + Hessian $\widehat{\text{SE}}^*$)**:
    - `kp11 (0.05)`: `Percentile` runtuh ke `14,0%` (`[8,5%, 22,1%]`); `Basic` mencapai `95,0%` (`[88,8%, 97,9%]`) tetapi `100/100 (100%)` berbatas bawah $\le 0$ (non-fisik); `Wald` `85,0%` (`79%` non-fisik); `Studentized` `86,0%` (`87%` non-fisik); `Log-Basic` menjamin `0%` non-fisik (`2%` OOB) namun cakupannya hanya `49,0%` (`[39,4%, 58,7%]`).
    - `theta1 (0.045)`: `Studentized` (*bootstrap-t*) menaikkan cakupan dari `52,0%` (`Wald`), `46,0%` (`Percentile`), dan `47,0%` (`Basic`) menjadi **`72,0%`** (`[62,5%, 79,9%]`, median lebar naik $2\times$ menjadi `0,0462`), namun masih sensitif terhadap $\hat{\kappa}_1$ luar (`94,0%` bila $\hat{\kappa}_1 \le 0{,}2079$ vs `50,0%` bila $\hat{\kappa}_1 > 0{,}2079$) dan 2 outlier regularisasi Hessian (`mean_w = 19,12`).
- Output `outputs/day004d/results.json`, 4 grafik SVG `outputs/figures/day004d_*.svg`, serta dokumen penjelasan [day004d_quant_afns-interval-calibration.md](project-explanations/day004d_quant_afns-interval-calibration.md).

### Diperbarui
- `README.md` (tabel progres baris `4d` Go via `scripts/update_readme.py`), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Hari 004c — pemeliharaan A] — 2026-11-22 · Diagnostik presisi pencarian garis `day004c`

### Diperbaiki
- `projects/go/day004c_afns_bias_correction`: menambahkan diagnostik penghentian pencarian garis per fit (`min_alpha_tested`, `last_step_norm`, `candidate_bit_identical`, `last_obj_change`, `obj_bit_identical`, `line_search_failure_cause` serta agregasi `step_underflow_plateau` vs `armijo_not_met` vs `invalid_objective_or_gradient`) di `optim.go`, `kalman.go`, `jackknife/study.go`, `bootstrap/study.go`, dan `cmd/run/main.go`, plus uji unit plateau vs gagal Armijo non-plateau di `optim_test.go`.
- Memverifikasi kesetaraan penuh terhadap `results.json` awal (`206,14s`, seluruh parameter, log-likelihood, sampel, dan status identik bit-demi-bit) serta membuktikan seluruh `5.000/5.000` refit bootstrap berhenti pada lantai presisi `float64` (`4.628` `step_underflow_plateau`, `372` `armijo_not_met` di $\alpha = 2^{-34}$ dengan perubahan $\sim 1\text{–}4\text{ ULP}$, `2.840` berobjektif identik bit-demi-bit, `0` tak-valid).

## [Hari 004c] — 2026-11-22 · AFNS — koreksi bias mean-reversion dan inferensi sampel terbatas dengan jackknife serta bootstrap parametrik (Go, Bonus)

### Ditambahkan
- Project Go 1.22+ mandiri `projects/go/day004c_afns_bias_correction/` (`zero external modules`, `MainSeed = 2026112203`, `xoshiro256++` + `SplitMix64`, paralelisme goroutine deterministik per *chunk*, `FastLogLikelihood` *steady-state* Riccati, penulis JSON 17 digit & 4 grafik SVG):
  - **Jangkar Eksak & Verifikasi Teknis (`c1..c5 = tercapai`)**: Gaussian gabungan $T=5$ (3 tenor) cocok terhadap Kalman + *RTS smoother* (`ll_diff = 5,68e-14`, `fast_ll_diff = 5,68e-14`, `mean_diff = 5,55e-16`, `cov_diff = 6,39e-17`), skor FD vs Richardson ($\le 2,75\cdot 10^{-7}$), uji aljabar pembatalan $c/H$ jackknife (`1,39e-17`), dan determinisme bit-identik `1` vs `8` worker pada fixture cepat.
  - **Bagian 1 (Jackknife Temporal Berpasangan $H \in \{20, 80\}$ tahun mingguan, $R=50$, prefiks 80y bersama, tanpa *clamping*)**: pada `20y`, bias `kp11` turun $+0{,}3170 \to +0{,}0994$ (`RMSE` `0,4299 -> 0,3546`), `kp22` $+0{,}2130 \to +0{,}0463$ (`RMSE` `0,4046 -> 0,4165`), `kp33` $+0{,}1821 \to -0{,}0715$ (`RMSE` `0,3059 -> 0,3730`), namun memunculkan `40%` estimasi $\hat{\kappa}_1 \le 0$ (`32%` di `80y`), serta kegagalan batas paruh-sampel pada `20y half1 Rep 28` dan `80y half1/half2 Rep 30` (yang melonjakkan `RMSE` jackknife `theta1` di `80y` menjadi `6,28x`).
  - **Bagian 2 (Bootstrap Parametrik `20y` mingguan, $R=50 \times B=100 = 5{,}000$ refit penuh)**: `5.000/5.000` refit bernilai *finite* (`50/50` interval luar valid memenuhi ambang $\ge 95/100$), memangkas bias sekaligus RMSE seluruh ketiga $K^{\mathbb{P}}_{ii}$ (`kp11`: bias `+0,3170 -> +0,1014`, `RMSE 0,4299 -> 0,3172` dengan `38%` $\le 0$; `kp22`: `+0,2130 -> +0,0034`, `RMSE 0,4046 -> 0,3446`; `kp33`: `+0,1821 -> -0,0282`, `RMSE 0,3059 -> 0,2476`).
  - **Cakupan Interval 95% (Wald Hessian vs Bootstrap Persentil + Wilson 95% CI, denominator $R=50$)**: interval persentil bootstrap naif untuk `kp11` runtuh ke `2,0%` (`1/50`, Wilson `[0,35%, 10,5%]`) dibanding Wald `76,0%` karena bias ke atas ganda pada simulasi bootstrap, dan untuk `theta1` tetap rendah di `42,0%` (`21/50`, Wilson `[29,4%, 55,8%]`) dibanding Wald `46,0%`.
- Output `outputs/day004c/results.json` (`180,13s` pada 8 worker), 4 grafik SVG `outputs/figures/day004c_*.svg`, serta dokumen penjelasan [day004c_quant_afns-bias-correction.md](project-explanations/day004c_quant_afns-bias-correction.md).

### Diperbarui
- `README.md` (tabel progres baris `4c` Go via `scripts/update_readme.py`), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Hari 004b — pemeliharaan A] — 2026-11-22 · Diagnostik penghentian optimizer & audit jumlah tes `day004b`

### Diperbaiki
- `projects/go/day004b_afns_inference`: menambahkan alasan penghentian BFGS eksplisit (`gradient_tolerance`, `boundary_stationary`, `line_search_failed`, `max_iterations`, `invalid_objective_or_gradient`) beserta diagnostik `stage1`, `stage2`, `best_stage`, `iterations_best_stage`, `iterations_cumulative`, dan `raw_grad_norm_opt` pada `optim.go`, `kalman.go`, `study.go`, dan `cmd/run/main.go`.
- Menghapus reklasifikasi otomatis `line_search_failed` sebagai `converged = true` dan membatasi pemilihan tahap-2 ke perbaikan ketat `res2.Fun < res1.Fun` (`est_loglik` tetap identik bit-demi-bit pada `max_ll_diff = 0`, sambil mengeliminasi pergeseran koordinat datar $\le 1{,}61\times 10^{-8}$ pada 71 replikasi seri serta membuktikan 4 kasus sebelumnya non-konvergen interior sebenarnya mencapai `max_iterations` 150 di tahap 2).
- Memperbarui [day004b_quant_afns-inference.md](project-explanations/day004b_quant_afns-inference.md) dan [projects/go/day004b_afns_inference/README.md](../projects/go/day004b_afns_inference/README.md) sesuai hasil audit tes terkini (`9` paket, `15` tes utama, `4` subtes, `54,76s`).

## [Hari 004b] — 2026-11-22 · AFNS — bias sampel terbatas, rentang kalender (long-span), dan frekuensi observasi (infill) (Go, Bonus)

### Ditambahkan
- Project Go 1.22+ mandiri `projects/go/day004b_afns_inference/` (`zero external modules`, `MainSeed = 2026112202`, `xoshiro256++`, paralelisme deterministik per replikasi, optimisasi *steady-state* Riccati pada `FastLogLikelihood`, penulis JSON 17 digit & 5 grafik SVG):
  - **Bagian 1 (Jangkar Eksak, Verifikasi Skor & Determinisme)**: jangkar Gaussian gabungan penuh $T=5$ (3 tenor) cocok terhadap Kalman + *RTS smoother* (`ll_diff = 3,41e-13`, `fast_ll_diff = 3,55e-13`, `mean_diff = 2,83e-16`, `cov_diff = 6,39e-17`); skor FD vs Richardson sepanjang studi ($\le 4{,}34\cdot 10^{-7}$); determinisme bit-identik `1` vs `8` worker pada fixture cepat.
  - **Bagian 2a (Replikasi Baseline `1000w`, $R=50$)**: terpisah dari konfigurasi tepat $20$ tahun (`T=1040`), seluruh $11$ parameter konsisten dengan acuan `day004a` dalam $3\text{ MCSE}$ gabungan (`max |z| = 2,82` pada `kp33`, `10/11` dalam $2\text{ MCSE}$).
  - **Bagian 2b (Long-Span Mingguan $\{10, 20, 40, 80\}$ tahun, $R=50$, prefiks 80y bersama)**: bias $K^{\mathbb{P}}_{ii}$ meluruh konsisten $\propto 1/H$ (`kp11`: $+0{,}4657 \to +0{,}2241 \to +0{,}0983 \to +0{,}0451$, OLS slope $+4{,}84 \pm 0{,}94$; `kp22`: $+0{,}4254 \to +0{,}1998 \to +0{,}1007 \to +0{,}0731$, OLS $+4{,}12 \pm 0{,}84$; `kp33`: $+0{,}3590 \to +0{,}2026 \to +0{,}0981 \to +0{,}0452$, OLS $+3{,}56 \pm 0{,}88$), dengan produk $\text{bias} \times H \approx 3{,}6\text{–}5{,}8$.
  - **Bagian 2c (Infill 20 tahun $\Delta \in \{1/12, 1/52, 1/252\}$, $R=50$, memakai ulang `longspan_20y_weekly`)**: peningkatan frekuensi hingga harian ($T=5{,}040$) gagal menurunkan RMSE/bias *drift* (`daily/monthly RMSE`: `kp11 = 0,980`, `kp22 = 1,181`, `kp33 = 0,936`), sementara parameter penampang dan difusi menyusut tajam (`lambda = 0,012`, `sigma_eps = 0,003`, `sigma1 = 0,217`, `sigma2 = 0,100`, `sigma3 = 0,128`).
  - **Ringkasan Utuh & Diagnostik Hessian**: seluruh $50/50$ replikasi dipertahankan tanpa eksklusi kasus gagal konvergen atau batas aktif (`1/50` batas aktif di `1000w`, `10y`, `40y`, `80y`, `20y monthly`; `0/50` di `20y weekly` & `daily`), cakupan Wald + interval binomial Wilson 95% dilaporkan per parameter (`theta1` `34%–48%` di $10\text{–}40\text{y}$, naik ke `72%` di $80\text{y}$).
- Output `outputs/day004b/results.json` (`41,93s` total pada 8 worker), 5 grafik SVG `outputs/figures/day004b_*.svg`, serta dokumen `docs/project-explanations/day004b_quant_afns-inference.md`.

### Diperbarui
- `README.md` (tabel progres baris `4b` Go via `scripts/update_readme.py`), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Hari 004a — pemeliharaan B] — 2026-11-22 · Kriteria penerimaan subruang derau PCA `day004a`

### Diperbaiki
- `projects/go/day004a_term_structure`: mengubah penghitungan penerimaan PCA pada `internal/pca/pca.go` dan `cmd/run/main.go` sehingga `c9c_pca_all10_sorted_eigenvalues_within_3se` tetap dicatat sebagai diagnostik efek statistik urutan Marchenko–Pastur pada 7 mode derau identik (`false`), sedangkan status agregat `c9_pca_eigenvalues_cosine_and_signs` (`true`, `"tercapai"`) bertumpu pada PC1–PC3 dalam 3 SE, rata-rata *noise bulk* PC4–PC10 dalam 3 SE, kosinus 3 eigenvektor $> 0{,}99$, dan pola tanda `[0, 1, 2]`. `all_passed` tetap `false` karena status MLE Bagian 3 masih `sebagian`. Memperbarui tes unit serta dokumentasi `day004a`.

## [Hari 004a] — 2026-11-22 · Struktur suku bunga: Nelson–Siegel, AFNS dan filter Kalman (Go, Bonus)

### Ditambahkan
- Project Go 1.22+ murni `projects/go/day004a_term_structure/` (nol modul eksternal, paralelisme *goroutine* deterministik per *chunk*, `xoshiro256++` dengan `MainSeed = 20261122`, aljabar linear LU/Cholesky/Thomas/Jacobi/`MatExpSeries` buatan sendiri, kuadratur Gauss–Legendre, RK4 + ekstrapolasi Richardson, optimizer BFGS, penulis JSON 17 digit & 8 grafik SVG):
  - **Bagian 1 (Nelson–Siegel(–Svensson), Bootstrap, Interpolasi & Risiko)**: evaluasi stabil deret Taylor untuk $\tau$ kecil vs pembatalan naif (`g1RelErr = 5.91e-5` di $\tau=10^{-12}$), verifikasi $y(\tau) = \frac{1}{\tau}\int_0^\tau f(s)ds$ (`max_err = 6.94e-18`) dan limit $\tau \to 0, \infty$, *bootstrap* par semi-tahunan $0.5\text{–}30$ tahun (`max_err = 2.78e-16`), perbandingan stabilitas derau par $R=200$ (`0` *forward* negatif pada keduanya; `TV(f)` `0.300` LogLin vs `0.422` Spline, `yRMSE` `0.823` vs `0.688 bp`), metrik risiko obligasi 10y 4% (`ModDur relErr = 5.84e-11`, `Conv relErr = 1.12e-7`, jumlah KRD = $D_{\text{eff}}$ dengan galat `0`), PV01 swap 10y (`$811.01/1M`), dan lindung nilai netral dua KRD (`5y4% + 10y2%`, residual `< 5e-16`).
  - **Bagian 2 (AFNS, ODE Riccati, Dinamika $\mathbb{P}$ & Premi Jangka Waktu)**: penurunan tertutup $B(\tau)$ (pemuatan NS eksak) dan $-A(\tau)/\tau$ (CDR 2011; `-10.09 bps` di 10y, `-59.98 bps` di 30y) cocok vs RK4/Richardson (`1.16e-15`), transisi segitiga bawah $\Phi(\Delta)$ vs `MatExpSeries` (`1.11e-16`), $Q_\Delta$ Van Loan vs Gauss–Legendre (`4.74e-20`), uji MC $200\text{k}$ transisi 1y (`max_z = 2.68`), harga risiko afinitas $(\lambda_0, \lambda_1)$, dan premi jangka waktu 10y rata-rata jangka panjang tertutup `+173.04 bps` vs MC $100\text{k}$ `+172.21 ± 0.38 bps` (`z = 2.19`).
  - **Bagian 3 (Simulasi, Filter Kalman, RTS Smoother, MLE & Replikasi)**: jangkar Gaussian gabungan penuh $T=5$ (3 tenor) cocok terhadap Kalman & *RTS smoother* (`ll_diff = 2.84e-14`, `mean_diff = 7.27e-16`, `cov_diff = 1.24e-16`), MLE BFGS 11 parameter ($T=1000$, `est_ll = 58231.66 > true_ll = 58225.07`, skor vs Richardson `2.32e-10`), studi replikasi $R=50$ (`50/50` $\ell_{\text{MLE}} \ge \ell_{\text{true}}$; seluruh 5 parameter teridentifikasi kuat $\lambda, \sigma_{1..3}, \sigma_\varepsilon$ memenuhi `|bias| < 2 SE_rep` dan cakupan `90%–96%`, sementara $K^{\mathbb{P}}_{ii}$ menunjukkan bias Kendall $+0.21\text{/thn}$), dan uji kesalahan spesifikasi DNS (`loglik_drop = 767.51`).
  - **Bagian 4 (PCA Perubahan Yield, $T=5000, R=100$)**: tiga faktor pertama menjelaskan `82.90%` varians (`0, 1, 2` perubahan tanda), eigenvalue empiris PC1–PC3 cocok dalam `1.33 SE` dan kosinus eigenvektor `0.99995, 0.99923, 0.99748` ($> 0.99$), rata-rata *bulk* derau PC4–PC10 cocok $2\sigma_\varepsilon^2$ (`z = 0.28`), sementara mode terurut individual terpecah oleh statistik orde Marchenko–Pastur.
- Output `outputs/day004a/results.json`, 8 grafik SVG `outputs/figures/day004a_*.svg`, serta dokumen penjelasan `docs/project-explanations/day004a_quant_term-structure.md`.

### Diperbarui
- `README.md` (tabel progres baris `4a` Go via `scripts/update_readme.py`), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Hari 004a — pemeliharaan A] — 2026-11-22 · Pembersihan bukti tes `day003e`/`day003f` & penyelarasan bendera C8 `day003e`

### Diperbaiki
- `day003e` & `day003f`: menjalankan `gofmt -l .`, `go vet ./...`, dan `go test -race -count=1 ./...` pada seluruh paket (`5/5` paket `day003e`, `8/8` paket `day003f`) dan mencatat keluaran nyata pada `docs/project-explanations/day003e_quant_cva-wrong-way.md` dan `day003f_quant_ruin-theory.md`.
- `day003e`: memisahkan bendera penerimaan C8 pada `cmd/run/main.go` menjadi `c8a_collateral_threshold_monotonicity: true`, `c8b_collateral_mpor_clean_schedule_convergence: true`, `c8c_collateral_mpor_raw_coupon_convergence: false`, `c8_collateral_threshold_and_mpor_convergence: false`, `c8_status: "sebagian"`, dan `all_passed: false` konsisten dengan dokumentasi; seluruh angka lain di `outputs/day003e/results.json` terbukti bit-identik.

## [Hari 003f] — 2026-11-21 · Teori ruin Cramér–Lundberg dan simulasi kejadian langka (Go, Bonus)

### Ditambahkan
- Project Go 1.22+ murni `projects/go/day003f_ruin_theory/` (nol modul eksternal, paralelisme *goroutine* deterministik per *chunk*, `xoshiro256++`, sampler Gamma/Erlang/Pareto/Weibull/Lognormal/Poisson buatan sendiri, Brent, Golden Section, LU pivoting parsial, uji KS nol simulasi $O(n)$, penulis JSON 17 digit & 7 grafik SVG):
  - **Bagian 1 (Bentuk Tertutup, Momen & Defisit)**: akar Lundberg Brent & transformasi Laplace rasional LU untuk (A) Eksponensial (`R = 1/6`, `err = 4.16e-16`), (B) Erlang(2) (`R1 = 0.226765`, `err = 1.61e-15`), dan (C) Hipereksponensial-2 ($p_1 = p_2 = 0.5, \beta_1 = 2/3, \beta_2 = 2$, `CV = 1.2247 > 1`, `R1 = 0.130502`, `err = 5.83e-16`); verifikasi momen `200k` di $t=10$ (beserta audit jujur varians sampel Pareto karena $E[X^4] = \infty$) dan defisit Eksponensial(1) lolos uji KS ($p = 0.394, 0.985$).
  - **Bagian 2 (Rekursi Panjer / Beekman)**: pengapitan eksak `psi_low <= psi_exact <= psi_high` pada semua $h \in \{0.1, 0.05, 0.02, 0.01\}$ dan $u \in \{0..50\}$ ber-orde `0.997–0.999`, rasio Cramér–Lundberg $\to 1$, batas Lundberg berlaku, serta evaluasi ekor berat stabil hingga $u = 200$ (`Weibull ratio_vs_asym = 217.02`).
  - **Bagian 3 (MC Biasa & IS Eksponensial)**: MC `1.000.000` cocok `<= 1.47 SE` dan monoton dalam $T$; IS eksponensial menaksir peluang sampai `1.209e-10` ($u=100$) ber-SE relatif `0.045%–0.062%` (VRF waktu `4.82e6x–1.42e11x`); *tilting* salah ($0.7R, 1.3R$) tetap tak-bias bervariansi `3.25x–10.11x` lebih tinggi.
  - **Bagian 4 (Ekor Berat & Asmussen–Kroese)**: pembuktian divergensi $M_X(0.1)$ hingga $x_{\max}=500$ (`1.36e14` Pareto, `4.53e7` Weibull); estimator AK berbobot-ukuran (`200k`) cocok dengan batas Panjer $h=0.01$ sampai $u = 200$ (`relSE = 0.092%` Pareto, VRF waktu hingga `3.49e5x`) vs MC biasa & asimtotik subeksponensial.
  - **Bagian 5 (Reinsurans & Modal)**: kelebihan rugi $\min(X, M)$ ($\xi = 0.4$) dengan solusi tertutup (A), optimisasi retensi $M^*_A = 1.529$ & $M^*_C = 1.760$, serta penghematan modal awal $u^*(\varepsilon)$ `25.0%–33.1%` pada $\varepsilon \in \{10^{-2}, 10^{-3}, 10^{-4}\}$.
- Output `outputs/day003f/results.json`, 7 grafik SVG `outputs/figures/day003f_*.svg`, serta dokumen penjelasan `docs/project-explanations/day003f_quant_ruin-theory.md`.

### Diperbarui
- `README.md` (tabel progres baris `3f` Go via `scripts/update_readme.py`), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Hari 003e] — 2026-11-21 · CVA swap suku bunga: Hull–White, intensitas CIR dan wrong-way risk (Go, Bonus)

### Ditambahkan
- Project Go 1.22+ murni `projects/go/day003e_cva_wrong_way/` (nol dependensi eksternal, paralelisme *goroutine* deterministik per *chunk*, `xoshiro256++`, Gamma/Poisson eksak Ahrens–Dieter, kuadratur Golub–Welsch Gauss–Hermite & Gauss–Legendre, penulis JSON 17 digit & 7 grafik SVG):
  - **Bagian 1 (Hull–White 1-Faktor & Eksposur)**: simulasi bersama eksak $(x_t, I_t)$ dengan stabilisasi deret Taylor untuk $\Delta$ kecil; uji martingale (`max_gh_abs_err = 8.88e-16`, `mc_z <= 0.578`); *swaption* `2y × 8y` Jamshidian (`ITM=0.071464`, `ATM=0.026532`, `OTM=0.005768`, selisih vs kuadratur bebas-*kink* `<= 1.11e-16`, `mc_z <= 0.953`); profil eksposur kuartalan `200k` lintasan (`EPE = 0.017726` / `$17,726.10/1M`, puncak `EE = 0.031838` di $t=4$, `max_z = 2.010` di 41 tanggal).
  - **Bagian 2 (Intensitas CIR & Par CDS)**: verifikasi Feller ($2\kappa\theta = 0.025 \ge \xi^2 = 0.01$), kurva survival afin vs ODE Riccati RK4 (`max_err = 1.33e-15`), sampling eksak Poisson–Gamma vs Euler *full-truncation* (`Q(10) = 0.789127`), serta par CDS `1/3/5/10Y` (`126.68–141.75 bps`, `pv_prot_z <= 1.10`).
  - **Bagian 3 (CVA Independen & Sensitivitas)**: `CVA_anal = 0.00191515` (`$1,915.15/1M`), turunan analitik $\partial\text{CVA}/\partial\lambda_0$ vs FD pusat (`abs_err = 8.08e-14`), CS01 (`$1.60 / $5.69 / $7.28` per `$1M`), CVA MC waktu gagal eksplisit $\tau$ & Rao–Blackwellized (`z <= 0.57` di $m \in \{20, 40, 80\}$), dan konvergensi *paired* terhadap $m = 320$ (`9.67e-7 -> 3.81e-7 -> 1.57e-7`, *slope* `-1.31`).
  - **Bagian 4 (*Wrong-Way Risk*, *Netting* & Kolateral)**: kurva CRN $\text{CVA}(\rho)$ naik monoton `$1,080.34 -> $2,962.22/1M` ($\rho: -0.8 \to +0.8$); *netting* `5y payer + 10y receiver` hemat `36.88%` ($\rho=0$) dan identitas berlawanan arah nol eksak; kolateral MPOR $\delta=0.04$ lintas threshold $H \in \{0, 0.01, 0.05, \infty\}$ (`$112.77 -> $1,912.87/1M` di $\rho=0$) serta analisis MPOR $\delta \to 0$ (jadwal bersih $O(\sqrt{\delta})$ *slope* `0.454` vs lantai kupon mentah `$325/1M`).
- Output `outputs/day003e/results.json`, 7 grafik SVG `outputs/figures/day003e_*.svg`, serta dokumen penjelasan `docs/project-explanations/day003e_quant_cva-wrong-way.md`.

### Diperbarui
- `README.md` (tabel progres baris `3e` Go via `scripts/update_readme.py`), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Hari 003d] — 2026-11-21 · Risiko ekor: GARCH–EVT, VaR/ES dan backtesting (TypeScript, Bonus)

### Ditambahkan
- Project TypeScript murni `projects/typescript/day003d_tail_risk/` (`"strict": true`, nol dependensi runtime, paralelisme `worker_threads` deterministik, `xoshiro256++` 64-bit limb 32-bit, penulis JSON 17 digit & 7 grafik SVG):
  - **Bagian 1 (Distribusi eksak & EVT)**: Student-$t$ (`regularizedIncompleteBeta`, Newton+bisection, rumus tertutup ES baku vs kuadratur `<= 3.38e-14`), GPD (`<= 1.78e-15`), Pickands–Balkema–de Haan & Hill pada `N = 2.000.000` sampel inversi $t_{\text{std}}(5)$ ($\hat{\xi}_{\text{POT}}$ `0.1031 -> 0.1785` menuju `0.2`).
  - **Bagian 2 (GARCH-t)**: simulasi, rekonstruksi $\sigma_t^2$ (`2.71e-20`), skor analitik vs FD (`2.02e-6`), BFGS vs Nelder–Mead (`1.29e-14`), studi replikasi `R = 200` (`200/200` konvergen, `0` batas aktif, t-MLE unggul `1.53x–2.92x` MSE atas QMLE Gaussian), serta pembuktian aljabar $E[\varepsilon_t^4] = \infty$ ($D=-0.0116$) plus jangkar bermomen-4 berhingga ($t(12), D=0.1625$).
  - **Bagian 3 (Filtered EVT VaR/ES)**: evaluasi 4 metode di `R = 200` ($n=2500$) pada konvensi kerugian $L_t = -r_t$ (`Gaussian VaR 99.9%` bias `-32.41%`, `EVT RMSE 0.1024 < FHS 0.1304` dengan $z=6.21$, plus sensitivitas ambang $q \in \{0.85, 0.90, 0.95\}$).
  - **Bagian 4 (Backtesting)**: ukuran Kupiec (`100k` seri), daya klaster Markov Christoffersen (`20k`: `99.7%` / `81.2%`), distribusi nol simulasian sendiri Acerbi–Székely $Z_2$ (`30k`+`10k`), *rolling backtest* $40 \times 6000$ hari (`true_control rate99 = 1.009% ± 0.025%`, `gaussian_garch` ditolak `97.5%` Kupiec & `100%` $Z_2$), dan perbandingan deteksi perubahan rezim hari ke-3000 (`rolling` adapt $\hat{\alpha}_t \to 0.141$, pulih ke `1.042%` vs `fixed` `0.862%` ditolak `27.5%`).
- Output `outputs/day003d/results.json`, 7 grafik SVG `outputs/figures/day003d_*.svg`, serta dokumen penjelasan `docs/project-explanations/day003d_quant_tail-risk.md`.

### Diperbarui
- `README.md` (tabel progres baris `3d` TypeScript via `scripts/update_readme.py`), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Pemeliharaan] — 2026-11-21 · Rename sesi pertama harian (`1` → `1a`, `3` → `3a`) & sinkronisasi skrip

### Diubah
- Sesi pertama tiap hari kini secara konsisten berlabel huruf `a` (`days/day001a_quant_return-harian-kumulatif.ipynb`, `days/day003a_quant_volatilitas-lokal-dupire-ssvi.ipynb`, `outputs/figures/day001a_return-harian-kumulatif.png`, serta metadata `session: "a"`).
- `scripts/new_day.py`, `scripts/update_readme.py`, `scripts/run_all.py`, dan `tests/test_scripts.py` diselaraskan agar sesi pertama bernama `a` sambil tetap kompatibel membaca metadata lama, serta menyesuaikan struktur `projects/<bahasa>/`.

## [Hari 003c] — 2026-11-21 · Risiko sistemik jaringan: kliring Eisenberg–Noe, kaskade Watts & biaya kebangkrutan (Go, Bonus)

### Ditambahkan
- Project Go 1.22+ murni `projects/go/day003c_systemic_risk/` (hanya standard library, paralelisme goroutine deterministik per chunk, RNG `xoshiro256++`, solver LU buatan sendiri, pembangkit graf CSR Erdős–Rényi Batagelj–Brandes $O(n+m)$, penulis JSON 17 digit & SVG):
  - **C1 (Eisenberg–Noe)**: iterasi Picard, algoritma default fiktif, dan *brute-force* $2^n$ cocok hingga `4.05e-13` pada 210 jaringan acak kecil; anchor rantai & siklus 2 bank (`<= 1.11e-16`); benchmark $n=2.000$ bank (Poisson & Power-Law).
  - **C2 (Kaskade Watts)**: bukti invariansi urutan FIFO vs LIFO pada $n=100.000$; koreksi & verifikasi rumus pendekatan pohon Watts (2002) terhadap simulasi $R=200$ pada 9 nilai $c$ (`z <= 2.30`); batas fase $(c_1, c_2)$ via bisection untuk $\phi \in \{0.10, 0.18, 0.30\}$; distribusi ukuran kaskade 1 benih ($R=2.000$).
  - **C3 (Rogers–Veraart & Uji Stres)**: verifikasi $\alpha=\beta=1 \implies$ EN (`3.55e-15`) & rantai tertutup (`0.0`); uji stres Monte Carlo `20.000` skenario per $s \in \{0.2, 0.4, 0.6, 0.8\}$ (VaR 99%, ES 97.5%, amplifikasi RV/EN `~1.46x`); perbandingan ketahanan jaringan Poisson vs Pangkat-Hukum terhadap guncangan 20 bank acak vs top-20 hub.
- Output `outputs/day003c/results.json`, 5 grafik SVG `outputs/figures/day003c_*.svg`, serta 21 dokumen penjelasan proyek di `docs/project-explanations/` (`day001`–`day003c`).

### Diperbarui
- `README.md` (tabel progres baris `3c` Go dan relabel `2k` Ruby), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Hari 003c — pemeliharaan A] — 2026-11-21 · Perbaikan day003, day003b, relabel 2k, tautan relatif

### Diperbaiki
- `day003` (notebook "3a"): diagnosis gamma SSVI di $S_0$. Selisih gamma grid (`0.0380`) vs beda hingga harga (`0.0234`) bukan bug: di sudut singular $(S_0, t\to0)$ permukaan $\sigma_{loc}$ gamma bergantung pada regularisasi `t_min` dan tidak konvergen; di $S_0 \ne 100$ keduanya cocok (~1e-4 relatif). `pde_delta_gamma` kini memakai grid TETAP untuk beda hingga (opsi `x_bounds` di `solve_backward_european_call`); fungsi `gamma_diagnosis_ssvi`, tes baru, sel notebook, dan `results.json` diperbarui. Bias Euler MC diukur menyusut dengan jumlah langkah (CRN, 50/100/200/400).
- `day003b` (Rust): uji mean AC dengan antitetik dinyatakan vakum; ditambahkan uji mean tanpa antitetik (z O(1)); `sell-all-at-once` dicatat sebagai uji deterministik; dua slope limit kontinu (seluruh rentang dan ekor) plus dekomposisi galat yang membuktikan penjelasan pembatalan; kondisi kernel osilasi dan scan kelas "PD tetapi $x^*$ negatif".
- ID ganda `2g`: Ruby put Amerika dipindah menjadi `2k` (`projects/ruby/day002k_american_put`, `outputs/day002k/`); `outputs/day002g/results.json` tetap hasil AAD C++. Angka kunci Ruby identik dengan riwayat git (hanya waktu yang berbeda).
- Dokumen `day003b`: 14 tautan absolut mesin lokal diganti tautan relatif.

## [Hari 003b] — 2026-11-21 · Eksekusi optimal: Almgren–Chriss, dampak transien, likuiditas stokastik (Rust, Bonus)

### Ditambahkan
- Project Rust 2021 murni `projects/rust/day003b_optimal_execution/` (`#![forbid(unsafe_code)]`, nol crate eksternal runtime): Cholesky, Thomas tridiagonal $O(N)$, Jacobi eigenvalue simetris, RNG `xoshiro256++` + Box–Muller, paralelisme `std::thread` deterministik (chunk tetap), penulis JSON (17 digit) & SVG buatan sendiri.
- Bagian 1–3: Almgren–Chriss (QP KKT vs `sinh` diskrit, limit kontinu, frontier 40 titik, MC `400.000` jalur), Obizhaeva–Wang (solusi umum, anchor eksak, benchmark $N=2000$ $O(N)$ vs $O(N^3)$, power-law, osilasi PD dengan manipulasi harga, non-PD, gabungan), dan DP likuiditas stokastik 2-rezim (rekursi kuadratik, brute-force $N=5$, simulasi `400.000` jalur, nilai adaptivitas `14.09%`, sensitivitas persistensi).
- Output `outputs/day003b/results.json`, 7 grafik SVG `outputs/figures/day003b_*.svg`, serta dokumen penjelasan `docs/project-explanations/day003b_quant_optimal-execution.md`.

### Diperbarui
- `README.md` (tabel progres baris `3b` Rust), `docs/CHANGELOG.md`, dan `docs/project-explanations/README.md`.

## [Hari 003a] — 2026-11-21 · Volatilitas lokal Dupire dari permukaan SSVI (Python, Bonus)

### Ditambahkan
- Paket `src/qb100/day003a_local_vol/` (`bs.py`, `ssvi.py`, `dupire.py`, `grids.py`, `pde_backward.py`, `pde_forward.py`, `mc.py`, `barrier.py`, `greeks.py`, `calibration.py`, `plotting.py`, `runner.py`): permukaan SSVI bebas-arbitrase beserta turunan analitik & uji kontrafaktual, volatilitas lokal Dupire analitik + verifikasi beda hingga orde 4 & anchor $\eta \to 0$, dua solver PDE independen (backward di $x = \ln S$ dan forward Dupire di $K$, grid tak-seragam `sinh`, Crank–Nicolson + 4 langkah Rannacher), Monte Carlo log-Euler antitetik (`N = 400.000`, `200` langkah/tahun, PCG64) & uji *weak order*, *down-and-out call* (Reiner–Rubinstein, PDE absorbing, MC jembatan Brownian), Greeks (delta, gamma, vega-bucket vs pergeseran paralel), dan kalibrasi balik Levenberg–Marquardt buatan sendiri ($R = 50$ replikasi).
- Notebook `days/day003_quant_volatilitas-lokal-dupire-ssvi.ipynb`, unit test `tests/test_day003a_*.py`, `outputs/day003a/results.json` (presisi 17 digit), dan 7 grafik di `outputs/figures/day003a_*.png`.

### Diperbarui
- `README.md` (tabel progres baris `3`) dan `docs/CHANGELOG.md`.

## [Hari 002j] — 2026-11-20 · Longevity risk: Lee–Carter, anuitas stokastik & modal solvabilitas (Ruby, Bonus)

### Ditambahkan
- Project Ruby 3.3+ murni `projects/ruby/day002j_longevity_risk/` (tanpa gem runtime, YJIT aktif, paralelisme `Process.fork` deterministik): SVD Jacobi satu sisi, estimasi Lee–Carter (tanpa & dengan noise $R=200$), fit Gompertz–Makeham (Nelder–Mead), proyeksi stokastik $k_t$ ($N=20.000$) & bootstrap parametrik, anuitas kohor usia 65 (rekursi eksak vs simulasi 200.000 umur), Hukum Total Variansi portofolio, kurva $\mathrm{CV}(N)$, modal VaR 99.5% / ES 99% (simulasi penuh & aproksimasi normal bersyarat), serta stres deterministik 0.5%.
- Unit test `minitest` (`test/test_longevity.rb`) dan `rubocop` lulus bersih.
- Output `outputs/day002j/results.json` dan 6 grafik SVG (`day002j_mortality-surface.svg`, `day002j_life-expectancy-fan.svg`, `day002j_k-moments-qq.svg`, `day002j_cv-vs-n.svg`, `day002j_liability-hist-var.svg`, `day002j_capital-vs-n.svg`) di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `2j` Ruby) dan `docs/CHANGELOG.md`.

## [Hari 002i] — 2026-11-20 · Model short-rate Hull–White 1-faktor: pohon trinomial, Jamshidian, kalibrasi & Bermudan LSM (C++, Bonus)

### Ditambahkan
- Project C++20 `projects/cpp/day002i_hull_white/` (hanya standard library): pohon trinomial Hull–White terkalibrasi ke kurva Nelson–Siegel via induksi maju Arrow–Debreu ($m \in \{12..192\}$, galat kurva $< 1.5 \times 10^{-15}$), pricing analitik & pohon ZBP/ZBC dan cap 5y, dekomposisi Jamshidian (Brent) vs pohon vs Monte Carlo antitetik OU + *control variate* martingale (`N = 200.000`, `dt = 1/52`), kalibrasi Nelder–Mead bebas-noise & 100 replikasi bernoise paralel (`std::thread`), swaption Bermudan 10y (pohon + Richardson vs *two-pass* LSM `N = 100.000`), serta DV01 pergeseran paralel $\pm 1\text{ bp}$.
- Unit test `doctest` (`tests/test_hw.cpp`) lulus di build Release dan UBSan (`-fsanitize=undefined`).
- Output `outputs/day002i/results.json` dan grafik `day002i_tree-convergence.svg`, `day002i_curve-and-swaptions.svg`, `day002i_calib-scatter.svg`, `day002i_bermudan-bounds-dv01.svg` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `2i` C++) dan `docs/CHANGELOG.md`.

## [Hari 002h] — 2026-11-20 · Hawkes + limit order book: simulasi eksak, MLE, mesin pencocokan & fakta stilistik (C++, Bonus)

### Ditambahkan
- Project C++20 `projects/cpp/day002h_hawkes_orderbook/` (hanya standard library): proses titik Hawkes (*Ogata thinning*, eksak *Dassios–Zhao*, uji penskalaan ulang waktu KS & Ljung–Box, MLE $O(n)$ + BFGS paralel `std::thread` $R=200$), mesin *limit order book* berkinerja tinggi (*pool allocator*, antrean FIFO intrusif, bitmap 2-level 64-bit, `0` alokasi *heap* setelah *warmup*, `23.9M ops/detik`) vs mesin referensi $O(n)$ pada 1.000.000 order, dan simulasi pasar gabungan ($T=20.000$) dengan fakta stilistik lengkap.
- Unit test `doctest` (`tests/test_hawkes_ob.cpp`) lulus di build Release dan UBSan (`-fsanitize=undefined`).
- Output `outputs/day002h/results.json` dan grafik `day002h_hawkes-fano-qq.svg`, `day002h_hawkes-mle-scatter.svg`, `day002h_ob-latency.svg`, `day002h_market-stylized-facts.svg` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `2h` C++) dan `docs/CHANGELOG.md`.

## [Hari 002g] — 2026-11-20 · AAD untuk Greeks Monte Carlo: tape mode-balik, pathwise & keranjang 10 aset (C++, Bonus)

### Ditambahkan
- Project C++20 `projects/cpp/day002g_aad_greeks/` tanpa library AD/numerik eksternal: *tape* mode-balik (`mark`/`rewind_to_mark`), `Dual<T>` mode maju, *forward-over-reverse* Gamma (`Dual<Number>`), faktorisasi Cholesky terdiferensiasi, dan mesin Monte Carlo paralel deterministik `std::thread` (`200.000` path) untuk GBM 1-langkah, Opsi Asia 252-langkah, *Digital call* (penghalusan $\Phi((S_T-K)/\varepsilon)$), keranjang aritmetik 10 aset (67 sensitivitas vs beda hingga CRN), dan keranjang geometrik 10 aset (vs gradien rumus tertutup).
- Unit test `doctest` (`tests/test_aad.cpp`) lulus di build Release dan UBSan (`-fsanitize=undefined`).
- Output `outputs/day002g/results.json` dan grafik `day002g_aad-vs-analytic.svg`, `day002g_digital-bias-variance.svg`, `day002g_basket-speedup.svg`, `day002g_tape-growth.svg` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `2g` C++) dan `docs/CHANGELOG.md`.

## [Hari 002f] — 2026-11-20 · Inferensi Bayesian state-space: Kalman, particle filter & PMMH (Rust, Bonus)

### Ditambahkan
- Crate Rust `projects/rust/day002f_state_space_pmmh/` (Kalman filter eksak + verifikasi *brute force* $T=10$ via Cholesky, bootstrap particle filter tanpa alokasi di loop panas + resampling sistematik, posterior grid 2D trapesium, Haario adaptive MH & PMMH paralel `rayon` deterministik, split $\hat{R}$, ESS *initial positive sequence*, MCSE, dan Model B Stochastic Volatility).
- 5 unit test `cargo test` (Kalman vs *brute force*, resampling sistematik tak bias, ketidakbiasan PF & normalisasi grid, validasi ESS AR(1) & $\hat{R}$ i.i.d., reproduktibilitas & invariansi jumlah thread).
- Output `outputs/day002f/results.json` dan grafik `day002f_pf-unbiased-and-var.png`, `day002f_model_a_posteriors.png`, `day002f_model_b_sv.png` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `2f`) dan `docs/CHANGELOG.md`.

## [Hari 002e] — 2026-11-20 · Model Heston: pricing Fourier, kalibrasi & Monte Carlo QE (Bonus)

### Ditambahkan
- Paket `src/qb100/heston/` (`cf.py`, `pricing.py`, `calibration.py`, `simulation.py`): fungsi karakteristik *Little Heston Trap* (Albrecher et al. 2007), *pricing* Fourier Gil-Pelaez & COS (Fang–Oosterlee 2008), *implied volatility* (Newton + Brent), kalibrasi *least-squares* dengan *multi-start* & analisis identifiabilitas Jacobian ($100$ replikasi noisy), serta Monte Carlo QE (Andersen 2008) vs Euler *full-truncation* pada kasus pelanggaran kondisi Feller, lengkap dengan *control variate* $S_T$ dan Greeks CRN.
- Unit test `tests/test_heston_pricing.py` & `tests/test_heston_calib_mc.py` (6 test).
- Notebook `days/day002e_quant_model-heston-pricing-fourier-kalibrasi.ipynb` beserta grafik `day002e_smile-and-fourier.png`, `day002e_calibration-noisy.png`, dan `day002e_qe-vs-euler.png` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `2e`) dan `docs/CHANGELOG.md`.

## [Hari 002d] — 2026-11-20 · Risiko kredit Vasicek: distribusi kerugian eksak, LHP & importance sampling (Bonus)

### Ditambahkan
- Modul `src/qb100/credit.py` (kopula Gaussian satu faktor Vasicek, DP konvolusi PMF bersyarat + Gauss–Hermite probabilis 200 node, verifikasi varians bivariat $\Phi_2$ dan `scipy.integrate.quad`, VaR/ES diskret, pendekatan LHP, dan 3 estimator Monte Carlo: Naif, Conditional MC via `CubicSpline` 2001-node DP, serta Importance Sampling pada $Z \sim \mathcal{N}(-\theta, 1)$).
- Unit test `tests/test_credit.py` (4 test: PMF/mean/varians bivariat, kesesuaian `quad`, konvergensi LHP pada $N=5000$, dan ketiga estimator tidak bias/reprodusibel/VRF).
- Notebook `days/day002d_quant_risiko-kredit-vasicek-distribusi.ipynb` beserta grafik `day002d_pmf-and-tail.png`, `day002d_lhp-vs-exact.png`, `day002d_is-variance-and-vrf.png`, dan `day002d_convergence-loglog.png` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `2d`) dan `docs/CHANGELOG.md`.

## [Hari 002c] — 2026-11-20 · HMM dua rezim: forward-backward, Baum–Welch & Viterbi (Bonus)

### Ditambahkan
- Modul `src/qb100/hmm.py` dengan NumPy murni (simulator HMM Gaussian, forward naif vs forward–backward ber-skala Rabiner, dekode Viterbi ruang log, enumerasi *brute force* untuk verifikasi, Baum–Welch EM *batched* `(S, K)` dengan inisialisasi kuantil $|r|$ deterministik & pengurutan state menurut $\sigma$, seleksi BIC, diagnostik Viterbi, dan diagram reliabilitas).
- Unit test `tests/test_hmm.py` (3 test: verifikasi *brute force* $T=10$ multi-seed, *overflow* versi naif vs stabilitas versi ber-skala $T=2000$, dan monotonisitas/reprodusibilitas EM).
- Notebook `days/day002c_quant_hmm-dua-rezim-forward-backward-baum.ipynb` beserta grafik `day002c_viterbi-and-em-ll.png`, `day002c_param-recovery.png`, dan `day002c_calibration-and-bic.png` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `2c`) dan `docs/CHANGELOG.md`.

## [Hari 002b] — 2026-11-20 · Estimasi kovarians & portofolio varians minimum: Wishart, Marchenko–Pastur, Ledoit–Wolf (Bonus)

### Ditambahkan
- Modul `src/qb100/covariance.py` (model faktor sintetis, kovarians sampel, shrinkage Ledoit–Wolf target identitas buatan sendiri, GMV bentuk tertutup & `SLSQP`, frontier *long-only*, spektrum Marchenko–Pastur, eksperimen Monte Carlo batched & sapuan rasio $q = N/T$).
- Unit test `tests/test_covariance.py` (5 test: SPD model faktor, GMV tertutup vs numerik, sifat & asimtotik Ledoit–Wolf, rasio Wishart & reprodusibilitas, batas eigenvalue Marchenko–Pastur).
- Notebook `days/day002b_quant_estimasi-kovarians-portofolio-varians.ipynb` beserta grafik `day002b_wishart-lw.png`, `day002b_marchenko-pastur.png`, `day002b_q-sweep.png`, dan `day002b_long-only-frontier.png` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `2b`) dan `docs/CHANGELOG.md`.

## [Hari 001i] — 2026-11-19 · Opsi Asia (Ruby): Monte Carlo, variance reduction & Greeks (Bonus)

### Ditambahkan
- Project Ruby murni `projects/ruby/day001i_asian_options/` (Ruby 3.3+ / YJIT, nol dependensi runtime, `Random.new` + Box–Muller polar buatan sendiri, `Math.erfc`, Black-Scholes, Kemna–Vorst diskret, paralelisasi deterministik `Process.fork` + `IO.pipe` + `Marshal`, buffer pra-alokasi, estimator Naive/Antithetic/Control Variate, Delta *pathwise* & *bump-and-revalue* CRN, slope log-log, generator SVG murni Ruby) beserta 7 unit test Minitest (40 assertions) dan RuboCop bersih (0 offense).
- Output hasil `outputs/day001i/results.json` dan grafik `day001i_asian-convergence-loglog.svg`, `day001i_asian-estimators-ci.svg` di `outputs/figures/`.

### Diperbarui
- `scripts/update_readme.py` (menambah `ruby` ke `LANG_DIRS` beserta test di `tests/test_scripts.py`), `README.md` (tabel progres baris `1i`), dan `.gitignore` (`.bundle/`, `projects/ruby/**/vendor/bundle/`).

## [Hari 001h] — 2026-11-19 · Opsi Asia (C): Monte Carlo, variance reduction & Greeks (Bonus)

### Ditambahkan
- Project C17 `projects/c/day001h_asian_options/` (CMake, `xoshiro256**` + Polar Marsaglia, `erfc`, Black-Scholes, Kemna–Vorst diskret, simulasi GBM paralel deterministik `pthread`, estimator Naive/Antithetic/Control Variate, Delta *pathwise* & *bump-and-revalue* CRN, slope log-log, generator SVG murni `fprintf`) beserta 7 unit test.
- Output hasil `outputs/day001h/results.json` dan grafik `day001h_asian-convergence-loglog.svg`, `day001h_asian-estimators-ci.svg` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `1h` otomatis terbaca tanpa mengubah `update_readme.py`) dan `.gitignore` (`projects/c/**/build*/`).

## [Hari 001g] — 2026-11-19 · Opsi Asia (C++): Monte Carlo, variance reduction & Greeks (Bonus)

### Ditambahkan
- Project C++20 `projects/cpp/day001g_asian_options/` (CMake, `Xoshiro256**` + Polar Marsaglia, `std::erfc`, Black-Scholes, Kemna–Vorst diskret, simulasi GBM paralel deterministik `std::thread`, estimator Naive/Antithetic/Control Variate, Delta *pathwise* & *bump-and-revalue* CRN, slope log-log, generator SVG murni) beserta 6 unit test `doctest`.
- Output hasil `outputs/day001g/results.json` dan grafik `day001g_asian-convergence-loglog.svg`, `day001g_asian-estimators-ci.svg` di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `1g` otomatis terbaca tanpa mengubah `update_readme.py`) dan `.gitignore` (`projects/cpp/**/build*/`, `cmake-build-*/`).

## [Hari 001f] — 2026-11-19 · Opsi Asia (TypeScript): Monte Carlo, variance reduction & Greeks (Bonus)

### Ditambahkan
- Package TypeScript `projects/typescript/day001f_asian_options/` (PRNG `Xoshiro128++` + Polar Marsaglia, `erf` Cody, Black-Scholes, Kemna–Vorst diskret, simulasi GBM paralel deterministik `worker_threads`, estimator Naive/Antithetic/Control Variate, Delta *pathwise* & *bump-and-revalue* CRN, slope log-log, generator grafik SVG murni) beserta 6 unit test Vitest.
- Output hasil `outputs/day001f/results.json` dan grafik `day001f_asian-convergence-loglog.svg`, `day001f_asian-estimators-ci.svg` di `outputs/figures/`.

### Diperbarui
- `scripts/update_readme.py` (`typescript` di `LANG_DIRS`), `README.md` (tabel progres baris `1f`), dan `.gitignore` (`node_modules/`, `projects/typescript/**/dist/`).

## [Hari 001e] — 2026-11-19 · Opsi Asia (Go): Monte Carlo, variance reduction & Greeks (Bonus)

### Ditambahkan
- Module Go `projects/go/day001e_asian_options/` (Black-Scholes, Kemna–Vorst diskret, simulasi GBM paralel deterministik `sync.WaitGroup` + `math/rand/v2` PCG, estimator Naive/Antithetic/Control Variate, Delta *pathwise* & *bump-and-revalue* CRN, slope konvergensi log-log) beserta 5 unit test.
- Output hasil `outputs/day001e/results.json` dan grafik `day001e_asian-convergence-loglog.png`, `day001e_asian-estimators-ci.png` di `outputs/figures/`.

### Diperbarui
- Generalisasi `scripts/update_readme.py` untuk membaca `*/meta.json` lintas bahasa (`rust`, `go`, `ts`, `cpp`, `c`) dan menambah kolom `Bahasa` di tabel progres `README.md`.
- `.gitignore` (`projects/go/**/bin/`, `*.test`).

## [Hari 001d] — 2026-11-19 · Opsi Asia (Rust): Monte Carlo, variance reduction & Greeks (Bonus)

### Ditambahkan
- Crate Rust `projects/rust/day001d_asian_options/` (Black-Scholes, Kemna–Vorst diskret, simulasi GBM paralel `rayon` + `ChaCha8Rng`, estimator Naive/Antithetic/Control Variate, Delta *pathwise* & *bump-and-revalue* CRN, slope konvergensi log-log) beserta 5 unit test.
- Output hasil `outputs/day001d/results.json` dan grafik `day001d_asian-convergence-loglog.png`, `day001d_asian-estimators-ci.png` di `outputs/figures/`.
- Dukungan metadata `projects/rust/*/meta.json` pada `scripts/update_readme.py` beserta unit test.

### Diperbarui
- `README.md` (tabel progres baris `1d` dengan `Topik No = bonus`) dan `.gitignore` (`target/`).

## [Hari 001c] — 2026-11-19 · Opsi Asia: Monte Carlo, variance reduction & Greeks (Bonus)

### Ditambahkan
- Modul `src/qb100/options.py` (Black-Scholes call/put, geometric Asian call diskret Kemna–Vorst, simulasi GBM tervektorisasi, estimator Naive/Antithetic/Control Variate, serta Delta *pathwise* & *bump-and-revalue* CRN) beserta unit test di `tests/test_options.py`.
- Dukungan `--bonus` (`topic_no: null` / tampilan `"bonus"` di tabel progres) pada `scripts/new_day.py`, `scripts/update_readme.py`, dan `tests/test_scripts.py`.
- Notebook off-roadmap `days/day001c_quant_opsi-asia-monte-carlo-variance.ipynb` beserta grafik `day001c_asian-convergence-loglog.png` dan `day001c_asian-estimators-ci.png`.

### Diperbarui
- `README.md` (tabel progres baris `1c` dengan `Topik No = bonus`).

## [Hari 001b] — 2026-11-19 · Estimasi π dengan Monte Carlo

### Ditambahkan
- Helper `running_mean` dan `running_se` di `src/qb100/simulation.py` beserta unit test di `tests/test_simulation.py`.
- Notebook `days/day001b_sim_estimasi-dengan-monte-carlo.ipynb` (topik 002) beserta 4 grafik (`day001b_pi-scatter.png`, `day001b_pi-convergence.png`, `day001b_pi-error-scaling.png`, `day001b_pi-histogram.png`) di `outputs/figures/`.

### Diperbarui
- `README.md` (tabel progres baris `1b`) dan `docs/ROADMAP.md` (centang topik 002).

## [Hari 001] — 2026-11-19 · Return harian & kumulatif

### Ditambahkan
- Aturan dan dukungan multi-sesi per hari (`day001`, `day001b`, ...) berbasis tanggal WITA (`Asia/Makassar`) pada `scripts/new_day.py`, `scripts/update_readme.py`, `scripts/run_all.py`, dan `templates/day_template.ipynb`.
- Fungsi `cumulative_returns` di `src/qb100/finance.py` beserta unit test di `tests/test_finance.py`.
- Notebook `days/day001_quant_return-harian-kumulatif.ipynb` (topik 001) beserta grafik `outputs/figures/day001_return-harian-kumulatif.png`.

### Diperbarui
- `README.md` (tabel progres dengan kolom Hari & Topik No, bagian scripts, dan konvensi penamaan).
- `docs/ROADMAP.md` (centang topik 001).

## [Hari 000] — 2026-11-19 · Setup baseline

### Ditambahkan
- Struktur repo: `days/`, `templates/`, `src/qb100/`, `scripts/`, `tests/`, `data/`, `outputs/figures/`.
- Package `qb100`: `plotting` (style seragam, `save_figure`), `data` (yfinance + cache CSV),
  `finance` (returns, log returns, volatilitas, Sharpe, drawdown), `simulation` (`get_rng`,
  random walk, Monte Carlo, ringkasan MC).
- Template notebook harian `templates/day_template.ipynb` dengan metadata `qb100`.
- Scripts `new_day.py`, `update_readme.py`, `run_all.py`.
- Pytest untuk `finance`, `simulation`, `data`/`plotting`, dan scripts.
- `docs/ROADMAP.md` berisi 100 topik (50 quant, 50 sim) dalam 4 fase.
- `README.md`, `LICENSE` (MIT), `requirements.txt`, `pyproject.toml`, `.env.example`.
