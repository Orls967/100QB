# SPEC — Dehesa (`day022h`, Q38)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Dehesa (`day022h`, TypeScript `Node >= 20`, `"strict": true`, `0` dependensi runtime)
- **Konsep:** Q38 — Penghalang dividen optimal de Finetti pada proses surplus Cramér–Lundberg dengan klaim eksponensial.
- **Pertanyaan tunggal:** *Pada surplus asuransi dengan premi tetap $c$ per satuan waktu, klaim Poisson ($\lambda$) bernilai eksponensial (rata-rata $1/\beta$), dan dividen terdiskonto laju $\delta$ hingga kebangkrutan, apakah strategi penghalang $b^*$ yang memenuhi smooth-fit $V''(b^*) = 0$ benar-benar memaksimumkan nilai dividen atas seluruh penghalang, kapan $b^*$ runtuh ke sudut $0$, dan apakah bentuk tertutupnya cocok dengan solusi ODE independen dan simulasi Monte Carlo?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar dan tanpa jaringan. Semua parameter adalah asumsi sintetis.
- **Seed tetap:** `seed = 2026121138` (`SplitMix64` $\to$ `xoshiro256++` berbasis pasangan `Uint32`).

## 2. Rumusan Model, Bentuk Tertutup, & Solusi ODE

- **Proses surplus:** $X_t = x + ct - \sum_{i \le N_t} Y_i$, $N_t \sim \text{Poisson}(\lambda t)$, $Y_i \sim \text{Exp}(\beta)$.
- **Persamaan karakteristik:** $c r^2 + (c\beta - \lambda - \delta) r - \beta\delta = 0$, dengan akar $r_1 > 0 > r_2$.
- **Bentuk tertutup ($0 \le x \le b$):** $V(x; b) = A_1 e^{r_1 x} + A_2 e^{r_2 x}$, $k_i = c r_i - (\lambda + \delta)$, $A_2 = -A_1 k_1/k_2$, $A_1 = 1 / (r_1 e^{r_1 b} - (k_1/k_2) r_2 e^{r_2 b})$. Untuk $x > b$: $V(x; b) = x - b + V(b; b)$.
- **Penghalang optimal $b^*$:** $q = k_1 r_2^2 / (k_2 r_1^2)$. Bila $q > 1$, $b^* = \ln(q) / (r_1 - r_2)$; bila $q \le 1$, $b^* = 0$ (sudut) dengan $V(0; 0) = c / (\lambda + \delta)$.
- **ODE independen:** $c V'' + (c\beta - \lambda - \delta) V' - \beta\delta V = 0$ pada $(0, b]$ dengan $V(0) = 1$, $V'(0) = (\lambda+\delta)/c$, diintegrasikan dengan RK4 langkah tetap $h = 10^{-3} s$ ($s = 1/\beta$) dari $x = 0$ ke $x = b$, lalu diskalakan sehingga $V'(b) = 1$.

## 3. Grid Eksperimen (`720` Set Parameter, `922.320` Titik Nilai)

- $\lambda \in \{0.5, 1, 2\}$ (3) $\times$ $\beta \in \{0.5, 1, 2\}$ (3) $\times$ $\theta \in \{0.05, 0.1, 0.2, 0.35, 0.5, 1, 2, 4\}$ (8), $c = (1+\theta)\lambda/\beta$ $\times$ $\delta \in \{0.01, 0.02, 0.03, 0.05, 0.075, 0.1, 0.15, 0.2, 0.3, 0.5\}$ (10) $= 720$ set.
- Grid per set: $b_j = j\cdot s/4$ ($j = 0 \dots 60$, `61` penghalang), $x_i = i\cdot s/2$ ($i = 0 \dots 20$, `21` surplus awal), $s = 1/\beta$. Total $720 \times 61 \times 21 = 922.320$ titik deterministik (bentuk tertutup & ODE RK4).
- Monte Carlo: $R = 400$ lintasan per set pada $(b = b^*, x = b^*/2)$ (sudut: $x = s/2$), batas horizon $T = \ln(c / (\delta \cdot 10^{-6})) / \delta$ sehingga $c e^{-\delta T}/\delta \le 10^{-6}$. Set acuan `REF = (lambda=1, beta=1, theta=0.2, delta=0.05)` memakai $R = 20.000$ lintasan CRN untuk $\{b^*/2, b^*, 2b^*\}$ pada $x = 1$.

## 4. Jangkar `A1`–`A10`

| ID | Deskripsi | Toleransi | `method` |
|---|---|---|---|
| A1 | `V(0; 0) = c/(lambda+delta)` di `720` set | `<= 1e-12` relatif | `exact` |
| A2 | Vieta `r1*r2 = -beta*delta/c`, `r1+r2 = -(c*beta-lambda-delta)/c`, `r1>0>r2` | `<= 1e-12` | `exact` |
| A3 | Syarat batas `V'(b)=1`, `cV'(0)=(lambda+delta)V(0)`, `sum A_i/(r_i+beta)=0` | `<= 1e-9` | `exact` |
| A4 | Residu integro-diferensial kuadratur Simpson `2.000` interval pada `x in (0, b]` | `<= 1e-7` | `independent_method` |
| A5 | Solusi ODE RK4 (`h=1e-3 s`) vs bentuk tertutup di `922.320` titik | `<= 1e-8` relatif | `independent_method` |
| A6 | Linearitas `x > b`: `V(x; b) = x - b + V(b; b)` | `<= 1e-12` | `exact` |
| A7 | Limit `lambda = 1e-9`: `V(x; b) -> (c/delta) exp(-delta*(b-x)/c)` | `<= 1e-6` | `analytic` |
| A8 | Sampler eksponensial & Poisson-eksponensial: `m_A = 8`, `z_crit_A = 2.7344` | `max|z| <= z_crit_A` | `exact` |
| A9 | Batas pemotongan MC `c*exp(-delta*T)/delta <= 1e-6` di `720` set | `<= 1e-6` | `analytic` |
| A10 | PRNG vektor tetap `SplitMix64->xoshiro256++` & plasebo CRN bit-demi-bit | `0` | `exact` |

## 5. Hipotesis `H1`–`H10`, Bagian Unik, & `K01`–`K14`

- Multiplisitas: $m = 10$, $\alpha_{\text{fam}} = 0.05$, dua sisi, `z_crit = InvNormCDF(1 - 0.05/20) = 2.8070336...`.
- `H1`: `0` pelanggaran `V(x_i; b*) >= V(x_i; b_j) - 1e-12` atas seluruh `720` set & grid.
- `H2`: Untuk `b* > 0`, `|V''(b*; b*)| <= 1e-9 * scale` dan `V''(b; b)` berubah tanda negatif $\to$ positif tepat di `b*`.
- `H3`: `b* = 0` iff `q <= 1`, dan pada set sudut `V(0; b*) = c/(lambda+delta)` (`100%`).
- `H4`: `b*` tak naik dalam `delta` pada `72/72` kelompok `(lambda, beta, theta)`.
- `H5`: `b*` tak turun dalam `theta` pada `90/90` kelompok `(lambda, beta, delta)`.
- `H6`: `V(x; b*)` naik terhadap `x` dan `c/(lambda+delta) <= V(0; b*) <= c/delta`, `=` hanya di sudut.
- `H7`: Pada `>= 98%` set dengan `b* > 0`, `|mc_z| <= z_crit`.
- `H8`: Pada `REF` (CRN, $R=20.000$), `V_hat(b*) > V_hat(b*/2)` dan `V_hat(b*) > V_hat(2b*)`, uji-t berpasangan `t >= z_crit`.
- `H9`: `V(x; b*) >= V(x; 0) - 1e-12` di seluruh `720` set (`0` pelanggaran).
- `H10`: Invarian skala $\kappa \in \{2, 0.5\}$: galat relatif `<= 1e-9` di seluruh `720` set.
- **Bagian unik & syarat gagal:** Peta `b*`, `V(0; b*)`, rasio terhadap `c/delta`, wilayah sudut, keuntungan menunda dividen. Gagal bila (a) `A3`/`A5` gagal, atau (b) `H1` gagal, atau (c) `H2`/`H3` gagal, atau (d) `H10` gagal.
- **14 Kriteria (`K01`–`K14`, satu fungsi `evaluateCriterion`):** `K01` Grid/volume; `K02` `A1`–`A3`; `K03` `A4`–`A5`; `K04` `A6`–`A7`; `K05` `A8`–`A10`; `K06` `H1`; `K07` `H2`–`H3`; `K08` `H4`–`H5`; `K09` `H6`,`H9`; `K10` `H7`–`H8`; `K11` `H10`+CRN; `K12` Bagian unik & syarat gagal; `K13` `hampa` & lantai SE; `K14` Determinisme, paritas worker `1/2/4/8`, `spec_sha256`, `<= 60` berkas, `1` tes, `tsc --noEmit`, `check_project_standard`.
