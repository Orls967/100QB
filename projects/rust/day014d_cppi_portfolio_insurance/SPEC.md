# SPEC — Day 014d: Asuransi Portofolio Dinamis (CPPI, TIPP, OBPI) dengan Risiko Gap Eksak

> **Status**: TERKUNCI SEBELUM EKSEKUSI PENUH (`2026-12-03`). Tidak ada parameter, toleransi, atau kriteria yang disetel setelah simulasi penuh dijalankan.

## 1. Model Pasar Sintetis

Aset berisiko $S_t$ mengikuti proses *double lognormal jump-diffusion* (Merton, 1976) pada ukuran fisik $\mathbb{P}$:

$$\frac{dS_t}{S_{t^-}} = (\mu - \lambda \kappa)\,dt + \sigma\,dW_t + (e^J - 1)\,dN_t, \qquad J \sim \mathcal{N}(m_J, s_J^2), \qquad \kappa = e^{m_J + \frac{1}{2} s_J^2} - 1,$$

dengan aset bebas risiko $B_t = B_0 e^{rt}$. Parameter dasar sintetis:
- $S_0 = 100{,}0$, $V_0 = 100{,}0$, $F_0 = 85{,}0$ ($C_0 = V_0 - F_0 = 15{,}0$)
- $r = 0{,}04$, $\mu = 0{,}08$, $\sigma = 0{,}18$
- $m_J = -0{,}12$, $s_J = 0{,}15$ ($\kappa = e^{-0{,}12 + 0{,}01125} - 1 \approx -0{,}103051$)

## 2. Strategi Portofolio

1. **CPPI**: Lantai $F_t = F_0 e^{rt}$, bantalan $C_t = \max(V_t - F_t, 0)$, eksposur $E_t = \min(m C_t, L V_t)$ untuk $C_t > 0$ (dan $E_t = 0$ jika terjadi *gap* $V_t \le F_t$).
2. **TIPP**: Lantai *ratchet* $F_t = \max(F_{t^-} e^{r\Delta}, p V_t)$ dengan $p = 0{,}90$, $F_0^{\text{TIPP}} = \max(F_0, p V_0) = 90{,}0$, $E_t = \min(m \max(V_t - F_t, 0), L V_t)$.
3. **OBPI**: $q_{\text{obpi}}$ unit $(S_t + P_{\text{BS}}(S_t, K_{\text{unit}}, T-t))$ di mana $K_{\text{unit}}$ diselesaikan via biseksi sehingga $q_{\text{obpi}} = F_T / K_{\text{unit}}$ dan $q_{\text{obpi}}(S_0 + P_{\text{BS}}(S_0, K_{\text{unit}}, T)) = V_0$, menjamin $V_T^{\text{OBPI}} = \max(q_{\text{obpi}} S_T, F_T) \ge F_T$.

## 3. Anchor Eksak (A1–A7) & Toleransi Terkunci

- **A1 (CPPI Waktu-Kontinu Tanpa Lompatan, $\lambda = 0, L = \infty$)**:
  - $\ln(C_T/C_0) \sim \mathcal{N}(\mu_C T, \sigma_C^2 T)$ dengan $\mu_C = r + m(\mu - r) - \frac{1}{2}m^2\sigma^2$, $\sigma_C = m\sigma$.
  - $\mathbb{E}[C_T^k] = C_0^k \exp(k(r + m(\mu-r))T + \frac{1}{2}k(k-1)m^2\sigma^2 T)$.
  - Kuantil $Q_\alpha(V_T) = F_T + C_0 \exp(\mu_C T + \sigma_C\sqrt{T}\,\Phi^{-1}(\alpha))$ dan $P(V_T < K) = \Phi((\ln((K-F_T)/C_0) - \mu_C T)/(\sigma_C\sqrt{T}))$ untuk $K > F_T$.
  - **Toleransi A1**: galat relatif terhadap kuadratur Gauss–Hermite 128-titik $\le 10^{-9}$.
- **A2 (Kompensasi Lompatan Kontinu, $L = \infty$)**:
  - $\mathbb{E}[C_T] = C_0 \exp((r + m(\mu - r)) T)$ eksak untuk seluruh $\lambda \ge 0$ (tanpa absorpsi sebelum jatuh tempo).
  - **Toleransi A2**: MC *event-driven* kontinu ($R = 200{,}000$) berada dalam $|z| \le 3{,}0$ MCSE untuk $\lambda \in \{0, 0{,}5, 1, 2, 4\}$.
- **A3 (Peluang Gap Waktu-Kontinu Eksak, $L = \infty, m > 1$)**:
  - $q(m) = \Phi\left(\frac{\ln(1 - 1/m) - m_J}{s_J}\right)$ untuk $m > 1$ ($0$ untuk $m \le 1$).
  - $P(\text{gap sebelum } T) = 1 - \exp(-\lambda T q(m))$.
  - **Toleransi A3**: MC *event-driven* kontinu ($R = 200{,}000$) memenuhi $|P_{\text{MC}} - P_{\text{eksak}}| \le 3\,\mathrm{SE}_{\text{eksak}}$ (dan selang Wilson 95% dilaporkan).
- **A4 (CPPI Rebalancing Diskret GBM, $\lambda = 0, L = \infty, \Delta = T/N$)**:
  - Faktor bantalan i.i.d. per langkah: $G = e^{r\Delta} + m(X - e^{r\Delta})$, $X = S_{k+1}/S_k$.
  - $\mathbb{E}[G] = e^{r\Delta} + m(e^{\mu\Delta} - e^{r\Delta})$, $\mathbb{E}[G^2] = (1-m)^2 e^{2r\Delta} + 2m(1-m)e^{(r+\mu)\Delta} + m^2 e^{(2\mu+\sigma^2)\Delta}$.
  - $p_{\text{step}}(\Delta, m) = \Phi\left(\frac{\ln(1 - 1/m) + (r - \mu + \frac{1}{2}\sigma^2)\Delta}{\sigma\sqrt{\Delta}}\right)$ ($m > 1$), dan $P(\text{gap dalam } N \text{ langkah}) = 1 - (1 - p_{\text{step}})^N$.
  - **Toleransi A4**: MC diskret ($R = 200{,}000$) berada dalam $|z| \le 3{,}0$ MCSE.
- **A5 (Black–Scholes OBPI)**:
  - *Put-call parity* $|C - P - (S - K e^{-rT})| < 10^{-10}$ dan batas arbitrase pada 25 titik uji; *payoff* OBPI $V_T^{\text{OBPI}} \ge F_T - 10^{-10}$ pada 100% jalur MC.
- **A6 (Identitas Batas)**:
  - $m = 0 \implies |V_T - V_0 e^{rT}| < 10^{-12}$ (dan $|V_T - F_0 e^{rT}| < 10^{-12}$ saat $C_0 = 0$).
  - $m = 1, L = \infty \implies |V_T - (F_0 e^{rT} + C_0 S_T / S_0)| < 10^{-12}$.
- **A7 (Konvergensi Gap-Bias Diskret)**:
  - $\Delta_k = 2^{-k} / 252$ tahun ($k = 0, 1, \dots, 6$, ekuivalen $1, 1/2, \dots, 1/64$ hari perdagangan).
  - Laporkan galat $|P_{\text{disc}}(\Delta_k) - P_{\text{cont}}|$ dan laju konvergensi terukur secara jujur untuk $\lambda = 0$ (A4 eksak vs $0$) dan $\lambda = 1$ (CRN MC $R = 200{,}000$ vs A3).

## 4. Bagian Unik: Anggaran Risiko Gap Eksak $m^*(\varepsilon)$

- Untuk $\varepsilon \in \{0{,}01, 0{,}001, 0{,}0001\}$, $\lambda \in \{0{,}5, 1, 2, 4\}$, $T \in \{1, 3, 5\}$:
  - Cari $m^*(\varepsilon)$ terbesar dengan $1 - \exp(-\lambda T q(m)) \le \varepsilon$ via biseksi sendiri pada $(1, 50]$ dengan toleransi residu $|P_{\text{eksak}}(m^*) - \varepsilon| \le 10^{-12}$.
  - **Falsifier**: pada verifikasi MC kontinu ($R = 200{,}000$), jika $P_{\text{MC}}(\text{gap}) > \varepsilon + 3\,\mathrm{SE}(\varepsilon)$ pada $\ge 1$ sel, kriteria verifikasi dinyatakan GAGAL.
  - Hitung biaya anggaran eksak $\mathbb{E}[V_T(m^*)] - \mathbb{E}[V_T(m_{\text{unconstrained}})]$ ($m_{\text{unconstrained}} = 5$).
  - Sensitivitas salah-spesifikasi $\lambda \in \{0{,}5\lambda, \lambda, 2\lambda\}$ via CRN MC ($R = 200{,}000$).

## 5. Grid Monte Carlo & Statistik

- **Grid penuh**: $m \in \{1, 2, 3, 4, 5, 6, 8, 10\}$, $\lambda \in \{0, 0{,}5, 1, 2, 4\}$, $\Delta \in \{\text{daily}(252), \text{weekly}(52), \text{monthly}(12)\}$, $L \in \{\infty, 3, 5\}$, $T \in \{1, 3, 5\}$ tahun $\times$ $\{\text{CPPI}, \text{TIPP}(p=0{,}9), \text{OBPI}\}$ (total $1{,}080$ sel CPPI, $1{,}080$ sel TIPP, $45$ konfigurasi OBPI).
- **Ukuran sampel**: $R_{\text{sentinel}} = 200{,}000$, $R_{\text{grid}} = 20{,}000$ (CRN lintas strategi dalam setiap $(\lambda, \Delta, T)$).
- **Lantai SE & Aturan Hampa**: uji selisih berpasangan dianggap `hampa` jika $\mathrm{SE} < 10^{-12}$ tanpa variasi stokastik, atau $|t| > 10^3$, atau $|d| > 50$.
- **RNG**: `SplitMix64` $\to$ `xoshiro256++` + Box–Muller/Knuth-Poisson per jalur (deterministik terhadap `worker_count ∈ {1, 2, 4, 8}`).

## 6. Hipotesis Uji (3 Klaim Tunggal + 1 Kontrol Negatif)

- **H1**: Pada rebalancing diskret dengan lompatan ($\lambda = 1, L = \infty, T = 1, m = 4$), peluang *gap* $P(\text{gap})$ meningkat monoton terhadap interval $\Delta$ ($\text{monthly} > \text{weekly} > \text{daily}$) dengan selisih berpasangan $> 3\,\mathrm{SE}$.
- **H2**: Pada CRN MC ($\lambda = 1, T = 3$, *daily*, $m = 4, L = \infty$), TIPP ($p = 0{,}9$) menghasilkan *max drawdown* rata-rata lebih rendah daripada CPPI sekaligus $\mathbb{E}[V_T]$ lebih rendah (biaya proteksi *ratchet*), keduanya dengan $|t| > 3{,}0$.
- **H3**: Batas *leverage* $L = 3$ dibanding $L = \infty$ ($m = 6, \lambda = 1, T = 1$, *daily*) menurunkan $\mathrm{Var}(V_T)$ secara signifikan ($|t| > 3{,}0$ pada selisih kuadrat deviasi berpasangan).
- **Kontrol Negatif (Plasebo Nol-Secara-Konstruksi)**: Pada $\lambda = 0, L = \infty, m = 1$, selisih berpasangan $V_T^{\text{CPPI}} - (F_T + C_0 S_T / S_0)$ memiliki rata-rata $|\bar{\Delta}| < 10^{-12}$ dan $0$ kejadian *gap* pada seluruh $R_{\text{sentinel}}$ jalur.

## 7. Daftar 14 Kriteria A Priori (`C01`–`C14`)

1. `C01`: A1 galat relatif $\le 10^{-9}$ vs kuadratur 128-titik.
2. `C02`: A2 $\max |z| \le 3{,}0$ untuk $\mathbb{E}[C_T]$ ($R = 200\text{k}$).
3. `C03`: A3 $0$ sel di luar $3\,\mathrm{SE}_{\text{eksak}}$ pada $24$ sel $(m, \lambda)$ ($R = 200\text{k}$).
4. `C04`: A4 $\max |z| \le 3{,}0$ untuk momen ke-1, ke-2, dan $P(\text{gap})$ diskret ($R = 200\text{k}$).
5. `C05`: A5 *put-call parity* $< 10^{-10}$, batas arbitrase $100\%$, dan $V_T^{\text{OBPI}} \ge F_T - 10^{-10}$.
6. `C06`: A6 identitas batas $m=0$ dan $m=1$ dengan galat $< 10^{-12}$.
7. `C07`: A7 konvergensi diskret $\Delta_k = 2^{-k}/252$ terukur dan dilaporkan jujur ($\text{rate} > 0$).
8. `C08`: Biseksi $m^*(\varepsilon)$ mencapai residu $\le 10^{-12}$ pada seluruh $36$ sel $(\varepsilon, \lambda, T)$.
9. `C09`: Verifikasi MC $m^*(\varepsilon)$ ($R = 200\text{k}$): $0$ pelanggaran *falsifier* $P_{\text{MC}} > \varepsilon + 3\,\mathrm{SE}$.
10. `C10`: Hipotesis H1 teruji dengan selisih berpasangan $> 3\,\mathrm{SE}$.
11. `C11`: Hipotesis H2 teruji dengan $|t| > 3{,}0$ pada drawdown dan $\mathbb{E}[V_T]$.
12. `C12`: Hipotesis H3 teruji dengan $\mathrm{Var}(V_T | L=3) < \mathrm{Var}(V_T | L=\infty)$ dan $|t| > 3{,}0$.
13. `C13`: Kontrol negatif $\lambda=0, m=1, L=\infty$ menghasilkan $|\bar{\Delta}| < 10^{-12}$ dan $0$ *gap*.
14. `C14`: Invariansi *worker* `1/2/4/8` bit-identik pada *checksum* FNV-1a dan seluruh metrik `results.json`.
