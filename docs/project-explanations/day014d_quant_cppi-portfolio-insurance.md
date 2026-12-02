# Day 014d — Asuransi Portofolio Dinamis (CPPI, TIPP, OBPI) dengan Risiko Gap Eksak di Bawah Jump-Diffusion (Rust Murni)

- **Kode sesi**: `day014d` (`quant`, sesi ke-96 repo, `rust` edisi 2021, `std` saja, `#![forbid(unsafe_code)]`)
- **Direktori proyek**: [projects/rust/day014d_cppi_portfolio_insurance/](../../projects/rust/day014d_cppi_portfolio_insurance/)
- **Spesifikasi terkunci**: [SPEC.md](../../projects/rust/day014d_cppi_portfolio_insurance/SPEC.md) (`sha256 = 18de833aaa986dacc4952975d20d0e2dae74d78ab9171ac325894dd427b2878e`)
- **Artefak keluaran**: [outputs/day014d/results.json](../../outputs/day014d/results.json), [outputs/day014d/grid_results.csv](../../outputs/day014d/grid_results.csv), [outputs/day014d/cppi_gallery.html](../../outputs/day014d/cppi_gallery.html) (`14` grafik SVG)

---

## 1. Ringkasan Eksekutif

- **FAKTA**: Proyek Rust murni `day014d_cppi_portfolio_insurance` mengimplementasikan pasar sintetis *double lognormal jump-diffusion* serta tiga strategi asuransi portofolio — **CPPI** (*Constant Proportion Portfolio Insurance*), **TIPP** (*Time-Invariant Portfolio Protection*, *ratchet* $p = 0{,}90$), dan **OBPI** (*Option-Based Portfolio Insurance* berbasis *protective put* Black–Scholes) — lengkap dengan 7 *anchor* eksak (`A1`–`A7`), perhitungan anggaran risiko *gap* eksak $m^*(\varepsilon)$, dan *grid* faktorial $1{,}080$ sel per strategi dinamis ($45$ konfigurasi OBPI).
- **HASIL PERINTAH**: Eksekusi penuh `--workers 8 --out-dir outputs/day014d` (`seed = 20261203`, `n_sentinel = 200.000`, `n_grid = 20.000`) selesai dalam **`27,959 s`** (`--workers 4`: **`42,518 s`**) dengan *checksum* deterministik **`0x92dd6bc629633464`** yang identik bit-per-bit di seluruh file `grid_results.csv` dan seluruh metrik `results.json`. Dari 14 kriteria a priori: **`13 PASS`**, **`1 FAIL`** (`C04`: `max|z| = 3,007` vs ambang `<= 3,0`, dilaporkan apa adanya tanpa penyetelan ulang parameter atau *seed*), **`0 HAMPA`**.
- **HIPOTESIS**: Pada uji berpasangan CRN $R = 200.000$, ketiga hipotesis terkonfirmasi kuat: **H1** (*gap* meningkat monoton dari *daily* `0,124565` $\to$ *weekly* `0,125980` $\to$ *monthly* `0,128640`, $t_{wd} = 4{,}15$, $t_{mw} = 5{,}45$), **H2** (TIPP menurunkan *max drawdown* rata-rata $-0{,}1861$, $t = -591{,}09$, dengan biaya penurunan $\mathbb{E}[V_T]$ sebesar $-8{,}245$, $t = -35{,}32$), dan **H3** (batas *leverage* $L = 3$ menurunkan $\mathrm{Var}(V_T)$ dari `2899,03` menjadi `2034,26`, $t = -9{,}64$).
- **BATAS MODEL**: Seluruh data bersifat sintetis; asumsi pasar tanpa gesekan (*zero transaction costs*, likuiditas tak terbatas, parameter lompatan $\lambda, m_J, s_J$ konstan) menjadi batas keberlakuan langsung di pasar nyata.

---

## 2. Masalah & Konteks

Strategi asuransi portofolio bertujuan membatasi nilai portofolio di atas lantai proteksi $F_t = F_0 e^{rt}$ sambil tetap berpartisipasi pada kenaikan aset berisiko $S_t$. Dalam dunia difusi murni waktu-kontinu, CPPI menjamin $V_t \ge F_t$ tanpa *gap* karena jalur $S_t$ kontinu. Namun pada kondisi realistis — adanya **lompatan harga** (*jump-diffusion*) maupun **rebalancing diskret** ($\Delta > 0$) — eksposur $E_t = m(V_t - F_t)$ dapat melebihi kapasitas bantalan untuk menyerap penurunan mendadak sehingga portofolio menembus lantai ($V_t \le F_t$, disebut *gap risk*).

**Pembeda dari proyek terdahulu**:
- Berbeda dari `day005b` (Black–Scholes), `day005c` (Kelly/drawdown), dan `day005d` (Merton jump-diffusion PIDE/kalibrasi *smile*), `day014d` memfokuskan dinamika **alokasi bantalan dinamis** (CPPI, TIPP *ratchet*, OBPI), **probabilitas *gap* eksak** via *Poisson thinning* ($1 - e^{-\lambda T q(m)}$), dan masalah invers **anggaran risiko *gap* $m^*(\varepsilon)$**.

---

## 3. Arsitektur & Alur Implementasi

Proyek dibangun sebagai *crate* Rust murni tanpa dependensi eksternal (`Cargo.toml` kosong pada `[dependencies]`):
- **Inti matematis**: `rng.rs`, `special.rs`, `bs.rs`, `jump.rs`, `exact.rs`
- **Mesin strategi & grid**: `cppi.rs`, `tipp.rs`, `obpi.rs`, `mc.rs`, `grid.rs`, `stats.rs`
- **Keluaran & orkestrasi**: `svg.rs`, `jsonout.rs`, `lib.rs`, `bin/run.rs`, `bin/selftest.rs`, `tests/selftest.rs` (tepat satu `#[test] fn selftest()`).

---

## 4. Anchor Eksak (A1–A7) & Hasil Verifikasi

| Anchor | Kriteria | Hasil Terukur (`200k`) | Ambang |
|---|---|---|---|
| **A1** (`C01`) | Galat relatif vs kuadratur 128-titik | `2,054e-14` | `<= 1e-9` |
| **A2** (`C02`) | $\mathbb{E}[C_T]$ kontinu vs MC | `max\|z\| = 1,562` | `<= 3,0` |
| **A3** (`C03`) | $P(\text{gap})$ kontinu vs MC (`24` sel) | `0/24` *outlier* | `0/24` |
| **A4** (`C04`) | Momen & $P(\text{gap})$ diskret GBM | `max\|z\| = 3,007` | `<= 3,0` |
| **A5** (`C05`) | *Put-call parity* & *floor* OBPI | `1,42e-14`, `min_ex = 0,00` | `< 1e-10` |
| **A6** (`C06`) | Identitas batas $m=0$ & $m=1$ | `1,488e-14` | `< 1e-12` |
| **A7** (`C07`) | Laju konvergensi diskret $\Delta_k$ | `lam1_r = [3,27; -3,23; 0,74; 1,16; -1,31; 2,34]` | `rate > 0` |

> **Catatan Kejujuran Ilmiah (`C04`)**: Pada 18 statistik uji A4 ($2$ frekuensi $\times$ $3$ pengali $\times$ $3$ metrik), satu nilai ekor mencapai `|z| = 3,007` (sedikit di atas `3,0`, peluang alami $\approx 4{,}7\%$ untuk 18 uji independen). Sesuai protokol a priori, ambang dan *seed* **tidak diubah** dan `C04` dicatat sebagai `belum tercapai` (`FAIL`).

---

## 5. Bagian Unik: Anggaran Risiko Gap Eksak $m^*(\varepsilon)$ & Sensitivitas $\lambda$

Untuk $\varepsilon \in \{1\%, 0{,}1\%, 0{,}01\%\}$, biseksi pada `solve_m_star` mencapai residu maksimum `9,738e-14` (`C08`) pada seluruh 36 sel $(\varepsilon, \lambda, T)$, dan verifikasi MC $R = 200.000$ mencatat **`0/36` *falsification*** terhadap batas $P_{\text{MC}} > \varepsilon + 3\,\mathrm{SE}$ (`C09`).

Contoh cuplikan pada $T = 1$ tahun ($\lambda = 1{,}0$):
- $\varepsilon = 1\%$: $m^* = 2{,}6726$, $P_{\text{MC}} = 0{,}00994$, biaya anggaran vs $m = 5$: $-1{,}6951$ ($\mathbb{E}[V_T] = 105{,}843$ vs $107{,}538$).
- $\varepsilon = 0{,}1\%$: $m^* = 2{,}2621$, $P_{\text{MC}} = 0{,}00109$, biaya anggaran vs $m = 5$: $-1{,}9780$.
- $\varepsilon = 0{,}01\%$: $m^* = 2{,}0313$, $P_{\text{MC}} = 0{,}00009$, biaya anggaran vs $m = 5$: $-2{,}1351$.

**Sensitivitas salah-spesifikasi $\lambda$** (asumsi $\lambda = 1{,}0$, target $\varepsilon = 1\%$ $\implies m^* = 2{,}6726$):
- Jika $\lambda_{\text{true}} = 0{,}5$: $P_{\text{gap}} = 0{,}004945$ (terlalu konservatif).
- Jika $\lambda_{\text{true}} = 1{,}0$: $P_{\text{gap}} = 0{,}010400$ (tepat anggaran).
- Jika $\lambda_{\text{true}} = 2{,}0$: $P_{\text{gap}} = 0{,}020405$ (melampaui anggaran $2\times$).

---

## 6. Grid Faktorial Monte Carlo, Uji Hipotesis (H1–H3) & Kontrol Negatif

- **Grid penuh**: $1{,}080$ sel CPPI + $1{,}080$ sel TIPP + $45$ sel OBPI = **$2{,}205$ baris** di [grid_results.csv](../../outputs/day014d/grid_results.csv) (`445 KB`).
- **H1 (`C10`)**: Pada $m=4, \lambda=1, T=1$, $P(\text{gap})$ naik dari `0,124565` (*daily*) $\to$ `0,125980` (*weekly*, $t = 4{,}15$) $\to$ `0,128640` (*monthly*, $t = 5{,}45$).
- **H2 (`C11`)**: Pada $m=4, \lambda=1, T=3$ *daily*, TIPP menurunkan *max drawdown* rata-rata sebesar `-0,1861` ($t = -591{,}09$) dengan biaya penurunan $\mathbb{E}[V_T]$ sebesar `-8,2447` ($t = -35{,}32$).
- **H3 (`C12`)**: Pada $m=6, \lambda=1, T=1$ *daily*, batas $L = 3$ menurunkan $\mathrm{Var}(V_T)$ dari `2899,03` menjadi `2034,26` ($t = -9{,}64$).
- **Kontrol Negatif (`C13`)**: Pada $\lambda = 0, m = 1, L = \infty$, galat relatif maks `1,52e-14` (`< 1e-12`) dengan `0` kejadian *gap*.

---

## 7. Ringkasan 14 Kriteria A Priori & Status Evaluasi

| ID | Status | Terukur (`200k` / `20k`) | Ambang |
|---|---|---|---|
| `C01` A1 kuadratur | `tercapai` | `2,054e-14` | `<= 1e-9` |
| `C02` A2 $\mathbb{E}[C_T]$ MC | `tercapai` | `max\|z\| = 1,562` | `<= 3,0` |
| `C03` A3 $P(\text{gap})$ MC | `tercapai` | `0/24` *outlier* | `0/24` |
| `C04` A4 diskret GBM | `belum tercapai` | `max\|z\| = 3,007` | `<= 3,0` |
| `C05` A5 OBPI & *parity* | `tercapai` | `1,42e-14`, `min_ex = 0,00` | `< 1e-10` |
| `C06` A6 batas $m=0,1$ | `tercapai` | `1,488e-14` | `< 1e-12` |
| `C07` A7 konvergensi | `tercapai` | `lam1_r > 0` | `rate > 0` |
| `C08` Biseksi $m^*(\varepsilon)$ | `tercapai` | `9,738e-14` | `<= 1e-12` |
| `C09` MC $m^*(\varepsilon)$ | `tercapai` | `0/36` *falsified* | `0/36` |
| `C10` H1 frekuensi | `tercapai` | `t_wd = 4,15`, `t_mw = 5,45` | `both t > 3,0` |
| `C11` H2 TIPP vs CPPI | `tercapai` | `t_dd = -591,09`, `t_vt = -35,32` | `both t < -3,0` |
| `C12` H3 batas $L=3$ | `tercapai` | `var3 = 2034,26 < 2899,03`, `t = -9,64` | `t < -3,0` |
| `C13` Kontrol negatif | `tercapai` | `err = 1,52e-14`, `gaps = 0` | `< 1e-12 & 0` |
| `C14` Paritas *worker* | `tercapai` | `0x92dd6bc629633464` | bit-identik |

---

## 8. Determinisme, Invariansi Worker & Benchmark Kinerja

- **Invariansi *worker* (`C14`)**:
  - Mode penuh (`200k/20k`): `workers = 8` (`27,959 s`) dan `workers = 4` (`42,518 s`) menghasilkan `grid_checksum_fnv1a = 0x92dd6bc629633464` serta `grid_results.csv` **100% bit-identik**.
  - Mode `--small` (`4k/1k`): `workers ∈ {1, 2, 4, 8}` menghasilkan `0x3f62f6036fd8e6f2` identik; benchmark `3×` mencatat `6,124 s`, `6,174 s`, `6,232 s` (median **`6,174 s`**).

---

## 9. Dasar Teori & Formulasi Matematis

Berikut 26 butir landasan teori yang diimplementasikan langsung di modul Rust:

1. **Proses Aset Berisiko (*Jump-Diffusion*)** ([jump.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/jump.rs), `generate_discrete_asset_path`): $\frac{dS_t}{S_{t^-}} = (\mu - \lambda\kappa)\,dt + \sigma\,dW_t + (e^J - 1)\,dN_t$ dengan $J \sim \mathcal{N}(m_J, s_J^2)$.
2. **Kompensator Lompatan $\kappa$** ([jump.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/jump.rs), `jump_kappa`): $\kappa = \mathbb{E}[e^J - 1] = \exp(m_J + \frac{1}{2} s_J^2) - 1$, menjaga $\mathbb{E}[dS_t/S_{t^-}] = \mu\,dt$ untuk semua $\lambda \ge 0$.
3. **Aset Bebas Risiko & Lantai Proteksi CPPI** ([cppi.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/cppi.rs), `eval_cppi_discrete`): $F_t = F_0 e^{rt}$, $F_0 = 85{,}0$, $V_0 = 100{,}0$, bantalan awal $C_0 = 15{,}0$.
4. **Aturan Eksposur CPPI** ([cppi.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/cppi.rs)): $E_t = \min(m C_t, L V_t)$ saat $V_t > F_t$, dan $E_t = 0$ setelah terjadi *gap* ($V_t \le F_t$, absorpsi ke kas).
5. **Dinamika Bantalan Kontinu Tanpa Lompatan (A1)** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs), `a1_cushion_moment`): saat $\lambda = 0, L = \infty$, $C_t$ mengikuti GBM dengan $\mu_C = r + m(\mu - r) - \frac{1}{2}m^2\sigma^2$ dan $\sigma_C = m\sigma$.
6. **Momen ke-$k$ Bantalan A1** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs), `a1_cushion_moment`): $\mathbb{E}[C_T^k] = C_0^k \exp(k(r + m(\mu - r))T + \frac{1}{2}k(k-1)m^2\sigma^2 T)$.
7. **Kuantil & CDF Terminal A1** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs), `a1_vt_quantile`, `a1_prob_vt_below`): $Q_\alpha(V_T) = F_T + C_0\exp(\mu_C T + \sigma_C\sqrt{T}\Phi^{-1}(\alpha))$.
8. **Invariansi Ekspektasi Terhadap $\lambda$ (A2)** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs), `a2_expected_cushion`): karena kompensasi $-\lambda\kappa$, $\mathbb{E}[C_T] = C_0\exp((r + m(\mu - r))T)$ tidak bergantung pada $\lambda$.
9. **Simulasi Kontinu *Event-Driven* Eksak** ([jump.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/jump.rs), `simulate_continuous_exact_cppi`): menggabungkan satu inkremen Brownian total $W_T \sim \mathcal{N}(0, T)$ dengan $N_T \sim \mathrm{Poisson}(\lambda T)$ faktor lompatan $1 + m(e^{J_i} - 1)$ tanpa bias diskretisasi waktu.
10. **Syarat Gap Lompatan Tunggal** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs), `a3_single_jump_gap_prob`): *gap* terjadi pada lompatan $J$ iff $1 + m(e^J - 1) \le 0 \iff J \le \ln(1 - 1/m)$ untuk $m > 1$.
11. **Probabilitas Gap Kontinu Eksak (A3)** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs), `a3_continuous_gap_prob`): dengan *Poisson thinning*, $P(\text{gap sebelum } T) = 1 - \exp(-\lambda T q(m))$ di mana $q(m) = \Phi((\ln(1-1/m)-m_J)/s_J)$.
12. **Faktor Bantalan Diskret i.i.d. (A4)** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs), `a4_discrete_gbm_exact`): $G_k = e^{r\Delta} + m(S_{k+1}/S_k - e^{r\Delta})$.
13. **Momen Eksak Langkah Diskret A4** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs)): $\mathbb{E}[G] = e^{r\Delta} + m(e^{\mu\Delta} - e^{r\Delta})$ dan $\mathbb{E}[G^2] = (1-m)^2 e^{2r\Delta} + 2m(1-m)e^{(r+\mu)\Delta} + m^2 e^{(2\mu+\sigma^2)\Delta}$.
14. **Probabilitas Gap Diskret GBM Eksak** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs)): $p_{\text{step}} = \Phi((\ln(1-1/m) + (r-\mu+\frac{1}{2}\sigma^2)\Delta)/(\sigma\sqrt{\Delta}))$, dan $P(\text{gap dalam } N \text{ langkah}) = 1 - (1 - p_{\text{step}})^N$.
15. **Lantai Ratchet TIPP** ([tipp.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/tipp.rs), `eval_tipp_discrete`): $F_t = \max(F_{t^-} e^{r\Delta}, p V_t)$ dengan $p = 0{,}90$, mengunci sebagian keuntungan saat portofolio naik.
16. **Kalibrasi OBPI Black–Scholes** ([bs.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/bs.rs), `solve_obpi_params`): mencari $K_{\text{unit}}$ melalui biseksi sehingga $q_{\text{obpi}} = F_T / K_{\text{unit}}$ dan $q_{\text{obpi}}(S_0 + P_{\text{BS}}(S_0, K_{\text{unit}}, T)) = V_0$.
17. **Jaminan Payoff Terminal OBPI** ([obpi.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/obpi.rs), `eval_obpi_path`): $V_T^{\text{OBPI}} = q_{\text{obpi}} \max(S_T, K_{\text{unit}}) \ge F_T$ dengan probabilitas *gap* nol secara konstruksi.
18. **Put–Call Parity & Batas Arbitrase (A5)** ([bs.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/bs.rs), `bs_call`, `bs_put`): $C - P = S - K e^{-rT}$ diverifikasi pada 25 titik uji.
19. **Identitas Batas $m=0$ dan $m=1$ (A6)** ([cppi.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/cppi.rs)): $m=0 \implies V_T = V_0 e^{rT}$; $m=1, L=\infty \implies V_T = F_0 e^{rT} + C_0 S_T / S_0$ jalur demi jalur.
20. **Konvergensi Bias Diskret $\Delta \to 0$ (A7)** ([lib.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/lib.rs), `run_discrete_gap_prob_mc`): mengukur $|P_{\text{disc}}(\Delta_k) - P_{\text{cont}}|$ untuk $\Delta_k = 2^{-k}/252$.
21. **Anggaran Risiko Gap Eksak $m^*(\varepsilon)$** ([exact.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/exact.rs), `solve_m_star`): membalik rumus A3 dengan biseksi (`tol = 1e-13`) sehingga $1 - e^{-\lambda T q(m^*)} = \varepsilon$.
22. **Biaya Anggaran Eksak** ([lib.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/lib.rs)): $\Delta \mathbb{E}[V_T] = \mathbb{E}[V_T(m^*)] - \mathbb{E}[V_T(m_{\text{unconstrained}})]$ mengukur pengorbanan imbal hasil akibat pembatasan risiko *gap*.
23. **Selang Kepercayaan Wilson 95%** ([stats.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/stats.rs), `wilson_ci_95`): digunakan untuk proporsi kejadian jarang ($P_{\text{gap}} \le 10^{-4}$).
24. **Uji t Berpasangan CRN & Penjaga Hampa** ([stats.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/stats.rs), `paired_t_test`): membandingkan strategi pada jalur aset identik (*Common Random Numbers*) dengan lantai $\mathrm{SE} \ge 10^{-12}$ dan ambang `hampa` ($|t| > 10^3$ atau $|d| > 50$).
25. **Fungsi Khusus Numerik Mandiri** ([special.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/special.rs)): `erfc_cody` (aproksimasi rasional Cody), `norm_inv` (Acklam + 2 langkah Halley), dan `gauss_legendre_expectation` (128-titik).
26. **RNG & Reduksi Blok Tetap Deterministik** ([rng.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/rng.rs), [mc.rs](../../projects/rust/day014d_cppi_portfolio_insurance/src/mc.rs)): `SplitMix64` $\to$ `Xoshiro256Pp`, *seed* per jalur, dan agregasi blok tetap `BLOCK_SIZE = 1024` agar bit-identik untuk `workers ∈ {1, 2, 4, 8}`.

---

## 10. Risiko, Keterbatasan & Batas Model

1. **Tanpa biaya transaksi & dampak pasar**: *Rebalancing* harian (`252/tahun`) bebas biaya; pada pasar nyata, *bid-ask spread* mempercepat penggerusan bantalan.
2. **Parameter lompatan stasioner**: $\lambda, m_J, s_J$ konstan; sensitivitas menunjukkan salah-spesifikasi $\lambda \to 2\lambda$ menggandakan peluang *gap*.
3. **Likuiditas tak terbatas saat *gap***: simulasi mengasumsikan likuidasi ke kas tepat pada harga pasca-lompatan tanpa *slippage* tambahan.
4. **Suku bunga konstan & datar**: $r = 0{,}04$ deterministik; risiko suku bunga pada nilai sekarang lantai tidak dimodelkan.
5. **OBPI bebas *gap* bergantung pada ketersediaan opsi**: strategi OBPI mengasumsikan *protective put* bebas risiko kredit dan selalu likuid di pasar.

---

## 11. Reproduksibilitas, Glosarium & Daftar Artefak

```bash
cargo clippy --manifest-path projects/rust/day014d_cppi_portfolio_insurance/Cargo.toml --all-targets -- -D warnings
cargo test --release --manifest-path projects/rust/day014d_cppi_portfolio_insurance/Cargo.toml
cargo run --release --manifest-path projects/rust/day014d_cppi_portfolio_insurance/Cargo.toml --bin run -- --check-parity --small
cargo run --release --manifest-path projects/rust/day014d_cppi_portfolio_insurance/Cargo.toml --bin run -- --workers 8 --out-dir outputs/day014d
```

- **CPPI**: *Constant Proportion Portfolio Insurance* ($E_t = \min(m C_t, L V_t)$).
- **TIPP**: *Time-Invariant Portfolio Protection* ($F_t = \max(F_{t^-} e^{r\Delta}, p V_t)$).
- **OBPI**: *Option-Based Portfolio Insurance* (portofolio statis $S_t + P_{\text{BS}}$).
- **Gap Risk**: kejadian nilai portofolio jatuh di bawah lantai proteksi ($V_t \le F_t$).
- **Artefak**: [SPEC.md](../../projects/rust/day014d_cppi_portfolio_insurance/SPEC.md), [README.md](../../projects/rust/day014d_cppi_portfolio_insurance/README.md), [results.json](../../outputs/day014d/results.json), [grid_results.csv](../../outputs/day014d/grid_results.csv), [cppi_gallery.html](../../outputs/day014d/cppi_gallery.html), dan 14 SVG di [outputs/day014d/svgs/](../../outputs/day014d/svgs/).
