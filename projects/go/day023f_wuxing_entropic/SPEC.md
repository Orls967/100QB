# SPEC Terkunci — Wuxing (`day023f`, Q49)

- **Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Konsep:** Q49 — Ukuran Risiko Entropik $\rho_\theta(L) = \frac{1}{\theta} \ln \mathbb{E}[e^{\theta L}]$.
- **Data:** `data_source = "synthetic"`, `seed = 2026121249`, tanpa jaringan.
- **Konstanta Uji Jangkar Stokastik:** `m_A = 4` (`A9`: 4 uji momen $U(0,1)$ & $\text{Exp}(1)$), $\alpha_{\text{fam}} = 0,05$, dua sisi, $z_{\text{crit},A} = \Phi^{-1}(1 - 0,05/8) = 2,497705$.

## 1. Pertanyaan Tunggal

Untuk kerugian $L$ dan ukuran risiko entropik $\rho_\theta(L) = \frac{1}{\theta}\ln \mathbb{E}[e^{\theta L}]$, apakah $\rho_\theta$ berada di antara $\mathbb{E}[L]$ dan batas atas esensial, naik dalam $\theta$, aditif untuk risiko independen, sama dengan nilai maksimum dual $\max_Q \{ \mathbb{E}_Q[L] - \text{KL}(Q\|P)/\theta \}$ yang dicapai oleh distribusi miring $Q^* \propto e^{\theta L} P$, dan seberapa sensitif terhadap pemotongan ekor ketika momen eksponensial tak terbatas?

## 2. Model & Rumus Terkunci

- **Risiko entropik stabil:** $\rho_\theta(L) = \frac{1}{\theta}\left(m^* + \ln \sum_i w_i e^{\theta x_i - m^*}\right)$ dengan $m^* = \max_i (\theta x_i)$, $\theta > 0$.
- **Bentuk tertutup (anchor `A1`):**
  - Gaussian $N(0, \sigma^2)$: $\theta\sigma^2/2$;
  - Gamma$(k, 1)$ ($\theta < 1$): $-(k/\theta)\ln(1-\theta)$;
  - Seragam $(0, c)$: $\frac{1}{\theta}\ln\left(\frac{e^{\theta c} - 1}{\theta c}\right)$;
  - Bernoulli $(0, a)$ berpeluang $p$: $\frac{1}{\theta}\ln(1 - p + p e^{\theta a})$;
  - Konstan $c$: $c$.
- **Representasi dual:** $Q^*_i = w_i e^{\theta x_i} / M$, $\mathbb{E}_{Q^*}[L] - \text{KL}(Q^* \| P)/\theta = \rho_\theta(L)$.
- **Kuadratur Simpson `4.001` simpul (bobot dinormalisasi):**
  - Gaussian $N(0, \sigma^2)$: $[x_{\min}, x_{\max}] = [-8,5\sigma, \theta\sigma^2 + 8,5\sigma]$;
  - Gamma$(k, 1)$: $[0, (k + 40\sqrt{k})/(1 - \theta)]$;
  - Seragam $(0, c)$: $[0, c]$;
  - $t$-Student ($\nu = 3$) terpotong: $[-B, B]$.
- **CVaR:** $\text{CVaR}_\alpha(L) = \frac{1}{1-\alpha}\int_\alpha^1 \text{VaR}_u\,du$; bentuk tertutup Gaussian $\sigma \phi(z_\alpha)/(1-\alpha)$, penyeberangan $\theta^* = 2\,\text{CVaR}_\alpha/\sigma^2$.

## 3. Grid Eksperimen (`756` Sel)

- **`17` distribusi dasar $\times$ `24` $\theta$ = `408` sel:**
  - `Standar` (`0,01; 0,02; 0,05; 0,1; 0,15; 0,2; 0,3; 0,4; 0,5; 0,75; 1; 1,25; 1,5; 1,75; 2; 2,5; 3; 3,5; 4; 5; 6; 7; 8; 10`): Gaussian $\sigma \in \{0,5; 1\}$, Seragam $c \in \{1, 2, 4\}$, Bernoulli $a=5, p \in \{0,01; 0,05; 0,1; 0,3\}$, Konstan $c=3$.
  - `Gaussian σ=2` (`θ <= 3`): `0,01; 0,02; 0,05; 0,08; 0,1; 0,15; 0,2; 0,25; 0,3; 0,4; 0,5; 0,6; 0,75; 0,9; 1; 1,25; 1,5; 1,75; 2; 2,25; 2,5; 2,75; 2,9; 3`.
  - `Rendah` (`0,01; 0,02; 0,03; 0,04; 0,05; 0,06; 0,08; 0,10; 0,12; 0,15; 0,18; 0,20; 0,25; 0,30; 0,35; 0,40; 0,45; 0,50; 0,55; 0,60; 0,65; 0,70; 0,75; 0,80`): Gamma $k \in \{1, 2, 4\}$ & $t$ terpotong $B \in \{10, 20, 40\}$.
- **`336` sel aditivitas:** `28` pasangan dari `{gauss_1, gauss_2, unif_1, unif_4, bern_005, bern_030, gamma_2, const_3}` $\times$ `12` $\theta$ (`0,05..3`; pasangan dg `gamma_2` dibatasi `< 0,8`: `0,05; 0,08; 0,10; 0,15; 0,20; 0,25; 0,30; 0,40; 0,50; 0,60; 0,70; 0,75`).
- **`9` sel CVaR Gaussian:** $\sigma \in \{0,5; 1; 2\} \times \alpha \in \{0,9; 0,95; 0,99\}$.
- **`3` sel ekor berat:** $t_3$ terpotong pada $\theta = 0,5$, $B \in \{10, 20, 40\}$.
- Arsip: `cells.csv.gz` (`408` baris) & `additive.csv.gz` (`336` baris), `<= 8 MiB`, `mtime = 0`.

## 4. Jangkar `A1`–`A10`

| ID | Deskripsi | Toleransi | `method` |
|---|---|---|---|
| A1 | Numerik vs bentuk tertutup (`gauss`: `1e-9`, `bern`: `1e-12`, `unif`/`gamma`: `1e-5`) | per keluarga | `independent_method` |
| A2 | Log-sum-exp stabil vs penjumlahan naif ($\theta \max x < 50$, `60` sel) | `1e-12` | `independent_method` |
| A3 | Aditivitas: konvolusi independen $\rho_\theta(L_1+L_2)$ vs $\rho_\theta(L_1)+\rho_\theta(L_2)$ (`60` sel) | `1e-7` | `independent_method` |
| A4 | Dual terpenuhi: $\lvert \mathbb{E}_{Q^*}[L] - \text{KL}(Q^*\|P)/\theta - \rho_\theta \rvert$ di `408` sel dasar | `1e-9` | `exact` |
| A5 | CVaR Gaussian: bentuk tertutup $\sigma\phi(z_\alpha)/(1-\alpha)$ vs ekor numerik & $\theta^*$ | `1e-6` | `independent_method` |
| A6 | Turunan kumulan: $\frac{d}{d\theta}(\theta\rho_\theta) = \mathbb{E}_{Q^*}[L]$ vs beda pusat $h=10^{-5}$ (`60` sel) | `1e-6` | `independent_method` |
| A7 | Konservasi probabilitas: bobot $\ge 0$, jumlah `1`, `0` NaN/Inf di semua sel | `1e-12` | `exact` |
| A8 | Jensen: $\rho_\theta \ge \mathbb{E}[L] - 10^{-12}$ di `408` sel dasar | `1e-12` | `exact` |
| A9 | PRNG `SplitMix64`→`xoshiro256++`, `MulNoFMA`, z-skor mean/var $U(0,1)$ & $\text{Exp}(1)$ $\le z_{\text{crit},A}$ | `z_crit_A` | `exact` |
| A10 | `PLB_ORDER`: pengacakan urutan sel tidak mengubah `grid_checksum_fnv1a` terurut-ID | `0` | `exact` |

## 5. Hipotesis `H1`–`H10` (Deterministik Grid Penuh; Tanpa `se`/`t_stat`/`cohen_d`)

| ID | Klaim (Arah) | Ambang / Falsifier |
|---|---|---|
| H1 | Pengapit: `mean_loss <= rho <= ess_sup` (`1e-9`) di seluruh `408` sel dasar | pelanggaran `= 0` |
| H2 | `rho` tidak turun dalam $\theta$ (`1e-12`) pada tiap `17` deret distribusi | pelanggaran `= 0` |
| H3 | Konveksitas kumulan: $\theta\rho_\theta$ konveks dalam $\theta$ (`>= -1e-9`) pada tiap `17` deret | pelanggaran `= 0` |
| H4 | Aditivitas independen: $\lvert \rho(L_1+L_2) - \rho(L_1) - \rho(L_2)\rvert \le 10^{-7}$ di `336` sel | pelanggaran `= 0` |
| H5 | Dual: `dual_gap <= 1e-9` di `408` sel & `dual_random_max <= rho + 1e-9` di sel ke-`4` | pelanggaran `= 0` |
| H6 | Skala: $\rho_\theta(cL) = c\,\rho_{c\theta}(L)$ untuk $c \in \{0,5; 2\}$ (`<= 1e-9`) pada `60` sel | pelanggaran `= 0` |
| H7 | Penyeberangan CVaR Gaussian: $\theta^*$ (bisection) $= 2\text{CVaR}_\alpha/\sigma^2$ (`1e-9`) & naik dalam $\alpha$ | pelanggaran `= 0` |
| H8 | Sensitivitas ekor: $\rho$ $t_3$ terpotong ($\theta=0,5$) naik dalam $B$ & $\rho(40)/\rho(10) \ge 5$ | kondisi terpenuhi |
| H9 | `PLB_CONSTANT` ($c=3$): `rho = 3` & `excess <= 1e-12` di semua `24` $\theta$ | pelanggaran `= 0` |
| H10 | Batas Bernoulli: $a + \ln(p)/\theta \le \rho \le a$ (`1e-12`) & $a-\rho$ menyusut dalam $\theta$ (`96` sel) | pelanggaran `= 0` |

## 6. Bagian Unik dan Syarat Gagal (`QNT-06`)

- **Bagian unik:** peta `excess = rho - mean_loss`, peta penyeberangan $\theta^*$ terhadap $\text{CVaR}_\alpha$, dan kurva sensitivitas ekor $t_3$ terpotong.
- **Syarat gagal utama:** klaim utama gagal bila (a) `A1`, `A5`, `H1`, atau `H2` gagal, atau (b) `H4` atau `A3` gagal, atau (c) `A4` atau `H5` gagal, atau (d) `H9` gagal (`excess > 1e-12`).
- **Penjaga hampa (`QNT-14`):** `se_floor = 1e-12`, `|t_stat| > 1e3`, `|cohen_d| > 50` (diuji 3-probe sintetis).

## 7. Kriteria `K01`–`K14`

`K01` struktur & volume (`756` sel, `cells.csv.gz` & `additive.csv.gz` `<= 8 MiB`, `0` NaN); `K02` (`A1`, `A2`); `K03` (`A3`); `K04` (`A4`, `A6`); `K05` (`A5`); `K06` (`A7`, `A8`); `K07` (`A9`, `A10`); `K08` (`H1`–`H3`); `K09` (`H4`, `H6`); `K10` (`H5`, `H10`); `K11` (`H7`, `H8`); `K12` bagian unik, `H9`, & syarat gagal `(a)–(d)`; `K13` detektor `hampa`; `K14` determinisme, paritas worker `1` vs `4` in-run, & integritas `spec_sha256`.
