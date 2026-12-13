# Penjelasan Proyek `day024f` — `Onggi`: Batas Bebas Opsi Rusia Shepp–Shiryaev pada `607,5` Triliun Triliun Sel, Brute Force `243` Miliar Sel, Lebar Kabur *Smooth Fit*, dan Kebijakan Ambang Monte Carlo

## 1. Identitas dan Ringkasan Proyek

- **ID Progres:** `day024f` (`Onggi`, konsep `Q13`)
- **Tanggal (WITA):** `2026-12-13`
- **Jenis & Bahasa:** `quant` (skala penuh) — `TypeScript` di `Node v24.21.0` (`arm64`, `0` dependensi runtime; hanya modul bawaan Node `node:worker_threads`, `node:zlib`, `node:fs`, `node:perf_hooks`, `node:crypto`, serta `devDependencies` terpin eksak `typescript@5.8.2` dan `@types/node@22.13.10`)
- **Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56` (`UMM-01..12`, `QNT-01..19`, `TS-01..07`)
- **Lokasi Proyek:** `projects/typescript/day024f_onggi_russian/` (`26` berkas terlacak $\le 60$, `1` pemanggilan `test(` pada `tests/selftest.test.ts`, `logic_lines_total = 4.390` dengan `catalog = 44` dan `non_catalog = 4.346`, `theory_items_total = theory_items_unique = 24`)
- **Keluaran Terverifikasi:** `outputs/day024f/{results.json,russian_atlas.csv.gz,russian_rows_sample.csv.gz,bruteforce.csv.gz,free_boundary.csv.gz,mc_policy.csv.gz}`
- **Identitas Reprodusibilitas:** `data_source = "synthetic"`, `seed = 2026121313`, `spec_sha256 = 5b2e07cae37432bdb235f11aa8a41ff738ff18a8be542418a764b88fdaecc712`, `grid_checksum_fnv1a = d2d3f686b872dcce` (identik 2× full run dan `5/5` arsip `.csv.gz`), paritas worker `1/2/4/8` & `--jitless` vs JIT = `3c90ab32b3d2cfc8`.
- **Ringkasan Hasil (`HASIL`):** Dari `14` kriteria, **`13/14` berstatus `tercapai`**, `0` `sebagian`, **`1/14` berstatus `belum tercapai` (`K09`, akibat hipotesis `H7`)**, `0` `hampa`, dan `vacuous_flags = []`. Seluruh `10/10` jangkar (`A1`–`A10`), `9/10` hipotesis (`H1`–`H6`, `H8`–`H10`), dan klaim utama (`K12`, `main_claim_failed = false`) berstatus `tercapai`.

> **Catatan Kejujuran Skala (`FAKTA`):** Lapis A mencakup **`607.500.000.000.000.000.000`** (`6,075 × 10^{20}`) sel — `50.000×` `day024e` dan `2.500.000.000×` `day024d` — yang **diklasifikasikan secara eksak** per baris lewat batas bebas tertutup $b^*$, penghitungan indeks bilangan bulat, dan evaluasi langsung pada $\pm 3$ indeks sekitar batas (`BigInt` karena melampaui $2^{64}$). **Tidak seluruh $6,075 \times 10^{20}$ sel dievaluasi satu per satu.** Evaluasi **brute force sel demi sel** dijalankan pada subset **`243.000.000.000`** sel (`2.430` jendela × `10^8` sel berurutan). Pertambahan `50.000×` terhadap `day024e` berasal dari penghalusan kisi $y = \ln \psi$ ($\Delta y = 10^{-12}$), bukan kenaikan biaya komputasi `50.000×`.

## 2. Masalah dan Tujuan

**Onggi** (guci tanah liat Korea untuk fermentasi) menjadi metafora keputusan penghentian optimal (*optimal stopping*): kapan guci dibuka alih-alih terus menunggu nilai tambahan. Pada opsi Rusia perpetual (Shepp & Shiryaev 1993), pemegang opsi berhak mengeksekusi kapan saja dan menerima maksimum berjalan harga aset $M_\tau = \max(m_0, \sup_{0 \le u \le \tau} X_u)$ yang didiskontokan pada laju $r + \lambda$. Masalahnya menyusut menjadi penentuan ambang rasio tunggal $b^* > 1$ bagi peubah keadaan terpantul $\psi_t = M_t / X_t \ge 1$: lanjut selama $\psi_t < b^*$, berhenti seketika saat $\psi_t \ge b^*$.

Pertanyaan tunggal yang dijawab proyek ini atas lima poros:
1. Apakah klasifikator eksak berbasis batas bebas tertutup $b^*$ sepakat sel demi sel dengan uji brute force independen (tanda $h'(\psi) = V'_{\mathrm{ext}}(\psi) - 1$) pada **`243.000.000.000`** sel sehingga klasifikasi seluruh **`6,075 × 10^{20}`** sel dapat dipercaya?
2. Bagaimana $b^*$ bergantung pada $(r, \delta, \sigma, \lambda)$ serta parameter reduksi $(\mu = r - \delta, \beta = \lambda + \delta)$?
3. Seberapa lebar wilayah "kabur" numerik di sekitar $b^*$ akibat kontak bersinggungan *smooth fit* bila keputusan diambil dari uji nilai $V_{\mathrm{ext}}(\psi) \le \psi$ alih-alih uji turunan $h'(\psi) \ge 0$?
4. Apakah batas bebas numerik (beda hingga + komplementaritas linear Brennan–Schwartz/PSOR) mendekati $b^*$ dalam toleransi kisi $2 b^* \Delta y$ (syarat gagal Q13), dan apakah batas berjatuh tempo terhingga $b_T(T)$ naik monoton menuju $b^*$?
5. Apakah harga kebijakan ambang Monte Carlo (pantulan Skorokhod + jembatan Brown) memulihkan nilai tertutup $V(\psi_0)$ dan konvergen pada laju $n^{-1/2}$?

**Ruang Lingkup (`ASUMSI`):** Seluruh data bersifat sintetis deterministik dari seed terkunci `2026121313` tanpa akses jaringan; dinamika aset mengikuti gerak Brown geometris berkoefisien konstan dengan $r \ge 0$, $\delta \ge 0$, $\sigma > 0$, $\lambda > 0$ sehingga diskonto efektif $\beta = \lambda + \delta > 0$ selalu ketat positif.

## 3. Apa yang Dikerjakan Proyek

Program mengeksekusi empat tahap berurutan dalam satu biner Node/TypeScript (`dist/src/main.js`) dengan kolam worker `node:worker_threads` dan reduksi deterministik menurut urutan ID:
- **Lapis A1 (Klasifikasi Eksak `6,075 × 10^{20}` Sel):** Memproses `2.700` blok `(r, δ)` × `45.000` baris `(σ, λ)` = `121.500.000` baris parameter pada kisi $y_i = i / 10^{12}$ ($i = 0 \dots 4.999.999.999.999$). Menghitung $(\gamma_1, \gamma_2, b^*, n_{\mathrm{stop}}, n_{\mathrm{cont}}, n_{\mathrm{boundary\_fixed}})$, agregasi atlas `BigInt` (`by_sigma_lambda` `45.000` baris dan `by_mu_beta` `182.800` baris), sampel deterministik `20.000` baris, jangkar `A1`–`A4`/`A10`, monotonitas `H3`/`H4`, optimalitas global `H8` (`121,5` juta × `31` ambang = `3,7665` miliar evaluasi), dan plasebo reparametrisasi `H9` (`23.100.000` kelas ekuivalen).
- **Lapis A2 (Verifikasi Brute Force `243.000.000.000` Sel):** Pada `2.430` baris subset (`row_id % 50.000 === 0`), mengevaluasi langsung $h'(\psi_i)$ dan $V_{\mathrm{ext}}(\psi_i) - \psi_i$ pada jendela `10^8` indeks berurutan tanpa alokasi heap di loop panas untuk menguji `H1`, dominansi `H2`, `fuzzy_count`, `fuzzy_misclass`, dan `fuzzy_misclass_left` (`H7`).
- **Lapis B (LCP Perpetual & Jatuh Tempo Terhingga):** Pada `12` baris terpilih `S12` ($b^* \in [1,5; 20]$ dari `|S_valid| = 54.534.802`), menyelesaikan LCP perpetual pada `4` resolusi $\Delta y \in \{0,02; 0,01; 0,005; 0,0025\}$ (`A5`, `H5`) dan masalah hambatan berjatuh tempo terhingga pada `9` jatuh tempo $T \in \{0,25; 0,5; 1; 2; 4; 8; 16; 32; 64\}$ (`H6`).
- **Lapis C (Kebijakan Ambang Monte Carlo):** Pada `12` baris `S12`, menjalankan `576` run konvergensi ($n \in \{4.096; 16.384; 65.536\}$ × `16` seed, `H10`) dan `24` run jangkar (`1.000.000` lintasan × `2` titik awal $\psi_0 \in \{1, (1+b^*)/2\}$, `A6`), serta jangkar PRNG/BigInt/urutan (`A7`–`A9`), paritas worker `1/2/4/8`, cek `--jitless` vs JIT, dan proksi GC `loop_allocs`.

Penerima keluaran adalah arsip analitik di `outputs/day024f/`, pemeriksa standar otomatis (`scripts/check_project_standard.py`, `scripts/check_docs.py`, `scripts/build_book_data.py`), serta pembaca laporan proyek.

## 4. Uraian Kode

Seluruh kode produksi berada di `projects/typescript/day024f_onggi_russian/src/` (`18` modul) dengan satu berkas tes `tests/selftest.test.ts` (`26` berkas terlacak total):

| Berkas | Fungsi / Kelas Utama | Tanggung Jawab |
|---|---|---|
| `src/russian.ts` | `solveRussianFromBp`, `evalHPrimeAtY`, `evalVExtOverPsiAtY`, `evalPolicyValueAt1`, `evalA1Error`–`evalA3PdeResidual`, `solveYStarBrent`, `selectS12Rows`, `encodeRowId`/`decodeRowId` | Solusi tertutup bebas pembatalan dari $(\mu_{\mathrm{bp}}, \beta_{\mathrm{bp}}, \sigma_{\mathrm{bp}})$, pengecekan jangkar analitik, pengakaran Brent $b^*$, dan seleksi deterministik `S12` via pencarian biner $\lambda$. |
| `src/classify.ts` | `onggiRowClassify`, `checkH8GlobalOptimality`, `hashLayerARow`, `hashReparamRecord` | Klasifikator eksak berbasis $y^*$, verifikasi langsung $\pm 3$ indeks sekitar batas, uji optimalitas global `31` ambang, dan digest kanonik baris serta kelas `PLB_REPARAM`. |
| `src/bruteforce.ts` | `computeBruteforceWindowStart`, `onggiRowBruteforce` | Loop monomorfik bebas alokasi `10^8` sel/jendela dengan cabang asimtotik eksak (`a2 > 700` / `a1 > 700`) untuk `H1`, `H2`, `fuzzy_count`, `fuzzy_misclass`, dan `fuzzy_misclass_left`. |
| `src/lcp.ts` | `solvePerpetualLCP`, `solvePerpetualLCPPSOR`, `solveFiniteMaturityRow`, `runLayerBLcp` | Solver tridiagonal eksak Brennan–Schwartz $O(N)$ (dengan fallback/verifikasi silang PSOR `1e-14`), penghalusan sekan linear $b_{\mathrm{num}}$, dan iterasi mundur Euler implisit berproyeksi untuk $b_T(T)$. |
| `src/mc_policy.ts` | `computeMcMacroK`, `simulateThresholdMC`, `deriveMcConvSeed`, `deriveMcAnchorSeed` | Simulasi $y_t = \ln\psi_t$ dengan pantulan Skorokhod eksak di $0$, koreksi lintas jembatan Brown di $y^*$, langkah makro adaptif eksak $K$, dan penghentian cepat 6-sigma. |
| `src/complex_step.ts` | `ComplexWorkspace` | Aritmetika kompleks praalokasi (`Float64Array`) untuk turunan orde pertama $\partial V_b(1)/\partial b|_{b=b^*}$ pada $h = 10^{-30}$ (`A10`). |
| `src/bigcount.ts` | `addDecimalStrings`, `verifyBigIntVsDecimalStrings` | Konstanta `607_500_000_000_000_000_000n` dan verifikasi `10.000` penjumlahan `BigInt` terhadap aritmetika string desimal independen (`A8`). |
| `src/rng.ts` | `SplitMix64`, `Xoshiro256PP`, `deriveStreamSeed`, `verifyFixedPrngVectors` | PRNG 64-bit berpasangan `Uint32` (`Math.imul`, `>>> 0`) tanpa `BigInt` di loop panas, pembangkit uniform 53-bit dan normal Box–Muller. |
| `src/special.ts` | `erfcCody`, `normPdf`, `normCdf`, `invNormCdf`, `ulpDouble` | Invers normal Acklam + 2 iterasi Halley untuk $z_{\mathrm{crit},A}$ dan `ulpDouble` via `DataView` IEEE-754. |
| `src/treehash.ts` | `Fnv1a64`, `doubleToHexBE`, `combineDigestsBE`, `verifyFnv1aReferenceVectors` | FNV-1a 64-bit berpasangan `Uint32` dan pohon digest big-endian invarian jumlah worker. |
| `src/alloc_probe.ts` | `measureHotLoopAllocsProxy` | Proksi `loop_allocs` via `PerformanceObserver('gc')` + selisih `heapUsed` pasca-`gc()` (`--expose-gc`). |
| `src/worker_tasks.ts`, `src/worker.ts`, `src/pool.ts` | `processClassifyBlock`, `processBruteforceRow`, `executeMcJob`, `runClassifyStage`, `runBruteforceStage`, `runLayerBStage`, `runLayerCMcStage` | Antrean dinamis `SharedArrayBuffer` + `Atomics.add` dan penggabungan terurut ID lintas `node:worker_threads`. |
| `src/grid.ts`, `src/eval.ts`, `src/ioout.ts`, `src/main.ts` | `runOnggiBundle`, `checkWorkerParity1248`, `evaluateCriterion`, `buildEvaluation`, `writeAllArchivesGz`, `stringifyBigIntSafeJson`, `writeResultsJson` | Orkestrasi penuh/mini, evaluasi satu pintu `evaluateCriterion`, detektor `hampa`, penulisan `.csv.gz` (`MTIME = 00000000`), penulis JSON aman-`BigInt`, dan CLI. |
| `tests/selftest.test.ts` | `test('onggi_selftest', ...)` | Tepat `1` pemanggilan `test(` `node:test` berisi 17 sub-pemeriksaan wajib `TS-04`. |

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["SPEC Terkunci & Grid Integer (bp)"] --> A1["Lapis A1: Klasifikasi Eksak 121,5M Baris (BigInt 607,5e18 sel)"]
  A1 --> A2["Lapis A2: Brute Force 2.430 Jendela (243B sel) + Fuzzy Smooth Fit"]
  A1 --> B["Lapis B: LCP Perpetual (4 dy) & Jatuh Tempo Terhingga (9 T) pada S12"]
  A1 --> C["Lapis C: MC Kebijakan Ambang (576 Konv + 24x1M Jangkar) pada S12"]
  A2 --> E["Evaluasi evaluateCriterion + A1..A10 + H1..H10 + K01..K14"]
  B --> E
  C --> E
  E --> O["outputs/day024f: results.json + 5 arsip .csv.gz (MTIME=0)"]
```

- **Reduksi Shepp–Shiryaev dan Bentuk Anti-Luapan:** Mengganti numeraire dengan $X_t$ mengubah proses rasio maksimum berjalan $\psi_t = M_t/X_t \ge 1$ menjadi difusi terpantul di $1$ dengan drift $-\mu = -(r - \delta)$ dan diskonto efektif $\beta = \lambda + \delta > 0$. Persamaan Euler $\frac{\sigma^2}{2}\psi^2 V'' - \mu\psi V' - \beta V = 0$ memiliki akar $\gamma_1 < 0 < 1 < \gamma_2$ (dihitung via bentuk Vieta bebas pembatalan untuk $\gamma_1$ dan $u_2 = \gamma_2 - 1$), menghasilkan batas bebas tertutup $y^* = \ln b^* = (\operatorname{log1p}(1/u_2) + \operatorname{log1p}(1/(-\gamma_1))) / (\gamma_2 - \gamma_1)$. Dalam koordinat tergeser $\Delta = y - y^*$, $V_{\mathrm{ext}}(e^y)/e^y = v_1 e^{(\gamma_1 - 1)\Delta} + v_2 e^{(\gamma_2 - 1)\Delta}$ dan $h'(e^y) = w_1 e^{(\gamma_1 - 1)\Delta} + w_2 e^{(\gamma_2 - 1)\Delta} - 1$ bebas *underflow* di seluruh kisi.
- **Klasifikasi Eksak vs Brute Force:** Indeks batas awal $i_b = \mathrm{clamp}(\lceil y^* \cdot 10^{12} \rceil, 0, 5 \times 10^{12})$ diverifikasi langsung dengan $h'(e^{y_i})$ pada $[i_b - 3, i_b + 3]$ untuk mengoreksi sel di sekitar pembulatan float (`n_boundary_fixed`). Jumlah sel per blok dan atlas diakumulasi memakai `BigInt` di luar hot-loop. Brute force memindai `10^8` indeks berurutan pada `2.430` jendela berpusat di $i_b$ (atau posisi deterministik dari `(seed, row_id)` bila $b^* > e^5$).
- **Prediksi Lebar Kabur *Smooth Fit*:** Karena $h(b^*) = h'(b^*) = 0$ dan $h''(b^*) = 2(\mu + \beta)/(\sigma^2 b^*) > 0$, deret Taylor kuadratik memberi zona tak-terbedakan $|V_{\mathrm{ext}}(\psi) - \psi| \le 4\operatorname{ulp}(\psi)$ selebar $\mathrm{fuzzy\_pred} = 2\sqrt{8\operatorname{ulp}(b^*)/h''(b^*)} / (b^*\Delta y)$ sel.
- **Lapis B & Lapis C:** LCP tridiagonal $-(\mathcal{L}_h - \beta)u \ge 0$, $u \ge e^y$ dengan titik hantu Neumann orde-2 $u_{-1} = u_1$ diselesaikan eksak dengan algoritma Brennan–Schwartz $O(N)$, lalu $b_{\mathrm{num}}$ dihaluskan lewat interpolasi sekan linear $u - e^y$ pada dua titik lanjut terakhir $(i_{\mathrm{stop}} - 2, i_{\mathrm{stop}} - 1)$. Monte Carlo memakai langkah makro eksak $h = K \Delta t$ ($\Delta t = 1/2.520$, $K = \max(1, \lfloor \min((0,06 y^*/\sigma)^2, 0,0005/\beta)/\Delta t \rfloor)$) dengan pantulan Skorokhod di $0$ dan probabilitas lintas jembatan Brown di $y^*$, sehingga peluang menyentuh kedua batas dalam satu langkah $< 10^{-60}$ dan bias pemotongan horizon nol.

## 6. Output yang Ditargetkan

Target terkunci di `SPEC.md` (`5b2e07cae374…`): `14` kriteria (`K01`–`K14`), `10` jangkar (`A1`–`A10`, dengan $z_{\mathrm{crit},A} = \Phi^{-1}(1 - 0,01/56) = 3,5698814209232776$ untuk $m_A = 28$), `10` hipotesis (`H1`–`H10`), dan `4` syarat gagal klaim utama (a)–(d): (a) kegagalan klasifikator `H1` atau identitas `A1`–`A4`/`A10`; (b) batas numerik melampaui toleransi kisi `A5` atau gagal konvergen `H5`; (c) pelanggaran optimalitas `H8`, dominansi `H2`, atau plasebo `H9`; (d) Monte Carlo gagal memulihkan nilai tertutup `A6` atau laju `H10`. Anggaran eksekusi: full run $\le 5.400$ s (`4` worker), memori puncak $\le 2.048$ MB, `npm test` $\le 30$ s, setiap `.csv.gz` $\le 8$ MiB (`MTIME = 00000000`), `results.json` $\le 200$ KB.

## 7. Status Pencapaian (`HASIL`)

### Ringkasan Kriteria `K01`–`K14` (`13/14` `tercapai`, `1/14` `belum tercapai`, `0` `sebagian`, `0` `hampa`)

| ID | Status | Nilai Terukur (`outputs/day024f/results.json`) | Ambang `SPEC.md` |
|---|---|---|---|
| `K01` | `tercapai` | `classified=607500000000000000000(rows=121500000),bf=243000000000(win=2430),B=12x(4+9),C=576+24,nf=0,bp=0,max_gz=7765545B` | Skala penuh lengkap, `0` non-finit, arsip `<= 8 MiB` |
| `K02` | `tercapai` | `A1=8.527e-14,A2=5.684e-14` | `A1<=1.00e-12,A2<=1.00e-11` |
| `K03` | `tercapai` | `A3=1.957e-16,A4=3.553e-15` | `A3<=1.00e-10,A4<=1.00e-12` |
| `K04` | `tercapai` | `A5=9.798e-1,A6=2.359e+0` | `A5<=2.00e+0,A6<=3.57e+0` |
| `K05` | `tercapai` | `A7=2.587e+0,A8=0.000e+0` | `A7<=3.57e+0,A8<=0.00e+0` |
| `K06` | `tercapai` | `A9=0.000e+0,A10=3.735e-12` | `A9<=0.00e+0,A10<=1.00e-10` |
| `K07` | `tercapai` | `H1=0,H2=0,H3=1.000000(405000/405000),H4=1.000000(810000/810000)` | `H1=0,H2=0,H3=1.0,H4>=0.99` |
| `K08` | `tercapai` | `H5=0.9167(11/12),H6=1.0000(12/12)` | `H5>=0.8333(>=10/12),H6>=0.8333(>=10/12)` |
| `K09` | `belum tercapai` | `H7=0.0000(0/2426;cnt_ratio_pass=2426/2426),H8=0` | `H7>=0.90,H8=0` |
| `K10` | `tercapai` | `H9_mis=0(equiv_classes=23100000)` | `H9_mis=0` |
| `K11` | `tercapai` | `H10=1.0000(12/12),min_se=2.610e-4` | `H10>=0.8333(>=10/12),min_se>=1e-12` |
| `K12` | `tercapai` | `fail_a=false,fail_b=false,fail_c=false,fail_d=false,outside=22290,bnd_fix=6902,fuzzy_cnt=115630345,fuzzy_mis=121300071672,trunc=0` | `main_claim_failed=false` |
| `K13` | `tercapai` | `probes=3/3,min_se=2.6096e-4,flags=0` | `probes=3/3,min_se>=1e-12,flags=0` |
| `K14` | `tercapai` | `parity_1248=true(3c90ab32b3d2cfc8),run1_vs_run2=match,jitless_vs_jit=match(3c90ab32b3d2cfc8),spec=5b2e07cae374,files=26,tests=1,loop_allocs=0(gc_proxy,heap_delta=150568B),elapsed=1924.42s,rss=1718.48MB` | Paritas 1/2/4/8, run1==run2, jitless==jit, `files<=60`, `tests=1`, `loop_allocs=0`, `<=5400s`, `<=2048MB` |

### Jangkar `A1`–`A10` (`10/10` `tercapai`) dan Hipotesis `H1`–`H10` (`9/10` `tercapai`, `1/10` `belum tercapai`)

| ID | Jenis / Metode | Nilai Terukur | Toleransi / Ambang | Status |
|---|---|---|---|---|
| `A1` | Jangkar (`exact`) | `8,5265e-14` | `<= 1e-12` | `tercapai` |
| `A2` | Jangkar (`exact`) | `5,6843e-14` | `<= 1e-11` | `tercapai` |
| `A3` | Jangkar (`analytic`) | `1,9566e-16` | `<= 1e-10` | `tercapai` |
| `A4` | Jangkar (`independent_method`) | `3,5527e-15` | `<= 1e-12` | `tercapai` |
| `A5` | Jangkar (`independent_method`) | `0,9798` sel kisi | `<= 2,0` sel kisi | `tercapai` |
| `A6` | Jangkar (`independent_method`) | `max \|z\| = 2,3589` (`24` uji) | `<= 3,5699` | `tercapai` |
| `A7` | Jangkar (`exact`) | `max \|z\| = 2,5871` (`4` uji) | `<= 3,5699` | `tercapai` |
| `A8` | Jangkar (`exact`) | `0` selisih (`10.000` uji + total `6,075e20`) | `0` | `tercapai` |
| `A9` | Jangkar (`exact`) | `0` selisih (`27` blok acak `PLB_ORDER`) | `0` | `tercapai` |
| `A10` | Jangkar (`analytic`) | `3,7353e-12` (complex-step $h=10^{-30}$) | `<= 1e-10` | `tercapai` |
| `H1` | Hipotesis (klasifikator vs BF) | `0` jendela berselisih / `2.430` (`243B` sel) | `= 0` | `tercapai` |
| `H2` | Hipotesis (dominansi $V_{\mathrm{ext}} \ge \psi - 4\mathrm{ulp}$) | `0` pelanggaran / `243B` sel | `= 0` | `tercapai` |
| `H3` | Hipotesis ($b^*$ turun ketat dalam $\lambda$) | `405.000 / 405.000` (`1,000000`) | `= 1,0` | `tercapai` |
| `H4` | Hipotesis ($b^*$ naik dalam $\sigma$) | `810.000 / 810.000` (`1,000000`) | `>= 0,99` | `tercapai` |
| `H5` | Hipotesis (kemiringan LCP $\in [0,8; 2,2]$) | `11 / 12` (`0,9167`; gagal `S12[7]` `0,741`) | `>= 10/12` | `tercapai` |
| `H6` | Hipotesis ($b_T$ tak turun & $\le b^* + 2 b^* \Delta y$) | `12 / 12` (`1,0000`) | `>= 10/12` | `tercapai` |
| `H7` | Hipotesis (`fuzzy_misclass / fuzzy_pred ∈ [1/3; 3]`) | `0 / 2.426` (`0,0000`; `fuzzy_count/pred = 2.426/2.426`) | `>= 0,90` | `belum tercapai` |
| `H8` | Hipotesis (optimalitas global $V_b(1) \le V_{b^*}(1)$) | `0` pelanggaran / `3,7665e9` uji | `= 0` | `tercapai` |
| `H9` | Hipotesis (plasebo `PLB_REPARAM`) | `0` kelas berselisih / `23.100.000` kelas | `= 0` | `tercapai` |
| `H10` | Hipotesis (kemiringan MC $\in [-0,70; -0,30]$) | `12 / 12` (`1,0000`, rentang `[-0,669; -0,370]`) | `>= 10/12` | `tercapai` |

### Enam Besaran "Diukur, Bukan Hipotesis" dan Tabel Atlas / Lapis B / Lapis C

1. **Total sel `berhenti`/`lanjut` (`BigInt`):** `total_stop_cells = 549.212.118.403.016.391.360` (`90,4053%`) dan `total_cont_cells = 58.287.881.596.983.608.640` (`9,5947%`), jumlah tepat `607.500.000.000.000.000.000`. Ringkasan irisan atlas (`russian_atlas.csv.gz`):
   - Menurut $\sigma$: $\sigma = 0,4\%$ memberi $\bar{b}^* = 1,0001$ (`100,00%` berhenti); $\sigma = 20\%$ memberi $\bar{b}^* = 1,2158$ (`96,34%`); $\sigma = 40\%$ memberi $\bar{b}^* = 2,2225$ (`86,86%`, `107` baris di luar kisi); $\sigma = 60\%$ memberi $\bar{b}^* = 5,3899$ (`74,33%`, `931` di luar kisi, maks `122.804,76`).
   - Menurut $\lambda$: $\lambda = 0,05\%$ memberi $\bar{b}^* = 25,2308$ (`78,44%` berhenti, `4.663` di luar kisi); $\lambda = 1\%$ memberi $\bar{b}^* = 3,5480$ (`83,01%`); $\lambda = 5\%$ memberi $\bar{b}^* = 1,8701$ (`89,72%`); $\lambda = 15\%$ memberi $\bar{b}^* = 1,3530$ (`94,55%`).
   - Menurut $\mu = r - \delta$: memuncak di $\mu = 0$ ($\bar{b}^* = 16,2864$, `1.185` di luar kisi karena memuat $r = \delta = 0$ sehingga $\beta = \lambda$ dapat sekecil $0,05\%$); $\mu = -8,75\%$ memberi $\bar{b}^* = 2,3943$; $\mu = +14,8\%$ memberi $\bar{b}^* = 1,9004$.
   - Menurut $\beta = \lambda + \delta$: $\beta = 0,05\%$ memberi $\bar{b}^* = 529,1926$ (`49,92%` berhenti, `1.735/11.250` di luar kisi); $\beta = 2\%$ memberi $\bar{b}^* = 5,4713$; $\beta = 10\%$ memberi $\bar{b}^* = 1,8008$; $\beta = 23,75\%$ memberi $\bar{b}^* = 1,3112$ (`95,06%` berhenti).
2. **Baris di luar kisi ($b^* > e^5 \approx 148,41$):** `22.290` baris dari `121.500.000` (`0,0183%`), terkonsentrasi pada $\beta$ sangat kecil dan $\sigma$ tinggi (`4` baris di antaranya jatuh pada subset brute force `2.430` jendela).
3. **Koreksi batas langsung (`n_boundary_fixed`):** `6.902` sel pada `121.500.000` baris (`0,0057%` baris mengalami pergeseran indeks 1 sel karena pembulatan `Math.ceil(y* * 1e12)` tepat di batas tanda $h'$), menghasilkan **`0` sel berselisih** terhadap brute force `243` miliar sel (`H1`).
4. **Lebar kabur *smooth fit* (`2.426` jendela bermuat $b^*$):** `total_fuzzy_count = 115.630.345` sel (median `40.541`, rasio `fuzzy_count / fuzzy_pred` berada di `[0,7166; 1,3149]` dengan median `1,0622` — `2.426/2.426 = 100%` masuk `[1/3; 3]`), `total_fuzzy_misclass_left = 21.991.398` sel (sisi kelanjutan $\psi < b^*$, median `6.844` sel, rasio median `0,2004`), dan `total_fuzzy_misclass = 121.300.071.672` sel (seluruh jendela, median `50.000.012` sel karena uji literal $V_{\mathrm{ext}} \le \psi$ salah di seluruh setengah kanan $\psi > b^*$).
5. **Celah batas berjatuh tempo terhingga $b^* - b_{64}$ dan kinerja LCP/MC per baris `S12`:**

| `S12` | ID Baris | $(r, \delta, \sigma, \lambda)$ (%) | $b^*$ | $b_{\mathrm{num}}$ ($\Delta y=0,0025$) | Galat Kisi | Slope LCP | $b_{64}$ | $b^* - b_{64}$ | $z_{\mathrm{MC}}(\psi_0=1)$ | $z_{\mathrm{MC}}(\mathrm{mid})$ | Slope MC |
|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `0` | 1500 | (0,00; 0,00; 2,4; 0,05) | 1,6928 | 1,6907 | 0,502 | 1,159 | 1,3369 | 0,3559 | -0,82 | +1,39 | -0,492 |
| `1` | 9609642 | (1,00; 8,25; 33,2; 2,15) | 2,2115 | 2,2061 | 0,980 | 0,800 | 2,2061 | 0,0054 | +1,74 | +0,37 | -0,408 |
| `2` | 19377919 | (2,20; 8,50; 37,6; 1,00) | 2,7834 | 2,7766 | 0,976 | 0,967 | 2,7766 | 0,0068 | -1,02 | +0,24 | -0,485 |
| `3` | 29380284 | (3,60; 1,00; 54,0; 4,25) | 5,3009 | 5,2909 | 0,756 | 1,092 | 5,2898 | 0,0111 | +0,57 | +0,34 | -0,370 |
| `4` | 39680447 | (4,80; 4,25; 47,6; 2,40) | 3,6649 | 3,6604 | 0,500 | 1,108 | 3,6603 | 0,0046 | -1,67 | +0,33 | -0,492 |
| `5` | 50343904 | (6,20; 0,50; 45,6; 0,25) | 12,4081 | 12,3808 | 0,881 | 0,861 | 9,3323 | 3,0758 | +2,12 | -2,15 | -0,637 |
| `6` | 61284413 | (7,40; 7,25; 52,8; 5,70) | 2,4908 | 2,4865 | 0,686 | 0,942 | 2,4865 | 0,0043 | -0,05 | +0,40 | -0,506 |
| `7` | 72578570 | (8,80; 7,00; 51,6; 8,55) | 2,0459 | 2,0414 | 0,881 | 0,741 | 2,0414 | 0,0045 | +0,06 | -0,04 | -0,580 |
| `8` | 84268281 | (10,40; 0,00; 38,0; 4,10) | 2,1599 | 2,1562 | 0,675 | 0,867 | 2,1562 | 0,0036 | -0,46 | -2,36 | -0,397 |
| `9` | 96239172 | (11,80; 3,50; 39,2; 3,65) | 1,8957 | 1,8929 | 0,581 | 1,047 | 1,8929 | 0,0028 | +0,63 | -0,12 | -0,669 |
| `10` | 108670287 | (13,40; 0,50; 54,0; 4,40) | 3,2810 | 3,2742 | 0,823 | 1,059 | 3,2742 | 0,0068 | +1,11 | +0,06 | -0,464 |
| `11` | 121499999 | (14,80; 8,75; 60,0; 15,00) | 1,8371 | 1,8333 | 0,839 | 1,052 | 1,8333 | 0,0039 | +0,29 | -1,16 | -0,589 |

6. **Bias pemotongan horizon Monte Carlo:** `mc_total_trunc_count = 0` dari seluruh `~40.312.832` lintasan (seluruh lintasan menyentuh $y^*$ jauh sebelum $T_{\max} = \ln(b^* \cdot 10^{10})/\beta$), sehingga batas atas bias pemotongan `mc_max_trunc_bias_bound = 0`.

### Determinisme, Kinerja V8, dan Integritas (`K14`)

- **Run 1 (`/tmp/day024f_run1`):** `1.874,97 s` (`classify = 82,11 s`, `bruteforce = 663,74 s`, `Lapis B = 1,38 s`, `Lapis C = 812,37 s`, `jangkar = 14,86 s`), puncak RSS `1.721,81 MB` (`/usr/bin/time -l`: `1.805.451.264` B), `grid_checksum_fnv1a = d2d3f686b872dcce`, `loop_allocs = 0`.
- **Run 2 (`outputs/day024f`, `--compare-with /tmp/day024f_run1/results.json`):** `1.924,42 s` (`classify = 80,85 s` = `2,66 µs/baris` 1-inti; `bruteforce = 682,00 s` = `11,23 ns/sel` 1-inti; `Lapis B = 1,45 s`; `Lapis C = 849,74 s`; `jangkar = 16,58 s`), puncak RSS `1.718,48 MB` (`/usr/bin/time -l`: `1.801.961.472` B $\le 2.048$ MB), `grid_checksum_fnv1a = d2d3f686b872dcce`, `loop_allocs = 0` (`heap_delta = 150.568 B`).
- **Bit-Identity Arsip (`cmp -s` Run 1 == Run 2, seluruh `MTIME = 00000000`):** `russian_atlas.csv.gz` (`7.765.545` B, `8b8269fc…`), `russian_rows_sample.csv.gz` (`1.027.420` B, `07e8580b…`), `bruteforce.csv.gz` (`76.011` B, `8cea467e…`), `free_boundary.csv.gz` (`4.282` B, `0ba5caf7…`), `mc_policy.csv.gz` (`20.788` B, `918e30d4…`); `results.json` `15.343` B ($\le 200$ KB).
- **Verifikasi Tambahan:** `npm run verify` lulus penuh (worker `1/2/4/8` & `--jitless` vs JIT = `3c90ab32b3d2cfc8`); `npm test` `25,02 s` ($\le 30$ s); salinan bersih `/tmp/onggi_copy` (`npm ci && npm run build && npm test && npm run small`) lulus bersih (`24,56 s` tes, `3c90ab32b3d2cfc8`, `tests = 1`); profil CPU `node --cpu-prof` (grid mini, `w=1`): `onggiRowBruteforce` `18,0%`, `solveFiniteMaturityRow` `15,8%`, `simulateThresholdMC` `9,5%`, `nextUniformOpen` `6,4%`, GC `0,1%`.

## 8. Analisis Bagian yang Belum Tercapai (`K09` / `H7`)

- **FAKTA:** `K09` berstatus **`belum tercapai`** karena `H7` mengukur `0 / 2.426` jendela memenuhi `fuzzy_misclass / fuzzy_pred ∈ [1/3; 3]` (ambang $\ge 0,90$), sementara komponen kedua `K09` (`H8`) lulus sempurna (`0` pelanggaran dari `3,7665` miliar uji).
- **Akar Matematis (Bukan Bug Kode):** Di sekitar batas bebas $b^*$, syarat *smooth fit* membuat selisih $h(\psi) = V_{\mathrm{ext}}(\psi) - \psi$ memiliki akar ganda cembung: $h(b^*) = 0$, $h'(b^*) = 0$, dan $h''(b^*) = 2(\mu + \beta)/(\sigma^2 b^*) > 0$. Akibatnya, $V_{\mathrm{ext}}(\psi) > \psi$ berlaku ketat pada **kedua sisi** $b^*$ ($\psi < b^*$ maupun $\psi > b^*$).
  - Karena itu, luas pita tak-terbedakan `fuzzy_count` ($|V_{\mathrm{ext}}(\psi) - \psi| \le 4\operatorname{ulp}(\psi)$) sangat akurat mengikuti rumus prediksi $\mathrm{fuzzy\_pred} = 2\sqrt{8\operatorname{ulp}(b^*)/h''(b^*)}/(b^*\Delta y)$: rasio `fuzzy_count / fuzzy_pred` berada di `[0,7166; 1,3149]` (median `1,0622`) sehingga **`2.426 / 2.426` (`100,0%`)** masuk `[1/3; 3]`.
  - Namun, bila seseorang memakai uji ketaksamaan literal $V_{\mathrm{ext}}(\psi) \le \psi$ terhadap kelas sejati $h'(\psi) \ge 0$, uji tersebut hampir tidak pernah terpicu di sisi $\psi > b^*$ (karena $V_{\mathrm{ext}} > \psi$ tumbuh kuadratik kembali), sehingga salah mengklasifikasikan hampir **seluruh setengah kanan** jendela `10^8` sel (`~50.000.000` sel per jendela; total `121.300.071.672` sel; rasio `fuzzy_misclass / fuzzy_pred` di `[49,71; 80.820,70]`). Pada sisi kelanjutan saja ($\psi < b^*$, `fuzzy_misclass_left`), galat pembulatan membalik tanda pada `21.991.398` sel (median `6.844` sel/jendela, rasio median `0,2004`).
- **Tindak Lanjut Jujur:** Sesuai `UMM-03` dan aturan sesi, `SPEC.md` dan definisi `H7` tidak diubah; kegagalan `H7` dilaporkan apa adanya sebagai temuan geometris *smooth fit*, sedangkan `K12` tetap `tercapai` karena `H7` tidak termasuk syarat gagal (a)–(d). (Sebagai catatan minor terpisah, pada `H5` yang tetap `tercapai` `11/12`, satu baris `S12[7]` memiliki kemiringan `0,741` akibat fase kuantisasi kisi kasar.)

## 9. Landasan Teori Opsi Rusia Perpetual, Penghentian Optimal, dan Batas Bebas (`Q13`, `24` Butir Unik)

1. **Imbal Maksimum Berjalan Opsi Rusia Perpetual (`solveRussianFromBp`):** Opsi Rusia Shepp–Shiryaev memberi pemegangnya hak mengeksekusi pada waktu henti $\tau$ untuk memperoleh imbal $e^{-(r+\lambda)\tau}\max(m_0, \sup_{0\le u\le \tau} X_u)$ dengan faktor diskonto tambahan $\lambda > 0$ agar nilai perpetual tetap hingga dan eksistensi batas penghentian terjamin.
2. **Reduksi Dimensi Lewat Penggantian Numeraire Harga Aset (`solveRussianFromBp`, `simulateThresholdMC`):** Menjadikan $X_t$ sebagai numeraire lewat turunan Radon–Nikodym $\exp(\sigma W_t - \frac{1}{2}\sigma^2 t)$ mereduksi masalah dua peubah $(X_t, M_t)$ menjadi masalah penghentian optimal satu peubah terpantul $\psi_t = M_t/X_t \ge 1$ dengan drift $-\mu = -(r-\delta)$ dan diskonto efektif $\beta = \lambda + \delta > 0$.
3. **Proses Terpantul di Batas $\psi = 1$ dan Syarat Pantulan Neumann (`evalA2Error`, `solvePerpetualLCP`):** Setiap kali harga aset mencetak puncak baru ($X_t = M_t$), rasio $\psi_t$ dipantulkan ke atas di $\psi = 1$ melalui waktu lokal $L_t$; secara analitik, batas pantulan memaksakan syarat turunan nol $V'(1) = 0$ yang diverifikasi hingga `5,684e-14` (`A2`).
4. **Persamaan Diferensial Euler–Cauchy di Daerah Kelanjutan (`evalA3PdeResidual`):** Pada interval $(1, b^*)$ ketika penahanan masih optimal, nilai opsi memenuhi persamaan homogen $\frac{\sigma^2}{2}\psi^2 V'' - \mu\psi V' - \beta V = 0$; residu relatif titik tengah $V_{\mathrm{ext}}$ diuji langsung di seluruh grid hingga `1,957e-16` (`A3`).
5. **Pemisahan Akar Karakteristik $\gamma_1 < 0 < 1 < \gamma_2$ dan Stabilitas Vieta (`solveRussianFromBp`):** Karena polinomial kuadratik $Q(\gamma) = \frac{\sigma^2}{2}\gamma(\gamma - 1) - \mu\gamma - \beta$ bernilai negatif di $\gamma = 0$ ($-\beta < 0$) maupun $\gamma = 1$ ($-(\mu+\beta) < 0$), akarnya selalu terpisah ketat; perhitungan memakai relasi hasil-kali Vieta dan persamaan tergeser untuk $u_2 = \gamma_2 - 1$ menghilangkan pembatalan katastrofik hingga galat `8,527e-14` (`A1`).
6. **Prinsip Pencocokan Nilai dan *Smooth Fit* pada Batas Bebas (`solveRussianFromBp`, `solveYStarBrent`):** Penentuan simultan kurva nilai $V(\psi) = A\psi^{\gamma_1} + B\psi^{\gamma_2}$ dan titik batas tak diketahui $b^*$ menuntut kesinambungan nilai $V(b^*) = b^*$ serta kesinambungan gradien $V'(b^*) = 1$, yang menutup sistem menjadi rumus eksplisit $b^* = [\gamma_2(1-\gamma_1)/(\gamma_1(1-\gamma_2))]^{1/(\gamma_2-\gamma_1)}$, terkonfirmasi oleh pencarian akar Brent independen hingga `3,553e-15` (`A4`).
7. **Koordinat Logaritmik Tergeser $\Delta = y - y^*$ Anti-Luapan (`evalHPrimeAtY`, `evalVExtOverPsiAtY`):** Mengevaluasi $b^{1-\gamma_2}$ secara langsung meluap ke nol ketika $\gamma_2$ besar ($\sigma$ kecil); memfaktorkan $(e^y/b^*)^{\gamma_k - 1} = e^{(\gamma_k - 1)(y - y^*)}$ menjaga stabilitas numerik penuh dan memungkinkan evaluasi `243` miliar sel brute force tanpa *underflow*.
8. **Konveksitas Ketat $V_{\mathrm{ext}}$ dan Uji Tanda Berkondisi Baik $h'(\psi)$ (`onggiRowBruteforce`, `onggiRowClassify`):** Karena $\gamma_1(\gamma_1 - 1) > 0$ dan $\gamma_2(\gamma_2 - 1) > 0$, turunan kedua $V''_{\mathrm{ext}}(\psi) > 0$ di seluruh $\psi > 0$, sehingga $h'(\psi) = V'_{\mathrm{ext}}(\psi) - 1$ memiliki akar sederhana tunggal di $b^*$ dengan tanda negatif di $[1, b^*)$ dan positif di $(b^*, \infty)$.
9. **Klasifikasi Indeks Bilangan Bulat dan Koreksi Batas $\pm 3$ Sel (`onggiRowClassify`):** Pada kisi log seragam $y_i = i / 10^{12}$, banyak sel berhenti dihitung seketika via $\lceil y^* \cdot 10^{12} \rceil$ lalu disinkronkan dengan evaluasi langsung $h'$ pada $\pm 3$ indeks sekitar transisi (`6.902` koreksi di `121,5` juta baris), menghasilkan `0` ketidakcocokan pada seluruh `2.430` jendela brute force (`H1`).
10. **Ketaksamaan Dominansi Hambatan $V_{\mathrm{ext}}(\psi) \ge \psi$ (`onggiRowBruteforce`):** Akibat konveksitas ketat dan persinggungan di $b^*$, ekstensi solusi kelanjutan selalu mendominasi fungsi imbal di seluruh domain; pemindaian `243` miliar sel memverifikasi `0` pelanggaran di bawah toleransi $4\operatorname{ulp}(\psi)$ (`H2`).
11. **Geometri Akar Ganda *Smooth Fit* dan Skala Lebar Kabur $O(\sqrt{\operatorname{ulp}/h''(b^*)})$ (`solveRussianFromBp`, `onggiRowBruteforce`):** Karena suku linear Taylor lenyap di $b^*$, selisih $V_{\mathrm{ext}}(\psi) - \psi \approx \frac{1}{2}h''(b^*)(\psi - b^*)^2$ jatuh di bawah $4\operatorname{ulp}(\psi)$ sepanjang $O(\sqrt{\operatorname{ulp}})$ (`~4×10^4` sel), memvalidasi prediksi `fuzzy_count / fuzzy_pred` pada `100%` jendela sekaligus membuktikan mengapa uji literal $V_{\mathrm{ext}} \le \psi$ gagal total di sisi $\psi > b^*$ (`H7`).
12. **Statika Komparatif Ketidaksabaran $\partial b^*/\partial \lambda < 0$ (`processClassifyBlock`):** Kenaikan laju diskonto tambahan $\lambda$ memperbesar biaya peluang menunggu sehingga selalu menekan batas penghentian optimal ke bawah; verifikasi menyeluruh atas `405.000` deret `(r, δ, σ)` mencatat `100%` monotonitas turun ketat (`H3`).
13. **Nilai Opsi Menunggu terhadap Volatilitas $\partial b^*/\partial \sigma > 0$ (`processClassifyBlock`):** Volatilitas lebih tinggi memperbesar peluang lonjakan puncak baru $M_t$ sementara sisi bawah dipantulkan oleh $M_t/X_t \ge 1$, menaikkan ambang berhenti $b^*$ pada seluruh `810.000` deret `(r, δ, λ)` (`H4 = 100%`).
14. **Nilai Kebijakan Ambang Tertutup $V_b(1)$ dan Optimalitas Global (`evalPolicyValueAt1`, `checkH8GlobalOptimality`):** Untuk sembarang ambang tetap $b > 1$, nilai kebijakan awal $V_b(1) = (\gamma_2 - \gamma_1) / (\gamma_2 b^{\gamma_1 - 1} - \gamma_1 b^{\gamma_2 - 1})$ memiliki penyebut cembung ketat dengan minimum tunggal di $b = b^*$; pengujian `31` ambang bertetangga pada `121,5` juta baris mencatat `0` pelanggaran (`H8`).
15. **Syarat Orde Pertama Optimalitas via Turunan Complex-Step (`ComplexWorkspace`, `processClassifyBlock`):** Mengangkat $b \mapsto b^* + i h$ ($h = 10^{-30}$) dalam ruang kerja `Float64Array` praalokasi mengevaluasi $\partial V_b(1)/\partial b = \operatorname{Im}(V_{b^* + ih}(1))/h$ bebas pembatalan, membuktikan keoptimalan stasioner hingga `3,735e-12` (`A10`).
16. **Invariansi Reparametrisasi Geseran Dividen `PLB_REPARAM` (`hashReparamRecord`, `runClassifyStage`):** Menggeser $(r, \delta, \lambda) \mapsto (r + \Delta, \delta + \Delta, \lambda - \Delta)$ mempertahankan $(\mu = r - \delta, \beta = \lambda + \delta, \sigma)$ identik; seluruh `23.100.000` kelas ekuivalen menghasilkan rekaman kanonik bit-identik (`H9 = 0`).
17. **Masalah Komplementaritas Linear (LCP) Variasional untuk Penghentian Optimal (`solvePerpetualLCP`):** Penghentian optimal perpetual ekuivalen dengan sistem komplementaritas $\min(-(\mathcal{L} - \beta)V, V - \psi) = 0$ pada kisi $y \in [0, \ln(4b^*)]$; diskretisasi beda pusat + hantu Neumann orde-2 menghasilkan matriks-M tridiagonal dengan koefisien diagonal dominan ketat.
18. **Algoritma Langsung Brennan–Schwartz $O(N)$ vs Relaksasi PSOR (`solvePerpetualLCP`, `solvePerpetualLCPPSOR`):** Karena daerah berhenti berbentuk satu interval atas $[y_{\mathrm{stop}}, y_{\max}]$, eliminasi maju-mundur Brennan–Schwartz (1977) menyapu matriks tridiagonal sambil memproyeksikan $u_i \ge e^{y_i}$ secara eksak dalam waktu linear, diverifikasi silang terhadap PSOR ($\mathrm{tol} = 10^{-14}$) dan menghasilkan galat maksimum `0,980` sel kisi (`A5`) serta orde konvergensi pada `11/12` baris (`H5`).
19. **Penghalusan Sekan Linear Batas Bebas Diskret (`solvePerpetualLCP`):** Penentuan $b_{\mathrm{num}}$ murni dari indeks aktif pertama menderita galat kuantisasi $O(\Delta y)$ bergelombang; mengekstrapolasi akar linear $g = u - e^y$ dari dua titik lanjut terakhir $(i_{\mathrm{stop}}-2, i_{\mathrm{stop}}-1)$ menjaga konsistensi halus dan mereduksi galat di bawah satu lebar kisi pada seluruh `12` baris `S12`.
20. **Batas Bebas Berjatuh Tempo Terhingga dan Monotonitas Waktu Mundur (`solveFiniteMaturityRow`):** Memundurkan waktu $\tau = T - t$ via skema Euler implisit terproyeksi $(I + \Delta T M)u^{k+1} \ge u^k$, $u^{k+1} \ge e^y$ memaksa batas bebas $b_T(T)$ naik monoton mendekati $b^*$ dari bawah seiring $T$ membesar (`12/12` lulus `H6`), sambil memperlihatkan konvergensi lambat bila $\beta$ sangat kecil (`gap64 = 3,076` pada `S12[5]`).
21. **Pantulan Skorokhod Eksak Gerak Brown di Batas Bawah (`simulateThresholdMC`):** Untuk langkah makro $h$ pada proses log-rasio $y_t \ge 0$, minimum gerak Brown berdrift $\Delta B = m_y h + \sigma\sqrt{h} Z$ berdistribusi eksplisit $m_{\min} = \frac{1}{2}(\Delta B - \sqrt{\Delta B^2 - 2\sigma^2 h \ln U_1})$, sehingga pembaruan $y_{\mathrm{end}} = \max(\Delta B - m_{\min}, y + \Delta B)$ menghilangkan bias diskretisasi pantulan di $0$.
22. **Koreksi Lintas Batas Atas Berbasis Jembatan Brown dan Langkah Makro Adaptif (`computeMcMacroK`, `simulateThresholdMC`):** Probabilitas lintasan kontinu melintasi $y^*$ di antara dua simpul waktu yang keduanya di bawah $y^*$ adalah $p_{\mathrm{hit}} = \exp(-2(y^* - y)(y^* - y_{\mathrm{end}})/(\sigma^2 h))$; memilih langkah makro $K$ sedemikian hingga peluang menyentuh $0$ dan $y^*$ serentak $< 10^{-60}$ memulihkan nilai tertutup hingga $\max|z| = 2,359$ (`A6`) dan laju $n^{-1/2}$ pada `12/12` baris (`H10`) dengan `0` pemotongan horizon.
23. **Akumulasi `BigInt` Melampaui $2^{64}$ dan Penulis JSON Bilangan Bulat Tepat (`verifyBigIntVsDecimalStrings`, `stringifyBigIntSafeJson`):** Jumlah sel $6,075 \times 10^{20} \approx 32,9 \times 2^{64}$ melampaui batas presisi `number` ($2^{53}-1$) maupun `uint64`; pemisahan hitungan baris (`number`) dari agregasi blok/atlas (`BigInt`) serta pemformatan literal integer dari `BigInt.toString()` menjamin eksaktitas `0` selisih terhadap aritmetika string desimal independen (`A8`).
24. **Paritas Worker `SharedArrayBuffer`, Plasebo Urutan `PLB_ORDER`, dan Audit Nol Alokasi (`runClassifyStage`, `checkWorkerParity1248`, `measureHotLoopAllocsProxy`):** Penjadwalan blok dinamis via `Atomics.add` yang direduksi menurut ID melalui pohon FNV-1a menghasilkan hash identik `3c90ab32b3d2cfc8` pada `1/2/4/8` worker, `27` blok acak (`A9 = 0`), dan `--jitless` vs JIT, sementara pemantau peristiwa GC mengonfirmasi `loop_allocs = 0` di jalur `run`.

## 10. Kesimpulan, Batasan Model, dan Deviasi

- **Kesimpulan:** Proyek `day024f` (`Onggi`, Q13) menjawab kelima poros pertanyaan tunggal secara tuntas dan jujur: (i) klasifikator eksak berbasis $b^*$ sepakat `100%` (`0` selisih pada `243` miliar sel brute force) sehingga klasifikasi `607,5` triliun triliun sel terverifikasi penuh; (ii) $b^*$ turun ketat terhadap $\lambda$ (`405.000/405.000`) dan naik terhadap $\sigma$ (`810.000/810.000`), hanya bergantung pada $(\mu, \beta, \sigma)$ (`0` selisih pada `23,1` juta kelas `PLB_REPARAM`); (iii) zona tak-terbedakan *smooth fit* `fuzzy_count` cocok `100%` (`2.426/2.426`) dengan prediksi $\sqrt{8\operatorname{ulp}/h''}$, tetapi uji literal $V_{\mathrm{ext}} \le \psi$ gagal total di sisi $\psi > b^*$ akibat kontak akar ganda cembung sehingga `H7` (`K09`) jujur berstatus `belum tercapai`; (iv) LCP Brennan–Schwartz mendekati $b^*$ dalam `0,980` sel kisi (`A5`, `H5 = 11/12`) dan $b_T(T)$ naik monoton mendekati $b^*$ (`H6 = 12/12`); (v) Monte Carlo kebijakan ambang memulihkan nilai tertutup ($\max|z| = 2,359$, `0` pemotongan) dan konvergen pada laju $n^{-1/2}$ (`12/12`). Secara keseluruhan **`13/14` kriteria `tercapai`** dan klaim utama (`K12`) **`tercapai`**.
- **BATAS MODEL:**
  1. Model mengasumsikan volatilitas, bunga, dividen, dan diskonto tambahan konstan ($\lambda > 0$) tanpa lompatan atau biaya transaksi.
  2. Batas kisi $y < 5$ ($\psi < e^5 \approx 148,41$) membuat `22.290` baris ber-$\beta$ sangat kecil dan $\sigma$ tinggi memiliki $b^*$ di luar rentang kisi (tercatat eksplisit sebagai besaran yang diukur, bukan kegagalan numerik).
  3. Determinisme bit-identik fungsi transendental (`Math.exp`/`log`) dijamin pada biner runtime V8/Node yang sama (`Node v24.21.0`, `arm64`, JIT maupun `--jitless`), bukan lintas versi mesin JS yang berbeda.
- **Deviasi dan Catatan Implementasi:**
  1. **Pencarian keunikan (`git grep` pengganti `rg`):** `rg` tidak tersedia di `PATH`, sehingga pencarian memakai `git grep -ilE "russian|rusia|shepp|shiryaev|optimal stopping|penghentian optimal|free boundary|batas bebas|smooth fit|lookback" -- docs projects days` (`30` berkas cocok). Irisan yang teridentifikasi seluruhnya berbeda domain: `day021e` (Q02 *lookback* — penetapan harga opsi lookback tanpa penghentian optimal), `day023b` (Q50 indeks Gittins — penghentian/alokasi diskret, bukan batas bebas difusi kontinu), dan `day002k`/`day021k` (put Amerika/LSMC — batas bebas pada harga $S$ berjatuh tempo terhingga, bukan reduksi numeraire Shepp–Shiryaev pada $\psi = M/X$).
  2. **Bahasa TypeScript vs tabel `docs/PENGEMBANGAN_200QB.md`:** Tabel awal mencatat Rust untuk `Q13`, sedangkan sesi ini memakai TypeScript sesuai kartu standar (sah menurut `QNT-07`).
  3. **Langkah makro adaptif eksak $K$ pada Monte Carlo (`computeMcMacroK`):** Terkunci di `SPEC.md`; menjaga peluang menyentuh batas $0$ dan $y^*$ serentak $< 10^{-60}$ dan galat diskonto per langkah $\le 2\times 10^{-4}$ sehingga baris ber-$\beta = 0,0005$ (`T_max = 47.104` tahun) tetap selesai dalam anggaran waktu tanpa bias horizon (`trunc_count = 0`, `A6 = 2,359`).
  4. **Proksi `loop_allocs`:** Di Node/V8 tidak ada pencatat `operator new` seperti C++; `loop_allocs = 0` diukur nyata sebagai proksi lewat jumlah peristiwa GC (`PerformanceObserver('gc')`) dan `heapUsed` pasca-`gc()` (`--expose-gc`), sesuai spesifikasi sesi.
  5. **Kompresi arsip `.csv.gz`:** Menggunakan `node:zlib` `zlib.gzipSync(..., { level: 9 })` dengan 4 byte header `MTIME` dinolkan eksplisit (`00000000`) sehingga seluruh 5 arsip bit-identik antar-run dan antar-worker.
  6. **Status jujur `H7` (`K09` `belum tercapai`):** Tidak mengubah ambang/arah `SPEC.md`; kedua metrik (`fuzzy_misclass` literal untuk `H7` dan `fuzzy_count` pita *smooth fit*) dilaporkan berdampingan.

## 11. Referensi dan Jejak Bukti

- **Referensi Teori:** Shepp, L. & Shiryaev, A. N. (1993), *The Russian Option: Reduced Regret*, Annals of Applied Probability 3(3), 631–640; Shepp, L. & Shiryaev, A. N. (1994), *A New Look at Pricing of the "Russian Option"*, Theory of Probability and Its Applications 39(1), 103–119; Brennan, M. J. & Schwartz, E. S. (1977), *The Valuation of American Put Options*, Journal of Finance 32(2), 449–462; Peskir, G. & Shiryaev, A. N. (2006), *Optimal Stopping and Free-Boundary Problems*, Birkhäuser; Glasserman, P. (2004), *Monte Carlo Methods in Financial Engineering*, Springer (jembatan Brown & pantulan Skorokhod); Squire, W. & Trapp, G. (1998), *Using Complex Variables to Estimate Derivatives of Real Functions*, SIAM Review 40(1), 110–112; Acklam, P. J. (2003), *An Algorithm for Computing the Inverse Normal Cumulative Distribution Function*.
- **Artefak Lokal:**
  - Proyek (`26` berkas terlacak, `logic_lines_total = 4.390`, `catalog = 44`, `non_catalog = 4.346`): [README proyek](../../projects/typescript/day024f_onggi_russian/README.md), [SPEC terkunci](../../projects/typescript/day024f_onggi_russian/SPEC.md), `projects/typescript/day024f_onggi_russian/{package.json,package-lock.json,tsconfig.json,meta.json,.gitignore,tests/selftest.test.ts,src/*.ts}`.
  - Keluaran terverifikasi: `outputs/day024f/{results.json,russian_atlas.csv.gz,russian_rows_sample.csv.gz,bruteforce.csv.gz,free_boundary.csv.gz,mc_policy.csv.gz}`.
  - Audit lanjutan Bagian B sesi ini: [day022_fixes.md](../analisis/day022_fixes.md) (`Bagian 13`) dan [CHANGELOG.md](../CHANGELOG.md).
