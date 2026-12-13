# SPEC — `day024f` (`Onggi`, Konsep Q13: Opsi Rusia Perpetual Shepp–Shiryaev & Penghentian Optimal)

- **Proyek:** `day024f` (`Onggi`) — `projects/typescript/day024f_onggi_russian`
- **Konsep:** `Q13` (Opsi Rusia perpetual Shepp–Shiryaev, batas bebas tertutup vs numerik LCP, lebar kabur *smooth fit*, batas berjatuh tempo terhingga, dan kebijakan ambang Monte Carlo)
- **Jenis & Bahasa:** `quant` / `typescript` (`Node >= 20`, `0` dependensi runtime; hanya modul bawaan Node dan `devDependencies` terpin eksak `typescript@5.8.2`, `@types/node@22.13.10`)
- **Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56` (`UMM-01..12`, `QNT-01..19`, `TS-01..07`)
- **Tanggal WITA:** `2026-12-13`
- **Sumber Data & Seed Terkunci:** `data_source = "synthetic"`, `ONGGI_SEED = 2026121313`
- **Ambang Bonferroni Jangkar Stokastik:** `m_A = 28` (`A6`: `24` uji z, `A7`: `4` uji z), `alpha = 0,01` dua sisi, `z_crit_A = Phi^{-1}(1 - 0,01 / 56) = 3,5698814209232776` (invers normal Acklam + 2 iterasi Halley, diverifikasi di selftest).

> **Catatan Kejujuran Skala:** Jumlah sel Lapis A adalah `607.500.000.000.000.000.000` (`6,075 × 10^20`, melampaui `2^64` dan `Number.MAX_SAFE_INTEGER`). Seluruh sel **diklasifikasikan secara eksak** per baris melalui batas bebas tertutup `b*`, penghitungan indeks bilangan bulat, dan verifikasi langsung pada `±3` indeks di sekitar batas; **bukan** dievaluasi satu per satu. Verifikasi **brute force sel demi sel** dijalankan pada `243.000.000.000` sel (`2.430` jendela × `10^8` sel berurutan). Pertambahan `50.000×` terhadap `day024e` berasal dari penghalusan grid `y = ln ψ` (`Δy = 10^{-12}`), bukan peningkatan biaya komputasi `50.000×`.

---

## 1. Reduksi Shepp–Shiryaev dan Solusi Tertutup

### 1.1 Model & Penggantian Numeraire

Di bawah ukuran netral-risiko $\mathbb{Q}$, harga aset memenuhi $dX_t = (r - \delta)X_t\,dt + \sigma X_t\,dW_t$ dengan $r \ge 0$, $\delta \ge 0$, $\sigma > 0$, dan maksimum berjalan $M_t = \max(m_0, \sup_{0 \le u \le t} X_u)$ ($m_0 \ge X_0$). Imbal opsi Rusia perpetual pada waktu henti $\tau$ dengan diskonto tambahan $\lambda > 0$ adalah $e^{-(r+\lambda)\tau} M_\tau$.

Ganti ukuran ke $\widetilde{\mathbb{Q}}$ dengan numeraire $X_t$:
$$\left.\frac{d\widetilde{\mathbb{Q}}}{d\mathbb{Q}}\right|_{\mathcal{F}_t} = e^{-(r-\delta)t}\frac{X_t}{X_0} = \exp\left(\sigma W_t - \frac{\sigma^2}{2}t\right).$$
Dengan teorema Girsanov, $\widetilde{W}_t = W_t - \sigma t$ adalah gerak Brown standar di bawah $\widetilde{\mathbb{Q}}$. Definisikan peubah keadaan terpantul $\psi_t = M_t / X_t \ge 1$, serta parameter reduksi:
$$\mu = r - \delta, \qquad \beta = \lambda + \delta > 0.$$
Maka nilai ternormalisasi per satuan $X_0$ menjadi:
$$V(\psi_0) = \sup_{\tau \ge 0} \widetilde{\mathbb{E}}\left[e^{-\beta\tau}\psi_\tau\right],$$
dan di luar batas pantulan $\psi = 1$ (saat $dM_t = 0$), dengan $dX_t/X_t = (\mu + \sigma^2)\,dt + \sigma\,d\widetilde{W}_t$, lema Itô pada $1/X_t$ memberi $d(1/X_t) = (1/X_t)(-\mu\,dt - \sigma\,d\widetilde{W}_t)$. Menetapkan $\widehat{W}_t = -\widetilde{W}_t$ menghasilkan SDE terpantul di $\psi = 1$:
$$d\psi_t = -\mu\psi_t\,dt + \sigma\psi_t\,d\widehat{W}_t + dL_t,$$
dan dalam koordinat logaritmik $y_t = \ln\psi_t \ge 0$ (terpantul di $0$):
$$dy_t = -\left(\mu + \frac{\sigma^2}{2}\right)dt + \sigma\,d\widehat{W}_t + d\tilde{L}_t.$$

### 1.2 Masalah Batas Bebas dan Akar Karakteristik Stabil

Pada daerah kelanjutan $\psi \in (1, b)$:
$$\mathcal{L}V - \beta V = \frac{\sigma^2}{2}\psi^2 V''(\psi) - \mu\psi V'(\psi) - \beta V(\psi) = 0,$$
dengan syarat batas pantulan $V'(1) = 0$, pencocokan nilai $V(b) = b$, *smooth fit* $V'(b) = 1$, dan $V(\psi) = \psi$ untuk $\psi \ge b$.

Persamaan karakteristik $Q(\gamma) = \frac{\sigma^2}{2}\gamma(\gamma - 1) - \mu\gamma - \beta = 0$ memenuhi $Q(0) = -\beta < 0$ dan $Q(1) = -(\mu + \beta) = -(r + \lambda) < 0$, sehingga tepat memiliki dua akar riil $\gamma_1 < 0 < 1 < \gamma_2$.

Untuk menghindari pembatalan numerik dan menjamin invariansi reparametrisasi `PLB_REPARAM` secara bit, seluruh besaran baris dihitung **hanya** dari tripel bilangan bulat basis poin $(\mu_{\mathrm{bp}}, \beta_{\mathrm{bp}}, \sigma_{\mathrm{bp}})$ dengan $\mu_{\mathrm{bp}} = r_{\mathrm{bp}} - \delta_{\mathrm{bp}}$, $\beta_{\mathrm{bp}} = \lambda_{\mathrm{bp}} + \delta_{\mathrm{bp}}$, dan $\mu_{\mathrm{bp}} + \beta_{\mathrm{bp}} = r_{\mathrm{bp}} + \lambda_{\mathrm{bp}} > 0$:
- $p = \mu/\sigma^2 + 1/2$, $q = 2\beta/\sigma^2 > 0$, $D = \sqrt{p^2 + q}$ (via `Math.hypot(p, Math.sqrt(q))` atau bentuk stabil anti-luapan).
  - Bila $p \ge 0$: $\gamma_2 = p + D$, $\gamma_1 = -q / \gamma_2$.
  - Bila $p < 0$: $\gamma_1 = p - D$, $\gamma_2 = -q / \gamma_1$.
- Untuk $u_2 = \gamma_2 - 1 > 0$ bebas pembatalan (dari $Q(1 + u) = \frac{\sigma^2}{2}u^2 + (\frac{\sigma^2}{2} - \mu)u - (\mu + \beta) = 0$):
  - $p_1 = 1/2 - \mu/\sigma^2$, $q_1 = 2(\mu + \beta)/\sigma^2 > 0$, $D_1 = \sqrt{p_1^2 + q_1}$.
  - Bila $p_1 \le 0$: $u_2 = -p_1 + D_1$; bila $p_1 > 0$: $u_2 = q_1 / (p_1 + D_1)$.

### 1.3 Solusi Tertutup, Batas Optimal $b^*$, dan Bentuk Anti-Luapan

Dari $V(\psi) = A\psi^{\gamma_1} + B\psi^{\gamma_2}$ dengan $V(b) = b$ dan $V'(b) = 1$:
$$A = b^{1-\gamma_1}\frac{u_2}{\gamma_2 - \gamma_1}, \qquad B = b^{1-\gamma_2}\frac{1 - \gamma_1}{\gamma_2 - \gamma_1}.$$
Syarat pantulan $V'(1) = \gamma_1 A + \gamma_2 B = 0$ memberi batas bebas optimal tertutup:
$$b^* = \left(\frac{\gamma_2(1 - \gamma_1)}{\gamma_1(1 - \gamma_2)}\right)^{\frac{1}{\gamma_2 - \gamma_1}} = \left(\frac{\gamma_2(1 - \gamma_1)}{(-\gamma_1) u_2}\right)^{\frac{1}{\gamma_2 - \gamma_1}},$$
yang dihitung tanpa luapan/bawah-luapan dalam logaritma sebagai:
$$y^* = \ln b^* = \frac{\operatorname{log1p}(1/u_2) + \operatorname{log1p}(1/(-\gamma_1))}{\gamma_2 - \gamma_1} > 0, \qquad b^* = e^{y^*}.$$

Dalam koordinat tergeser $\Delta = y - y^* = \ln(\psi/b^*)$, rumus kontinuasi terperpanjang $V_{\mathrm{ext}}$ dan turunannya tidak pernah mengalami *underflow* pada $b^{1-\gamma_2}$:
$$\frac{V_{\mathrm{ext}}(e^y)}{e^y} = v_1 e^{(\gamma_1 - 1)\Delta} + v_2 e^{(\gamma_2 - 1)\Delta}, \qquad v_1 = \frac{u_2}{\gamma_2 - \gamma_1}, \; v_2 = \frac{1 - \gamma_1}{\gamma_2 - \gamma_1},$$
$$V'_{\mathrm{ext}}(e^y) = w_1 e^{(\gamma_1 - 1)\Delta} + w_2 e^{(\gamma_2 - 1)\Delta}, \qquad w_1 = \gamma_1 v_1 < 0, \; w_2 = \gamma_2 v_2 > 1,$$
$$h'(\psi) = V'_{\mathrm{ext}}(\psi) - 1.$$

### 1.4 Bukti Tanda $h'(\psi)$ dan Optimalitas Global $V_b(1)$

- **Tanda $h'(\psi)$:** Turunan kedua $h''(\psi) = V''_{\mathrm{ext}}(\psi) = \frac{1}{\psi}\left(\gamma_1(\gamma_1 - 1)v_1 (\psi/b^*)^{\gamma_1 - 1} + \gamma_2(\gamma_2 - 1)v_2 (\psi/b^*)^{\gamma_2 - 1}\right) > 0$ secara ketat untuk seluruh $\psi > 0$ karena $\gamma_1 < 0 \Rightarrow \gamma_1(\gamma_1 - 1) > 0$, $\gamma_2 > 1 \Rightarrow \gamma_2(\gamma_2 - 1) > 0$, serta $v_1, v_2 > 0$. Karena $h'(b^*) = w_1 + w_2 - 1 = 0$ dan $h'$ naik ketat, berlaku $h'(\psi) < 0$ pada $[1, b^*)$ dan $h'(\psi) > 0$ pada $(b^*, \infty)$, dengan akar sederhana di $b^*$.
- **Nilai Kebijakan Ambang $V_b(\psi)$:** Hanya memenuhi $V'_b(1) = 0$ dan $V_b(b) = b$ (untuk $b > 1$):
  $$V_b(1) = \frac{\gamma_2 - \gamma_1}{\gamma_2 e^{(\gamma_1 - 1)\ln b} + (-\gamma_1) e^{(\gamma_2 - 1)\ln b}},$$
  dan $V_b(1) = 1$ untuk $b \le 1$ (penghentian seketika di $\psi_0 = 1$). Penyebut $D(y) = \gamma_2 e^{(\gamma_1 - 1)y} + (-\gamma_1) e^{(\gamma_2 - 1)y}$ cembung ketat ($D''(y) > 0$) dengan titik stasioner tunggal $D'(y^*) = 0$, sehingga $V_b(1)$ mencapai maksimum global unik di $b = b^*$.

### 1.5 Turunan Lebar Kabur *Smooth Fit*

Pada $\psi = b^*$, $h(b^*) = V_{\mathrm{ext}}(b^*) - b^* = 0$, $h'(b^*) = 0$, dan dari ODE $(\sigma^2/2)(b^*)^2 V''(b^*) = (\mu + \beta)b^*$:
$$h''(b^*) = V''_{\mathrm{ext}}(b^*) = \frac{2(\mu + \beta)}{\sigma^2 b^*} = \frac{(1 - \gamma_1) u_2}{b^*} > 0.$$
Ekspansi Taylor $V_{\mathrm{ext}}(\psi) - \psi \approx \frac{1}{2} h''(b^*)(\psi - b^*)^2$ tidak dapat dibedakan dari galat pembulatan $4\operatorname{ulp}(\psi)$ bila $\frac{1}{2} h''(b^*)(\psi - b^*)^2 \le 4\operatorname{ulp}(b^*)$, yakni $|\psi - b^*| \le \sqrt{8\operatorname{ulp}(b^*)/h''(b^*)}$. Dalam koordinat log ($\Delta\psi \approx b^* \Delta y$), lebar prediksi zona kabur adalah:
$$\mathrm{fuzzy\_pred} = \frac{2\sqrt{8\operatorname{ulp}(b^*) / h''(b^*)}}{b^*\,\Delta y} \quad (\text{sel}).$$
Uji naif $V_{\mathrm{ext}}(\psi) \le \psi$ dibanding kelas sejati ($h' \ge 0$) dicatat sebagai `fuzzy_misclass`, sementara zona $|V_{\mathrm{ext}}(\psi) - \psi| \le 4\operatorname{ulp}(\psi)$ dicatat sebagai `fuzzy_count` (keduanya dilaporkan eksplisit).

---

## 2. Grid, ID, Subset, Jendela, dan Seleksi `S12`

### 2.1 Grid Penuh Lapis A (`607.500.000.000.000.000.000` Sel)

Urutan sumbu luar ke dalam: `r -> delta -> sigma -> lambda -> y`, seluruh parameter dari bilangan bulat basis poin dibagi `10.000`:
- `r_bp = 20 * i_r`, `i_r = 0..74` (`75` nilai, `0%`–`14,8%`)
- `delta_bp = 25 * i_d`, `i_d = 0..35` (`36` nilai, `0%`–`8,75%`)
- `sigma_bp = 40 * (i_s + 1)`, `i_s = 0..149` (`150` nilai, `0,4%`–`60%`)
- `lambda_bp = 5 * (i_l + 1)`, `i_l = 0..299` (`300` nilai, `0,05%`–`15%`)
- `y_i = i / 10^12`, `i = 0..4.999.999.999.999` (`N_y = 5 × 10^12`, `y ∈ [0; 5)`, `Δy = 10^{-12}`).

Total: `2.700` blok `(i_r, i_d)` × `45.000` baris `(i_s, i_l)` = `121.500.000` baris; `121.500.000 × 5 × 10^12 = 607.500.000.000.000.000.000` sel.
- `block_id = i_r * 36 + i_d` (`0..2.699`)
- `row_id = ((i_r * 36 + i_d) * 150 + i_s) * 300 + i_l` (`0..121.499.999`).

### 2.2 Klasifikator Eksak (`onggiRowClassify`) & Jendela Brute Force (`onggiRowBruteforce`)

- Indeks batas awal: `i_b = y* >= 5 ? N_y : clamp(Math.ceil(y* * N_y / 5), 0, N_y)` (pada mode penuh `N_y / 5 = 10^12`, jadi `Math.ceil(y* * 10^12)`).
- Verifikasi batas langsung: evaluasi `h'(e^{y_i})` pada indeks `[max(0, i_b - 3), min(N_y - 1, i_b + 3)]`; bila tanda berbeda dari `i >= i_b`, geser `i_b` ke indeks terkecil dengan `h' >= 0` dan tambah `n_boundary_fixed` sebanyak jumlah sel terkoreksi.
- `n_stop = N_y - i_b`, `n_cont = i_b`, `boundary_outside_grid = b* > e^5 ? 1 : 0`.
- **Subset Brute Force (mode penuh):** `row_id % 50.000 === 0` (`2.430` baris) × jendela `W = 10^8` indeks berurutan (`243.000.000.000` sel):
  - Bila `b* <= e^5`: `i0 = clamp(i_b - 50.000.000, 0, N_y - W)`.
  - Bila `b* > e^5`: `i0` deterministik dari `mixStreamSeed(ONGGI_SEED, 0xbf00, row_id)` pada `[0, N_y - W]`.
  - Hitungan klasifikator pada jendela `[i0, i0 + W - 1]`: `n_stop_cls_win = clamp(i0 + W - i_b, 0, W)`, `n_cont_cls_win = W - n_stop_cls_win`.

### 2.3 Grid Mini (`--mode small`)

Subgrid terkunci: `i_r ∈ {0, 5, 74}` (`r_bp ∈ {0, 100, 1480}`), `i_d ∈ {0, 4, 35}` (`delta_bp ∈ {0, 100, 875}`), `i_s ∈ {0, 49, 149}` (`sigma_bp ∈ {40, 2000, 6000}`), `i_l ∈ {0, 19, 39, 299}` (`lambda_bp ∈ {5, 100, 200, 1500}`), total `9` blok × `12` baris = `108` baris; grid `y_i = i / 10^6`, `i = 0..4.999.999` (`N_y = 5 × 10^6`). Brute force dijalankan pada seluruh `108 × 5 × 10^6 = 540.000.000` sel. Subgrid memuat baris dengan `b* <= e^5`, baris dengan `b* > e^5` (`r=0, delta=0, sigma=0,60, lambda=0,0005`), dan pasangan ekuivalen `PLB_REPARAM` (`(r_bp=100, d_bp=100, l_bp=100)` vs `(0, 0, 200)`).

### 2.4 Seleksi `S12` (Lapis B & Lapis C)

Himpunan `S_valid` = seluruh baris grid penuh dengan `1,5 <= b* <= 20,0` diurutkan naik menurut `row_id` (`|S_valid| = 54.534.802`). `S12` = elemen ke-`floor(i * (|S_valid| - 1) / 11)` untuk `i = 0..11`:
`S12 = [1500, 9609642, 19377919, 29380284, 39680447, 50343904, 61284413, 72578570, 84268281, 96239172, 108670287, 121499999]`.

---

## 3. Lapis B (Batas Bebas Numerik LCP & Jatuh Tempo Terhingga) dan Lapis C (Monte Carlo)

- **Lapis B Perpetual:** Koordinat $y \in [0, N\Delta y]$ dengan $N = \lceil \ln(4b^*)/\Delta y \rceil$, $\Delta y \in \{0,02; 0,01; 0,005; 0,0025\}$. Diskretisasi $-(\mathcal{L}_h - \beta)$ tridiagonal dengan titik hantu Neumann orde-2 $u_{-1} = u_1$ di $i = 0$, beda pusat interior, dan $u_N = e^{N\Delta y}$. Diselesaikan eksak dengan metode **Brennan–Schwartz** (divergensi residu LCP diverifikasi $\le 10^{-9}$; jika melebihi, jatuh ke PSOR toleransi `1e-14`; selftest memverifikasi Brennan–Schwartz vs PSOR hingga `<= 1e-12`). Indeks aktif pertama $i_{\mathrm{stop}}$ dengan $u_i - e^{y_i} \le 10^{-12} e^{y_i}$, lalu disempurnakan dengan interpolasi linear $g = u - e^y$ melalui dua titik lanjut terakhir $(i_{\mathrm{stop}} - 2, i_{\mathrm{stop}} - 1)$: $y_{\mathrm{num}} = y_{i_{\mathrm{stop}}-1} + \Delta y\,g_{i_{\mathrm{stop}}-1}/(g_{i_{\mathrm{stop}}-2} - g_{i_{\mathrm{stop}}-1})$, $b_{\mathrm{num}} = e^{y_{\mathrm{num}}}$.
- **Lapis B Jatuh Tempo Terhingga:** Skema implisit mundur $(I + \Delta T M)u^{k+1} = u^k$ dengan proyeksi Brennan–Schwartz, $\Delta T = 1/2.000$, $\Delta y = 0,0025$, dicatat pada $T \in \{0,25; 0,5; 1; 2; 4; 8; 16; 32; 64\}$.
- **Lapis C Monte Carlo:** Proses $y_t = \ln\psi_t$ dengan drift $m_y = -(\mu + \sigma^2/2)$, volatilitas $\sigma$, pantulan Skorokhod eksak di $0$, dan koreksi maksimum jembatan Brown pada batas atas $y^*$, langkah dasar $\Delta t = 1/2.520$. Agar horizon $T_{\max} = \ln(b^* \cdot 10^{10})/\beta$ (hingga `47.104` tahun pada $\beta = 0,0005$) tuntas deterministik tanpa melampaui anggaran waktu, dipakai langkah makro eksak $h = K\Delta t$ dengan $K = \max(1, \lfloor \min((0,06 y^*/\sigma)^2, 0,0005/\beta)/\Delta t \rfloor)$: probabilitas menyentuh $0$ dan $y^*$ sekaligus dalam satu langkah $< 4\exp(-1/(2\cdot 0,06^2)) < 10^{-60}$, sehingga pantulan Skorokhod $m_{\min} = \frac{1}{2}(\Delta B - \sqrt{\Delta B^2 - 2\sigma^2 h\ln U_1})$ dan probabilitas lintas jembatan $p_{\mathrm{hit}} = \exp(-2(y^* - y)(y^* - y_{\mathrm{end}})/(\sigma^2 h))$ eksak hingga presisi mesin dan galat diskonto per langkah $\le 2\times 10^{-4}$ (tercatat di Deviasi).
  - Konvergensi: `12` baris `S12` × `n ∈ {4.096; 16.384; 65.536}` × `16` aliran seed independen = `576` run (`sd_n` antar `16` seed, `slope` regresi `ln sd_n` atas `ln n`).
  - Jangkar `A6`: `12` baris `S12` × `2` titik awal $\psi_0 \in \{1; (1+b^*)/2\}$ × `10^6` lintasan (`24` uji z).

---

## 4. Checksum Pohon Deterministik dan Arsip `.csv.gz`

- **FNV-1a 64-bit** (offset `0xcbf29ce484222325`, prima `0x100000001b3`) dengan pasangan `Uint32` (`src/treehash.ts`), `double` diformat sebagai 16 digit heksadesimal bit IEEE-754 big-endian (`DataView`; `-0.0` dinormalisasi ke `+0.0`).
- **Rekaman kanonik per baris Lapis A:** `row_id|gamma1_hex|gamma2_hex|b_star_hex|n_stop|n_boundary_fixed|boundary_outside_grid`.
- **Rekaman kanonik `PLB_REPARAM` (tanpa `row_id`):** `gamma1_hex|gamma2_hex|b_star_hex|n_stop|n_boundary_fixed|boundary_outside_grid`.
- **Digest blok:** FNV-1a atas barisan digest baris (8 byte big-endian) dalam urutan `row_id`. `layer_a_digest` = FNV-1a atas `2.700` digest blok berurut `block_id`. `bruteforce_digest`, `layer_b_digest`, `layer_c_digest` dihitung analog menurut urutan ID. `grid_checksum_fnv1a` = FNV-1a atas `[layer_a_digest, bruteforce_digest, layer_b_digest, layer_c_digest]` (32 byte big-endian).
- **Arsip `.csv.gz`:** dibuat dengan `zlib.gzipSync(buf, { level: 9 })` dan 4 byte header `MTIME` (offset 4..7) dinolkan (`0x00000000`).

---

## 5. Jangkar (`A1`–`A10`), Hipotesis (`H1`–`H10`), Bagian Unik, dan Kriteria (`K01`–`K14`)

### Jangkar `A1`–`A10`

| ID | Pengukuran | Toleransi | `method` |
|---|---|---|---|
| `A1` | Maks residu relatif akar karakteristik & identitas Vieta pada seluruh `121.500.000` baris | `1e-12` | `exact` |
| `A2` | Maks `|V(b*)/b* - 1|`, `|V'(b*) - 1|`, `|V'(1)|` pada seluruh `121.500.000` baris | `1e-11` | `exact` |
| `A3` | Maks residu PDE pada `9` titik merata di `[1, b*]` setiap baris ke-`50` (`2.430.000` baris) | `1e-10` | `analytic` |
| `A4` | Maks `|b_Brent/b* - 1|` (akar Brent independen `V'(1; b) = 0`) setiap baris ke-`50` | `1e-12` | `independent_method` |
| `A5` | Maks `|b_num - b*| / (b* Δy)` pada resolusi terhalus `Δy = 0,0025`, `12` baris `S12` | `2,0` | `independent_method` |
| `A6` | Maks `|z|` MC kebijakan ambang (`10^6` lintasan) vs `V(ψ_0)` tertutup (`24` uji) | `z_crit_A = 3,5698814209232776` | `independent_method` |
| `A7` | PRNG vektor tetap, maks `|z|` (`4` uji) `<= z_crit_A`, dan `--jitless` vs JIT identik | `z_crit_A = 3,5698814209232776` | `exact` |
| `A8` | Selisih akumulasi `BigInt` (`607.500.000.000.000.000.000` & `10.000` uji string desimal) | `0` | `exact` |
| `A9` | Plasebo urutan `PLB_ORDER` (`27` blok acak + grid mini) | `0` | `exact` |
| `A10` | Maks `|∂V_b(1)/∂b|` di `b = b*` via complex-step (`h = 1e-30`) setiap baris ke-`50` | `1e-10` | `analytic` |

### Hipotesis `H1`–`H10` (Falsifier Terkunci)

| ID | Klaim (Arah) | Statistik | Ambang | Falsifier |
|---|---|---|---|---|
| `H1` | Klasifikator vs brute force (`2.430` jendela = `243e9` sel) | jendela berselisih | `= 0` | `>= 1` |
| `H2` | Dominansi `V_ext(ψ_i) >= ψ_i - 4 ulp(ψ_i)` pada semua sel BF | pelanggaran | `= 0` | `>= 1` |
| `H3` | `b*` turun ketat dalam `λ` (`405.000` deret `(r, δ, σ)`) | proporsi | `= 1,0` | `< 1,0` |
| `H4` | `b*` naik dalam `σ` (`810.000` deret `(r, δ, λ)`) | proporsi | `>= 0,99` | `< 0,99` |
| `H5` | Orde konvergensi batas bebas numerik `∈ [0,8; 2,2]` (`12` baris `S12`) | proporsi | `>= 10/12` | `< 10/12` |
| `H6` | `b_T` tak turun atas `9` tenor dan `b_T <= b* + 2 b* Δy` (`12` baris `S12`) | proporsi | `>= 10/12` | `< 10/12` |
| `H7` | Lebar kabur: `fuzzy_misclass / fuzzy_pred ∈ [1/3; 3]` | proporsi jendela bermuatan `b*` | `>= 0,90` | `< 0,90` |
| `H8` | Optimalitas global `V_b(1) <= V_{b*}(1)(1 + 1e-13)` (`31` ambang, `121,5M` baris) | pelanggaran | `= 0` | `>= 1` |
| `H9` | Plasebo `PLB_REPARAM`: triple `(μ_bp, β_bp, σ_bp)` sama ⇒ rekaman bit-identik | kelas berselisih | `= 0` | `>= 1` |
| `H10` | Konvergensi MC: `slope ∈ [-0,70; -0,30]` (`12` baris `S12`) | proporsi | `>= 10/12` | `< 10/12` |

### Syarat Gagal Utama (`K12`, QNT-06)

Klaim utama **gagal** (`main_claim_failed = true`) bila salah satu terpenuhi:
- `(a)` `H1` gagal atau salah satu jangkar `A1`–`A4`, `A10` gagal;
- `(b)` `A5` melampaui toleransi grid (`> 2`) atau `H5` gagal;
- `(c)` `H8` gagal, `H2` gagal, atau `H9` gagal;
- `(d)` `A6` gagal atau `H10` gagal.

### Pengukuran Proksi `loop_allocs` (`K14`) dan Detektor `hampa` (`K13`)

- `loop_allocs`: jumlah peristiwa GC yang direkam oleh `PerformanceObserver({ entryTypes: ['gc'] })` (serta selisih `process.memoryUsage().heapUsed`) selama eksekusi loop panas grid mini setelah `globalThis.gc()` eksplisit (`--expose-gc`); target `0` peristiwa (proksi Node/V8).
- `hampa`: dipicu oleh `evaluateCriterion` bila `se < 1e-12`, `|t_stat| > 1e3`, atau `|cohen_d| > 50`, dicatat di `vacuous_flags` dan tidak ditimpa.
- Batas kinerja `K14`: runtime total `<= 5.400 s` (`4` worker), puncak RSS `<= 2.048 MB`, berkas terlacak `<= 60`, tepat `1` tes (`tests/selftest.test.ts`), `loop_allocs = 0`, paritas worker `1/2/4/8`, `--jitless` vs JIT, dan Run 1 vs Run 2 bit-identik.
