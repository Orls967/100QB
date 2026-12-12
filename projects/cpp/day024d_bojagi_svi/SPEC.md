# SPEC — `day024d` Bojagi (Q09: Atlas Butterfly SVI 243 Miliar Sel, Syarat Gatheral–Jacquier SSVI, Kalender, dan Kalibrasi Quasi-Eksplisit Bebas Arbitrase Statis)

- **Versi standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Konsep:** Q09 — Kalibrasi SVI bebas arbitrase statis (*Bojagi*, kain bungkus tambal Korea: setiap potongan irisan SVI harus utuh bebas arbitrase butterfly dan setiap jahitan antar jatuh tempo harus bebas arbitrase kalender).
- **Bahasa & alat:** C++20 (hanya pustaka standar C++ dan `std::thread`/`pthread`/`-lm`, flag tepat `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off -Iinclude`, tanpa pustaka eksternal, `-march=native`, `-ffast-math`, `-Ofast`, atau OpenMP).
- **Data & seed:** `data_source: "synthetic"`, tanpa jaringan, seed tetap `2026121309` (`uint64_t`).
- **PRNG (CPP-05):** `SplitMix64` menginisialisasi `xoshiro256++` per aliran; seragam 53-bit terbuka `(0, 1)` via `((next() >> 11) + 0.5) * 2^-53`; normal standar via metode polar Marsaglia buatan sendiri (`norm_pair`); dilarang distribusi `<random>`, `std::random_device`, dan `std::fma`. Ekspresi `a*b + c` pada titik ambang/hash melewati `mul_no_fma` dengan fungsi perkalian terpisah `[[gnu::noinline]]`.
- **Kompresi arsip:** Arsip `.csv.gz` ditulis langsung melalui pipa `gzip -n -9` sistem (header `mtime = 0`, tanpa nama berkas asli, bit-identik lintas run).

## 1. Lapis A: Atlas Fungsi Durrleman Irisan SVI Mentah (`243.000.000.000` Sel)

### Rumus SVI Mentah dan Fungsi Durrleman

Untuk irisan SVI mentah (Gatheral 2004) dengan log-moneyness $k$, pusat $m$, kelengkungan $\sigma > 0$, kemiringan $b > 0$, korelasi $|\rho| < 1$, dan varians total minimum $w_{\min} > 0$:

$$x = k - m, \qquad s = \sqrt{x^2 + \sigma^2}, \qquad a = w_{\min} - b\sigma\sqrt{1 - \rho^2}$$
$$w(k) = a + b(\rho x + s), \qquad w'(k) = b\!\left(\rho + \frac{x}{s}\right), \qquad w''(k) = \frac{b\sigma^2}{s^3}$$

Minimum global varians total tercapai pada $w'(k^*) = 0 \iff x^* = -\rho\sigma / \sqrt{1 - \rho^2}$, $k^* = m - \rho\sigma / \sqrt{1 - \rho^2}$, dengan $s^* = \sigma / \sqrt{1 - \rho^2}$ sehingga:
$$w(k^*) = a + b\!\left(\frac{-\rho^2\sigma + \sigma}{\sqrt{1 - \rho^2}}\right) = a + b\sigma\sqrt{1 - \rho^2} = w_{\min} > 0$$
Maka $w(k) \ge w_{\min} > 0$ untuk seluruh $k \in \mathbb{R}$ menurut konstruksi.

Fungsi Durrleman (Gatheral–Jacquier 2014):
$$g(k) = \left(1 - \frac{k\,w'(k)}{2\,w(k)}\right)^2 - \frac{w'(k)^2}{4}\left(\frac{1}{w(k)} + \frac{1}{4}\right) + \frac{w''(k)}{2}$$
Irisan bebas arbitrase butterfly jika dan hanya jika $g(k) \ge 0$ untuk seluruh $k \in \mathbb{R}$ (beserta batas sayap Lee).

Kepadatan risk-neutral log-moneyness dan fungsi survival (digital ternormalisasi) tertutup:
$$d_-(k) = -\frac{k}{\sqrt{w(k)}} - \frac{\sqrt{w(k)}}{2}, \qquad D(k) = \Phi(d_-(k)) - \phi(d_-(k))\frac{w'(k)}{2\sqrt{w(k)}}, \qquad p(k) = -D'(k) = \frac{g(k)\,\phi(d_-(k))}{\sqrt{w(k)}}$$

### Turunan Tertutup Limit Sayap Lee / Rogers–Tehranchi

Definisikan kemiringan asimtotik sayap kanan dan kiri $\beta_+ = b(1 + \rho)$ dan $\beta_- = b(1 - \rho)$.

- **Untuk $k \to +\infty$:** $x = k - m = k(1 - m/k)$, $s = \sqrt{x^2 + \sigma^2} = x + \frac{\sigma^2}{2x} + O(k^{-3})$. Maka:
  $$w(k) = \beta_+ k + (a - \beta_+ m) + O(k^{-1}), \qquad w'(k) = \beta_+ + O(k^{-2}), \qquad w''(k) = \frac{b\sigma^2}{k^3} + O(k^{-4})$$
  Sehingga $\frac{k\,w'(k)}{2\,w(k)} = \frac{1}{2} + O(k^{-1})$, $\left(1 - \frac{k w'}{2w}\right)^2 = \frac{1}{4} + O(k^{-1})$, $\frac{w'^2}{4}\left(\frac{1}{w} + \frac{1}{4}\right) = \frac{\beta_+^2}{16} + O(k^{-1})$, dan $\frac{w''}{2} = O(k^{-3})$. Maka:
  $$\lim_{k \to +\infty} g(k) = \frac{1}{4} - \frac{\beta_+^2}{16} = \frac{4 - \beta_+^2}{16}$$
- **Untuk $k \to -\infty$:** tulis $k = -|k|$, sehingga $x = -|k| - m$, $s = |k| + m + O(|k|^{-1})$, $x/s = -1 + O(|k|^{-2})$. Maka:
  $$w(k) = \beta_- |k| + (a + \beta_- m) + O(|k|^{-1}), \qquad w'(k) = -\beta_- + O(|k|^{-2}), \qquad k\,w'(k) = \beta_- |k| + O(|k|^{-1})$$
  Sehingga $\frac{k\,w'(k)}{2\,w(k)} = \frac{1}{2} + O(|k|^{-1})$ dan kembali diperoleh:
  $$\lim_{k \to -\infty} g(k) = \frac{1}{4} - \frac{\beta_-^2}{16} = \frac{4 - \beta_-^2}{16}$$

Akibat langsung: bila $\beta_\pm > 2$ (pelanggaran batas momen Lee), maka $g_\infty^\pm = (4 - \beta_\pm^2)/16 < 0$, sehingga $g(k) < 0$ untuk $|k|$ cukup besar.

### Contoh Hitungan Tangan (Verifikasi `selftest.cpp`)

1. **Irisan datar ($b = 0$, $w_{\min} = 0{,}04$):** $w(k) \equiv 0{,}04$, $w' \equiv 0$, $w'' \equiv 0 \implies g(k) \equiv 1$ untuk seluruh $k$.
2. **Irisan simetris rasional ($m = 0, \sigma = 1, \rho = 0, b = \frac{1}{2}, w_{\min} = 1 \implies a = \frac{1}{2}$):**
   - Pada $k = 0$: $s = 1, w = 1, w' = 0, w'' = \frac{1}{2} \implies g(0) = 1 - 0 + \frac{1}{4} = \frac{5}{4} = 1{,}25$.
   - Pada $k = \frac{3}{4}$: $s = \frac{5}{4}, w = \frac{9}{8}, w' = \frac{3}{10}, w'' = \frac{32}{125} \implies 1 - \frac{k w'}{2w} = \frac{9}{10}$, $\frac{w'^2}{4}\left(\frac{1}{w}+\frac{1}{4}\right) = \frac{41}{1600}$, $g(\frac{3}{4}) = 0{,}81 - 0{,}025625 + 0{,}128 = 0{,}912375$.
3. **Irisan miring rasional ($m = \frac{1}{4}, \sigma = \frac{1}{2}, \rho = \frac{3}{5}, b = 1, w_{\min} = \frac{1}{2} \implies a = \frac{1}{10}$):**
   - Pada $k = \frac{1}{4}$ ($x = 0, s = \frac{1}{2}$): $w = \frac{3}{5}, w' = \frac{3}{5}, w'' = 2 \implies 1 - \frac{k w'}{2w} = \frac{7}{8}$, $\frac{w'^2}{4}\left(\frac{1}{w}+\frac{1}{4}\right) = \frac{69}{400} = 0{,}1725$, $g(\frac{1}{4}) = \frac{49}{64} - \frac{69}{400} + 1 = 1{,}593125$.

### Grid Lapis A (Representasi Bilangan Bulat Eksak)

Urutan sumbu dari luar ke dalam: $w_{\min} \to \rho \to m \to \sigma \to b \to k$:
- `w_min`: $w_c = 50(i_w + 1)$, $i_w = 0 \dots 59$, $w_{\min} = w_c / 10000{,}0 \in [0{,}005; 0{,}300]$ (`60`)
- `rho`: $\rho_c = -88 + 4 i_\rho$, $i_\rho = 0 \dots 44$, $\rho = \rho_c / 100{,}0 \in [-0{,}88; +0{,}88]$ (`45`)
- `m`: $m_c = -35 + 5 i_m$, $i_m = 0 \dots 14$, $m = m_c / 100{,}0 \in [-0{,}35; +0{,}35]$ (`15`)
- `sigma`: $\sigma_c = 2(i_\sigma + 1)$, $i_\sigma = 0 \dots 29$, $\sigma = \sigma_c / 100{,}0 \in [0{,}02; 0{,}60]$ (`30`)
- `b`: $b_c = 3(i_b + 1)$, $i_b = 0 \dots 49$, $b = b_c / 100{,}0 \in [0{,}03; 1{,}50]$ (`50`)
- `k`: $k_j = (2j - 3999) / 2000{,}0$, $j = 0 \dots 3999$, $\Delta k = 0{,}001$, $k_{3999 - j} = -k_j$ persis secara bit (`4.000`).

Total: `60 × 45 × 15 × 30 × 50 × 4.000 = 243.000.000.000` sel (`50.000 × 4.860.000` `day024c`; `2.500.000 × 97.200` sim terbesar), dalam `60.750.000` seri, `1.215.000` kolom `(w_min, ρ, m, σ)`, dan `2.700` blok `(w_min, ρ)` (masing-masing `22.500` seri).
- Indeks kanonik: `sid = (((i_w * 45 + i_rho) * 15 + i_m) * 30 + i_sig) * 50 + i_b`, `cell_id = sid * 4000 + j`, `block_id = i_w * 45 + i_rho`.
- Kelas Lee eksak dari bilangan bulat: $P_{\text{Lee}} = b_c (100 + |\rho_c|)$; `lee_class = 2` bila $P_{\text{Lee}} > 20000$ (`6.750.000` seri), `1` bila $P_{\text{Lee}} = 20000$ (`0` seri), `0` bila $P_{\text{Lee}} < 20000$ (`54.000.000` seri).

### Detektor Butterfly Independen (`svi_butterfly_detect`)

Beroperasi murni di ruang $u$ dengan $x = \sigma\sinh u$, $s = \sigma\cosh u$, $x/s = \tanh u$, $w'' = b/(\sigma\cosh^3 u)$ tanpa membaca hasil enumerasi grid:
1. Hitung limit sayap tertutup $g_\infty^\pm = (4 - \beta_\pm^2)/16$.
2. Pindai $g$ pada `601` simpul $u_i = -12 + 0{,}04 i$ ($i = 0 \dots 600$) dengan tabel `sinh`, `cosh`, `tanh`, `1/cosh^3` pra-komputasi.
3. Setiap minimum lokal pada $(u_{i-1}, u_i, u_{i+1})$ disempurnakan dengan minimisasi Brent parabolik–golden-section sampai $|\Delta u| \le 10^{-12}$; titik minimum tersisip ke daftar terurut `(u, g)`.
4. Bila $g_\infty^\pm < 0$ namun tanda di ujung $u = \pm 12$ masih $\ge 0$, perluas $u$ dengan langkah $2$ hingga $|u| \le 32$ sampai $g < 0$.
5. Setiap pergantian tanda pada daftar terurut diakarkan dengan metode Brent hingga toleransi $|\Delta k| \le 10^{-14}$ menjadi daftar selang negatif $[k_l, k_r]$ (terbuka ke $\pm\infty$ bila $g_\infty^\pm < 0$). Keluaran: `det_neg_R`, `det_neg_in`, `det_gmin`, `det_k_gmin`, `det_intervals`, `det_intervals_in`, `det_wing`, serta daftar selang negatif (larik statis kapasitas 32, nol alokasi heap).

### Subgrid Mode Kecil (`--mode small`)

- **Lapis A:** `i_w ∈ {0, 29, 59}` (`3`), `i_rho ∈ {0, 11, 22, 33, 44}` (`5`, simetris berpasangan cermin), `i_m ∈ {0, 7, 14}` (`3`, simetris), `i_sig ∈ {0, 14, 29}` (`3`), seluruh `50` `b`, seluruh `4.000` `k` → `15` blok, `6.750` seri, `27.000.000` sel.
- **Lapis B:** `1/12` penuh = `252` irisan (`η` indeks `{0, 4, 8}`, `γ` `{0, 2}`, seluruh `7` `ρ`, `θ` indeks `{0, 3, 6, 9, 10, 11}` → `42` permukaan, `5` pasangan `θ` × `4.000` `k` = `840.000` uji kalender; Simpson `2.000` selang).
- **Lapis C:** `2` irisan (`S12[0]`, `S12[11]`), `2` noiseless + `2 × 4 × 2 × 2 = 32` noisy; MC `2` irisan × `{512, 2048, 8192}` × `4` seed = `24` run.

## 2. Lapis B: SSVI, Syarat Gatheral–Jacquier, Kalender, dan Kepadatan (`3.024` Irisan)

SSVI (Gatheral–Jacquier 2014):
$$w_{\text{SSVI}}(k, \theta) = \frac{\theta}{2}\!\left[1 + \rho\varphi(\theta)k + \sqrt{(\varphi(\theta)k + \rho)^2 + 1 - \rho^2}\right], \qquad \varphi(\theta) = \eta\,\theta^{-\gamma}$$
Pemetaan eksak ke SVI mentah:
$$a = \frac{\theta}{2}(1 - \rho^2), \qquad b = \frac{\theta\varphi}{2}, \qquad \rho_{\text{raw}} = \rho, \qquad m = -\frac{\rho}{\varphi}, \qquad \sigma = \frac{\sqrt{1 - \rho^2}}{\varphi}$$
Verifikasi aljabar: $x = k - m = (\varphi k + \rho)/\varphi$, $s = \sqrt{x^2 + \sigma^2} = \frac{1}{\varphi}\sqrt{(\varphi k + \rho)^2 + 1 - \rho^2}$, sehingga $a + b(\rho x + s) = \frac{\theta}{2}[1 - \rho^2 + \rho\varphi k + \rho^2 + \sqrt{(\varphi k + \rho)^2 + 1 - \rho^2}] = w_{\text{SSVI}}(k, \theta)$ persis.

- **Syarat cukup bebas butterfly (Teorema 4.2):** $c_1 = \theta\varphi(1 + |\rho|) < 4$ **dan** $c_2 = \theta\varphi^2(1 + |\rho|) \le 4$.
- **Syarat bebas kalender (Teorema 4.1):** untuk $\varphi(\theta) = \eta\theta^{-\gamma}$, $\theta\varphi(\theta) = \eta\theta^{1-\gamma}$ memenuhi $\partial_\theta(\theta\varphi) = (1 - \gamma)\varphi(\theta)$. Selama $0 \le \gamma \le 1$, berlaku $0 \le \partial_\theta(\theta\varphi) \le \varphi(\theta) \le \frac{1 + \sqrt{1 - \rho^2}}{\rho^2}\varphi(\theta)$ untuk semua $|\rho| < 1$, sehingga $\partial_\theta w(k, \theta) \ge 0$ untuk seluruh $k \in \mathbb{R}$.
- **Grid Lapis B (`3.024` irisan, ID `0..3023`, urutan `η → γ → ρ → θ`):**
  `η ∈ {0,25; 0,5; 0,75; 1,0; 1,25; 1,5; 2,0; 2,5; 3,0}` (`9`) × `γ ∈ {0; 0,25; 0,5; 0,75}` (`4`) × `ρ ∈ {-0,9; -0,6; -0,3; 0; 0,3; 0,6; 0,9}` (`7`) × `θ ∈ {0,01; 0,02; 0,04; 0,06; 0,08; 0,10; 0,15; 0,20; 0,30; 0,40; 0,60; 0,80}` (`12`).
- **Uji kalender:** `252` permukaan `(η, γ, ρ)` × `11` pasangan $\theta$ bertetangga × `4.000` titik $k$ Lapis A = `11.088.000` uji.
- **Massa kepadatan (`A5`):** $\int_{k_0}^{k_{3999}} p(k)\,dk = \int_{u_0}^{u_1} p(m + \sigma\sinh u)\,\sigma\cosh u\,du$ dengan Simpson komposit `200.000` selang di ruang $u$ terhadap $D(k_0) - D(k_{3999})$ tertutup.
- **Pemilihan `S_free`, `S12`, `S64` (terkunci):** `S_free` = irisan Lapis B dengan $c_1 < 4$ dan $c_2 \le 4$ terurut menurut ID (`|S_free| = 2.152`). `S12` = indeks $\lfloor i (|S_{\text{free}}| - 1) / 11 \rfloor$ ($i = 0 \dots 11$); `S64` = indeks $\lfloor i (|S_{\text{free}}| - 1) / 63 \rfloor$ ($i = 0 \dots 63$).

## 3. Lapis C: Kalibrasi Quasi-Eksplisit dan Konvergensi Monte Carlo

### Kalibrasi Quasi-Eksplisit (`svi_quasi_explicit_calibrate`)

Kuotasi pada `41` strike $k_i = \frac{i - 20}{20} \cdot 2{,}5\sqrt{\theta}$ ($i = 0 \dots 40$). Untuk $(m, \sigma)$ tetap, $y_i = (k_i - m)/\sigma$, $w_i \approx a + d y_i + c\sqrt{y_i^2 + 1}$ ($c = b\sigma$, $d = \rho b\sigma$).

- **Masalah dalam (QP cembung eksak atas domain D):** transformasi $p = c + d$, $q = c - d$ (sehingga $c = \frac{1}{2}(p+q)$, $d = \frac{1}{2}(p-q)$) memetakan domain D ($0 \le a \le \max_i w_i$, $c \ge 0$, $|d| \le c$, $c + |d| \le 2\sigma$) persis ke kotak 3D $[0, w_{\max}] \times [0, 2\sigma] \times [0, 2\sigma]$ dengan basis bebas pembatalan $\phi_p(y) = \frac{1}{2}(\sqrt{y^2+1}+y)$ (bila $y \ge 0$) atau $\frac{1}{2}/(\sqrt{y^2+1}-y)$ (bila $y < 0$), $\phi_q(y) = \frac{1}{2}(\sqrt{y^2+1}-y)$ (bila $y \le 0$) atau $\frac{1}{2}/(\sqrt{y^2+1}+y)$ (bila $y > 0$). Dekomposisi Householder QR $\Phi = Q R$ sekali per $(m, \sigma)$ diikuti enumerasi eksak seluruh $3^3 = 27$ himpunan aktif (`0, 1, 2, 3` kendala aktif) menentukan minimum global eksak tanpa menguadratkan bilangan kondisi. Metode **bebas** menyelesaikan kuadrat terkecil 3-peubah tak berkendala via QR yang sama.
- **Masalah luar (Nelder–Mead buatan sendiri atas `(m, ln σ)`):** `6` titik awal tetap $m_0 \in \{0{,}3 k_0, 0, 0{,}3 k_{40}\} \times \sigma_0 \in \{0{,}1; 0{,}3\}$, toleransi `xatol = 1e-13`, maksimal `3.000` evaluasi per awal, langkah awal simpleks `(0,05; 0,25)`.
  - **Catatan batas atas `ln σ` (analisis pra-kunci, dicatat di Deviasi):** pada `S_free`, $\sigma = \sqrt{1 - \rho^2}/\varphi$ mencapai $\sigma_{\max} = 1/\eta_{\min} = 4{,}0$ ($\ln\sigma_{\max} = \ln 4 = 1{,}3863 > 1$), dan `3` dari `64` irisan `S64` (`sid ∈ {34, 68, 239}`) memiliki $\ln\sigma \in [1{,}0516; 1{,}3391] > 1$. Karena batas `ln σ < 1` mustahil secara aljabar memulihkan parameter eksak `A8` pada ketiga irisan itu (galat minimum terpotong `1,097`), `SPEC.md` mengunci kotak pencarian luar `ln σ ∈ (-6, 2)` sebelum eksekusi tanpa mengubah `S64`, `S12`, Domain D, toleransi `A8`, maupun hipotesis apa pun.
- **Tanpa noise (`A8`):** `64` irisan `S64`, kuotasi eksak → pulihkan `(a, b, ρ, m, σ)`.
- **Dengan noise:** `12` irisan `S12`, $\sqrt{w_{\text{obs}}} = \sqrt{w}(1 + s\varepsilon)$ ($\varepsilon \sim N(0, 1)$, dijaga $\ge 10^{-8}$ sebelum kuadrat), $s \in \{0{,}0025; 0{,}005; 0{,}01; 0{,}02\}$, `16` aliran seed per `(irisan, s)` dari `(seed, slice_idx, s_idx, stream_idx)`, metode `{berbatas, bebas}` → `1.536` kalibrasi. `rmse_w` dihitung pada `401` titik merata di $[k_0, k_{40}]$. Irisan degenerat ($w_{\min} \le 0$ atau $w(k) \le 0$ pada salah satu titik) ditandai `degenerate = 1` dan `det_neg_R = 1` melalui cabang eksplisit tanpa NaN.

### Konvergensi Monte Carlo & Harga Ulang Kepadatan (`A6`, `H10`)

Untuk setiap irisan `S12`, tabel CDF $F(u_i) = 1 - D(m + \sigma\sinh u_i)$ dibangun pada `32.768` simpul merata di $[u_{\min}, u_{\max}]$ dengan ekor $F(u_{\min}) \le 10^{-14}$, $1 - F(u_{\max}) \le 10^{-14}$, dan $c(k_{\max}, w(k_{\max})) \le 10^{-12}$, diverifikasi monoton ($F(u_{i+1}) \ge F(u_i) - 10^{-15}$). Sampel $X$ diambil lewat invers interpolasi linear dalam $u$ (`u = u_i + t(u_{i+1}-u_i)`, `X = m + σ sinh u`) dengan pasangan antitetik $(U, 1 - U)$.
- **Konvergensi (`H10`):** `12` irisan `S12` × $n \in \{16.384; 65.536; 262.144\}$ × `16` seed = `576` run; harga call ATM $\mathbb{E}[(e^X - 1)^+]$; `sd_n` simpangan baku sampel antar `16` seed; `slope` regresi OLS $\ln \mathrm{sd}_n$ atas $\ln n$.

## 4. Aturan Checksum Pohon dan Digest Cermin

- Pemformat bilangan: bilangan bulat desimal; `double` diformat 16 digit heksadesimal huruf kecil dari pola bit IEEE-754 (dengan `-0.0` dinormalisasi ke `+0.0`).
- **Digest seri Lapis A:** FNV-1a 64-bit (offset `14695981039346656037`, prime `1099511628211`) atas rekaman kanonik `sid|neg_count|neg_runs|first_neg|last_neg|j_gmin|lee_class|hex(g_min_grid)|hex(w_min_grid)|det_neg_R|det_neg_in|det_intervals|det_wing|hex(det_gmin)|hex(det_k_gmin)\n`.
- **Digest blok Lapis A:** FNV-1a 64-bit atas urutan `22.500` digest seri (masing-masing 8 byte big-endian) dalam urutan `sid` menaik.
- **`layer_a_digest`:** FNV-1a 64-bit atas `2.700` digest blok (8 byte big-endian) dalam urutan `block_id = 0..2699`.
- **Digest cermin blok (`PLB_MIRROR`):** untuk setiap blok `(i_w, i_rho)`, hitung `block_enum_fwd` atas rekaman enumerasi `neg_count|neg_runs|first_neg|last_neg|hex(g_min_grid)|hex(w_min_grid)\n` dalam urutan `(i_m = 0..14, i_sig = 0..29, i_b = 0..49)` dan `block_enum_mir` dalam urutan `i_m = 14..0` dengan `(first_neg, last_neg) -> (3999 - last_neg, 3999 - first_neg)` bila `neg_count > 0` (tetap `(-1, -1)` bila `0`).
- **`layer_b_digest`:** FNV-1a 64-bit atas `3.024` digest irisan Lapis B (8 byte big-endian) dalam urutan ID.
- **`layer_c_digest`:** FNV-1a 64-bit atas rekaman kanonik seluruh `64` noiseless + `1.536` noisy kalibrasi + `576` run MC dalam urutan ID.
- **`grid_checksum_fnv1a`:** FNV-1a 64-bit atas 24 byte `[layer_a_digest || layer_b_digest || layer_c_digest]` (8 byte big-endian masing-masing), 16 hex huruf kecil.

## 5. Jangkar `A1`–`A10` (`m_A = 124`, `z_crit_A = 3,9424746949812528`)

Bonferroni dua-sisi $\alpha = 0{,}01$ atas $m_A = 120 + 4 = 124$ uji jangkar stokastik: $z_{\text{crit},A} = \Phi^{-1}(1 - 0{,}01 / 248) = 3{,}9424746949812528$.

- `A1` (`analytic`, tol `1e-9`): `max |g(±10^12) - (4 - β±²)/16|` pada seluruh `60.750.000` seri (kedua sayap).
- `A2` (`exact`, tol `1e-14`): `max(|w(k*) - w_min|, max(0, w_min - w_min_grid))` pada seluruh `60.750.000` seri.
- `A3` (`independent_method`, tol `1e-12`): galat campuran `|Δ|/max(1, |nilai|)` turunan analitik $w'$, $w''$ vs complex-step (`h = 1e-30`) pada `18.000` seri sampel × `4.000` $k$ (`72.000.000` sel).
- `A4` (`exact`, tol `1e-13`): `|w_SSVI - w_mentah|/max(1, w)` pada `3.024` irisan × `4.000` $k$.
- `A5` (`independent_method`, tol `1e-10`): `|Simpson_u(200.000) ∫ p dk - (D(k_0) - D(k_3999))|` pada seluruh `3.024` irisan.
- `A6` (`independent_method`, tol `z_crit_A`): harga ulang MC `12` irisan `S12`, `10^6` sampel (`500.000` pasang antitetik, `se` varians pasangan antitetik, lantai `1e-12`): $\mathbb{E}[e^X] = 1$ dan $\mathbb{E}[(e^X - e^k)^+]$ vs $c(k, w(k))$ pada `9` strike $k = q\sqrt{\theta}$, $q \in \{-2; -1{,}5; \dots; 2\}$ (`120` uji z; `max |z| <= z_crit_A`).
- `A7` (`exact`, tol `z_crit_A`): vektor tetap `SplitMix64` → `xoshiro256++`, `4` uji z mean & varians uniform dan normal (`200.000` sampel, `max |z| <= z_crit_A`), serta cek `mul_no_fma`.
- `A8` (`exact`, tol `1e-8`): pemulihan parameter SVI mentah eksak tanpa noise pada `64` irisan `S64`, `max |θ̂ - θ|` atas `(a, b, ρ, m, σ)`.
- `A9` (`exact`, tol `0`): plasebo urutan `PLB_ORDER`: `27` blok (`block_id ≡ 0 mod 100`) dalam urutan teracak & worker berbeda menghasilkan `0` selisih digest blok; pada grid mini `grid_checksum_fnv1a` identik.
- `A10` (`independent_method`, tol `1e-12`): call Black ternormalisasi $c(k, w) = \Phi(d_+) - e^k\Phi(d_-)$ (`std::erfc`) vs Simpson payoff lognormal `100.000` selang pada `10.000` pasangan $(k, w)$ (`100 × 100`), serta paritas put–call $|c - p - (1 - e^k)|$.

## 6. Hipotesis `H1`–`H10` (Falsifier Terkunci; Tanpa `se`/`t_stat`/`cohen_d`)

- `H1`: Setiap seri kelas Lee `2` (`6.750.000` seri) memiliki `det_neg_R = 1` (`pelanggaran = 0`; falsifier: `>= 1`).
- `H2`: Detektor vs enumerasi pada `60.750.000` seri: (i) `neg_count > 0 ⇒ det_neg_in = 1`; (ii) setiap selang negatif detektor beririsan `[k_0, k_3999]` sepanjang `>= 0,002` memuat minimal `1` sel grid negatif; (iii) `neg_runs <= det_intervals_in` (`kemelesetan = 0`; falsifier: `>= 1`).
- `H3`: Wilayah arbitrase tertutup-ke-atas dalam `b` (`det_neg_R`) pada `1.215.000` kolom (`proporsi >= 0,99`; falsifier: `< 0,99`).
- `H4`: Wilayah arbitrase tertutup-ke-bawah dalam `w_min` (`det_neg_R`) pada `1.012.500` deret (`proporsi >= 0,99`; falsifier: `< 0,99`).
- `H5`: Kecukupan Gatheral–Jacquier: `c1 < 4` dan `c2 <= 4` ⇒ `det_gmin >= -1e-12` (`pelanggaran = 0`; falsifier: `>= 1`).
- `H6`: Kalender SSVI ($\gamma \le 1$): $w(k_j, \theta_{i+1}) - w(k_j, \theta_i) \ge -10^{-15}$ pada `11.088.000` uji (`pelanggaran = 0`; falsifier: `>= 1`).
- `H7`: Skala galat kalibrasi berbatas: kemiringan $\ln \mathrm{rmse}_w$ (RMS antar `16` seed) atas $\ln s$ berada di `[0,8; 1,2]` pada `>= 10` dari `12` irisan (`proporsi >= 0,83`; falsifier: `< 0,83`).
- `H8`: Domain D menekan arbitrase: pelanggaran Lee `b(1+|ρ|) > 2 + 1e-12` pada `0` dari `768` kalibrasi berbatas **dan** laju `det_neg_R` berbatas `<=` bebas pada `>= 90%` dari `48` kelompok `(irisan, s)` (falsifier: salah satu gagal).
- `H9` (`PLB_MIRROR`): `block_enum_fwd[w, i_rho] == block_enum_mir[w, 44 - i_rho]` pada seluruh `2.700` blok (`ketidakcocokan = 0`; falsifier: `>= 1`).
- `H10`: Konvergensi MC: `slope ∈ [-0,70; -0,30]` pada `>= 10` dari `12` irisan (`proporsi >= 0,83`; falsifier: `< 0,83`).

**Diukur, bukan hipotesis (Bagian Unik):** (1) jumlah seri Lee-aman (`lee_class = 0`) dengan `det_neg_R = 1`; (2) jumlah irisan SSVI dengan `c2 > 4` (dan `c1 < 4`) yang bebas arbitrase (`det_neg_R = 0`); (3) jumlah seri dengan `det_neg_R = 1` dan `det_neg_in = 0`.

## 7. Bagian Unik dan Syarat Gagal Utama (QNT-06, Tulis di Muka)

- **Bagian unik:** (1) atlas Lapis A `243.000.000.000` sel (`g_min`, jumlah & lari negatif menurut `b`, `ρ`, `m`, `σ`, `w_min`, dan kelas Lee); (2) uji detektor butterfly terhadap enumerasi brute force pada seluruh `60.750.000` seri; (3) peta syarat Gatheral–Jacquier (cukup vs perlu) dan kalender SSVI; (4) uji klaim "Lee cukup" dan "syarat GJ kedua perlu".
- **Syarat gagal:** klaim utama **gagal** bila:
  - `(a)` mesin Lapis A melanggar identitas eksak (`A1`–`A4`) atau detektor meleset dari enumerasi (`H2`); atau
  - `(b)` kepadatan dan harga tidak konsisten (`A5`, `A6`, `A10`); atau
  - `(c)` teorema Gatheral–Jacquier (`H5`), kalender (`H6`), atau plasebo cermin (`H9`) gagal; atau
  - `(d)` kalibrasi tidak memulihkan parameter eksak (`A8`) atau Monte Carlo tidak konvergen pada laju $n^{-1/2}$ (`H10`).

## 8. Kriteria `K01`–`K14`

- `K01`: Struktur & volume nyata (`243.000.000.000` sel, `60.750.000` seri, `2.700` blok, `3.024` irisan B, `11.088.000` uji kalender, `64 + 1.536` kalibrasi, `576` run MC, seluruh 5 arsip `.gz <= 8 MiB`, `0` NaN/Inf/pelanggaran batas fisik grid).
- `K02`: Jangkar `A1`, `A2`.
- `K03`: Jangkar `A3`, `A4`.
- `K04`: Jangkar `A5`, `A6`.
- `K05`: Jangkar `A7`, `A8`.
- `K06`: Jangkar `A9`, `A10`.
- `K07`: Hipotesis `H1`, `H2`, `H3`, `H4`.
- `K08`: Hipotesis `H5`, `H6`.
- `K09`: Hipotesis `H7`, `H8`.
- `K10`: Plasebo `H9` (`PLB_MIRROR`).
- `K11`: Konvergensi MC `H10`.
- `K12`: Bagian unik (QNT-06) dan syarat gagal `(a)`–`(d)`.
- `K13`: Detektor `hampa` (`se_floor = 1e-12`, `|t| > 1e3`, `|d| > 50`, `3/3` probe sintetis + lantai SE MC nyata) dan `vacuous_flags`.
- `K14`: Determinisme dua full run (`--compare-with`), paritas worker `1/2/4/8` nyata di `run`, `-O0` vs `-O2` pada grid mini (`bojagi_o0` bila tersedia, selain itu `sebagian`/`selftest_only`), `spec_sha256` 64 hex, berkas proyek `<= 60`, `1` tes, `loop_allocs = 0` nyata di `run`, runtime `<= 3.600 s`, RSS `<= 2.048 MiB` (melampaui ⇒ `sebagian`), skema QNT-17 lengkap.
