# Autarkeia: Imunisasi Redington, Dominansi Konveks, dan Kegagalan pada Pergeseran Kurva Non-Paralel (TypeScript, Konsep Q39)

- **ID Sesi:** `day022f` | **Proyek:** `projects/typescript/day022f_autarkeia_immunization`
- **Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **SHA-256 `SPEC.md` (`spec_sha256`):** `1fb4b84414175e9e6452f06fded5164e9b507f835b5be7e6b02fbfb786dc0bc4`
- **Hash Determinisme:** `grid_checksum_fnv1a = c497b7625c1968cb` (identik 2× full run), paritas worker `1/2/4/8` = `91318f842c88856e`

## 1. Ringkasan Eksekutif & Jawaban atas Pertanyaan Tunggal

**FAKTA:** Proyek `day022f_autarkeia_immunization` mengevaluasi `720` sel (`4` kewajiban × `5` aset × `4` `beta0` × `3` `beta1` × `3` `beta2`), `434.880` skenario deterministik, dan `720.000` tarikan Monte Carlo bersama dalam TypeScript murni (`Node v24.21.0`, `0` dependensi runtime).

**HASIL (Jawaban Jujur Pertanyaan Tunggal):**
1. **Teorema dominansi konveks terkonfirmasi eksak pada pergeseran paralel:** di seluruh `144` sel barbell lebar `A3`, surplus paralel minimum adalah `-4,441e-16 >= -1e-12` (`H1` `tercapai`), sedangkan bullet `A1` pada kewajiban menyebar (`L2`–`L4`) selalu `<= 4,441e-16` dan tegas negatif pada `+-100bp` (`H2` `tercapai`). Pencocokan aliran kas `A5` mencatat `|S| = 0` di seluruh `144` sel (`H5` `tercapai`).
2. **Kegagalan nyata pada pergeseran non-paralel:** barbell lebar `A3` mengalami `S < 0` pada `48,8%` guncangan kemiringan (`neg_frac_slope = 0,488`, minimum `-0,012734` pada sel referensi `L2`, `H4` `tercapai`).
3. **Detektor KRD (`H6` `belum tercapai`):** akurasi prediksi tanda `S_hat < 0` mencapai `96,09%` pada `<= 100bp` (`>= 95%`), namun `acc50 = 0,9597 < acc200 = 0,9656` karena pada guncangan kecil (`<= 50bp`) galat interpolasi linier topi `KRD` di sekitar `S ≈ 0` (khususnya pasangan `L2, A2`) lebih sering membalik tanda dibanding guncangan besar (`<= 200bp`) di mana suku konveksitas kuadratik mendominasi. Akibatnya `K10` berstatus `belum tercapai` apa adanya, sementara `K12` (`fail_c = false` karena `acc100 = 0,9609 >= 0,95` sesuai `SPEC.md`) berstatus `tercapai`. Total: **`13/14` `tercapai`, `1/14` `belum tercapai`**.

## 2. Pencarian Keunikan & Pembeda Konsep Q39

**FAKTA:** Pencarian `immuniz|redington|convexity|durasi|duration|key.rate` di `docs/` dan `projects/` membedakan `day022f` (Q39) secara tegas dari `day003d_tail_risk` (risiko ekor opsi), `day004a_term_structure` (estimasi kurva Nelson–Siegel), dan `day021h_techne_breeden` (densitas implisit Breeden–Litzenberger).

## 3. Model Kurva Spot, Kewajiban, Aset, & KRD

**ASUMSI:** Kurva spot Nelson–Siegel (`lambda = 0,6`) memetakan arus kas kewajiban (`L1` bullet, `L2` anuitas, `L3` pensiun, `L4` bimodal) dan `5` portofolio aset (`A1` bullet, `A2` barbell sempit, `A3` barbell lebar `{1, 30}`, `A4` tangga bisection `9` titik, `A5` pencocokan aliran kas) yang seluruhnya memenuhi `PV_A = PV_L = 100` dan `D_A = D_L`. Suku bunga pasca-guncangan dapat bernilai negatif (`negative_rate_observed = true` pada skenario `beta0 = 1%` dengan guncangan turun `-400bp`).

## 4. Hasil Jangkar `A1`–`A10`

**HASIL (`10/10` `tercapai`):**
- `A1_DurationConvexityFD`: galat relatif maksimum `5,26e-8 <= 1e-5` (`tercapai`).
- `A2_AssetConstruction`: `3,55e-15 <= 1e-10` (`tercapai`).
- `A3_ConvexityVarIdentity`: `1,14e-13 <= 1e-10` (`tercapai`).
- `A4_ZeroShockPlacebo`: `5,55e-16 <= 1e-14` (`tercapai`).
- `A5_TaylorRemainderBound`: pelanggaran `0,0 <= 1e-14` (`tercapai`).
- `A6_CashflowMatchingA5`: `0,0 <= 1e-12` (`tercapai`).
- `A7_KrdPartitionIdentity`: `1,78e-15 <= 1e-12` (`tercapai`).
- `A8_NelsonSiegelForward`: `5,06e-11 <= 1e-10` (`tercapai`).
- `A9_GeneratorCholeskyMC`: `6,78e-21 <= 1e-14` (`tercapai`).
- `A10_QuadraticPredictor`: `9,32e-5 <= 5e-3` (`tercapai`).

## 5. Hasil Hipotesis `H1`–`H10` & Sel Referensi (`L2`, `beta = (3%, 0, 0)`)

**HASIL (`9/10` `tercapai`, `1/10` `belum tercapai`):**
- `H1` (`tercapai`, `min_par = -4,441e-16`), `H2` (`tercapai`), `H3` (`tercapai`, `98,41% = 496/504`), `H4` (`tercapai`, `neg_frac = 0,488`), `H5` (`tercapai`, `max_s = 0`), `H6` (**`belum tercapai`**, `acc50 = 0,9597 < acc200 = 0,9656`), `H7` (`tercapai`, `tA3 = 18,34`, `tA1 = -19,95`), `H8` (`tercapai`, `z = 19,21`, `pA1 = 0,763` vs `pA3 = 0,273`), `H9` (`tercapai`, `t = 8,96`, `sdA3 = 0,01405` vs `sdA1 = 0,00077`), `H10` (`tercapai`).

## 6. Tabel Sel Referensi `L2, beta = (3%, 0, 0)`

| Aset | `par [min, max]` | `slope [min, max]` | `curv [min, max]` | `acc<=100bp` | `MC (mean, sd, P<0)` |
|---|---|---|---|---|---|
| `A1` Bullet | `[-0.01181, 0.00000]` | `[-0.00027, 0.00028]` | `[-0.00104, 0.00110]` | `0.9111` | `(-0.00048, 0.00077, 0.763)` |
| `A2` Barbell Sempit | `[-0.01089, 0.00000]` | `[-0.00024, 0.00026]` | `[-0.00094, 0.00099]` | `0.6536` | `(-0.00044, 0.00070, 0.765)` |
| `A3` Barbell Lebar | `[0.00000, 0.23877]` | `[-0.01273, 0.01214]` | `[-0.01908, 0.01842]` | `0.9944` | `(+0.00815, 0.01405, 0.273)` |
| `A4` Tangga | `[0.00000, 0.09494]` | `[-0.00401, 0.00380]` | `[-0.00746, 0.00715]` | `0.9833` | `(+0.00332, 0.00556, 0.263)` |
| `A5` Matched | `[0.00000, 0.00000]` | `[0.00000, 0.00000]` | `[0.00000, 0.00000]` | `1.0000` | `(0.00000, 0.00000, 0.000)` |

## 7. Ringkasan Status `K01`–`K14`

| Kriteria | Status | Nilai Terukur | Ambang |
|---|---|---|---|
| `K01_GridVolume` | `tercapai` | `cells=720 sc=434880 bounds=ok` | `cells=720 sc=434880 bounds=ok` |
| `K02_Anchors_A1_A2_A3` | `tercapai` | `a1=true a2=true a3=true` | `A1,A2,A3 pass` |
| `K03_Anchors_A4_A5` | `tercapai` | `a4=true a5=true` | `A4,A5 pass` |
| `K04_Anchors_A6_A7` | `tercapai` | `a6=true a7=true` | `A6,A7 pass` |
| `K05_Anchors_A8_A9_A10` | `tercapai` | `a8=true a9=true a10=true` | `A8,A9,A10 pass` |
| `K06_H1ConvexDominance` | `tercapai` | `min_par=-4.441e-16` | `min_par >= -1e-12` |
| `K07_H2H10BulletPlacebo` | `tercapai` | `h2=true h10=true` | `H2,H10 pass` |
| `K08_H3ConvexitySign` | `tercapai` | `prop=0.9841 (496/504)` | `prop >= 0.98` |
| `K09_H4SlopeFailure` | `tercapai` | `neg_frac in [0.488, 0.488]` | `neg_frac in (0,1)` |
| `K10_H5H6MatchedDetector` | `belum tercapai` | `h5=true acc50=0.9597 acc100=0.9609 acc200=0.9656` | `H5 pass & acc>=0.95` |
| `K11_H7H8H9MonteCarlo` | `tercapai` | `h7=true h8=true h9=true` | `H7,H8,H9 pass` |
| `K12_UniqueSection` | `tercapai` | `fail_a=false fail_b=false fail_c=false fail_d=false` | `all fail_cond=false` |
| `K13_VacuousDetector` | `tercapai` | `probes=3/3 flags=0` | `probes=3/3 flags=0` |
| `K14_DeterminismIntegrity` | `tercapai` | `run_eq=true p1v4=true sha=64 tsc=true files=19` | `all true & files<=60` |

## 8. Kontrol Plasebo & Arsip Volume

**FAKTA:** Plasebo nol guncangan (`max |S| = 5,55e-16`), plasebo pasangan `(L1, A1)` (`max |S| = 0`), dan CRN dua jalur bit-identik (`crn_bit_ok = true`) seluruhnya lulus. Arsip `outputs/day022f/scenarios.csv.gz` berukuran `2.385.549` byte (`~2,28 MiB <= 8 MB`, FNV-1a `3de88386a3a23b22`), sehingga dilacak di git bersama `grid.csv.gz`.

## 9. Landasan Teori & Pemetaan Fungsi (`22` Butir Unik)

1. **Generator Xoshiro256++ Pasangan Uint32 (`Xoshiro256PP`, `src/rng.ts`)**: Menghasilkan bilangan acak 64-bit tanpa `BigInt` di hot-loop untuk tarikan kurva Monte Carlo.
2. **Hashing FNV-1a 64-Bit Aritmetika 32-Bit (`Fnv1a64`, `src/rng.ts`)**: Memvalidasi paritas bit-demi-bit lintas worker dan arsip skenario deterministik.
3. **Invers Normal Acklam-Halley (`invNormalCdf`, `src/rng.ts`)**: Menghitung ambang kritis Bonferroni `z_crit = 2,8070` (`m = 10`) tanpa tabel eksternal.
4. **Faktor Pembebanan Nelson–Siegel Stabil (`nsLoadingF`, `nsLoadingH`, `src/curve.ts`)**: Memakai ekspansi Taylor untuk `lambda t < 1e-6` agar evaluasi suku bunga dekat nol bebas pembatalan numerik.
5. **Verifikasi Forward Analitik vs Kuadratur Simpson (`nsForwardAnalytic`, `nsSpotFromForwardQuad`, `src/curve.ts`)**: Menguji konsistensi kurva spot `z(t)` terhadap integral laju forward sesaat.
6. **Normalisasi Bobot Nilai Sekarang Kewajiban (`buildLiabilityProfile`, `src/liabilities.ts`)**: Menghitung `PV_L = 100`, durasi Macaulay, konveksitas, dan varians waktu untuk `L1`–`L4`.
7. **Konstruksi Portofolio Barbell dan Tangga Bisection (`buildAssetProfile`, `src/assets.ts`)**: Menyetel bobot `A1`–`A5` agar `PV_A = PV_L` dan `D_A = D_L` tepat ke `10^-15`.
8. **Partisi Topi Segitiga Key-Rate Duration (`hatLoading`, `computeKrdProfile`, `src/krd.ts`)**: Mendekomposisi durasi dan konveksitas ke sembilan simpul kunci `{1..30}` dengan jumlah bobot tepat satu.
9. **Evaluasi Surplus Relatif Penuh (`computeRelativeSurplus`, `src/immunization.ts`)**: Menghitung selisih nilai sekarang aset dan kewajiban di bawah guncangan Nelson–Siegel penuh.
10. **Prediktor Kuadratik Key-Rate (`computeQuadraticSurplusPred`, `src/immunization.ts`)**: Memperkirakan tanda surplus dari `Delta KRD` dan `Delta C_k` sebelum revaluasi eksponensial penuh.
11. **Batas Sisa Taylor Orde Kedua (`taylorSecondOrderBound`, `src/immunization.ts`)**: Memverifikasi batas atas analitik `(|Delta|^3/6) E[t^3 e^{|Delta|t}]` pada pergeseran paralel hingga `100bp`.
12. **Selisih Ketidakcocokan KRD L1 (`diffKrd`, `src/immunization.ts`)**: Mengukur besar eksposur non-paralel aset terhadap kewajiban lintas simpul jatuh tempo.
13. **Dekomposisi Cholesky 3x3 Faktor Kurva (`cholesky3x3`, `src/montecarlo.ts`)**: Mentransformasikan peubah normal independen menjadi guncangan `(db0, db1, db2)` berkorelasi.
14. **Tarikan Monte Carlo Bersama Lintas Sel (`generateSharedMcDraws`, `src/montecarlo.ts`)**: Memastikan perbandingan portofolio `A1`–`A5` menggunakan `1.000` skenario acak identik per sel.
15. **Kisi Skenario Deterministik Pra-Alokasi (`buildDeterministicShocks`, `src/shocks.ts`)**: Menyusun `604` guncangan paralel, kemiringan, kelengkungan, dan campuran ke `Float64Array` tanpa alokasi ulang.
16. **Pencarian Sel Eksplisit Kunci Tuple (`findCellByKey`, `src/grid.ts`)**: Memilih sel referensi `L2` dan sel uji lain secara eksak tanpa toleransi float.
17. **Evaluator Sel Tunggal Tanpa Alokasi Loop (`evaluateSingleCell`, `src/grid.ts`)**: Menghitung surplus, fraksi negatif, akurasi detektor, dan statistik Monte Carlo per sel.
18. **Orkestrator Worker Threads Terurut (`runGridWorkers`, `src/worker.ts`)**: Membagi `720` sel ke `node:worker_threads` dan menggabungkan berurut `cellId`.
19. **Penjaga Batas Fisik Non-Finit (`checkPhysicalBounds`, `src/evaluate.ts`)**: Memblokir `NaN`/`Infinity` sebelum penulisan metrik ke CSV maupun JSON.
20. **Detektor Statistik Hampa Tiga Probe (`runVacuousDetectorProbes`, `src/evaluate.ts`)**: Menguji `se < 1e-12`, `|t| > 1e3`, dan `|d| > 50` pada kasus sintetis terisolasi.
21. **Evaluasi Terpadu 14 Kriteria (`evaluateAll`, `src/evaluate.ts`)**: Memetakan `A1`–`A10` dan `H1`–`H10` ke status `tercapai`/`belum tercapai` tanpa literal boolean.
22. **Arsip Gzip Deterministik `mtime=0` (`writeGridCsvGz`, `writeScenariosCsvGz`, `src/output.ts`)**: Menulis `grid.csv.gz` dan `scenarios.csv.gz` serta menghitung baris logika produksi `src/*.ts`.

## 10. Batas Model, Runtime, & Deviasi

**BATAS MODEL:** Portofolio obligasi nol-kupon diasumsikan statis tanpa rebalancing dinamis, biaya transaksi, maupun risiko gagal bayar; guncangan suku bunga Nelson–Siegel diizinkan turun di bawah nol (`negative_rate_observed = true` pada `beta0 = 1%`).

**FAKTA (Performa & Verifikasi):**
- `Node v24.21.0`, `arm64`, `2` worker (`nice -n 10`), puncak RSS `181.993.472` byte (`~173,6 MiB`).
- Run 1: `sim = 0,182` dtk, `total = 2,365` dtk; Run 2: `sim = 0,182` dtk, `total = 2,180` dtk (`grid_checksum_fnv1a = c497b7625c1968cb` bit-identik).
- `npm test` (`77,6 ms <= 20 s`), `--check-parity` (`1/2/4/8` = `91318f842c88856e`), dan uji `/tmp/autarkeia_test` lulus.

**Deviasi & Errata Audit (`F-06`):**
1. **`H6` (`belum tercapai`) — temuan jujur (bukan bug):** verifikasi definisi akurasi (filter `|S| > 1e-6`, agregasi makro 576 sel, makro 540 sel tanpa `(L1,A1)`, mikro gabungan, serta pita terpisah) seluruhnya memberi urutan monoton naik `acc50 = 0,9597 < acc100 = 0,9609 < acc200 = 0,9656`. Penyebabnya terkonsentrasi pada `(L2, A2)` (`58,33% -> 72,51%`) dan `(L2, A1)` (`87,04% -> 91,34%`): bias kord interpolasi linier KRD pada anuitas off-knot `L2` membalik tanda suku kemiringan orde-1 saat guncangan kecil, lalu kalah oleh suku konveksitas kuadratik pada guncangan besar. `H6`/`K10` tetap `belum tercapai` tanpa melonggarkan `SPEC.md`.
2. **Perbaikan bug `K12` syarat gagal (c) (`src/evaluate.ts:426`):** `SPEC.md` mengunci syarat gagal (c) sebagai *"H4 gagal nyata tetapi H6 < 0.95"*, namun kode awal menguji `!H6.passed` (mencampuradukkan sub-klausa monotonitas). Diperbaiki menjadi `H4.passed && acc100 < 0.95`, sehingga `fail_c = false` dan `K12` menjadi `tercapai` (`13/14 tercapai`, `grid_checksum_fnv1a` tetap `c497b7625c1968cb`).
3. **`scenarios.csv.gz` terlacak:** berukuran `2.385.549` byte (`<= 8 MB`), sehingga dilacak di git sesuai ketentuan.
4. **Suku bunga negatif pasca-guncangan:** teramati pada sel `beta0 = 1%` saat guncangan turun besar karena tidak ada lantai nol.

## 11. Berkas Terlacak & Ringkasan Volume

- **Berkas terlacak dalam proyek:** `19` berkas (`<= 60`), `1` fungsi `test(` (`tests/selftest.test.ts`), `git ls-files dist` kosong.
- **Baris logika produksi (`src/*.ts` tanpa `tests/`):** `logic_lines_total = 1.626`, `logic_lines_catalog = 0`, `logic_lines_non_catalog = 1.626`, `theory_items_total = theory_items_unique = 22`.
