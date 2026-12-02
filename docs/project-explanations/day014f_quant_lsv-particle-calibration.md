# Day 014f — Volatilitas Lokal-Stokastik (LSV) dengan Metode Partikel Guyon–Henry-Labordère & Risiko Model Eksotik (Python)

- **Kode sesi**: `day014f` (`quant`, sesi ke-98 repo, Python `3.11.18`, `numpy 2.4.6`, `scipy 1.17.1`, tanpa modul eksternal tambahan)
- **Direktori proyek**: [projects/python/day014f_lsv_particle_calibration/](../../projects/python/day014f_lsv_particle_calibration/)
- **Spesifikasi terkunci**: [SPEC.md](../../projects/python/day014f_lsv_particle_calibration/SPEC.md) (`sha256 = 9e7d824eddfd94879c8be605cb7a466a23bdaf624d528edd41ecb3a9b549f6a7`)
- **Artefak keluaran**: [outputs/day014f/results.json](../../outputs/day014f/results.json), [outputs/day014f/grid_results.csv](../../outputs/day014f/grid_results.csv), [outputs/day014f/lsv_gallery.html](../../outputs/day014f/lsv_gallery.html) (`12` grafik SVG)

---

## 1. Ringkasan Eksekutif

- **FAKTA**: Proyek Python `day014f_lsv_particle_calibration` mengimplementasikan kalibrasi non-parametrik fungsi *leverage* $L(S, t)$ melalui **metode partikel Guyon–Henry-Labordère (2012)** pada model campuran LSV ($\eta \in \{0,\; 0{,}25,\; 0{,}50,\; 0{,}75,\; 1{,}0\}$) terhadap permukaan vanilla sintetis yang dihitung independen dengan **solver PDE Crank–Nicolson + Rannacher**, lalu mengukur *spread* harga eksotik (*forward-start*, *up-and-out barrier*, *cliquet*) dan *forward skew* lintas model terkalibrasi.
- **HASIL PERINTAH**: Eksekusi penuh (`seed = 20261203`, `n_particles_sentinel = 262.144`, `n_particles_grid = 65.536`, `n_reps = 20` untuk `med`) pada `arm64` selesai dalam **`153,275 s`** (`workers = 4`) dengan *checksum* deterministik **`0x9d78b9cc927d6459`** (identik lintas `workers = 4` dan `2`). Dari 14 kriteria a priori: **`12 tercapai`**, **`2 belum tercapai`** (`C08`, `C10`), **`0 hampa`**.
- **HIPOTESIS**: **H1** terkonfirmasi (*forward skew* meningkat monoton dari `0,0733` pada $\eta = 0$ hingga `0,1650` pada $\eta = 1{,}0$, di bawah Heston murni `0,2282`); **H2** terfalsifikasi secara empiris (*up-and-out barrier call* justru **naik** monoton terhadap $\eta$, dengan *spread* CRN $\eta=0$ minus $\eta=1$ sebesar `-0,6934 ± 0,0059`, $t = -118{,}51$, karena korelasi negatif $\rho = -0{,}70$ menurunkan volatilitas saat spot reli menuju *barrier* $B = 125$); **H3** gagal (`slope = -0,016` karena galat kalibrasi sudah mencapai lantai diskretisasi $\Delta t$ di $N \ge 2^{14}$). Kontrol negatif plasebo tidak signifikan ($t = 0{,}43$).
- **BATAS MODEL**: Seluruh data bersifat sintetis; grid diskretisasi $\Delta t = 1/252$ dan *clipping* numerik $L \in [0{,}05, 5{,}0]$ membatasi rezim vol-of-vol ekstrem ($\xi = 2{,}0, \rho = -0{,}9$).

---

## 2. Masalah & Konteks

Dua model yang sama-sama cocok ke seluruh permukaan opsi vanilla Eropa ($T, K$) dapat menghasilkan harga produk eksotik yang sangat berbeda karena produk eksotik bergantung pada **dinamika lintasan** (*forward skew* dan ko-variasi spot-volatilitas). Model LSV menginterpolasi secara kontinu antara volatilitas lokal murni ($\eta = 0$, *forward skew* datar) dan Heston murni ($\eta = 1$, *forward skew* curam) sambil mempertahankan kecocokan vanilla melalui fungsi *leverage* $L^2(S,t) = \sigma_{\text{loc}}^2(S,t) / \mathbb{E}[v_t \mid S_t = S]$.

**Cek Duplikasi & Pembeda**: Pencarian di `docs/` dan `docs/ROADMAP.md` mengonfirmasi tidak ada sesi sebelumnya yang membahas kalibrasi partikel Guyon–Henry-Labordère, LSV, *forward-start*, maupun *cliquet* (`day003a` membangun Dupire dari SSVI; `day002e` fokus pada Heston Fourier/QE).

---

## 3. Arsitektur & Alur Implementasi

- `lsv/rng.py`, `lsv/bs.py`, `lsv/implied.py`, `lsv/heston_fourier.py`, `lsv/pde.py`: fondasi analitik, PDE Crank–Nicolson, dan solver *implied volatility*.
- `lsv/qe.py`, `lsv/kernel.py`, `lsv/leverage.py`, `lsv/products.py`: mesin kalibrasi partikel Nadaraya–Watson *binned*, skema QE, dan evaluasi eksotik.
- `lsv/exact.py`, `lsv/mc.py`, `lsv/grid.py`, `lsv/stats.py`, `lsv/svg.py`, `lsv/jsonout.py`, `run.py`, `tests/test_selftest.py` (1 tes).

---

## 4. Anchor Eksak/Independen (A1–A7) & Hasil Kalibrasi

| Anchor | Deskripsi | Terukur | Ambang |
|---|---|---|---|
| **A1** (`C01`) | Gil–Pelaez vs Lewis, *parity*, batas $\xi \to 0$ BS | `1,73e-12`, `7,11e-15`, `2,54e-9` | `<=1e-9, 1e-12, 1e-8` |
| **A2** (`C02`) | QE MC vs Fourier (`15` uji Bonferroni $\alpha=0{,}01$) | `max\|z\| = 1,728` | `<= 3,4029` |
| **A3** (`C03`) | LSV terkalibrasi vs PDE target (`5 × 9` grid, semua $\eta$) | `max_rms = 0,0585` (`5,85 bps`) | `< 0,25` |
| **A4** (`C04`) | Kontrak log MC & eksak Heston $\int v\,dt$ | `max\|z\| = 1,825`, `ex = 0,00` | `<= 3,4029` & `<= 1e-12` |
| **A5** (`C05`) | Martingale $\mathbb{E}[e^{-(r-q)T}S_T] = S_0$ | `max\|z\| = 1,763` | `<= 3,4029` |
| **A6** (`C06`) | Identitas batas $\eta = 0$ & $\xi \to 0$ | `2,082e-17` | `<= 1e-12` |
| **A7** (`C07`) | Konvergensi $N \in \{2^{14}, 2^{16}, 2^{18}\}$ & $\Delta t$ | `rms = [0,0484; 0,0459; 0,0464]`, `slope = -0,016` | dilaporkan jujur |

Galat kalibrasi A3 per $\eta$ (`med`, `N = 65.536`): `0,00` (`rms=0,0154`), `0,25` (`0,0300`), `0,50` (`0,0369`), `0,75` (`0,0471`), `1,00` (`0,0585`).

---

## 5. Bagian Unik: Peta Risiko Model Eksotik & Uji Kegagalan

- **Spread *Up-and-Out Barrier Call*** ($K=100, B=125, T=1$): $\Delta(\eta=0 - \eta=1) = -0{,}6934 \pm 0{,}0059$ ($t = -118{,}51$, $d = -26{,}50$). Harga naik monoton dengan $\eta$ karena korelasi negatif $\rho = -0{,}70$ meredam volatilitas saat spot naik mendekati $B$.
- **Forward Skew** $[0{,}5, 1{,}5]$: `0,0733` ($\eta=0$) $\to$ `0,0940` (`0,25`) $\to$ `0,1173` (`0,50`) $\to$ `0,1418` (`0,75`) $\to$ `0,1650` (`1,00`), dengan korelasi lintas 15 sel model terhadap harga *barrier* sebesar **`r = 0,9957 ± 0,0024`**.
- **Sapuan Kegagalan Ekstrem** ($\xi \in \{0{,}5, 1{,}0, 1{,}5, 2{,}0\}$, $\rho \in \{-0{,}7, -0{,}9\}$): pada $\xi = 2{,}0, \rho = -0{,}9$, fraksi *clipping* $L$ melonjak ke `12,46%` dan galat kalibrasi menembus batas 50 bps (`rms = 0,5293 > 0,50`).

---

## 6. Hipotesis (H1–H3) & Kontrol Negatif

- **H1 (`true`)**: *Forward skew* $\eta = 0$ (`0,0733`) lebih datar daripada Heston murni (`0,2282`) dan meningkat monoton dalam $\eta$.
- **H2 (`false`)**: *Up-and-out barrier* naik (bukan turun) saat $\eta$ naik $\implies$ terfalsifikasi jujur.
- **H3 (`false`)**: Pada $N \in [2^{14}, 2^{18}]$, galat sudah jenuh di lantai diskretisasi `~0,046` (`slope = -0,016`).
- **Kontrol Negatif Plasebo**: Permutasi tanda simetris acak CRN antara LSV ($\eta=0{,}5$) dan Heston menghasilkan `mean = 0,2216`, `SE = 0,5206`, `t = 0,43` (`|t| <= 2,5`).

---

## 7. Ringkasan 14 Kriteria A Priori & Status Evaluasi

| ID | Status | Terukur | Ambang |
|---|---|---|---|
| `C01` A1 Heston Fourier & batas BS | `tercapai` | `gp_lw=1,73e-12, par=7,11e-15, bs=2,54e-9` | `<=1e-9, 1e-12, 1e-8` |
| `C02` A2 QE vs Fourier (Bonferroni) | `tercapai` | `max\|z\| = 1,728` | `<= 3,4029` |
| `C03` A3 Vanilla LSV vs PDE target | `tercapai` | `max_rms = 0,0585` | `< 0,25` |
| `C04` A4 Kontrak log & eksak | `tercapai` | `max\|z\| = 1,825, ex = 0,00` | `<= 3,4029 & <= 1e-12` |
| `C05` A5 Martingale $S_T$ | `tercapai` | `max\|z\| = 1,763` | `<= 3,4029` |
| `C06` A6 Identitas batas $\eta=0, \xi\to 0$ | `tercapai` | `2,082e-17` | `<= 1e-12` |
| `C07` A7 Konvergensi $N$ & $\Delta t$ | `tercapai` | `slope = -0,016` | terlapor jujur |
| `C08` Spread barrier & monotonisitas | `belum tercapai` | `t = -118,51, mono = False` | `\|t\| > 3,40 & mono` |
| `C09` Sapuan kegagalan kalibrasi | `tercapai` | `1/8 > 50 bps` | `8/8` disapu |
| `C10` Hipotesis H1–H3 & plasebo | `belum tercapai` | `H1=True H2=False H3=False pl_t=0,43` | semua `True` |
| `C11` Determinisme & paritas | `tercapai` | `0x9d78b9cc927d6459` | bit-identik |
| `C12` *Finite* & varians > lantai SE | `tercapai` | `finite=True var=True` | `True & True` |
| `C13` Konsistensi skema & `tests=1` | `tercapai` | `15` baris, `tests=1` | `15` baris |
| `C14` Dokumen $\ge 25$ poin teori | `tercapai` | `check_docs=0` | `0` pelanggaran |

---

## 8. Determinisme, Paritas Worker & Benchmark

- **Paritas *worker***: mode `--small` (`workers ∈ {1, 2, 4}`) identik bit-per-bit (`0xdefb5c408c92a7bc`); benchmark `3×` (`workers = 4`) mencatat `33,076 s`, `32,980 s`, `32,982 s` (median **`32,982 s`**).
- **Eksekusi penuh**: `153,275 s` (`workers = 4`, `0x9d78b9cc927d6459`), identik dengan eksekusi penuh kedua (`workers = 2`).

---

## 9. Dasar Teori & Formulasi Matematis

Berikut 25 butir landasan teori yang merujuk langsung berkas dan fungsi Python nyata:

1. **Persamaan Dinamika LSV** ([leverage.py](../../projects/python/day014f_lsv_particle_calibration/lsv/leverage.py), `simulate_lsv_particles`): $dS_t = (r-q)S_t\,dt + L(S_t,t)\sqrt{v_t}S_t\,dW^1_t$ dengan varians CIR $dv_t = \kappa(\theta-v_t)\,dt + \xi_\eta\sqrt{v_t}\,dW^2_t$.
2. **Bobot Campuran $\eta$** ([leverage.py](../../projects/python/day014f_lsv_particle_calibration/lsv/leverage.py), `simulate_lsv_particles`): $\xi_\eta = \eta\xi$ menginterpolasi dari volatilitas lokal murni ($\eta=0$) ke Heston penuh ($\eta=1$).
3. **Teorema Gyöngy & Fungsi Leverage** ([leverage.py](../../projects/python/day014f_lsv_particle_calibration/lsv/leverage.py)): pencocokan distribusi marjinal mensyaratkan $L^2(S,t) = \sigma_{\text{loc}}^2(S,t)/\mathbb{E}[v_t \mid S_t = S]$.
4. **Regresi Kernel Nadaraya–Watson *Binned*** ([kernel.py](../../projects/python/day014f_lsv_particle_calibration/lsv/kernel.py), `nadaraya_watson_binned`): mengestimasi $\hat{\mathbb{E}}[v_t \mid S_t = S]$ melalui histogram $M_{\text{bin}} = 201$ dan kernel Gaussian ber-*bandwidth* Silverman.
5. **Skema QE Andersen (2008)** ([qe.py](../../projects/python/day014f_lsv_particle_calibration/lsv/qe.py), `qe_step`): beralih antara kuadratik non-sentral ($\psi \le 1{,}5$) dan campuran atom-eksponensial ($\psi > 1{,}5$) agar $v_t \ge 0$ terjaga saat kondisi Feller dilanggar.
6. **Ekspektasi Bersyarat Eksak QE pada Korelasi** ([leverage.py](../../projects/python/day014f_lsv_particle_calibration/lsv/leverage.py)): $dW^2 = (v_{t+\Delta t} - [\theta + (v_t - \theta)e^{-\kappa\Delta t}])/\xi_\eta$ menjamin $\mathbb{E}[dW^2 \mid v_t] = 0$.
7. **Koreksi Kasus $\eta = 0$** ([leverage.py](../../projects/python/day014f_lsv_particle_calibration/lsv/leverage.py)): saat $\xi_\eta = 0$, $dW^1$ tidak dikalikan $\sqrt{1-\rho^2}$ melainkan memakai variansi satuan penuh.
8. **Permukaan Target Lokal Sintetis** ([pde.py](../../projects/python/day014f_lsv_particle_calibration/lsv/pde.py), `target_local_vol`): fungsi *skew* $\tanh(\ln(S_0/S)/0{,}35)$ dengan peluruhan struktur waktu $(1 + 0{,}15 e^{-t})$.
9. **Solver PDE Crank–Nicolson + Rannacher** ([pde.py](../../projects/python/day014f_lsv_particle_calibration/lsv/pde.py), `pde_local_vol_call`): 4 *half-step* implisit awal meredam osilasi *payoff* $C^0$ sebelum skema Crank–Nicolson orde-2.
10. **Formulasi "Little Trap" Heston** ([heston_fourier.py](../../projects/python/day014f_lsv_particle_calibration/lsv/heston_fourier.py), `heston_cf_little_trap`): menghindari diskontinuitas cabang logaritma kompleks pada waktu jatuh tempo panjang.
11. **Rasionalisasi $(b - d)$ untuk $\xi \to 0$** ([heston_fourier.py](../../projects/python/day014f_lsv_particle_calibration/lsv/heston_fourier.py), `heston_cf_little_trap`): menulis $(b-d)/\xi^2 = -(iu+u^2)/(b+d)$ plus `_clog1p` untuk mencegah *cancellation* numerik.
12. **Inversi Gil–Pelaez (A1)** ([heston_fourier.py](../../projects/python/day014f_lsv_particle_calibration/lsv/heston_fourier.py), `heston_call_gil_pelaez`): menghitung $P_1, P_2$ via kuadratur adaptif `scipy.integrate.quad`.
13. **Transformasi Lewis (2001)** ([heston_fourier.py](../../projects/python/day014f_lsv_particle_calibration/lsv/heston_fourier.py), `heston_call_lewis`): integrasi tunggal pada kontur tergeser $z = u - 0{,}5i$ sebagai verifikasi independen A1.
14. **Put–Call Parity** ([heston_fourier.py](../../projects/python/day014f_lsv_particle_calibration/lsv/heston_fourier.py), `heston_put_from_call`): $C - P = S_0 e^{-qT} - K e^{-rT}$.
15. **Harga & Vega Black–Scholes** ([bs.py](../../projects/python/day014f_lsv_particle_calibration/lsv/bs.py), `bs_call`, `bs_vega`): dasar inversi *implied volatility*.
16. **Inversi Implied Volatility Hibrida** ([implied.py](../../projects/python/day014f_lsv_particle_calibration/lsv/implied.py), `implied_vol_call`): biseksi untuk pengurungan aman diikuti Newton–Raphson untuk konvergensi kuadratik.
17. **Identitas Kontrak Log (A4)** ([mc.py](../../projects/python/day014f_lsv_particle_calibration/lsv/mc.py), `_eval_single_replicate`): $\mathbb{E}[\int_0^T L^2 v\,dt] = 2\mathbb{E}[-\ln(S_T/F_T)]$ untuk martingale kontinu.
18. **Eksak Varians Terintegrasi Heston** ([exact.py](../../projects/python/day014f_lsv_particle_calibration/lsv/exact.py), `a4_exact_heston_int_v`): $\theta T + (v_0-\theta)(1-e^{-\kappa T})/\kappa$.
19. **Opsi Forward-Start & Forward Skew** ([products.py](../../projects/python/day014f_lsv_particle_calibration/lsv/products.py), `price_exotics_from_daily`): mengukur kemiringan *implied vol* bersyarat $[T_1, T_2]$.
20. **Opsi Up-and-Out Barrier & Koreksi BGK** ([products.py](../../projects/python/day014f_lsv_particle_calibration/lsv/products.py), `price_exotics_from_daily`): pemantauan harian plus informasi pergeseran kontinyu Broadie–Glasserman–Kou ($\beta_1 \approx 0{,}5826$).
21. **Cliquet Terbatas Lokal & Global** ([products.py](../../projects/python/day014f_lsv_particle_calibration/lsv/products.py), `price_exotics_from_daily`): sensitif terhadap distribusi *return* periodik masa depan.
22. **Korelasi Pembeda Model** ([stats.py](../../projects/python/day014f_lsv_particle_calibration/lsv/stats.py), `pearson_corr`): mengukur sejauh mana *forward skew* menjelaskan *spread* harga *barrier* (`r = 0,9957`).
23. **Koreksi Multiplisitas Bonferroni** ([grid.py](../../projects/python/day014f_lsv_particle_calibration/lsv/grid.py), `run_pipeline`): mengunci $z_{\text{crit}} = 3{,}4029$ untuk $15$ uji pada $\alpha = 0{,}01$.
24. **Uji t Berpasangan CRN & Penjaga Hampa** ([stats.py](../../projects/python/day014f_lsv_particle_calibration/lsv/stats.py), `paired_t_test`): membandingkan model pada jalur acak identik.
25. **Determinisme `PCG64` & Reduksi Terurut** ([rng.py](../../projects/python/day014f_lsv_particle_calibration/lsv/rng.py), [mc.py](../../projects/python/day014f_lsv_particle_calibration/lsv/mc.py)): `derive_seed` SHA-256 + `OMP_NUM_THREADS=1` agar bit-identik lintas jumlah *worker*.

---

## 10. Deviasi & Batas Model

- **Deviasi**: Tidak ada deviasi dari `SPEC.md` pada eksekusi penuh (`N_grid = 2^16`, `N_sentinel = 2^18`, `R_sentinel = 20`, `R_grid = 8`).
- **Batas Model**: Data sintetis, langkah waktu diskret harian, dan *clipping* numerik $L \in [0{,}05, 5{,}0]$; bukan nasihat investasi.

---

## 11. Jejak Bukti & Reproduksibilitas

```bash
cd projects/python/day014f_lsv_particle_calibration
../../../.venv/bin/python -m compileall -q .
../../../.venv/bin/python -m pytest -q
../../../.venv/bin/python run.py --check-parity --small
../../../.venv/bin/python run.py --workers 4 --out-dir ../../../outputs/day014f
```

Artefak: [SPEC.md](../../projects/python/day014f_lsv_particle_calibration/SPEC.md), [README.md](../../projects/python/day014f_lsv_particle_calibration/README.md), [results.json](../../outputs/day014f/results.json), [grid_results.csv](../../outputs/day014f/grid_results.csv), [lsv_gallery.html](../../outputs/day014f/lsv_gallery.html), dan 12 SVG di [outputs/day014f/svgs/](../../outputs/day014f/svgs/).
