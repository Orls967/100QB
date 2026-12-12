# SPEC.md — Koinonia (`day023c`, Konsep Q28)

**Status:** TERKUNCI sebelum eksekusi penuh. Perubahan setelah penguncian dilarang; segala koreksi dicatat sebagai errata pada dokumen penjelasan.

## 1. Identitas dan Pertanyaan Tunggal

- **Sesi / Proyek:** `day023c` — `Koinonia` (`projects/go/day023c_koinonia_glosten`)
- **Konsep / Skala / Bahasa:** `Q28`, `quant` skala penuh, Go `1.22+` (standard library murni, `0` `require` eksternal)
- **Sumber Data & Seed Terkunci:** `data_source = "synthetic"`, `seed = 2026121228`
- **Pertanyaan Tunggal:** Pada model Glosten–Milgrom dengan nilai aset dua keadaan $V \in \{0, 1\}$, apakah $\text{ask} = \mathbb{E}[V \mid \text{beli}]$ dan $\text{bid} = \mathbb{E}[V \mid \text{jual}]$ memberi spread positif yang naik dalam proporsi trader berinformasi $\mu$, apakah posterior pembuat pasar adalah martingale dan konvergen ke kebenaran, dan bagaimana keuntungan harapan trader berinformasi bergantung pada $\mu$ (menyimpang dari monotonitas)?

## 2. Model Matematis Terkunci

- Nilai fundamental aset $V \in \{0, 1\}$ dengan prior $P(V=1) = p_0$.
- Pada setiap perdagangan: dengan peluang $\mu$, trader berinformasi datang (membeli jika $V=1$, menjual jika $V=0$); dengan peluang $1 - \mu$, trader tak berinformasi (*noise trader*) datang dan membeli dengan peluang $q$ atau menjual dengan peluang $1 - q$.
- Peluang bersyarat order beli:
  $$b_H = \mu + (1-\mu)q \quad (V=1), \qquad b_L = (1-\mu)q \quad (V=0).$$
- Setelah $n_b$ order beli dan $n_s$ order jual ($t = n_b + n_s$), posterior Bayes pembuat pasar dievaluasi dalam ruang log stabil:
  $$\ell = \ln\frac{p_0}{1-p_0} + n_b \ln\frac{b_H}{b_L} + n_s \ln\frac{1-b_H}{1-b_L}, \qquad p = \sigma(\ell) = \frac{1}{1+e^{-\ell}}.$$
  (Untuk $\mu = 0$, $b_H = b_L = q \implies p = p_0$.)
- Kuotasi ask, bid, mid, dan spread pada posterior $p$:
  $$\text{ask}(p) = \frac{p b_H}{p b_H + (1-p)b_L}, \qquad \text{bid}(p) = \frac{p(1-b_H)}{p(1-b_H) + (1-p)(1-b_L)},$$
  $$\text{spread}(p) = \text{ask}(p) - \text{bid}(p), \qquad \text{mid}(p) = p.$$
- Distribusi eksak $n_b \mid (t, V)$ adalah $\text{Binomial}(t, b_H)$ untuk $V=1$ dan $\text{Binomial}(t, b_L)$ untuk $V=0$, dengan bobot dihitung dalam ruang log faktorial ($\ln t! - \ln n_b! - \ln(t-n_b)! + n_b \ln b + (t-n_b)\ln(1-b)$).
- **Metrik per sel ($t = 0 \dots 300$):**
  - `ask_t`, `bid_t`, `spread_t`, `post_mean_t`: ekspektasi eksak bersyarat $V$ atas $n_b \sim \text{Binomial}(t, b_V)$.
  - `t_learn`: langkah $t \in \{0 \dots 300\}$ pertama di mana $\mathbb{E}[p_t \mid V=1] \ge 0,99$ (jika $V=1$) atau $\mathbb{E}[p_t \mid V=0] \le 0,01$ (jika $V=0$); bernilai `301` jika tidak tercapai.
  - `informed_gain_rate`: laju keuntungan harapan trader berinformasi pada $t=0$ di bawah campuran prior, $\mu \cdot [p_0(1 - \text{ask}_0) + (1-p_0)\text{bid}_0]$.
  - `uninformed_loss_rate`: laju kerugian harapan trader tak berinformasi pada $t=0$, $(1-\mu)\cdot[p_0(q(\text{ask}_0-1)+(1-q)(1-\text{bid}_0)) + (1-p_0)(q\,\text{ask}_0 - (1-q)\text{bid}_0)]$.
  - `spread_ratio`: $\text{spread}_{300} / \text{spread}_0$ (bernilai `1,0` bila $\mu = 0$ karena `spread_0 = 0`).

## 3. Grid Eksperimen Terkunci

- $\mu \in \{0; 0,05; 0,1; 0,15; 0,2; 0,3; 0,4; 0,5; 0,6; 0,7; 0,8; 0,9; 0,95\}$ (`13`; `μ = 0` untuk kontrol plasebo)
- $p_0 \in \{0,05; 0,1; 0,2; 0,3; 0,4; 0,5; 0,6; 0,7; 0,8; 0,9; 0,95\}$ (`11`)
- $q \in \{0,3; 0,5; 0,7\}$ (`3`), $V \in \{1, 0\}$ (`2`)
- Total: `13 × 11 × 3 × 2 = 858` sel dengan ID kanonik `GM_M%02d_P%02d_Q%d_V%d`.
- Arsip: `cells.csv.gz` (`858` baris) dan `paths.csv.gz` (`858 × 10 = 8.580` baris pada $t \in \{0, 1, 2, 5, 10, 25, 50, 100, 200, 300\}$), keduanya `<= 8 MiB`, `mtime = 0`.

## 4. Jangkar `A1`–`A10`

Bonferroni stokastik atas `A5` (`3` uji) dan `A9` (`4` uji): $m_A = 7$, $\alpha_A = 0,05$ dua sisi, $z_{\text{crit},A} = \Phi^{-1}(1 - 0,05/14) \approx 2,6896$.

| ID | Deskripsi | Toleransi | `method` |
|---|---|---|---|
| A1 | Kuotasi tertutup vs enumerasi tabel gabungan $(V, \text{arah})$ pada `200` konfigurasi | `1e-12` | `independent_method` |
| A2 | Kasus simetris $p_0 = 0,5, q = 0,5, t = 0$: `spread == μ` untuk semua `13` nilai $\mu$ | `1e-12` | `independent_method` |
| A3 | Martingale: $p_0 \mathbb{E}[p_t \mid V=1] + (1-p_0)\mathbb{E}[p_t \mid V=0] = p_0$ untuk semua $t = 0 \dots 300$ pada `60` pasangan sel | `1e-10` | `independent_method` |
| A4 | Rekursi binomial vs enumerasi semua $2^t$ urutan perdagangan ($t \le 14$, `20` konfigurasi) | `1e-12` | `independent_method` |
| A5 | Monte Carlo (`20.000` lintasan/sel dari `(seed, cellIdx)`): $\mathbb{E}[p_{25}]$ pada `3` sel vs eksak, $\lvert z \rvert \le z_{\text{crit},A}$ | `z_crit_A` | `independent_method` |
| A6 | Pembuat pasar impas: $\mathbb{E}[\text{laba per perdagangan}] = 0$ di tiap $t$ pada `60` pasangan sel | `1e-10` | `exact` |
| A7 | Identitas pasar: $\mu \cdot G = (1-\mu)\cdot L$ pada $t=0$ di seluruh sel $\mu > 0$ | `1e-10` | `exact` |
| A8 | Konservasi probabilitas: bobot binomial berjumlah `1`, $b_H, b_L \in (0,1)$ ($\mu>0$), $p \in [0,1]$, `0` NaN | `1e-12` | `exact` |
| A9 | PRNG `SplitMix64`→`xoshiro256++`, `MulNoFMA`, z-skor mean/var $U(0,1)$ & $\text{Exp}(1)$ $\le z_{\text{crit},A}$ | `z_crit_A` | `exact` |
| A10 | `PLB_ORDER`: pengacakan urutan proses sel tidak mengubah `grid_checksum_fnv1a` terurut-ID | `0` | `exact` |

## 5. Hipotesis `H1`–`H10` (Deterministik & Proporsi Grid Penuh; Tanpa `se`/`t_stat`/`cohen_d`)

| ID | Klaim (Arah) | Ambang / Falsifier |
|---|---|---|
| H1 | `ask >= post >= bid` (`1e-12`) di semua sel & $t$, dan `spread > 0` di semua sel $\mu > 0$ | pelanggaran `= 0` |
| H2 | Spread $t=0$ tidak turun dalam $\mu$ (`1e-12`) untuk tiap $(p_0, q)$ | pelanggaran `= 0` |
| H3 | Puncak spread $t=0$ terhadap $p_0$ ($\mu > 0$): `0,5` ($q=0,5$), $\le 0,5$ ($q=0,3$), $\ge 0,5$ ($q=0,7$) | pelanggaran `= 0` |
| H4 | Martingale: $\lvert \mathbb{E}[p_t] - p_0 \rvert \le 10^{-10}$ pada seluruh $t$ di seluruh pasangan $(V=1, V=0)$ | pelanggaran `= 0` |
| H5 | Pembelajaran ($\mu > 0$): $\mathbb{E}[p_t \mid V=1]$ tak turun & $\mathbb{E}[p_t \mid V=0]$ tak naik (`1e-12`) | pelanggaran `= 0` |
| H6 | Spread menyusut: `spread_ratio < 1` pada `>= 95%` sel $\mu > 0$ (`792` sel) | proporsi `>= 0,95` |
| H7 | Kecepatan belajar: `t_learn` tak naik dalam $\mu$ untuk tiap $(p_0, q, V)$ | pelanggaran `= 0` |
| H8 | Keuntungan informan tidak monoton: `informed_gain_rate(mu)` di $t=0$ memuncak di $\mu$ interior pada `>= 95%` kombinasi `(p0, q)` | proporsi `>= 0,95` |
| H9 | `PLB_MIRROR_MU0`: (i) cermin $(V,p_0,q) \leftrightarrow (1-V,1-p_0,1-q)$ beri spread sama (`1e-10`); (ii) $\mu=0$: `spread_t=0, post_mean_t=p0` | pelanggaran `= 0` |
| H10 | Pada $\mu = 0$, `t_learn = 301` di seluruh `66` sel | pelanggaran `= 0` |

## 6. Bagian Unik dan Syarat Gagal (`QNT-06`)

- **Bagian unik:** peta spread $t=0$ dan $t=300$ menurut $(\mu, p_0, q)$, kurva keuntungan informan vs $\mu$ (puncak interior), dan tabel `t_learn` menurut $(\mu, p_0)$.
- **Syarat gagal utama:** klaim utama gagal bila (a) `A1`, `A2`, `H1`, atau `H2` gagal, atau (b) `A3` atau `H4` gagal, atau (c) `H8` gagal, atau (d) `H6` gagal.
- **Penjaga hampa (`QNT-14`):** `se_floor = 1e-12`, `|t_stat| > 1e3`, `|cohen_d| > 50` (diuji 3-probe sintetis).

## 7. Kriteria `K01`–`K14`

`K01` struktur & volume (`858` sel, `cells.csv.gz` & `paths.csv.gz` `<= 8 MiB`, `0` NaN); `K02` (`A1`–`A2`); `K03` (`A3`–`A4`); `K04` (`A5`); `K05` (`A6`–`A7`); `K06` (`A8`–`A10`); `K07` (`H1`–`H3`); `K08` (`H4`–`H5`); `K09` (`H6`–`H7`); `K10` (`H8`); `K11` (`H9`–`H10`); `K12` bagian unik & syarat gagal `(a)–(d)`; `K13` detektor `hampa`; `K14` determinisme, paritas worker `1` vs `4` in-run, dan integritas `spec_sha256`.
