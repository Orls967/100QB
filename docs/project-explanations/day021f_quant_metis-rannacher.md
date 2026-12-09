# Penjelasan Proyek Day 021f — Metis (Q03: Osilasi Crank–Nicolson pada Payoff Diskontinu dan Startup Rannacher)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi:** `day021f` (WITA: `2026-12-10`)
- **Nama Proyek:** Metis (`projects/python/day021f_metis_rannacher/`)
- **Jenis & Bahasa:** `quant` skala penuh, Python 3.11.18 (`stdlib` + `numpy`/`scipy`, 0 paket eksternal lain)
- **Kode Konsep:** `Q03` — Osilasi Crank–Nicolson pada payoff diskontinu dan startup Rannacher
- **Ringkasan:** **FAKTA:** Program menyelesaikan PDE Black–Scholes 1D dalam koordinat log-harga memakai solver tridiagonal Thomas buatan sendiri pada `106` sel grid dengan `R = 32` kontrak sintetis (`PCG64`), membandingkan skema `CN_PURE`, `IE_PURE`, `RAN_2`, dan `RAN_4` serta inisialisasi `midpoint` vs `cell_avg` pada `DIG_CALL`, `VAN_CALL`, dan `PLB_SMOOTH`. **HASIL:** Seluruh `14/14` kriteria mencapai status `tercapai` (`0` sebagian, `0` belum tercapai, `0` hampa); pada $\lambda \ge 4$, `RAN_4` mereduksi `tv_excess_gamma` sebesar `99.98%` (`t_stat = 31.74`) sambil mempertahankan konvergensi temporal orde kedua (`1.8774` vs `0.9973` pada `IE_PURE`).

## 2. Masalah dan Tujuan

**Pertanyaan tunggal:** *Mengapa skema Crank–Nicolson murni menghasilkan osilasi tak teredam pada harga dan Greeks (Delta, Gamma) untuk opsi ber-payoff diskontinu di rasio mesh besar, dan apakah startup Rannacher (2 atau 4 setengah-langkah Implicit Euler) meredam osilasi tersebut sambil mempertahankan konvergensi orde kedua?*

**BATAS MODEL & ASUMSI:**
1. Seluruh data bersifat sintetis (`data_source: "synthetic"`, `seed = 2026121041`); parameter kontrak (`K=100, r in [0.02, 0.06], sigma in [0.18, 0.30], T in [0.25, 1.0]`) dibangkitkan via `PCG64`, bukan kalibrasi pasar.
2. Domain log-harga dipotong pada $[-X_{\max}, X_{\max}]$ dengan $X_{\max} = \max(5\sigma\sqrt{T}, 3.5)$ dan kondisi batas Dirichlet analitik.
3. Thread BLAS/OpenMP dikunci ke `1` (`OMP_NUM_THREADS=1`, `OPENBLAS_NUM_THREADS=1`, `MKL_NUM_THREADS=1`) sebelum mengimpor `numpy`/`scipy`.

## 3. Apa yang Dikerjakan Proyek

Program membangun peta osilasi Greeks (`Delta`, `Gamma`) di bidang rasio mesh difusi $\lambda \in [0.5, 16]$ terhadap skema waktu dan inisialisasi payoff, memverifikasi konvergensi temporal orde-2 `RAN_4` vs orde-1 `IE_PURE` pada grid ruang halus ($N_x = 2000$), memvalidasi harga dan `Delta` `DIG_CALL` terhadap pembanding independen Monte Carlo + Likelihood Ratio Method (`MC+LRM`, $N_{\text{MC}} = 200{,}000$), serta menguji kontrol negatif plasebo `PLB_SMOOTH` ($C^\infty$).

## 4. Uraian Kode

- `projects/python/day021f_metis_rannacher/metis/rng.py`: `derive_seed` (SHA-256) dan `make_rng` (`numpy.random.Generator(PCG64(...))`).
- `projects/python/day021f_metis_rannacher/metis/analytic.py`: `digital_call_bs`, `vanilla_call_bs`, dan `placebo_smooth` (harga, `Delta`, dan `Gamma` tertutup).
- `projects/python/day021f_metis_rannacher/metis/pde.py`: `thomas_factor`, `thomas_solve_factored`, `thomas_solve` (solver tridiagonal Thomas buatan sendiri), `_initial_payoff` (`midpoint` dan `cell_avg`), dan `solve_pde` untuk `CN_PURE`, `IE_PURE`, `RAN_2`, `RAN_4`.
- `projects/python/day021f_metis_rannacher/metis/mc_lrm.py`: `mc_lrm_digital_call` menggunakan variat antitetik dan fungsi skor LRM.
- `projects/python/day021f_metis_rannacher/metis/metrics.py`: `compute_oscillation_metrics` (`tv_excess_gamma`, `norm_tv_excess_gamma`, `sign_flips_excess`) dan `ols_log_slope`.
- `projects/python/day021f_metis_rannacher/metis/eval.py`: `check_vacuous` (`QNT-14`), `evaluate_criterion` (`QNT-11`), dan `summarize_criteria` (`QNT-12`).
- `projects/python/day021f_metis_rannacher/metis/grid.py` & `run.py`: `generate_ensemble`, `build_tasks`, `run_pipeline` (`ProcessPoolExecutor` deterministik), `--check-parity`.
- `projects/python/day021f_metis_rannacher/metis/io_out.py`: `compute_grid_checksum` (FNV-1a 64-bit), `count_logic_lines`, `count_theory_items`, `write_outputs`.
- `projects/python/day021f_metis_rannacher/tests/test_selftest.py`: tepat satu `def test_selftest()` menguji determinisme `PCG64`, solver Thomas, MC+LRM, redaman `RAN_4`, `PLB_SMOOTH`, detektor `hampa`, dan paritas worker `1` vs `4`.

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["SPEC.md terkunci"] --> E["generate_ensemble (R=32, PCG64)"]
  E --> T["build_tasks (106 sel)"]
  T --> W["4 Worker ProcessPoolExecutor (BLAS=1)"]
  W --> P["solve_pde (Thomas) + metrics"]
  P --> V["eval.evaluate_criterion + check_vacuous"]
  V --> O["results.json + grid.csv.gz"]
```

Setiap sel dievaluasi pada `R = 32` kontrak sintetis independen (dengan pergeseran sub-sel posisi strike $\delta x$) sehingga setiap perbandingan hipotesis menghasilkan varians stokastik nyata (`SE >= 1e-12`) dan uji-t berpasangan terkoreksi Bonferroni ($m = 5$, $z_{\text{crit}} = 2.575829$).

## 6. Output yang Ditargetkan

1. `outputs/day021f/results.json` lengkap sesuai skema `QNT-09` dan `QNT-17` (`<= 200 KB`).
2. `outputs/day021f/grid.csv.gz` terkompresi `gzip` level 9 (`<= 1 MiB`).
3. Seluruh `14` kriteria (`K01`–`K14`) dievaluasi oleh fungsi tunggal `evaluate_criterion` dari nilai terukur vs ambang `SPEC.md`.

## 7. Status Pencapaian

| Kriteria | Status | Nilai Terukur vs Ambang | Bukti |
|---|---|---|---|
| K01 Harga `DIG_CALL` `RAN_4` vs tertutup | `tercapai` | `3.604e-5 <= 5e-4` | `anchors.k01_dig_price_err` |
| K02 Relatif `Delta` & `Gamma` `DIG_CALL` | `tercapai` | `delta=1.38e-3`, `gamma=1.83e-3 <= 5e-3` | `anchors.k02_*` |
| K03 Harga `VAN_CALL` `RAN_4` vs BS | `tercapai` | `8.253e-4 <= 5e-3` | `anchors.k03_van_price_err` |
| K04 Pembanding independen MC+LRM | `tercapai` | `1.015e-3 <= 2e-3` (`max_z=1.904`) | `anchors.k04_lrm` |
| K05 Stabilitas & batas nilai `DIG_CALL` | `tercapai` | `1.190e-6 <= 1e-4` | `anchors.k05_stability_violation` |
| K06 H1: Redaman `CN_PURE` vs `RAN_4` | `tercapai` | `0.9998 >= 0.90` (`t=31.74`) | `hypotheses.H1_*` |
| K07 H2: Konvergensi `RAN_4` vs `IE_PURE` | `tercapai` | `ran4=1.8774`, `ie=0.9973` | `hypotheses.H2_*` |
| K08 H3: Efek rasio mesh $\lambda$ | `tercapai` | `t=45.35 >= 2.5758` | `hypotheses.H3_lambda_effect_t_stat` |
| K09 H4: `DIG_CALL` vs `VAN_CALL` | `tercapai` | `t=22.17 >= 2.5758` | `hypotheses.H4_dig_vs_van_t_stat` |
| K10 H5: Plasebo halus `PLB_SMOOTH` | `tercapai` | `1.030e-7 <= 1e-3` | `hypotheses.H5_placebo_smooth_max_tv` |
| K11 Peta `RAN_2` vs `RAN_4` & `cell_avg` | `tercapai` | `ran2=2.92e-3`, `ran4=1.47e-4` | `criteria[10]` |
| K12 Detektor `hampa` (`QNT-14`) | `tercapai` | `1 == 1` | `tests/test_selftest.py` |
| K13 Paritas multi-worker `1/2/4/8` | `tercapai` | `checksum=0x9efa1c0c5650ba20` | `run.py --check-parity` |
| K14 Kelengkapan skema & standar | `tercapai` | `1 == 1` | `check_project_standard.py` |

## 8. Catatan Evaluasi dan Hal yang Belum Tercapai

**FAKTA:** Tidak ada kriteria yang gagal atau hampa (`14/14 tercapai`, `0` sebagian, `0` belum tercapai, `0` hampa). Seluruh angka di atas berasal langsung dari `outputs/day021f/results.json` dan `outputs/day021f/grid.csv.gz`.

## 9. Landasan Teori (15 Poin Unik)

1. **PDE Black–Scholes dalam Koordinat Log-Harga:** Substitusi $x = \ln(S/K)$ dan $\tau = T-t$ mengubah koefisien variabel $S, S^2$ menjadi koefisien konstan $\frac{1}{2}\sigma^2 V_{xx} + (r - \frac{1}{2}\sigma^2)V_x - rV = V_\tau$ pada `solve_pde`.
2. **Diskretisasi Ruang Beda Hingga Sentral Orde-2:** Turunan $V_x$ dan $V_{xx}$ diaproksimasi dengan beda sentral orde-2 menghasilkan matriks tridiagonal dengan operator $(a, b, c)$ konstan per langkah waktu.
3. **Algoritma Thomas (TDMA) Terfaktorisasi:** Faktorisasi $LU$ tridiagonal `thomas_factor` dilakukan sekali per $(\theta, \Delta\tau)$ sehingga tiap langkah waktu `thomas_solve_factored` berjalan dalam $O(N_x)$.
4. **Rasio Mesh Difusi ($\lambda$) & Analisis Stabilitas von Neumann:** Parameter tak berdimensi $\lambda = \frac{\sigma^2 \Delta\tau}{2\Delta x^2}$ menentukan faktor amplifikasi mode Nyquist ($\xi = \pi$) untuk Crank–Nicolson, $g_{\text{CN}}(\lambda) = \frac{1 - 2\lambda}{1 + 2\lambda}$.
5. **Ketidakstabilan L-Stability pada Crank–Nicolson Murni:** Karena $\lim_{\lambda\to\infty} g_{\text{CN}}(\lambda) = -1$ (hanya *A-stable*, bukan *L-stable*), komponen frekuensi tinggi dari payoff diskontinu memantul bolak-balik tanpa teredam saat $\lambda \ge 4$ (`tv_excess_gamma` naik dari `1.64e-5` di $\lambda=0.5$ ke `0.9328` di $\lambda=16$).
6. **Sifat L-Stability Implicit Euler ($\theta = 1$):** Faktor amplifikasi Implicit Euler $g_{\text{IE}}(\lambda) = \frac{1}{1 + 4\lambda} \to 0$ saat $\lambda \to \infty$, sehingga meredam mode Nyquist secara eksponensial meski berorde-1.
7. **Startup Rannacher (`RAN_2` dan `RAN_4`):** Mengganti 1 atau 2 langkah pertama Crank–Nicolson dengan 2 atau 4 setengah-langkah Implicit Euler ($\Delta\tau/2$) pada `solve_pde` membuang mode frekuensi tinggi sebelum beralih ke skema orde-2 CN, mereduksi `tv_excess_gamma` sebesar `99.98%`.
8. **Payoff Diskontinu Orde-0 (`DIG_CALL`) vs Kink Orde-1 (`VAN_CALL`):** Fungsi langkah $\mathbf{1}_{S>K}$ memiliki koefisien Fourier yang meluruh lambat $O(1/k)$ dibanding $O(1/k^2)$ pada $\max(S-K,0)$, menjelaskan mengapa osilasi Gamma ternormalisasi `DIG_CALL` jauh melampaui `VAN_CALL` (`t_stat = 22.17`).
9. **Inisialisasi Cell-Averaging vs Midpoint:** Mengintegralkan payoff pada sel $[x_i-\Delta x/2, x_i+\Delta x/2]$ di `_initial_payoff` menghilangkan sensitivitas posisi sub-sel $\delta x$ dan mengurangi osilasi lebih lanjut (`1.34e-4` vs `1.47e-4` pada $\lambda=16$).
10. **Transformasi Aturan Rantai Greeks:** Dari solusi $V(x)$, turunan terhadap $S$ dihitung via $\Delta = \frac{1}{S}V_x$ dan $\Gamma = \frac{1}{S^2}(V_{xx} - V_x)$ sehingga galat osilasi pada $V_{xx}$ langsung tampak pada $\Gamma$.
11. **Metrik Total Variation Berlebih (`tv_excess_gamma`):** Mengukur $\max(0, \text{TV}(\Gamma_{\text{num}}) - \text{TV}(\Gamma_{\text{eksak}}))$ pada pita $[-2\sigma\sqrt{T}, +2\sigma\sqrt{T}]$ di `compute_oscillation_metrics` memisahkan osilasi numerik palsu dari kelengkungan analitik sejati.
12. **Likelihood Ratio Method (LRM) untuk Delta Digital:** Karena $\mathbf{1}_{S_T > K}$ tidak terdiferensiasi secara pathwise, `mc_lrm_digital_call` mendiferensiasikan densitas lognormal via fungsi skor $\frac{Z}{S_0\sigma\sqrt{T}}$ sebagai jangkar MC independen.
13. **Kontrol Negatif Plasebo Halus ($C^\infty$):** `placebo_smooth` memulai PDE dari profil digital pada $\tau_0 = 0.25$ yang tak terhingga kali terdiferensiasi; karena tidak ada mode Nyquist awal, `CN_PURE` tidak memicu osilasi palsu (`max tv_excess_gamma = 1.03e-7`).
14. **PRNG `PCG64` Terisolasi & Pinning Thread BLAS (`PY-05`, `PY-06`):** Penetapan `OMP_NUM_THREADS=1` dan `OPENBLAS_NUM_THREADS=1` sebelum impor `numpy` serta penggunaan `PCG64` per kontrak menjamin checksum FNV-1a bit-identik across worker `1/2/4/8`.
15. **Koreksi Multiplisitas Bonferroni & Deteksi `hampa` (`QNT-04`, `QNT-14`):** Keluarga $m=5$ hipotesis memakai $z_{\text{crit}} = 2.575829$ ($\alpha_{\text{adj}} = 0.01$), sedangkan `check_vacuous` menjaga klaim stokastik dari degenerasi varians.

## 10. Kesimpulan, Deviasi, dan Batasan

- **Kesimpulan:** Skema Crank–Nicolson murni memicu osilasi Gamma hebat pada payoff diskontinu saat $\lambda \ge 4$ karena faktor amplifikasi Nyquist mendekati $-1$; startup Rannacher 4-langkah (`RAN_4`) mereduksi osilasi tersebut hingga `99.98%` dan memulihkan konvergensi temporal orde kedua (`1.8774`).
- **Deviasi yang dicatat:**
  1. Pencarian keunikan (`git grep -ilE "rannacher|crank-nicolson|crank_nicolson|digital.*oscillat" -- docs projects`) menunjukkan proyek PDE sebelumnya (`day002k`, `day005a`, `day005d`, `day006d`, `day014f`) hanya memakai CN/ADI sebagai alat numerik tanpa mengkaji osilasi payoff diskontinu atau startup Rannacher.
  2. Penamaan dokumen penjelasan mengikuti `UMM-05` & `check_docs.py` (`day021f_quant_metis-rannacher.md`), alih-alih `day021f_metis_rannacher.md` pada teks prompt.
  3. Pembaruan ringkasan buku arsip dilakukan pada `site/content/summaries.json` + `scripts/build_book_data.py --check` (menggantikan `docs/RINGKASAN_BUKU.md` yang tidak ada di repo), dan pemeriksaan standar dijalankan dengan `--kind quant --lang python projects/python/day021f_metis_rannacher`.
  4. Pada studi konvergensi temporal (`temp_conv`), $N_x$ dikunci ke `2000` dengan $N_\tau \in \{8, 16, 32, 64\}$ setelah pilot pada `Nx=1200` menunjukkan lantai galat spasial $O(\Delta x^2)$ menutupi laju temporal pada $N_\tau \ge 64$.

## 11. Referensi dan Jejak Bukti

- Rannacher, R. (1984). *Finite element solution of diffusion problems with irregular data*. Numerische Mathematik, 43, 309–327.
- Giles, M. B., & Carter, R. (2006). *Convergence analysis of Crank–Nicolson and Rannacher time-marching*. Journal of Computational Finance, 9(4), 89–112.
- Pooley, D. M., Vetzal, K. R., & Forsyth, P. A. (2003). *Convergence remedies for non-smooth payoffs in option pricing*. Journal of Computational Finance, 6(4), 25–40.
- Artefak lokal: `projects/python/day021f_metis_rannacher/SPEC.md` (`sha256: 623c4c2ac7273991a5db386441148a6d412c0fca6f90dec7d57c01e2da7f3e1c`), `outputs/day021f/results.json`, `outputs/day021f/grid.csv.gz`.
