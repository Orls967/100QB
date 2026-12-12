# SPEC.md — Mesta (`day023b`, Konsep Q50)

**Status:** TERKUNCI sebelum eksekusi penuh. Perubahan setelah penguncian dilarang; segala koreksi dicatat sebagai errata pada dokumen penjelasan.

## 1. Identitas dan Pertanyaan Tunggal

- **Sesi / Proyek:** `day023b` — `Mesta` (`projects/go/day023b_mesta_gittins`)
- **Konsep / Skala / Bahasa:** `Q50`, `quant` skala penuh, Go `1.22+` (standard library murni, `0` `require` eksternal)
- **Sumber Data & Seed Terkunci:** `data_source = "synthetic"`, `seed = 2026121250`
- **Pertanyaan Tunggal:** Pada bandit Bernoulli berdiskon $\beta$ dengan prior Beta, apakah indeks Gittins $\nu(s, f)$ (nilai pensiun $M$ yang membuat pemain tak peduli antara melanjutkan dan pensiun) memenuhi $\nu \ge \text{rata-rata posterior}$, naik dalam $s$, turun dalam $f$, naik dalam $\beta$; apakah kebijakan "tarik lengan berindeks tertinggi" pada dua lengan mencapai nilai harapan mendekati optimum pemrograman dinamik; dan seberapa jauh kebijakan serakah (rata-rata posterior tertinggi) tertinggal?

## 2. Model Matematis Terkunci

### 2.1 Prior Beta dan Kalibrasi Pensiun Indeks Gittins

- Lengan Bernoulli dengan prior $\text{Beta}(a, b)$ dan amatan $(s, f)$ memiliki rata-rata posterior:
  $$m(a, b, s, f) = \frac{a + s}{a + b + s + f}.$$
- Faktor diskon $\beta \in \{0,3; 0,5; 0,7; 0,8\}$. Nilai pensiun $M \in [0, 1]$ memberikan imbalan pensiun seketika $R = \frac{M}{1 - \beta}$.
- Pemrograman dinamik mundur berhingga hingga kedalaman $D = D(\beta)$ di atas keadaan $(s+i, f+j)$ ($0 \le d = i + j \le D$):
  - Kondisi terminal ($d = D$): $W_M(s+i, f+j) = \max\!\left(R,\; \frac{m(a, b, s+i, f+j)}{1 - \beta}\right)$ (batas atas nilai lengan diketahui dengan galat pemotongan $\le \beta^D / (1-\beta)$).
  - Rekursi mundur ($d < D$):
    $$W_M(s+i, f+j) = \max\!\Big(R,\; m_{\text{cur}}\big(1 + \beta W_M(s+i+1, f+j)\big) + (1 - m_{\text{cur}})\beta W_M(s+i, f+j+1)\Big).$$
- **Tabel kedalaman terkunci ($\beta^D \le 10^{-10}$):**
  - $\beta = 0,3 \implies D = 20$ ($\beta^D = 3,49 \times 10^{-11}$)
  - $\beta = 0,5 \implies D = 34$ ($\beta^D = 5,82 \times 10^{-11}$)
  - $\beta = 0,7 \implies D = 65$ ($\beta^D = 8,48 \times 10^{-11}$)
  - $\beta = 0,8 \implies D = 104$ ($\beta^D = 8,31 \times 10^{-11}$)
- Indeks Gittins $\nu(s, f)$ adalah $M$ terkecil sehingga $W_M(s, f) = R$, dicari dengan **bisection pada $[0, 1]$ selama `50` iterasi** (lebar interval $2^{-50} \approx 8,88 \times 10^{-16} \le 10^{-15}$).
- Metrik sel indeks: `nu`, `post_mean`, `bonus = nu - post_mean`, `iters = 50`, `depth = D(beta)`, `tail_bound = beta^D`.

### 2.2 Kebijakan Dua Lengan Horizon Berhingga $N$

- Keadaan $(s_1, f_1, s_2, f_2)$ dengan total tarikan $t = s_1 + f_1 + s_2 + f_2 \in \{0, \dots, N-1\}$ ($N \in \{24, 30, 36\}$). Pada $t = N$, nilai terminal adalah $0$.
- Nilai eksak oleh pemrograman dinamik mundur:
  - **Optimum ($V^*$):** $V^*(x) = \max(Q_0^*(x), Q_1^*(x))$ dengan $Q_\ell^*(x) = m_\ell(1 + \beta V^*(x + e_{s,\ell})) + (1 - m_\ell)\beta V^*(x + e_{f,\ell})$.
  - **Kebijakan Indeks Gittins ($V_{\text{Gi}}$):** memilih lengan $\ell = \arg\max_{\ell \in \{0,1\}} \nu_\ell$; seri dalam $10^{-12}$ memilih lengan `0`.
  - **Kebijakan Serakah ($V_{\text{Gr}}$):** memilih lengan $\ell = \arg\max_{\ell \in \{0,1\}} m_\ell$; seri dalam $10^{-12}$ memilih lengan `0`.
- Celah: `gap_gi = v_opt - v_gittins`, `gap_gr = v_opt - v_greedy`, jumlah keadaan `n_states = C(N + 3, 4)` (`17.550` untuk $N=24$, `40.920` untuk $N=30$, `82.251` untuk $N=36$).

## 3. Grid Eksperimen Terkunci

- $\beta \in \{0,3; 0,5; 0,7; 0,8\}$ (4)
- Prior $(a, b) \in \{(1,1), (2,1), (1,2), (2,2), (1,3), (3,1)\}$ (6, indeks `P0`..`P5`)
- **Sel indeks (`16.872`):** seluruh $(s, f)$ dengan $s + f \le 36$ (`703` keadaan) untuk setiap $(\beta, \text{prior}) \implies 4 \times 6 \times 703 = 16.872$ sel, ID kanonik `IDX_B%d_P%d_S%02d_F%02d`.
- **Sel kebijakan (`432`):** pasangan terurut `(prior_1, prior_2)` (`36`) × $\beta$ (`4`) × $N \in \{24, 30, 36\}$ (`3`) $= 432$ sel, ID kanonik `POL_B%d_P%d_Q%d_N%02d`.
- Total sel: `17.304`. Arsip: `index.csv.gz` (`16.872` baris data) dan `policy.csv.gz` (`432` baris data), keduanya `<= 8 MiB`, `mtime = 0`.

## 4. Jangkar `A1`–`A10`

Bonferroni stokastik pada `A9`: $m_A = 4$ uji (mean & varians dua uji sampel `Beta(1,1)` / seragam & `Beta(2,2)` dari eksponensial/Gamma PRNG), $\alpha_A = 0,05$ dua sisi, $z_{\text{crit},A} = \Phi^{-1}(1 - 0,05/8) \approx 2,4977$.

| ID | Deskripsi | Toleransi | `method` |
|---|---|---|---|
| A1 | Indeks kalibrasi pensiun vs *restart-in-state* Katehakis–Veinott (iterasi nilai sampai `1e-13`, kedalaman sama) pada `48` keadaan | `1e-8` | `independent_method` |
| A2 | Identitas kalibrasi: rekursi maju independen $W_\nu(s, f)$ vs $\nu/(1-\beta)$ pada `48` keadaan | `1e-8` | `independent_method` |
| A3 | Identitas pergeseran posterior $\nu((a,b), s, f) == \nu((a+s, b+f), 0, 0)$ pada pasangan di grid | `1e-12` | `exact` |
| A4 | Nilai terbitan Gittins: $\beta = 0,9$, $\text{Beta}(1,1)$, $\nu(0,0)$ vs `0,7029` ($D = 250$) | `3e-4` | `independent_method` |
| A5 | Batas lengan diketahui: $\text{Beta}(10^6, 10^6)$ pada $\beta \in \{0,5; 0,8\}$: $\lvert \nu - 0,5 \rvert$ | `1e-4` | `independent_method` |
| A6 | Dua metode `V*`: rekursi mundur vs rekursi maju bermemo terpisah pada `20` sel kebijakan `N=24` | `1e-12` | `independent_method` |
| A7 | Konservasi probabilitas: $m, 1-m \ge 0$, $m+(1-m)=1$, $m \in (0,1)$, `0` NaN/Inf | `1e-12` | `exact` |
| A8 | Aturan seri deterministik: keadaan simetris memilih lengan `0` pada `V_Gi` & `V_Gr`; evaluasi identik | `0` | `exact` |
| A9 | PRNG `SplitMix64`→`xoshiro256++`, `MulNoFMA`, z-skor mean/var $\le z_{\text{crit},A}$ ($m_A = 4$) | `z_crit_A` | `exact` |
| A10 | `PLB_ORDER`: pengacakan urutan proses sel tidak mengubah `grid_checksum_fnv1a` terurut-ID | `0` | `exact` |

## 5. Hipotesis `H1`–`H10` (Deterministik Grid Penuh; Tanpa `se`/`t_stat`/`cohen_d`)

| ID | Klaim (Arah) | Ambang / Falsifier |
|---|---|---|
| H1 | $\nu \ge m - 10^{-9}$ pada seluruh `16.872` sel indeks | pelanggaran `= 0` |
| H2 | $\nu(s+1, f) \ge \nu(s, f) - 10^{-9}$ pada semua pasangan tetangga $s+1+f \le 36$ | pelanggaran `= 0` |
| H3 | $\nu(s, f+1) \le \nu(s, f) + 10^{-9}$ pada semua pasangan tetangga $s+f+1 \le 36$ | pelanggaran `= 0` |
| H4 | $\nu$ tak turun dalam $\beta \in \{0,3; 0,5; 0,7; 0,8\}$ untuk tiap `(prior, s, f)` (`1e-9`) | pelanggaran `= 0` |
| H5 | Bonus eksplorasi $\nu - m$ menurun pada diagonal $s = f$ (`1..18`) untuk tiap `β`, prior | pelanggaran `= 0` |
| H6 | Kebijakan indeks hampir optimum: `gap_gi <= 1e-3` pada `>= 95%` dari `432` sel kebijakan | proporsi `>= 0,95` |
| H7 | Kebijakan indeks tidak lebih buruk dari serakah: `gap_gi <= gap_gr + 1e-9` pada `>= 95%` sel | proporsi `>= 0,95` |
| H8 | Struktur optimum: `v_opt >= v_gittins - 1e-12` dan `v_opt >= v_greedy - 1e-12` | pelanggaran `= 0` |
| H9 | `PLB_SWAP`: tukar lengan `(p1, p2)` vs `(p2, p1)` memberi $\lvert \Delta v_{\text{opt}} \rvert \le 10^{-12}$ & $\lvert \Delta v_{\text{gi}} \rvert \le 10^{-6}$ | pelanggaran `= 0` |
| H10 | Stabilitas pemotongan: setiap sel indeks ke-`7` memiliki $\lvert \nu_D - \nu_{D+30} \rvert \le 10^{-8}$ pada `>= 99%` sampel | proporsi `>= 0,99` |

## 6. Bagian Unik dan Syarat Gagal (`QNT-06`)

- **Bagian unik:** peta bonus eksplorasi $\nu - m$ menurut $(\beta, \text{prior}, s, f)$ serta tabel celah `gap_gi` vs `gap_gr` menurut $(\beta, N, \text{pasangan prior})$.
- **Syarat gagal utama:** klaim utama gagal bila (a) `A1`, `A2`, `A4`, atau `H1`–`H3` gagal, atau (b) `H6` gagal, atau (c) `max(gap_gr) < 1e-4`, atau (d) `H10` gagal.
- **Penjaga hampa (`QNT-14`):** `se_floor = 1e-12`, `|t_stat| > 1e3`, `|cohen_d| > 50` (diuji 3-probe sintetis).

## 7. Kriteria `K01`–`K14`

`K01` struktur & volume (`17.304` sel, `index.csv.gz` & `policy.csv.gz` `<= 8 MiB`, `0` NaN); `K02` (`A1`–`A3`); `K03` (`A4`–`A5`); `K04` (`A6`–`A8`); `K05` (`A9`–`A10`); `K06` (`H1`–`H3`); `K07` (`H4`–`H5`); `K08` (`H6`–`H7`); `K09` (`H8`); `K10` (`H9`–`H10`); `K11` (`A10`); `K12` bagian unik & syarat gagal `(a)–(d)`; `K13` detektor `hampa`; `K14` determinisme, paritas worker `1` vs `4` in-run, dan integritas `spec_sha256`.
