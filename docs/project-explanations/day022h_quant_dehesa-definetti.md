# Dehesa (`day022h`, Q38): Penghalang Dividen Optimal de Finetti pada Proses Cramér–Lundberg

## 1. Identitas Proyek dan Ringkasan Eksekutif

- **Kode sesi & proyek:** `day022h` — **Dehesa** (`projects/typescript/day022h_dehesa_definetti`), konsep **Q38**, jenis **quant** skala penuh.
- **Bahasa & lingkungan:** TypeScript (`Node v24.21.0`, `"strict": true`, `"target": "ES2022"`, `"module": "NodeNext"`, `0` dependensi runtime, arsitektur `arm64`).
- **Kunci spesifikasi (`SPEC.md`):** `spec_sha256 = e46e13cd02c4fa2587d56d11492c6b8baabb37291ac06efcd9c8b9352691ad04`, `seed = 2026121138`, `data_source = "synthetic"`.
- **Skala eksperimen:** `720` set parameter, `922.320` evaluasi permukaan nilai deterministik (`61` penghalang $\times$ `21` surplus awal per set, masing-masing lewat bentuk tertutup dan solusi ODE RK4 independen), `R = 400` lintasan MC per set, serta `R = 20.000` lintasan CRN pada `REF = (lambda=1, beta=1, theta=0.2, delta=0.05)`.
- **Ringkasan hasil (`outputs/day022h/results.json`):** `13/14` kriteria `tercapai`, `1/14` `belum tercapai` (`K08`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Seluruh syarat gagal (a)–(d) bernilai `false`.

## 2. Masalah dan Pertanyaan Tunggal

Dalam teori risiko aktuaria sintetik, perusahaan asuransi mengumpulkan premi tetap $c$ dan membayar klaim Poisson dengan ukuran eksponensial sambil membagikan dividen terdiskonto laju $\delta$ setiap kali surplus mencapai penghalang $b$. Pertanyaan tunggal yang dijawab:

> *Pada surplus asuransi dengan premi tetap $c$ per satuan waktu, klaim Poisson ($\lambda$) bernilai eksponensial (rata-rata $1/\beta$), dan dividen terdiskonto laju $\delta$ hingga kebangkrutan, apakah strategi penghalang $b^*$ yang memenuhi smooth-fit $V''(b^*) = 0$ benar-benar memaksimumkan nilai dividen atas seluruh penghalang, kapan $b^*$ runtuh ke sudut $0$, dan apakah bentuk tertutupnya cocok dengan solusi ODE independen dan simulasi Monte Carlo?*

## 3. Arsitektur Kode dan Fungsi Utama

Seluruh logika produksi berada di `projects/typescript/day022h_dehesa_definetti/src/` (`logic_lines_total = 1.301`, `catalog = 52`, `non_catalog = 1.249`):

- `src/rng.ts`: `Xoshiro256PP` (`SplitMix64` $\to$ `xoshiro256++` berbasis pasangan `Uint32` + `Math.imul`), `invNormCDF`, `FNV1a64`, `formatFixed`.
- `src/params.ts`: `buildAllParamSets` (`720` set), `buildMiniParamSets`, `makeSetID`.
- `src/roots.ts`: `solveRoots` untuk akar karakteristik Lundberg $r_1 > 0 > r_2$, koefisien $k_1, k_2$, rasio $q$, penghalang optimal $b^*$, dan identitas Vieta.
- `src/value.ts`: `evalClosedValue` (formulasi eksponensial terskala bebas overflow), `evalClosedDeriv1`, `evalClosedDeriv2`, `maxBCResidual`, `ideResidualSimpson`.
- `src/ode.ts`: `solveODESurface` (integrasi RK4 langkah tetap $h = 10^{-3} s$ dari $x=0$ lalu penskalaan ke $V'(b) = 1$).
- `src/montecarlo.ts`: `truncationHorizon`, `simulatePath`, `runMCSet`.
- `src/grid.ts`, `src/worker.ts`, `src/evaluate.ts`, `src/output.ts`, `src/main.ts`, `tests/selftest.test.ts`.

## 4. Hasil Jangkar `A1`–`A10` dan Hipotesis `H1`–`H10`

- **Jangkar (`10/10` `tercapai`):** `A1 = 0`, `A2 = 6,661e-16`, `A3 = 3,486e-13`, `A4 = 1,102e-10`, `A5 = 2,298e-14`, `A6 = 0`, `A7 = 8,105e-9`, `A8 max|z| = 1,291 <= 2,7344`, `A9 = 9,999999999868e-7 <= 1e-6`, `A10 = 0`.
- **Hipotesis (`9/10` `tercapai`, `1` `belum tercapai`):** `H1 = 0` pelanggaran; `H2 max_resid = 1,259e-16` (`0` pelanggaran); `H3` (`237` set sudut, `0` pelanggaran); `H4 = 1,0` (`72/72`); `H5 = 0,7667` (`69/90`, `belum tercapai`); `H6 = 0` pelanggaran; `H7 = 0,9855` (`476/483 >= 0,98`); `H8` pada `REF` ($V_{\text{opt}} = 2,2559$, $V_{b^*/2} = 2,2213$, $V_{2b^*} = 2,1294$, $t_1 = 2,954$, $t_2 = 10,477 \ge 2,8070$); `H9 = 0` pelanggaran; `H10 max_rel_err = 0`.

## 5. Tabel `b*` & `V(0; b*)` (`λ = 1, β = 1`) serta Analisis Unik

- **Contoh nilai pada $\lambda = 1, \beta = 1$:**
  - $\theta = 0,2$ ($c = 1,2$), $\delta = 0,02 / 0,05 / 0,10 / 0,20$: $b^* = 6,3093 / 1,7398 / 0 / 0$, $V(0; b^*) = 1,7583 / 1,2213 / 1,0909 / 1,0000$.
  - $\delta = 0,05$, $\theta = 0,05 / 0,2 / 0,5 / 1 / 2 / 4$: $b^* = 0 / 1,7398 / 5,1351 / 7,0047 / 7,8171 / 8,2165$.
  - $\delta = 0,02$, $\theta = 1 / 2 / 4$: $b^* = 10,9250 / 10,7378 / 10,5906$ (menurun saat $\theta$ sangat besar!).
- **Set sudut & keuntungan menunda dividen:** `237/720` set runtuh ke sudut `b* = 0`; rata-rata keuntungan menunda dividen $V(0; b^*) - c/(\lambda+\delta)$ di `720` set adalah `18,5376` (maksimum `1246,8869`).

## 6. Pemisahan FAKTA, ASUMSI, HASIL, dan BATAS MODEL

- **FAKTA:** Pada proses Cramér–Lundberg dengan klaim eksponensial, fungsi nilai strategi penghalang memenuhi persamaan integro-diferensial linier dan ODE orde dua dengan dua akar karakteristik berlawanan tanda.
- **ASUMSI:** Intensitas klaim tetap $\lambda$, ukuran klaim eksponensial i.i.d., laju diskonto konstan $\delta$, dan horizon pemotongan MC $T$ adalah asumsi model sintetis.
- **HASIL:** Smooth-fit $V''(b^*) = 0$ secara eksak menghasilkan penghalang maksimum global saat $q > 1$; ketika $\theta$ menjadi sangat besar pada $\delta$ kecil, pemulihan surplus begitu cepat sehingga penghalang optimal $b^*$ justru sedikit menurun terhadap $\theta$.
- **BATAS MODEL:** Evaluasi `grid.csv.gz` hanya menguji grid diskret `61` penghalang, meskipun verifikasi analitik $V''(b; b)$ memastikan keunikan titik stasioner.

## 7. Ringkasan Status `K01`–`K14`

| Kriteria | Status | Nilai Terukur | Ambang |
|---|---|---|---|
| `K01` | `tercapai` | `sets=720`, `surface_points=922320` | `720` set & `922.320` titik |
| `K02` | `tercapai` | `A1=0`, `A2=6,66e-16`, `A3=3,49e-13` | `A1<=1e-12, A2<=1e-12, A3<=1e-9` |
| `K03` | `tercapai` | `A4=1,10e-10`, `A5=2,30e-14` | `A4<=1e-7, A5<=1e-8` |
| `K04` | `tercapai` | `A6=0`, `A7=8,11e-9` | `A6<=1e-12, A7<=1e-6` |
| `K05` | `tercapai` | `A8=1,291`, `A9=9,999999999868e-7`, `A10=0` | `A8<=2,7344, A9<=1e-6, A10==0` |
| `K06` | `tercapai` | `H1=0` pelanggaran | `0` pelanggaran |
| `K07` | `tercapai` | `H2_viol=0`, `H3_viol=0` | `0` pelanggaran |
| `K08` | `belum tercapai` | `H4=1,0`, `H5=0,7667` | `1,0` dan `1,0` |
| `K09` | `tercapai` | `H6_viol=0`, `H9_viol=0` | `0` pelanggaran |
| `K10` | `tercapai` | `H7=0,9855`, `H8=tercapai` | `H7>=0,98 & H8 pass` |
| `K11` | `tercapai` | `H10_max_err=0`, `A10=0` | `H10<=1e-9 & CRN==0` |
| `K12` | `tercapai` | `main_claim_failed=false`, `corner_sets=237` | `720` set & 0 syarat gagal |
| `K13` | `tercapai` | `detector_3_probes=true`, `vacuous_flags=[]` | `3` probe lulus |
| `K14` | `tercapai` | Paritas `e89194165d5857ff`, checksum `42cd668aa4bbcb92` | Paritas & `spec_sha256` cocok |

## 8. Deviasi, Pencarian Keunikan, & Keputusan Arsip

- **Deviasi 1 (`meta.json`):** Prompt menyebut `session: "f"` pada baris contoh `meta.json` untuk sesi `day022h`; diperbaiki menjadi `"session": "h"` agar konsisten dengan `nomor_hari_sesi: day022h`.
- **Errata `F-04` (`A9` & `H5`):**
  - *Perbaikan artefak numerik `A9` (`src/montecarlo.ts:5`):* Rumus $T = \ln(c/(\delta \cdot 10^{-6}))/\delta$ tepat di batas kesamaan menghasilkan sisa `1,0000000000000025e-6` (`+12 ULP` di atas `1e-6`) pada `358/720` set akibat pembulatan `float64`. Ditambahkan margin aman ke atas `T * (1 + 1e-12)` tanpa mengubah ambang `SPEC.md`, sehingga `A9 = 9,999999999868e-7 <= 1e-6` dan `K05` `tercapai` (`13/14 tercapai`, `grid_checksum_fnv1a` tetap `42cd668aa4bbcb92`).
  - *Verifikasi independen `H5` (bukan bug):* Pemeriksaan eksak rumus $q = \frac{(r_2+\beta)r_2^2}{(r_1+\beta)r_1^2}$ dan $b^* = \ln(q)/(r_1-r_2)$ membuktikan bahwa seluruh `21/90` kelompok pelanggar tepat bersesuaian dengan $\delta/\lambda \le 0,025$ (mis. $\lambda=1,\beta=1,\delta=0,02$: $b^*(\theta=1)=10,9250 > b^*(2)=10,7378 > b^*(4)=10,5906$, lalu naik kembali saat $\theta \ge 10$). Ini adalah sifat matematis asli model de Finetti; `H5`/`K08` tetap jujur `belum tercapai`.
- **Keputusan `value_surface.csv.gz`:** Ukuran `8.019.906` byte (`<= 8 MiB`), FNV-1a `01bea919d811825c`, sehingga ikut dilacak di Git bersama `grid.csv.gz` dan `results.json`.
- **Pencarian keunikan:** `day003f` (probabilitas ruin) dan `day021j` (opsi barrier Black–Scholes Q01) tidak membahas penghalang dividen optimal de Finetti (Q38).

## 9. Landasan Teori & Pemetaan Fungsi (`20` Butir Unik)

1. **Persamaan karakteristik Lundberg (`solveRoots`):** Akar $r_1 > 0 > r_2$ diperoleh dari $c r^2 + (c\beta - \lambda - \delta)r - \beta\delta = 0$ memakai formula kuadratik bebas pembatalan numerik untuk menjaga ketelitian identitas Vieta.
2. **Identitas koefisien kompensasi klaim (`solveRoots`):** Setiap akar memenuhi $k_i(r_i + \beta) = -\beta\lambda < 0$ dengan $k_i = c r_i - (\lambda+\delta)$, sehingga $- \beta < r_2 < 0 < r_1$ selalu berlaku.
3. **Syarat batas refleksi dan serap (`maxBCResidual`):** Di penghalang $b$, turunan pertama memenuhi $V'(b; b) = 1$, sedangkan di $x = 0$ kondisi integro-diferensial mereduksi ke $c V'(0) = (\lambda+\delta)V(0)$.
4. **Formulasi eksponensial terskala bebas overflow (`evalClosedValue`):** Penulisan $V(x;b) = [e^{r_1(x-b)} - (k_1/k_2)e^{r_2 x - r_1 b}] / [r_1 - (k_1/k_2)r_2 e^{(r_2-r_1)b}]$ membuat seluruh argumen eksponensial tak positif untuk $0 \le x \le b$.
5. **Kondisi smooth-fit de Finetti (`evalClosedDeriv2`, `solveRoots`):** Syarat $V''(b^*; b^*) = 0$ menghasilkan rasio kritis $q = k_1 r_2^2 / (k_2 r_1^2)$ dan penghalang optimal $b^* = \ln(q)/(r_1 - r_2)$ bila $q > 1$.
6. **Keruntuhan ke sudut optimal (`solveRoots`):** Apabila $q \le 1$, fungsi $V''(b; b)$ tetap positif untuk seluruh $b > 0$, sehingga nilai maksimum tercapai di sudut $b^* = 0$ dengan $V(0; 0) = c/(\lambda+\delta)$.
7. **Keunikan perubahan tanda $V''(b; b)$ (`processParamSet`):** Karena $r_1 > r_2$ dan $k_1/k_2 > 0$, fungsi $b \mapsto V''(b; b)$ berubah tanda tepat satu kali dari negatif ke positif saat melewati $b^*$.
8. **Linearitas di atas penghalang (`evalClosedValue`):** Untuk modal awal $x > b$, kelebihan $x - b$ langsung dibagikan sebagai dividen seketika sehingga $V(x; b) = x - b + V(b; b)$.
9. **Keuntungan menunda dividen (`evaluateAll`):** Untuk seluruh $b^* > 0$, penahanan modal hingga $b^*$ menaikkan nilai harapan dividen di atas strategi bayar-semua $V(x; 0) = x + c/(\lambda+\delta)$ karena mengurangi peluang kebangkrutan dini.
10. **Non-monotonitas $b^*$ terhadap muatan premi $\theta$ (`solveRoots`, `evaluateAll`):** Ketika $\delta$ kecil dan $\theta$ sangat besar, laju pemulihan surplus $c$ mendominasi klaim sehingga ukuran penyangga optimal $b^*$ mencapai puncak lalu sedikit menurun agar modal tidak tertahan terkena diskonto $\delta$.
11. **Monotonitas $b^*$ terhadap laju diskonto $\delta$ (`evaluateAll`):** Kenaikan $\delta$ menaikkan biaya peluang menahan cadangan di dalam perusahaan, sehingga penghalang optimal $b^*$ selalu tak naik terhadap $\delta$.
12. **Invarian skala satuan moneter (`processParamSet`):** Penskalaan $\beta \to \beta/\kappa$ dan $c \to \kappa c$ menjaga $\theta$ dan rasio $q$ tetap, serta menskalakan $b^*$ dan $V(x; b)$ tepat sebesar faktor $\kappa$.
13. **Reduksi ke persamaan diferensial orde dua (`solveODESurface`):** Mengdiferensiasikan persamaan integro-diferensial Cramér–Lundberg dengan kernel eksponensial mengeliminasi suku integral dan menghasilkan ODE $c V'' + (c\beta - \lambda - \delta)V' - \beta\delta V = 0$.
14. **Penskalaan tembakan RK4 (`solveODESurface`):** Karena ODE bersifat linier homogen, integrasi dari $V(0)=1, V'(0)=(\lambda+\delta)/c$ cukup dilakukan satu kali per set lalu diskalakan dengan $1/V'_{\text{raw}}(b_j)$ untuk seluruh 61 penghalang.
15. **Verifikasi kuadratur Simpson integro-diferensial (`ideResidualSimpson`):** Evaluasi langsung $c V'(x) - (\lambda+\delta)V(x) + \lambda \int_0^x V(x-y)\beta e^{-\beta y}\,dy$ menguji bentuk tertutup tanpa melalui reduksi ODE.
16. **Limit deterministik $\lambda \to 0$ (`runAnchors`):** Saat intensitas klaim menuju nol, risiko kebangkrutan hilang dan nilai dividen konvergen ke anuitas kontinu terdiskonto $(c/\delta)e^{-\delta(b-x)/c}$ untuk $x \le b$.
17. **Batas nilai di $x = 0$ (`processParamSet`):** Nilai awal optimal $V(0; b^*)$ selalu terjepit di antara nilai sudut $c/(\lambda+\delta)$ dan batas atas bebas-kebangkrutan $c/\delta$.
18. **Simulasi antar-klaim eksak (`simulatePath`):** Di antara dua waktu kedatangan Poisson, surplus bergerak linier dengan kemiringan $c$, memungut dividen kontinu $[t+t_{\text{hit}}, t_{\text{next}}]$ saat menyentuh $b$ tanpa galat diskretisasi waktu.
19. **Batas galat pemotongan horizon Monte Carlo (`truncationHorizon`):** Memilih $T = \ln(c/(\delta \cdot 10^{-6}))/\delta$ membatasi sisa dividen terdiskonto setelah waktu $T$ oleh anuitas ekor $c e^{-\delta T}/\delta \approx 10^{-6}$.
20. **Common Random Numbers untuk pembandingan penghalang (`evaluateAll`):** Memakai aliran `Xoshiro256PP.fromCell` identik untuk $\{b^*/2, b^*, 2b^*\}$ pada set `REF` menghilangkan varians antar-lintasan sehingga selisih berpasangan memiliki uji-t berdaya tinggi.

## 10. Kesimpulan

Studi kuantitatif **Dehesa (`day022h`)** membuktikan bahwa strategi penghalang smooth-fit $b^*$ memaksimumkan nilai dividen terdiskonto atas seluruh `720` set parameter dan `922.320` titik permukaan nilai, runtuh ke sudut $b^* = 0$ tepat ketika $q \le 1$ (`237` set), serta sepakat secara numerik dengan integrator ODE RK4 independen hingga `2,298e-14` dan simulasi Monte Carlo (`98,55%` set serta uji CRN `REF`). Temuan non-monoton pada `H5` (`0,7667`) memperlihatkan bahwa pada tingkat diskonto rendah dan muatan premi sangat tinggi, $b^*$ justru sedikit turun karena pemulihan surplus yang sangat cepat.

## 11. Jejak Bukti

- **Kode sumber:** `projects/typescript/day022h_dehesa_definetti/` (`package.json`, `package-lock.json`, `tsconfig.json`, `SPEC.md`, `meta.json`, `README.md`, `src/*.ts`, `tests/selftest.test.ts`).
- **Keluaran biner:** `outputs/day022h/results.json` (`9,7 KB`), `outputs/day022h/grid.csv.gz` (`41 KB`, SHA-256 `a101508e68be01aabbe82da2291eb73f09550297c00eb7702f8c47015c6aa9a3`), `outputs/day022h/value_surface.csv.gz` (`8.019.906` byte, SHA-256 `454feed5f2473adc140c1e0f9682f3ef53a434c6bbd19ae291ac29564222792f`, FNV-1a `01bea919d811825c`).
- **Verifikasi:** `tsc --noEmit` (bersih), `npm test` (`100,8 ms`), `--check-parity` (`e89194165d5857ff`), dua full run identik (`42cd668aa4bbcb92`, `3,845 s`, RSS `223,47 MB`).
