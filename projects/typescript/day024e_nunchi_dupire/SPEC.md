# SPEC — `day024e` (`Nunchi`: Inversi Volatilitas Lokal Dupire & Ill-Posedness, Konsep Q08)

- **Standar acuan:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56` (`UMUM.md`, `QUANT.md`, `BAHASA_TYPESCRIPT.md`)
- **Bahasa & runtime:** TypeScript (`strict: true`, `target: ES2022`, `module: NodeNext`), Node `>= 20` (`0` dependensi runtime; `devDependencies` hanya `typescript` `5.8.2` dan `@types/node` `22.13.10`)
- **Sumber data:** `synthetic`, `seed = 2026121308`, tanpa jaringan
- **Tanggal WITA penguncian:** `2026-12-13` (dikunci sebelum run apa pun; perubahan pasca-kunci dilarang dan dicatat sebagai errata di dokumen penjelasan)

---

## 1. Rumus Matematika dan Turunan Terverifikasi

### 1.1 Permukaan SSVI Berstruktur Waktu

Varians total ATM berstruktur waktu (gaya Heston):

$$\theta(T) = v_\infty T + (v_0 - v_\infty)\frac{1 - e^{-\kappa T}}{\kappa}, \qquad \theta'(T) = v_\infty + (v_0 - v_\infty)e^{-\kappa T} > 0$$

dengan $v_0 > 0$, $v_\infty > 0$, $\kappa > 0$, $T > 0$, sehingga $\theta(T) > 0$ dan $\theta'(T) > 0$ ketat.

Varians total tersirat SSVI (Gatheral–Jacquier 2014) sebagai fungsi log-moneyness $k$ dan jatuh tempo $T$:

$$w(k, T) = \frac{\theta}{2}\left[1 + \rho\varphi k + \sqrt{(\varphi k + \rho)^2 + 1 - \rho^2}\right], \qquad \varphi(\theta) = \eta \theta^{-\gamma}$$

Dengan $z = \varphi k$ dan $R = \sqrt{(z + \rho)^2 + 1 - \rho^2} = \sqrt{z^2 + 2\rho z + 1} > 0$:

$$w'(k, T) = \partial_k w = \frac{\theta\varphi}{2}\left(\rho + \frac{z + \rho}{R}\right), \qquad w''(k, T) = \partial_{kk} w = \frac{\theta\varphi^2(1 - \rho^2)}{2 R^3}$$

**Turunan waktu $\partial_T w$:** Karena $\partial_\theta \varphi = -\gamma\varphi/\theta$ dan $\partial_\theta R = \frac{(z + \rho)k}{R}\partial_\theta \varphi = -\frac{\gamma\varphi k(z + \rho)}{\theta R}$:

$$\partial_\theta w = \frac{w}{\theta} + \frac{\theta}{2}\left[\rho k + \frac{(z+\rho)k}{R}\right]\left(-\frac{\gamma\varphi}{\theta}\right) = \frac{w}{\theta} - \frac{\gamma\varphi k}{2}\left(\rho + \frac{\varphi k + \rho}{\sqrt{(\varphi k + \rho)^2 + 1 - \rho^2}}\right)$$

$$\partial_T w = \theta'(T)\,\partial_\theta w.$$

### 1.2 Pemetaan SSVI ke SVI Mentah

Pada setiap baris $(T, \theta, \varphi, \rho)$, substitusi:

$$a = \frac{\theta(1 - \rho^2)}{2}, \quad b = \frac{\theta\varphi}{2}, \quad m = -\frac{\rho}{\varphi}, \quad \sigma = \frac{\sqrt{1 - \rho^2}}{\varphi}$$

memberikan $x = k - m = (\varphi k + \rho)/\varphi$, $s = \sqrt{x^2 + \sigma^2} = R/\varphi$, dan:

$$a + b(\rho x + s) = \frac{\theta}{2}(1 - \rho^2) + \frac{\theta\varphi}{2}\left(\frac{\rho\varphi k + \rho^2 + R}{\varphi}\right) = \frac{\theta}{2}(1 + \rho\varphi k + R) = w(k, T).$$

### 1.3 Volatilitas Lokal Gatheral dan Bukti Identitas Gatheral = Durrleman

Rumus volatilitas lokal Dupire dalam koordinat varians total (Gatheral 2006):

$$v_{\mathrm{loc}}(k, T) = \frac{\partial_T w(k, T)}{g(k, T)}$$

Bentuk Gatheral:

$$g_{\mathrm{Gatheral}} = 1 - \frac{k w'}{w} + \frac{1}{4}\left(-\frac{1}{4} - \frac{1}{w} + \frac{k^2}{w^2}\right) w'^2 + \frac{w''}{2}.$$

Bentuk Durrleman:

$$g_{\mathrm{Durrleman}} = \left(1 - \frac{k w'}{2w}\right)^2 - \frac{w'^2}{4}\left(\frac{1}{w} + \frac{1}{4}\right) + \frac{w''}{2}.$$

**Bukti aljabar:** Memperluas kuadrat pertama pada $g_{\mathrm{Durrleman}}$:

$$\left(1 - \frac{k w'}{2w}\right)^2 = 1 - \frac{k w'}{w} + \frac{k^2 w'^2}{4 w^2},$$

sehingga menggabungkan suku $w'^2/4$ menghasilkan $\frac{1}{4}\left(\frac{k^2}{w^2} - \frac{1}{w} - \frac{1}{4}\right)w'^2$, identik persis dengan $g_{\mathrm{Gatheral}}$ (diverifikasi numerik pada `A1`).

### 1.4 Limit Sayap Tertutup (Lee / Rogers–Tehranchi)

Dengan $\beta_\pm = b(1 \pm \rho) = \frac{1}{2}\theta\varphi(1 \pm \rho)$: saat $k \to \pm\infty$, $w(k) = \beta_\pm |k| + O(1)$, $w'(k) = \pm\beta_\pm + O(k^{-2})$, $w''(k) = O(|k|^{-3})$. Maka:

$$\frac{k w'}{2w} \to \frac{1}{2}, \qquad \frac{w'^2}{4w} \to 0, \qquad \frac{w''}{2} \to 0 \implies \lim_{k \to \pm\infty} g(k) = \left(1 - \frac{1}{2}\right)^2 - \frac{\beta_\pm^2}{16} = \frac{4 - \beta_\pm^2}{16}.$$

Oleh karena itu, $c_1 = \theta\varphi(1 + |\rho|) = 2\max(\beta_+, \beta_-) > 4 \iff \max(\beta_+, \beta_-) > 2 \implies \min(g_\infty^+, g_\infty^-) < 0$.

### 1.5 Call Black Ternormalisasi, Survival Digital, dan `erfc` Cody (1969)

Untuk forward $F = 1$ dan bunga $r = 0$:

$$d_\pm = -\frac{k}{\sqrt{w}} \pm \frac{\sqrt{w}}{2}, \qquad c(k, w) = \Phi(d_+) - e^k \Phi(d_-), \qquad p_{\mathrm{put}}(k, w) = e^k \Phi(-d_-) - \Phi(-d_+)$$

$$\Phi(x) = \frac{1}{2}\operatorname{erfc}\!\left(-\frac{x}{\sqrt{2}}\right), \qquad \phi(x) = \frac{1}{\sqrt{2\pi}}e^{-x^2/2}, \qquad D(k) = \Phi(d_-) - \phi(d_-)\frac{w'}{2\sqrt{w}} = -e^{-k}\frac{\partial c}{\partial k}.$$

Karena JavaScript tidak menyediakan `Math.erfc`, digunakan aproksimasi rasional Chebyshev **Cody (1969)** (*Rational Chebyshev Approximations for the Error Function*, Math. Comp. 23, 631–637; Netlib `CALERF`) pada tiga wilayah $|x| \le 0{,}46875$, $0{,}46875 < |x| \le 4$, dan $4 < |x| < 26{,}543$, dengan galat relatif $\le 5\times 10^{-16}$ (diverifikasi di `selftest` terhadap tabel acuan `erfc`).

---

## 2. Grid, Pengindeksan, Klasifikator, dan Subset

### 2.1 Grid Penuh Lapis A (`12.150.000.000.000.000` sel)

Semua sumbu berasal dari bilangan bulat lalu satu pembagian (urutan luar ke dalam: $\eta \to \gamma \to v_0 \to v_\infty \to \kappa \to \rho \to T \to k$):

- $\eta_c = 25(i_\eta + 1)$, $i_\eta = 0\dots 8$, $\eta = \eta_c / 100$ (`9`)
- $\gamma_c = 20 i_\gamma$, $i_\gamma = 0\dots 4$, $\gamma = \gamma_c / 100$ (`5`)
- $v_{0,c} \in \{100, 200, 400, 600, 900, 1600\}$, $i_{v_0} = 0\dots 5$, $v_0 = v_{0,c} / 10000$ (`6`)
- $v_{\infty,c} \in \{100, 200, 400, 600, 900\}$, $i_{v_\infty} = 0\dots 4$, $v_\infty = v_{\infty,c} / 10000$ (`5`)
- $\kappa_c \in \{50, 100, 200, 400\}$, $i_\kappa = 0\dots 3$, $\kappa = \kappa_c / 100$ (`4`)
- $\rho_c = -70 + 10 i_\rho$, $i_\rho = 0\dots 14$, $\rho = \rho_c / 100$ (`15`)
- $T_j = j / 250$, $j = 1\dots 1500$ (`1.500`)
- $k_i = (2i - 99{.}999{.}999) / 50{.}000{.}000$, $i = 0\dots 99{.}999{.}999$ (`100.000.000`, $\Delta k = 4\times 10^{-8}$, simetris eksak $k_{99{.}999{.}999 - i} = -k_i$).

Total: $9\times 5\times 6\times 5\times 4\times 15 = 81{.}000$ permukaan, $81{.}000\times 1{.}500 = 121{.}500{.}000$ baris, $121{.}500{.}000\times 100{.}000{.}000 = 12{.}150{.}000{.}000{.}000{.}000$ sel.

ID kanonik:

$$\text{surf\_id} = ((((i_\eta \cdot 5 + i_\gamma)\cdot 6 + i_{v_0})\cdot 5 + i_{v_\infty})\cdot 4 + i_\kappa)\cdot 15 + i_\rho, \qquad \text{row\_id} = \text{surf\_id}\cdot 1500 + (j - 1).$$

- **Subset brute force:** `row_id % 50000 === 0` $\implies$ `2.430` baris $\times 10^8 = 243.000.000.000$ sel.
- **Subset `A1` / `A3`:** `row_id % 500000 === 0` $\implies$ `243` baris; untuk `A1` seluruh $10^8$ sel (`24.300.000.000` sel), untuk `A3`/`A4`/`A6`/`A10` setiap $k_i$ ke-`1.000` ($i = 0, 1000, \dots, 99999000$: `24.300.000` titik).

### 2.2 Klasifikator Eksak Per Baris (`nunchi_row_classify`)

Untuk tiap baris `(surf_id, j)`:
1. Kelas sel: `kalender` bila $\partial_T w \le 0$ (ekuivalen $\partial_\theta w \le 0$ karena $\theta' > 0$); `butterfly` bila $\partial_T w > 0$ dan $g \le 0$; `ok` bila keduanya $> 0$.
2. Pemetaan ke SVI mentah $(a, b, \rho, m, \sigma)$; evaluasi limit sayap $g_\infty^\pm$ dan uji `A2` di $k = \pm 10^{12}$.
3. Pemindaian `601` titik ruang-$u$ ($u_q = -12 + 0{,}04 q$, $x = \sigma\sinh u$, tabel `sinh`/`cosh`/`tanh`/`cosh^{-3}` praalokasi) pada $g$ dan $\partial_\theta w$. Setiap lembah lokal $g$ disempurnakan dengan metode Brent hingga $|\Delta u| \le 10^{-12}$ (termasuk lembah sempit dengan $g_q > 0$ di grid pindai yang menyentuh $\le 0$ di interior); setiap pergantian tanda $g$ maupun $\partial_\theta w$ diakarkan dengan Brent hingga toleransi $10^{-15}$ pada $k$ (dan diperluas bila $g$ negatif di ujung $|u| = 12$ sementara $g_\infty^\pm > 0$).
4. Penghitungan indeks grid dalam tiap selang $[k_l, k_r]$ memakai aritmetika bilangan bulat:
   $$i_{\mathrm{lo}} = \max\!\left(0,\;\left\lceil\frac{H k_l + M}{2}\right\rceil\right), \qquad i_{\mathrm{hi}} = \min\!\left(N_k - 1,\;\left\lfloor\frac{H k_r + M}{2}\right\rfloor\right), \quad H = \frac{N_k}{2},\; M = N_k - 1.$$
5. Koreksi batas langsung: pada $\pm 3$ indeks sekitar setiap akar dan sekitar setiap minimum lokal dengan $|g_{\min}| \le 10^{-9}$ (dideduplikasi), evaluasi langsung rumus SSVI identik dengan brute force dan koreksi hitungan bila tanda berbeda; catat banyak sel terkoreksi di `n_boundary_fixed`.

### 2.3 Grid Mini (`--mode small`)

Subgrid tetap: $i_\eta \in \{0, 4, 8\}$ (`3`), $i_\gamma \in \{0, 2, 4\}$ (`3`), $i_{v_0} \in \{0, 5\}$ (`2`), $i_{v_\infty} \in \{2\}$ (`1`), $i_\kappa \in \{1\}$ (`1`), seluruh $i_\rho \in \{0\dots 14\}$ (`15`), $j \in \{1, 10, 50, 250, 1500\}$ (`5`) $\implies$ `270` permukaan, `1.350` baris, $N_k = 200{.}000$ ($k_i = (2i - 199{.}999)/100{.}000$, total `270.000.000` sel). Brute force dijalankan pada seluruh `1.350` baris grid mini (memuat baris `butterfly`, bebas arbitrase, $c_1 > 4$, dan pasangan cermin penuh). Lapis B pada `2` permukaan (`S12[0], S12[11]`), Lapis C pada `2` permukaan $\times 4$ titik $\times 5$ $h \times 3$ $\varepsilon \times 16$ seed.

### 2.4 Himpunan Permukaan `S_free` dan `S12` (Lapis B & C)

`S_free` = semua permukaan dengan $i_\rho = 4$ ($\rho = -0{,}3$) yang seluruh `1.500` barisnya memenuhi $c_1 = \theta\varphi(1 + |\rho|) < 4$ dan $c_2 = \theta\varphi^2(1 + |\rho|) \le 4$, terurut naik menurut `surf_id` (`|S_free| = 3.348`).
`S12` = elemen ke-$\lfloor i(|S_{\text{free}}| - 1)/11\rfloor$, $i = 0\dots 11$:
`[4, 4564, 10924, 15484, 21859, 29119, 37279, 45439, 50014, 58174, 66334, 76849]`.

---

## 3. Lapis B (PDE Dupire Maju) dan Lapis C (Penguatan Noise)

### 3.1 Lapis B: PDE Dupire Maju

$$\partial_T c = \frac{v_{\mathrm{loc}}(k, T)}{2}(\partial_{kk} c - \partial_k c), \quad c(k, 0) = (1 - e^k)^+, \quad k \in [-3, 3],$$

batas Dirichlet $c(-3, T) = 1 - e^{-3}$ dan $c(3, T) = 0$. Skema: `4` setengah langkah Backward Euler Rannacher ($\Delta T/2$, mengevaluasi $v_{\mathrm{loc}}$ pada akhir setengah langkah, mencakup $T \in [0, 2\Delta T]$), diikuti Crank–Nicolson trapesium $(I - \frac{\Delta T}{2}L(T_{n+1}))c^{n+1} = (I + \frac{\Delta T}{2}L(T_n))c^n$ hingga $T = 2$, diselesaikan dengan algoritma Thomas pada `Float64Array` praalokasi. Resolusi kasar: $\Delta k = 0{,}004$, $\Delta T = 1/500$; halus: $\Delta k = 0{,}002$, $\Delta T = 1/1000$. Galat maksimum diukur pada seluruh titik kisi $k \in [-1, 1]$ dan $T \in \{0{,}25; 0{,}5; 1; 2\}$ terhadap $c_{\mathrm{Black}}(k, w(k, T))$.

### 3.2 Lapis C: Kurva Penguatan Noise Beda Hingga

Pada `12` permukaan `S12` dan `8` titik $(k, T) \in \{-0{,}2; 0; 0{,}2; 0{,}4\} \times \{0{,}5; 1\}$, $h \in \{0{,}0025; 0{,}005; 0{,}01; 0{,}02; 0{,}04\}$, $h_T = 0{,}01$, $\varepsilon \in \{10^{-6}, 10^{-5}, 10^{-4}\}$, `64` aliran seed independen dari `(seed, surf_id, pt_idx, h_idx, eps_idx, stream)` (total `92.160` replikasi):
- Noise aditif independen $\varepsilon Z$ ditambahkan pada masing-masing 5 titik stensil $(k, T)$, $(k+h, T)$, $(k-h, T)$, $(k, T+h_T)$, $(k, T-h_T)$.
- $v_{\mathrm{FD}} = 2\Delta_T c / (\Delta_{kk} c - \Delta_k c)$ dengan beda pusat. Bila penyebut $\le 0$, dicatat di `fd_invalid` dan dikeluarkan dari sampel valid.
- `bias_h = v_FD(ε=0) - v_loc`; `amp(h, ε) = sd_valid(v_FD) / ε` (lantai SE `1e-12`, `< 1e-12` memicu `hampa` pada `K09`); `rmse(h, ε) = sqrt(mean_valid((v_FD - v_loc)^2))`; `h*(ε)` = minimum `rmse` atas $h$ dengan penyempurnaan parabola pada $\ln h$ di sekitar indeks terbaik (dibatasi pada langkah tetangga bila kurva konveks).

---

## 4. Aturan Checksum Pohon, Arsip, dan Proksi `loop_allocs`

- **FNV-1a 64-bit pasangan `Uint32`:** offset basis `0xcbf29ce484222325`, prima `0x00000100000001b3`. Nilai `double` diformat sebagai 16 digit heksadesimal bit IEEE-754 big-endian lewat `DataView` (normalisasi `-0.0 -> +0.0`), bilangan bulat sebagai desimal.
- **Rekaman kanonik Lapis A (per baris):** `row_id|n_ok|n_butterfly|n_calendar|hex(g_min_det)|hex(k_gmin_det)|roots_g|roots_dtw|det_neg_R|det_wing|n_boundary_fixed\n`. Digest permukaan = FNV-1a atas `1.500` digest baris (8 byte big-endian) dalam urutan `row_id`. `layer_a_digest` = FNV-1a atas `81.000` digest permukaan dalam urutan `surf_id`.
- **`bruteforce_digest`:** FNV-1a atas digest per baris `row_id|n_ok_bf|n_but_bf|n_cal_bf|hex(g_min_bf)|but_runs\n` dalam urutan `row_id`.
- **`layer_b_digest`:** FNV-1a atas rekaman per `(surf_id, res, T)` dalam urutan kanonik.
- **`layer_c_digest`:** FNV-1a atas rekaman ringkasan `(surf_id, pt, eps, h)` dan `h*` dalam urutan kanonik.
- **`grid_checksum_fnv1a`:** FNV-1a atas `layer_a_digest || bruteforce_digest || layer_b_digest || layer_c_digest` (masing-masing 8 byte big-endian).
- **Arsip `.csv.gz`:** dibuat dengan `zlib.gzipSync(buf, { level: 9 })` dari `node:zlib`, memverifikasi 4 byte header `MTIME` (offset `4..7`) bernilai `0x00000000` (dipaksa `0` pada header gzip bila runtime mengisi non-nol agar identik lintas run).
- **Proksi `loop_allocs` (QNT-18):** diukur nyata pada loop brute force grid mini menggunakan `PerformanceObserver` tipe `gc` bersama selisih `process.memoryUsage().heapUsed` setelah `globalThis.gc()` (flag `--expose-gc`). Target: `0` peristiwa GC (`loop_allocs = 0`); didokumentasikan secara eksplisit sebagai proksi runtime V8.

---

## 5. Jangkar `A1`–`A10` (`m_A = 4`, `α = 0,01`, `z_crit_A = 3,02334143699694`)

| ID | Definisi | Toleransi | `method` |
|---|---|---|---|
| `A1` | `max |g_Gatheral - g_Durrleman|/max(1, |g|)` pada `243` baris subset `A1` $\times 10^8$ sel | `1e-12` | `independent_method` |
| `A2` | `max |g(±10^12) - (4 - β±²)/16|` pada seluruh `121.500.000` baris (kedua sayap) | `1e-9` | `analytic` |
| `A3` | `max |∂_T w_an - ∂_T w_CS|/max(1, |∂_T w|)` complex-step ($h = 10^{-30}$) pada `24.300.000` titik `A3` | `1e-12` | `independent_method` |
| `A4` | `max |w_SSVI - w_raw|/max(1, w)` pada `24.300.000` titik `A3` | `1e-13` | `exact` |
| `A5` | `max |c_PDE_fine - c_Black|` pada `12` permukaan `S12` ($k \in [-1, 1]$, $T \in \{0{,}25; 0{,}5; 1; 2\}$) | `1e-3` | `independent_method` |
| `A6` | `max |v_price - v_var|/max(1e-30, |v_var|)` pada titik `A3` dengan $g \ge 10^{-3}$ | `1e-10` | `independent_method` |
| `A7` | `max(|c_Black - c_Simpson100k|, |(c-p)-(1-e^k)|)` pada `10.000` pasang $(k, w) \in [-2,2]\times[0{,}005,0{,}8]$ | `1e-12` | `independent_method` |
| `A8` | PRNG vektor tetap + `4` uji z (uniform/normal mean & var) $\le z_{\mathrm{crit},A}$ + `node --jitless` vs JIT identik | `3,0233` | `exact` |
| `A9` | Plasebo `PLB_ORDER`: `81` permukaan (`surf_id % 1000 === 0`) urutan acak & worker berbeda + mini grid acak | `0` | `exact` |
| `A10` | `max |D_closed(k) - (-e^{-k} ∂c/∂k)_CS|` pada `24.300.000` titik `A3` | `1e-12` | `independent_method` |

---

## 6. Hipotesis `H1`–`H10`, Syarat Gagal, dan Kriteria `K01`–`K14`

| ID | Klaim (arah terkunci) | Statistik | Ambang | Falsifier |
|---|---|---|---|---|
| `H1` | Klasifikator vs brute force (`2.430` baris / `2,43e11` sel): `n_ok`, `n_butterfly`, `n_calendar` sama persis | `mismatched_rows` | `== 0` | `>= 1` baris berselisih |
| `H2` | Bebas kalender (GJ Teorema 4.1, $\gamma \le 0{,}8$): `n_calendar = 0` di seluruh `121,5M` baris & `2.430` BF | `calendar_cells` | `== 0` | `>= 1` sel |
| `H3` | Kecukupan GJ per baris: $c_1 < 4 \land c_2 \le 4 \implies n_{\text{butterfly}} = 0 \land \text{det\_neg\_R} = 0$ | `violations` | `== 0` | `>= 1` pelanggaran |
| `H4` | Sayap Lee: $c_1 > 4 \implies \text{det\_neg\_R} = 1$ | `violations` | `== 0` | `>= 1` pelanggaran |
| `H5` | Struktur waktu: (a) $\gamma \in \{0; 0{,}2; 0{,}4\}$ tertutup-ke-atas dalam $T$; (b) $\gamma = 0{,}8$ tertutup-ke-bawah | `min(prop_a, prop_b)` | `>= 0,95` | salah satu `< 0,95` |
| `H6` | Orde PDE Dupire: $\log_2(\text{err}_{\text{kasar}}/\text{err}_{\text{halus}}) \in [1{,}5; 2{,}5]$ pada `>= 10/12` | `proportion` | `>= 0,83` | `< 10/12` |
| `H7` | Kurva penguatan noise monoton turun ketat dalam $h$ pada `288` kurva | `proportion` | `>= 0,90` | `< 0,90` |
| `H8` | Kemiringan regresi $\ln\text{amp}$ atas $\ln h \in [-2{,}5; -1{,}5]$ pada `288` kurva | `proportion` | `>= 0,83` | `< 0,83` |
| `H9` | Plasebo `PLB_MIRROR`: `(..., iρ, j)` = `(..., 14-iρ, j)` pada `56,7M` pasang & `8,1M` baris swa-cermin $\rho=0$ | `mismatches` | `== 0` | `>= 1` ketidakcocokan |
| `H10` | Kemiringan regresi $\ln h^*$ atas $\ln \varepsilon \in [0{,}15; 0{,}35]$ pada `96` deret | `proportion` | `>= 0,75` | `< 0,75` |

**Syarat gagal (QNT-06):** klaim utama gagal bila (a) `!H1` atau salah satu `A1`–`A4`/`A6`/`A10` gagal; (b) `!A5` atau `!H6`; (c) `!H2`, `!H3`, atau `!H9`; (d) `!H7`.

**14 Kriteria (`K01`–`K14`, dievaluasi tunggal via `evaluate_criterion`):**
`K01` struktur & volume (`1,215e16` classified, `2,43e11` BF, `24` PDE, `92.160` noise, arsip `<= 8 MiB`, `nf=0`, `bv=0`); `K02` (`A1`, `A2`); `K03` (`A3`, `A4`); `K04` (`A5`, `A6`); `K05` (`A7`, `A8`); `K06` (`A9`, `A10`); `K07` (`H1`–`H4`); `K08` (`H5`, `H6`); `K09` (`H7`, `H8` + cek `hampa` lantai `amp >= 1e-12`); `K10` (`H9`); `K11` (`H10`); `K12` bagian unik & syarat gagal (a)–(d); `K13` detektor `hampa` & lantai SE; `K14` determinisme 2× full run, paritas worker `1/2/4/8`, `--jitless` vs JIT, `spec_sha256`, berkas `<= 60`, `1` tes, `loop_allocs = 0`, runtime `<= 5.400 s`, RSS `<= 2.048 MB`.
