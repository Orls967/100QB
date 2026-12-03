# Penjelasan Proyek Day 014g — Deteksi Titik Perubahan Bayesian Online (BOCPD) vs CUSUM dengan Anchor Enumerasi Eksak (Ruby Murni, Quant)

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day014g` (Hari 14, sesi `g`)
- **Tanggal**: 2026-12-03 (WITA)
- **Topik**: Deteksi titik perubahan Bayesian online (BOCPD) vs CUSUM dengan anchor enumerasi eksak
- **Jenis**: `quant`
- **Bahasa**: `ruby` (Ruby 4.0.9, stdlib murni tanpa gem eksternal)
- **Lokasi Proyek**: [`projects/ruby/day014g_bocpd_change_point/`](../../projects/ruby/day014g_bocpd_change_point/README.md)
- **Lokasi Output**: [`outputs/day014g/`](../../outputs/day014g/index.html)
- **Cek Duplikasi Topik**: Pencarian pada `docs/`, `projects/`, dan `docs/ROADMAP.md` mengonfirmasi tidak ada implementasi BOCPD, prior hazard *run-length*, forward-backward Fearnhead, DP *optimal partitioning*, maupun persamaan integral ARL Brook–Evans sebelumnya (`day005i` hanya menyinggung uji break struktural CUSUM untuk GARCH).

Proyek ini mengimplementasikan inferensi titik perubahan Bayesian online (**BOCPD**, Adams & MacKay 2007) beserta algoritma offline **Fearnhead (2006)** dan segmentasi MAP via **Optimal Partitioning DP**, lalu membandingkannya secara adil (*Common Random Numbers*, CRN) terhadap **CUSUM dua sisi** pada $\text{ARL}_0 \in \{100, 500, 2000\}$ yang dikalibrasi menggunakan persamaan integral **Brook–Evans / Nyström**. Seluruh mesin diverifikasi oleh tujuh jangkar eksak (`A1`–`A7`) termasuk enumerasi brute-force atas $2^{T-1}$ konfigurasi.

---

## 2. Masalah dan Tujuan

Pertanyaan utama yang dijawab proyek ini:
1. **Validitas Eksak**: Apakah rekursi BOCPD online, forward-backward offline Fearnhead, dan DP *optimal partitioning* cocok secara matematis (hingga $\le 10^{-12}$) dengan enumerasi brute-force seluruh $2^{T-1}$ partisi, serta apakah persamaan integral Brook–Evans/Nyström cocok dengan simulasi Monte Carlo CUSUM?
2. **Frontier Keterlambatan vs $\text{ARL}_0$**: Pada tingkat alarm palsu ($\text{ARL}_0 \in \{100, 500, 2000\}$) yang disamakan, detektor mana (`cusum`, `bocpd_gaussian`, atau `bocpd_student_t`) yang memiliki keterlambatan deteksi terpendek untuk lompatan rata-rata, lompatan varians, maupun campuran lompatan tak diketahui?
3. **Ketahanan Salah-Spesifikasi**: Seberapa besar inflasi alarm palsu ketika derau menyimpang dari Gaussian iid (Student-$t$ $\nu \in \{3, 5\}$, GARCH(1,1), dan AR(1)), dan apakah likelihood Student-$t$ kokoh meredam inflasi tersebut?

**Batas Model (Model Bounds):** Seluruh deret return dalam proyek ini adalah **data sintetis murni** (tanpa data pasar nyata). Hasil kalibrasi, keterlambatan deteksi, dan inflasi alarm palsu berlaku pada proses stokastik sintetis yang didefinisikan di [`SPEC.md`](../../projects/ruby/day014g_bocpd_change_point/SPEC.md) dan **bukan** merupakan nasihat investasi atau klaim performa pada pasar keuangan nyata.

---

## 3. Apa yang Dikerjakan Proyek

Proyek menjalankan dua alur utama melalui [`bin/run`](../../projects/ruby/day014g_bocpd_change_point/bin/run) dan [`bin/selftest`](../../projects/ruby/day014g_bocpd_change_point/bin/selftest):
1. **Verifikasi Anchor (`A1`–`A7`)**: Menguji akurasi prediktif konjugat NIG vs kuadratur 2D Gauss–Legendre (`A1`), paritas tiga jalur BOCPD–Fearnhead–BruteForce (`A2`), DP vs BruteForce pada 200 aliran acak (`A3`), prior geometrik tanpa data (`A4`), ARL CUSUM Brook–Evans/Nyström vs MC & Siegmund (`A5`), batas $h \to 0$, $h \to 1$, dan deret varians nol (`A6`), serta invariansi pergeseran/penskalaan dan pembalikan waktu (`A7`).
2. **Kalibrasi & Eksperimen Grid Monte Carlo**: Mengkalibrasi ambang CUSUM $h_c$ secara eksak (bisection $\le 10^{-8}$) dan ambang BOCPD $\tau$ via CRN, lalu mengevaluasi 15 sel *in-control* (3 $\text{ARL}_0 \times 5$ derau) dan 90 sel keterlambatan (3 $\text{ARL}_0 \times 6$ lompatan $\times 5$ derau) menggunakan pekerja paralel `Process.fork` + pipa dengan agregasi deterministik terurut indeks sel. Keluaran disimpan ke `results.json`, `grid_results.csv`, 14 berkas SVG, dan galeri `index.html`.

---

## 4. Uraian Kode dan Arsitektur

Seluruh kode berada di [`projects/ruby/day014g_bocpd_change_point/`](../../projects/ruby/day014g_bocpd_change_point/README.md) tanpa gem eksternal:

- [`lib/bocpd_change_point/rng.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/rng.rb): Kelas `Rng` dengan SplitMix64 → xoshiro256++ (bertindak pada bilangan bulat 64-bit bertopeng `MASK64`), `Rng.seed_for` (hash FNV-1a 64-bit), `normal` (Box–Muller), `gamma` (Marsaglia–Tsang), `chi2`, dan `student_t`.
- [`lib/bocpd_change_point/special.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/special.rb): Modul `Special` berisi `log_sum_exp`, `log_add_exp`, `norm_pdf`, `norm_cdf`, `norm_ppf` (aproksimasi rasional Acklam), `student_t_logpdf`, dan `lgamma`.
- [`lib/bocpd_change_point/quad.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/quad.rb): Modul `Quad` berisi `gauss_legendre_unit`, `gauss_legendre`, `integrate_2d`, dan `linear_solve` (eliminasi Gauss dengan *partial pivoting*).
- [`lib/bocpd_change_point/nig.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/nig.rb): Kelas model `NigModel` (`log_marginal`, `log_predictive`, `log_marginal_quad2d`, `scaled`), `NormalKnownVarModel`, `PoissonGammaModel`, `StudentTRobustModel` (IRLS/EM terbobot $\nu_r = 4$), dan `FlatLikelihoodModel`.
- [`lib/bocpd_change_point/hazard.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/hazard.rb): `ConstantHazard` dan `WeibullHazard` (tereduksi ke hazard konstan saat $k = 1$).
- [`lib/bocpd_change_point/bocpd.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/bocpd.rb): `Bocpd.run` (rekursi penuh $O(T^2)$ dan varian dipangkas `r_max`) serta `BocpdStream`.
- [`lib/bocpd_change_point/offline.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/offline.rb): `Offline.fearnhead` (forward-backward eksak) dan `Offline.map_dp` (*optimal partitioning*).
- [`lib/bocpd_change_point/brute.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/brute.rb): `Brute.enumerate` untuk enumerasi seluruh $2^{T-1}$ konfigurasi titik perubahan.
- [`lib/bocpd_change_point/cusum.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/cusum.rb): `CusumDetector` (dua sisi), `OneSidedCusumDetector`, dan `GlrCusumDetector`.
- [`lib/bocpd_change_point/arl.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/arl.rb): `Arl.brook_evans_onesided`, `Arl.brook_evans_twosided`, `Arl.siegmund_onesided`, dan `Arl.calibrate_cusum_threshold`.
- [`lib/bocpd_change_point/detectors.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/detectors.rb): `Detectors::FastBocpdStream` (buffer datar bebas-alokasi dengan penyerapan ekor di $R_{\max} = 45$ dan jendela $r_t < \min(k_{\text{win}}, t)$) serta `Detectors::StreamGenerator` untuk 5 spesifikasi derau dan 6 jenis lompatan.
- [`lib/bocpd_change_point/mc.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/mc.rb), [`grid.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/grid.rb), [`stats.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/stats.rb), [`svg.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/svg.rb), [`jsonout.rb`](../../projects/ruby/day014g_bocpd_change_point/lib/bocpd_change_point/jsonout.rb): Eksekusi paralel `Process.fork` + `IO.pipe`, kalibrasi sparse *running-max*, perhitungan statistik berpasangan CRN, pembuatan 14 SVG + galeri HTML, dan penulisan `results.json`.
- [`test/test_selftest.rb`](../../projects/ruby/day014g_bocpd_change_point/test/test_selftest.rb): Satu berkas tes dengan tepat satu metode `test_selftest` (`Minitest::Test`).

---

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["SPEC.md terkunci"] --> A["Anchor A1-A7 & BruteForce 2^(T-1)"]
  S --> C1["Kalibrasi CUSUM h_c (Brook-Evans Nystrom)"]
  S --> C2["Kalibrasi BOCPD tau (CRN Running-Max)"]
  C1 --> MC["Grid MC 105 sel via Process.fork (8 workers)"]
  C2 --> MC
  MC --> OUT["outputs/day014g/{results.json, grid_results.csv, 14 SVG, index.html}"]
```

1. **Kalibrasi $\text{ARL}_0$**: Untuk setiap target $\text{ARL}_0 \in \{100, 500, 2000\}$, ambang CUSUM $h_c$ dicari melalui biseksi persamaan $\text{ARL}_0^{(2)}(h_c) = \frac{1}{2}\text{ARL}_0^+(h_c)$ dari Nyström 32 titik. Untuk BOCPD, `Mc.calibrate_bocpd_thresholds` merekam pasangan sparse `(t, max_prob)` pada $R_{\text{cal}} = 600$ jalur CRN, lalu mencari $\tau$ dengan biseksi hingga $10^{-10}$.
2. **Evaluasi Grid**: 15 sel *in-control* mengukur $\widehat{\text{ARL}}_0$ dan laju alarm palsu pada horison $T = 200$; 90 sel *delay* menyimulasikan $t_0 = 50$ observasi pra-perubahan lalu mengukur keterlambatan deteksi hingga batas $400$ langkah dengan CRN di antara ketiga detektor.

---

## 6. Output yang Ditargetkan dan Kriteria A Priori

Keberhasilan dinilai menggunakan 14 kriteria a priori (`C01`–`C14`) yang dikunci di [`SPEC.md`](../../projects/ruby/day014g_bocpd_change_point/SPEC.md) (hash SHA-256: `c458a3abcac2f6362dacd529c37e0368d47f88e3ac6caf74b4883ff621df3351`) sebelum eksekusi penuh, menggunakan kosakata seragam `{tercapai, sebagian, belum tercapai, hampa, belum diketahui}`.

---

## 7. Status Pencapaian Berbasis Bukti

**FAKTA & HASIL PERINTAH:**
- `ruby -wc` pada seluruh 20 berkas Ruby: `Syntax OK` tanpa peringatan.
- `rake test` (1 berkas, tepat 1 metode `test_selftest`): **lulus** (`1 runs, 57 assertions, 0 failures, 0 errors, 0 skips` dalam `4.06s`).
- Benchmark 3× (`--small --workers 8`): `43.18s`, `43.35s`, `42.53s` (median **`43.18s`**, MAD **`0.17s`**, checksum identik `0xefec12d93095dfa3`).
- Dua *full run* (`--workers 8`, `r_grid=1000`, `r_sentinel=5000`, `macOS arm64`, Ruby `4.0.9`): Run 1 **`355.39s`**, Run 2 **`351.83s`**, keduanya menghasilkan checksum **`0x7916983bfc0a5613`** dan `diff -rq` menunjukkan seluruh 17 berkas keluaran identik bit-per-bit.
- Validasi XML 14 SVG: seluruh 14 SVG valid XML, ukuran maksimum `9.084` byte ($\le 15\text{ KB}$).

Ringkasan 14 kriteria dari [`outputs/day014g/results.json`](../../outputs/day014g/results.json): **`12 tercapai`, `2 belum tercapai`, `0 sebagian`, `0 hampa`, `0 belum diketahui`**.

| ID | Status | Deskripsi | Terukur | Ambang |
|----|--------|-----------|---------|--------|
| `C01` | `tercapai` | A1 NIG vs 2D Gauss–Legendre & prediktif 1-langkah | `quad=8.75e-10, pred=1.33e-15` | `<=1e-8 & <=1e-12` |
| `C02` | `tercapai` | A2 paritas 3 jalur (BOCPD, Fearnhead, BruteForce $2^{T-1}$) | `ev=7.11e-15, cp=6.38e-16, rl=1.22e-15` | `<=1e-12` |
| `C03` | `tercapai` | A3 DP *optimal partitioning* vs brute-force (200 aliran) | `err=3.55e-15, mis=0` | `<=1e-12 & 0` |
| `C04` | `tercapai` | A4 prior tanpa data = distribusi geometrik eksak | `geom=2.50e-16, mass=2.22e-16` | `<=1e-12` |
| `C05` | `tercapai` | A5 Brook–Evans Nyström & MC (Bonferroni $\alpha=0{,}01$, $m=8$) | `diff=1.50e-11, max|z|=1.811` | `<=1e-8 & <=3.227` |
| `C06` | `tercapai` | A6 batas $h\to 0$, $h\to 1$, & deret varians nol | `h0=0.00e+00, h1=0.00e+00, fin=true` | `<=1e-12 & finite` |
| `C07` | `tercapai` | A7 invariansi geser/skala & pembalikan waktu | `rl=6.80e-16, ev=7.11e-15, rev=3.55e-15` | `<=1e-10 & <=1e-12` |
| `C08` | `belum tercapai` | Kalibrasi $\text{ARL}_0$ (`hc=5.071`, `z_bg=0.67`, `z_bs=4.12`) | `z_bg=0.67, z_bs=4.12` | `|z|<=3.0` |
| `C09` | `tercapai` | Inflasi salah-spesifikasi & peta pemenang + falsifier | `bg_infl=3.05x, bs_infl=1.73x` | dilaporkan & dievaluasi |
| `C10` | `belum tercapai` | Hipotesis terkunci `H1`, `H2`, `H3` & plasebo | `H1=false(t=48.45) H2=true H3=false pl_t=-0.24` | semua benar & `|pl_t|<=2.5` |
| `C11` | `tercapai` | Determinisme worker `1/2/4/8` & dual *full run* | `identical` (`0x7916983bfc0a5613`) | bit-identik |
| `C12` | `tercapai` | Semua metrik *finite* & varians > SE-lantai | `finite=true, var=true` | `true & true` |
| `C13` | `tercapai` | Konsistensi skema, 1 tes, `ruby -wc` bersih, 0 dep baru | `14 svgs, 105 rows` | `12-24 svgs & 105 rows` |
| `C14` | `tercapai` | Dokumen $\ge 25$ butir teori dalam batas model sintetis | `verified` | `>=25 butir & 0 pelanggaran` |

---

## 8. Analisis Bagian yang Belum Tercapai (Fakta vs Hipotesis)

- **FAKTA (`C08`)**: Pada verifikasi independen $R = 5.000$ untuk $\text{ARL}_0 = 500$, `bocpd_gaussian` mencapai $z = 0{,}67$ (lulus), sedangkan `bocpd_student_t` mencapai $z = 4{,}12 > 3{,}0$. **HIPOTESIS**: Sampel kalibrasi $R_{\text{cal}} = 600$ memiliki SE kalibrasi $\approx 20{,}7$ ($\approx 4\%$ dari 500), sehingga kesalahan pengambilan sampel kalibrasi tampak lebih besar saat diuji terhadap SE verifikasi $R = 5.000$ yang lebih kecil ($\approx 7$). Bukti yang diperlukan: menaikkan $R_{\text{cal}} \ge 5.000$ akan mempersempit SE kalibrasi agar $|z| \le 3{,}0$.
- **FAKTA (`C10` — `H1` dan `F1`)**: Pada `mixed_unknown` di $\text{ARL}_0 = 500$ (`gaussian_iid`), CUSUM ($k=0{,}5$) memiliki rata-rata keterlambatan `21.68` (`SE=0.42`) sedangkan `bocpd_gaussian` `124.82` (`SE=2.23`), selisih `+103.13` ($t = 48{,}45$, falsifier `F1` aktif). **HIPOTESIS**: Karena 3 dari 5 komponen `mixed_unknown` adalah lompatan rata-rata (`0.5, 1.0, 2.0`), dan NIG dengan varians tak diketahui harus mengestimasi ulang $(\mu, \sigma^2)$ secara bersama-sama setelah setiap titik perubahan dengan prior $\kappa_0 = 0{,}1$, rasio likelihood prediktifnya jauh lebih konservatif daripada CUSUM yang sudah mengetahui $\mu_0 = 0, \sigma_0 = 1$. Sebaliknya, pada `student_t_nu3` untuk `var_2x` dan `var_4x`, `bocpd_gaussian` menang atas CUSUM (`18.1` vs `27.1` pada $\text{ARL}_0 = 100$; `34.5` vs `63.6` pada $\text{ARL}_0 = 500$).
- **FAKTA (`C10` — `H3` dan `F2`)**: Pada `student_t_nu3` di $\text{ARL}_0 = 500$, `bocpd_gaussian` mengalami inflasi alarm palsu **`3.05x`** (`H2` lulus), sedangkan `bocpd_student_t` menurunkannya menjadi **`1.73x`** (tetap $\ge 1{,}5\times$, sehingga `H3` gagal dan falsifier `F2` tidak aktif... tepatnya kondisi gagal `H3` terjadi). **HIPOTESIS**: Pembobotan IRLS $\nu_r = 4$ meredam *outlier* tunggal, namun saat derau sejati adalah $t_3$ (ekor lebih berat daripada $t_4$), ekor kuadrat masih memicu probabilitas titik perubahan di atas ambang $\tau = 0{,}278$.
- **FAKTA (Plasebo Kontrol Negatif)**: Pembalikan waktu pada aliran `gaussian_iid` menghasilkan $t = -0{,}24$ (`|t| <= 2.5`), nol menurut konstruksi.

---

## 9. Landasan Teori yang Digunakan (26 Butir)

1. **Proses Partisi Produk (*Product Partition Model*)**: Membagi deret $x_{1:T}$ menjadi segmen-segmen independen bersyarat dengan parameter konstan per segmen (`NigModel` di `nig.rb`, `Brute.enumerate` di `brute.rb`).
2. **Prior Konjugat Normal–Inverse-Gamma (NIG)**: $\mu \mid \sigma^2 \sim \mathcal{N}(\mu_0, \sigma^2/\kappa_0)$ dan $\sigma^2 \sim \text{Inv-Gamma}(\alpha_0, \beta_0)$ menghasilkan pembaruan statistik cukup tertutup (`NigModel#update_state` di `nig.rb`).
3. **Evidensi Marjinal NIG Tertutup**: Integrasi analitik atas $(\mu, \sigma^2)$ menghasilkan $\log p(x_{1:n})$ dalam fungsi Gamma (`NigModel#log_marginal` di `nig.rb`).
4. **Distribusi Prediktif Student-$t$**: Prediktif satu-langkah $x_{n+1} \mid x_{1:n}$ mengikuti $t_{2\alpha_n}(\mu_n, \frac{\beta_n(\kappa_n+1)}{\alpha_n\kappa_n})$ (`NigModel#log_predictive` di `nig.rb`, diverifikasi di `A1`).
5. **Model Gaussian Varians Diketahui (Konjugat Normal–Normal)**: Pembaruan presisi aditif $\tau_n^{-2} = \tau_0^{-2} + n/\sigma^2$ (`NormalKnownVarModel` di `nig.rb`).
6. **Model Cacah Poisson–Gamma & Prediktif Binomial Negatif**: Konjugasi $\lambda \sim \text{Gamma}(a_0, b_0)$ untuk data cacah (`PoissonGammaModel` di `nig.rb`).
7. **Likelihood Student-$t$ Kokoh via Campuran Skala (IRLS/EM)**: Bobot $w_t = (\nu_r + 1)/(\nu_r + (x_t - \mu_n)^2/s_n^2)$ meredam pengamatan ekstrem pada `StudentTRobustModel` (`nig.rb`) dan `FastBocpdStream` (`detectors.rb`).
8. **Fungsi Hazard Geometrik (Konstan)**: $H(r) = h = 1/\lambda$ menghasilkan distribusi panjang segmen geometrik $h(1-h)^{r}$ (`ConstantHazard` di `hazard.rb`, diverifikasi di `A4`).
9. **Fungsi Hazard Weibull Diskret Bergantung *Run-Length***: $H(r) = 1 - \exp(-((r+1)/\lambda_w)^k + (r/\lambda_w)^k)$ yang tereduksi ke hazard konstan saat $k=1$ (`WeibullHazard` di `hazard.rb`).
10. **Rekursi BOCPD Online (Adams & MacKay 2007)**: Pembaruan probabilitas bersama $P(r_t, x_{1:t})$ melalui cabang pertumbuhan $r_t = r_{t-1}+1$ dan cabang titik perubahan $r_t = 0$ (`Bocpd.run` di `bocpd.rb`).
11. **Pemangkasan *Run-Length* dengan Penyerapan Ekor**: Memangkas state pada $R_{\max} = 45$ sambil menyerap massa probabilitas $r \ge R_{\max}$ ke bin ekor untuk menjaga kompleksitas $O(R_{\max})$ per langkah (`FastBocpdStream` di `detectors.rb`).
12. **Algoritma Forward-Backward Offline (Fearnhead 2006)**: Rekursi mundur $Q(t)$ dan maju $F(s)$ untuk posterior marjinal $P(c_t = 1 \mid x_{1:T})$ dalam $O(T^2)$ (`Offline.fearnhead` di `offline.rb`, diverifikasi di `A2`).
13. **Pemrograman Dinamis *Optimal Partitioning* (Jackson et al. 2005)**: Pencarian segmentasi MAP global $\arg\max \sum_j [\log p(x_{s_j:e_j}) + \text{prior}]$ (`Offline.map_dp` di `offline.rb`, diverifikasi di `A3`).
14. **Enumerasi Brute-Force $2^{T-1}$ Konfigurasi**: Penjumlahan eksplisit seluruh partisi biner pada batas $1 \dots T-1$ sebagai jangkar kebenaran dasar (`Brute.enumerate` di `brute.rb`).
15. **Aritmetika Log-Sum-Exp Stabil**: Menghindari *underflow* saat menjumlahkan probabilitas pada skala log (`Special.log_sum_exp` di `special.rb`).
16. **Kuadratur Gauss–Legendre 1D & 2D**: Penentuan simpul dan bobot lewat akar polinomial Legendre $P_n(x)$ dengan Newton–Raphson untuk integrasi numerik independen NIG (`Quad.gauss_legendre` di `quad.rb`, diverifikasi di `A1`).
17. **Bagan Kendali CUSUM Dua Sisi (Page 1954)**: Statistik $S_t^+ = \max(0, S_{t-1}^+ + x_t - k)$ dan $S_t^- = \max(0, S_{t-1}^- - x_t - k)$ (`CusumDetector` di `cusum.rb`).
18. **GLR-CUSUM untuk Ukuran Lompatan Tak Diketahui**: Maksimum rasio likelihood tergeneralisasi pada jendela geser $W$ (`GlrCusumDetector` di `cusum.rb`).
19. **Persamaan Integral Brook–Evans (1972) untuk ARL**: Persamaan Fredholm jenis kedua $L(s) = 1 + L(0)\Phi(k-s-\delta) + \int_0^{h_c} L(y)\phi(y-s+k-\delta)\,dy$ (`Arl.brook_evans_onesided` di `arl.rb`).
20. **Metode Nyström & Eliminasi Gauss**: Diskretisasi persamaan integral Brook–Evans menjadi sistem linear $(N+1)\times(N+1)$ (`Quad.linear_solve` di `quad.rb`, konvergensi $\le 10^{-8}$ di `A5`).
21. **Aproksimasi Gerak Brown Terkoreksi Siegmund (1985)**: Koreksi batas *overshoot* $\rho \approx 1{,}166$ pada `Arl.siegmund_onesided` (`arl.rb`), galatnya dilaporkan terhadap Nyström pada `A5`.
22. **Invariansi Geser–Skala pada Model NIG**: Penskalaan $\mu'_0 = a\mu_0 + b$ dan $\beta'_0 = a^2\beta_0$ menjaga posterior $P(r_t \mid x_{1:t})$ tetap invarian (`NigModel#scaled` di `nig.rb`, diverifikasi di `A7`).
23. **Simetri Pembalikan Waktu pada Aliran iid**: Ketidakpekaan evidensi NIG terhadap urutan waktu pada data iid sebagai kontrol negatif plasebo (`Mc.eval_placebo_reversal` di `mc.rb` dan `A7`).
24. **Koreksi Multiplisitas Bonferroni**: Ambang $z_{\text{crit}} = \Phi^{-1}(1 - 0{,}01/(2m)) = 3{,}2272$ untuk $m = 8$ uji ARL MC (`Special.norm_ppf` di `special.rb`, `JsonOut.run_anchors` di `jsonout.rb`).
25. **Common Random Numbers (CRN) & Kontrol Varians**: Menggunakan *seed* FNV-1a identik per replika di antara `cusum`, `bocpd_gaussian`, dan `bocpd_student_t` untuk mempersempit SE selisih berpasangan (`Mc.eval_delay_cell` di `mc.rb`).
26. **PRNG Deterministik SplitMix64 → xoshiro256++ & Paralelisme `Process.fork`**: Generasi bilangan acak 64-bit independen platform serta agregasi pekerja terurut indeks (`Rng` di `rng.rb`, `Mc.parallel_map` di `mc.rb`).

---

## 10. Kesimpulan dan Batasan

Proyek `day014g` berhasil membuktikan paritas matematis antara BOCPD online, Fearnhead offline, DP *optimal partitioning*, dan enumerasi brute-force $2^{T-1}$ hingga galat $\le 10^{-14}$, serta konvergensi Brook–Evans/Nyström hingga $1{,}50\times 10^{-11}$ yang cocok dengan Monte Carlo dalam batas Bonferroni. Pada frontier keterlambatan-vs-$\text{ARL}_0$ di data sintetis, CUSUM ($k=0{,}5$) mendominasi lompatan rata-rata dan `mixed_unknown` (sehingga `H1` ditolak dengan jujur), sedangkan BOCPD-Gaussian unggul pada lompatan varians berekor berat $t_3$ namun mengalami inflasi alarm palsu $3{,}05\times$ (`H2` diterima), yang berhasil ditekan oleh BOCPD-Student-$t$ ke $1{,}73\times$ (meskipun belum di bawah $1{,}5\times$ sehingga `H3` ditolak). Pekerjaan lanjutan yang wajar adalah menaikkan $R_{\text{cal}}$ kalibrasi BOCPD dan menguji $\nu_r$ adaptif.

---

## 11. Referensi dan Jejak Bukti

- **Referensi Teori**: Adams & MacKay (2007) *Bayesian Online Changepoint Detection*; Fearnhead (2006) *Exact and Efficient Bayesian Inference for Multiple Changepoint Problems*; Brook & Evans (1972) *An Approach to the Probability Distribution of CUSUM Run Length*; Siegmund (1985) *Sequential Analysis*; Jackson et al. (2005) *An Algorithm for Optimal Partitioning of Data on an Interval*.
- **Artefak Lokal**:
  - [`projects/ruby/day014g_bocpd_change_point/SPEC.md`](../../projects/ruby/day014g_bocpd_change_point/SPEC.md)
  - [`projects/ruby/day014g_bocpd_change_point/test/test_selftest.rb`](../../projects/ruby/day014g_bocpd_change_point/test/test_selftest.rb)
  - [`outputs/day014g/results.json`](../../outputs/day014g/results.json)
  - [`outputs/day014g/grid_results.csv`](../../outputs/day014g/grid_results.csv)
  - [`outputs/day014g/index.html`](../../outputs/day014g/index.html)
