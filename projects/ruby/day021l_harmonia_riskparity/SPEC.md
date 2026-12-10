# SPEC — Harmonia (day021l, Q16)

## 1. Identitas & Pertanyaan Tunggal

- **Proyek:** Harmonia (`day021l`, Ruby 3.3+ stdlib murni, 0 gem eksternal)
- **Konsep:** Q16 — Risk Parity / Equal Risk Contribution (ERC), Keunikan Global Formulasi Konveks Spinu, dan Stabilitas Bobot Sampel Terbatas.
- **Pertanyaan tunggal:** *Apakah solusi Equal Risk Contribution (ERC) atas kovarian SPD bersifat unik secara global di bawah formulasi konveks Spinu (diuji lewat multi-start acak dan dua solver independen Newton–Spinu vs Cyclical Coordinate Descent), bagaimana sifat perantara ERC di antara Equal-Weight ($1/N$) dan Global Minimum Variance (GMV) dalam risiko serta konsentrasi bobot, dan seberapa stabil bobot ERC terhadap ketidakpastian estimasi sampel terbatas?*
- **Sumber data:** `data_source: "synthetic"`, tanpa data pasar nyata dan tanpa jaringan.
- **Seed tetap:** `seed = 2026121012`.

## 2. Parameter Model, Solver, & Grid Eksperimen

- **Dua Solver ERC:**
  1. `Newton–Spinu`: minimisasi konveks ketat $f(y) = \frac{1}{2} y^\top \Sigma y - \sum_i \ln y_i$ dengan *backtracking line search* menjaga $y > 0$ hingga $\|\nabla f(y)\|_\infty \le 10^{-12}$, lalu $w^* = y^* / \mathbf{1}^\top y^*$.
  2. `CCD` (*Cyclical Coordinate Descent*, `method: "independent_method"`): pembaruan siklik akar kuadrat positif $\Sigma_{ii} y_i^2 + (\sum_{j\ne i} \Sigma_{ij} y_j) y_i - 1 = 0$ hingga $\text{rc\_max\_dev} \le 10^{-12}$.
- **Struktur kovarian populasi (3 struktur):**
  - `BLOCK_ASYM` ($N \in \{4, 8, 16\}$): 2 blok seimbang, $\rho_{\text{in}} = 0.70$, $\rho_{\text{out}} = 0.15$, $\sigma_i$ linier di $[0.08, 0.35]$.
  - `FACTOR_HET` ($N \in \{4, 8, 16\}$): 1-faktor $\Sigma = \sigma_m^2 \beta\beta^\top + \text{diag}(\psi_i^2)$ dengan $\sigma_m = 0.18$, $\beta_i \in [0.5, 1.8]$, $\psi_i \in [0.08, 0.28]$.
  - `ISO_PLB` (**kontrol negatif plasebo isotropik**): $\Sigma = \sigma_0^2 I_N$, $\sigma_0 = 0.20$.
- **Uji keunikan global:** `32` titik awal acak $y_i^{(0)} \sim \text{LogUniform}(10^{-3}, 10^3)$ untuk setiap `(struktur, N)` pada Newton–Spinu dan CCD, serta `64` uji konveksitas ketat acak $(y_a, y_b, \lambda)$.
- **Grid sampel terbatas (`36` sel):** `3` struktur $\times$ `3` dimensi $N \in \{4, 8, 16\}$ $\times$ `4` ukuran sampel $T \in \{60, 120, 250, 500\}$, dengan `R = 32` replikasi independen `xoshiro256++` per sel.

## 3. Bagian Unik & Syarat Gagal Eksplisit

- **Bagian unik:** Bukti numerik keunikan global dan konveksitas ketat solusi ERC lintas 32 titik awal acak dan 2 solver independen (Newton–Spinu vs CCD), dipadukan dengan peta stabilitas bobot & deviasi kontribusi risiko out-of-sample `ERC` vs `GMV` vs `EW` di bidang $(N, T)$.
- **Syarat gagal eksplisit:** Proyek dinyatakan **gagal** pada klaim utamanya bila:
  1. ditemukan solusi ERC kedua yang berbeda pada uji multi-start atau antar-solver ($\|w^{(s)} - w^*\|_\infty > 10^{-8}$ atau $\|w_{\text{Newton}} - w_{\text{CCD}}\|_\infty > 10^{-8}$), **atau**
  2. ditemukan pelanggaran konveksitas ketat $f(\lambda y_a + (1-\lambda) y_b) \ge \lambda f(y_a) + (1-\lambda) f(y_b)$ pada titik uji acak $y_a \ne y_b$.

## 4. Hipotesis & Koreksi Multiplisitas (Terkunci)

- Ukuran keluarga hipotesis utama: $m_{\text{fam}} = 5$ (`H1`–`H5`).
- Taraf signifikansi keluarga: $\alpha_{\text{fam}} = 0.05$, terkoreksi Bonferroni $\alpha_{\text{adj}} = 0.01$.
- Nilai kritis terkunci: `z_crit_bonf = 2.5758293035489004`.
- Lantai SE (`QNT-14`): `se_floor = 1e-12`, batas `|t_stat| <= 1e3`, `|cohen_d| <= 50`.

## 5. 14 Kriteria Terkunci (`K01`–`K14`)

1. `K01`: Dua aset tertutup invarian terhadap $\rho \in \{-0.6, 0.0, 0.4, 0.85\}$ (`max_abs_error <= 1e-11`).
2. `K02`: Kovarian korelasi seragam ($N=8, \rho=0.5$) cocok dengan *inverse-volatility* (`max_abs_error <= 1e-11`).
3. `K03`: Kesepakatan dua solver Newton–Spinu vs CCD (`||w_Newton - w_CCD||_inf <= 1e-10` dan `rc_max_dev <= 1e-10`).
4. `K04`: Ketaksamaan varians Maillard–Roncalli–Teïletche $\sigma_{\text{GMV}} \le \sigma_{\text{ERC}} \le \sigma_{\text{EW}}$ pada `BLOCK_ASYM` dan `FACTOR_HET` ($N=8, 16$).
5. `K05`: Uji keunikan global multi-start (`max_multistart_diff <= 1e-10`) dan 100% konveksitas ketat Spinu.
6. `K06` (`H1`): Pada `BLOCK_ASYM` ($N=16, T=120$), $\|\hat{w}_{\text{ERC}} - w_{\text{ERC}}^*\|_1 < \|\hat{w}_{\text{GMV}} - w_{\text{GMV}}^*\|_1$ (`t_stat >= z_crit_bonf`, `SE >= 1e-12`).
7. `K07` (`H2`): Pada `BLOCK_ASYM` ($N=16, T=120$), $\text{rc\_max\_dev}(\hat{w}_{\text{ERC}}; \Sigma) < \text{rc\_max\_dev}(w_{\text{EW}}; \Sigma)$ dan varians OOS `ERC < EW` (`t_stat >= z_crit_bonf`).
8. `K08` (`H3`): Pada `BLOCK_ASYM` ($N=8$), $\|\hat{w}_{\text{ERC}} - w_{\text{ERC}}^*\|_1$ dan $\text{rc\_max\_dev}$ menyusut signifikan dari $T=60$ ke $T=500$ (`t_stat >= z_crit_bonf`).
9. `K09` (`H4`): Pada `BLOCK_ASYM` ($N=16, T=120$), HHI `ERC < GMV` (`t_stat >= z_crit_bonf`).
10. `K10` (`H5`): Plasebo `ISO_PLB` ($N=8$): solusi populasi `ERC = EW = GMV = 1/N` (`max_abs_error <= 1e-12`), `rc_max_dev == 0`, dan pada $T=250$ $| \sigma_{\text{OOS,ERC}} - \sigma_{\text{OOS,EW}} | / \sigma_{\text{OOS,EW}} \le 0.05$.
11. `K11`: Peta lengkap 36 sel grid bebas NaN/Inf.
12. `K12`: Detektor `hampa` teruji di `test/test_selftest.rb`.
13. `K13`: `grid_checksum_fnv1a` bit-identik untuk `--workers 1, 2, 4, 8`.
14. `K14`: Skema `results.json`, `spec_sha256`, `logic_lines_*`, `theory_items_*`, 1 tes `minitest`, `0` gem eksternal, dan `check_project_standard.py` 0 pelanggaran.
