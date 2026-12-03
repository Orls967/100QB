# SPEC — Day 014g: Deteksi Titik Perubahan Bayesian Online (BOCPD) vs CUSUM dengan Anchor Enumerasi Eksak

> **Status**: TERKUNCI SEBELUM EKSEKUSI PENUH (`2026-12-03`). Tidak ada parameter, toleransi, grid, ambang, atau seed yang disetel setelah eksekusi penuh.

## 1. Tujuan & Pembeda

Membandingkan detektor titik perubahan **Bayesian Online Changepoint Detection (BOCPD, Adams–MacKay 2007)** terhadap **CUSUM dua sisi** dan **GLR-CUSUM** pada aliran return sintetis (tanpa data pasar nyata), dengan jangkar eksak berupa enumerasi brute-force $2^{T-1}$ konfigurasi, forward-backward offline (Fearnhead 2006), optimal partitioning DP, kuadratur 2D Gauss–Legendre, dan persamaan integral **Brook–Evans / Nyström** untuk ARL CUSUM eksak.

**Cek duplikasi topik:** Pencarian pada `docs/`, `projects/`, dan `docs/ROADMAP.md` tidak menemukan implementasi BOCPD, prior hazard run-length, forward-backward Fearnhead, maupun persamaan integral ARL Brook–Evans. Sesi `day005i` hanya menyebut uji break struktural CUSUM sekali sebagai bagian studi GARCH.

## 2. Model Data & Prior Titik Perubahan

- **Kasus dasar (NIG Konjugat):** Untuk segmen $x_{1:n}$, $\mu \mid \sigma^2 \sim \mathcal{N}(\mu_0, \sigma^2/\kappa_0)$ dan $\sigma^2 \sim \text{Inv-Gamma}(\alpha_0, \beta_0)$ dengan prior baku $\mu_0 = 0{,}0$, $\kappa_0 = 0{,}1$, $\alpha_0 = 2{,}0$, $\beta_0 = 2{,}0$.
  - Statistik cukup: $\kappa_n = \kappa_0 + n$, $\mu_n = (\kappa_0\mu_0 + n\bar{x})/\kappa_n$, $\alpha_n = \alpha_0 + n/2$, $\beta_n = \beta_0 + \frac{1}{2}\sum(x_i - \bar{x})^2 + \frac{\kappa_0 n (\bar{x}-\mu_0)^2}{2\kappa_n}$.
  - Evidensi segmen: $\log p(x_{1:n}) = \ln\Gamma(\alpha_n) - \ln\Gamma(\alpha_0) + \alpha_0\ln\beta_0 - \alpha_n\ln\beta_n + \frac{1}{2}\ln(\kappa_0/\kappa_n) - \frac{n}{2}\ln(2\pi)$.
  - Prediktif satu langkah: $x_{n+1} \mid x_{1:n} \sim t_{2\alpha_n}\!\left(\mu_n,\; \frac{\beta_n(\kappa_n+1)}{\alpha_n\kappa_n}\right)$.
- **Varian model:**
  1. Gaussian varians diketahui $\sigma^2 = 1$ dengan prior $\mu \sim \mathcal{N}(\mu_0, \tau_0^2)$ ($\mu_0=0, \tau_0=2$).
  2. Poisson–Gamma untuk data cacah $x_i \in \mathbb{Z}_{\ge 0}$, $\lambda \sim \text{Gamma}(a_0, b_0)$ ($a_0=2, b_0=1$, prediktif Binomial Negatif).
  3. Likelihood Student-$t$ kokoh ($\nu_r = 4$): versi eksak (kuadratur numerik 2D untuk segmen kecil) dan versi online $O(1)$ per *run-length* berbasis pembobotan EM/IRLS $w_t = (\nu_r + 1)/(\nu_r + (x_t - \mu_n)^2 / s_n^2)$ dengan prediktif $t_{\nu_r}(\mu_n, s_n^2(1 + 1/\kappa_n))$.
- **Prior titik perubahan:**
  - Hazard konstan: $H(r) = h = 1/\lambda$ ($\lambda = 200 \implies h = 0{,}005$ untuk eksperimen MC; $h = 0{,}1$ untuk anchor $T \le 14$).
  - Hazard bergantung *run-length* (Weibull diskret): $H(r) = 1 - \exp\!\left(-((r+1)/\lambda_w)^k + (r/\lambda_w)^k\right)$ dengan $\lambda_w = 50, k = 1{,}5$ (tereduksi ke hazard konstan saat $k = 1$).

## 3. Algoritma & Pembanding

- **BOCPD Online:** Rekursi $P(r_t, x_{1:t})$ pada skala log dengan *log-sum-exp* stabil; varian penuh $O(T^2)$ dan varian dipangkas $R_{\max} = 45$ dengan penyerapan ekor (hanya untuk eksperimen MC, tidak untuk anchor).
- **Offline Forward-Backward (Fearnhead):** Rekursi mundur $Q(t)$ dan maju untuk memperoleh $\log p(x_{1:T})$ dan posterior lokasi titik perubahan $P(c_t = 1 \mid x_{1:T})$.
- **Segmentasi MAP (DP Optimal Partitioning):** Memaksimumkan $\sum_j [\log p(x_{s_j:e_j}) + \ln(1-h)(e_j - s_j)] + (K-1)\ln h$.
- **CUSUM Dua Sisi:** $S_t^+ = \max(0, S_{t-1}^+ + x_t - k)$, $S_t^- = \max(0, S_{t-1}^- - x_t - k)$ dengan $k = 0{,}5$, alarm saat $\max(S_t^+, S_t^-) > h_c$.
- **GLR-CUSUM (pembanding opsional):** $\max_{\max(0, t-W) \le j < t} \frac{(\sum_{i=j+1}^t x_i)^2}{2(t-j)} > h_{\text{glr}}$ ($W = 100$).

## 4. Anchor Eksak (A1–A7) & Koreksi Multiplisitas

- **A1 (Prediktif Konjugat):** $|\log p_{\text{NIG}}(x_{1:n}) - \log p_{\text{Quad2D}}(x_{1:n})| \le 10^{-8}$ (kuadratur Gauss–Legendre 2D $N \in \{16, 32, 64\}$, konvergensi dilaporkan); selisih prediktif Student-$t$ $|\log p_{\text{pred}}(x_{n+1}\mid x_{1:n}) - (\log p(x_{1:n+1}) - \log p(x_{1:n}))| \le 10^{-12}$.
- **A2 (Enumerasi Brute-Force):** Untuk $T = 10$ dan $T = 12$, tiga jalur independen (BOCPD online, Fearnhead offline, brute-force $2^{T-1}$ konfigurasi) menghasilkan $\log p(x_{1:T})$, posterior $P(r_t \mid x_{1:t})$, dan posterior titik perubahan $P(c_t = 1 \mid x_{1:T})$ identik $\le 10^{-12}$.
- **A3 (DP vs Brute-Force):** Untuk 200 aliran acak terkunci ($T = 10$), partisi MAP dari DP sama persis dengan `argmax` brute-force, selisih skor $\le 10^{-12}$.
- **A4 (Prior Tanpa Data):** Likelihood datar ($\log p = 0$) $\implies$ $P(r_t = r) = h(1-h)^r$ ($r < t$) dan $P(r_t = t) = (1-h)^t$ serta $\sum_r P(r_t = r) = 1$, galat $\le 10^{-12}$.
- **A5 (ARL CUSUM Eksak):** Persamaan integral Brook–Evans/Nyström (Gauss–Legendre $N \in \{16, 32, 64, 128\}$; selisih $N=64$ vs $N=128$ dilaporkan $\le 10^{-8}$) untuk $\text{ARL}_0$ dan $\text{ARL}_1$ ($\delta \in \{0{,}5, 1{,}0, 2{,}0\}$), dibandingkan terhadap Monte Carlo ($R = 10{,}000$) dengan koreksi multiplisitas Bonferroni pada $\alpha = 0{,}01$ untuk $m = 8$ uji ($z_{\text{crit}} = \Phi^{-1}(1 - 0{,}01/16) = 3{,}2272$). Galat aproksimasi Siegmund dilaporkan apa adanya.
- **A6 (Batas):** $h \to 0 \implies P(r_t = t) = 1$; $h \to 1 \implies P(r_t = 0) = 1$; deret nol varians ($x_t \equiv 0$) dengan prior NIG $\alpha_0 = 2, \beta_0 = 2$ tetap finite dan stabil. Toleransi $\le 10^{-12}$.
- **A7 (Invariansi & Plasebo Terbalik Waktu):** Transformasi $x'_t = a x_t + b$ ($a > 0$) dengan penskalaan prior $\mu'_0 = a\mu_0 + b$, $\beta'_0 = a^2\beta_0$, $\kappa'_0 = \kappa_0$, $\alpha'_0 = \alpha_0$ mempertahankan $P(r_t \mid x_{1:t})$ dan $P(c_t = 1 \mid x_{1:T})$ invarian $\le 10^{-10}$, serta $\log p'(x'_{1:T}) = \log p(x_{1:T}) - T\ln a$ ($\le 10^{-10}$). Pembalikan waktu pada aliran iid mempertahankan $\log p(x_{1:T}) = \log p(x_{T:1})$ ($\le 10^{-12}$).

## 5. Bagian Unik: Frontier Delay–ARL₀, Salah-Spesifikasi & Peta Pemenang

- **Kalibrasi ke $\text{ARL}_0 \in \{100, 500, 2000\}$:**
  - CUSUM ($k = 0{,}5$): cari ambang eksak $h_c$ dengan bisection ($\le 10^{-8}$) pada $\text{ARL}_0^{(2)}(h_c) = \frac{1}{2}\text{ARL}_0^+(h_c)$ dari Brook–Evans ($N=32$).
  - BOCPD-Gaussian dan BOCPD-Student-$t$ ($\nu_r = 4$): aturan alarm $P(r_t < 10 \mid x_{1:t}) > \tau$, cari $\tau$ dengan bisection CRN Monte Carlo ($R_{\text{cal}} = 1{,}500$) agar $\widehat{\text{ARL}}_0$ cocok dalam interval kepercayaan.
- **Grid Monte Carlo:**
  - `ARL_0`: $\{100, 500, 2000\}$ (3)
  - Jenis lompatan (6) setelah pra-perubahan $t_0 = 50$:
    1. `mean_0.5` ($\Delta\mu = +0{,}5\sigma$)
    2. `mean_1.0` ($\Delta\mu = +1{,}0\sigma$)
    3. `mean_2.0` ($\Delta\mu = +2{,}0\sigma$)
    4. `var_2x` ($\sigma \to \sqrt{2}\sigma$)
    5. `var_4x` ($\sigma \to 2\sigma$)
    6. `mixed_unknown` (campuran acak seragam dari 5 lompatan di atas per replikasi)
  - Spesifikasi derau (5), semua bervariansi marjinal $\sigma^2 = 1$ sebelum $t_0$:
    1. `gaussian_iid` ($\mathcal{N}(0, 1)$)
    2. `student_t_nu3` ($t_3 / \sqrt{3}$)
    3. `student_t_nu5` ($t_5 / \sqrt{5/3}$)
    4. `garch_1_1` ($\omega = 0{,}05, \alpha = 0{,}10, \beta = 0{,}85$)
    5. `ar1` ($\phi = 0{,}5$, inovasi $\mathcal{N}(0, 0{,}75)$)
  - Detektor (3): `cusum`, `bocpd_gaussian`, `bocpd_student_t`.
  - Replikasi: $R = 1{,}000$ per sel grid ($R_{\max} = 45$, $R_{\text{cal}} = 600$) dan $R = 5{,}000$ per sel sentinel ($\text{ARL}_0 = 500$ pada `gaussian_iid` dan `student_t_nu3` untuk `mixed_unknown` dan laju alarm palsu), disesuaikan dari $2{,}000 / 10{,}000$ agar *full run* $\le 15$ menit pada Ruby murni dengan 8 *worker* `fork`.
  - **Falsifier eksplisit:**
    1. `F1`: BOCPD-Gaussian tidak lebih cepat dari CUSUM ($k = 0{,}5$) pada `mixed_unknown` di $\text{ARL}_0 = 500$ (`gaussian_iid`).
    2. `F2`: Inflasi laju alarm palsu BOCPD-Student-$t$ pada `student_t_nu3` $\ge 1{,}5\times$ dibanding `gaussian_iid` pada $\text{ARL}_0 = 500$.

## 6. Hipotesis Terkunci (H1–H3) & Kontrol Negatif

- **H1:** Pada `mixed_unknown` di $\text{ARL}_0 = 500$ (`gaussian_iid`), keterlambatan deteksi BOCPD-Gaussian lebih pendek daripada CUSUM $k = 0{,}5$ ($t < -3{,}23$ untuk selisih $\text{delay}_{\text{BOCPD}} - \text{delay}_{\text{CUSUM}}$).
- **H2:** Pada `student_t_nu3` di ambang kalibrasi `gaussian_iid` ($\text{ARL}_0 = 500$), BOCPD-Gaussian mengalami inflasi laju alarm palsu $\ge 2{,}0\times$.
- **H3:** Pada kondisi yang sama (`student_t_nu3`, $\text{ARL}_0 = 500$), BOCPD-Student-$t$ menekan inflasi laju alarm palsu ke $< 1{,}5\times$.
- **Kontrol Negatif Plasebo:** Perbandingan laju alarm palsu pada aliran `gaussian_iid` asli vs dibalik waktunya ($T = 200$, $\text{ARL}_0 = 500$) pada BOCPD-Gaussian: $|t| \le 2{,}5$ (nol menurut konstruksi).

## 7. RNG, Determinisme & 14 Kriteria A Priori (`C01`–`C14`)

- RNG: SplitMix64 → xoshiro256++ (64-bit integer bertopeng `0xFFFFFFFFFFFFFFFF`), Box–Muller untuk Normal, Gamma/Chi-kuadrat Marsaglia–Tsang untuk Student-$t$.
- Seed per sel: hash FNV-1a 64-bit deterministik dari `(base_seed=20261203, cell_index)`, CRN antar detektor.
- Paralelisme: `Process.fork` + pipa dengan `workers ∈ {1, 2, 4, 8}`, reduksi terurut `cell_index`.
- `C01`–`C14` dievaluasi dengan kosakata seragam `{tercapai, sebagian, belum tercapai, hampa, belum diketahui}`.
