# SPEC — `day024c` Hanok (Q40: Prepayment PSA 4,86 Juta Sel, OAS Hull–White, Konveksitas Negatif, dan Punuk Biaya Opsi MBS)

- **Versi standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Konsep:** Q40 — Sekuritas pass-through KPR (MBS) beserta strip IO/PO: (i) mesin arus kas PSA deterministik atas `4.860.000` sel (`50×` skala sim terbesar `97.200`), (ii) OAS, Z-spread, biaya opsi, durasi/konveksitas efektif, dan strip IO/PO di bawah suku bunga stokastik Hull–White satu faktor dengan simulasi eksak dan prepayment refinancing S-curve serta burnout (`810` sel), dan (iii) uji konvergensi Monte Carlo (`12` sel × `3` ukuran × `16` seed).
- **Seed tetap:** `2026121340` (`data_source: "synthetic"`, tanpa jaringan).
- **PRNG:** `SplitMix64` menginisialisasi `xoshiro256++` per aliran; normal standar dengan metode polar Marsaglia buatan sendiri; kontraksi FMA pada titik ambang/hash dibungkus `//go:noinline` (`MulNoFMA`).

## 1. Lapis A: Arus Kas PSA Deterministik (`4.860.000` Sel)

Pool bersaldo awal $B_0 = 1$, kupon kotor tahunan $c$ (WAC), biaya servis $s$ (kupon bersih investor $c - s$), jangka $\mathrm{term} \in \{180, 360\}$ bulan, umur awal $\mathrm{age}$ bulan, sisa jangka $n = \mathrm{term} - \mathrm{age}$. Untuk bulan $i = 1, \dots, n$, $r = c/12$:

1. **Faktor anuitas (tabel per $(c, k)$, $k = 1 \dots 360$):**
   $$F(c, k) = \frac{r}{1 - (1 + r)^{-k}}, \qquad \mathrm{pay}_i = B_{i-1} F(c, n - i + 1)$$
2. **Pokok terjadwal:** $\mathrm{sched}_i = \mathrm{pay}_i - B_{i-1} r$.
3. **Pelunasan dipercepat PSA (tabel SMM per $(\mathrm{PSA}, \mathrm{age}+i)$):**
   $$\mathrm{CPR}_i = \min\!\left(\frac{\mathrm{age}+i}{30}, 1\right) \cdot 0{,}06 \cdot \frac{\mathrm{PSA}}{100}, \qquad \mathrm{SMM}_i = 1 - (1 - \mathrm{CPR}_i)^{1/12}$$
   $$\mathrm{pre}_i = (B_{i-1} - \mathrm{sched}_i)\,\mathrm{SMM}_i$$
4. **Bunga investor, arus kas, dan saldo:**
   $$\mathrm{int}_i = B_{i-1}\frac{c - s}{12}, \qquad \mathrm{CF}_i = \mathrm{int}_i + \mathrm{sched}_i + \mathrm{pre}_i, \qquad B_i = B_{i-1} - \mathrm{sched}_i - \mathrm{pre}_i$$
5. **Harga dan metrik pada yield majemuk bulanan $y$ (tabel diskonto $(1 + y/12)^{-i}$ untuk $y$, $y \pm 1\,\mathrm{bp}$):**
   - `price`: $P(y) = \sum_{i=1}^n \mathrm{CF}_i (1 + y/12)^{-i}$
   - `wal`: $\sum_{i=1}^n \frac{i}{12}(\mathrm{sched}_i + \mathrm{pre}_i)$
   - `mac_dur`: $\frac{1}{P(y)} \sum_{i=1}^n \frac{i}{12} \mathrm{CF}_i (1 + y/12)^{-i}$
   - `mod_dur`: $\frac{\mathrm{mac\_dur}}{1 + y/12}$
   - `eff_conv`: beda kedua pusat $\Delta y = 10^{-4}$ ($1\,\mathrm{bp}$): $\frac{P(y+\Delta y) + P(y-\Delta y) - 2P(y)}{P(y)(\Delta y)^2}$
   - `yield_rt`: inversi harga ke yield dengan Newton pada $\ln P(y) - \ln P_{\mathrm{target}} = 0$ (evaluasi Horner tanpa `math.Pow`), tebakan awal $y_0 = (c - s) + 0{,}005$, toleransi $10^{-13}$, maksimal $50$ iterasi, penjaga tanda/kurung.
   - `principal_sum`: $\sum_{i=1}^n (\mathrm{sched}_i + \mathrm{pre}_i)$; `min_balance`: $\min_{0 \le i \le n} B_i$.

### Grid Lapis A (Basis Poin Bilangan Bulat)

- `c_bp`: `300` sampai `1275` langkah `25` (`40` nilai: `3,00%`–`12,75%`)
- `term`: `{180, 360}` bulan (`2`)
- `y_bp`: `200` sampai `1300` langkah `25` (`45` nilai: `2,00%`–`13,00%`)
- `age`: `{0, 12, 24, 36, 60, 120}` bulan (`6`)
- `s_bp`: `{0, 25, 50, 75, 100}` (`5` nilai: `0,00%`–`1,00%`)
- `PSA`: `0` sampai `1100` langkah `25` (`45` nilai; sumbu terdalam)
- Total: `108.000` seri `(c_bp, term, y_bp, age, s_bp)` × `45` PSA = **`4.860.000` sel** (`50 × 97.200`).
- Sel par (`y_bp == c_bp - s_bp`): `108.000` sel. Sel anuitas (`PSA == 0` dan `s_bp == 0`): `21.600` sel.

## 2. Lapis B: OAS di Bawah Hull–White Satu Faktor (`810` Sel)

1. **Kurva awal Nelson–Siegel** dengan pergeseran level $L$, $\beta_0 = 0{,}045$, $\beta_1 = -0{,}01$, $\beta_2 = 0{,}01$, $\tau = 2$:
   $$f(0, t; L) = \beta_0 + L + \beta_1 e^{-t/\tau} + \beta_2 \frac{t}{\tau} e^{-t/\tau}$$
   $$-\ln P(0, t; L) = (\beta_0 + L)t + (\beta_1 + \beta_2)\tau(1 - e^{-t/\tau}) - \beta_2 t e^{-t/\tau}, \qquad P(0, t; L) = \exp(\ln P(0, t; L))$$
2. **Dinamika Hull–White satu faktor** ($r(t) = x(t) + \varphi(t)$, $dx = -a x\,dt + \sigma\,dW$, $x(0) = 0$):
   $$V(t, T) = \frac{\sigma^2}{a^3}\,g(a(T - t)), \qquad g(u) = u - 2(1 - e^{-u}) + \frac{1}{2}(1 - e^{-2u})$$
   (untuk $u < 0{,}05$, $g(u)$ dievaluasi lewat deret Taylor $\sum_{k=3}^{14} (-1)^{k+1}\frac{2^{k-1}-2}{k!} u^k$ guna mencegah pembatalan katastrofik).
   $$\int_0^t \varphi(u)\,du = -\ln P(0, t; L) + \frac{1}{2}V(0, t), \qquad D(t) = \exp\!\left(-\int_0^t \varphi(u)\,du - I(t)\right)$$
3. **Simulasi eksak** $(x_{t+\Delta}, \Delta I_t)$ dengan $\Delta = 1/12$:
   $$\mathbb{E}[x_{t+\Delta} \mid x_t] = x_t e^{-a\Delta}, \qquad \mathbb{E}[\Delta I_t \mid x_t] = x_t \frac{1 - e^{-a\Delta}}{a}$$
   $$\mathrm{Var}(x) = \frac{\sigma^2(1 - e^{-2a\Delta})}{2a}, \qquad \mathrm{Var}(\Delta I) = V(0, \Delta), \qquad \mathrm{Cov}(x, \Delta I) = \frac{\sigma^2(1 - e^{-a\Delta})^2}{2a^2}$$
   Faktorisasi Cholesky $2\times 2$: $L_{11} = \sqrt{\mathrm{Var}(x)}$, $L_{21} = \mathrm{Cov}/L_{11}$, $L_{22} = \sqrt{\max(0, \mathrm{Var}(\Delta I) - L_{21}^2)}$.
4. **Harga obligasi afin dan suku KPR $m(t)$:**
   $$B_k = \frac{1 - e^{-ak}}{a}, \qquad A_k(t; L) = \frac{P(0, t+k; L)}{P(0, t; L)} \exp\!\left(\frac{1}{2}\big[V(t, t+k) - V(0, t+k) + V(0, t)\big]\right)$$
   $$P(t, t+k) = A_k(t; L) \exp(-B_k x(t)), \qquad m(t) = \frac{1 - P(t, t+10)}{\sum_{k=1}^{10} P(t, t+k)} + 0{,}015$$
   Koefisien $A_k(t; L)$, $B_k$, dan $\int_0^t \varphi$ dihitung sekali per $(a, \sigma, L)$.
5. **Model prepayment** (`age = 0`, `term = 360`, `s = 0,5%`, bulan $i = 1 \dots 360$, $t_{i-1} = (i-1)/12$):
   - `M0`: $\mathrm{CPR}_i = 0{,}06 \min(i/30, 1)$.
   - `M1`: $\mathrm{CPR}_i = \min\!\left(\mathrm{CPR}_{M0,i} + 0{,}55\left[\frac{1}{2} + \frac{1}{\pi}\arctan\!\big(400(c - m(t_{i-1}) - 0{,}005)\big)\right],\, 0{,}99\right)$.
   - `M2`: seperti `M1`, suku refinancing dikali rasio burnout $B_{i-1} / B_{i-1}^{\mathrm{terjadwal}}$ (dengan $B_{i-1}^{\mathrm{terjadwal}}$ adalah saldo amortisasi 0-PSA).
6. **Sekuritas, OAS, Z-spread, biaya opsi, dan risiko:**
   - $\mathrm{CF}_{IO,i} = \mathrm{int}_i$, $\mathrm{CF}_{PO,i} = \mathrm{sched}_i + \mathrm{pre}_i$, $\mathrm{CF}_{PT,i} = \mathrm{CF}_{IO,i} + \mathrm{CF}_{PO,i}$.
   - Harga pasar pada $\mathrm{OAS}_0 = 50\,\mathrm{bp}$ ($0{,}005$): $\mathrm{price} = \frac{1}{P}\sum_{p=1}^P \sum_{i=1}^{360} \mathrm{CF}_{p,i} D_{p,i} e^{-0{,}005 t_i}$.
   - Putar-balik OAS (`oas_rt`): Brent (tol $10^{-12}$) atas $\sum_i \overline{\mathrm{DCF}}_i e^{-\omega t_i} = \mathrm{price}$.
   - `z_spread`: arus kas statis sepanjang lintasan $x(t) \equiv 0$ (memakai $P(t, t+k) = A_k(t; L)$ dan model prepayment yang sama), didiskonto $P(0, t_i; L) e^{-z t_i}$, diselesaikan dengan Brent (tol $10^{-12}$) agar sama dengan `price_pt`.
   - `option_cost`: $z_{\mathrm{spread}} - 0{,}005$.
   - `se_price`: simpangan baku atas `1.024` rata-rata pasangan antitetik dibagi $\sqrt{1.024}$; `se_spread = se_price / |∂price/∂OAS|` dengan beda pusat $\pm 1\,\mathrm{bp}$ pada OAS.
   - Durasi dan konveksitas efektif: geser $L$ sebesar $\Delta L = \pm 25\,\mathrm{bp}$ ($0{,}0025$) pada $\mathrm{OAS} = 50\,\mathrm{bp}$ dengan CRN identik:
     $$\mathrm{eff\_dur} = \frac{P(L-\Delta L) - P(L+\Delta L)}{2\Delta L \, P(L)}, \qquad \mathrm{eff\_conv} = \frac{P(L-\Delta L) + P(L+\Delta L) - 2P(L)}{(\Delta L)^2 P(L)}$$
   - `incentive` $= c - m_0$, dengan $m_0 = m(0)$ pada $x(0) = 0$.
7. **Angka acak CRN:** `2.048` lintasan (`1.024` pasangan antitetik); pasangan normal baku $(z_{1}, z_{2})$ diindeks `(seed, pair_idx, month)` dan identik untuk seluruh `810` sel Lapis B.
8. **Grid Lapis B (`810` sel, ID `HN_B_000`–`HN_B_809`):** `c ∈ {4, 5, 6, 7, 8}%` (`5`) × `L ∈ {-200, -150, ..., +200} bp` (`9`) × `σ ∈ {0,005; 0,010; 0,015}` (`3`) × `a ∈ {0,03; 0,10}` (`2`) × `model ∈ {M0, M1, M2}` (`3`).

## 3. Lapis C: Konvergensi Monte Carlo (`12` Sel)

`12` sel (`HN_C_00`–`HN_C_11`): `M1`, `c = 6%`, `L ∈ {-100, 0, +100} bp` (`3`) × `(a, σ) ∈ {(0,10; 0,010), (0,03; 0,010), (0,10; 0,015), (0,10; 0,005)}` (`4`). Untuk $n \in \{256, 1.024, 4.096\}$ lintasan ($n/2$ pasangan antitetik) dan `16` aliran seed independen dari `(seed, cell_idx, n, stream_idx)`, hitung `price_pt` pada $\mathrm{OAS} = 50\,\mathrm{bp}$, simpangan baku sampel `sd_n` antar `16` seed, dan kemiringan OLS `slope` dari $\ln \mathrm{sd}_n$ atas $\ln n$.

## 4. Aturan Checksum Pohon dan Arsip Terlacak

- **Digest seri Lapis A:** FNV-1a 64-bit atas `45` baris kanonik (pemformat float deterministik buatan sendiri) per seri `sIdx = 0..107999`; `layerADigest` = FNV-1a 64-bit atas urutan `seriesDigest[sIdx]` (8 byte big-endian).
- **Digest Lapis B:** FNV-1a 64-bit per sel `bIdx = 0..809`, lalu `layerBDigest` = FNV-1a 64-bit atas urutan 8 byte big-endian.
- **Digest Lapis C:** FNV-1a 64-bit per sel `cIdx = 0..11` (memuat 48 run + ringkasan slope), lalu `layerCDigest` = FNV-1a 64-bit atas urutan 8 byte big-endian.
- **`grid_checksum_fnv1a`:** FNV-1a 64-bit atas 24 byte `[layerADigest || layerBDigest || layerCDigest]` big-endian, diformat 16 hex huruf kecil.
- **Arsip terlacak (`gzip` `mtime = 0`, masing-masing `<= 8 MiB`):** `psa_summary.csv.gz`, `psa_sample.csv.gz` (setiap sel ke-`243`, `20.000` baris), `oas.csv.gz` (`810` baris), `convergence.csv.gz` (`576` baris). Dump penuh `4.860.000` baris hanya melalui `--dump-full <jalur di /tmp>` dan tidak pernah dilacak git.

## 5. Jangkar `A1`–`A10`

- Uji jangkar stokastik: `m_A = 50` (`A5`: `30` uji `T ∈ {1,5,10,20,30}` × `6` `(a, σ)`; `A6`: `18` uji `3` momen × `6` `(a, σ)`; `A9`: `2` uji mean & varians PRNG). Bonferroni dua-sisi $\alpha = 0{,}01$:
  $$z_{\mathrm{crit},A} = \Phi^{-1}\!\left(1 - \frac{0{,}01}{2 \cdot 50}\right) = \Phi^{-1}(0{,}9999) = 3{,}7190164854556804$$
- `A1` (`independent_method`, tol `1e-12`): anuitas `PSA = 0, s = 0` (`21.600` sel) vs $\mathrm{pay}\cdot(1 - (1+y/12)^{-n})/(y/12)$ tertutup.
- `A2` (`exact`, tol `1e-12`): identitas par `y_bp == c_bp - s_bp` ⇒ $|P - 1|$ pada seluruh `108.000` sel par.
- `A3` (`exact`, tol `1e-12`): konservasi pokok $|\sum(\mathrm{sched}+\mathrm{pre}) - 1|$ dan $\min B_i \ge -10^{-15}$ pada seluruh `4.860.000` sel.
- `A4` (`independent_method`, tol `1e-10`): putar-balik yield Newton $|y_{\mathrm{rt}} - y|$ pada seluruh `4.860.000` sel.
- `A5` (`independent_method`, tol `z_crit_A`): martingale Hull–White `mean D(T)` atas `200.000` lintasan vs $P(0, T)$ pada `30` uji ($|z| \le z_{\mathrm{crit},A}$) serta identitas afin $P(0, T; x=0) = P(0, T)$ ($\le 10^{-14}$).
- `A6` (`independent_method`, tol `z_crit_A`): momen simulasi eksak ($\mathrm{Var}(x)$, $\mathrm{Var}(\Delta I)$, $\mathrm{Cov}(x, \Delta I)$) atas $10^6$ langkah pada `6` `(a, σ)` (`18` uji, $|z| \le z_{\mathrm{crit},A}$).
- `A7` (`exact`, tol `1e-12`): dekomposisi strip $\mathrm{CF}_{IO} + \mathrm{CF}_{PO} = \mathrm{CF}_{PT}$ per lintasan per bulan dan `price_io + price_po = price_pt` pada seluruh `810` sel.
- `A8` (`exact`, tol `1e-8`): putar-balik OAS ($|\mathrm{oas\_rt} - 0{,}005|$) dan residu harga statis Z-spread pada seluruh `810` sel.
- `A9` (`exact`, tol `z_crit_A`): PRNG vektor tetap (`SplitMix64` → `xoshiro256++`), z-skor mean & varians $\le z_{\mathrm{crit},A}$, serta `MulNoFMA`.
- `A10` (`exact`, tol `0`): plasebo urutan (`PLB_ORDER`): pengacakan urutan pemrosesan seri/sel (seed tetap) menghasilkan `grid_checksum_fnv1a` identik.

## 6. Hipotesis `H1`–`H10` (Falsifier Terkunci)

- `H1`: `wal` dan `mac_dur` tak naik dalam PSA (`1e-12`) pada seluruh `108.000` seri (`violations = 0`; falsifier: `>= 1`).
- `H2`: premium (`c_bp - s_bp > y_bp`): `price` tak naik dalam PSA; diskon (`c_bp - s_bp < y_bp`): `price` tak turun (`1e-12`) (`violations = 0`; falsifier: `>= 1`).
- `H3`: arus kas deterministik: `mod_dur > 0` dan `eff_conv > 0` pada seluruh `4.860.000` sel (`violations = 0`; falsifier: `>= 1`).
- `H4`: konveksitas negatif dekat-uang: `M1`, `incentive ∈ [-0,0025; +0,0175]`, `eff_conv_pt < 0` pada `>= 75%` sel (falsifier: `< 0,75`).
- `H5`: durasi IO negatif: `M1`, `eff_dur_io < 0` pada `>= 75%` dari `270` sel (falsifier: `< 0,75`).
- `H6`: biaya opsi berbentuk punuk: untuk tiap `60` kelompok `(model ∈ {M1, M2}, c, σ, a)`, `argmax_L option_cost` terjadi pada `incentive ∈ [-0,0025; +0,0125]` pada `>= 90%` kelompok (falsifier: `< 0,90`).
- `H7`: vega opsi: `M1`/`M2`, `option_cost` tak turun dari `σ = 0,005 → 0,010 → 0,015` (toleransi `0,5 bp = 5e-5`) pada `>= 90%` dari `180` deret (falsifier: `< 0,90`).
- `H8`: burnout menurunkan biaya opsi: `option_cost(M2) <= option_cost(M1) + 0,5 bp` pada `>= 90%` dari `270` pasangan sel (falsifier: `< 0,90`).
- `H9` (`PLB_M0_NOREFI`): `M0`: `|option_cost| <= 3 se_spread`, `eff_conv_pt > 0`, dan `eff_dur_io > 0` pada seluruh `270` sel `M0` (`violations = 0`; falsifier: `>= 1`).
- `H10`: konvergensi MC: `slope ∈ [-0,70; -0,30]` pada `>= 10` dari `12` sel Lapis C (`proporsi >= 0,83`; falsifier: `< 0,83`).

**Diukur (Bagian Unik, bukan hipotesis):** jumlah pelanggaran klaim tabel konsep "biaya opsi tidak turun saat $L$ turun" pada `480` pasangan $L$ bertetangga (`M1`/`M2`).

## 7. Bagian Unik dan Syarat Gagal Utama (Tulis di Muka, QNT-06)

- **Bagian unik:** (1) atlas Lapis A `4.860.000` sel menurut PSA, umur, dan status premium/par/diskon; (2) peta konveksitas efektif, durasi IO/PO, dan punuk biaya opsi menurut insentif refinancing, model prepayment, $\sigma$, dan $a$; (3) pengujian usulan tabel konsep tentang monotonitas biaya opsi terhadap level kurva.
- **Syarat gagal:** klaim utama **gagal** bila:
  - `(a)` mesin deterministik melanggar identitas eksak atau monotonitas (`A1`–`A4`, `H1`–`H3`); atau
  - `(b)` Hull–White tidak martingale atau simulasi eksak salah (`A5`, `A6`); atau
  - `(c)` tidak ditemukan konveksitas negatif di bawah refinancing (`H4`) atau plasebo `M0` menunjukkan biaya opsi/durasi/konveksitas menyimpang (`H9`); atau
  - `(d)` Monte Carlo tidak konvergen pada laju $n^{-1/2}$ (`H10`).

## 8. Kriteria `K01`–`K14`

- `K01`: Struktur dan volume (`4.860.000` sel Lapis A / `108.000` seri, `810` sel Lapis B, `12` sel Lapis C, `size_multiple_vs_largest_sim = 50`, `0` NaN/Inf/pelanggaran batas fisik, arsip terlacak ada dan `<= 8 MiB`).
- `K02`: Jangkar `A1`, `A2`.
- `K03`: Jangkar `A3`, `A4`.
- `K04`: Jangkar `A5`, `A6`.
- `K05`: Jangkar `A7`, `A8`.
- `K06`: Jangkar `A9`, `A10`.
- `K07`: Hipotesis `H1`, `H2`, `H3`.
- `K08`: Hipotesis `H4`, `H5`.
- `K09`: Hipotesis `H6`, `H7`, `H8`.
- `K10`: Hipotesis plasebo `H9`.
- `K11`: Hipotesis konvergensi `H10`.
- `K12`: Bagian unik (atlas Lapis A, peta Lapis B, uji usulan tabel konsep, syarat gagal `(a)`–`(d)`).
- `K13`: Detektor `hampa` teruji sintetis (`se_floor = 1e-12`, `|t| > 1e3`, `|d| > 50`) dan `vacuous_flags` tercatat.
- `K14`: Determinisme, paritas worker `1/2/4/8` (dihitung nyata di `run`), `spec_sha256` terkunci, `loop_allocs = 0`, batas runtime `<= 600 s` dan memori puncak `<= 2 GiB` (melampaui ⇒ `sebagian`).
