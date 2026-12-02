# SPEC — Day 014f: Volatilitas Lokal-Stokastik (LSV) dengan Metode Partikel & Risiko Model Eksotik

> **Status**: TERKUNCI SEBELUM EKSEKUSI PENUH (`2026-12-03`). Tidak ada parameter, toleransi, grid, bandwidth, atau seed yang disetel setelah eksekusi penuh.

## 1. Model Pasar Sintetis & Permukaan Target

- Parameter pasar dasar: $S_0 = 100{,}0$, $r = 0{,}03$, $q = 0{,}01$, $F_T = S_0 e^{(r-q)T}$.
- **Fungsi volatilitas lokal sumber yang diketahui**:
  $$\sigma_{\text{loc}}(S, t) = \sigma_0 \left[1 + \alpha_{\text{skew}} \tanh\left(\frac{\ln(S_0/S)}{0{,}35}\right)\right](1 + 0{,}15 e^{-t}), \qquad \sigma_0 = 0{,}20,\;\; \alpha_{\text{skew}} = 0{,}30.$$
- **Solver PDE Target**: Crank–Nicolson pada $x = \ln(S/S_0) \in [-2{,}5, 2{,}5]$ dengan $N_x = 401$, $N_t = 400$ (+ 4 *half-step* Rannacher), menghasilkan harga vanilla target $C_{\text{PDE}}(K, T)$ pada $5$ jatuh tempo $T \in \{0{,}25, 0{,}5, 1{,}0, 1{,}5, 2{,}0\}$ $\times$ $9$ *strike* $K \in \{75, 80, 85, 90, 100, 110, 115, 120, 125\}$.
- **Model LSV**:
  $$dS_t = (r-q) S_t\,dt + L(S_t, t)\sqrt{v_t} S_t\,dW^1_t, \qquad dv_t = \kappa(\theta - v_t)\,dt + \xi_\eta \sqrt{v_t}\,dW^2_t, \qquad d\langle W^1, W^2\rangle_t = \rho\,dt,$$
  dengan $v_0 = \theta = 0{,}04$, $\kappa = 2{,}0$, $\xi_\eta = \eta \xi$, $\eta \in \{0,\; 0{,}25,\; 0{,}50,\; 0{,}75,\; 1{,}0\}$.
- **3 Set Parameter Heston**:
  - `weak`: $\xi = 0{,}25, \rho = -0{,}30$
  - `med`: $\xi = 0{,}50, \rho = -0{,}70$ (kasus dasar)
  - `strong`: $\xi = 0{,}75, \rho = -0{,}70$

## 2. Kalibrasi Partikel Guyon–Henry-Labordère

- Mengestimasi $L^2(S, t) = \sigma_{\text{loc}}^2(S, t) / \hat{\mathbb{E}}[v_t \mid S_t = S]$ melalui regresi kernel Nadaraya–Watson *binned* ($M_{\text{bin}} = 201$ pada $x \in [-1{,}5, 1{,}5]$, *bandwidth* Gaussian $h_k = \max(1{,}2 \cdot \mathrm{std}(x) \cdot N^{-1/5},\; 0{,}03)$).
- Pemajuan $v_t$ menggunakan skema **QE Andersen (2008)** ($\psi_c = 1{,}5$), pemajuan $\ln S_t$ menggunakan skema *log-Euler* terkoreksi drift $-\frac{1}{2} L^2 v \Delta t$ dengan korelasi $\rho$, *time-step* harian $\Delta t = 1/252$.
- Batas *clipping* numerik $L(S, t) \in [0{,}05,\; 5{,}0]$ dan $\hat{\mathbb{E}}[v \mid S] \ge 10^{-5}$.

## 3. Anchor Eksak/Independen (A1–A7) & Koreksi Multiplisitas

- **A1 (Heston Semi-Analitik)**: Gil-Pelaez (*little trap*) vs Lewis (2001) $\le 10^{-9}$; *put-call parity* $\le 10^{-12}$; batas $\xi \to 0$ vs Black–Scholes $\le 10^{-8}$.
- **A2 (QE vs Fourier)**: $m_{\text{tests}} = 15$ titik $(K, T)$ ($L \equiv 1$, $R_{\text{seed}} = 20$, $N = 2^{16}$), ambang Bonferroni $\alpha = 0{,}01$: $z_{\text{crit}} = \Phi^{-1}(1 - 0{,}01/30) = 3{,}3976$.
- **A3 (PDE vs Partikel LSV)**: harga vanilla LSV pada $45$ titik ($5 \times 9$) untuk semua $\eta$; galat maks/RMS dilaporkan dan diuji terhadap MCSE + toleransi diskretisasi PDE.
- **A4 (Identitas Kontrak Log)**: $\mathbb{E}[\int_0^T L^2 v\,dt] = 2\mathbb{E}[-\ln(S_T/F_T)]$ dalam $\le 3{,}3976\,\mathrm{SE}$; Heston eksak $\mathbb{E}[\int_0^T v\,dt] = \theta T + (v_0 - \theta)(1 - e^{-\kappa T})/\kappa$ dengan galat $\le 10^{-12}$.
- **A5 (Martingale)**: $\mathbb{E}[e^{-(r-q)T} S_T] = S_0$ dalam $z_{\text{crit}}$ MCSE untuk semua $\eta$, serta bias terhadap $\Delta t$.
- **A6 (Identitas Batas)**: $\eta = 0 \implies |L^2 v - \sigma_{\text{loc}}^2| \le 10^{-12}$; $\xi \to 0 \implies |L^2 \theta - \sigma_{\text{loc}}^2| \le 10^{-12}$.
- **A7 (Konvergensi)**: galat kalibrasi RMS pada $N \in \{2^{14}, 2^{16}, 2^{18}\}$ dan $\Delta t \in \{1/126, 1/252, 1/504\}$ dilaporkan apa adanya.

## 4. Bagian Unik: Peta Risiko Model Eksotik & Uji Kegagalan

- **Produk Eksotik**:
  1. *Forward-start Call*: ATM pada $T_1 = 0{,}5$, jatuh tempo $T_2 = 1{,}5$.
  2. *Up-and-out Barrier Call*: $K = 100{,}0$, $B = 125{,}0$, $T = 1{,}0$, pemantauan harian (+ info BGK).
  3. *Cliquet*: 4 kuartal ($T = 1{,}0$), *cap* $+6\%$, *floor* $-2\%$ per periode, *global floor* $0\%$.
- **Forward Skew**: kemiringan *implied vol* call maju $[T_1, T_2]$ antara $K/S_{T_1} = 0{,}90$ dan $1{,}10$.
- **Falsifier**:
  1. Spread *barrier* antara $\eta = 0$ dan $\eta = 1$ (LSV/Heston) tidak melebihi $3{,}3976\,\mathrm{SE}_{\text{CRN}}$ atau tidak monoton dalam $\eta$.
  2. Pada sapuan ekstrem $\xi \in \{0{,}5, 1{,}0, 1{,}5, 2{,}0\}$, laporkan titik di mana $L^2$ jenuh/meledak atau galat vanilla melampaui $50\text{ bps}$.

## 5. Hipotesis Terkunci (H1–H3) & Kontrol Negatif

- **H1**: *Forward skew* ATM absolut pada $\eta = 0$ lebih datar ($|\text{skew}_{\eta=0}| < |\text{skew}_{\text{Heston}}|$) daripada Heston murni, dan LSV berada di antaranya secara monoton.
- **H2**: Harga *up-and-out barrier call* turun monoton saat $\eta$ naik ($P_{\text{barrier}}(\eta=0) > P_{\text{barrier}}(\eta=0{,}5) > P_{\text{barrier}}(\eta=1)$).
- **H3**: Galat kalibrasi RMS menurun terhadap $N$ dengan laju empiris $\ge N^{-0{,}4}$ (pangkat $\le -0{,}40$).
- **Kontrol Negatif Plasebo**: Perbandingan CRN berpasangan dua realisasi independen identik (permutasi tanda simetris acak pada replikasi $\eta = 0{,}5$) menghasilkan $|t| \le 2{,}5$.

## 6. Determinisme & 14 Kriteria A Priori (`C01`–`C14`)

- RNG: `numpy.random.Generator(PCG64)` dengan `OMP_NUM_THREADS=OPENBLAS_NUM_THREADS=1` dan reduksi `multiprocessing` terurut indeks (`workers ∈ {1, 2, 4}`).
- `C01`–`C14` dievaluasi dengan kosakata seragam `{tercapai, sebagian, belum tercapai, hampa, belum diketahui}`.
