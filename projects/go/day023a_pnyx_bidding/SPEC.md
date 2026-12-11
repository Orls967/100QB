# SPEC.md — Pnyx (`day023a`, Konsep Q31)

**Status:** TERKUNCI sebelum eksekusi penuh. Perubahan setelah penguncian dilarang; segala koreksi dicatat sebagai errata pada dokumen penjelasan.

## 1. Identitas dan Pertanyaan Tunggal

- **Sesi / Proyek:** `day023a` — `Pnyx` (`projects/go/day023a_pnyx_bidding`)
- **Konsep / Skala / Bahasa:** `Q31`, `quant` skala penuh, Go `1.22+` (standard library murni, `0` `require` eksternal)
- **Sumber Data & Seed Terkunci:** `data_source = "synthetic"`, `seed = 2026121231`
- **Pertanyaan Tunggal:** Pada lelang harga pertama dengan $n$ penawar simetris bernilai independen $F(v) = v^\alpha$ di $[0, 1]$, apakah strategi $b(v) = \kappa v$ dengan $\kappa = \frac{(n-1)\alpha}{(n-1)\alpha + 1}$ adalah ekuilibrium Bayes–Nash dengan pendapatan sama dengan lelang harga kedua, dan seberapa sering dinamika respons terbaik yang diredam dengan faktor $\lambda$ konvergen ke strategi itu pada versi diskret (nilai dan tawaran pada kisi), dibandingkan gagal menetap (berosilasi) pada $\lambda$ besar?

## 2. Model Matematis Terkunci

### 2.1 Versi Kontinu (IPV First-Price & Second-Price)

- Nilai privat independen $v_i \stackrel{\text{iid}}{\sim} F(v) = v^\alpha$, $f(v) = \alpha v^{\alpha - 1}$ pada $[0, 1]$.
- Ekuilibrium Bayes–Nash simetris lelang harga pertama:
  $$b(v) = \kappa v, \qquad \kappa = \frac{(n-1)\alpha}{(n-1)\alpha + 1}.$$
- Nilai harapan statistik urutan tertinggi: $\mathbb{E}[V_{(1)}] = \frac{n\alpha}{n\alpha + 1}$.
- Pendapatan penjual lelang harga pertama di BNE:
  $$\text{rev}_{\text{BNE}} = \mathbb{E}[b(V_{(1)})] = \kappa \cdot \frac{n\alpha}{n\alpha + 1}.$$
- Pendapatan lelang harga kedua (strategi dominan $b(v) = v$):
  $$\mathbb{E}[V_{(2)}] = \int_0^1 v \cdot n(n-1) F(v)^{n-2}(1 - F(v)) f(v)\,dv = \kappa \cdot \frac{n\alpha}{n\alpha + 1}.$$
  Integrasi numerik independen memakai kuadratur Simpson komposit `4.000` interval dengan substitusi eksak $v = t^2$ ($dv = 2t\,dt$) pada $t \in [0, 1]$ sehingga seluruh pangkat $2(n-1)\alpha$ adalah bilangan bulat positif mulus untuk $\alpha \in \{0,5; 1; 2; 3\}$.
- Pembayaran harapan tipe $v$ di BNE: $U_{\text{BNE}}(v) = (1 - \kappa) v F(v)^{n-1} = \int_0^v F(y)^{n-1}\,dy$.

### 2.2 Versi Diskret dan Dinamika Respons Terbaik Diredam

- Kisi nilai ($V$ titik tengah): $v_j = (j + 0,5)/V$, massa $m_j^{\text{val}} = F((j+1)/V) - F(j/V)$ untuk $j = 0 \dots V-1$.
- Kisi tawaran ($B$ titik tengah): $b_k = (k + 0,5)/B$ untuk $k = 0 \dots B-1$.
- Strategi campuran simetris $\sigma[j][k] \ge 0$ dengan $\sum_{k=0}^{B-1} \sigma[j][k] = 1$.
- Distribusi tawaran lawan: $pb[k] = \sum_j m_j^{\text{val}} \sigma[j][k]$, $cdf[k] = \sum_{l \le k} pb[l]$, $cdfm[k] = cdf[k] - pb[k]$.
- Peluang menang dengan seri dibagi rata:
  $$w[k] = \sum_{m=0}^{n-1} \binom{n-1}{m} \frac{pb[k]^m \, cdfm[k]^{n-1-m}}{m+1} \equiv \frac{cdf[k]^n - cdfm[k]^n}{n \cdot pb[k]} \quad (pb[k] > 0).$$
- Pembayaran: $u[j][k] = (v_j - b_k) \cdot w[k]$.
- Respons terbaik deterministik `BR[j]`: indeks $k$ terkecil di antara $k$ dengan $u_{\max} - u[j][k] \le 10^{-12}$; bila $u_{\max} \le 0$ pilih $k = 0$.
- Pembaruan diredam: $\sigma[j][k] \leftarrow (1 - \lambda)\sigma[j][k] + \lambda \cdot \mathbf{1}_{k = \text{BR}[j]}$ selama $T = 1.500$ ronde.
- Metrik run setelah $T = 1.500$ ronde:
  - Rata-rata tawaran per nilai: $m_j = \sum_k \sigma[j][k] b_k$.
  - Galat strategi: $\text{err}_t = \text{rata-rata}_{j \ge V/10} \lvert m_j - \kappa v_j \rvert$ dicatat tiap `10` ronde ($t = 10, 20, \dots, 1500$, `150` titik).
  - `err_final` $= \text{err}_{1500}$; `err_min` $= \min_{t \in \{10, 20, \dots, 1500\}} \text{err}_t$.
  - Osilasi `osc` $=$ simpangan baku sampel dari `50` titik `err_t` pada `500` ronde terakhir ($t = 1010, 1020, \dots, 1500$).
  - `converged` bernilai `true` bila `osc < 1e-3` dan `err_min <= err_final + 1e-3`.
  - Pendapatan dinamika: $\text{rev}_{\text{dynamics}} = n \sum_{k=0}^{B-1} b_k \cdot pb[k] \cdot w[k]$; `rev_rel_err` $= \lvert \text{rev}_{\text{dynamics}} - \text{rev}_{\text{BNE}} \rvert / \text{rev}_{\text{BNE}}$.
  - Fraksi monoton: `mono_frac` $=$ proporsi pasangan $j = 0 \dots V-2$ dengan $m_{j+1} \ge m_j - 10^{-12}$.
  - Sebaran titik awal per sel: `start_spread` $= \max_{s \in \{0,1,2\}} \text{err\_final}_s - \min_{s \in \{0,1,2\}} \text{err\_final}_s$.

## 3. Grid Eksperimen Terkunci

- $n \in \{2, 3, 4, 5, 6, 8, 10, 15\}$ (8)
- $\alpha \in \{0,5; 1; 2; 3\}$ (4)
- $\lambda \in \{0,01; 0,02; 0,05; 0,1; 0,2; 0,5; 1\}$ (7)
- $V \in \{20, 40\}$ (2), $B \in \{40, 80\}$ (2)
- Total: `896` sel dengan ID kanonik `N%02d_A%d_L%d_V%02d_B%02d`.
- Titik awal per sel (`3`): `S0` (seragam $\sigma[j][k] = 1/B$), `S1` dan `S2` (baris $\sigma[j] \sim \text{Dirichlet}(1)$ independen via eksponensial dari PRNG `SeedFrom3(seed, cellIdx, startIdx)`). Total `2.688` run.
- Arsip: `grid.csv.gz` (`896` baris data) dan `runs.csv.gz` (`2.688` baris data), keduanya `<= 8 MiB`, `mtime = 0`.

## 4. Jangkar `A1`–`A10`

Bonferroni stokastik pada `A9`: $m_A = 6$ uji (mean & varians Dirichlet(1) pada $B \in \{10, 40, 80\}$), $\alpha_A = 0,05$ dua sisi, $z_{\text{crit},A} = \Phi^{-1}(1 - 0,05/12) \approx 2,6383$.

| ID | Deskripsi | Toleransi | `method` |
|---|---|---|---|
| A1 | $\kappa$ tertutup vs pencarian emas atas $(v-b)F(b/\kappa)^{n-1}$ di $[0, \kappa]$ | `1e-8` | `independent_method` |
| A2 | Peluang menang seri: rumus jumlah binomial vs rumus selisih pangkat (`1.000` distribusi tetap) | `1e-12` | `independent_method` |
| A3 | Massa nilai diskret berjumlah `1` dan cocok dengan $F$ pada batas kisi | `1e-14` | `exact` |
| A4 | Kesetaraan pendapatan $\kappa n\alpha/(n\alpha+1)$ vs Simpson `4.000` interval $\mathbb{E}[V_{(2)}]$ untuk semua `32` `(n, α)` | `1e-9` | `independent_method` |
| A5 | $\mathbb{E}[V_{(1)}] = n\alpha/(n\alpha+1)$ vs kuadratur Simpson `4.000` interval | `1e-9` | `independent_method` |
| A6 | Pembayaran harapan BNE $(1-\kappa) v F(v)^{n-1}$ vs kuadratur definisi $\int_0^v F(y)^{n-1}\,dy$ | `1e-9` | `independent_method` |
| A7 | Konservasi massa baris $\sigma$ (`|sum - 1| <= 1e-12`, $\sigma \ge 0$) di semua ronde terukur | `1e-12` | `exact` |
| A8 | Pemecah seri deterministik identik + seri sintetis memilih indeks $k$ terkecil | `0` | `exact` |
| A9 | PRNG vektor tetap (`SplitMix64` → `xoshiro256++`), `MulNoFMA`, Dirichlet(1) mean/var $\lvert z \rvert \le z_{\text{crit},A}$ | `z_crit_A` | `exact` |
| A10 | Plasebo urutan (`PLB_ORDER`): pengacakan urutan proses sel tidak mengubah `grid_checksum_fnv1a` terurut-ID | `0` | `exact` |

## 5. Hipotesis `H1`–`H10` (Deterministik & Proporsi Grid Penuh; Tanpa `se`/`t_stat`/`cohen_d`)

| ID | Klaim (Arah) | Ambang / Falsifier |
|---|---|---|
| H1 | Peredam kecil ($\lambda = 0,02$, semua titik awal): `converged` pada `>= 95%` run | proporsi `>= 0,95` |
| H2 | Tanpa peredam ($\lambda = 1$, $n \ge 3$): `osc >= 1e-3` pada `>= 70%` run | proporsi `>= 0,70` |
| H3 | Peredam membantu: `err_final(λ=1) >= err_final(λ=0,02)` pada `>= 90%` kelompok `(n, α, V, B, start)` | proporsi `>= 0,90` |
| H4 | Resolusi tawaran ($\lambda = 0,02$): `err_final(B=80) < err_final(B=40)` pada `>= 80%` kelompok `(n, α, V, start)` | proporsi `>= 0,80` |
| H5 | Kesetaraan pendapatan eksak: $\lvert \text{rev}_{\text{BNE}} - \mathbb{E}[V_{(2)}] \rvert \le 10^{-9}$ di semua `32` `(n, α)` | maks `<= 1e-9` |
| H6 | Pendapatan dinamika dekat BNE: pada run `converged`, `rev_rel_err <= 0,05` pada `>= 95%` run | proporsi `>= 0,95` |
| H7 | Penyusutan $\kappa$ naik tegas dalam $n$ (tiap $\alpha$) dan dalam $\alpha$ (tiap $n$) | pelanggaran `= 0` |
| H8 | Monotonitas strategi: pada run `converged`, `mono_frac >= 0,95` pada `>= 95%` run | proporsi `>= 0,95` |
| H9 | Plasebo `PLB_N2A1` ($n=2, \alpha=1$): `err_final <= 0,01` untuk semua $\lambda, V, B$, titik awal | pelanggaran `= 0` |
| H10 | Independensi titik awal: pada sel yang semua `3` titik awalnya `converged`, `start_spread <= 0,01` pada `>= 90%` sel | proporsi `>= 0,90` |

## 6. Bagian Unik dan Syarat Gagal (`QNT-06`)

- **Bagian unik:** peta kekonvergenan dinamika respons terbaik pada `896` sel menurut $(n, \alpha, \lambda, V, B)$, batas peredam maksimum yang menetap, serta selisih pendapatan terhadap kesetaraan pendapatan.
- **Syarat gagal utama:** klaim utama gagal bila (a) `A1`, `A4`, atau `H5` gagal, atau (b) `H1` gagal, atau (c) `H2` gagal, atau (d) `H10` gagal.
- **Penjaga hampa (`QNT-14`):** `se_floor = 1e-12`, `|t_stat| > 1e3`, `|cohen_d| > 50` (diuji via 3 probe sintetis).

## 7. Kriteria `K01`–`K14`

`K01` struktur & volume (`896` sel, `2.688` run, arsip `<= 8 MiB`, `0` NaN); `K02` (`A1`–`A3`); `K03` (`A4`–`A6`); `K04` (`A7`–`A8`); `K05` (`A9`–`A10`); `K06` (`H1`–`H2`); `K07` (`H3`–`H4`); `K08` (`H5`, `H7`); `K09` (`H6`, `H8`); `K10` (`H9`, `H10`); `K11` plasebo urutan (`A10`); `K12` bagian unik & syarat gagal `(a)–(d)`; `K13` detektor `hampa`; `K14` determinisme, paritas worker `1` vs `4` in-run, dan integritas `spec_sha256`.
