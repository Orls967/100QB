# SPEC — Forum (`day022k`, Q30): Pembuat Pasar LMSR, Kerugian Terburuk, dan Identitas KL

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Forum (`day022k`, `projects/go/day022k_forum_lmsr/`, Go `1.22+` stdlib murni, `0` `require` eksternal)
- **Versi standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Konsep:** Q30 — Pembuat pasar *Logarithmic Market Scoring Rule* (LMSR) untuk *prediction market*: kerugian terburuk tertutup $b \ln n$, identitas kerugian per hasil $b \ln(p_i/p_{0,i})$, kerugian harapan $b\,\text{KL}(p\|p_0)$, dan independensi lintasan perdagangan.
- **Pertanyaan tunggal:** *Pada pembuat pasar LMSR dengan fungsi biaya $C(q) = b \ln \sum_j e^{q_j/b}$, apakah kerugian bandar selalu tidak melebihi $b \ln(1/p_{0,i})$ untuk hasil $i$ mana pun, seberapa ketat batas itu, apakah kerugian harapan terhadap kebenaran $p$ sama persis dengan $b\cdot\text{KL}(p\|p_0)$ ketika trader membawa harga ke $p$, dan apakah kerugian benar-benar tidak bergantung pada lintasan perdagangan dan hanya pada keadaan akhir?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar dan tanpa jaringan.
- **Seed tetap:** `seed = 2026121130` (`SplitMix64` $\to$ `xoshiro256++`). Untuk CRN skala $b$, seed per lintasan diturunkan dari `(seed, base_idx(n, prior, alpha, T), path_r)` sehingga sel yang hanya berbeda $b$ memakai aliran acak identik.

## 2. Rumusan Model LMSR & Identitas Analitik

- **Ruang hasil:** $n$ hasil, vektor kuantitas $q \in \mathbb{R}^n$, parameter likuiditas $b > 0$, prior $p_0 \in \Delta^n$ ($\sum_{i=0}^{n-1} p_{0,i} = 1, p_{0,i} > 0$).
- **Inisialisasi:** $q_{0,i} = b \ln p_{0,i}$ sehingga $C(q_0) = 0$ dan $p(q_0) = p_0$.
- **Fungsi biaya stabil (log-sum-exp):** $m = \max_j q_j$,
  $$C(q) = m + b \ln\sum_{j=0}^{n-1} e^{(q_j - m)/b}.$$
- **Harga sesaat:** $p_i(q) = \partial C/\partial q_i = e^{(q_i - m)/b} / \sum_j e^{(q_j - m)/b} \in (0, 1)$, $\sum_i p_i(q) = 1$.
- **Pembayaran bundel $\delta$:** $C(q + \delta) - C(q)$; pergerakan harga ke keyakinan $\tilde{p}$ memakai bundel $\delta_t = b \ln(\tilde{p}_t / p(q_{t-1}))$ (invarian terhadap konstanta aditif pada $\delta_t$).
- **Kerugian bandar untuk hasil $i$:** $\text{loss}_i(q) = (q_i - q_{0,i}) - (C(q) - C(q_0)) = b \ln(p_i(q)/p_{0,i}) \le b \ln(1/p_{0,i}) \le b \ln(1/p_{0,\min})$ (pada prior seragam: $\le b \ln n$).
- **Kerugian harapan & pertidaksamaan Gibbs:** untuk distribusi kebenaran $p$ dan harga akhir $\tilde{p} = p(q_T)$,
  $$\mathbb{E}_p[\text{loss}] = \sum_{i=0}^{n-1} p_i\,\text{loss}_i(q_T) = b\big[\text{KL}(p\|p_0) - \text{KL}(p\|\tilde{p})\big] \le b\,\text{KL}(p\|p_0),$$
  dengan kesamaan eksak ketika $\tilde{p} = p$ ($\text{gibbs\_gap} = b\,\text{KL}(p\|p_0) - \mathbb{E}_p[\text{loss}] = b\,\text{KL}(p\|\tilde{p}) \ge 0$).
- **Harapan KL Dirichlet:** untuk $p \sim \text{Dirichlet}(\alpha\cdot\mathbf{1})$,
  $$\mathbb{E}[b\,\text{KL}(p\|p_0)] = b\left[\psi(\alpha+1) - \psi(n\alpha+1) - \frac{1}{n}\sum_{i=0}^{n-1} \ln p_{0,i}\right],$$
  yang menyederhana menjadi $b[\ln n + \psi(\alpha+1) - \psi(n\alpha+1)]$ pada prior seragam ($\psi$: fungsi digamma).

## 3. Grid Eksperimen (`2.304` Sel, `2.304.000` Lintasan)

- Jumlah hasil $n \in \{2, 3, 4, 5, 6, 8, 10, 12\}$ (`8`)
- Likuiditas $b \in \{0.25, 0.5, 1, 2, 5, 10, 25, 50\}$ (`8`)
- Prior $p_0 \in \{\text{uniform } (1/n),\; \text{linear } (\propto i+1),\; \text{geometric } (\propto 0.5^i),\; \text{spike } (0.5 \text{ pada } i=0, \text{ sisa seragam } 0.5/(n-1))\}$ (`4`)
- Konsentrasi kebenaran $\alpha \in \{0.3, 1, 3\}$ (`3`)
- Banyaknya trader sekuensial $T \in \{1, 5, 20\}$ (`3`)
- Total $8 \times 8 \times 4 \times 3 \times 3 = 2.304$ sel ber-ID tetap `N{nn}_B{bb}_P{p}_A{a}_T{tt}`.
- Per sel $R = 1.000$ lintasan (`2.304.000` lintasan): $p \sim \text{Dirichlet}(\alpha\cdot\mathbf{1})$ (Gamma Marsaglia–Tsang); untuk $t = 1 \dots T$, trader $t$ menggambar derau independen $\eta_t \sim \text{Dirichlet}(\alpha\cdot\mathbf{1})$, membentuk keyakinan $\tilde{p}_t = 0.5\,p + 0.5\,\eta_t$, dan memindahkan harga ke $\tilde{p}_t$; hasil akhir $i^* \sim p$.
- Metrik per sel (spesifik domain Q30): `loss_mean`, `loss_se`, `loss_max_worst`, `bound_worst`, `tightness_max`, `kl_mean_theory`, `kl_mean_emp`, `bound_violations`, `path_indep_err`, `scale_err`, `gibbs_gap_min`.
- Arsip: `outputs/day022k/grid.csv.gz` (`2.304` baris, `<= 8 MiB`, `mtime = 0`, pemformat angka deterministik buatan sendiri).

## 4. Jangkar `A1`–`A10`

- Uji jangkar stokastik: `m_A = 12` (mean & varians Dirichlet pada `6` pasangan uji di `A7`), `alpha_fam = 0.05` dua sisi, `z_crit_A = InvNormCDF(1 - 0.05/24) = 2.865260...`.

| ID | Isi | Toleransi | `method` |
|---|---|---|---|
| A1 | Log-sum-exp stabil vs presisi tinggi (`math/big` 256-bit deret) pada `1.000` vektor tetap | `<= 1e-12` | `independent_method` |
| A2 | Harga: `|sum p_i - 1|`, `p_i in (0, 1)`, & gradien `dC/dq_i = p_i` vs beda hingga sentral | `<= 1e-8` | `analytic` |
| A3 | `q_0 = b ln p0` memberi `C(q_0) = 0` dan `p(q_0) = p0` untuk seluruh `(n, b, prior)` | `<= 1e-12` | `exact` |
| A4 | Identitas `loss_i = b ln(p_i/p0_i)` untuk semua `i` pada `10` lintasan sampel per sel (`23.040` lintasan) | `<= 1e-9` | `exact` |
| A5 | Batas `loss_i <= b ln(1/p0_i)` (uniform: `b ln n`) di seluruh `2.304.000` lintasan | `<= 1e-9` | `exact` |
| A6 | Digamma buatan sendiri vs deret/rekurens independen pada `x in [0.1, 60]` (`600` titik) | `<= 1e-10` | `independent_method` |
| A7 | Sampler Dirichlet (Gamma Marsaglia–Tsang): mean & varians vs teori (`m_A = 12`) | `max|z| <= z_crit_A` | `exact` |
| A8 | Telescoping: jumlah pembayaran bertahap `T` perdagangan = `C(q_T) - C(q_0)` | `<= 1e-9` | `exact` |
| A9 | PRNG vektor tetap (`SplitMix64` $\to$ `xoshiro256++`) & `MulNoFMA` (`//go:noinline`) | `== 0` | `exact` |
| A10 | Plasebo CRN: sel acuan dijalankan lewat dua jalur kode berbeda; bit-identik | `== 0` | `exact` |

## 5. Hipotesis `H1`–`H10`, Bagian Unik, & `K01`–`K14`

- Multiplisitas: `m = 10`, `alpha_fam = 0.05`, dua sisi, `z_crit = InvNormCDF(1 - 0.05/20) = 2.8070337...`.
- Lantai SE: `se_floor = 1e-12`; `hampa` bila `se < se_floor`, `|t_stat| > 1e3`, atau `|cohen_d| > 50` pada uji stokastik (`vacuous_flags`). Hipotesis deterministik/proporsi tidak mencantumkan `se`/`t_stat`/`cohen_d` (`QNT-19`).

| ID | Klaim (arah) | Statistik | Falsifier |
|---|---|---|---|
| H1 | Batas kerugian: `bound_violations = 0` di seluruh `2.304.000` lintasan | pelanggaran `== 0` | satu pelanggaran |
| H2 | Identitas per hasil: `max |loss_i - b ln(p_i/p0_i)| <= 1e-9` di seluruh lintasan & `i` | maksimum `<= 1e-9` | satu pelanggaran |
| H3 | Independensi lintasan: kerugian tak berubah saat perdagangan dipecah (`T` langkah vs 1 langkah, termasuk `T=1` vs `T=20` berkeadaan akhir sama) | `max path_indep_err <= 1e-9` | satu pelanggaran |
| H4 | Skala likuiditas (`PLB_SCALE`): `loss/b` tidak bergantung `b` antar sel CRN yang hanya berbeda `b` | `max scale_err <= 1e-9` | satu pelanggaran |
| H5 | Ketatnya batas: pada probe harga ekstrem (`min_i p_i = 1e-9`, massa pada `argmin p0_i`), `loss_max/(b ln(1/p0_min)) >= 1 - 1e-6` di seluruh `(n, b, prior)` | pelanggaran `== 0` | satu pelanggaran |
| H6 (MC) | Rata-rata KL: pada `>= 98%` sel dengan `T = 1` & prior `uniform`, `|kl_mean_emp - kl_mean_theory| <= z_crit * kl_se` | proporsi `>= 0.98` | proporsi `< 0.98` |
| H7 | Pertidaksamaan Gibbs: `E_p[loss] <= b*KL(p||p0)` (`gibbs_gap_min >= -1e-9`) di seluruh lintasan, & kesamaan `<= 1e-9` saat `p_tilde = p` | pelanggaran `== 0` | satu pelanggaran |
| H8 | Prior condong menaikkan batas terburuk: `bound_worst(prior != uniform) > bound_worst(uniform)` untuk setiap `(n, b)` | pelanggaran `== 0` | satu pelanggaran |
| H9 | Kerugian harapan naik dengan `n` pada `uniform`, `alpha = 1`, `T = 1`: `kl_mean_theory` strictly increasing dalam `n` untuk setiap `b` | pelanggaran `== 0` | satu pelanggaran |
| H10 (plasebo) | `PLB_ROUNDTRIP`: beli `delta` lalu jual `-delta` memberi biaya bersih `0` & kerugian tak berubah (`<= 1e-12`) | maksimum `<= 1e-12` | satu pelanggaran |

- **Bagian unik (`QNT-06`):** peta `2.304` sel kerugian terburuk teramati vs batas `b ln(1/p0_min)`, kerugian harapan vs `b*KL`, kelonggaran batas, dan jarak Gibbs saat trader berderau.
- **Syarat gagal (terkunci):** klaim utama **gagal** bila (a) batas `b ln(1/p0_i)` dilanggar (`H1`/`A5`), atau (b) identitas per hasil gagal (`H2`/`A4`), atau (c) independensi lintasan atau skala `b` dilanggar (`H3`/`H4`), atau (d) pertidaksamaan Gibbs dilanggar (`H7`).
- **Kontrol negatif plasebo (`QNT-05`):** `PLB_ROUNDTRIP` (`H10`), `PLB_SCALE` (`H4`), dan plasebo CRN (`A10`).
- **14 Kriteria (`K01`–`K14`, satu fungsi `EvaluateCriterion`):** `K01` Struktur grid & volume (`2.304` sel, `2.304.000` lintasan, `0` NaN/Inf); `K02` `A1`–`A3`; `K03` `A4`–`A5`; `K04` `A6`–`A7`; `K05` `A8`–`A10`; `K06` `H1`–`H2`; `K07` `H3`–`H4`; `K08` `H5`; `K09` `H6`; `K10` `H7`–`H9`; `K11` `H10`+plasebo CRN; `K12` Bagian unik & syarat gagal (a)–(d); `K13` `hampa` & lantai SE (3 probe sintetis); `K14` Determinisme, paritas worker `1/2/4/8` nyata di `run`, `spec_sha256`, `<= 60` berkas, `1` tes, `go vet`, `-race`, skema `QNT-17`, `check_project_standard`.
