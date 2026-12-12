# SPEC — `day024a` Kaizen (Q33: Analisis Kesintasan dengan Sensor)

- **Versi standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Konsep:** Q33 — Penaksir Kaplan–Meier (`KM`), Nelson–Aalen (`NA`), galat baku Greenwood (`SE`), interval kepercayaan `95%`, serta MLE eksponensial dan Weibull di bawah sensor acak independen.
- **Seed tetap:** `2026121333` (`data_source: "synthetic"`, tanpa jaringan).
- **PRNG:** `SplitMix64(seed ^ cellIndex ^ repIndex)` menginisialisasi `xoshiro256++` per replikasi.

## 1. Model Matematis

1. **Waktu peristiwa:** $T \sim \text{Weibull}(k, 1)$ dengan hazard $h(t) = k t^{k-1}$, kesintasan $S(t) = \exp(-t^k)$, dan pembangkit $T = (-\ln U_1)^{1/k}$ untuk $U_1 \in (0, 1)$.
2. **Sensor acak independen:**
   - Bila $c = 0$: tidak ada sensor ($C = +\infty$, $\delta_i = 1$, $t_i = T_i$).
   - Bila $c > 0$: $C \sim \text{Weibull}(k, \rho^{1/k})$ dengan $\rho = c / (1 - c)$ dan pembangkit $C = (-\ln U_2 / \rho)^{1/k}$, sehingga $\mathbb{P}(C < T) = \rho / (1 + \rho) = c$.
3. **Observasi teramati:** $t_i = \min(T_i, C_i)$ dan $\delta_i = \mathbf{1}[T_i \le C_i]$.
4. **Pengurutan deterministik:** urutkan $(t_i, \delta_i)$ menurut $t_i$ naik; pada seri ($t_i = t_j$), peristiwa ($\delta = 1$) didahulukan sebelum tersensor ($\delta = 0$).
5. **Penaksir pada $t_0$:**
   - **Kaplan–Meier:** $\mathrm{KM}(t_0) = \prod_{t_{(i)} \le t_0,\, \delta_{(i)} = 1} (1 - 1/n_i)$ dengan $n_i$ jumlah berisiko tepat sebelum $t_{(i)}$.
   - **Nelson–Aalen:** $\mathrm{NA}(t_0) = \sum_{t_{(i)} \le t_0,\, \delta_{(i)} = 1} 1/n_i$.
   - **Greenwood:** $\mathrm{Var}_{\mathrm{GW}}(\mathrm{KM}) = \mathrm{KM}(t_0)^2 \sum_{t_{(i)} \le t_0,\, \delta_{(i)} = 1,\, n_i > 1} \frac{1}{n_i (n_i - 1)}$; suku $n_i = 1$ dihilangkan dan dicatat. $\mathrm{SE} = \sqrt{\mathrm{Var}_{\mathrm{GW}}}$.
   - **Interval 95%:** $[\max(0, \mathrm{KM} - 1{,}96\,\mathrm{SE}),\, \min(1, \mathrm{KM} + 1{,}96\,\mathrm{SE})]$; cakupan mengecek apakah $S(t_0) = \exp(-t_0^k)$ berada di dalam interval.
6. **MLE Eksponensial:** $\hat{\lambda} = d / \sum_{i=1}^n t_i$ dengan $d = \sum \delta_i$. Bias relatif: $\hat{\lambda} - 1$ untuk $k = 1$, dan $0$ untuk $k \ne 1$.
7. **MLE Weibull:** untuk $d \ge 2$, selesaikan persamaan skor
   $$g(k) = \frac{1}{k} + \frac{1}{d}\sum_{\delta_i=1} \ln t_i - \frac{\sum t_i^k \ln t_i}{\sum t_i^k} = 0$$
   dengan Newton mulai $k = 1$, maksimal $50$ iterasi, toleransi $10^{-10}$, dan laju $\hat{\lambda}^k = d / \sum t_i^{\hat{k}}$. Bila $d < 2$ atau gagal konvergen, dicatat sebagai `fail_weibull` (bukan `NaN`).

## 2. Grid Eksperimen

- `n` $\in \{20, 50, 100, 200, 400\}$ (`5`)
- `c` $\in \{0, 0{,}2, 0{,}5, 0{,}8\}$ (`4`)
- `k` $\in \{0{,}7, 1, 1{,}5\}$ (`3`)
- `t0` $\in \{0{,}35, 0{,}7, 1{,}4\}$ (`3`)
- Total `180` sel × `400` replikasi = `72.000` dataset (`cells.csv.gz`: `180` baris; `curves.csv.gz`: `180 × 8 = 1.440` baris pada $t \in \{0{,}1; 0{,}25; 0{,}5; 0{,}75; 1; 1{,}25; 1{,}5; 2\}$).

## 3. Jangkar `A1`–`A10`

- Uji stokastik `m_A = 10` (`A6`: 2 uji; `A7`: 6 uji; `A9`: 2 uji), Bonferroni $\alpha = 0{,}01$, $z_{\mathrm{crit},A} = \Phi^{-1}(1 - 0{,}01/(2\cdot 10)) = 3{,}2905267314919255$.
- `A1` (`independent_method`, tol `1e-14`): `KM` vs definisi langsung $O(n^2)$ pada `200` dataset ($n \le 12$).
- `A2` (`independent_method`, tol `1e-14`): `NA` vs definisi langsung $O(n^2)$ pada `200` dataset sama.
- `A3` (`exact`, tol `1e-12`): identitas tanpa sensor ($c=0$) $\mathrm{KM}(t_0) = 1 - \#\{t_i \le t_0\}/n$ dan $\mathrm{Var}_{\mathrm{GW}} = S(1-S)/n$ pada `100` dataset.
- `A4` (`independent_method`, tol `1e-10`): MLE eksponensial $d/\sum t_i$ vs Newton pada log-likelihood pada `60` dataset.
- `A5` (`independent_method`, tol `1e-6`): MLE Weibull skor $|g(\hat{k})| \le 10^{-8}$ dan selisih $\le 10^{-6}$ terhadap pencarian emas pada log-likelihood profil (`60` dataset).
- `A6` (`independent_method`, tol `z_crit_A`): bias eksponensial tanpa sensor atas `20.000` replikasi vs $n/(n-1)$ untuk $n \in \{20, 50\}$.
- `A7` (`independent_method`, tol `z_crit_A`): pembangkit Weibull atas `20.000` sampel vs $\Gamma(1+1/k)$ untuk $k \in \{0{,}7, 1, 1{,}5\}$ (`Γ` Lanczos) dan peluang tersensor empiris vs $c \in \{0{,}2, 0{,}5, 0{,}8\}$.
- `A8` (`exact`, tol `0`): invarian urutan pengamatan (`KM`, `NA`, `GW`) dengan seri deterministik.
- `A9` (`exact`, tol `z_crit_A`): PRNG vektor tetap (`SplitMix64` → `xoshiro256++`) z-skor mean & varians $\le z_{\mathrm{crit},A}$ serta `MulNoFMA`.
- `A10` (`exact`, tol `0`): plasebo urutan sel (`grid_checksum_fnv1a` identik).

## 4. Hipotesis `H1`–`H10`

- `H1`: $\exp(-\mathrm{NA}) \ge \mathrm{KM} - 10^{-12}$ pada `72.000` dataset (`violations = 0`).
- `H2`: $\mathrm{KM} \in [0, 1]$ dan tidak naik dalam $t$ pada seluruh dataset (`violations = 0`).
- `H3`: untuk $k=1, n \in \{20, 50\}$ (`24` sel), `lambda_bias > 0` pada $\ge 90\%$ sel.
- `H4`: `0.9 <= se_ratio <= 1.1` pada $\ge 80\%$ sel dengan $c \le 0{,}5$ dan $n \ge 50$.
- `H5`: `0.92 <= cover95 <= 0.98` pada $\ge 75\%$ sel dengan $c \le 0{,}5$ dan $n \ge 100$.
- `H6`: untuk tiap $(n, k, t_0)$, `se_mean` tidak turun dalam $c$ pada $\ge 95\%$ dari `45` triplet.
- `H7`: untuk tiap $(c, k, t_0)$, `na_km_gap_mean` tidak naik dalam $n$ pada $\ge 95\%$ dari `36` triplet.
- `H8`: untuk $k = 1{,}5$ dan tiap $(c, t_0)$ (`12` kombinasi), $|\hat{k}_{\mathrm{mean}} - 1{,}5|$ pada $n=400$ $<$ pada $n=20$ pada $\ge 90\%$ kombinasi.
- `H9` (`PLB_NOCENSOR`): pada sel $c = 0$, $\mathrm{KM}(t_0)$ sama dengan fraksi empiris $1 - F_n(t_0)$ ($\le 10^{-12}$) pada seluruh dataset (`violations = 0`).
- `H10`: pada $c = 0{,}8, n = 20$ (`9` sel), `cover95 < 0.85` pada $\ge 75\%$ sel.

## 5. Syarat Gagal Utama (Tulis di Muka)

Klaim utama **gagal** bila: (a) `KM`/`NA` tidak cocok definisi langsung (`A1`, `A2`) atau $\exp(-\mathrm{NA}) < \mathrm{KM}$ (`H1`); atau (b) identitas tanpa sensor tidak terpenuhi (`A3`, `H9`); atau (c) Greenwood tidak terkalibrasi pada sensor ringan (`H4`, `H5`); atau (d) sensor berat tidak merusak kalibrasi sehingga batas kelayakan tidak ditemukan (`H10`).
