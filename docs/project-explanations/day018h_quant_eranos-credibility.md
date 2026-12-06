# Penjelasan Proyek `day018h`: Eranos — Kredibilitas Bühlmann–Straub, Estimasi Parameter Struktural, dan Efek Heterogenitas (Ruby, Q36)

## 1. Identitas dan Ringkasan Proyek

- **ID Sesi**: `day018h` (entri README ke-127, tanggal WITA `2026-12-07`, jenis `quant`, bahasa Ruby `4.0.9` stdlib murni tanpa gem eksternal, konsep **Q36**).
- **FAKTA**: Proyek `projects/ruby/day018h_eranos_credibility/` mengimplementasikan model kredibilitas Bühlmann–Straub pada tiga keluarga distribusi (`F1` Normal–Normal, `F2` Poisson–Gamma, `F3` Poisson–Lognormal gabungan dengan faktor laten bersama), tujuh anchor eksak (`A1`–`A7`), bagian unik (`U1`–`U3`), grid Monte Carlo `162` sel (`R = 2.000` replikasi/sel, sentinel `R = 10.000`, plasebo `R = 2.000`), `15` grafik SVG valid XML (`<= 2.913` byte/berkas) beserta `gallery.html`, serta `grid_results.csv` (`162` baris).
- **HASIL PERINTAH**: Dual *full run* dengan `8` worker `Process.fork` selesai dalam `287,57 s` dan `290,01 s` dengan `grid_checksum_fnv1a = 0xa9be25743c355ffb`, `csv_checksum_fnv1a = 0xf195ca26f21a6128`, `svg_checksum_fnv1a = 0x2237caec609acda5`, paritas worker `1/2/4/8` identik (`0x14248e07e676652e`), `spec_sha256 = 44da895337746ed3fa0c446a772599071090c02542216dffc90f354a254905b3`, dan `12/14` kriteria `tercapai`, `1/14` `sebagian` (`C10`), `1/14` `belum tercapai` (`C08`).

## 2. Masalah, Tujuan, dan Pembeda Domain

Proyek ini menjawab tiga pertanyaan kuantitatif pada *experience rating* portofolio kontrak heterogen:
1. Bagaimana premi kredibilitas linier $P_i = Z_i \bar{X}_{i,w} + (1 - Z_i)\hat{\mu}$ meminjam kekuatan kolektif portofolio dan kapan ia identik dengan rata-rata posterior Bayes (`F1`, `F2`) atau menyimpang akibat nonlinieritas (`F3`)?
2. Seberapa besar "harga estimasi" ($\mathrm{MSE}(Z_{\text{est}}) / \mathrm{MSE}(Z_{\text{oracle}})$) ketika $\mu_0, s^2, a$ harus diestimasi dari data (termasuk pemangkasan $\hat{a} = \max(0, \hat{a}_{\text{raw}})$), serta bagaimana pengaruh heterogenitas bobot $CV(w)$ terhadap keunggulan Bühlmann–Straub dibanding Bühlmann tanpa bobot?
3. Apakah $Z_{\text{oracle}}$ benar-benar meminimalkan MSE di antara pengali $c \in \{0{,}50; \dots; 1{,}50\}$?

**Cek duplikasi & pembeda**: Pencarian `credibility|kredibilitas|Bühlmann|Buhlmann|Straub|premium experience rating` di `docs/` dan `projects/` hanya menemukan kata umum `credibility` di `day011b_open_science_consortium_go` dan tabel konsep `docs/PENGEMBANGAN_200QB.md`; tidak ada proyek kredibilitas Q36 sebelumnya. Berbeda tegas dari `day003f` (teori ruin Cramér–Lundberg), `day005e` (copula & alokasi Euler), dan `day018f` (simulasi pool mutual Gye): **Eranos** memodelkan estimasi tarif premi per kontrak secara analitik dan empiris-Bayes.

## 3. Apa yang Dikerjakan Proyek

- Memvalidasi identitas matematis kredibilitas lewat tujuh jangkar independen (`A1`–`A7`) sebelum simulasi Monte Carlo penuh.
- Menjalankan eksperimen faktorial penuh `162` sel (`3` keluarga × `3` $CV(w)$ × `3` $\kappa$ × `3` $I$ × `2` $n$) dengan *Common Random Numbers* (CRN) antar-pengali $c$ dan antar-estimator (`Bühlmann–Straub`, `Unweighted`, `Oracle`, `Full`, `Zero`, `Bayes`).
- Mengeluarkan ringkasan terstruktur ke [results.json](../../outputs/day018h/results.json), [grid_results.csv](../../outputs/day018h/grid_results.csv), dan galeri [gallery.html](../../outputs/day018h/gallery.html).

## 4. Uraian Kode dan Arsitektur

- [SPEC.md](../../projects/ruby/day018h_eranos_credibility/SPEC.md): spesifikasi terkunci (`44da895337746ed3fa0c446a772599071090c02542216dffc90f354a254905b3`).
- [rng.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/rng.rb): `SplitMix64`, `Xoshiro256PlusPlus` (aritmetika 64-bit dimasker `MASK64`), Box–Muller `normal`, `gamma`, `poisson`, `lognormal`, dan `fnv1a_64`.
- [special.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/special.rb): `golden_section_min`, `mean_se` (lantai `SE >= 1e-12`), `paired_t_and_d`.
- [quad.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/quad.rb): `gauss_hermite_normal` dan `trapezoidal_normal`.
- [model.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/model.rb): `simulate_portfolio`, `generate_weights`, `f3_structural_params`.
- [estimators.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/estimators.rb): `buhlmann_straub`, `unweighted_buhlmann`, `oracle_credibility`, `mse`.
- [bayes.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/bayes.rb): `f1_posterior_mean`, `f2_posterior_mean`, `f3_posterior_mean_quad`.
- [enumerate.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/enumerate.rb): `bernoulli_5pt_exact` (enumerasi eksplisit 5 titik prior × Bernoulli $n=5$).
- [anchors.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/anchors.rb): `Anchors.run_all` (`A1`–`A7`).
- [grid.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/grid.rb), [mc.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/mc.rb), [stats.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/stats.rb): grid 162 sel, paralelisme `Process.fork` + pipa, `run_placebo`, `evaluate_unique_and_hypotheses`.
- [svg.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/svg.rb), [jsonout.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/jsonout.rb), [selftest.rb](../../projects/ruby/day018h_eranos_credibility/lib/eranos_credibility/selftest.rb), [test_selftest.rb](../../projects/ruby/day018h_eranos_credibility/test/test_selftest.rb): tepat 1 tes `test_selftest`.

## 5. Metode dan Alur Kerja

1. **Inisialisasi & Anchor (`A1`–`A7`)**: memverifikasi kesetaraan Bayes konjugat, optimalitas $Z$ via enumerasi + pencarian *golden-section*, ketakbiasan $\hat{s}^2$ dan $\hat{a}_{\text{raw}}$, sifat saldo $\sum w_{i\bullet} P_i = \sum w_{i\bullet} \bar{X}_{i,w}$, batas limit, invariansi, dan konvergensi kuadratur `F3`.
2. **Eksekusi Paralel**: `MC.run_grid_parallel` membagi 162 sel ke `8` proses anak `Process.fork`, mengirim hasil melalui `IO.pipe` (`Marshal`), dan mengurutkan ulang menurut `cell_id` sehingga keluaran identik bit-demi-bit untuk `workers` $\in \{1,2,4,8\}$.
3. **Koreksi Multiplisitas**: $m = 10$ uji simultan pada $\alpha = 0{,}01$ memakai ambang Bonferroni $z_{\text{crit}} = 3{,}290527$ dan lantai `SE >= 1e-12`.

## 6. Output yang Ditargetkan & Kriteria

- **14 kriteria `a priori`** (`C01`–`C14`) di `SPEC.md` dan `results.json`.
- **15 berkas SVG** (`fig_01.svg`–`fig_15.svg`, masing-masing `<= 2.913 B <= 15 KB`, lolos `ElementTree.fromstring`) dan `gallery.html`.
- **1 berkas CSV** (`grid_results.csv`, `162` baris, `32 KB <= 5 MB`).

## 7. Status Pencapaian Berbasis Bukti

| ID | Status | Terukur | Ambang |
|---|---|---|---|
| C01 | `tercapai` | `f1=0.00e+00 f2=0.00e+00` | `<=1e-12` |
| C02 | `tercapai` | `quad=0.00e+00 golden=7.61e-10` | `<=1e-12 & <=1e-9` |
| C03 | `tercapai` | `s2=8.33e-17 a=8.33e-17` | `<=1e-12` |
| C04 | `tercapai` | `err=0.00e+00` | `<=1e-12` |
| C05 | `tercapai` | `a5=true max_a6=1.42e-14` | `<=1e-12 & <=1e-10` |
| C06 | `tercapai` | `err16=2.61e-04 err32=8.14e-07 err64=2.48e-13` | `<=1e-8` |
| C07 | `tercapai` | `f1_min=1.00 f2_min=1.00` | `c=1.00 on F1 & F2` |
| C08 | `belum tercapai` | `u2_t=-0.95 u3=true` | `t>3.29 & ratio drops` |
| C09 | `tercapai` | `h1=true` | `ratio(I=10) > ratio(I=200)` |
| C10 | `sebagian` | `h2=162.02%(t=5.95) h3=-4.19%(t=-0.95) plac=false` | `h2>=5% h3>=2% \|t_pl\|<=3.29` |
| C11 | `tercapai` | `parity=true` | `bit-identical` |
| C12 | `tercapai` | `finite=true` | `true & SE>=1e-12` |
| C13 | `tercapai` | `15 svgs, 162 cells (R=2000, sent=10000)` | `12-24 svgs & 162 cells` |
| C14 | `tercapai` | `verified` | `>=25 points & 0 violations` |

Ringkasan `criteria_summary`: `total=14`, `tercapai=12`, `sebagian=1`, `belum_tercapai=1`, `hampa=0`, `belum_diketahui=0`.

## 8. Analisis Kegagalan / Temuan Audit (FAKTA vs HIPOTESIS vs BATAS MODEL)

- **FAKTA**:
  1. `U2` dan `H3` (`C08`, `C10`) tidak tercapai karena pada `F3`, rata-rata selisih `mse_oracle - mse_bayes = -0,0635` (`-4,19%`, `t = -0,95`, tidak signifikan).
  2. Pada kontrol negatif plasebo (`a = 0`), rata-rata `a_hat_raw = -0,00227` (`t = -0,68`, tak bias di sekitar nol), namun `mse_est - mse_zero = +0,0130` (`t = 19,98 > 3,29`), sehingga `placebo_ok = false`.
- **HIPOTESIS** (berbasis kode `mc.rb` dan `estimators.rb`):
  1. Pada `F3`, kuadratur Gauss–Hermite $M = 20$ titik yang dipakai di loop MC memiliki galat ekor pada $\exp(\gamma_f u)$ saat $w_{\bullet}$ besar dan $\kappa = 0{,}5$ (sejalan dengan `err16 = 2,61e-4` di `A7`), sehingga menaikkan sedikit varians estimator Bayes.
  2. Pada plasebo `a = 0`, pemangkasan `a_hat = [0, a_hat_raw].max` membuang bagian negatif (~50% replikasi) sambil mempertahankan bagian positif (~50% replikasi), sehingga $Z_{\text{hat}} > 0$ aktif sekitar separuh waktu dan menambah varians estimasi di atas kredibilitas nol ($\bar{X}_w$).
- **BATAS MODEL**: Seluruh data dan parameter adalah asumsi sintetis; tidak menggambarkan portofolio asuransi dunia nyata dan tidak dapat dijadikan tarif aktuaria.

## 9. Landasan Teori (`28` Butir Berbasis Kode Nyata)

1. **Premi kredibilitas linier**: kombinasi cembung $Z_i \bar{X}_{i,w} + (1 - Z_i)\hat{\mu}$ di `Estimators.buhlmann_straub` (`estimators.rb`).
2. **Faktor kredibilitas Bühlmann–Straub**: $Z_i = w_{i\bullet}/(w_{i\bullet} + \kappa)$ di `Estimators.oracle_credibility` (`estimators.rb`).
3. **Varians dalam-kontrak $s^2$**: estimator tak bias tertimbang bobot $\hat{s}^2$ di `Estimators.buhlmann_straub` (`estimators.rb`).
4. **Varians antar-kontrak $a$**: estimator tak bias $\hat{a}_{\text{raw}}$ memakai pembagi $c_w = w_{\bullet\bullet} - \sum w_{i\bullet}^2/w_{\bullet\bullet}$ di `Estimators.buhlmann_straub` (`estimators.rb`).
5. **Pemangkasan non-negatif $\hat{a}$**: $\max(0, \hat{a}_{\text{raw}})$ dan pencatatan frekuensi pemangkasan di `MC.run_cell` (`mc.rb`).
6. **Rata-rata kolektif tertimbang kredibilitas**: $\hat{\mu}_{\text{cred}} = \sum Z_i \bar{X}_{i,w} / \sum Z_i$ di `Estimators.buhlmann_straub` (`estimators.rb`).
7. **Sifat saldo kredibilitas**: $\sum w_{i\bullet} P_i = \sum w_{i\bullet} \bar{X}_{i,w}$ dibuktikan di `Anchors.run_all` (`anchors.rb`, `A4`).
8. **Konjugasi Normal–Normal (`F1`)**: kesetaraan eksak rata-rata posterior dan kredibilitas orakel di `Bayes.f1_posterior_mean` (`bayes.rb`).
9. **Konjugasi Poisson–Gamma (`F2`)**: posterior $(\alpha + N_i)/(\beta + w_{i\bullet})$ identik dengan kredibilitas di `Bayes.f2_posterior_mean` (`bayes.rb`).
10. **Model majemuk Poisson–Lognormal (`F3`)**: faktor laten bersama $U_i \sim N(0,1)$ di `Model.simulate_portfolio` (`model.rb`).
11. **Fungsi pembangkit momen (MGF) Normal**: penurunan eksak $\mu_0, s^2, a$ pada `F3` di `Model.f3_structural_params` (`model.rb`).
12. **Statistik cukup `F3`**: reduksi $(N_i, \sum \log Y, \sum (\log Y)^2)$ untuk evaluasi likelihood di `Bayes.f3_posterior_mean_quad` (`bayes.rb`).
13. **Kuadratur Gauss–Hermite**: simpul dan bobot ortonormal di `Quad.gauss_hermite_normal` (`quad.rb`).
14. **Integrasi trapesium bersambungan**: pembanding independen pada $[-8, 8]$ di `Quad.trapezoidal_normal` (`quad.rb`).
15. **Optimalitas proyeksi linier $L^2$**: minimum MSE kuadrat di $Z^*$ via enumerasi eksplisit di `Enumerate.bernoulli_5pt_exact` (`enumerate.rb`).
16. **Pencarian *golden-section***: optimisasi bebas turunan 1D di `Special.golden_section_min` (`special.rb`).
17. **Bühlmann klasik tanpa bobot**: kasus khusus $w_{ij} \equiv 1$ di `Estimators.unweighted_buhlmann` (`estimators.rb`).
18. **Invariansi permutasi kontrak dan periode**: diuji di `Anchors.run_all` (`anchors.rb`, `A6`).
19. **Ekuivariansi lokasi dan skala kerugian**: $P(aX + b) = aP(X) + b$ di `Anchors.run_all` (`anchors.rb`, `A6`).
20. **Invariansi penskalaan bobot**: $w \mapsto \lambda w$ disertai $s^2 \mapsto \lambda s^2$ mempertahankan $Z_i$ di `Anchors.run_all` (`anchors.rb`, `A6`).
21. **Common Random Numbers (CRN)**: pembangkitan portofolio tunggal untuk membandingkan 7 pengali $c$ dan 6 estimator di `MC.run_cell` (`mc.rb`).
22. **Generator `SplitMix64` & `xoshiro256++`**: PRNG deterministik 64-bit termasker di `RNG::Xoshiro256PlusPlus` (`rng.rb`).
23. **Transformasi Box–Muller**: pembangkit Normal baku di `RNG::Xoshiro256PlusPlus#normal` (`rng.rb`).
24. **Metode Marsaglia–Tsang**: pembangkit Gamma untuk bobot dan prior `F2` di `RNG::Xoshiro256PlusPlus#gamma` (`rng.rb`).
25. **Hash FNV-1a 64-bit**: checksum deterministik lintas worker di `RNG.fnv1a_64` (`rng.rb`) dan `MC.checksum_results` (`mc.rb`).
26. **Koreksi multiplisitas Bonferroni**: ambang $z_{\text{crit}} = 3{,}290527$ ($m=10, \alpha=0{,}01$) di `Stats.evaluate_unique_and_hypotheses` (`stats.rb`).
27. **Lantai galat baku `SE >= 1e-12`**: pencegahan $t$-stat semu di `Special.mean_se` (`special.rb`).
28. **Paralelisme deterministik `Process.fork`**: agregasi berurut `cell_id` via pipa di `MC.run_grid_parallel` (`mc.rb`).

## 10. Kesimpulan dan Deviasi

- **Kesimpulan**: Seluruh 7 jangkar eksak (`A1`–`A7`), determinisme dual *full run*, paritas worker `1/2/4/8`, `U1`, `U3`, `H1`, dan `H2` tercapai (`12/14` `tercapai`, `1/14` `sebagian`, `1/14` `belum tercapai`).
- **Deviasi**: Tidak ada penyimpangan terhadap `UMM`, `QNT`, atau `RB`. Satu-satunya penyesuaian pasca-*full run* yang hanya menyentuh format visual adalah pelolosan `&lt;=` pada judul SVG `fig_07`–`fig_09` di `svg.rb` agar XML valid tanpa mengubah nilai numerik simulasi maupun `grid_checksum_fnv1a`/`csv_checksum_fnv1a`.

## 11. Referensi dan Jejak Artefak

- Sumber teori eksternal: Bühlmann & Straub (1970), *Glaubwürdigkeit für Schadensätze*; Klugman, Panjer & Willmot, *Loss Models*.
- Artefak lokal: [SPEC.md](../../projects/ruby/day018h_eranos_credibility/SPEC.md), [results.json](../../outputs/day018h/results.json), [grid_results.csv](../../outputs/day018h/grid_results.csv), [gallery.html](../../outputs/day018h/gallery.html), dan [test_selftest.rb](../../projects/ruby/day018h_eranos_credibility/test/test_selftest.rb).
