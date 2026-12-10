# SPEC — Eunomia (day021j, Q01)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Eunomia (`day021j`, C++20 stdlib + `std::thread`, tanpa pustaka eksternal)
- **Konsep:** Q01 — Opsi Barrier dengan Monitoring Diskret, Rumus Kontinu Reiner–Rubinstein (1991), dan Koreksi Pergeseran Broadie–Glasserman–Kou (BGK, 1997).
- **Pertanyaan tunggal:** *Mengapa pendekatan kontinu Reiner–Rubinstein mengalami bias konvergensi lambat $O(m^{-1/2})$ terhadap harga opsi barrier ber-monitoring diskret pada $m$ tanggal pantau, apakah koreksi pergeseran barrier BGK ($H_{\text{BGK}} = H \exp(\pm \beta \sigma \sqrt{\Delta t})$) menaikkan orde konvergensi galat dari $1/2$ ke $1$ ($O(m^{-1})$), dan di rezim mana ($H$ dekat $S_0$) aproksimasi BGK mulai meleset?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar nyata dan tanpa jaringan.
- **Seed tetap:** `seed = 2026121009ULL`.

## 2. Parameter Model & Grid Eksperimen

- **Parameter dasar acuan (sintetis):**
  - $S_0 = 100.0$, $K = 100.0$, $r = 0.05$, $\sigma = 0.20$, $T = 1.0$.
- **Konstanta BGK:**
  - $\beta = -\zeta(1/2) / \sqrt{2\pi} \approx 0.5825971579$, dihitung secara deterministik di kode lewat deret Dirichlet eta terakselerasi (transformasi Euler 55 suku).
  - Pergeseran barrier pada $\Delta t = T / m$:
    - Down barrier (`DOC`, `PLB_FAR`): $H_{\text{BGK}} = H \exp(-\beta \sigma \sqrt{\Delta t})$.
    - Up barrier (`UOC`): $H_{\text{BGK}} = H \exp(+\beta \sigma \sqrt{\Delta t})$.
- **Kontrak (8 kontrak):**
  - `DOC`: $H \in \{85, 90, 95, 98, 99\}$
  - `UOC`: $H \in \{125, 130\}$
  - `PLB_FAR` (kontrol negatif plasebo): $H = 20$
- **Frekuensi monitoring (6 nilai):**
  - $m \in \{8, 16, 32, 64, 128, 256\}$ ($\Delta t = T/m$).
- **Total sel grid:** $8 \times 6 = 48$ sel.
- **Replikasi & jalur MC:**
  - `R = 32` replikasi independen per sel (`SplitMix64` -> `xoshiro256++`, Marsaglia polar).
  - `M_pairs = 4096` pasangan antitetik (`8192` jalur) per replikasi (`262.144` jalur per sel).
  - Control variate vanilla call $C_{\text{BS}}$ dengan koefisien tetap $\beta_{\text{CV}} = 0.85$ untuk `DOC`/`PLB_FAR` dan $\beta_{\text{CV}} = 0.0$ untuk `UOC` (bebas bias, menjaga $\text{SE} \ge 10^{-12}$ agar tidak `hampa`).
- **Referensi diskret deterministik (`method: "independent_method"`):**
  - Kuadratur Simpson mundur integral transisi Gaussian pada domain hidup ($[ \ln H, x_{\max} ]$ untuk `DOC`/`PLB_FAR`, $[ x_{\min}, \ln H ]$ untuk `UOC`) dengan langkah terminal analitik pada $T - \Delta t \to T$ dan $N_x = 601$ titik ruang.
  - Verifikasi silang kedua: enumerasi pohon binomial CRR padat ($N_{\text{CRR}} = 2624$ langkah selaras Boyle–Lau untuk $m = 16$).

## 3. Bagian Unik & Syarat Gagal Eksplisit

- **Bagian unik:** Peta orde konvergensi galat monitoring diskret sebelum ($O(m^{-1/2})$) vs sesudah koreksi pergeseran barrier BGK ($O(m^{-1})$) di bidang $(H/S_0, m)$ untuk `DOC` dan `UOC`, termasuk pemetaan degradasi asimtotik saat $H \to S_0$.
- **Syarat gagal eksplisit:** Proyek dinyatakan **gagal** pada klaim utamanya bila pada `DOC` ($H = 90$):
  1. eksponen konvergensi empiris galat setelah koreksi BGK ($p_{\text{BGK}}$, dihitung dari regresi log-log $|C_{\text{BGK}}(m) - C_{\text{disc}}(m)|$ terhadap $m$) jatuh di luar `[0.85, 1.15]`, **atau**
  2. koreksi BGK gagal menurunkan galat absolut secara signifikan dibanding rumus kontinu Reiner–Rubinstein.

## 4. Hipotesis & Koreksi Multiplisitas (Terkunci)

- Ukuran keluarga hipotesis utama: $m_{\text{fam}} = 5$ (`H1`–`H5`).
- Taraf signifikansi keluarga: $\alpha_{\text{fam}} = 0.05$, terkoreksi Bonferroni $\alpha_{\text{adj}} = 0.01$.
- Nilai kritis satu-sisi Bonferroni terkunci: `z_crit_bonf = 2.5758293035489004` (sesuai $\Phi^{-1}(1 - 0.005)$ untuk uji dua-sisi / batas konservatif satu-sisi pada $\alpha_{\text{adj}}/2 = 0.005$).
- Lantai SE (`QNT-14`): `se_floor = 1e-12`, batas `|t_stat| <= 1e3`, `|cohen_d| <= 50`.

## 5. 14 Kriteria Terkunci (`K01`–`K14`)

1. `K01`: Identitas batas Reiner–Rubinstein ($C_{\text{DOC}}(H \to 0) = C_{\text{BS}}$, $C_{\text{UOC}}(H \to \infty) = C_{\text{BS}}$, `abs_error <= 1e-10`; $C_{\text{DOC}}(S_0=H) = 0$) dan $|\beta - 0.5825971579| \le 10^{-8}$.
2. `K02`: Kuadratur diskret vs pohon binomial CRR pada `DOC` ($H=90, m=16$): `abs_error <= 5e-3`.
3. `K03`: MC diskret vs kuadratur diskret pada `DOC` ($H=90, m=64$) dan `UOC` ($H=125, m=64$): `abs_error <= 3 * SE` dan `abs_error <= 2e-2`.
4. `K04`: Monotonisitas $C_{\text{disc}}(m)$ turun menuju $C_{\text{cont}}(H)$ saat $m$ naik $8 \to 256$ untuk `DOC` ($H=90$) dan `UOC` ($H=125$).
5. `K05` (`H1`): Pada `DOC` ($H=90$), eksponen konvergensi unshifted $\in [0.40, 0.60]$ dan bias MC $C_{\text{MC}}(m) - C_{\text{cont}}(H) > 0$ (`t_stat >= z_crit_bonf`, `SE >= 1e-12`).
6. `K06` (`H2`): Pada `DOC` ($H=90$), eksponen konvergensi BGK $p_{\text{BGK}} \in [0.85, 1.15]$ dan galat absolut BGK lebih kecil signifikan daripada unshifted (`t_stat >= z_crit_bonf`).
7. `K07` (`H3`): Pada `UOC` ($H=125, m=32$), pergeseran atas ($+\beta$) menurunkan galat signifikan dibanding unshifted (`t_stat >= z_crit_bonf`), sedangkan pergeseran tanda salah ($-\beta$) memperbesar galat.
8. `K08` (`H4`): Pada $m=8$, galat absolut BGK di $H=99$ jauh lebih besar daripada di $H=90$ (`t_stat >= z_crit_bonf`).
9. `K09` (`H5`): Plasebo `PLB_FAR` ($H=20$): $|C_{\text{disc}}(m) - C_{\text{cont}}(H)| \le 10^{-4}$ dan MC tidak menolak $H_0: C_{\text{MC}} = C_{\text{BS}}$ (`|t_stat| < z_crit_bonf`).
10. `K10`: Seluruh 48 sel grid terhitung lengkap tanpa NaN/Inf.
11. `K11`: Audit `loop_allocs == 0` di `tests/selftest.cpp` lulus.
12. `K12`: Detektor `hampa` teruji di `tests/selftest.cpp` (`se < se_floor`, `|t_stat| > 1e3`, `|cohen_d| > 50`).
13. `K13`: `grid_checksum_fnv1a` bit-identik untuk `--workers 1, 2, 4, 8` dan `-O0` vs `-O2`.
14. `K14`: Skema `results.json`, `spec_sha256`, `logic_lines_*`, `theory_items_*`, 1 tes `selftest`, 0 pelanggaran `CPP-05`, dan `check_project_standard.py` 0 pelanggaran.
