# SPEC — `day024g` (`Xunhuan`, Konsep Q45: Perdagangan OU Optimal Leung–Li & Ambang Likuidasi)

- **Proyek:** `day024g` (`Xunhuan`) — `projects/typescript/day024g_xunhuan_leungli`
- **Konsep:** `Q45` (Likuidasi optimal Leung–Li pada proses Ornstein–Uhlenbeck dengan biaya transaksi: solusi fundamental integral $\tilde{F}$, ambang semi-tertutup $b^*$ per kelas tak berdimensi, invariansi lokasi-skala, verifikasi brute force Taylor lokal, lebar kabur *smooth fit*, LCP numerik, dan kebijakan ambang Monte Carlo)
- **Jenis & Bahasa:** `quant` / `typescript` (`Node >= 20`, `0` dependensi runtime; hanya modul bawaan Node dan `devDependencies` terpin eksak `typescript@5.8.2`, `@types/node@22.13.10`)
- **Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56` (`UMM-01..12`, `QNT-01..19`, `TS-01..07`)
- **Tanggal WITA:** `2026-12-13`
- **Sumber Data & Seed Terkunci:** `data_source = "synthetic"`, `XUNHUAN_SEED = 2026121345`
- **Ambang Bonferroni Jangkar Stokastik:** `m_A = 28` (`A6`: `24` uji z, `A7`: `4` uji z), `alpha = 0,01` dua sisi, `z_crit_A = Phi^{-1}(1 - 0,01 / 56) = 3,5698814209232776` (invers normal Acklam + 2 iterasi Halley, diverifikasi di selftest).

> **Catatan Kejujuran Skala:** Jumlah sel Lapis A adalah `30.375.000.000.000.000.000.000.000` (`3,0375 × 10^{25}`, melampaui $2^{64}$ dan `Number.MAX_SAFE_INTEGER`): `22.500` kelas tak berdimensi $(\kappa, \hat{c})$ × `1.350.000` penempatan lokasi-skala $(\theta, s)$ = `30.375.000.000` baris × $10^{15}$ titik $x$ per baris. Ambang tak berdimensi $z^*$ diselesaikan sekali per kelas lalu dipetakan ke setiap baris lewat invariansi lokasi-skala eksak $b^* = \theta + z^*/s$ (`rows_share_class_solution = true`); setiap baris diklasifikasikan secara eksak lewat indeks bilangan bulat + verifikasi langsung $\pm 3$ indeks dan dialirkan sebagai rekaman biner 16 byte ke digest FNV-1a blok (`BigInt` di luar hot-loop). **Tidak seluruh $3,0375 \times 10^{25}$ sel dievaluasi satu per satu.** Verifikasi **brute force sel demi sel** dijalankan pada subset `243.000.000.000` sel (`2.430` jendela × $10^8$ sel). Pertambahan `50.000×` dari `day024f` berasal dari kisi lebih halus ($\Delta x = 10^{-15}$) dan sumbu penempatan $(\theta, s)$, bukan kenaikan biaya komputasi `50.000×`. Cakupan model hanya **ambang keluar (likuidasi)**; ambang masuk dan *stop-loss* tidak dikerjakan (batas model).

---

## 1. Reduksi Tak Berdimensi OU Leung–Li dan Solusi Fundamental

### 1.1 Masalah Penghentian Optimal & Generator

Proses harga aset mengikuti Ornstein–Uhlenbeck:
$$dX_t = \mu(\theta - X_t)\,dt + \sigma\,dB_t, \qquad \mu > 0, \; \sigma > 0,$$
dengan laju diskonto $r > 0$ dan biaya transaksi penjualan $c \in \mathbb{R}$. Nilai fungsi likuidasi optimal adalah:
$$V(x) = \sup_{\tau \ge 0} \mathbb{E}_x\!\left[e^{-r\tau}(X_\tau - c)\right],$$
dengan operator generator infinitesimal $(\mathcal{L} - r)u = \frac{\sigma^2}{2}u''(x) + \mu(\theta - x)u'(x) - r u(x)$.

### 1.2 Reduksi Tak Berdimensi dan Kaitan $D_{-\kappa}$

Definisikan skala presisi, koordinat tak berdimensi, diskonto relatif, dan biaya ternormalisasi:
$$s = \sqrt{\frac{2\mu}{\sigma^2}} > 0, \qquad z = s(x - \theta), \qquad \kappa = \frac{r}{\mu} > 0, \qquad \hat{c} = s(c - \theta).$$
Untuk $\tilde{u}(z) = u(\theta + z/s)$ berlaku $\frac{\sigma^2}{2}s^2 = \mu$, sehingga $(\mathcal{L} - r)u = 0$ tereduksi menjadi ODE tak berdimensi:
$$\tilde{u}''(z) - z\tilde{u}'(z) - \kappa\tilde{u}(z) = 0.$$
Solusi fundamental positif yang naik ketat (dan meluruh ke $0$ saat $z \to -\infty$) berbentuk integral:
$$\tilde{F}(z) = \int_0^\infty u^{\kappa - 1} \exp\!\left(zu - \frac{u^2}{2}\right)du, \qquad \tilde{F}^{(j)}(z) = \int_0^\infty u^{\kappa - 1 + j} \exp\!\left(zu - \frac{u^2}{2}\right)du \quad (j \ge 0).$$
Integrasi parsial memberi $\tilde{F}''(z) - z\tilde{F}'(z) = \int_0^\infty u^\kappa (-\frac{d}{du} e^{zu - u^2/2})\,du = [-u^\kappa e^{zu - u^2/2}]_0^\infty + \kappa\tilde{F}(z) = \kappa\tilde{F}(z)$ (suku batas nol untuk $\kappa > 0$). Dalam notasi fungsi silinder parabolik Whittaker $D_{-\kappa}$, berlaku identitas $\tilde{F}(z) = \Gamma(\kappa)\,e^{z^2/4}\,D_{-\kappa}(-z)$. Untuk $\kappa = 1$, diperoleh bentuk tertutup $\tilde{F}(z) = \sqrt{2\pi}\,e^{z^2/2}\,\Phi(z)$.

### 1.3 Bukti Keberadaan, Ketunggalan $z^*$, Optimalitas, dan Tanda $h'(x)$

- **Syarat batas bebas & *smooth fit*:** Di daerah kelanjutan $x < b^*$, $V(x) = A\tilde{F}(s(x - \theta))$. Pencocokan nilai $V(b^*) = b^* - c$ dan *smooth fit* $V'(b^*) = 1$ dengan $z^* = s(b^* - \theta)$ menghasilkan:
  $$G(z^*) := \tilde{F}(z^*) - (z^* - \hat{c})\tilde{F}'(z^*) = 0, \qquad z^* > \hat{c}, \qquad b^* = \theta + \frac{z^*}{s}.$$
- **Keberadaan & ketunggalan:** Karena $\tilde{F}^{(j)}(z) > 0$ untuk seluruh $z \in \mathbb{R}$ dan $j \ge 0$, berlaku $G(\hat{c}) = \tilde{F}(\hat{c}) > 0$ dan $G'(z) = -(z - \hat{c})\tilde{F}''(z) < 0$ secara ketat untuk seluruh $z > \hat{c}$. Saat $z \to +\infty$, $\tilde{F}'(z)/\tilde{F}(z) \sim z$, sehingga $(z - \hat{c})\tilde{F}'(z)/\tilde{F}(z) \sim z^2 \to +\infty$ dan $G(z) \to -\infty$. Maka terdapat tepat satu akar $z^* > \hat{c}$.
- **Optimalitas global $z^*$:** Untuk sembarang ambang $b > c$ ($z = s(b - \theta) > \hat{c}$), nilai kebijakan ambang di $x < b$ sebanding dengan $J(z) = (z - \hat{c}) / \tilde{F}(z)$, dengan $\frac{d}{dz}\ln J(z) = \frac{G(z)}{(z - \hat{c})\tilde{F}(z)}$ positif pada $(\hat{c}, z^*)$ dan negatif pada $(z^*, \infty)$. Jadi $z^*$ adalah pemaksimal global unik $J(z)$ dan $b^*$ memaksimalkan $(b - c)/F(b)$.
- **Tanda $h'(x) = V'_{\mathrm{ext}}(x) - 1$:** Ekstensi nilai kelanjutan $V_{\mathrm{ext}}(x) = (b^* - c)\tilde{F}(s(x-\theta))/\tilde{F}(z^*)$ memiliki turunan kedua $V''_{\mathrm{ext}}(x) = s^2(b^* - c)\tilde{F}''(z)/\tilde{F}(z^*) > 0$ di seluruh $\mathbb{R}$. Karena $h'(b^*) = 0$ dan $h''(x) > 0$ ketat, maka $h'(x) < 0$ pada $(-\infty, b^*)$ dan $h'(x) > 0$ pada $(b^*, +\infty)$, dengan akar sederhana tunggal di $b^*$.

### 1.4 Kuadratur Gauss–Kronrod Adaptif Anti-Luapan & Taylor Lokal Brute Force

- **Kuadratur (`quadrature.ts`, `ou_fundamental.ts`):** Untuk $\alpha = \kappa + j > 0$ dan pergeseran skala $S(z) = \max(0, \frac{1}{2}z^2)$, dihitung $\tilde{F}^{(j)}_{\mathrm{sc}}(z) = e^{-S(z)}\tilde{F}^{(j)}(z) = I_1 + I_2$ dengan titik potong $u_0 = \min(1, 2 / (1 + \max(0, -z)))$:
  1. Pada $[0, u_0]$, substitusi $u = t^{1/\alpha}$ menghilangkan singularitas $u^{\alpha - 1}$ (saat $\alpha < 1$): $I_1 = \frac{1}{\alpha}\int_0^{u_0^\alpha} \exp(z t^{1/\alpha} - \frac{1}{2}t^{2/\alpha} - S(z))\,dt$.
  2. Pada $[u_0, u_{\max}]$, titik puncak $u_{\mathrm{peak}} = \frac{1}{2}(z + \sqrt{z^2 + 4\max(0, \alpha - 1)})$, batas atas $u_{\max} = \max(u_0 + 2, u_{\mathrm{peak}} + 11)$ (untuk $z \ge -1$) atau $\max(u_0 + 1, \min(u_{\mathrm{peak}} + 11, 48/|z| + 2))$ (untuk $z < -1$), dipecah di $u_{\mathrm{peak}}$ bila $u_0 < u_{\mathrm{peak}} < u_{\max}$.
  Setiap segmen diintegrasikan dengan Gauss–Kronrod 7/15 adaptif pada toleransi relatif `1e-14` (maks kedalaman `18`).
- **Sisa Taylor Lokal Brute Force:** Pada jendela $W = 10^8$ sel ($\Delta x = 10^{-15}$, setengah lebar $|\Delta x_{\max}| = 5\times 10^{-8}$), maksimum $s = 450$ menghasilkan $|\Delta z| = |z_i - z_0| \le 2,25 \times 10^{-5}$. Dengan polinomial Taylor berpusat di $z_0$ sampai orde $5$ untuk $V_{\mathrm{ext}}$ dan orde $4$ untuk $h'$, galat sisa relatif $|\Delta z|^5 \tilde{F}^{(6)}/(5!\,\tilde{F}') \le (2,25\times 10^{-5})^5 \cdot O(10) / 120 < 10^{-24} \ll 10^{-20}$ (jauh di bawah presisi IEEE-754 `2,2e-16`).
- **Prediksi Lebar Kabur *Smooth Fit*:** Karena $V_{\mathrm{ext}}(b^*) = b^* - c$, $V'_{\mathrm{ext}}(b^*) = 1$, dan $V''_{\mathrm{ext}}(b^*) = s(z^* - \hat{c})\tilde{F}''(z^*)/\tilde{F}(z^*) > 0$, deret Taylor $V_{\mathrm{ext}}(x) - (x - c) \approx \frac{1}{2}V''_{\mathrm{ext}}(b^*)(x - b^*)^2$ tidak terbedakan dari pembulatan $4\operatorname{ulp}(b^*)$ sepanjang:
  $$\mathrm{fuzzy\_pred} = \frac{2\sqrt{8\operatorname{ulp}(b^*) / V''_{\mathrm{ext}}(b^*)}}{\Delta x} \quad (\text{sel}).$$
  Pada brute force dicatat ketiganya: `fuzzy_count` ($|V_{\mathrm{ext}} - (x - c)| \le 4\operatorname{ulp}(\max(|V_{\mathrm{ext}}|, |x - c|))$), `fuzzy_misclass` (uji naif $V_{\mathrm{ext}} \le x - c$ vs kelas sejati $h' \ge 0$), dan `fuzzy_misclass_left` (hanya sisi $x < b^*$).

---

## 2. Grid, ID, Subset, Jendela, dan Seleksi `S12`

### 2.1 Grid Penuh Lapis A (`30.375.000.000.000.000.000.000.000` Sel)

Urutan sumbu luar ke dalam `κ -> ĉ -> θ -> s -> x` (seluruhnya bilangan bulat dibagi konstanta):
- `i_κ = 0..149`: $\kappa = (i_\kappa + 1) / 100 \in [0,01; 1,50]$ (`150`)
- `i_ĉ = 0..149`: $\hat{c} = (i_{\hat{c}} - 75) / 25 \in [-3,00; 2,96]$ (`150`)
- `i_θ = 0..1499`: $\theta = (i_\theta - 750) / 1.500 \in [-0,5; 0,499333\dots]$ (`1.500`)
- `i_s = 0..899`: $s = (i_s + 1) / 2 \in [0,5; 450,0]$ (`900`)
- `i = 0..N-1`, $N = 10^{15}$: $x_i = (2i - (N - 1)) / (2N) \in (-0,5; 0,5)$, $\Delta x = 10^{-15}$.

ID: `class_id = i_κ * 150 + i_ĉ` (`0..22.499`), `block_id = class_id * 1.500 + i_θ` (`0..33.749.999`), `row_id = block_id * 900 + i_s` (`0..30.374.999.999 < 2^{53}`). Realisasi fisik baku: $\mu = 1$, $\sigma^2 = 2/s^2$, $r = \kappa$, $c = \theta + \hat{c}/s$.

### 2.2 Klasifikator Eksak, Rekaman Biner 16 Byte, dan Subset Brute Force

- Klasifikator (`xunhuanRowClassify`): $b^* = \theta + z^*_{\mathrm{kelas}} / s$, $i^* = \mathrm{clamp}(\lceil (2N b^* + N - 1)/2 \rceil, 0, N)$, verifikasi langsung predikat `fl(x_k) >= b*` pada $\pm 3$ indeks sekitar $i^*$ (`n_boundary_fixed`), `n_sell = N - i*`, `n_hold = i*`, `boundary_outside_grid = (b* <= x_0 || b* >= x_{N-1}) ? 1 : 0`.
- Rekaman biner per baris (`16` byte): `n_sell` 64-bit unsigned big-endian (8 byte: `hi32`, `lo32`) diikuti bit IEEE-754 `float64` big-endian dari `b*` (8 byte, `-0` dinormalisasi ke `+0`), dialirkan langsung ke FNV-1a 64-bit blok.
- **Subset Brute Force (`full`):** `row_id % 12.500.000 === 0` (`2.430` baris) × jendela $W = 10^8$ indeks berurutan (`243.000.000.000` sel), berpusat di $i^*$ bila $b^* \in (x_0, x_{N-1})$ (dipotong ke $[0, N - W]$) atau posisi deterministik `deriveStreamSeed(XUNHUAN_SEED, 0xbf00, row_id)` bila di luar kisi.

### 2.3 Grid Mini (`--mode small`)

Subgrid terkunci: `i_κ ∈ {0, 49, 149}` ($\kappa \in \{0,01; 0,50; 1,50\}$), `i_ĉ ∈ {0, 75, 149}` ($\hat{c} \in \{-3,00; 0,00; 2,96\}$), `i_θ ∈ {0, 750, 1499}`, `i_s ∈ {0, 1, 99, 899}` ($s \in \{0,5; 1,0; 50,0; 450,0\}$), dengan $N = 2 \times 10^6$ (`9` kelas, `27` blok, `108` baris, `216.000.000` sel; seluruh `108` baris dievaluasi brute force).

### 2.4 Seleksi `S12` (Lapis B & Lapis C)

`S_valid` = seluruh kelas dengan $\kappa \ge 0,05$ (`i_κ >= 4`) dan $z^* \in [0,2; 3,0]$ diurutkan menurut `class_id` (`|S_valid| = 15.128`). `S12` = elemen ke-`floor(i * (|S_valid| - 1) / 11)`, $i = 0..11$:
`S12 = [600, 2067, 3534, 5122, 6881, 8828, 10913, 13120, 15382, 17684, 20082, 22492]`.

---

## 3. Lapis B (LCP Numerik) dan Lapis C (Monte Carlo Kebijakan Ambang)

- **Lapis B:** Pada $z \in [z_{\min}, z_{\max}]$ dengan $z_{\min} = \hat{c} - 6$, $z_{\max} = z^* + 4$, $\theta = 0$, $s = 1$, diskretisasi beda pusat tridiagonal untuk $-V'' + z V' + \kappa V \ge 0$, $V \ge z - \hat{c}$, syarat batas kiri $V(z_{\min}) = V_{\mathrm{ext}}(z_{\min})$ (sumber galat batas kiri tercatat) dan kanan $V(z_{\max}) = z_{\max} - \hat{c}$. Matriks-M tridiagonal ketat ($|z|\Delta z / 2 < 1$) diselesaikan eksak dengan Brennan–Schwartz $O(N)$ (diverifikasi silang terhadap PSOR `1e-14` di selftest); indeks aktif pertama $i_{\mathrm{stop}}$ disempurnakan dengan interpolasi sekan linear $u - (z - \hat{c})$ melalui $(i_{\mathrm{stop}} - 2, i_{\mathrm{stop}} - 1)$. Resolusi $\Delta z \in \{0,02; 0,01; 0,005; 0,0025\}$.
- **Lapis C:** Proses OU tak berdimensi $dZ_t = -Z_t\,dt + \sqrt{2}\,dB_t$ dengan transisi eksak $Z_{t+h} = Z_t e^{-h} + \sqrt{1 - e^{-2h}}\,\xi$, langkah dasar $\Delta t = 1/2.520$, koreksi lintas jembatan Brown $p_{\mathrm{hit}} = \exp(-(z^* - Z_n)(z^* - Z_{n+1})/h)$, dan langkah makro bertingkat eksak $h = K\Delta t$ ($K \in \{1, 4, 16, 64, 256\}$ hanya bila $z^* - Z_t \ge 7,0\sqrt{2K\Delta t}$ dan $t + K\Delta t \le T_{\max}$, sehingga peluang menyentuh $z^*$ pada langkah makro $< 3\times 10^{-12}$, transisi OU tetap eksak secara distribusi tanpa galat diskonto pada langkah non-berhenti, dan di dekat batas selalu $K = 1$). Horizon $T_{\max} = \max(1, \ln(\max(1, z^* - \hat{c}) \cdot 10^{10}) / \kappa)$; lintasan belum berhenti pada $T_{\max}$ diberi imbal `0` (dicatat `trunc_count`, `trunc_bias_bound`). Titik awal $z_0 \in \{\hat{c} - 1, (\hat{c} + z^*)/2\}$; konvergensi `12 × 3 × 16 = 576` run ($n \in \{4.096; 16.384; 65.536\}$) + jangkar `A6` `24` run (`1.000.000` lintasan).

---

## 4. Jangkar `A1`–`A10`, Hipotesis `H1`–`H10`, Bagian Unik, dan Syarat Gagal

### 4.1 Jangkar `A1`–`A10`

| ID | Pengukuran | Toleransi | `method` |
|---|---|---|---|
| `A1` | $\max |\tilde{F}'' - z\tilde{F}' - \kappa\tilde{F}| / \max(1, |\tilde{F}|)$ di `9` titik $z \in [\hat{c}-3; z^*+1]$ atas `22.500` kelas | `1e-10` | `analytic` |
| `A2` | $\max(|\tilde{F}(z^*) - (z^*-\hat{c})\tilde{F}'(z^*)|/\tilde{F}(z^*), |V'(b^*) - 1|)$ atas `22.500` kelas | `1e-12` | `exact` |
| `A3` | Kuadratur $\tilde{F}$ vs RK45 Dormand–Prince dari asimtotik kiri $z_0 = -22$ pada `9` titik per kelas, tiap kelas ke-`10` (`2.250` kelas) | `1e-9` | `independent_method` |
| `A4` | $\max |z^*_{\mathrm{Brent}} - z^*_{\mathrm{golden}}|$ maksimisasi $\ln(z - \hat{c}) - \ln\tilde{F}(z)$ atas `22.500` kelas | `1e-7` | `independent_method` |
| `A5` | $\max |z_{\mathrm{num}} - z^*| / \Delta z$ pada $\Delta z = 0,0025$ atas `12` kelas `S12` | `2,0` sel | `independent_method` |
| `A6` | $\max |z_{\mathrm{MC}}|$ atas `12 × 2 = 24` uji jangkar `10^6` lintasan | `z_crit_A ≈ 3,5699` | `independent_method` |
| `A7` | PRNG vektor tetap + $\max |z|$ `4` momen uniform/normal + `--jitless` vs JIT identik | `z_crit_A ≈ 3,5699` | `exact` |
| `A8` | `BigInt` $n_{\mathrm{sell}} + n_{\mathrm{hold}} = 10^{15}$, total `30375000000000000000000000`, `10.000` uji string desimal independen | `0` selisih | `exact` |
| `A9` | Plasebo `PLB_ORDER`: `270` blok (`block_id % 125.000 === 0`) urutan teracak & worker berbeda | `0` selisih | `exact` |
| `A10` | Invariansi lokasi-skala `1.000` baris (`row_id % 30.375.000 === 0`): $b^*$ fisik langsung vs $\theta + z^*/s$ | `1e-11` | `independent_method` |

### 4.2 Hipotesis `H1`–`H10`

| ID | Klaim & Arah | Ambang | Falsifier |
|---|---|---|---|
| `H1` | Klasifikator vs brute force (`2.430` jendela): $|n_{\mathrm{sell}} - n_{\mathrm{sell,bf}}| \le 2$ & tiap sel beda berjarak $\le 2\Delta x$ dari $b^*$ | `0` jendela melanggar | `>= 1` |
| `H2` | Dominansi: $V_{\mathrm{ext}}(x_i) \ge (x_i - c) - 4\operatorname{ulp}$ pada seluruh sel brute force `tahan` | `0` pelanggaran | `>= 1` |
| `H3` | $z^*$ naik ketat dalam $\hat{c}$ pada tiap $\kappa$ (`150` deret) | `0` pelanggaran | `>= 1` |
| `H4` | $z^*$ turun dalam $\kappa$ pada tiap $\hat{c}$ (`150` deret) | proporsi `>= 0,99` | `< 0,99` |
| `H5` | Orde konvergensi LCP: kemiringan $\ln|z_{\mathrm{num}} - z^*|$ atas $\ln\Delta z \in [0,8; 2,2]$ | `>= 10/12` | `< 10/12` |
| `H6` | Optimalitas global: $(b - c)/F(b)$ maksimum di $b^*$ atas `61` ambang $z^* + 0,05j$ ($j=-30..30$, $z > \hat{c}$), tol rel `1e-13`, `22.500` kelas | `0` pelanggaran | `>= 1` |
| `H7` | Lebar kabur *smooth fit*: `fuzzy_misclass / fuzzy_pred ∈ [1/3; 3]` pada jendela BF bermuat $b^*$ | proporsi `>= 0,90` | `< 0,90` |
| `H8` | Konsistensi penempatan: `n_sell` monoton dalam $s$ berarah $\mathrm{sign}(z^*)$ pada `33.750.000` deret `(kelas, θ)` | proporsi `>= 0,999` | `< 0,999` |
| `H9` | Plasebo `PLB_TIMESCALE` ($\mu=2, \sigma^2=4/s^2, r=2\kappa$): `κ, s, b*, n_sell` identik bit pada `30.375.000` baris (`row_id % 1000 === 0`) | `0` selisih | `>= 1` |
| `H10` | Konvergensi MC: `slope ∈ [-0,70; -0,30]` | `>= 10/12` | `< 10/12` |

### 4.3 Bagian Unik & Syarat Gagal (QNT-06)

Bagian unik mencakup (1) atlas $3,0375\times 10^{25}$ sel, (2) verifikasi brute force $2,43\times 10^{11}$ sel, (3) uji optimalitas `H6`, (4) lebar kabur *smooth fit*, dan (5) enam besaran "diukur, bukan hipotesis". **Klaim utama gagal** (`main_claim_failed = true`) bila salah satu berlaku:
- `(a)` `H1` gagal atau salah satu dari `A1`–`A4`, `A10` gagal;
- `(b)` `H6` gagal, atau `A5`/`H5` gagal;
- `(c)` `H2` atau `H9` gagal;
- `(d)` `A6` atau `H10` gagal.

### 4.4 Aturan Digest Pohon Deterministik

1. `block_digest[b]` = FNV-1a 64-bit atas `900` rekaman biner 16 byte berurut `i_s = 0..899`.
2. `layer_a_digest` = FNV-1a 64-bit atas `33.750.000` digest blok (8 byte big-endian masing-masing) dalam urutan `block_id` naik.
3. `class_digest`, `bruteforce_digest`, `layer_b_digest`, `layer_c_digest` = FNV-1a 64-bit atas rekaman teks kanonik (integer desimal + IEEE-754 heksadesimal big-endian) dalam urutan ID naik.
4. `grid_checksum_fnv1a` = FNV-1a 64-bit atas kelima digest 8-byte big-endian (`layer_a_digest`, `class_digest`, `bruteforce_digest`, `layer_b_digest`, `layer_c_digest`) berurutan.
5. `loop_allocs`: diukur lewat proksi `PerformanceObserver({ entryTypes: ['gc'] })` dan selisih `process.memoryUsage().heapUsed` pasca-`gc()` selama hot-loop grid mini (`--expose-gc`), target `0` peristiwa GC.
