# SPEC — `day024b` Jeong (Q24: Pengendalian False Discovery Rate)

- **Versi standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Konsep:** Q24 — Prosedur Benjamini–Hochberg (`BH`), Benjamini–Yekutieli (`BY`), Holm, dan Bonferroni pada `m` uji satu-sisi `z` di bawah independensi, ketergantungan faktor positif, dan pasangan negatif.
- **Seed tetap:** `2026121324` (`data_source: "synthetic"`, tanpa jaringan).
- **PRNG:** `SplitMix64(seed ^ cellMix ^ repMix)` menginisialisasi `xoshiro256++` per replikasi.

## 1. Model Matematis

1. **Struktur hipotesis:** `m` uji; `m0 = round(m * π0)` pertama adalah nol (`z_i ~ N(0, 1)`), sisanya alternatif (`z_i ~ N(μ, 1)`). Nilai-p satu-sisi: $p_i = 1 - \Phi(z_i) = \frac{1}{2}\mathrm{erfc}(z_i/\sqrt{2})$.
2. **Ketergantungan:**
   - `indep`: $z_i$ i.i.d. sebelum pergeseran $\mu$.
   - `pos`: faktor bersama $\rho = 0{,}5$, $z_i = \sqrt{\rho}\,g + \sqrt{1-\rho}\,e_i$, lalu tambah $\mu$ pada alternatif.
   - `pos8`: faktor bersama $\rho = 0{,}8$, $z_i = \sqrt{\rho}\,g + \sqrt{1-\rho}\,e_i$, lalu tambah $\mu$ pada alternatif.
   - `neg`: pasangan $(z_{2j}, z_{2j+1})$ dengan korelasi $\rho = -0{,}9$: $z_{2j} = e_1$, $z_{2j+1} = \rho\,e_1 + \sqrt{1-\rho^2}\,e_2$, lalu tambah $\mu$ pada alternatif.
3. **Pengurutan stabil:** urutkan $(p_i, i)$ menurut $p_i$ naik, lalu indeks $i$ naik.
4. **Prosedur penolakan:**
   - **BH:** $k^* = \max\{k : p_{(k)} \le k q / m\}$, tolak $k^*$ terkecil. Nilai-p terkoreksi: $\mathrm{adj}_{(i)} = \min_{j \ge i} \min(1, m p_{(j)} / j)$.
   - **BY:** BH pada level $q / c_m$ dengan $c_m = \sum_{i=1}^m 1/i$.
   - **Holm:** tolak berurutan selama $p_{(i)} \le q / (m - i + 1)$ sampai kegagalan pertama.
   - **Bonferroni:** tolak jika $p_i \le q / m$.
   - **Storey $\hat{\pi}_0$:** $\hat{\pi}_0 = \min(1, (\#\{p_i > 0{,}5\} + 1) / (0{,}5\,m))$ (dilaporkan saja).
5. **Metrik:** $V$ = nol tertolak, $R$ = total tertolak, $\mathrm{FDP} = V / \max(R, 1)$, $\mathrm{FDR} = \mathbb{E}[\mathrm{FDP}]$, $\mathrm{FWER} = \mathbb{P}(V \ge 1)$, $\mathrm{power} = \mathbb{E}[\text{alt tertolak} / (m - m_0)]$ (`0` bila $m_0 = m$), $\mathrm{fdr\_se} = \mathrm{sd}(\mathrm{FDP})/\sqrt{R_{\mathrm{rep}}}$, $\mathrm{target} = (m_0/m) q$.

## 2. Grid Eksperimen

- `m` $\in \{20, 100, 500\}$ (`3`)
- `π0` $\in \{0{,}5, 0{,}8, 0{,}95, 1\}$ (`4`)
- `μ` $\in \{1{,}5, 2{,}5, 3{,}5\}$ (`3`)
- `dep` $\in \{\mathrm{indep}, \mathrm{pos}, \mathrm{pos8}, \mathrm{neg}\}$ (`4`)
- `q` $\in \{0{,}05, 0{,}10\}$ (`2`)
- Total `288` sel × `1.000` replikasi = `288.000` replikasi (`cells.csv.gz`: `288` baris; `repl_sample.csv.gz`: `288 × 20 = 5.760` baris).

## 3. Jangkar `A1`–`A10`

- Uji stokastik `m_A = 5` (`A6`: 1 uji; `A7`: 2 uji; `A9`: 2 uji), Bonferroni $\alpha = 0{,}01$, $z_{\mathrm{crit},A} = \Phi^{-1}(1 - 0{,}01/(2\cdot 5)) = 3{,}0902323061678136$.
- `A1` (`independent_method`, tol `0`): BH berbasis urutan vs definisi $O(m^2)$ pada `300` vektor $p$.
- `A2` (`independent_method`, tol `1e-14`): `adj` BH vs definisi $\min_{j \ge i} m p_{(j)}/j$ dan ekuivalensi $\{\mathrm{adj} \le q\}$.
- `A3` (`independent_method`, tol `0`): Holm dan Bonferroni vs definisi langsung pada `300` vektor $p$.
- `A4` (`exact`, tol `0`): BY sama dengan BH pada level $q/c_m$; $c_m$ vs jumlah langsung.
- `A5` (`independent_method`, tol `1e-10`): $\Phi$ via `math.Erfc` vs pecahan lanjutan / deret independen pada `200` titik $z \in [-8, 8]$.
- `A6` (`independent_method`, tol `z_crit_A`): kasus tertutup $m=2$ semua nol, BH $\mathbb{P}(R \ge 1) = q$ dari `2e6` replikasi.
- `A7` (`exact`, tol `z_crit_A`): nilai-p nol seragam: mean `0,5` dan varians `1/12` atas `1e6` sampel.
- `A8` (`exact`, tol `0`): invarian urutan hipotesis ($R, V$ BH).
- `A9` (`exact`, tol `z_crit_A`): PRNG vektor tetap (`SplitMix64` → `xoshiro256++`) z-skor mean & varians $\le z_{\mathrm{crit},A}$ serta `MulNoFMA`.
- `A10` (`exact`, tol `0`): plasebo urutan sel (`grid_checksum_fnv1a` identik).

## 4. Hipotesis `H1`–`H10`

- `H1`: `viol_bh_superset = 0` pada seluruh `288` sel (`violations = 0`).
- `H2`: `viol_by_subset = 0` pada seluruh `288` sel (`violations = 0`).
- `H3`: `fdr_bh <= q + 3 fdr_se` pada $\ge 95\%$ sel `indep` (`72` sel).
- `H4`: `|fdr_bh - target| <= 3 fdr_se` pada $\ge 90\%$ sel `indep` (`72` sel).
- `H5`: `fdr_bh <= target + 3 fdr_se` pada $\ge 95\%$ sel `pos` dan `pos8` (`144` sel).
- `H6`: `fdr_bh <= q + 3 fdr_se` pada $\ge 90\%$ sel `neg` (`72` sel).
- `H7`: `power_bh >= max(power_bonf, power_holm) - 1e-12` pada seluruh `216` sel $\pi_0 < 1$ (`violations = 0`).
- `H8`: untuk tiap `(m, π0 < 1, dep, q)` (`72` kombinasi), `power_bh` tak turun dalam $\mu$ pada $\ge 95\%$ kombinasi.
- `H9` (`PLB_ALLNULL`): pada $\pi_0 = 1$ (`72` sel), `|fdr_bh - fwer_bh| <= 1e-12` (`violations = 0`) dan `fwer_bh <= q + 3 fdr_se` pada $\ge 90\%$ sel `indep` (`18` sel).
- `H10`: `power_by <= power_bh + 1e-12` dan `fdr_by <= fdr_bh + 1e-12` pada seluruh `216` sel $\pi_0 < 1$ (`violations = 0`).

## 5. Syarat Gagal Utama (Tulis di Muka)

Klaim utama **gagal** bila: (a) BH tidak cocok definisi langsung (`A1`, `A2`) atau tidak memuat Bonferroni/Holm (`H1`); atau (b) FDR independen menyimpang dari $\pi_0 q$ melebihi galat Monte Carlo (`H4`); atau (c) FDR BH melampaui $q$ pada ketergantungan positif (`H5`); atau (d) plasebo semua-nol menunjukkan $\mathrm{FDR} \ne \mathrm{FWER}$ (`H9`).
