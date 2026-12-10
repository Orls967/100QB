# Penjelasan Proyek Day 021h — Techne (Q14: Ekstraksi Kerapatan Risk-Neutral Breeden–Litzenberger, Amplifikasi Noise, dan Regularisasi Bebas Arbitrase)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day021h` (WITA: `2026-12-10`)
- **Nama Proyek:** Techne (`projects/typescript/day021h_techne_breeden/`)
- **Jenis & Bahasa:** `quant` skala penuh, TypeScript (`ES2022`, `NodeNext`, `strict: true`, Node `v24.21.0`, `0` runtime dependencies)
- **Kode Konsep:** `Q14` — Kerapatan risk-neutral Breeden–Litzenberger, amplifikasi noise, dan regularisasi
- **Ringkasan:** **FAKTA:** Program mengkaji masalah invers diferensiasi harga call ber-noise pada `120` sel grid (`2` model $\times$ `5` $\sigma_\varepsilon$ $\times$ `4` $\Delta K$ $\times$ `3` estimator dengan `R = 32` replikasi CRN `xoshiro256++` berbasis `BigInt`). **HASIL:** Seluruh `14/14` kriteria mencapai status `tercapai` (`0` sebagian, `0` belum tercapai, `0` hampa); `FD_RAW` mengikuti hukum amplifikasi $\sigma_\varepsilon/\Delta K^2$ (`slope_eps = 1.0012`, `slope_dk = -2.0036`), `CONVEX_PROJ` (PAVA) menghilangkan kerapatan negatif secara total (`neg_rate = 0`), dan `TIKHONOV` memangkas galat $L_2$ hingga $33\times$ (`t = 73.69`).

## 2. Masalah dan Tujuan

**Pertanyaan tunggal:** *Seberapa cepat laju kerapatan negatif ($q(K) < 0$) melonjak akibat noise harga opsi $\sigma_\varepsilon$ dan pemadatan jarak strike $\Delta K$ (efek ill-posed $\propto \sigma_\varepsilon/\Delta K^2$), serta seberapa efektif regularisasi Tikhonov dan proyeksi konveks bebas butterfly menekan kerapatan negatif tanpa merusak momen distribusi?*

**BATAS MODEL & ASUMSI:**
1. Kedua model (`LOGNORMAL` $\sigma=0.20$ dan `MIX_LN` $w=0.6, \sigma_1=0.15, \sigma_2=0.35$) dengan $S_0=100, r=0.05, T=1.0$ pada $K \in [35, 220]$ serta noise aditif $\mathcal{N}(0,\sigma_\varepsilon^2)$ adalah asumsi **sintetis**, bukan kalibrasi pasar.
2. PRNG memakai `SplitMix64` → `xoshiro256++` (`BigInt`) dan polar Marsaglia; `Math.random` dilarang.
3. Parameter regularisasi Tikhonov $\gamma_{\text{idx}} = 5000\cdot\sigma_\varepsilon/\Delta K^2$ dikunci deterministik tanpa melihat kebenaran dasar.

## 3. Apa yang Dikerjakan Proyek

Program membangkitkan harga call ber-noise dengan CRN lintas tiga estimator (`FD_RAW`, `TIKHONOV`, `CONVEX_PROJ`), membandingkan rekonstruksi kerapatan risk-neutral terhadap densitas eksak `LOGNORMAL` dan `MIX_LN`, mengukur `neg_rate`, `neg_mass`, `l1_err`, `l2_err`, `total_mass`, dan `forward_err`, serta memverifikasi paritas `node:worker_threads` untuk `1/2/4/8` worker.

## 4. Uraian Kode

- `projects/typescript/day021h_techne_breeden/src/rng.ts`: `SplitMix64`, `Xoshiro256PP` (`BigInt`), dan `deriveSeed`.
- `projects/typescript/day021h_techne_breeden/src/analytic.ts`: `erfcExact` (deret Taylor + pecahan berlanjut), `normCDF`, `bsCall`, `modelCall`, `modelDensity`, `reconstructCallFromDensity`, dan `integrateMoments`.
- `projects/typescript/day021h_techne_breeden/src/estimators.ts`: `createWorkspace` (`Float64Array` pra-alokasi), `fdRaw`, `tikhonovGammaIdx`, `tikhonovSmooth` (faktorisasi pita pentadiagonal $LDL^T$), dan `convexProjPAVA` (algoritma PAVA pada kemiringan diskret).
- `projects/typescript/day021h_techne_breeden/src/metrics.ts`: `computeDensityMetrics`, `meanSdSe`, `pairedT`, dan `olsLogSlope`.
- `projects/typescript/day021h_techne_breeden/src/eval.ts`: `checkVacuous` (`QNT-14`), `evaluateCriterion` (`QNT-11`), dan `summarizeCriteria` (`QNT-12`).
- `projects/typescript/day021h_techne_breeden/src/worker.ts`, `src/grid.ts`, & `src/main.ts`: `runTaskTriplet`, `dispatchWorkers` (`node:worker_threads`), `runPipeline`, dan `--check-parity`.
- `projects/typescript/day021h_techne_breeden/src/io_out.ts`: `computeGridChecksum` (FNV-1a `BigInt`), `countLogicLines`, `countTheoryItems`, dan `writeOutputs`.
- `projects/typescript/day021h_techne_breeden/tests/selftest.test.ts`: tepat satu `test(...)` (`node:test`) menguji PRNG, momen & Simpson, detektor `hampa`, dan paritas worker `1` vs `4`.

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["SPEC.md terkunci"] --> G["40 Triplet (Model x sigma_eps x dK)"]
  G --> W["4 node:worker_threads"]
  W --> R["FD_RAW"]
  W --> T["TIKHONOV (LDL^T)"]
  W --> P["CONVEX_PROJ (PAVA)"]
  R --> E["eval.evaluateCriterion + checkVacuous"]
  T --> E
  P --> E
  E --> O["results.json + grid.csv.gz"]
```

Setiap triplet menghitung `R = 32` replikasi dengan `Xoshiro256PP` terisolasi per `(model, sigma_eps, dK, rep)`, memastikan ketiga estimator mengevaluasi vektor noise $\varepsilon$ yang persis sama.

## 6. Output yang Ditargetkan

1. `outputs/day021h/results.json` lengkap sesuai skema `QNT-09` dan `QNT-17` (`<= 200 KB`, termasuk `node_major_version: 24`).
2. `outputs/day021h/grid.csv.gz` terkompresi `zlib.gzipSync` (`level: 9`, `<= 1 MiB`).
3. Seluruh `14` kriteria (`K01`–`K14`) dievaluasi oleh `evaluateCriterion` dari nilai terukur vs ambang `SPEC.md`.

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| K01 Massa & forward `LOGNORMAL` eksak | `tercapai` | `mass_err=4.00e-15`, `fwd_err=3.27e-13` | `anchors.k01_*` |
| K02 Rekonstruksi call Simpson | `tercapai` | `2.757e-5 <= 5e-3` | `anchors.k02_simpson_max_err` |
| K03 `FD_RAW` bebas noise ($\Delta K=0.5$) | `tercapai` | `5.819e-6 <= 5e-4` | `anchors.k03_noiseless_l2_err` |
| K04 Rasio amplifikasi noise | `tercapai` | `1.0244` $\in [0.90, 1.10]$ | `anchors.k04_amp_ratio` |
| K05 H1: `neg_rate` & `neg_mass` naik | `tercapai` | `t=52.60 >= 2.5758` | `hypotheses.H1_*` |
| K06 H2: Hukum pangkat $\sigma_\varepsilon / \Delta K^2$ | `tercapai` | `eps=1.0012`, `dk=-2.0036` | `hypotheses.H2_*` |
| K07 H3: Trade-off resolusi $\Delta K$ | `tercapai` | `t=91.48 >= 2.5758` | `hypotheses.H3_resolution_t_stat` |
| K08 H4: `CONVEX_PROJ` & `TIKHONOV` | `tercapai` | `proj_zero=true`, `t_ln=73.69`, `t_mix=81.18` | `hypotheses.H4_*` |
| K09 H5: Plasebo $\sigma_\varepsilon=0$ ($O(\Delta K^2)$) | `tercapai` | `neg_rate=0`, `slope=1.9981` | `hypotheses.H5_noiseless_slope_dk` |
| K10 Konservasi momen tanpa NaN/Inf | `tercapai` | `max_mass_err=0.00577 <= 0.03` | `criteria[9]` |
| K11 Peta simetris `LOGNORMAL` vs `MIX_LN` | `tercapai` | `120 == 120` | `criteria[10]` |
| K12 Detektor `hampa` (`QNT-14`) | `tercapai` | `1 == 1` | `tests/selftest.test.ts` |
| K13 Paritas multi-worker `1/2/4/8` | `tercapai` | `checksum=0xdb4cacc100cf1824` | `npm run verify` |
| K14 Kelengkapan skema & standar | `tercapai` | `1 == 1` | `check_project_standard.py` |

## 8. Catatan Evaluasi dan Hal yang Belum Tercapai

**FAKTA:** Tidak ada kriteria yang gagal atau hampa (`14/14 tercapai`, `0` sebagian, `0` belum tercapai, `0` hampa). Seluruh angka di atas berasal langsung dari `outputs/day021h/results.json` dan `outputs/day021h/grid.csv.gz`.

## 9. Landasan Teori (15 Poin Unik)

1. **Identitas Breeden–Litzenberger (1978):** Turunan kedua harga call Eropa terhadap strike menghasilkan kerapatan risk-neutral terdikonto, $q(K) = e^{rT}\frac{\partial^2 C}{\partial K^2}$, yang menjadi dasar ekstraksi kerapatan di `estimators.ts`.
2. **Syarat Bebas Arbitrase Butterfly:** Agar $q(K) \ge 0$, kurva harga call $C(K)$ wajib konveks dan memiliki kemiringan monoton tak-turun dalam $[-e^{-rT}, 0]$; pelanggaran pada $\tilde{C}(K)$ langsung memicu kerapatan negatif.
3. **Model Lognormal & Campuran Lognormal (`MIX_LN`):** `modelDensity` menggabungkan dua distribusi lognormal dengan forward sama $S_0e^{rT}$ untuk memodelkan *volatility smirk* dan ekor tebal secara tertutup.
4. **Rekonstruksi Integral & Momen Risk-Neutral:** Kerapatan eksak memenuhi $\int q(K)\,dK = 1$, $\int K q(K)\,dK = S_0 e^{rT}$, dan $C(K) = e^{-rT}\int_K^\infty (x-K)q(x)\,dx$, diverifikasi oleh kuadratur Simpson `reconstructCallFromDensity` dan `integrateMoments`.
5. **Sifat Ill-Posed Diferensiasi Numerik Orde-2:** Operator diferensiasi $D_2$ memperkuat frekuensi tinggi sebesar $\Delta K^{-2}$, menjadikan pemulihan $q(K)$ dari $\tilde{C}(K)$ masalah invers *ill-posed* Hadamard.
6. **Hukum Amplifikasi Noise ($\sqrt{6} e^{rT} \sigma_\varepsilon / \Delta K^2$):** Untuk noise iid $\mathcal{N}(0,\sigma_\varepsilon^2)$, varians $\frac{\varepsilon_{i+1}-2\varepsilon_i+\varepsilon_{i-1}}{\Delta K^2}$ adalah $\frac{6\sigma_\varepsilon^2}{\Delta K^4}$, terkonfirmasi dengan rasio `1.0244` (`K04`) dan eksponen `1.0012` / `-2.0036` (`K06`).
7. **Paradoks Resolusi Mesh ($\Delta K \to 0$):** Memperkecil $\Delta K$ menurunkan galat pemotongan $O(\Delta K^2)$ saat $\sigma_\varepsilon=0$ (`slope = 1.9981`), tetapi meledakkan galat total $O(\sigma_\varepsilon/\Delta K^2)$ di bawah noise (`K07`, `t = 91.48`).
8. **Regularisasi Tikhonov Orde-2:** Meminimalkan $\|c - \tilde{C}\|_2^2 + \gamma_{\text{idx}}\|D_2 c\|_2^2$ menekan komponen Nyquist melalui sistem pentadiagonal $(I + \gamma_{\text{idx}} D_2^T D_2)c = \tilde{C}$ pada `tikhonovSmooth`.
9. **Faktorisasi Pita Simetris $LDL^T$:** Matriks pentadiagonal simetris positif definit difaktorkan dalam $O(n)$ menggunakan `Float64Array` pra-alokasi tanpa alokasi heap di hot-loop (`TS-06`).
10. **Algoritma Pool Adjacent Violators (PAVA):** Proyeksi isotonik pada kemiringan diskret $s_i = (\tilde{C}_{i+1}-\tilde{C}_i)/\Delta K$ di `convexProjPAVA` menjamin konveksitas $s_i \ge s_{i-1}$ sehingga `neg_rate == 0` secara struktural.
11. **Konservasi Momen di Bawah Regularisasi:** `computeDensityMetrics` memantau massa total dan galat forward agar smoothing tidak merusak kendala probabilitas (`max_mass_err = 0.00577 <= 0.03`).
12. **Fungsi Error Presisi Mesin (`erfcExact`):** Kombinasi deret Taylor ($|x| < 2.5$) dan pecahan berlanjut ($|x| \ge 2.5$) mencegah lantai galat $1.5\times 10^{-7}$ agar tidak teramplifikasi oleh $\Delta K^{-2}$ saat $\Delta K=0.5$.
13. **PRNG `SplitMix64` & `xoshiro256++` Berbasis `BigInt` (`TS-05`):** Aritmetika 64-bit eksak menggunakan `BigInt` dengan masker `0xffffffffffffffffn` menjaga determinisme lintas platform tanpa `Math.random`.
14. **Paralelisme `node:worker_threads` & Hash FNV-1a `BigInt`:** Pembagian triplet statis dan pengurutan berdasarkan `id` sebelum `computeGridChecksum` menghasilkan hash 64-bit identik untuk `1/2/4/8` worker.
15. **Koreksi Bonferroni & Deteksi `hampa` (`QNT-04`, `QNT-14`):** Keluarga $m=5$ hipotesis memakai $z_{\text{crit}} = 2.575829$, sedangkan `checkVacuous` memverifikasi batas `se_floor`, `|t_stat|`, dan `|cohen_d|`.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** Diferensiasi langsung `FD_RAW` mengamplifikasi noise tepat mengikuti $\sigma_\varepsilon/\Delta K^2$, membuat pemadatan $\Delta K$ kontraproduktif di bawah noise. `CONVEX_PROJ` (PAVA) menjamin `neg_rate = 0` secara struktural, sedangkan `TIKHONOV` menekan galat $L_2$ hingga $33\times$ pada kedua model sambil menjaga massa total $\approx 1$.
- **Deviasi yang dicatat:**
  1. Pencarian keunikan (`git grep -ilE "breeden|litzenberger|risk-neutral density" -- docs projects`) menemukan `day005a_quant_sabr` yang hanya memakai Breeden–Litzenberger sebagai pemeriksaan sekunder ekspansi Hagan, berbeda dari fokus penuh Techne pada masalah invers noise $\sigma_\varepsilon/\Delta K^2$ dan regularisasi.
  2. Penamaan dokumen penjelasan mengikuti `UMM-05` & `check_docs.py` (`day021h_quant_techne-breeden.md`), alih-alih `day021h_techne_breeden.md` pada teks prompt.
  3. Ringkasan buku arsip diperbarui di `site/content/summaries.json` + `scripts/build_book_data.py --check` (`docs/RINGKASAN_BUKU.md` tidak ada di repo), dan pemeriksaan standar dijalankan dengan `--kind quant --lang typescript projects/typescript/day021h_techne_breeden`.
  4. `normCDF` menggunakan `erfcExact` (deret Taylor + pecahan berlanjut presisi mesin) setelah pilot dengan hampiran $1.5\times 10^{-7}$ menunjukkan amplifikasi lantai galat pada $\Delta K=0.5$ tanpa noise.

## 11. Referensi dan Jejak Bukti

- Breeden, D. T., & Litzenberger, R. H. (1978). *Prices of State-Contingent Claims Implicit in Option Prices*. Journal of Business, 51(4), 621–651.
- Ait-Sahalia, Y., & Duarte, J. (2003). *Nonparametric Option Pricing under Shape Restrictions*. Journal of Econometrics, 116(1–2), 9–47.
- Tikhonov, A. N., & Arsenin, V. Y. (1977). *Solutions of Ill-Posed Problems*. Winston & Sons.
- Artefak lokal: `projects/typescript/day021h_techne_breeden/SPEC.md` (`sha256: 34d73223e9a96f3dd1d258b37da2881dd9028e0ee02b3111ce9efa205968bdab`), `outputs/day021h/results.json`, `outputs/day021h/grid.csv.gz`.
