# SPEC Terkunci — Tulou (`day023e`, Q37)

- **Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Konsep:** Q37 — Sistem Bonus–Malus Asuransi (Rantai Markov Kelas Premi, Heterogenitas Gamma, Relativitas Optimal, & Efisiensi Loimaranta).
- **Data:** `data_source = "synthetic"`, `seed = 2026121237`, tanpa jaringan.
- **Konstanta Uji Jangkar Stokastik:** `m_A = 4` (`A9`: 4 uji momen $U(0,1)$ & $\text{Exp}(1)$), $\alpha_{\text{fam}} = 0,05$, dua sisi, $z_{\text{crit},A} = \Phi^{-1}(1 - 0,05/8) = 2,497705$.

## 1. Pertanyaan Tunggal

Pada sistem bonus-malus dengan kelas $0 \dots S$ (bebas klaim turun satu kelas, tiap klaim naik $k$ kelas, batas atas $S$) dan klaim Poisson($\lambda$) dengan $\lambda$ heterogen Gamma, apakah distribusi stasioner rantai kelas, relativitas optimal $\mathbb{E}[\lambda \mid \text{kelas}]$ (monoton naik dalam kelas), dan efisiensi Loimaranta $\eta(\lambda)$ berperilaku seperti teori, dan bagaimana kekuatan penalti $k$ dan jumlah kelas $S$ menentukan porsi varians $\lambda$ yang dijelaskan sistem ($R^2$) serta lamanya sistem mencapai keadaan stasioner?

## 2. Model & Rumus Terkunci

- **Transisi kelas $c \in \{0, \dots, S\}$:** $N \sim \text{Poisson}(\lambda)$ dengan ekor $n > 40$ dilipat ke $n = 40$. $N = 0 \implies c' = \max(c - 1, 0)$; $N = n \ge 1 \implies c' = \min(c + kn, S)$.
- **Distribusi stasioner $\pi(\lambda)$:** solusi $\pi P(\lambda; S, k) = \pi$, $\sum_c \pi_c = 1$ via eliminasi Gauss pivot parsial (mengganti baris persamaan terakhir dengan normalisasi).
- **Heterogenitas Gamma & kuadratur:** $\lambda \sim \text{Gamma}(a, \text{rata-rata } m)$ (laju $\beta = a/m$). Kuantil $\lambda_{\text{maks}}$ pada $1 - 10^{-12}$ lewat bisection fungsi gamma takterlengkap teratur $P(a, \beta\lambda)$. Kuadratur Simpson komposit `2.001` simpul dalam koordinat halus $u = \sqrt{\lambda} \in [0, \sqrt{\lambda_{\text{maks}}}]$ ($\lambda = u^2$, $d\lambda = 2u\,du$) untuk menghilangkan singularitas $a = 0,5$ di $\lambda = 0$.
- **Relativitas optimal & $R^2$:** $p_c = \int \pi_c(\lambda) g(\lambda)\,d\lambda$, $r_c = \mathbb{E}[\lambda \mid c] = \frac{1}{p_c}\int \lambda \pi_c(\lambda) g(\lambda)\,d\lambda$, keseimbangan $\sum_c p_c r_c = m$, $R^2 = \frac{\sum_c p_c (r_c - m)^2}{m^2/a}$.
- **Efisiensi Loimaranta:** dengan $\rho_c = 1 + 0,15c$, $\eta(\lambda) = \frac{d \ln \mathbb{E}_\pi[\rho]}{d \ln \lambda}$ via beda pusat pada $\ln\lambda$ dengan $h = 10^{-4}$.
- **Waktu pencampuran:** $t_{\text{mix}}(\lambda) = \min\{t \ge 1 : \text{TV}(\delta_0 P^t, \pi) < 0,01\}$, dibatasi maksimum `500`.

## 3. Grid Eksperimen (`570` Sel)

- $S \in \{5, 9, 14\}$ (`3`), $k \in \{1, 2, 3, 4\}$ (`4`).
- **Sel $\lambda$ (`480` sel):** $\lambda_i = 0,02 + 0,58 \cdot i / 39$, $i = 0 \dots 39$ (`40` titik). Indeks terdekat $\lambda = 0,30$ untuk `H7`: `i = 19` ($\lambda_{19} = 0,302564$), dibandingkan dengan `i = 0` ($\lambda_0 = 0,02$).
- **Sel portofolio (`72` sel):** $a \in \{0,5; 1; 3\}$ (`3`) $\times m \in \{0,08; 0,15\}$ (`2`) $\times S$ (`3`) $\times k \in \{1, 2, 3, 4\}$ (`4`).
- **Sel plasebo `k = 0` (`18` sel):** $a$ (`3`) $\times m$ (`2`) $\times S$ (`3`).
- Arsip: `lambda.csv.gz` (`480` baris) dan `portfolio.csv.gz` (`90` sel dalam format panjang per kelas, `<= 8 MiB`), `mtime = 0`.

## 4. Jangkar `A1`–`A10`

| ID | Deskripsi | Toleransi | `method` |
|---|---|---|---|
| A1 | $\pi$ eliminasi Gauss vs iterasi daya ($10^5$ langkah, tol $10^{-14}$) pada `60` sel $\lambda$ | `1e-10` | `independent_method` |
| A2 | Kasus $S = 1$: $\pi_1 = 1 - e^{-\lambda}$ tertutup di seluruh `40` $\lambda$ & $k \in \{1, 2\}$ | `1e-12` | `independent_method` |
| A3 | Campuran Poisson–Gamma vs PMF Binomial Negatif tertutup ($n = 0 \dots 10$, `6` $(a, m)$) | `1e-7` | `independent_method` |
| A4 | Keseimbangan finansial $\lvert \sum p_c r_c - m \rvert$ pada seluruh `72` sel portofolio | `1e-8` | `exact` |
| A5 | Optimalitas kuadrat: $\text{Var}(\lambda)(1-R^2) = \mathbb{E}[\lambda^2] - \sum p_c r_c^2$ & `200` perturbasi acak | `1e-8` | `independent_method` |
| A6 | $P$ stokastik baris ($\sum_j P_{ij} = 1, P_{ij} \ge 0$) & `0` NaN/Inf di seluruh $\lambda, S, k$ | `1e-12` | `exact` |
| A7 | $\eta$: beda pusat $h = 10^{-4}$ vs Richardson ($h/2$) pada `60` sel | `1e-6` | `independent_method` |
| A8 | Kontraksi $\text{TV}(\delta_0 P^t, \pi)$ tidak naik dalam $t$ pada `40` sel | `1e-12` | `exact` |
| A9 | PRNG `SplitMix64`→`xoshiro256++`, `MulNoFMA`, z-skor mean/var $U(0,1)$ & $\text{Exp}(1)$ $\le z_{\text{crit},A}$ | `z_crit_A` | `exact` |
| A10 | `PLB_ORDER`: pengacakan urutan sel tidak mengubah `grid_checksum_fnv1a` terurut-ID | `0` | `exact` |

## 5. Hipotesis `H1`–`H10` (Deterministik Grid Penuh; Tanpa `se`/`t_stat`/`cohen_d`)

| ID | Klaim (Arah) | Ambang / Falsifier |
|---|---|---|
| H1 | Stasioner valid ($\lvert \pi P - \pi \rvert_\infty \le 10^{-12}$, $\lvert \sum \pi - 1 \rvert \le 10^{-12}$, $\pi \ge -10^{-14}$) di `480` sel $\lambda$ | pelanggaran `= 0` |
| H2 | `mean_class` tidak turun dalam $\lambda$ (`1e-12`) untuk tiap $(S, k)$ | pelanggaran `= 0` |
| H3 | `mean_class` tidak turun dalam $k$ (`1e-12`) untuk tiap $(S, \lambda)$ | pelanggaran `= 0` |
| H4 | Relativitas optimal `r_c` tidak turun dalam $c$ (`1e-12`) di seluruh `72` sel portofolio $k \ge 1$ | pelanggaran `= 0` |
| H5 | $R^2$ tidak turun dalam $S$ ($S=5 \le 9 \le 14$) untuk tiap $(k, a, m)$ | pelanggaran `= 0` |
| H6 | $R^2$ tidak monoton dalam $k$: $\arg\max_k R^2 \in \{2, 3\}$ pada `>= 75%` dari `18` kombinasi $(S, a, m)$ | proporsi `>= 0,75` |
| H7 | Pencampuran melambat di $\lambda$ menengah: $t_{\text{mix}}(\lambda_{19}) > t_{\text{mix}}(\lambda_0)$ di `12` $(S, k)$ | pelanggaran `= 0` |
| H8 | Efisiensi puncak interior: $\arg\max_\lambda \eta$ bukan ujung grid & $\eta(\lambda_0) < 0,05$ di `12` $(S, k)$ | pelanggaran `= 0` |
| H9 | `PLB_NOMALUS` ($k = 0$): $p_0 \ge 1 - 10^{-9}$ dan $R^2 \le 10^{-9}$ di seluruh `18` sel plasebo | pelanggaran `= 0` |
| H10 | Puncak efisiensi $\max_\lambda \eta$ tidak naik dalam $k = 1 \dots 4$ untuk tiap $S$ | pelanggaran `= 0` |

## 6. Bagian Unik dan Syarat Gagal (`QNT-06`)

- **Bagian unik:** peta `mean_class`, $\eta$, dan $t_{\text{mix}}$ menurut $(\lambda, S, k)$, serta tabel $R^2$ dan relativitas optimal $r_c$ menurut $(S, k, a, m)$.
- **Syarat gagal utama:** klaim utama gagal bila (a) `A1`, `A2`, atau `H1` gagal, atau (b) `H4` atau `A4` gagal, atau (c) `H6` gagal ($R^2$ monoton dalam $k$), atau (d) `H9` gagal ($R^2 > 10^{-9}$ pada `k=0`).
- **Penjaga hampa (`QNT-14`):** `se_floor = 1e-12`, `|t_stat| > 1e3`, `|cohen_d| > 50` (diuji 3-probe sintetis).

## 7. Kriteria `K01`–`K14`

`K01` struktur & volume (`570` sel, arsip `<= 8 MiB`, `0` NaN); `K02` (`A1`, `A2`, `A6`); `K03` (`A3`, `A4`); `K04` (`A5`); `K05` (`A7`, `A8`); `K06` (`A9`, `A10`); `K07` (`H1`–`H3`); `K08` (`H4`, `H5`); `K09` (`H6`, `H10`); `K10` (`H7`, `H8`); `K11` (`H9`); `K12` bagian unik & syarat gagal `(a)–(d)`; `K13` detektor `hampa`; `K14` determinisme, paritas worker `1` vs `4` in-run, dan integritas `spec_sha256`.
