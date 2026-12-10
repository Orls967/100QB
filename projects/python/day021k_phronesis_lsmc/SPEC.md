# SPEC — Phronesis (day021k, Q07)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Phronesis (`day021k`, Python 3.11+ stdlib + `numpy`/`scipy` saja, 0 paket eksternal lain)
- **Konsep:** Q07 — Bias In-Sample vs Out-of-Sample Longstaff–Schwartz (LSMC) dan Batas Atas Dual Martingale (Andersen–Broadie / Haugh–Kogan) pada Opsi Bermudan.
- **Pertanyaan tunggal:** *Mengapa evaluasi aturan stopping LSMC pada jalur pelatihan yang sama menimbulkan bias ke atas (*foresight bias*) sementara evaluasi out-of-sample memberikan batas bawah sejati, bagaimana celah batas bawah–atas (*duality gap* $U - L_{\text{OOS}}$) menyempit saat ukuran basis polinomial dinaikkan, dan apakah kedua batas mengapit harga referensi PDE Bermudan?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar nyata dan tanpa jaringan.
- **Seed tetap:** `seed = 2026121011`.

## 2. Parameter Model & Grid Eksperimen

- **Parameter dasar acuan (sintetis):**
  - $K = 40.0$, $r = 0.06$, $\sigma = 0.20$, $T = 1.0$, $M = 10$ tanggal eksekusi seragam $t_m = mT/M$ ($m = 1, \dots, 10$).
- **Basis polinomial:** Polinomial Laguerre berbobot $\exp(-x/2) L_k(x)$ pada $x = S/K$ dengan jumlah basis $B = d + 1 \in \{2, 3, 4, 6\}$ (derajat $d \in \{1, 2, 3, 5\}$), regresi kuadrat terkecil hanya pada jalur *in-the-money*.
- **Referensi PDE Bermudan (`method: "independent_method"`):**
  - Solver 1D log-harga Crank–Nicolson + 4 setengah-langkah Rannacher setelah tiap tanggal eksekusi dengan proyeksi $V(S, t_m^-) = \max(V(S, t_m^+), h(S))$: grid menengah $N_x = 801, N_{\text{sub}} = 32$ per interval; grid halus $N_x = 1601, N_{\text{sub}} = 64$ per interval.
- **Grid 17 sel (`R = 32` replikasi independen `PCG64` per sel):**
  1. `BERM_PUT` utama: $S_0 \in \{36, 40, 44\} \times B \in \{2, 3, 4, 6\}$ (`12` sel), $N_{\text{train}} = 8000$, $N_{\text{test}} = 16000$, $N_{\text{outer}} = 512$, $N_{\text{inner}} = 128$.
  2. Sapuan $N_{\text{train}}$ (`BERM_PUT`, $S_0 = 36, B = 6$): $N_{\text{train}} \in \{250, 1000, 4000\}$ (`3` sel), $N_{\text{test}} = 16000$, $N_{\text{outer}} = 512$, $N_{\text{inner}} = 128$.
  3. Kontrol negatif plasebo `PLB_CALL` (Bermudan Call tanpa dividen $q = 0$, $S_0 = 40$): $B \in \{2, 6\}$ (`2` sel), $N_{\text{train}} = 8000$, $N_{\text{test}} = 16000$, $N_{\text{outer}} = 512$, $N_{\text{inner}} = 128$.

## 3. Bagian Unik & Syarat Gagal Eksplisit

- **Bagian unik:** Peta penyempitan celah batas bawah–atas (*duality gap* $U - L_{\text{OOS}}$) terhadap ukuran basis $B \in \{2, 3, 4, 6\}$ lintas moneyness $S_0 \in \{36, 40, 44\}$, serta peta peluruhan bias *in-sample* terhadap $N_{\text{train}}$.
- **Syarat gagal eksplisit:** Proyek dinyatakan **gagal** pada klaim utamanya bila pada `BERM_PUT` ($S_0 = 36$):
  1. celah batas bawah–atas $\Delta_{\text{gap}}(B)$ tidak menyempit secara signifikan saat ukuran basis naik dari $B = 2$ ke $B = 6$, **atau**
  2. pada $B = 6$, interval $[L_{\text{OOS}} - 3\cdot\text{SE}_L,\; U + 3\cdot\text{SE}_U]$ gagal mengapit harga referensi PDE Bermudan.

## 4. Hipotesis & Koreksi Multiplisitas (Terkunci)

- Ukuran keluarga hipotesis utama: $m_{\text{fam}} = 5$ (`H1`–`H5`).
- Taraf signifikansi keluarga: $\alpha_{\text{fam}} = 0.05$, terkoreksi Bonferroni $\alpha_{\text{adj}} = 0.01$.
- Nilai kritis terkunci: `z_crit_bonf = 2.5758293035489004`.
- Lantai SE (`QNT-14`): `se_floor = 1e-12`, batas `|t_stat| <= 1e3`, `|cohen_d| <= 50`.

## 5. 14 Kriteria Terkunci (`K01`–`K14`)

1. `K01`: PDE Bermudan $M = 1$ cocok dengan $P_{\text{BS}}$ (`abs_error <= 5e-4`).
2. `K02`: Selisih PDE Bermudan $M = 10$ grid menengah vs halus `<= 1e-3` dan $V_{\text{PDE}} > P_{\text{BS}}$.
3. `K03`: Pada `BERM_PUT` ($S_0 = 36, B = 6$), $L_{\text{OOS}} - 3\cdot\text{SE}_L \le V_{\text{PDE}} \le U + 3\cdot\text{SE}_U$.
4. `K04`: Plasebo `PLB_CALL` di PDE cocok dengan $C_{\text{BS}}$ (`abs_error <= 1e-3`).
5. `K05` (`H1`): Pada `BERM_PUT` ($S_0 = 36$), $\Delta_{\text{gap}}(B=6) < \Delta_{\text{gap}}(B=2)$ signifikan (`t_stat >= z_crit_bonf`, `SE >= 1e-12`).
6. `K06` (`H2`): Pada `BERM_PUT` ($S_0 = 36, B = 6, N_{\text{train}} = 250$), `LSMC_INSAMPLE > LSMC_OOS` signifikan (`t_stat >= z_crit_bonf`).
7. `K07` (`H3`): Bias *in-sample* pada $N_{\text{train}} = 4000$ lebih kecil signifikan dibanding $N_{\text{train}} = 250$ (`t_stat >= z_crit_bonf`).
8. `K08` (`H4`): Lintas $S_0 \in \{36, 40, 44\}$ ($B = 6$), $L_{\text{OOS}} \le V_{\text{PDE}} + 3\cdot\text{SE}_L$, $U \ge V_{\text{PDE}} - 3\cdot\text{SE}_U$, dan $U > L_{\text{OOS}}$ (`t_stat >= z_crit_bonf`).
9. `K09` (`H5`): Plasebo `PLB_CALL` ($S_0 = 40, B = 6$): $L_{\text{OOS}}$ dan $U$ mengapit $C_{\text{BS}}$ dalam `3 * SE`, tanpa deteksi premi eksekusi awal palsu (`|L_OOS - C_BS| <= 3 * SE` atau `|t_stat| < z_crit_bonf`).
10. `K10`: Pada `BERM_PUT` ($S_0 \in \{36, 40, 44\}, B = 6$), semua metrik bebas NaN/Inf dan `duality_gap / pde_ref <= 0.03`.
11. `K11`: Seluruh 17 sel grid tercatat lengkap di `grid.csv.gz` dan `results.json`.
12. `K12`: Detektor `hampa` teruji di `tests/test_selftest.py`.
13. `K13`: `grid_checksum_fnv1a` bit-identik untuk `--workers 1, 2, 4, 8`.
14. `K14`: Skema `results.json`, `spec_sha256`, `logic_lines_*`, `theory_items_*`, 1 tes `pytest`, `0` paket eksternal selain `numpy`/`scipy`, dan `check_project_standard.py` 0 pelanggaran.
