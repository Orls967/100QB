# SPEC — Day 021f: Metis (Q03: Osilasi Crank–Nicolson pada Payoff Diskontinu dan Startup Rannacher)

**Status:** TERKUNCI sebelum eksekusi final (`run.py --workers 4 --out ../../../outputs/day021f`).  
**Tanggal WITA:** 2026-12-10  
**Bahasa:** Python 3.11+ (`.venv`, hanya stdlib + `numpy` + `scipy`)  
**Sumber data:** `data_source = "synthetic"` (tidak ada data pasar nyata, tidak ada jaringan).  
**Seed final:** `seed = 2026121041` (seed pilot: `2026121003`).

---

## 1. Pertanyaan Tunggal dan Batas Model

**Pertanyaan proyek:** *Mengapa skema Crank–Nicolson murni menghasilkan osilasi tak teredam pada harga dan Greeks (Delta, Gamma) untuk opsi ber-payoff diskontinu di rasio mesh besar, dan apakah startup Rannacher (2 atau 4 setengah-langkah Implicit Euler) meredam osilasi tersebut sambil mempertahankan konvergensi orde kedua?*

**Batas model:**
1. PDE Black–Scholes 1D dalam koordinat log-harga $x = \ln(S/K)$ diselesaikan pada domain terpotong $[-X_{\max}, X_{\max}]$ dengan $X_{\max} = \max(5\sigma\sqrt{T}, 3.5)$ dan kondisi batas Dirichlet analitik, memakai solver tridiagonal Thomas buatan sendiri.
2. Seluruh kontrak adalah sintetis (`PCG64`, $K=100$, $r \in [0.02, 0.06]$, $\sigma \in [0.18, 0.30]$, $T \in [0.25, 1.0]$, pergeseran sub-sel $\delta x \in [-0.45\Delta x, 0.45\Delta x]$), bukan kalibrasi pasar.
3. BLAS/OpenMP dikunci ke 1 thread (`OMP_NUM_THREADS=1`, `OPENBLAS_NUM_THREADS=1`, `MKL_NUM_THREADS=1`) sebelum mengimpor `numpy`/`scipy`.

---

## 2. Bagian Unik dan Syarat Gagal Eksplisit (`QNT-06`)

- **Bagian unik:** *Peta osilasi Greeks (`Delta`, `Gamma`) di bidang rasio mesh $\lambda = \frac{\sigma^2 \Delta\tau}{2\Delta x^2} \in [0.5, 16]$ terhadap skema waktu (`CN_PURE`, `IE_PURE`, `RAN_2`, `RAN_4`) dan inisialisasi payoff (`midpoint` vs `cell_avg`).*
- **Syarat gagal eksplisit:** Proyek dinyatakan gagal pada klaim utamanya apabila pada `DIG_CALL` di rezim $\lambda \ge 4$:
  1. `RAN_4` gagal mereduksi `tv_excess_gamma` minimal `90%` dibanding `CN_PURE` (atau `tv_excess_gamma > 1e-3` pada `RAN_4`), **atau**
  2. eksponen konvergensi temporal empiris `RAN_4` (regresi log-log galat harga terhadap $\Delta\tau$ pada grid ruang halus $N_x = 2000$) jatuh di luar `[1.75, 2.25]`.

---

## 3. Grid Eksperimen, Kalibrasi Pilot, dan Bonferroni

- **Ensambel replikasi:** $R = 32$ kontrak sintetis independen (`PCG64`).
- **Peta $\lambda$ (`lam_map`):** $\lambda \in \{0.5, 1.0, 2.0, 4.0, 8.0, 16.0\}$ × `{DIG_CALL, VAN_CALL, PLB_SMOOTH}` × `{CN_PURE, IE_PURE, RAN_2, RAN_4}` (`midpoint`, $N_x = 400$) = `72` sel.
- **Peta `cell_avg` (`cell_avg_map`):** $\lambda \in \{4.0, 8.0, 16.0\}$ × `{DIG_CALL, VAN_CALL}` × `{CN_PURE, RAN_2, RAN_4}` (`cell_avg`, $N_x = 400$) = `18` sel.
- **Konvergensi temporal (`temp_conv`):** $N_\tau \in \{8, 16, 32, 64\}$ × `{CN_PURE, IE_PURE, RAN_2, RAN_4}` pada `DIG_CALL` (`cell_avg`, $N_x = 2000$) = `16` sel. Total = `106` sel.
- **Kalibrasi pilot (`pilot_seed = 2026121003`):** Runtime penuh `9.933s`. Pada `N_x = 1200`, galat spasial $O(\Delta x^2)$ membatasi kemiringan temporal pada $N_\tau \ge 64$ sehingga `temp_conv` dikunci pada $N_x = 2000$ dan $N_\tau \in \{8, 16, 32, 64\}$ (uji kalibrasi memberi kemiringan `RAN_4 = 1.9491` dan `IE_PURE = 0.9984`).
- **Multiplisitas Bonferroni:** $m = 5$ hipotesis utama (`K06`–`K10`), $\alpha_{\text{fam}} = 0.05$, $\alpha_{\text{adj}} = 0.01$, $z_{\text{crit}} = 2.5758293$. Lantai SE (`QNT-14`): `se_floor = 1e-12`.

---

## 4. Daftar 14 Kriteria Terkunci (`K01`–`K14`)

| ID | Kriteria | Jenis / Metode | Ambang Terkunci |
|---|---|---|---|
| K01 | Jangkar A1: Harga `DIG_CALL` `RAN_4` vs tertutup | `anchor` (`exact`) | `abs_error <= 5e-4` |
| K02 | Jangkar A2: Relatif `Delta` & `Gamma` `DIG_CALL` | `anchor` (`exact`) | `delta_rel <= 2e-3`, `gamma_rel <= 5e-3` |
| K03 | Jangkar A3: Harga `VAN_CALL` `RAN_4` vs BS | `anchor` (`exact`) | `abs_error <= 5e-3` |
| K04 | Jangkar A4: Pembanding independen MC+LRM | `anchor` (`independent_method`) | `abs_error <= 2e-3` & `z <= 3.0` |
| K05 | Stabilitas & batas nilai `DIG_CALL` | stabilitas | `viol <= 1e-4` |
| K06 | H1: Redaman `tv_excess_gamma` `CN_PURE` vs `RAN_4` ($\lambda \ge 4$) | hipotesis (`t-test`) | `reduction >= 0.90`, `t >= 2.575829` |
| K07 | H2: Konvergensi temporal `RAN_4` vs `IE_PURE` | hipotesis (`OLS + t-test`) | `ran4 in [1.75, 2.25]`, `ie in [0.80, 1.20]` |
| K08 | H3: Efek rasio mesh $\lambda$ ($0.5 \to 16$) pada `CN_PURE` | hipotesis (`t-test`) | `t >= 2.575829` |
| K09 | H4: Osilasi ternormalisasi `DIG_CALL` vs `VAN_CALL` | hipotesis (`t-test`) | `t >= 2.575829` |
| K10 | H5: Kontrol negatif plasebo `PLB_SMOOTH` | plasebo (`QNT-05`) | `max_tv_excess <= 1e-3` |
| K11 | Peta `RAN_2` vs `RAN_4` & efek `cell_avg` | kelengkapan | `0` NaN/Inf (`1.0 == 1.0`) |
| K12 | Detektor `hampa` (`QNT-14`) teruji | unit (`QNT-14`) | `1.0 == 1.0` |
| K13 | Paritas deterministik multi-worker `1/2/4/8` | determinisme (`QNT-10`) | `1.0 == 1.0` |
| K14 | Kelengkapan skema `results.json` & standar | integritas (`QNT-11..17`) | `1.0 == 1.0` |
