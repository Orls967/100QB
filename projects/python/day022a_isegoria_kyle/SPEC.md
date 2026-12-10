# SPEC — Isegoria (`day022a_isegoria_kyle`, Konsep `Q27`, Skala `setengah`)

> **Cakupan Sintetis**: Seluruh data dalam proyek ini bersifat **100% sintetis** (`data_source: "synthetic"`, `seed = 2026121101`). Tidak ada data pasar nyata, kalibrasi empiris, atau akses jaringan. Seluruh parameter $(\Sigma_0, \sigma_u, N, R)$ adalah asumsi model sintetis.
>
> **Kunci Standar**: `versi_standar = 847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56` (`UMM-01..12`, `QNT-01..19`, `PY-01..07`). Dokumen ini dikunci sebelum full run pertama; ambang dan rumus tidak boleh diubah setelah melihat hasil.

## 1. Pertanyaan Tunggal & Model Kyle (1985)

*Ketika satu periode perdagangan $[0, 1]$ dipecah menjadi $N$ lelang berurutan dengan total varians derau tetap $\sigma_u^2$, apakah dampak harga $\lambda_n$, laba pelaku berinformasi, dan informasi yang terungkap bergerak mendekati batas waktu-kontinu, dan seberapa cepat?*

- Nilai fundamental $v \sim \mathcal{N}(0, \Sigma_0)$.
- $N$ lelang diskret $n = 1, \dots, N$ dengan $\Delta t = 1/N$.
- Pada lelang $n$: pelaku berinformasi mengirim pesanan $x_n = \beta_n (v - p_{n-1}) \Delta t$; pedagang derau mengirim $u_n \sim \mathcal{N}(0, \sigma_u^2 \Delta t)$ independen; pembuat pasar melihat aliran total $y_n = x_n + u_n$ dan menetapkan $p_n = p_{n-1} + \lambda_n y_n$ dengan $p_0 = 0$ sehingga $p_n = \mathbb{E}[v \mid y_1, \dots, y_n]$.

### Penurunan Rekursi Mundur (Fungsi Nilai Pelaku)

Fungsi nilai pelaku berinformasi pada akhir lelang $n$ (dengan $\alpha_N = 0, \delta_N = 0$) berbentuk kuadratik:
$$V_n(p_n, v) = \alpha_n (v - p_n)^2 + \delta_n.$$
Pada lelang $n$, pelaku memaksimalkan nilai harapan:
$$J_n(x_n) = \big((v - p_{n-1}) - \lambda_n x_n\big) x_n + \alpha_n \big((v - p_{n-1}) - \lambda_n x_n\big)^2 + \alpha_n \lambda_n^2 \sigma_u^2 \Delta t + \delta_n.$$
Kondisi orde satu $\partial J_n / \partial x_n = 0$ menghasilkan:
$$x_n = \beta_n (v - p_{n-1}) \Delta t, \qquad \beta_n \Delta t = \frac{1 - 2\alpha_n \lambda_n}{2 \lambda_n (1 - \alpha_n \lambda_n)},$$
dengan kondisi orde dua $\lambda_n (1 - \alpha_n \lambda_n) > 0$. Pembaruan fungsi nilai menghasilkan:
$$\alpha_{n-1} = \frac{1}{4 \lambda_n (1 - \alpha_n \lambda_n)}, \qquad \delta_{n-1} = \delta_n + \alpha_n \lambda_n^2 \sigma_u^2 \Delta t.$$
Efisiensi semi-kuat pembuat pasar memberikan:
$$\Sigma_n = (1 - \beta_n \lambda_n \Delta t) \Sigma_{n-1}, \qquad \lambda_n = \frac{\beta_n \Sigma_n}{\sigma_u^2}.$$
- **Kasus $N = 1$ (tertutup)**: $\beta = \sigma_u / \sqrt{\Sigma_0}$, $\lambda = \sqrt{\Sigma_0} / (2\sigma_u)$, laba harapan $\sigma_u \sqrt{\Sigma_0} / 2$, varians sisa $\Sigma_1 = \Sigma_0 / 2$, $\mathrm{Var}(p_1) = \Sigma_0 / 2$.
- **Batas waktu-kontinu (dari ingatan literatur)**: $\lambda_\infty = \sqrt{\Sigma_0} / \sigma_u$ (diverifikasi terhadap data pada $N$ besar).

## 2. Tiga Mesin Ekuilibrium Independen + Pengukur MC

1. `isegoria/kyle_closed.py` (`kyle_closed`): bentuk tertutup $N = 1$.
2. `isegoria/kyle_recursion.py` (`kyle_recursion`): rekursi mundur Kyle (1985) dengan *shooting* skalar pada $\Sigma_N \in (0, \Sigma_0)$ dan pemecah kubik $\lambda_n \in (0, \frac{1}{2\alpha_n})$.
3. `isegoria/kyle_independent.py` (`kyle_independent`): penyelesaian ekuilibrium langsung dari definisi tanpa rekursi fungsi nilai $\alpha_n$ (sistem persamaan nonlinier $2N \times 2N$ dari efisiensi pembuat pasar dan gradien analitik laba total pelaku $\partial \Pi / \partial \beta_n = 0$, diselesaikan dengan `scipy.optimize.root`).
4. `isegoria/kyle_mc.py` (`kyle_mc`): simulasi Monte Carlo lintasan $N$ lelang memakai `PCG64(derive_seed(seed, cell_id, block_id))`.

## 3. Grid Eksperimen & Multiplisitas

- $N \in \{1, 2, 3, 4, 6, 8, 12, 16, 24, 32\}$ ($10$ nilai).
- $\Sigma_0 \in \{0.25, 1.0, 4.0\}$ × $\sigma_u \in \{0.5, 1.0, 2.0\}$ ($9$ kombinasi).
- `90` sel nontrivial (`10 × 9`) + `90` sel plasebo, `R = 400` replikasi per sel, `seed = 2026121101`.
- **Multiplisitas Bonferroni (`QNT-04`)**: $m = 10$ uji simultan dua-sisi pada $\alpha = 0,05$:
  $$z_{\text{crit}} = \Phi^{-1}\!\left(1 - \frac{0,05}{2 \cdot 10}\right) = \texttt{scipy.stats.norm.isf}(0.0025) = 2.807033768344.$$
- **Lantai Anti-Hampa (`QNT-14`)**: `se_floor = 1e-12`, `|t_stat| <= 1e3`, `|cohen_d| <= 50`.

## 4. Lima Jangkar (`A1`–`A5`)

1. `A1` (`exact`, toleransi `1e-10`): pada $N = 1$, `kyle_recursion` dan `kyle_independent` cocok dengan `kyle_closed` ($\beta, \lambda, \mathbb{E}[\Pi], \Sigma_1$).
2. `A2` (`analytic`, batas `z_crit = 2.807034`): pada MC $N = 1$, selisih rata-rata laba pelaku terhadap $\sigma_u\sqrt{\Sigma_0}/2$ dan $\widehat{\mathrm{Var}}(p_1)$ terhadap $\Sigma_0/2$ berada dalam $z_{\text{crit}} \cdot \mathrm{SE}$ (`SE >= 1e-12`).
3. `A3` (`independent_method`, toleransi `1e-8`): untuk $N \in \{2, 4, 8\}$, $\lambda_n, \beta_n, \Sigma_n$ dari `kyle_recursion` cocok dengan `kyle_independent`.
4. `A4` (`exact`, toleransi `1e-10`): invarian skala $\lambda_n \sigma_u / \sqrt{\Sigma_0}$ dan $\Sigma_n / \Sigma_0$ identik di seluruh 9 kombinasi $(\Sigma_0, \sigma_u)$ untuk setiap $N$.
5. `A5` (`analytic`, batas `z_crit = 2.807034`): laba harapan pembuat pasar $= 0$ dan kerugian harapan pedagang derau $=$ laba pelaku berinformasi dalam $z_{\text{crit}} \cdot \mathrm{SE}$.

## 5. Empat Hipotesis (`H1`–`H4`) & Bagian Unik (`QNT-06`)

- `H1_LambdaConverges`: $\max_n |\lambda_n - \lambda_\infty|/\lambda_\infty$ menyusut monoton saat $N$ naik pada grid $N$. *Falsifier*: tidak menyusut (naik/stagnan) pada $\ge 2$ pasangan $N$ berurutan atau eksponen laju $p \le 0$.
- `H2_ProfitGrowsWithN`: laba harapan total pelaku naik terhadap $N$ pada rekursi dan terkonfirmasi tren naik pada MC ($R = 400$). *Falsifier*: laba teoretis turun pada $\ge 1$ pasangan $N$ berurutan atau tren MC berlawanan di luar $z_{\text{crit}} \cdot \mathrm{SE}$.
- `H3_InfoRevealedGrowsWithN`: $\Sigma_N / \Sigma_0$ menurun monoton terhadap $N$ dan tetap $> 0$. *Falsifier*: tidak menurun atau bernilai negatif.
- `H4_PlaceboNoEdge` (`QNT-05`): pelaku memakai sinyal $v' \sim \mathcal{N}(0, \Sigma_0)$ independen dari $v$ dengan urutan konsumsi PRNG identik kontrol; laba harapannya nol dalam $|t| \le z_{\text{crit}}$. *Falsifier*: $|t| > z_{\text{crit}}$ atau `se < 1e-12` (berstatus `hampa`).

**Bagian Unik (`QNT-06`) — Peta Laju Konvergensi $\lambda_N$ terhadap $N$:**
Regresi log-log $\ln(|\lambda_N - \lambda_\infty|/\lambda_\infty) = \ln c - p \ln N$ pada $N \ge 4$ ($N \in \{4, 6, 8, 12, 16, 24, 32\}$) per kombinasi $(\Sigma_0, \sigma_u)$. Syarat gagal eksplisit:
- (a) galat relatif $\lambda$ tidak menyusut terhadap $N$ (`H1` gagal);
- (b) $p$ berbeda antar kombinasi $(\Sigma_0, \sigma_u)$ melebihi toleransi `1e-8`;
- (c) $p \le 0$.

## 6. Sepuluh Kriteria Evaluasi (`K01`–`K10`)

1. `K01`: `90` sel nontrivial, `90` sel plasebo, `R = 400`, nol NaN/Inf, `grid.csv.gz` lengkap.
2. `K02`: jangkar `A1` ($\le 10^{-10}$) dan `A2` ($|t| \le z_{\text{crit}}$).
3. `K03`: jangkar `A3` ($\le 10^{-8}$) untuk $N \in \{2, 4, 8\}$.
4. `K04`: jangkar `A4` ($\le 10^{-10}$) dan `A5` ($|t| \le z_{\text{crit}}$).
5. `K05`: hipotesis `H1_LambdaConverges`.
6. `K06`: hipotesis `H2_ProfitGrowsWithN` dan `H3_InfoRevealedGrowsWithN`.
7. `K07`: kontrol negatif plasebo `H4_PlaceboNoEdge`.
8. `K08`: bagian unik peta laju konvergensi $p$ (syarat gagal a–c).
9. `K09`: detektor `hampa` 3-pemicu aktif di jalur `run` dan `vacuous_flags` konsisten (`QNT-14`).
10. `K10`: dua full run identik, paritas worker `1/2/4/8`, `spec_sha256` cocok, skema `QNT-17` lengkap, `1` tes, `<= 40` berkas terlacak.
