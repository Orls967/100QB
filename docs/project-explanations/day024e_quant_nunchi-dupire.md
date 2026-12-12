# Day 24e — Nunchi: Inversi Volatilitas Lokal Dupire, Klasifikasi Eksak 12,15 Kuadriliun Sel, Brute Force 243 Miliar Sel, PDE Maju, dan Ill-Posedness (`Q08`, TypeScript)

## 1. Ringkasan Eksekutif dan Pertanyaan Tunggal

**Nunchi** (Korea: kepekaan membaca situasi yang tidak diucapkan—di sini: mengekstraksi permukaan volatilitas lokal $v_{\mathrm{loc}}(k, T)$ yang tersembunyi di balik permukaan varians total implisit SSVI berstruktur waktu) adalah proyek quant skala penuh konsep **Q08** dalam **TypeScript** (`Node v24.21.0`, `0` dependensi runtime, hanya modul bawaan `node:worker_threads`, `node:zlib`, `node:fs`, `node:crypto`, `node:perf_hooks`). Proyek ini melanjutkan langsung `day024d` (Bojagi, Q09) dengan skala klasifikasi **`50.000×` lebih besar** (`243.000.000.000` sel $\to$ **`12.150.000.000.000.000`** sel = `1,215 × 10^16` sel, atau `2.500.000.000×` `day024c`).

**Pemisahan Kejujuran Skala (`FAKTA`):**
- **`cells_classified = 12.150.000.000.000.000` (`1,215 × 10^16` sel):** seluruh `81.000` permukaan × `1.500` jatuh tempo (`121.500.000` baris) × `100.000.000` strike **diklasifikasikan secara eksak** melalui pengakaran fungsi Durrleman $g(k)$ dan $\partial_\theta w(k, T)$ di ruang-$u$ (`nunchiRowClassify`), penghitungan titik grid integer (`countIndicesInInterval`), dan evaluasi langsung SSVI pada `±3` indeks di sekitar setiap akar dan ekstremum. Seluruh `1,215 × 10^16` sel **tidak** dievaluasi satu per satu (evaluasi mentah akan memakan ratusan hari di V8).
- **`cells_evaluated_bruteforce = 243.000.000.000` (`2,43 × 10^11` sel):** subset `2.430` baris (`row_id ≡ 0 mod 50.000`) × `100.000.000` strike—seukuran seluruh `day024d`—**dievaluasi brute force sel demi sel** (`nunchiRowBruteforce`) untuk memverifikasi ketepatan klasifikator pada tingkat sel tunggal.

**Jawaban Jujur atas Pertanyaan Tunggal (`HASIL`):**
1. **Kesepakatan klasifikator vs brute force (`H1`):** **Ya, tepat 100%.** Pada seluruh `2.430` baris brute force (`243.000.000.000` sel, memuat `2.422.453.429` sel `butterfly` di `306` baris), klasifikator ruang-$u$ mencatat **`0` baris berselisih** (`0` sel meleset dari `243` miliar sel) dan **`n_boundary_fixed = 0`** di seluruh `121,5` juta baris, memvalidasi klasifikasi eksak seluruh `1,215 × 10^16` sel.
2. **Peta ketakterdefinisian $v_{\mathrm{loc}}$ (`Lapis A`):** Dari `12.150.000.000.000.000` sel, **`12.017.296.724.574.992` (`98,9078%`)** bernilai `ok` ($v_{\mathrm{loc}} > 0$ hingga), **`132.703.275.425.008` (`1,0922%`)** bernilai `butterfly` ($g \le 0$), dan **`0` (`0%`)** bernilai `kalender` (`H2`, Teorema 4.1 Gatheral–Jacquier). Seluruh pelanggaran `butterfly` terkonsentrasi pada $\gamma \in \{0,6; 0,8\}$ (`96,81%` pada $\gamma = 0,8$ di jatuh tempo pendek dan varians rendah karena $c_2 = \eta^2 \theta^{1-2\gamma}(1+|\rho|) \to \infty$ saat $\theta \to 0$), meningkat monoton terhadap $\eta$ dan $|\rho|$, serta simetris persis terhadap $\rho \to -\rho$ (`H9 = 0` ketidakcocokan). Sementara `21.218.391 / 29.726.834` (`71,38%`) baris dengan $c_2 > 4$ tetap tanpa sel `butterfly`.
3. **Pemulihan harga PDE Dupire maju (`A5`, `H6`):** **Sebagian.** Seluruh `12/12` permukaan `S12` memulihkan harga call Black jauh di bawah toleransi (`A5 = 5,312e-5 <= 1e-3`, margin `19×`). Namun orde konvergensi Crank–Nicolson hanya masuk `[1,5; 2,5]` pada **`9/12` permukaan (`75,0% < 83,33%`)** sehingga **`H6` berstatus `belum tercapai`**. Tiga permukaan gagal (`sid ∈ {15484, 50014, 76849}`, orde `0,71`–`1,46`) mengalami singularitas hukum pangkat jangka pendek $v_{\mathrm{loc}} \propto T^{-\gamma}$ saat $T \to 0$ pada kisi waktu seragam.
4. **Kurva penguatan noise & ill-posedness (`H7`, `H8`, `H10`):** **Tidak terdukung pada grid tetap (`belum tercapai`).** Pada $\varepsilon = 10^{-6}$, `81/96` (`84,4%`) kurva masih turun ketat (`H7`) dan `69/96` (`71,9%`) bergradien $\approx -2$ (`H8`). Namun saat $\varepsilon \in \{10^{-5}, 10^{-4}\}$ dan $h$ mengecil, simpangan baku noise penyebut $\sqrt{6}\varepsilon/h^2$ (mencapai `39,2` pada $\varepsilon = 10^{-4}, h = 0,0025$) melampaui penyebut Dupire sejati $\partial_{kk} c - \partial_k c$ (turun hingga `5,1e-7` di OTM $k = 0,4$), mendorong estimasi $v_{\mathrm{FD}}$ dari rezim linear asimtotik ke rezim ledakan rasio Cauchy dengan **`15.100 / 92.160` (`16,38%`)** replikasi `fd_invalid`. Total `H7 = 116/288 (40,28%)`, `H8 = 115/288 (39,93%)`, dan `H10 = 12/96 (12,50%)` karena $h^*$ mentok pada batas atas grid `0,04`.

Ringkasan akhir dari `outputs/day024e/results.json`: **`10/14` kriteria `tercapai`, `4/14` `belum tercapai` (`K08`, `K09`, `K11`, `K12`), `0` `sebagian`, `0` `hampa`**, `vacuous_flags = []`, `spec_sha256 = d3f9c0fa6f9fd1e6b27e9b7f49447e52dad76fac96309317dd350cbba91168fd`, `grid_checksum_fnv1a = d594ce62b5cf1c64` (identik 2× full run, `770,69 s`, RSS `260,36 MB`, `loop_allocs = 0`).

## 2. Arsitektur, Modul TypeScript, dan Desain Konkurensi

Struktur proyek berada di `projects/typescript/day024e_nunchi_dupire/` dengan **`27` berkas terlacak** (`<= 60`), **`1` pemanggilan `test(`** di `tests/selftest.test.ts` (berisi `19` sub-pemeriksaan), **`0` dependensi runtime**, dan **`logic_lines_total = 5.033`** (`logic_lines_catalog = 71`, `logic_lines_non_catalog = 4.962`). `tsconfig.json` mengunci `"strict": true`, `"target": "ES2022"`, `"module": "NodeNext"`. `dist/` dan `out/` dikecualikan di `.gitignore` (`git ls-files dist` kosong).

| Modul (`src/*.ts`) | Tanggung Jawab Utama |
|---|---|
| `rng.ts` | PRNG deterministik `SplitMix64` $\to$ `xoshiro256++` berbasis pasangan `Uint32` (`Math.imul`, `>>> 0`), uniform 53-bit, normal polar buatan sendiri; `0` `Math.random`. |
| `special.ts` | `erfcCody` (aproksimasi rasional Cody 1969, galat relatif $\le 10^{-15}$), `normCdf`, `normPdf`, dan `invNormCdf` (Acklam + 2 iterasi Halley). |
| `ssvi_ts.ts` | Struktur waktu Heston $\theta(T), \theta'(T)$, kurva SSVI $\varphi(\theta) = \eta\theta^{-\gamma}$, `evalSSVIPoint`, `evalGatheralG`, `evalDurrlemanG`, pemetaan `ssviToRaw`, survival `ssviSurvivalD`, serta seleksi terkunci `selectSFreeAndS12` (dimemoisasi). |
| `localvol.ts` | Dua representasi volatilitas lokal: bentuk varians `evalLocalVolVarianceForm` ($\partial_T w / g$) dan bentuk harga `evalLocalVolPriceFormFromRow` ($2\partial_T c / (\partial_{kk} c - \partial_k c)$) untuk jangkar `A6`. |
| `complex_step.ts` | Aritmetika kompleks minimal praalokasi `ComplexWorkspace` (`Float64Array`) untuk `evalSSVITimeDerivComplexStep` (`A3`) dan `evalBlackCallStrikeDerivComplexStep` (`A10`) pada $h = 10^{-30}$. |
| `classify.ts` | Klasifikator eksak `nunchiRowClassify`: pemindaian ruang-$u$ (`601` titik, `[-12, 12]`), penyempurnaan Brent minimum lokal (`1e-12`), pengakaran Brent (`1e-15` dalam $k$), `countIndicesInInterval`, dan verifikasi batas `±3` indeks. |
| `bruteforce.ts` | Hot-loop monomorfik `nunchiRowBruteforce` tanpa alokasi heap untuk `10^8` strike per baris (`8,79 ns/sel` ekuivalen 1 inti di V8 `arm64`), sekaligus mengukur `A1`. |
| `dupire_pde.ts` | Solver PDE Dupire maju `solveDupirePDE` (Crank–Nicolson + `4` setengah langkah Rannacher, solver tridiagonal Thomas di `Float64Array` praalokasi) serta `solveConstantVolPDE` untuk selftest. |
| `black.ts` | Call/put Black ternormalisasi (`blackCallNorm`, `blackPutNorm`) dan kuadratur payoff lognormal Simpson `100.000` selang (`blackCallQuadSimpson`) untuk `A7`. |
| `noise_fd.ts` | Stensil beda pusat `evalNoiselessDupireFD`, simulasi noise `runLayerCNoise` (`92.160` replikasi), pelacakan eksplisit `fd_invalid`, dan estimasi parabolik `estimateHStar`. |
| `treehash.ts` | FNV-1a 64-bit pasangan `Uint32` (`Fnv1a64`), pemformat bit IEEE-754 heksadesimal `doubleToHexBE` via `DataView`, dan penggabungan pohon big-endian `combineDigestsBE`. |
| `pool.ts`, `worker.ts`, `worker_tasks.ts` | Pool `node:worker_threads` dengan antrean kerja atomik `Atomics.add` di `SharedArrayBuffer`, menulis hasil berindeks ID untuk reduksi berurut deterministik lintas `1/2/4/8` worker. |
| `alloc_probe.ts`, `grid.ts`, `eval.ts`, `ioout.ts`, `main.ts` | Pengukur proksi GC (`PerformanceObserver('gc')` + `heapUsed` dengan `--expose-gc`), orkestrasi `small`/`full`, `evaluateCriterion` + detektor `hampa`, penulis CSV/`zlib.gzipSync(level:9)` (`MTIME=0`)/JSON aman `BigInt`, dan CLI. |

**Profil CPU (`node --cpu-prof`, grid mini `1` worker):** sebelum memoisasi `selectSFreeAndS12`, hot spot teratas adalah `nunchiRowBruteforce` (`23,4%`), `selectSFreeAndS12` (`18,2%`), `advance` (`6,2%`), `phiOf` (`3,8%`), `evalLocalVolVarianceForm` (`2,9%`), dan GC (`0,4%`). Memoisasi `selectSFreeAndS12` menghilangkan rekomputasi `8,1` juta evaluasi berulang pada audit paritas tanpa mengubah satu bit pun output.

## 3. Spesifikasi Matematis, Grid, dan Identitas Terkunci (`ASUMSI` & `SPEC.md`)

Seluruh rumus, grid, dan ambang dikunci pada `projects/typescript/day024e_nunchi_dupire/SPEC.md` (`spec_sha256 = d3f9c0fa6f9fd1e6b27e9b7f49447e52dad76fac96309317dd350cbba91168fd`) sebelum run penuh pertama.

- **Permukaan SSVI Berstruktur Waktu (`ASUMSI`):** varians ATM total $\theta(T) = v_\infty T + (v_0 - v_\infty)(1 - e^{-\kappa T})/\kappa$ dengan $\theta'(T) = v_\infty + (v_0 - v_\infty)e^{-\kappa T} > 0$, $\varphi(\theta) = \eta \theta^{-\gamma}$, dan $w(k, T) = \frac{\theta}{2}[1 + \rho\varphi k + \sqrt{(\varphi k + \rho)^2 + 1 - \rho^2}]$.
- **Turunan Waktu Tertutup:** $\partial_T w = \theta'(T)\,\partial_\theta w$ dengan $\partial_\theta w = \frac{w}{\theta} - \frac{\gamma\varphi k}{2}\left[\rho + \frac{\varphi k + \rho}{\sqrt{(\varphi k + \rho)^2 + 1 - \rho^2}}\right]$. Untuk $0 \le \gamma \le 1$, $\partial_\theta w > 0$ di seluruh $\mathbb{R}$ (Teorema 4.1 Gatheral–Jacquier).
- **Penyebut Gatheral = Fungsi Durrleman:** $g_{\mathrm{Gath}} = 1 - \frac{k w'}{w} + \frac{1}{4}\left(-\frac{1}{4} - \frac{1}{w} + \frac{k^2}{w^2}\right)w'^2 + \frac{w''}{2} \equiv \left(1 - \frac{k w'}{2w}\right)^2 - \frac{w'^2}{4}\left(\frac{1}{w} + \frac{1}{4}\right) + \frac{w''}{2} = g_{\mathrm{Durr}}$, sehingga $v_{\mathrm{loc}}(k, T) = \partial_T w / g$.
- **Grid Lapis A (koordinat bilangan bulat $\to$ 1 pembagian):** $\eta \in \{0,25; \dots; 2,25\}$ (`9`) $\times$ $\gamma \in \{0; 0,2; 0,4; 0,6; 0,8\}$ (`5`) $\times$ $v_0 \in \{0,01; 0,02; 0,04; 0,06; 0,09; 0,16\}$ (`6`) $\times$ $v_\infty \in \{0,01; 0,02; 0,04; 0,06; 0,09\}$ (`5`) $\times$ $\kappa \in \{0,5; 1; 2; 4\}$ (`4`) $\times$ $\rho \in \{-0,7; \dots; 0,7\}$ (`15`) $\times$ $T_j = j/250$ (`1.500`) $\times$ $k_i = (2i - 99.999.999)/50.000.000$ (`100.000.000`, simetris persis $k_{99.999.999-i} = -k_i$). Total `81.000` permukaan, `121.500.000` baris, `12.150.000.000.000.000` sel.
- **Seleksi `S_free` dan `S12`:** dari seluruh permukaan dengan $i_\rho = 4$ ($\rho = -0,3$), tepat **`3.348`** permukaan memenuhi $c_1 < 4$ dan $c_2 \le 4$ pada seluruh `1.500` jatuh tempo; `12` indeks seragam menghasilkan `S12 = [4, 4564, 10924, 15484, 21859, 29119, 37279, 45439, 50014, 58174, 66334, 76849]`.
- **Ambang Bonferroni:** `m_A = 4` (empat uji z PRNG pada `A8`), $\alpha = 0,01$ dua sisi, $z_{\mathrm{crit},A} = \Phi^{-1}(1 - 0,01/8) = 3,0233414397391405$.

## 4. Hasil Lapis A: Atlas 12,15 Kuadriliun Sel dan Verifikasi Brute Force 243 Miliar Sel (`HASIL`)

Seluruh angka berikut berasal langsung dari `outputs/day024e/results.json`, `dupire_atlas.csv.gz`, dan `bruteforce.csv.gz`:

- **Total Klasifikasi (`BigInt` eksak):** `n_ok = 12.017.296.724.574.992` (`98,9078%`), `n_butterfly = 132.703.275.425.008` (`1,0922%`), `n_calendar = 0` (`0%`); jumlah persis `12.150.000.000.000.000` sel.
- **Menurut eksponen $\gamma$ (`2,43 × 10^15` sel per nilai $\gamma$):**
  - $\gamma \in \{0,00; 0,20; 0,40\}$: **`0` sel `butterfly` (`0,0000%`)** di seluruh `48.600` permukaan (`7,29 × 10^15` sel) karena $1 - 2\gamma > 0$ membatasi $c_2 \le 7,8$ di dalam interior bebas arbitrase.
  - $\gamma = 0,60$: `4.234.762.495.974` sel `butterfly` (`0,1743%`), menurun dari `0,3507%` pada bin awal $j \in [1, 25]$ ke `0,1436%` pada pertengahan dan `0,1725%` pada akhir.
  - $\gamma = 0,80$: `128.468.512.929.034` sel `butterfly` (`5,2868%`, menyumbang `96,81%` seluruh sel `butterfly`), menurun kuat terhadap tenor dari `7,2789%` ($j \in [1, 25]$) dan puncak `7,4709%` ($j \in [126, 150]$) ke `3,6972%` ($j \in [1476, 1500]$) karena $c_2 = \eta^2 \theta^{-0,6}(1+|\rho|)$ mengecil saat $T$ naik.
- **Menurut kelengkungan $\eta$ (`1,35 × 10^15` sel per nilai $\eta$):** naik tajam monoton dari `0,0001%` ($\eta = 0,25$; `750.153.290` sel) $\to$ `0,0023%` (`0,50`) $\to$ `0,0171%` (`0,75`) $\to$ `0,0732%` (`1,00`) $\to$ `0,2446%` (`1,25`) $\to$ `0,6518%` (`1,50`) $\to$ `1,4276%` (`1,75`) $\to$ `2,7303%` (`2,00`) $\to$ `4,6829%` ($\eta = 2,25$; `63.219.588.255.662` sel).
- **Menurut korelasi $\rho$ dan struktur waktu $(v_0, v_\infty, \kappa)$:** simetris sempurna terhadap $\rho = 0$ (`0,4267%`, `3.456.150.810.682` sel) hingga $|\rho| = 0,70$ (`2,2883%`, tepat `18.535.523.629.287` sel pada $\rho = -0,70$ dan $\rho = +0,70$!). Varians rendah $(v_0 = 0,01; v_\infty = 0,01)$ mencatat laju `butterfly` tertinggi (`1,5345%`), sedangkan varians tinggi lambat meluruh $(v_0 = 0,16; v_\infty = 0,09; \kappa = 0,5)$ mencatat terendah (`0,6849%`).
- **Verifikasi Brute Force (`2.430` baris = `243.000.000.000` sel):** `306/2.430` baris memuat sel `butterfly` (`2.422.453.429` sel = `0,9969%`, hingga `2` lari negatif terpisah per baris). Selisih antara `nunchiRowClassify` dan `nunchiRowBruteforce` adalah **`0` baris berselisih dan `0` sel berselisih**. Nilai `h1_max_gmin_diff = 0,6183` adalah hal wajar karena `g_min_det` meminimalkan $g(k)$ di seluruh $\mathbb{R}$ (mencapai asimtot sayap $(4-\beta^2)/16 \approx 0,25$), sedangkan `g_min_bf` hanya pada $[-2, 2]$ (mis. `row_id = 2.350.000`: `g_min_bf = 0,8682` vs `g_min_det = 0,2499`, keduanya bebas arbitrase `0` sel `butterfly`).
- **Lima Besaran "Diukur, Bukan Hipotesis":** (1) total `ok`/`butterfly`/`kalender` seperti di atas; (2) **`21.218.391` dari `29.726.834` (`71,38%`)** baris dengan $c_2 > 4$ tetap bebas sel `butterfly`, mengonfirmasi temuan `day024d` pada skala struktur waktu; (3) **`arb_outside_grid_only_rows = 0`** karena pada grid ini $\max c_1 = 3,53377 < 4$ sehingga tidak ada arbitrase sayap (`det_wing = 0` di seluruh `121,5` juta baris) dan seluruh kantong interior berada di dalam $[-2, 2]$; (4) **`n_boundary_fixed_total = 0`** (toleransi akar Brent `1e-15` jauh lebih halus daripada $\Delta k = 4\times 10^{-8}$); (5) **`noise_fd_invalid_total = 15.100 / 92.160`** (`16,38%`).

## 5. Hasil Lapis B (PDE Dupire Maju) dan Lapis C (Kurva Penguatan Noise)

### Lapis B: PDE Dupire Maju pada `12` Permukaan `S12` ($\rho = -0,3$)

| `surf_id` | $(\eta, \gamma, v_0, v_\infty, \kappa)$ | Galat Maks Kasar | Galat Maks Halus | Orde $\log_2$ | Status `H6` |
|---:|---|---:|---:|---:|---|
| `4` | `(0,25; 0,0; 0,01; 0,01; 0,5)` | `1,611e-5` | `4,023e-6` | `2,0013` | lolos |
| `4564` | `(0,25; 0,4; 0,06; 0,02; 0,5)` | `7,134e-6` | `1,775e-6` | `2,0069` | lolos |
| `10924` | `(0,50; 0,2; 0,01; 0,04; 0,5)` | `1,474e-5` | `3,683e-6` | `2,0007` | lolos |
| `15484` | `(0,50; 0,6; 0,06; 0,06; 0,5)` | `8,663e-5` | `5,312e-5` | **`0,7055`** | **gagal** |
| `21859` | `(0,75; 0,4; 0,01; 0,09; 1,0)` | `1,203e-5` | `3,004e-6` | `2,0023` | lolos |
| `29119` | `(1,00; 0,2; 0,02; 0,01; 1,0)` | `1,200e-5` | `2,996e-6` | `2,0013` | lolos |
| `37279` | `(1,25; 0,0; 0,09; 0,02; 1,0)` | `6,238e-6` | `1,560e-6` | `2,0000` | lolos |
| `45439` | `(1,50; 0,0; 0,02; 0,04; 1,0)` | `1,079e-5` | `2,697e-6` | `2,0001` | lolos |
| `50014` | `(1,50; 0,4; 0,09; 0,06; 2,0)` | `2,317e-5` | `8,422e-6` | **`1,4601`** | **gagal** |
| `58174` | `(1,75; 0,4; 0,02; 0,09; 2,0)` | `1,794e-5` | `5,494e-6` | `1,7073` | lolos |
| `66334` | `(2,00; 0,2; 0,16; 0,01; 2,0)` | `6,671e-6` | `1,599e-6` | `2,0604` | lolos |
| `76849` | `(2,25; 0,4; 0,09; 0,01; 4,0)` | `7,053e-5` | `3,051e-5` | **`1,2089`** | **gagal** |

`FAKTA`: Akurasi absolut (`A5 = 5,312e-5 <= 1e-3`) tercapai dengan margin `19×`. Penurunan orde pada `3/12` permukaan bukanlah bug solver (selftest memverifikasi Crank–Nicolson orde `2,00` pada vol konstan, dan `6/12` permukaan halus mencapai `2,000`–`2,007`), melainkan konsekuensi matematis singularitas koefisien $v_{\mathrm{loc}}(k, T) \propto T^{-\gamma}$ dekat $T = 0$ pada SSVI ber-$\gamma$ dan $\eta$ tinggi: pada kisi waktu seragam $\Delta T$, kesalahan kuadratur lokal pada langkah pertama membatasi orde ke $O(\Delta T^{1-\gamma})$.

### Lapis C: Kurva Penguatan Noise (`92.160` Replikasi, `288` Kurva, `96` Deret $h^*$)

| Level Noise $\varepsilon$ | `H7` Monoton Turun | `H8` Kemiringan $\in [-2,5; -1,5]$ | `fd_invalid` / `30.720` | Rezim Fisik |
|---|---:|---:|---:|---|
| `1e-6` | **`81/96` (`84,4%`)** | **`69/96` (`71,9%`)** | `1.370` (`4,46%`) | Dekat rezim linear asimtotik (ATM/dekat-ATM) |
| `1e-5` | `34/96` (`35,4%`) | `46/96` (`47,9%`) | `4.599` (`14,97%`) | Transisi ke ledakan rasio penyebut |
| `1e-4` | **`1/96` (`1,0%`)** | **`0/96` (`0,0%`)** | **`9.131` (`29,72%`)** | Ledakan rasio Cauchy penuh ($\sqrt{6}\varepsilon/h^2 \gg \partial_{kk} c - \partial_k c$) |

Menurut strike $k$ (`72` kurva dan `23.040` replikasi per $k$): ATM $k = 0$ (penyebut terbesar) meraih `H7 = 40/72`, `H8 = 36/72`, `fd_invalid = 1.958`, sedangkan OTM $k = 0,4$ (penyebut kecil hingga `5,1e-7`) jatuh ke `H7 = 13/72`, `H8 = 11/72`, `fd_invalid = 6.551`. Total `fd_invalid` per $(h, \varepsilon)$: untuk $\varepsilon = 10^{-6}$ `[669, 285, 181, 141, 94]`, $\varepsilon = 10^{-5}$ `[2423, 1285, 475, 251, 165]`, $\varepsilon = 10^{-4}$ `[3016, 2754, 2071, 949, 341]`. Kemiringan $\ln\mathrm{amp}$ terhadap $\ln h$ berada di rentang `[-3,207; +3,034]` (median `-1,316`), dan kemiringan $\ln h^*$ terhadap $\ln\varepsilon$ (`H10`) berada di `[-0,602; +0,249]` dengan median **`0,0000`** (`12/96` dalam `[0,15; 0,35]`) karena pada $\varepsilon \ge 10^{-5}$ minimum RMSE menabrak batas atas grid $h = 0,04$.

## 6. Hasil Seluruh Jangkar (`A1`–`A10`) dan Hipotesis (`H1`–`H10`)

### Jangkar `A1`–`A10` (`10/10` `tercapai`)

| ID | Deskripsi | Terukur (`abs_error`) | Toleransi | `method` | Status |
|---|---|---:|---:|---|---|
| `A1` | Gatheral = Durrleman (`243` baris $\times 10^8$ = `24,3` miliar sel) | `1,421e-14` | `1e-12` | `independent_method` | `tercapai` |
| `A2` | Limit sayap $|g(\pm 10^{12}) - (4-\beta_\pm^2)/16|$ (`121,5` juta baris) | `2,000e-12` | `1e-9` | `analytic` | `tercapai` |
| `A3` | $\partial_T w$ analitik vs complex-step ($h = 10^{-30}$, `24,3` juta titik) | `5,557e-15` | `1e-12` | `independent_method` | `tercapai` |
| `A4` | Pemetaan SSVI $\to$ SVI mentah (`24,3` juta titik) | `7,916e-16` | `1e-13` | `exact` | `tercapai` |
| `A5` | PDE Dupire maju halus vs Black pada `12` permukaan `S12` | `5,312e-5` | `1e-3` | `independent_method` | `tercapai` |
| `A6` | $v_{\mathrm{loc}}$ bentuk harga vs bentuk varians ($g \ge 10^{-3}$) | `4,560e-13` | `1e-10` | `independent_method` | `tercapai` |
| `A7` | Call Black (`erfcCody`) vs Simpson `100.000` selang + PCP (`10.000` psg) | `2,942e-14` | `1e-12` | `independent_method` | `tercapai` |
| `A8` | PRNG vektor tetap + `4` uji z (`m_A = 4`) + `--jitless` vs JIT | `0,8187` | `3,0233` | `exact` | `tercapai` |
| `A9` | Plasebo urutan `PLB_ORDER` (`81` permukaan penuh + grid mini) | `0` | `0` | `exact` | `tercapai` |
| `A10` | Survival $D(k)$ vs $-e^{-k}\partial_k c$ complex-step (`24,3` juta titik) | `3,025e-14` | `1e-12` | `independent_method` | `tercapai` |

### Hipotesis `H1`–`H10` (`6/10` `tercapai`, `4/10` `belum tercapai`)

| ID | Klaim | Terukur | Ambang | Status |
|---|---|---:|---:|---|
| `H1` | Klasifikator vs brute force (`2.430` baris = `243` miliar sel) | `0` berselisih | `0` | `tercapai` |
| `H2` | Bebas kalender SSVI (`121,5` juta baris + `2.430` BF) | `0` sel | `0` | `tercapai` |
| `H3` | Kecukupan Gatheral–Jacquier ($c_1 < 4, c_2 \le 4$) | `0` pelanggaran | `0` | `tercapai` |
| `H4` | Sayap Lee ($c_1 > 4 \Rightarrow \mathrm{det\_neg\_R} = 1$; catatan: $\max c_1 = 3,5338$ di grid penuh, diuji non-vakuus di selftest) | `0` pelanggaran | `0` | `tercapai` |
| `H5` | Struktur waktu butterfly: (a) $\gamma \le 0,4$ naik (`48.600/48.600`), (b) $\gamma = 0,8$ turun (`16.200/16.200`) | `1,000000` | `>= 0,95` | `tercapai` |
| `H6` | Orde PDE Dupire $\in [1,5; 2,5]$ pada `>= 10/12` permukaan | `0,7500` (`9/12`) | `>= 0,8333` | **`belum tercapai`** |
| `H7` | Kurva `amp(h, ε)` turun ketat pada seluruh `5` `h` (`288` kurva) | `0,4028` (`116/288`) | `>= 0,90` | **`belum tercapai`** |
| `H8` | Kemiringan $\ln\mathrm{amp}$ vs $\ln h \in [-2,5; -1,5]$ (`288` kurva) | `0,3993` (`115/288`) | `>= 0,83` | **`belum tercapai`** |
| `H9` | Plasebo cermin `PLB_MIRROR` (`56,7` juta pasangan + `8,1` juta $\rho=0$) | `0` ketidakcocokan | `0` | `tercapai` |
| `H10` | Kemiringan $\ln h^*$ vs $\ln\varepsilon \in [0,15; 0,35]$ (`96` deret) | `0,1250` (`12/96`) | `>= 0,75` | **`belum tercapai`** |

## 7. Status Pencapaian (`K01`–`K14`)

| ID | Status | Terukur (`measured`) | Ambang (`threshold`) |
|---|---|---|---|
| `K01` | `tercapai` | `classified=12150000000000000(rows=121500000,surfs=81000),bf=243000000000(rows=2430),B=12x2,C=92160,nf=0,bv=0,max_gz=660707B` | `classified=12150000000000000(121500000,81000),bf=243000000000(2430),B=12x2,C=92160,nf=0,bv=0,gz<=8MiB` |
| `K02` | `tercapai` | `A1=1.421e-14,A2=2.000e-12` | `A1<=1.00e-12,A2<=1.00e-9` |
| `K03` | `tercapai` | `A3=5.557e-15,A4=7.916e-16` | `A3<=1.00e-12,A4<=1.00e-13` |
| `K04` | `tercapai` | `A5=5.312e-5,A6=4.560e-13` | `A5<=1.00e-3,A6<=1.00e-10` |
| `K05` | `tercapai` | `A7=2.942e-14,A8=8.187e-1` | `A7<=1.00e-12,A8<=3.02e+0` |
| `K06` | `tercapai` | `A9=0.000e+0,A10=3.025e-14` | `A9<=0.00e+0,A10<=1.00e-12` |
| `K07` | `tercapai` | `H1=0,H2=0,H3=0,H4=0` | `H1=0,H2=0,H3=0,H4=0` |
| `K08` | **`belum tercapai`** | `H5a=1.000000(48600/48600),H5b=1.000000(16200/16200),H6=0.7500(9/12)` | `H5a>=0.95&H5b>=0.95,H6>=0.8333(>=10/12)` |
| `K09` | **`belum tercapai`** | `H7=0.4028(116/288),H8=0.3993(115/288),min_amp=5.824e+0` | `H7>=0.90,H8>=0.83,min_amp>=1e-12` |
| `K10` | `tercapai` | `H9_pair_mis=0(checked=56700000),self_mis=0(rows=8100000)` | `H9_mis=0` |
| `K11` | **`belum tercapai`** | `H10=0.1250(12/96)` | `H10>=0.75(>=72/96)` |
| `K12` | **`belum tercapai`** | `fail_a=false,fail_b=true,fail_c=false,fail_d=true,c2gt4_nobut=21218391,out_only=0,bnd_fix=0,fd_inv=15100` | `main_claim_failed=false` |
| `K13` | `tercapai` | `probes=3/3,min_amp=5.8244e+0,flags=0` | `probes=3/3,min_amp>=1e-12,flags=0` |
| `K14` | `tercapai` | `parity_1248=true(70bad68a378f64b2),run1_vs_run2=match,jitless_vs_jit=match(70bad68a378f64b2),spec=d3f9c0fa6f9f,files=27,tests=1,loop_allocs=0(gc_proxy,heap_delta=1128264B),elapsed=770.69s,rss=211.08MB` | `parity=true,run1==run2,jitless==jit,spec_locked,files<=60,tests=1,loop_allocs=0,elapsed<=5400s,rss<=2048MB` |

## 8. Determinisme, Kinerja V8, dan Verifikasi Integritas

- **Dua Full Run Bit-Identik (`4` worker, `nice -n 10`, `Node v24.21.0`, `arm64`):**
  - Run 1 (`/tmp/day024e_run1`): `771,07 s`, puncak RSS `256,11 MB`, `grid_checksum_fnv1a = d594ce62b5cf1c64`, `EXIT_CODE = 0`.
  - Run 2 (`outputs/day024e`, `--compare-with /tmp/day024e_run1/results.json`): **`770,69 s`** (`classify = 155,60 s` = `5,12 µs/baris` 1-inti; `bruteforce = 534,21 s` = `8,79 ns/sel` 1-inti; `Lapis B = 1,58 s`; `Lapis C = 0,05 s`; `jangkar = 5,75 s`), puncak RSS **`260,36 MB`** (`/usr/bin/time -l` = `273.006.592` B $\le 2.048$ MB), `loop_allocs = 0` (proksi GC), `grid_checksum_fnv1a = d594ce62b5cf1c64`.
  - Seluruh `5/5` arsip `.csv.gz` lulus `cmp -s` bit-identik antara Run 1 dan Run 2 dengan header `MTIME = 00000000`: `dupire_atlas.csv.gz` (`9.911` B, `5bbc9bdf9e67ee94`), `dupire_rows_sample.csv.gz` (`660.707` B, `b928dd3409910fac`), `bruteforce.csv.gz` (`43.496` B, `9520df2c07f28284`), `pde.csv.gz` (`3.335` B, `1c7ebc635a931c88`), `noise_amp.csv.gz` (`38.995` B, `9ef5129119f04524`); `results.json` `13.058` B ($\le 200$ KB).
- **Paritas Worker & Mesin JS (`npm run verify`):** grid mini menghasilkan `70bad68a378f64b2` bit-identik pada seluruh `5` arsip untuk worker `1/2/4/8` (`npm run workers`) **dan** antara `node --jitless` vs JIT TurboFan default (`checkJitlessInRun` juga berjalan nyata di dalam full run).
- **Salinan Bersih (`/tmp/nunchi_copy`):** `npm ci && npm run build && npm test && npm run small` lulus bersih (`4,55 s` selftest, `9,24 s` small, checksum `70bad68a378f64b2`, `tests_count = 1`), `git ls-files dist` kosong, dan `grep -rn 'Math.random' src` kosong.

## 9. Landasan Teori Inversi Volatilitas Lokal Dupire, Klasifikasi Eksak, PDE Maju, dan Ill-Posedness (`Q08`, `24` Butir Unik)

1. **Struktur Waktu Varians ATM Gaya Heston (`thetaOf`, `thetaPrimeOf`):** Menetapkan $\theta(T) = v_\infty T + (v_0 - v_\infty)(1 - e^{-\kappa T})/\kappa$ memberi turunan waktu eksplisit $\theta'(T) = v_\infty + (v_0 - v_\infty)e^{-\kappa T} > 0$ yang menjamin akumulasi varians total naik ketat pada seluruh tenor $T \in (0, 6]$ sebagai pembilang hukum Dupire.
2. **Kurva Varians Total SSVI Berpangkat dan Gradien Tenornya (`phiOf`, `evalSSVIPoint`):** Memasangkan fungsi peluruhan $\varphi(\theta) = \eta\theta^{-\gamma}$ ke dalam permukaan SSVI menghasilkan laju pertumbuhan varians strike-spesifik $\partial_T w = \theta'(T)\partial_\theta w$ dengan $\partial_\theta w = \frac{w}{\theta} - \frac{\gamma\varphi k}{2}(\rho + (\varphi k + \rho)/R)$, mengendalikan langsung kelayakan lokal volatilitas Dupire.
3. **Ekuivalensi Aljabar Penyebut Gatheral dan Bentuk Kuadrat Sempurna (`evalGatheralG`, `evalDurrlemanG`):** Menjabarkan bentuk kuadrat $(1 - \frac{k w'}{2w})^2 = 1 - \frac{k w'}{w} + \frac{k^2 w'^2}{4w^2}$ membuktikan bahwa penyebut volatilitas lokal Gatheral $1 - \frac{k w'}{w} + \frac{1}{4}(-\frac{1}{4} - \frac{1}{w} + \frac{k^2}{w^2})w'^2 + \frac{w''}{2}$ identik secara eksak dengan faktor konveksitas call; verifikasi pada `24,3` miliar sel mencapai galat `1,421e-14`.
4. **Hukum Inversi Volatilitas Lokal Bentuk Varians dan Bentuk Harga (`evalLocalVolVarianceForm`, `evalLocalVolPriceFormFromRow`):** Rasio Dupire $v_{\mathrm{loc}} = 2\partial_T c / (\partial_{kk} c - \partial_k c)$ pada harga call ternormalisasi tereduksi melalui aturan rantai Black menjadi $\partial_T w / g(k, T)$, sehingga ketakterdefinisian $v_{\mathrm{loc}}$ terpartisi eksak atas tanda $\partial_T w \le 0$ (`kalender`) dan $g \le 0$ (`butterfly`); kedua bentuk cocok hingga `4,560e-13` (`A6`).
5. **Validasi Complex-Step pada Gradien Tenor dan Strike Tanpa Pembatalan (`ComplexWorkspace`, `evalSSVITimeDerivComplexStep`, `evalBlackCallStrikeDerivComplexStep`):** Mengangkat $\theta(T + ih)$, $\varphi(\theta)$, dan call Black $c(k + ih, w)$ ke bilangan kompleks praalokasi pada $h = 10^{-30}$ menghilangkan galat pengurangan numerik beda hingga, mengonfirmasi $\partial_T w$ hingga `5,557e-15` (`A3`) dan $-e^{-k}\partial_k c = D(k)$ hingga `3,025e-14` (`A10`).
6. **Asimtotik Penyebut Dupire di Sayap Ekstrem dan Rezim $c_1 < 4$ (`nunchiRowClassify`):** Karena $\beta_\pm = \frac{1}{2}\theta\varphi(1 \pm \rho) = \frac{1}{2}c_1$ untuk sayap dominan, limit penyebut Dupire di $k \to \pm\infty$ adalah $(4 - \beta_\pm^2)/16$; pada grid Lapis A yang memiliki $\max c_1 = 3,5338 < 4$, penyebut sayap selalu positif (`det_wing = 0`) sehingga seluruh kegagalan inversi Dupire terjadi di interior strike.
7. **Klasifikasi Eksak Berbasis Akar Ruang-$u$ vs Pencacahan Langsung (`nunchiRowClassify`, `countIndicesInInterval`):** Daripada mengeksekusi $10^8$ evaluasi per baris, pencarian akar $g(k)$ dan $\partial_\theta w(k)$ pada koordinat terpadatkan $x = \sigma\sinh u$ ($601$ simpul, Brent `1e-15`) mengubah setiap selang negatif $[k_l, k_r]$ menjadi rentang indeks integer $\lceil (5\times 10^7 k_l + 99.999.999)/2 \rceil \le i \le \lfloor (5\times 10^7 k_r + 99.999.999)/2 \rfloor$ dalam waktu $O(1)$ per akar.
8. **Verifikasi Batas Langsung dan Nol Sel Meleset terhadap Brute Force (`nunchiRowClassify`, `nunchiRowBruteforce`):** Evaluasi langsung rumus SSVI pada `±3` indeks di sekitar setiap akar dan lembah dekat-nol ($|g| \le 10^{-9}$) menjaga kebenaran tanda pada batas pembulatan float; audit penuh atas `243.000.000.000` sel menghasilkan `0` baris berselisih dan `0` koreksi batas (`n_boundary_fixed = 0`).
9. **Ketiadaan Arbitrase Kalender Global pada SSVI Ber-$\gamma < 1$ (`nunchiRowClassify`, `nunchiRowBruteforce`):** Karena $\theta'(T) > 0$ dan $0 \le \gamma \le 0,8 < 1$, pertidaksamaan $\partial_\theta(\theta\varphi(\theta)) = (1-\gamma)\varphi(\theta) > 0$ menjamin pembilang Dupire $\partial_T w$ positif ketat di seluruh grid, terbukti `0` sel `kalender` pada `12,15` kuadriliun sel (`H2`).
10. **Dinamika Struktur Waktu Wilayah Butterfly terhadap Eksponen $\gamma$ (`runClassifyStage`):** Nilai $c_2 = \eta^2 \theta^{1-2\gamma}(1 + |\rho|)$ berbalik perilaku di batas kritis $\gamma = 1/2$: untuk $\gamma \in \{0; 0,2; 0,4\}$, $1 - 2\gamma > 0$ membuat seluruh `48.600` permukaan bebas `butterfly`, sedangkan untuk $\gamma = 0,8$, $1 - 2\gamma = -0,6 < 0$ menyebabkan kegagalan Dupire memusat di jatuh tempo pendek dan meluruh monoton terhadap $T$ pada `16.200/16.200` permukaan (`H5`).
11. **Kelonggaran Syarat Kuadratik $c_2 \le 4$ pada Permukaan Berstruktur Waktu (`runClassifyStage`):** Meskipun syarat kecukupan $c_1 < 4 \land c_2 \le 4$ menjamin $v_{\mathrm{loc}} > 0$ tanpa satu pun pelanggaran (`H3 = 0`), sebanyak `21.218.391 / 29.726.834` (`71,38%`) baris ber-$\theta(T)$ dengan $c_2 > 4$ tetap menghasilkan $g(k) > 0$ di seluruh $[-2, 2]$.
12. **Invariansi Cermin $(\rho, k) \mapsto (-\rho, -k)$ untuk Volatilitas Lokal (`runClassifyStage`):** Di bawah refleksi simultan $\rho \to -\rho$ dan $k \to -k$, suku $\rho\varphi k$ dan $(\varphi k + \rho)^2$ invarian secara bit pada kisi strike simetris $k_{N-1-i} = -k_i$, menjadikan jumlah kelas `ok`/`butterfly`/`kalender` tepat sama pada seluruh `56,7` juta pasangan cermin dan `8,1` juta baris $\rho = 0$ (`H9 = 0`).
13. **PDE Dupire Maju dalam Log-Strike dan Syarat Batas Dirichlét (`solveDupirePDE`):** Persamaan parabolik maju $\partial_T c = \frac{1}{2}v_{\mathrm{loc}}(k, T)(\partial_{kk} c - \partial_k c)$ pada domain $k \in [-3, 3]$ dengan kondisi awal pay-off non-halus $(1 - e^k)^+$ serta batas $c(-3, T) = 1 - e^{-3}$ dan $c(3, T) = 0$ menghubungkan volatilitas lokal analitik kembali ke seluruh harga call pasar.
14. **Peredaman Rannacher dan Diskretisasi Crank–Nicolson Tridiagonal (`solveDupirePDE`, `solveTridiagonal`):** Menjalankan `4` setengah langkah mundur Euler (Rannacher 1984) sebelum transisi ke skema trapesium Crank–Nicolson meredam osilasi frekuensi tinggi akibat tikungan payoff ATM di $k = 0$, sementara algoritma Thomas atas `Float64Array` praalokasi menjaga kompleksitas $O(N_k)$ per langkah waktu dan akurasi `A5 = 5,312e-5`.
15. **Degradasi Orde Konvergensi akibat Singularitas Jangka Pendek $v_{\mathrm{loc}} \propto T^{-\gamma}$ (`solveDupirePDE`, `runLayerBPde`):** Meskipun koefisien konstan menghasilkan orde `2,00`, permukaan SSVI dengan $\gamma \ge 0,4$ dan $\eta$ besar memiliki lonjakan tajam $v_{\mathrm{loc}}(k, T) \sim T^{-\gamma}$ saat $T \to 0^+$, menurunkan orde konvergensi kisi waktu seragam menjadi $O(\Delta T^{1-\gamma})$ pada `3/12` permukaan (`0,71` untuk $\gamma = 0,6$; `1,21`–`1,46` untuk $\gamma = 0,4, \eta \ge 1,5$).
16. **Aproksimasi Rasional Cody untuk `erfc` dan Validasi Kuadratur Payoff (`erfcCody`, `blackCallNorm`, `blackCallQuadSimpson`):** Karena runtime ECMAScript tidak menyediakan `Math.erfc`, implementasi tiga cabang aproksimasi rasional Chebyshev Cody (1969) memberikan presisi mesin $\le 10^{-15}$ yang diverifikasi langsung oleh integrasi Simpson `100.000` selang dan paritas put–call hingga `2,942e-14` (`A7`).
17. **Teori Ill-Posedness Diferensiasi Numerik Orde Kedua Dupire (`evalNoiselessDupireFD`, `runLayerCNoise`):** Operator inversi Dupire memerlukan turunan kedua harga terhadap strike ($\Delta_{kk} c \approx (c_+ - 2c_0 + c_-)/h^2$), yang secara linier memperkuat gangguan kuotasi $\varepsilon$ dengan faktor asimtotik $\mathrm{SD}(\Delta_{kk} c) = \sqrt{6}\varepsilon/h^2 \propto h^{-2}$ sementara bias pemotongan meluruh sebagai $O(h^2)$.
18. **Keseimbangan Bias–Varians dan Skala Langkah Optimal $h^* \propto \varepsilon^{1/4}$ (`estimateHStar`):** Di rezim linear di mana $\mathrm{RMSE}^2(h) \approx C_1 h^4 + C_2 \varepsilon^2 h^{-4}$, meminimalkan $\mathrm{RMSE}$ terhadap $h$ menghasilkan langkah optimal teoretis $h^*(\varepsilon) = (C_2/C_1)^{1/8}\varepsilon^{1/4}$ (kemiringan log–log `0,25`), yang teramati maksimum `0,2490` pada titik ATM ber-$\varepsilon$ kecil sebelum dibatasi tepi grid.
19. **Transisi ke Rezim Ledakan Rasio Cauchy dan `fd_invalid` (`runLayerCNoise`):** Ketika simpangan baku gangguan penyebut $\sqrt{6}\varepsilon/h^2$ mendekati atau melampaui nilai sejati $\partial_{kk} c - \partial_k c$, distribusi rasio $v_{\mathrm{FD}} = 2\Delta_T c / \widehat{D}$ memperoleh ekor berat tipe Cauchy dan memicu probabilitas besar $\widehat{D} \le 0$ (`15.100/92.160` replikasi `fd_invalid`), menghancurkan monotonitas `amp(h)` pada $\varepsilon = 10^{-4}$ (`1/96`) dan menjenuhkan $h^*$ di batas atas `0,04`.
20. **Aritmetika Bilangan Bulat Besar `BigInt` di Atas `Number.MAX_SAFE_INTEGER` (`runClassifyStage`, `stringifyBigIntSafeJson`):** Karena $1,215\times 10^{16} > 2^{53} - 1 \approx 9,007\times 10^{15}$, penjumlahan sel total dalam `number` IEEE-754 kehilangan presisi 1–2 satuan (dibuktikan langsung pada selftest); memisahkan penghitungan baris (`number`) dari agregasi atlas/total (`BigInt`) serta penulis JSON khusus menjaga eksaktitas penuh `n_ok + n_butterfly + n_calendar === 12150000000000000n`.
21. **PRNG `SplitMix64` $\to$ `xoshiro256++` Berpasangan `Uint32` Tanpa `BigInt` di Hot-Loop (`Xoshiro256PP`, `mixStreamSeed`):** Memecah aritmetika 64-bit menjadi pasangan `(hi, lo)` 32-bit menggunakan `Math.imul` dan pergeseran tak bertanda `>>> 0` memungkinkan pembuatan aliran paralel independen per `(seed, permukaan, titik, h, ε, aliran)` bebas alokasi heap dan identik lintas mode JIT dan `--jitless`.
22. **Checksum Pohon FNV-1a 64-Bit dan Paritas `node:worker_threads` (`Fnv1a64`, `combineDigestsBE`, `runSurfaceWorkers`):** Membagi `81.000` permukaan dan `2.430` baris brute force secara dinamis lewat `Atomics.add` di `SharedArrayBuffer` lalu mereduksi digest rekaman kanonik (integer desimal + IEEE-754 heksadesimal big-endian) menurut urutan ID menjamin hash identik `70bad68a378f64b2` lintas `1/2/4/8` worker dan `PLB_ORDER` (`A9 = 0`).
23. **Portabilitas Mesin V8 antara TurboFan JIT dan Mode `--jitless` (`checkJitlessInRun`):** Menguji kesamaan bit `grid_checksum_fnv1a` antara eksekusi `--jitless` (interpreter Ignition murni) dan JIT default di dalam full run memverifikasi bahwa optimasi spekulatif V8 tidak mengubah hasil evaluasi fungsi transendental maupun urutan reduksi floating-point pada biner `Node v24.21.0`.
24. **Proksi Zero-Allocation GC dan Penjaga Deterministik `evaluateCriterion` (`measureHotLoopAllocsProxy`, `evaluateCriterion`):** Mengukur peristiwa GC nyata via `PerformanceObserver({ entryTypes: ['gc'] })` dan selisih `heapUsed` pasca-`gc()` selama hot-loop grid mini mencatat `0` peristiwa GC (`loop_allocs = 0`), sementara satu fungsi pemeta `evaluateCriterion` menjamin seluruh status kriteria `K01`–`K14` dan flag `hampa` (`vacuous_flags`) lahir murni dari nilai terukur.

## 10. Kesimpulan, Batasan Model, dan Deviasi

- **Kesimpulan:** Mesin klasifikasi eksak TypeScript `day024e` berhasil mengklasifikasikan `12,15` kuadriliun sel SSVI dengan `0` sel berselisih terhadap brute force `243` miliar sel dalam `770,69 s` (`260,36 MB` RSS, `10/10` jangkar `tercapai`), namun secara jujur menemukan kegagalan syarat (b) dan (d) pada grid terkunci (`H6 = 9/12`, `H7 = 116/288`, `H8 = 115/288`, `H10 = 12/96`, sehingga `K08`, `K09`, `K11`, `K12` berstatus `belum tercapai` dan `main_claim_failed = true`).
- **BATAS MODEL:**
  1. **Domain $c_1 < 4$ pada grid Lapis A:** Parameter grid terkunci menghasilkan $\max c_1 = 3,5338 < 4$, sehingga hipotesis sayap Lee `H4` terpenuhi secara vakuus di grid penuh (`0` baris $c_1 > 4$) dan hanya teruji non-vakuus pada irisan sintetis $c_1 > 4$ di `tests/selftest.test.ts`; akibat yang sama membuat `arb_outside_grid_only_rows = 0`.
  2. **Kisi waktu seragam PDE Dupire:** Skema Crank–Nicolson seragam + `4` setengah langkah Rannacher tidak mengkompensasi singularitas tak-terbatas $v_{\mathrm{loc}} \propto T^{-\gamma}$ dekat $T = 0$ (memerlukan kisi waktu bergradasi $T_n \propto (n/N)^\beta$ untuk memulihkan orde 2 penuh).
  3. **Beda hingga mentah tanpa regularisasi:** Lapis C sengaja menguji inversi Dupire beda pusat mentah tanpa penghalusan/Tikhonov; pada $\varepsilon \in \{10^{-5}, 10^{-4}\}$ dan $k = 0,4$ OTM, noise penyebut melampaui sinyal dan menunjukkan mengapa inversi Dupire mentah di pasar riil wajib diregularisasi.
- **Deviasi dan Errata:**
  1. **Pencarian keunikan (`git grep` pengganti `rg`):** `rg` tidak tersedia di `PATH`, sehingga pencarian memakai `git grep -ilE "dupire|local vol|volatilitas lokal|ssvi|durrleman|gatheral|ill.posed" -- docs projects days`. Ditemukan dua artefak beririsan: (a) notebook `days/day003a_quant_volatilitas-lokal-dupire-ssvi.ipynb` (Python skala kecil tanpa klasifikasi eksak, tanpa brute force 243B, dan tanpa kurva penguatan noise/resolusi optimal); (b) `projects/cpp/day024d_bojagi_svi` (Q09, C++20, irisan SVI mentah statis tanpa struktur waktu $\theta(T)$, tanpa PDE Dupire, dan tanpa ill-posedness beda hingga). Seluruh kode `day024e` ditulis baru dari nol dalam TypeScript.
  2. **Bahasa TypeScript vs tabel `docs/PENGEMBANGAN_200QB.md`:** Tabel awal mencatat Ruby untuk `Q08`, sedangkan sesi ini memakai TypeScript sesuai kartu standar (sah menurut `QNT-07`).
  3. **Errata presisi digit ke-9 pada `SPEC.md` (`z_crit_A`):** `SPEC.md` tetap terkunci (`d3f9c0fa6f9f…`, tidak diubah); teks `SPEC.md` mencantumkan aproksimasi `3,02334143699694`, sedangkan nilai eksak IEEE-754 dari `invNormCdf(1 - 0,01/8)` adalah `3,0233414397391405` (sepakat hingga `8` digit signifikan `3,0233414`, tidak memengaruhi satu pun status karena `A8 = 0,8187`).
  4. **Proksi `loop_allocs`:** Di Node/V8 tidak ada `operator new` global seperti C++; `loop_allocs = 0` diukur secara nyata sebagai proksi lewat jumlah peristiwa GC (`PerformanceObserver('gc')`) dan `heapUsed` pasca-`gc()` (`--expose-gc`), sesuai spesifikasi sesi.
  5. **Kompresi arsip `.csv.gz`:** Menggunakan `node:zlib` `zlib.gzipSync(..., { level: 9 })` dengan 4 byte header `MTIME` dinolkan eksplisit (`00000000`), terverifikasi bit-identik antar-run dan lintas `1/2/4/8` worker.
  6. **Eksekusi latar belakang full run:** Subshell `nohup ... &` pertama terkena `SIGHUP` (`EXIT_CODE = 129`) saat sesi shell perintah berakhir; kedua full run dijalankan sebagai proses latar belakang terkelola dengan `/usr/bin/time -l nice -n 10` dan log tersimpan di `/tmp/day024e_run1.log` serta `/tmp/day024e_run2.log`.

## 11. Referensi dan Jejak Bukti

- **Referensi Teori:** Dupire, B. (1994), *Pricing with a Smile*, Risk; Gatheral, J. (2006), *The Volatility Surface: A Practitioner's Guide*, Wiley; Gatheral, J. & Jacquier, A. (2014), *Arbitrage-Free SVI Volatility Surfaces*, Quantitative Finance; Lee, R. W. (2004), *The Moment Formula for Implied Volatility at Extreme Strikes*, Mathematical Finance; Rannacher, R. (1984), *Finite Element Solution of Diffusion Problems with Irregular Data*, Numerische Mathematik; Cody, W. J. (1969), *Rational Chebyshev Approximations for the Error Function*, Mathematics of Computation; Hadamard, J. (1902), *Sur les problèmes aux dérivées partielles et leur signification physique*.
- **Artefak Lokal:**
  - Proyek (`27` berkas terlacak, `logic_lines_total = 5.033`, `catalog = 71`, `non_catalog = 4.962`): [README proyek](../../projects/typescript/day024e_nunchi_dupire/README.md), [SPEC terkunci](../../projects/typescript/day024e_nunchi_dupire/SPEC.md), `projects/typescript/day024e_nunchi_dupire/{package.json,package-lock.json,tsconfig.json,meta.json,.gitignore,tests/selftest.test.ts,src/*.ts}`.
  - Keluaran terverifikasi: `outputs/day024e/{results.json,dupire_atlas.csv.gz,dupire_rows_sample.csv.gz,bruteforce.csv.gz,pde.csv.gz,noise_amp.csv.gz}`.
