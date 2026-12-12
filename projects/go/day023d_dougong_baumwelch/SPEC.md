# SPEC Terkunci — Dougong (`day023d`, Q43)

- **Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Konsep:** Q43 — Algoritma Baum–Welch (EM) untuk Model Markov Tersembunyi Diskret ($K=2$, $M=3$).
- **Data:** `data_source = "synthetic"`, `seed = 2026121243`, tanpa jaringan.
- **Konstanta Uji Jangkar Stokastik:** `m_A = 7` (`A8`: 3 frekuensi simbol; `A9`: 4 uji momen $U(0,1)$ & $\text{Exp}(1)$), $\alpha_{\text{fam}} = 0,05$, dua sisi, $z_{\text{crit},A} = \Phi^{-1}(1 - 0,05/14) = 2,690110$.

## 1. Pertanyaan Tunggal

Pada HMM diskret dengan $K = 2$ keadaan tersembunyi dan $M = 3$ simbol teramati, apakah algoritma Baum–Welch menaikkan log-likelihood secara monoton dan menemukan parameter pada atau di atas log-likelihood parameter sebenarnya, bagaimana galat pemulihan transisi $A$ dan jumlah iterasi bergantung pada persistensi $\rho$, pemisahan emisi, dan panjang data $T$, dan kapan BIC memilih $K = 2$ atas $K = 1$ (batas identifiabilitas)?

## 2. Model & Rumus Terkunci

- **Forward berskala:** $\alpha_1 = \pi \circ B[:, x_1]$, $c_1 = \sum \alpha_1$, $\alpha_1 \leftarrow \alpha_1 / c_1$; untuk $t = 2 \dots T$: $\alpha_t = (\alpha_{t-1} A) \circ B[:, x_t]$, $c_t = \sum \alpha_t$, $\alpha_t \leftarrow \alpha_t / c_t$; $\log L = \sum_{t=1}^T \ln c_t$.
- **Backward berskala:** $\beta_T = \mathbf{1}$, $\beta_t = A (B[:, x_{t+1}] \circ \beta_{t+1}) / c_{t+1}$.
- **Posterior & transisi harapan:** $\gamma_t = \alpha_t \circ \beta_t$; $\xi_t(i, j) = \alpha_t(i) A[i][j] B[j, x_{t+1}] \beta_{t+1}(j) / c_{t+1}$.
- **Langkah M:** $\pi_i = \gamma_1(i)$, $A_{ij} = \sum_t \xi_t(i, j) / \sum_j \sum_t \xi_t(i, j)$, $B_{im} = \sum_{t: x_t = m} \gamma_t(i) / \sum_t \gamma_t(i)$.
- **Viterbi:** ruang log dengan pelacakan balik; pemecah seri memilih indeks keadaan terkecil.
- **Pemilihan model BIC:** $\text{BIC} = -2 \log L + d \ln T$ dengan $d = K(K-1) + K(M-1) + (K-1) = 7$ untuk $K = 2$, dan $d = M - 1 = 2$ untuk $K = 1$ (MLE tertutup dari frekuensi simbol).
- **Pembangkitan data:** $z_1 \sim \pi_{\text{true}} = (0,5; 0,5)$, $A_{\text{true}} = \begin{pmatrix} \rho & 1-\rho \\ 1-\rho & \rho \end{pmatrix}$; emisi `lemah` `[[0,6; 0,3; 0,1], [0,1; 0,3; 0,6]]`, `sedang` `[[0,7; 0,25; 0,05], [0,05; 0,25; 0,7]]`, `kuat` `[[0,8; 0,15; 0,05], [0,05; 0,15; 0,8]]`.
- **EM & pelurusan label:** inisialisasi acak baris $A_0, B_0 \sim \text{Dirichlet}(3)$ dari `(seed, cellIdx, datasetIdx, startIdx)`, $\pi_0 = (0,5; 0,5)$, berhenti bila kenaikan $\log L < 10^{-9}$ atau `300` evaluasi forward; tukar keadaan jika $B[0][0] < B[1][0]$; $\text{err}_A = \max_{ij} \lvert \hat{A}_{ij} - A_{\text{true},ij} \rvert$.

## 3. Grid Eksperimen (`39` Sel, `936` Dataset)

- $\rho \in \{0,6; 0,8; 0,9; 0,97\}$ (`4`) $\times$ pemisahan $\in \{\text{lemah}, \text{sedang}, \text{kuat}\}$ (`3`) $\times T \in \{100, 200, 400\}$ (`3`) = `36` sel HMM.
- Ditambah `3` sel plasebo iid ($T \in \{100, 200, 400\}$, $p = (0,5; 0,3; 0,2)$) $\to$ `39` sel total, masing-masing `24` dataset (`936` dataset), `4` mulai-ulang EM per dataset.
- Arsip keluaran: `cells.csv.gz` (`39` baris) dan `datasets.csv.gz` (`936` baris), keduanya `<= 8 MiB`, `mtime = 0`.

## 4. Jangkar `A1`–`A10`

| ID | Deskripsi | Toleransi | `method` |
|---|---|---|---|
| A1 | `log L` forward berskala vs enumerasi $K^T$ lintasan ($T \le 10, K \in \{2, 3\}$, `40` konfigurasi) | `1e-12` | `independent_method` |
| A2 | Forward berskala vs forward ruang log (log-sum-exp) pada `40` dataset ($T \le 400$) | `1e-9` | `independent_method` |
| A3 | Viterbi vs lintasan terbaik enumerasi ($T \le 10$): lintasan identik & skor log sama | `1e-12` | `independent_method` |
| A4 | Marginal posterior $\gamma$ vs enumerasi ($T \le 8$) | `1e-12` | `independent_method` |
| A5 | Konsistensi hitungan harapan: $\sum_j \xi_t(i, j) = \gamma_t(i)$, $\sum_i \gamma_t(i) = 1$, `0` NaN | `1e-12` | `exact` |
| A6 | $K = 1$: satu langkah EM sama dengan MLE tertutup (frekuensi simbol) | `1e-12` | `exact` |
| A7 | Kestasioneran: satu langkah EM tambahan setelah konvergen ubah $\log L < 10^{-8}$ (`20` dataset) | `1e-8` | `exact` |
| A8 | Pembangkit data: frekuensi simbol empiris ($T = 20.000$) vs $\pi_{\text{stat}} B$, $\lvert z \rvert \le z_{\text{crit},A}$ | `z_crit_A` | `independent_method` |
| A9 | PRNG `SplitMix64`→`xoshiro256++`, `MulNoFMA`, z-skor mean/var $U(0,1)$ & $\text{Exp}(1)$ $\le z_{\text{crit},A}$ | `z_crit_A` | `exact` |
| A10 | `PLB_ORDER`: pengacakan urutan sel tidak mengubah `grid_checksum_fnv1a` terurut-ID | `0` | `exact` |

## 5. Hipotesis `H1`–`H10` (Grid Penuh; Tanpa `se`/`t_stat`/`cohen_d`)

| ID | Klaim (Arah) | Ambang / Falsifier |
|---|---|---|
| H1 | Monotonitas EM: $\Delta \log L \ge -10^{-9}$ di semua iterasi, mulai-ulang, & dataset | pelanggaran `= 0` |
| H2 | EM terbaik menyamai kebenaran: `ll_best >= ll_true - 1e-6` pada `>= 95%` dataset HMM | proporsi `>= 0,95` |
| H3 | Skor Viterbi $\le \log L + 10^{-12}$ di seluruh `936` dataset | pelanggaran `= 0` |
| H4 | Galat menyusut: rata-rata `err_A(T=400) < err_A(T=100)` pada `>= 75%` dari `12` pasangan $(\rho, \text{sep})$ | proporsi `>= 0,75` |
| H5 | Persistensi mempercepat EM: rata-rata `iters_best(rho=0,97) < iters_best(rho=0,6)` di `9` pasangan $(\text{sep}, T)$ | pelanggaran `= 0` |
| H6 | BIC memilih $K = 2$ pada `>= 85%` dataset dengan $T = 400$ & $\rho \ge 0,9$ | proporsi `>= 0,85` |
| H7 | Optimum lokal: rata-rata `frac_best(lemah) < frac_best(kuat)` pada `>= 75%` dari `12` pasangan $(\rho, T)$ | proporsi `>= 0,75` |
| H8 | Invarian label: tukar keadaan model terbaik ubah $\log L \le 10^{-9}$ di seluruh dataset | pelanggaran `= 0` |
| H9 | `PLB_IID`: pada `72` dataset iid, BIC memilih $K = 1$ pada `>= 90%` dataset | proporsi `>= 0,90` |
| H10 | Batas identifiabilitas: pada $\rho = 0,6$, `lemah`, $T = 400$, BIC memilih $K = 2$ pada `<= 50%` dataset | proporsi `<= 0,50` |

## 6. Bagian Unik dan Syarat Gagal (`QNT-06`)

- **Bagian unik:** peta `err_A`, `iters_best`, `frac_best`, dan pilihan BIC menurut $\rho$, pemisahan emisi, dan $T$, termasuk batas identifiabilitas.
- **Syarat gagal utama:** klaim utama gagal bila (a) `A1`, `A3`, `A4`, atau `H1` gagal, atau (b) `H2` gagal, atau (c) `H9` gagal (BIC memilih $K=2$ pada iid), atau (d) `H10` gagal (batas identifiabilitas tak teramati).
- **Penjaga hampa (`QNT-14`):** `se_floor = 1e-12`, `|t_stat| > 1e3`, `|cohen_d| > 50` (diuji 3-probe sintetis).

## 7. Kriteria `K01`–`K14`

`K01` struktur & volume (`39` sel, `936` dataset, arsip `<= 8 MiB`, `0` NaN); `K02` (`A1`–`A2`); `K03` (`A3`–`A4`); `K04` (`A5`–`A6`); `K05` (`A7`–`A8`); `K06` (`A9`–`A10`); `K07` (`H1`, `H3`); `K08` (`H2`, `H8`); `K09` (`H4`, `H5`); `K10` (`H6`, `H7`); `K11` (`H9`, `H10`); `K12` bagian unik & syarat gagal `(a)–(d)`; `K13` detektor `hampa`; `K14` determinisme, paritas worker `1` vs `4` in-run, dan integritas `spec_sha256`.
