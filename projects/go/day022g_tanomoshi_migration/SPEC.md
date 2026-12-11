# SPEC — Tanomoshi (`day022g`, Q34)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Tanomoshi (`day022g`, Go `1.22+` stdlib murni, `0` baris `require` eksternal)
- **Konsep:** Q34 — Migrasi kredit dan embeddability: apakah matriks transisi peringkat tahunan yang diestimasi dari kohort adalah eksponen suatu generator Markov waktu-kontinu, bagaimana logaritma matriks memulihkan generator pada matriks populasi, dan seberapa sering estimasi kohort berhingga gagal embeddable.
- **Pertanyaan tunggal:** *Bila migrasi peringkat kredit dihasilkan oleh generator Markov waktu-kontinu $Q$, kapan matriks transisi $\hat{P}$ yang diestimasi dari kohort $N$ debitur per peringkat masih embeddable (mempunyai logaritma yang merupakan generator sah), bagaimana laju kegagalan embeddability bergantung pada ukuran kohort, jumlah peringkat, horizon, struktur transisi jauh, dan intensitas gagal bayar, dan apakah syarat perlu $\det(\hat{P}) > 0$ mendeteksi sebagian besar kegagalan?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar dan tanpa jaringan. Semua parameter adalah asumsi sintetis.
- **Seed tetap:** `seed = 2026121134` (`SplitMix64` $\to$ `xoshiro256++` diturunkan dari `(seed, cell_idx, rep_idx)`).

## 2. Model Generator, Eksponen, Logaritma, dan Embeddability

- **Generator $Q$ ($K \times K$, $K \in \{4, 6, 8\}$):** Peringkat hidup $i = 0 \dots n-1$ ($n = K-1$), peringkat $K-1$ menyerap (baris nol).
  - Turun ke $i+1$ ($i < n-1$): $\text{dn}\cdot(1 + 0.3i)$.
  - Naik ke $i-1$ ($i > 0$): $\text{up}\cdot(1 + 0.2i)$.
  - Ke default ($K-1$): $\lambda_i = \text{base}_{\min(i,6)} \cdot \text{dscale} \cdot (1 + i/n) \cdot \text{mult}$, dengan $\text{base} = [0.0004, 0.001, 0.004, 0.02, 0.08, 0.2, 0.4]$.
  - Transisi jauh ($|i-j| > 1$, antar peringkat hidup): `G1` $= 0$ (`up=0.10, dn=0.08, mult=1`); `G2` $= 0.01\cdot 0.5^{|i-j|-2}$ (`up=0.10, dn=0.08, mult=1`); `G3` $= 0.004$ (`up=0.10, dn=0.08, mult=1`); `G4` $= 0$ (`up=0.06, dn=0.12, mult=2.5`).
  - Diagonal: $Q_{ii} = -\sum_{j \neq i} Q_{ij}$.
- **Eksponen matriks $P(h) = \exp(hQ)$:** *Scaling and squaring* Taylor orde $20$ dengan $s$ sehingga $\|hQ\|_\infty / 2^s \le 0.5$. Metode independen (`A2`): uniformisasi $\sum_{k \ge 0} \text{Poisson}(\Lambda h; k)(I + Q/\Lambda)^k$ dengan $\Lambda = \max_i |Q_{ii}|$ hingga ekor $< 10^{-15}$.
- **Estimator kohort:** Untuk tiap peringkat hidup $i$, $c_i \sim \text{Multinomial}(N, P(h)_{i\cdot})$ (binomial berurutan: inversi untuk $np < 10$ dan BTRS Hörmann 1993 untuk $np \ge 10$), $\hat{P}_{i\cdot} = c_i/N$; baris default $e_{K-1}$.
- **Logaritma matriks $\log(\hat{P})$:** *Inverse scaling and squaring* dengan iterasi akar kuadrat Denman–Beavers (inversi Gauss–Jordan berpivot penuh) hingga $\|I - \hat{P}^{1/2^s}\|_\infty \le 0.25$ ($s \le 30$, maks $50$ iterasi per akar kuadrat), lalu $L = -2^s \sum_{k=1}^{40} (I - \hat{P}^{1/2^s})^k/k$. Kegagalan konvergensi atau pivot singular dicatat sebagai logaritma nyata tidak ada (`fail_log_nonreal`), bukan error.
- **Kriteria embeddability (terkunci):** $\hat{P}$ dinyatakan embeddable bila: (i) $\det(\hat{P}) > 0$; (ii) logaritma utama $L = \log(\hat{P})$ ada dan nyata (konvergen dengan $\|\exp(L) - \hat{P}\|_\infty \le 10^{-7}$); dan (iii) semua elemen luar-diagonal $L_{ij} \ge -10^{-12}$ serta selisih jumlah baris $|\sum_j L_{ij}| \le 10^{-9}$.
- **Margin & perbaikan diagonal:** `margin` $= \min_{i \neq j} L_{ij}$ bila $L$ ada, dan `-1.0` bila $\det \le 0$ atau $L$ tidak ada. Perbaikan diagonal $\tilde{Q}$ menolkan $L_{ij} < 0$ ($i \neq j$) dan menyesuaikan diagonal agar jumlah baris nol; `repair_err` $= \max|\exp(\tilde{Q}) - \hat{P}|$ (bernilai `1.0` bila $L$ tidak ada).

## 3. Grid 768 Sel & Kisi `3×3` (53.361 Matriks)

- `family` $\in \{\text{G1}, \text{G2}, \text{G3}, \text{G4}\}$ (4) $\times$ `K` $\in \{4, 6, 8\}$ (3) $\times$ `h` $\in \{0.5, 1, 2, 5\}$ (4) $\times$ `dscale` $\in \{1, 3\}$ (2) $\times$ `N` $\in \{250, 1000, 2500, 10000, 25000, 100000, 250000, 1000000\}$ (8) $= 768$ sel ($96$ kelompok `(family, K, h, dscale)`).
- Replikasi per sel: `R = 300` (`230.400` matriks estimasi) + `768` pembulatan sisa terbesar + `768` populasi $= 231.936$ matriks.
- Kisi `3×3`: simpleks langkah `0.05` (`231` titik per baris, `231^2 = 53.361` matriks). Evaluasi cabang utama ($k=0$) dan enumerasi cabang kompleks $k \in \{-6 \dots 6\}$ lewat rumus eksak $2\times 2$.

## 4. Jangkar `A1`–`A10`

| ID | Deskripsi | Toleransi | `method` |
|---|---|---|---|
| A1 | Pemulihan generator $\max|\log(\exp(hQ)) - hQ|$ di seluruh `768` sel | `<= 1e-8` | `analytic` |
| A2 | Eksponen scaling-squaring vs uniformisasi di seluruh `768` sel | `<= 1e-10` | `independent_method` |
| A3 | Kasus $2$ peringkat tertutup vs $\log(\exp(hQ))$ | `<= 1e-12` | `exact` |
| A4 | Sifat stokastik $P(h)$ dan generator $Q$ di seluruh `768` sel | `<= 1e-12` | `exact` |
| A5 | Identitas Liouville $|\det P(h) - \exp(h\,\text{tr}\,Q)| / \exp(h\,\text{tr}\,Q)$ | `<= 1e-10` | `exact` |
| A6 | Sampler binomial/multinomial: `m_A = 12` uji mean/varians, `z_crit_A = 2.8653` ($\alpha=0.05$ dua sisi, Bonferroni $m_A=12$) | `max|z| <= z_crit_A` | `exact` |
| A7 | Konsistensi $\log(P^2) - 2\log(P)$ dan $\exp(\log P) - P$ pada `100` matriks embeddable | `<= 1e-8` | `independent_method` |
| A8 | Kisi `3×3`: `53.361` matriks, partisi tepat, `|det(B) - det_LU(B)| <= 1e-12` | `<= 1e-12` | `exact` |
| A9 | Pembulatan sisa terbesar: jumlah baris $= N$, galat elemen $\le 1/N$ di `768` sel | `<= 1e-15` (jumlah tepat `0`) | `exact` |
| A10 | PRNG `SplitMix64`/`xoshiro256++` vektor tetap, FMA `MulNoFMA`, CRN dua jalur bit-demi-bit | `0` | `exact` |

## 5. Hipotesis `H1`–`H10` & Bagian Unik

- Multiplisitas: $m = 10$, $\alpha_{\text{fam}} = 0.05$, dua sisi, `z_crit = InvNormCDF(1 - 0.05/20) = 2.8070336...`.
- Kelompok acuan: `REF = (G2, K=6, h=1, dscale=3)`. Semua pemilihan sel memakai ID eksplisit.
- `H1`: 0 pelanggaran $\det \le 0$ pada matriks embeddable (kisi & estimasi).
- `H2`: $\ge 95\%$ dari $96$ kelompok memenuhi `fail_rate(N=1e6) < fail_rate(N=250)` tegas.
- `H3`: $\ge 90\%$ dari $96$ kelompok memenuhi `fail_rate(N=1e6) <= 0.05`.
- `H4`: $\ge 90\%$ dari $32$ kombinasi `(family, h, dscale)` pada $N=2500$ memenuhi `fail_rate(K=8) >= fail_rate(K=4)`.
- `H5`: $\ge 95\%$ dari $96$ kelompok memenuhi `repair_err_median(N=1e6) < repair_err_median(N=250)`.
- `H6`: Pada `(K=6, h=1, dscale=3, N=25000)`, `fail_rate(G1) > fail_rate(G2)`, uji proporsi terkumpul $z \ge z_{\text{crit}}$.
- `H7`: Pada `(G2, K=6, dscale=3, N=2500)`, `fail_rate(h=5) > fail_rate(h=1)`, $z \ge z_{\text{crit}}$.
- `H8`: Pada `REF`, `fail_rate(N=2500) > fail_rate(N=25000)`, $z \ge z_{\text{crit}}$.
- `H9`: Populasi $P(h)$ embeddable di seluruh `768` sel (`population_margin >= -1e-12`, `population_logerr <= 1e-8`).
- `H10`: Plasebo konsistensi: seluruh matriks embeddable memenuhi `max|exp(L)-P_hat| <= 1e-9` dan seluruh `det <= 0` disepakati LU independen (`prop = 1.0`).
- **Bagian unik & syarat gagal:** Peta `768` sel, $N^*$ per kelompok (`fail_rate <= 0.05`), atribusi penyebab, peta kisi `3×3`. Gagal bila (a) `A1` atau `H9` gagal, (b) `H1` gagal, (c) `H2` gagal, atau (d) `H10` gagal.

## 6. 14 Kriteria (`K01`–`K14`; satu fungsi `EvaluateCriterion`)

- `K01` Struktur grid & volume (`768` sel, `230.400` estimasi, `53.361` kisi, 0 NaN/Inf tak terduga).
- `K02` `A1`, `A2`, `A3`; `K03` `A4`, `A5`; `K04` `A6`, `A9`; `K05` `A7`, `A8`, `A10`.
- `K06` `H1`; `K07` `H2`, `H3`; `K08` `H4`; `K09` `H5`; `K10` `H6`, `H7`, `H8`; `K11` `H9`, `H10` + plasebo CRN.
- `K12` Bagian unik & syarat gagal (a)–(d).
- `K13` Detektor `hampa` (`SE < 1e-12`, `|t| > 1e3`, `|d| > 50`) teruji & `vacuous_flags` tercatat.
- `K14` Determinisme dua run, paritas worker `1/2/4/8` pada grid mini, `spec_sha256`, `<= 60` berkas, `1` tes, `go vet`, `-race`, `check_project_standard`.
