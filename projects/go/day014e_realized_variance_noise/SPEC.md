# SPEC — Day 014e: Estimasi Varians Terintegrasi di Bawah Derau Mikrostruktur (Go Murni)

> **Status**: TERKUNCI SEBELUM EKSEKUSI PENUH (`2026-12-03`). Tidak ada parameter, toleransi, grid, atau seed yang disetel setelah eksekusi penuh.

## 1. Model Sintetis

- Horizon: $T = 1{,}0$ hari perdagangan (ekuivalen $6{,}5$ jam $= 23{,}400$ detik), $\Delta = T/n$.
- Harga efisien dasar: $dX_t = \sigma\,dW_t$, dengan $\sigma = 0{,}02$ (volatilitas harian $2\%$, sehingga $IV = \sigma^2 T = 4{,}0 \times 10^{-4}$).
- Varian volatilitas musiman U-shape: $\sigma(t) = \sigma_0 \sqrt{1 + 0{,}6\cos(2\pi t / T)}$ dengan normalisasi $\int_0^T \sigma(t)^2\,dt = \sigma^2 T$.
- Lompatan Poisson: $\lambda_{\text{jump}} = 2{,}0$/hari, ukuran lompatan $\mathcal{N}(0, (0{,}008)^2)$.
- Harga teramati: $Y_i = X_{t_i} + \varepsilon_i$, $i = 0, \dots, n$, dengan 4 spesifikasi derau:
  1. `iid`: $\varepsilon_i \stackrel{\text{iid}}{\sim} \mathcal{N}(0, \omega^2)$
  2. `hetero`: $\varepsilon_i \sim \mathcal{N}(0, \omega^2 \cdot \sigma(t_i)^2 / \sigma^2)$ (menggunakan profil U-shape)
  3. `ar1`: $\varepsilon_i = \rho \varepsilon_{i-1} + \sqrt{1 - \rho^2}\,\eta_i$, $\rho = 0{,}5$, $\eta_i \sim \mathcal{N}(0, \omega^2)$
  4. `tick`: $Y_i = \delta_{\text{tick}} \cdot \mathrm{round}((X_{t_i} + \varepsilon_i) / \delta_{\text{tick}})$ dengan $\delta_{\text{tick}} = 0{,}0005$ (pada harga log skala $100 \cdot e^{Y_i}$, atau $\delta_{\text{tick}} = 5 \times 10^{-4}$ pada skala log-harga).
- Rasio *noise-to-signal*: $\xi = \omega / (\sigma \sqrt{\Delta}) \in \{0,\; 0{,}1,\; 0{,}5,\; 1{,}0,\; 2{,}0,\; 5{,}0\}$, sehingga $\omega = \xi \sigma \sqrt{T/n}$.

## 2. Estimator Kuadratik $Q = r^T A r$ & Kovarians Tridiagonal $\Sigma$

Untuk vektor return $r_i = Y_i - Y_{i-1}$ ($i = 1, \dots, n$) pada model dasar ($\sigma$ konstan, derau i.i.d.):
$$\Sigma_{ii} = \sigma^2 \Delta + 2\omega^2, \qquad \Sigma_{i, i\pm 1} = -\omega^2, \qquad \Sigma_{ij} = 0\;\;(|i - j| \ge 2).$$
Untuk bentuk kuadrat simetris berpita $Q = r^T A r$:
$$\mathbb{E}[Q] = \mathrm{tr}(A\Sigma), \qquad \mathrm{Var}(Q) = 2\,\mathrm{tr}(A\Sigma A\Sigma).$$

Estimator yang diimplementasikan:
1. **RV**: $A = I_n$.
2. **Sparse RV** (`RV_sparse`, langkah $S \ge 1$): $m = \lfloor n/S \rfloor$ blok $\mathbf{1}_S \mathbf{1}_S^T$.
3. **TSRV** (`TSRV`, skala $K \ge 2$):
   $$\widehat{IV}^{\text{TSRV}} = \frac{1}{c_{\text{TSRV}}} \left(RV^{(K\text{-avg})} - \frac{\bar{n}_K}{n} RV_n\right), \quad \bar{n}_K = \frac{n - K + 1}{K}, \quad c_{\text{TSRV}} = \frac{(n - K + 1)(K - 1)}{n K}.$$
   Untuk $K = 1$, TSRV kembali ke $RV_n$.
4. **MSRV** (`MSRV`, skala $1 \le K_1 < \dots < K_M$): kombinasi linier $\sum_{m=1}^M \alpha_m RV^{(K_m\text{-avg})}$ dengan proyeksi kendala sampel-hingga $\sum \alpha_m \frac{n-K_m+1}{n} = 1$ dan $\sum \alpha_m \frac{n-K_m+1}{K_m} = 0$ (tak bias eksak).
5. **Pre-Averaging** (`PA`, jendela $k_n \ge 1$, bobot $g(x) = \min(x, 1-x)$):
   - Untuk $k_n = 1$: $RV_n - 2n\hat{\omega}^2_{\text{Oomen}}$ (atau koreksi $RV_n$ dengan $\hat{\omega}^2$).
   - Untuk $k_n \ge 2$: $\bar{Y}_i = \sum_{j=1}^{k_n-1} g(j/k_n) r_{i+j}$ ($i=0,\dots,n-k_n$),
     $$\widehat{IV}^{\text{PA}} = \frac{1}{\psi_2^{(k_n)}(n - k_n + 1)} \sum_{i=0}^{n-k_n} \bar{Y}_i^2 - \frac{\psi_1^{(k_n)}}{2 k_n^2 \psi_2^{(k_n)}} RV_n.$$
6. **Realized Kernel** (`RK_Parzen`, `RK_TH`, *flat-top* dengan *bandwidth* $H \ge 1$):
   $$RK(H) = \gamma_0 + 2 \sum_{h=1}^H k\left(\frac{h-1}{H}\right) \gamma_h.$$
7. **Estimator Derau**: $\hat{\omega}^2_{\text{Oomen}} = -\gamma_1 / (n-1)$, $\hat{\omega}^2_{\text{RV}} = RV_n / (2n)$.
8. **Robust Lompatan & Uji BNS**: Bipower Variation ($BV_n = \frac{\pi}{2}\frac{n}{n-1}\sum |r_i||r_{i-1}|$), Threshold RV ($TRV_n = \sum r_i^2 \mathbf{1}_{|r_i| \le \tau}$), dan statistik BNS (mentah dan pasca *pre-averaging*).

## 3. Anchor Eksak (A1–A7) & Toleransi Terkunci

- **A1 (Rumus Tertutup RV)**: $\mathbb{E}[RV_n] = \sigma^2 T + 2n\omega^2$ dan $\mathrm{Var}(RV_n) = 2n(\sigma^2\Delta + 2\omega^2)^2 + 4(n-1)\omega^4$. Galat relatif vs `tr(IΣ)` & `2tr(Σ²)` $\le 10^{-12}$.
- **A2 (Mean & Variansi Eksak Estimator Kuadratik vs MC dengan Koreksi Multiplisitas)**:
  - Keluarga uji: `m_tests = 20` (5 estimator × 2 momen [mean, var] × 2 pengaturan $(n=390, \xi \in \{0{,}5, 2{,}0\})$) pada $R = 200{,}000$ replikasi.
  - Koreksi Bonferroni pada $\alpha = 0{,}01$: $z_{\text{crit}} = \Phi^{-1}(1 - 0{,}01 / (2 \times 20)) = 3{,}480756$. Seluruh $20$ uji harus memiliki $|z| \le 3{,}480756$.
- **A3 (Bias Eksak & Koreksi Sampel-Hingga)**:
  - `|E[TSRV] - IV| / IV <= 1e-12` dan `|E[MSRV] - IV| / IV <= 1e-12`; untuk `PA` dan `RK` diukur dan dilaporkan bias eksaknya terhadap $\sigma^2 T$.
- **A4 (Identitas Batas)**: $\omega = 0 \implies |\mathrm{Var}(RV_n) - 2\sigma^4 T^2 / n| / \mathrm{Var} \le 10^{-12}$; $\sigma = 0 \implies |\mathbb{E}[RV_n] - 2n\omega^2| / \mathbb{E}[RV_n] \le 10^{-12}$.
- **A5 (Konsistensi Subsampel)**: TSRV ($K=1$) $\equiv RV_n$ dan PA ($k_n=1$) $\equiv RV_{\text{corr}}$ dengan galat relatif $\le 10^{-12}$.
- **A6 (Kuadratur Pre-Averaging)**: $\psi_1 = \int_0^1 (g'(x))^2 dx = 1$ dan $\psi_2 = \int_0^1 g(x)^2 dx = 1/12$ vs kuadratur Simpson/Gauss–Legendre independen $\le 10^{-12}$.
- **A7 (Signature Plot)**: $\mathbb{E}[RV_m]$ untuk $m \in \{13, 26, 78, 195, 390, 780, 1560\}$ cocok dengan rumus A1 ($\le 10^{-12}$) dan MC $R = 200{,}000$ dalam $|z| \le z_{\text{crit}}$.

## 4. Bagian Unik: Peta Estimator-Optimal Eksak & Uji Salah-Spesifikasi

- Pencarian grid halus + penyempurnaan *golden-section* pada parameter $(S^*, K^*, k_n^*, H_{\text{Parzen}}^*, H_{\text{TH}}^*)$ untuk meminimalkan $\mathrm{RMSE}_{\text{eksak}} = \sqrt{\mathrm{bias}^2 + \mathrm{var}}$ pada grid $(n, \xi)$.
- **Verifikasi peringkat**: pada $30$ sel $(n, \xi)$ ($5 \times 6$, $\ge 24$ sel), bandingkan peringkat RMSE eksak vs peringkat RMSE MC ($R = 20{,}000$).
  - **Falsifier 1**: peringkat dasar-eksak berbeda dari peringkat MC pada $> 10\%$ sel ($> 3/30$ sel).
- **Uji salah-spesifikasi** (`hetero`, `ar1`, `tick` pada $n = 1{,}170, \xi \in \{0{,}5, 1{,}0, 2{,}0\}$): hitung penyimpangan $\mathrm{RMSE}_{\text{MC}} - \mathrm{RMSE}_{\text{eksak}}$ dan perubahan peta pemenang.
  - **Falsifier 2**: peta pemenang berubah pada $\ge 1$ sel salah-spesifikasi.

## 5. Grid Monte Carlo, Hipotesis & Kontrol Negatif

- **Grid penuh**: $n \in \{78, 390, 1170, 4680, 23400\}$ × $\xi \in \{0, 0{,}1, 0{,}5, 1, 2, 5\}$ × lompatan `{tidak, ada}` × 4 spesifikasi derau = `240` sel ($R = 5{,}000$ per sel — disesuaikan dari $20{,}000$ agar *full run* $\le 10$ menit; $R = 200{,}000$ pada sel sentinel).
- **Lantai SE & Aturan Hampa**: $\mathrm{SE} < 10^{-15}$ atau $|t| > 10^3$ atau $|d| > 50 \implies$ `hampa`.
- **3 Hipotesis Tunggal**:
  - **H1**: Pada $\xi = 1{,}0, n = 1{,}170$, bias relatif `RV` $> 100\%$ sementara bias relatif `TSRV` dan `PA` $< 5\%$.
  - **H2**: `RK_Parzen` memiliki RMSE lebih kecil daripada `TSRV` pada $n = 4{,}680, \xi = 1{,}0$, tetapi tidak pada $n = 78, \xi = 1{,}0$.
  - **H3**: Uji BNS mentah (tanpa *pre-averaging*) pada $\xi = 0{,}5, n = 1{,}170$ tanpa lompatan mengalami *over-reject* ($> 5\%$, i.e. $> 0{,}05 + 3\,\mathrm{SE}$).
- **Kontrol Negatif Plasebo**: pengacakan label dua estimator identik (`RV` vs `RV` dengan permutasi tanda CRN acak simetris) menghasilkan selisih rata-rata tidak signifikan ($|t| \le 2{,}5$).

## 6. Daftar 14 Kriteria A Priori (`C01`–`C14`)

1. `C01`: A1 rumus tertutup RV vs `tr(IΣ)` & `2tr(Σ²)` $\le 10^{-12}$.
2. `C02`: A2 20 uji mean/variansi eksak vs MC ($R=200\text{k}$) dalam $|z| \le 3{,}480756$.
3. `C03`: A3 bias eksak TSRV & MSRV $\le 10^{-12}$.
4. `C04`: A4 identitas batas $\omega=0$ & $\sigma=0$ $\le 10^{-12}$.
5. `C05`: A5 ekuivalensi subsampel $K=1$ & $k_n=1$ $\le 10^{-12}$.
6. `C06`: A6 kuadratur $\psi_1, \psi_2$ $\le 10^{-12}$.
7. `C07`: A7 signature plot eksak $\le 10^{-12}$ & MC dalam $z_{\text{crit}}$.
8. `C08`: Bagian unik — peta pemenang eksak, parameter optimal, & verifikasi peringkat pada 30 sel (lulus jika ketidakcocokan $\le 10\%$).
9. `C09`: Bagian unik — uji salah-spesifikasi (`hetero`, `ar1`, `tick`) terlapor lengkap & *falsifier* dievaluasi jujur.
10. `C10`: H1, H2, H3 & kontrol negatif plasebo terlapor sesuai arah terkunci.
11. `C11`: Determinisme: 2× *full run* & *worker* `1/2/4/8` bit-identik; selftest FMA eksplisit.
12. `C12`: Semua metrik *finite*; variasi stokastik $> \text{SE}$-lantai.
13. `C13`: Konsistensi hitungan, skema JSON, `go build/vet` bersih, `tests = 1`, tanpa dependensi/pelanggaran path.
14. `C14`: Dokumen memuat $\ge 25$ butir teori merujuk berkas/fungsi nyata dalam batas model sintetis.
