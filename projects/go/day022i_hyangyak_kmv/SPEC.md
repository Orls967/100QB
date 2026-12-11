# SPEC — Hyangyak (`day022i`, Q35)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Hyangyak (`day022i`, Go `1.22+` stdlib murni, `0` baris `require` eksternal)
- **Konsep:** Q35 — Jarak ke gagal bayar model Merton/KMV: menyelesaikan nilai aset $V$ dan volatilitas aset $\sigma_V$ yang tak teramati dari ekuitas $E$ dan volatilitas ekuitas $\sigma_E$ lewat iterasi titik tetap.
- **Pertanyaan tunggal:** *Pada model Merton ekuitas $E$ adalah opsi beli atas aset perusahaan $V$ dengan utang $D$ jatuh tempo $T$; bila hanya $E$ dan $\sigma_E$ teramati, apakah iterasi titik tetap KMV untuk $(V, \sigma_V)$ selalu konvergen, bagaimana jumlah iterasinya bergantung pada leverage $L = D/V$, $\sigma_V$, dan $T$, dan seberapa besar galat pengukuran $E$ dan $\sigma_E$ merambat ke jarak ke gagal bayar $d_2$?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar dan tanpa jaringan. Semua parameter adalah asumsi sintetis.
- **Seed tetap:** `seed = 2026121135` (`SplitMix64` $\to$ `xoshiro256++` diturunkan dari `(seed, indeks_set, indeks_nu, replikasi)`).

## 2. Model Merton/KMV, Titik Tetap, dan Penyelesai Independen

- **Merton maju:** $d_1 = [\ln(V/D) + (r + \sigma_V^2/2)T]/(\sigma_V\sqrt{T})$, $d_2 = d_1 - \sigma_V\sqrt{T}$, $E = V N(d_1) - D e^{-rT} N(d_2)$, $\sigma_E E = N(d_1)\sigma_V V$, $DD = d_2$, $PD = N(-d_2)$.
- **Iterasi titik tetap KMV:** mulai $\sigma_V^{(0)} = \sigma_E E / (E + D e^{-rT})$, $V^{(0)} = E + D e^{-rT}$. Pada iterasi $k$: (i) selesaikan $V^{(k)}$ dari $E = \text{BS}(V, \sigma_V^{(k)}, D, r, T)$ lewat Newton 1D (turunan $N(d_1)$, tebakan awal $V^{(k-1)}$, hentikan bila $|f| \le 10^{-13} E$ atau $100$ langkah, jaga $V > 0$); (ii) perbarui $\sigma_V^{(k+1)} = \sigma_E E / (N(d_1) V^{(k)})$. Berhenti bila $|\sigma_V^{(k+1)} - \sigma_V^{(k)}| \le 10^{-12}$ (konvergen) atau $1000$ iterasi (tidak konvergen).
- **Penyelesai independen:** Newton 2D pada $(V, \sigma_V)$ dengan Jacobian analitik untuk sistem $E - \text{BS}(V, \sigma_V) = 0$ dan $\sigma_E E - N(d_1)\sigma_V V = 0$.

## 3. Grid `43.200` Set & `26.827.200` Penyelesaian

- Leverage $L = D/V \in \{0.05, 0.10, \dots, 1.50\}$ ($30$ nilai, $V=1, D=L$).
- Volatilitas aset $\sigma_V \in \{0.05, 0.10, \dots, 1.20\}$ ($24$ nilai).
- Jatuh tempo $T \in \{0.25, 0.5, 0.75, 1, 1.5, 2, 3, 4, 5, 7, 10, 15\}$ ($12$ nilai).
- Suku bunga $r \in \{0, 0.01, 0.03, 0.05, 0.08\}$ ($5$ nilai).
- Total $30 \times 24 \times 12 \times 5 = 43.200$ set. Per set: $1$ penyelesaian tanpa derau ($\nu = 0$) dan $R = 124$ replikasi per $\nu \in \{0.005, 0.01, 0.02, 0.05, 0.10\}$ dengan $E_{\text{obs}} = E e^{\nu z_1}$, $\sigma_{E,\text{obs}} = \sigma_E e^{\nu z_2}$, $z_1, z_2 \sim \mathcal{N}(0, 1)$. Total $43.200 \times 621 = 26.827.200$ penyelesaian titik tetap.

## 4. Jangkar `A1`–`A10`

| ID | Deskripsi | Toleransi | `method` |
|---|---|---|---|
| A1 | $N(x)$ vs deret Taylor & pecahan lanjutan pada $x \in [-8, 8]$ | `<= 1e-12` | `independent_method` |
| A2 | Harga Merton $E$ vs kuadratur Gauss–Legendre `4.000` titik (`100` set) | `<= 1e-9` | `independent_method` |
| A3 | Delta $N(d_1)$ vs beda hingga sentral atas $V$ (`43.200` set) | `<= 1e-6` relatif | `analytic` |
| A4 | Pemulihan tanpa derau: titik tetap vs Newton 2D vs $(1, \sigma_V)$ (`43.200` set) | `<= 1e-8` | `independent_method` |
| A5 | Rasio kontraksi teramati vs $|g'(\sigma_V^*)|$ analitik (`iter_exact >= 8`) | `<= 5e-3` | `analytic` |
| A6 | Limit $D = 10^{-8}$: $\hat{\sigma}_V = \sigma_E$ dan $\hat{V} = E$ | `<= 1e-6` | `analytic` |
| A7 | Batas tanpa-arbitrase $\max(V - D e^{-rT}, 0) \le E \le V$ & $\hat{\sigma}_V \le \sigma_E$ | `<= 1e-12` | `exact` |
| A8 | Sampler normal: mean & varians (`m_A = 8`, `z_crit_A = 2.7344`) | `max|z| <= z_crit_A` | `exact` |
| A9 | PRNG vektor tetap `SplitMix64->xoshiro256++` & `MulNoFMA` | `0` | `exact` |
| A10 | Plasebo CRN dua jalur bit-demi-bit pada set acuan | `0` | `exact` |

## 5. Hipotesis `H1`–`H10`, Bagian Unik, & `K01`–`K14`

- Multiplisitas: $m = 10$, $\alpha_{\text{fam}} = 0.05$, dua sisi, `z_crit = InvNormCDF(1 - 0.05/20) = 2.8070336...`.
- `H1`: `0` gagal konvergen & $|\hat{\sigma}_V - \sigma_V| \le 10^{-8}$ di `43.200` set tanpa derau.
- `H2`: `>= 99%` dari `1.440` kelompok $(\sigma_V, T, r)$: `iter_exact` nondecreasing dalam $L$.
- `H3`: `>= 99%` dari `1.800` kelompok $(L, T, r)$: `iter_exact` nonincreasing dalam $\sigma_V$.
- `H4`: `>= 99%` dari `3.600` kelompok $(L, \sigma_V, r)$: `iter_exact` nonincreasing dalam $T$.
- `H5`: `>= 90%` set: kemiringan log-log `dd_err_sd` vs $\nu$ di $[0.85, 1.15]$.
- `H6`: `>= 97%` dari `216.000` pasangan $(set, \nu > 0)$: $|dd\_err\_mean| \le z_{\text{crit}} \cdot dd\_err\_sd/\sqrt{R}$.
- `H7`: `0` pelanggaran `dd_true` strictly decreasing dalam $L$ pada semua `1.440` kelompok.
- `H8`: `0` pelanggaran $\hat{\sigma}_V \le \sigma_E$ & $\sigma_E/\hat{\sigma}_V$ naik dalam $L$.
- `H9`: proporsi gagal konvergen bernoise (batas atas Wilson) $\le 10^{-4}$ di setiap $\nu$.
- `H10`: invarian skala $\kappa \in \{7.3, 0.2\}$ di `43.200` set: galat relatif $\le 10^{-9}$.
- **Bagian unik & syarat gagal:** Peta iterasi, kontraksi, kemiringan derau, & batas iterasi lambat. Gagal bila (a) `H1` atau `A4` gagal, (b) `A2` atau `A3` gagal, (c) `A5` gagal, atau (d) `H10` gagal.
- **14 Kriteria (`K01`–`K14`, satu fungsi `EvaluateCriterion`):** `K01` Grid/volume; `K02` `A1`–`A3`; `K03` `A4`–`A5`; `K04` `A6`–`A7`; `K05` `A8`–`A10`; `K06` `H1`; `K07` `H2`–`H4`; `K08` `H5`; `K09` `H6`; `K10` `H7`–`H8`; `K11` `H9`–`H10`+CRN; `K12` Bagian unik & syarat gagal; `K13` `hampa` & lantai SE; `K14` Determinisme, paritas `1/2/4/8`, `spec_sha256`, `<= 60` berkas, `1` tes, `go vet`, `-race`, `check_project_standard`.
