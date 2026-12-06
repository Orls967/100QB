# SPEC: Eranos (`day018h_eranos_credibility`) — Q36 Kredibilitas Bühlmann–Straub

## 1. Lingkup Sintetis & Pembeda
Seluruh entitas, kontrak, klaim, distribusi, dan hasil adalah model sintetis; bukan data asuransi nyata dan bukan nasihat aktuaria.
Pembeda dari proyek berdekatan: `day003f` (ruin Cramér–Lundberg) memodelkan probabilitas kebangkrutan surplus; `day005e` (copula & alokasi Euler) memodelkan ketergantungan ekor; `day018f` (Gye) adalah simulasi federasi pool mutual. **Eranos** memodelkan estimasi tarif premi per kontrak secara analitik dan empiris-Bayes melalui peminjaman kekuatan portofolio (*experience rating* Bühlmann–Straub).

## 2. Model & Parameter Struktural
Portofolio terdiri atas $I$ kontrak, kontrak $i$ diamati selama $n_i$ periode dengan bobot/volume $w_{ij} > 0$, $w_{i\bullet} = \sum_j w_{ij}$, $w_{\bullet\bullet} = \sum_i w_{i\bullet}$, dan rata-rata tertimbang $\bar{X}_{i,w} = \frac{1}{w_{i\bullet}} \sum_j w_{ij} X_{ij}$.
Asumsi momen bersyarat: $E[X_{ij}\mid\Theta_i] = \mu(\Theta_i)$ dan $\mathrm{Var}(X_{ij}\mid\Theta_i) = \sigma^2(\Theta_i)/w_{ij}$.
Parameter struktural: $\mu_0 = E[\mu(\Theta)]$, $s^2 = E[\sigma^2(\Theta)]$, $a = \mathrm{Var}(\mu(\Theta))$, $\kappa = s^2 / a$.

Premi kredibilitas:
$$P_i = Z_i \bar{X}_{i,w} + (1 - Z_i) \hat{\mu}, \qquad Z_i = \frac{w_{i\bullet}}{w_{i\bullet} + \kappa}.$$

Estimator tak bias Bühlmann–Straub:
- $\hat{s}^2 = \frac{1}{\sum_i (n_i - 1)} \sum_{i=1}^I \sum_{j=1}^{n_i} w_{ij} (X_{ij} - \bar{X}_{i,w})^2$
- $\bar{X}_{w} = \frac{1}{w_{\bullet\bullet}} \sum_i w_{i\bullet} \bar{X}_{i,w}$
- $c_w = w_{\bullet\bullet} - \frac{\sum_i w_{i\bullet}^2}{w_{\bullet\bullet}}$, $\hat{a}_{\text{raw}} = \frac{\sum_i w_{i\bullet} (\bar{X}_{i,w} - \bar{X}_w)^2 - (I - 1)\hat{s}^2}{c_w}$, $\hat{a} = \max(0, \hat{a}_{\text{raw}})$
- $\hat{\mu}_{\text{cred}} = \frac{\sum_i \hat{Z}_i \bar{X}_{i,w}}{\sum_i \hat{Z}_i}$ (dengan $\hat{\kappa} = \hat{s}^2/\hat{a}$ bila $\hat{a} > 0$, atau $\hat{Z}_i = 0$ dan $\hat{\mu}_{\text{cred}} = \bar{X}_w$ bila $\hat{a} = 0$).

## 3. Tiga Keluarga Model (F1–F3)
1. **F1 (Normal–Normal konjugat):** $\mu_i \sim N(\mu_0, a)$, $X_{ij}\mid\mu_i \sim N(\mu_i, s^2 / w_{ij})$. Rata-rata posterior Bayes identik dengan premi kredibilitas orakel.
2. **F2 (Poisson–Gamma konjugat):** $\Theta_i \sim \mathrm{Gamma}(\alpha, \beta)$ dengan $E[\Theta_i] = \alpha/\beta = \mu_0$, $\mathrm{Var}(\Theta_i) = \alpha/\beta^2 = a$, sehingga $\kappa = \beta$. Klaim $N_{ij}\mid\Theta_i \sim \mathrm{Poisson}(w_{ij}\Theta_i)$, $X_{ij} = N_{ij}/w_{ij}$, sehingga $E[X_{ij}\mid\Theta_i]=\Theta_i$ dan $\mathrm{Var}(X_{ij}\mid\Theta_i)=\Theta_i/w_{ij}$ dengan $s^2 = \mu_0$. Rata-rata posterior $\frac{\alpha + \sum_j N_{ij}}{\beta + w_{i\bullet}}$ identik dengan premi kredibilitas orakel.
3. **F3 (Poisson–Lognormal gabungan dengan faktor laten bersama $U_i \sim N(0,1)$):**
   Frekuensi $N_{ij}\mid U_i \sim \mathrm{Poisson}(w_{ij}\lambda_0 e^{\gamma_f U_i})$ dan severitas individual $Y_{ijk}\mid U_i \sim \mathrm{Lognormal}(\mu_s + \gamma_s U_i, \sigma_s^2)$, dengan $X_{ij} = \frac{1}{w_{ij}} \sum_{k=1}^{N_{ij}} Y_{ijk}$. Rata-rata posterior $E[\mu(U_i)\mid\text{data}_i]$ bersifat nonlinier dan dihitung dengan kuadratur Gauss–Hermite $M = 20$ titik atas prior $U_i \sim N(0,1)$.

## 4. Anchor Eksak & Toleransi Terkunci
- **A1 (Bayes = kredibilitas pada F1 & F2, bobot tak seragam):** galat maks `<= 1e-12`.
- **A2 (optimalitas Z via enumerasi):** prior diskret 5 titik, Bernoulli $n \le 6$; `|Z_formula - Z_quad_min| <= 1e-12` dan `|Z_formula - Z_golden| <= 1e-9`.
- **A3 (ketakbiasan $\hat{s}^2$ dan $\hat{a}_{\text{raw}}$):** enumerasi eksak kasus diskret kecil `<= 1e-12`.
- **A4 (sifat saldo):** $|\sum_i w_{i\bullet} P_i - \sum_i w_{i\bullet} \bar{X}_{i,w}| <= 1e-12$ memakai $\hat{\mu}_{\text{cred}}$.
- **A5 (batas):** $a \to 0 \Rightarrow Z \to 0$, $a \to \infty$ atau $w \to \infty \Rightarrow Z \to 1$, bobot seragam $\Rightarrow$ Bühlmann klasik, kontrak tunggal ($I=1$) terdefinisi stabil, data nol varians stabil; toleransi `<= 1e-12`.
- **A6 (invariansi):** permutasi kontrak/periode, ekuivariansi pergeseran $X + c$ & penskalaan $\alpha X$ ($\alpha > 0$), serta penskalaan bobot $w \mapsto \lambda w$ dengan $s^2 \mapsto \lambda s^2$ (karena $\mathrm{Var}(X_{ij}\mid\Theta_i) = \sigma^2(\Theta_i)/w_{ij}$, sehingga $Z_i = \frac{\lambda w_{i\bullet}}{\lambda w_{i\bullet} + \lambda s^2 / a}$ tetap invarian); toleransi `<= 1e-10`.
- **A7 (kuadratur independen F3):** Gauss–Hermite ($M = 16, 20, 32$) vs trapesium bersambungan ($N_{\text{trap}} = 401$ pada $[-8, 8]$); galat `<= 1e-8`.

## 5. Grid Monte Carlo, Bagian Unik, & Multiplisitas
- **Grid:** $3\text{ keluarga (F1, F2, F3)} \times 3\text{ }CV(w) \in \{0.0, 0.5, 1.5\} \times 3\text{ }\kappa \in \{0.5, 2.0, 8.0\} \times 3\text{ }I \in \{10, 50, 200\} \times 2\text{ }n \in \{3, 10\} = 162$ sel.
- **Replikasi:** `R_grid = 2000` per sel, `R_sentinel = 10000` pada sel sentinel.
- **Pengali optimalitas Z:** $c \in \{0.50, 0.75, 0.90, 1.00, 1.10, 1.25, 1.50\}$ atas $Z_{\text{oracle}}$ dengan CRN antar-pengali.
- **Koreksi multiplisitas (`QNT-04`):** $m = 10$ uji simultan pada $\alpha = 0.01$ (Bonferroni $\alpha_{\text{adj}} = 0.001$, $z_{\text{crit}} = 3.290527$). Lantai $SE \ge 1e-12$; $|t| > 10^3$ atau $|d| > 50$ ditandai `hampa`.
- **Falsifier Bagian Unik:**
  - `U1`: pada F1 dan F2, $c = 1.00$ harus menjadi minimum MSE di antara 7 pengali di luar batas multiplisitas.
  - `U2`: pada F3, kredibilitas linier orakel harus memiliki MSE lebih besar secara signifikan ($t > z_{\text{crit}}$) dibanding Bayes kuadratur.
  - `U3`: rasio MSE terestimasi/orakel harus turun dari $I=10$ ke $I=200$.
- **Tiga Hipotesis Terkunci:**
  - `H1`: rasio MSE terestimasi/orakel pada $I=10$ lebih besar dari $I=200$ di seluruh keluarga F1–F3.
  - `H2`: pada $CV(w)=1.5$, Bühlmann tanpa bobot memiliki MSE $\ge 5\%$ lebih besar dari Bühlmann–Straub pada F1.
  - `H3`: pada F3, kredibilitas linier orakel memiliki MSE $\ge 2\%$ lebih besar dari Bayes kuadratur.
- **Kontrol Negatif Plasebo (`QNT-05`):** permutasi acak bobot dan periode antar-kontrak pada data tanpa heterogenitas ($a = 0$): rata-rata $\hat{a}_{\text{raw}}$ tidak berbeda signifikan dari $0$ ($|t| \le z_{\text{crit}}$) dan MSE kredibilitas terestimasi tidak melebihi kredibilitas nol di luar toleransi.
