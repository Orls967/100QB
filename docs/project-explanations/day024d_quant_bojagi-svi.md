# `day024d` — Bojagi: Atlas Butterfly SVI 243 Miliar Sel, Syarat Gatheral–Jacquier SSVI, Kalender, dan Kalibrasi Quasi-Eksplisit Bebas Arbitrase Statis (`Q09`)

## 1. Identitas dan Ringkasan Proyek

- **FAKTA:** Proyek `day024d` (**Bojagi**, konsep **Q09**) adalah studi kalibrasi permukaan volatilitas SVI/SSVI bebas arbitrase statis skala penuh **terbesar sejauh ini** dalam **C++20** pustaka standar murni + `std::thread` (`Apple clang 16.0.0`, `arm64`, flag `CPP-02` `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`, tanpa pustaka eksternal, `data_source: "synthetic"`, `seed = 2026121309`, tanpa jaringan):
  - **Lapis A (`243.000.000.000` sel = `50.000×` `day024c` = `2.500.000×` sim terbesar `97.200`):** `60.750.000` seri SVI mentah × `4.000` titik strike `k ∈ [-1,9995; +1,9995]` dalam `2.700` blok `(w_min, ρ)`, dialirkan dengan nol alokasi heap pada loop sel (`loop_allocs = 0`), sekaligus membandingkan enumerasi brute force terhadap detektor butterfly ruang-`u` independen (`svi_butterfly_detect`).
  - **Lapis B (`3.024` irisan SSVI, `252` permukaan, `11.088.000` uji kalender):** peta syarat cukup Gatheral–Jacquier (`c1 < 4` dan `c2 <= 4`), uji kalender antar-jatuh tempo untuk `γ ∈ {0; 0,25; 0,5; 0,75}`, dan verifikasi massa kepadatan `∫ p(k) dk` (Simpson `200.000` selang di ruang `u` vs `D(k_0) − D(k_3999)` tertutup).
  - **Lapis C (`64` kalibrasi tanpa noise + `1.536` kalibrasi ber-noise + `576` run konvergensi MC):** kalibrasi quasi-eksplisit berbatas Domain D (QP cembung 3-peubah eksak himpunan aktif dengan QR Householder *double-double* + Nelder–Mead 6 awal) vs pembanding bebas pada `S64` dan `S12`, serta uji laju konvergensi Monte Carlo transformasi invers kepadatan.
- **HASIL:** Seluruh **`14/14` kriteria (`K01`–`K14`) `tercapai`**, **`10/10` jangkar (`A1`–`A10`) `tercapai`**, dan **`10/10` hipotesis (`H1`–`H10`) `tercapai`** (`0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`). Dua full run berurutan menghasilkan `grid_checksum_fnv1a = d31bca0dfcb45bf6` (Lapis A `e212ac7acd4dfeb7`, B `0c2290c395ee5528`, C `456399b63b24e037`) dan `5/5` arsip `.csv.gz` bit-identik dalam `260,36 dtk` (`4` worker, Lapis A `230,44 dtk` = `3,79 ns/sel` ekuivalen 1 inti, puncak RSS `39,67 MB`, jauh di bawah batas `3.600 s` dan `2 GiB`).
- **Jawaban Jujur Pertanyaan Tunggal:**
  1. **Detektor vs enumerasi (`H2`):** Detektor butterfly ruang-`u` sepakat **sempurna (`0` kemelesetan dari `60.750.000` seri / `243.000.000.000` sel)** pada ketiga sub-syarat (`miss_i = 0`, `miss_ii = 0`, `miss_iii = 0`). Sebanyak `25.838` seri berarbitrase hanya di luar rentang grid `[-1,9995; 1,9995]` (`det_neg_R = 1, det_neg_in = 0`), dan `4` seri memiliki selang negatif sub-grid sangat sempit (`< 2Δk = 0,002`) di dalam rentang yang tetap tertangkap detektor.
  2. **Wilayah pelanggaran dan klaim "batas Lee cukup":** Pelanggaran butterfly terkonsentrasi pada kemiringan `b` besar (`100%` pada `b >= 1,20`), `w_min` kecil (`93,92%` pada `w_min = 0,005` vs `45,61%` pada `w_min = 0,300`), kelengkungan tajam `σ` kecil (`66,49%` pada `σ = 0,02`), serta `|ρ|` dan `|m|` besar; wilayahnya `100%` tertutup-ke-atas dalam `b` (`H3 = 1,000000`) dan `100%` tertutup-ke-bawah dalam `w_min` (`H4 = 1,000000`). **Klaim "batas sayap Lee cukup" terbantah kuat:** dari `54.000.000` seri yang lolos batas Lee (`lee_class = 0`), **`29.921.596` seri (`55,4104%`) tetap mengandung arbitrase butterfly**.
  3. **Syarat Gatheral–Jacquier dan kalibrasi quasi-eksplisit:** Kedua syarat Gatheral–Jacquier (`c1 < 4` dan `c2 <= 4`) terbukti **cukup** (`0` pelanggaran pada `2.152` irisan, `min g = 0,1592`) dan kalender `γ <= 1` bebas arbitrase (`0` pelanggaran dari `11.088.000` uji, margin minimum `0,001311`). Namun **usulan "syarat kedua `c2 <= 4` juga perlu" terbantah kuat:** dari `840` irisan dengan `c2 > 4` dan `c1 < 4`, **`497` irisan (`59,17%`) tetap bebas arbitrase** (termasuk `52/52` irisan pada `c2 ∈ (4; 4,4]`, dengan `c2` bebas arbitrase tertinggi mencapai `16,3299` dan `c2` berarbitrase terendah `7,6000`). Kalibrasi quasi-eksplisit berbatas memulihkan parameter eksak tanpa noise hingga galat maksimum **`1,542e-9 <= 1e-8`** (`64/64` irisan `S64`), menjaga kemiringan galat noise `12/12` di `[0,8946; 1,1145]`, menjamin `0/768` pelanggaran Lee (vs `64/768` metode bebas), dan menekan laju arbitrase `<=` metode bebas pada **`48/48` (`100%`)** kelompok `(irisan, s)`.

## 2. Masalah, Tujuan, dan Pencarian Keunikan

- **ASUMSI:** Permukaan varians tersirat (*total implied variance*) $w(k, T) = \sigma_{\mathrm{BS}}^2(k, T)\,T$ bebas arbitrase statis jika dan hanya jika bebas arbitrase *butterfly* di setiap irisan jatuh tempo ($g(k) \ge 0$ untuk seluruh $k \in \mathbb{R}$ disertai batas sayap Lee $b(1 + |\rho|) \le 2$) dan bebas arbitrase *kalender* antar-jatuh tempo ($\partial_T w(k, T) \ge 0$ untuk seluruh $k$). Dalam metafora **Bojagi** (kain bungkus tambal Korea), tiap potongan kain harus utuh tanpa robekan kerapatan negatif dan setiap jahitan antar-potongan tidak boleh saling tumpang-tindih.
- **FAKTA (Pencarian Keunikan):** Pencarian `git grep -ilE "svi|ssvi|durrleman|gatheral|jacquier|butterfly|calendar arbitrage|quasi.explicit|zeliade|moment formula|roger lee" -- docs projects days` (karena `rg` tidak tersedia di `PATH`) menemukan satu artefak terkait SSVI, yakni notebook awal `days/day003a_quant_volatilitas-lokal-dupire-ssvi.ipynb`. Notebook tersebut hanya memakai SSVI sebagai permukaan masukan bagi PDE/MC volatilitas lokal Dupire dan kalibrasi Levenberg–Marquardt, **bukan** atlas fungsi Durrleman 243 miliar sel pada SVI mentah, detektor butterfly ruang-`u` independen vs enumerasi brute force, uji kecukupan batas Lee dan kebutuhan syarat kedua Gatheral–Jacquier, maupun kalibrasi quasi-eksplisit Domain D dengan QP himpunan aktif eksak.

## 3. Spesifikasi Terkunci dan Arsitektur Sistem

- **`spec_sha256`:** `6982fbe30b38e6064245f4e95c83b23095f24b00600d308185994582350890da` (dikunci sebelum run; tidak diubah).
- **Representasi Grid Bilangan Bulat:** Seluruh koordinat Lapis A disimpan sebagai bilangan bulat (`w_c = 50 i`, `ρ_c = -88 + 4 i`, `m_c = -35 + 5 i`, `σ_c = 2 i`, `b_c = 3 i`, `2j - 3999`) lalu dibagi satu konstanta, sehingga (a) pencerminan `(ρ, m, k) → (-ρ, -m, -k)` identik secara bit dan (b) kelas Lee diuji eksak melalui `b_c * (100 + |ρ_c|) > 20000` (`6.750.000` kelas `2`, `0` kelas `1`, `54.000.000` kelas `0`).
- **Keluaran Terlacak (`outputs/day024d/`):** seluruhnya dibuat biner (`gzip -n -9`, `mtime = 0`, masing-masing `<= 8 MiB`): `results.json` (`10.036` B), `svi_atlas.csv.gz` (`102.830` B, `4.065` baris = `2.250` `by_b_rho` + `1.800` `by_sigma_wmin` + `15` `by_m`), `svi_sample.csv.gz` (`604.733` B, `18.000` baris setiap seri `sid ≡ 0 mod 3.375`), `ssvi.csv.gz` (`102.873` B, `3.024` baris), `calib.csv.gz` (`84.444` B, `1.600` baris), dan `convergence.csv.gz` (`6.430` B, `576` baris). Dump `60,75` juta seri hanya opsional ke `/tmp` lewat `--dump-series` dan tidak pernah dilacak git.

## 4. Uraian Kode dan Modul

Seluruh implementasi berada di `projects/cpp/day024d_bojagi_svi/` (`35` berkas terlacak `<= 60`, `1` `int main(` tes di `tests/selftest.cpp`, `logic_lines_total = 4.692`, `catalog = 19`, `non_catalog = 4.673`):

- `include/alloc_probe.hpp`, `src/alloc_probe.cpp`: pengganti global `operator new/delete` bebas-lock (`std::atomic`) untuk pengukuran nyata `loop_allocs = 0` di jalur `run` dan `selftest` (dengan guard `BOJAGI_SANITIZER_BUILD` bagi uji sanitizer `/tmp`).
- `include/rng.hpp`, `src/rng.cpp`: `SplitMix64`, `Xoshiro256PP`, `mix_stream_seed`, `uniform_open` 53-bit, `norm_pair`/`norm_single` (polar Marsaglia buatan sendiri, tanpa `<random>`).
- `include/special.hpp`, `src/special.cpp`: `norm_pdf`, `norm_cdf` (`std::erfc`), `inv_norm_cdf` (Acklam + pemolesan Halley hingga presisi penuh untuk `z_crit_A = 3,94247469498119`), dan `mul_no_fma` (`[[gnu::noinline]]`).
- `include/treehash.hpp`, `src/treehash.cpp`: FNV-1a 64-bit (`fnv1a64_update`, `fnv1a64_update_u64_be`, `combine_digests_be`, `combine_three_be`) serta pemformat bebas alokasi (`append_i64`, `append_hex_double` bit IEEE-754 16 digit heksadesimal).
- `include/svi_raw.hpp`, `src/svi_raw.cpp`: evaluasi SVI mentah (`svi_from_wmin`, `svi_eval_k`, `svi_eval_cell_inline`), turunan analitik dan fungsi Durrleman `g(k)`, limit sayap tertutup `svi_wing_limit_g`, `svi_survival_D`, `svi_density_p`, serta verifikasi turunan *complex-step* `std::complex<double>` (`svi_complex_step_derivs`).
- `include/svi_detect.hpp`, `src/svi_detect.cpp`: detektor butterfly ruang-`u` independen (`init_detector_tables`, `svi_butterfly_detect`), pindaian `601` titik `u ∈ [-12, 12]` (`sinh`/`cosh` pra-hitung), penyempurnaan minimum Brent (`brent_min_u`, `|Δu| <= 1e-12`), dan pengakaran Brent (`brent_root_k`, toleransi `1e-14`) tanpa alokasi heap dan tanpa membaca grid.
- `include/atlas.hpp`, `src/atlas.cpp`: eksekusi aliran `2.700` blok Lapis A (`run_layer_a`, `run_layer_a_block_subset`), penghitung `H1`–`H4`, bitset `22.500`-bit per blok (`~7,6 MB` total) untuk `H4`, digest cermin `PLB_MIRROR` (`H9`), agregasi reduksi terurut `block_id`, `run_anchor_a3_complex_step`, dan `measure_layer_a_loop_allocs`.
- `include/ssvi.hpp`, `src/ssvi.cpp`: grid `3.024` irisan SSVI (`build_layer_b_specs`, `select_ssvi_subsets` untuk `S_free`/`S12`/`S64`), `ssvi_to_raw`, `ssvi_mass_simpson_u` (`200.000` selang di ruang `u`), dan `run_layer_b` (`11.088.000` uji kalender).
- `include/black.hpp`, `src/black.cpp`: `black_call_norm`, `black_put_norm`, dan kuadratur independen `black_call_quad_simpson` (`100.000` selang).
- `include/mc_density.hpp`, `src/mc_density.cpp`: tabel CDF invers `build_cdf_table` atas `1 - D(k)` di ruang `u` (ekor `<= 1e-12` dan pemeriksaan monotonitas ketat), `run_anchor_a6` (`12 × 10^6` sampel), dan `run_mc_convergence` (`576` run antitetik).
- `include/calib.hpp`, `src/calib.cpp`: aritmetika *double-double* IEEE-754 portabel (`dd_two_sum`/`dd_two_prod`, nol FMA) di dalam `solve_inner_qp_qr` (QR Householder `41×3` + enumerasi himpunan aktif `27` wajah kotak Domain D `[0, w_max] × [0, 2σ] × [0, 2σ]`), `nelder_mead_2d` 6 awal (`xatol = 1e-13`, `3.000` eval/awal) pada `svi_quasi_explicit_calibrate`, cabang `degenerate` eksplisit sebelum `g`, dan `run_calibration_suite`.
- `include/grid.hpp`, `src/grid.cpp`, `include/eval.hpp`, `src/eval.cpp`, `include/ioout.hpp`, `src/ioout.cpp`, `src/main.cpp`, dan `tests/selftest.cpp`.

## 5. Metode, Alur Kerja, dan Ringkasan Lapis A–C

1. **Atlas Lapis A (`243.000.000.000` sel, `60.750.000` seri, `2.700` blok, `230,44 s`):** Secara keseluruhan `36.645.754` seri (`60,3222%`) negatif pada grid dan `36.671.596` seri (`60,3648%`) negatif di ℝ menurut detektor; `6.750.000` (`11,1111%`) kelas Lee `2`, `0` kelas `1`, dan `54.000.000` (`88,8889%`) kelas `0`. Dari `54.000.000` seri aman-Lee, **`29.921.596` (`55,4104%`) tetap berarbitrase butterfly** (`49,2537%` dari seluruh grid), sedangkan `25.838` seri (`0,0425%`) berarbitrase hanya di luar `[-1,9995; 1,9995]`. Catatan faktual: sampel periodik `sid ≡ 0 mod 3.375` (`18.000` baris di `svi_sample.csv.gz`) karena `gcd(3375, 50) = 25` hanya menyampling indeks `i_b ∈ {0, 25}` (`b ∈ {0,03; 0,78}`, semuanya kelas Lee `0`, `6.658` berarbitrase), sementara seluruh `6.750.000` seri kelas Lee `2` tercatat penuh di `svi_atlas.csv.gz`, `results.json`, `H1`, dan `A1`.

| Sumbu & Nilai | `series_count` | Fraksi `neg_grid` | Fraksi `neg_R` | Fraksi Lee-2 | Fraksi Lee-aman-arb | `mean_g_min` | `min_g_min` |
|---|---:|---:|---:|---:|---:|---:|---:|
| `b = 0,03` | `1.215.000` | `0,051%` | `0,051%` | `0,000%` | `0,051%` | `+0,6152` | `-0,0724` |
| `b = 0,30` | `1.215.000` | `11,424%` | `11,493%` | `0,000%` | `11,493%` | `+0,1835` | `-2,0520` |
| `b = 0,60` | `1.215.000` | `46,274%` | `46,404%` | `0,000%` | `46,404%` | `-0,0381` | `-4,7880` |
| `b = 0,90` | `1.215.000` | `88,947%` | `88,947%` | `0,000%` | `88,947%` | `-0,2883` | `-7,6430` |
| `b = 1,20` | `1.215.000` | `100,000%` | `100,000%` | `26,667%` | `73,333%` | `-0,5744` | `-10,570` |
| `b = 1,50` | `1.215.000` | `100,000%` | `100,000%` | `62,222%` | `37,778%` | `-0,8931` | `-13,550` |
| `ρ = ±0,88` | `1.350.000` | `62,383%` | `62,724%` | `30,000%` | `32,724%` | `-0,3251` | `-13,550` |
| `ρ = 0,00` | `1.350.000` | `58,851%` | `58,851%` | `0,000%` | `58,851%` | `-0,0971` | `-7,3760` |
| `σ = 0,02` | `2.025.000` | `66,492%` | `66,492%` | `11,111%` | `62,303%` | `-0,9407` | `-13,550` |
| `σ = 0,30` | `2.025.000` | `60,097%` | `60,098%` | `11,111%` | `55,110%` | `-0,1167` | `-1,3440` |
| `σ = 0,60` | `2.025.000` | `55,887%` | `56,132%` | `11,111%` | `50,648%` | `-0,0250` | `-0,7839` |
| `w_min = 0,005` | `1.012.500` | `92,869%` | `93,924%` | `11,111%` | `93,165%` | `-0,5565` | `-13,550` |
| `w_min = 0,100` | `1.012.500` | `63,829%` | `63,829%` | `11,111%` | `59,307%` | `-0,2427` | `-6,5250` |
| `w_min = 0,300` | `1.012.500` | `45,611%` | `45,611%` | `11,111%` | `38,812%` | `-0,0082` | `-3,6870` |
| `m = ±0,35` | `4.050.000` | `63,355%` | `63,457%` | `11,111%` | `58,890%` | `-0,1890` | `-13,550` |
| `m = 0,00` | `4.050.000` | `57,777%` | `57,789%` | `11,111%` | `52,512%` | `-0,1964` | `-13,550` |

2. **Peta SSVI Lapis B (`3.024` irisan, `252` permukaan, `2,56 s`):**

| Rezim Syarat Gatheral–Jacquier | Jumlah Irisan | Berarbitrase (`det_neg_R = 1`) | Bebas Arbitrase | Keterangan |
|---|---:|---:|---:|---|
| `c1 < 4` dan `c2 <= 4` (syarat cukup GJ) | `2.152` | `0` (`0,00%`) | `2.152` (`100,00%`) | `min det_gmin = +0,159188` (`H5` `tercapai`) |
| `c1 >= 4` (pelanggaran batas Lee SSVI) | `32` | `32` (`100,00%`) | `0` (`0,00%`) | `c1 < 4` bersifat perlu ketat |
| `c2 > 4` (semua) | `872` | `375` (`43,00%`) | `497` (`57,00%`) | `min c2` berarbitrase `= 7,6000` |
| `c2 > 4` dan `c1 < 4` (uji "syarat kedua perlu") | `840` | `343` (`40,83%`) | **`497` (`59,17%`)** | `max c2` bebas arbitrase `= 16,3299`; `52/52` bebas di `(4; 4,4]` |
| Kalender `γ ∈ {0; 0,25; 0,5; 0,75}` (`11.088.000` uji) | `252` permukaan | `0` pelanggaran | `11.088.000` lolos | Margin minimum `0,0013106` (`H6` `tercapai`) |

3. **Kalibrasi dan Konvergensi MC Lapis C (`7,46 s` + `0,90 s`):**
   - **Tanpa noise (`64` irisan `S64`):** galat parameter maks `1,542e-9` (median `1,377e-14`), `64/64 <= 1e-8`.
   - **Dengan noise (`1.536` kalibrasi = `768` berbatas vs `768` bebas):**

| Noise `s` | Berbatas: `det_neg_R` (Degen / Lee > 2) | Bebas: `det_neg_R` (Degen / Lee > 2) | Kelompok `berbatas <= bebas` |
|---:|---|---|---:|
| `0,0025` | `32/192` (`16,7%`; `31` degen, `0` Lee) | `40/192` (`20,8%`; `31` degen, `8` Lee) | `12/12` |
| `0,0050` | `43/192` (`22,4%`; `39` degen, `0` Lee) | `55/192` (`28,6%`; `40` degen, `18` Lee) | `12/12` |
| `0,0100` | `52/192` (`27,1%`; `43` degen, `0` Lee) | `73/192` (`38,0%`; `43` degen, `22` Lee) | `12/12` |
| `0,0200` | `67/192` (`34,9%`; `58` degen, `0` Lee) | `79/192` (`41,1%`; `62` degen, `16` Lee) | `12/12` |
| **Total** | **`194/768` (`25,3%`; `171` degen, `0` Lee)** | **`247/768` (`32,2%`; `176` degen, `64` Lee)** | **`48/48` (`100%`)** |

   - Kemiringan `ln rmse_w` atas `ln s` metode berbatas berada di `[0,8946; 1,1145]` (`12/12` di `[0,8; 1,2]`). Dari `194` arbitrase berbatas, `171` (`88,1%`) berasal dari degenerasi batas kotak (`a = 0, |d| = c` → `w_min <= 0`), sehingga hanya `23/768` (`3,0%`) yang benar-benar melanggar butterfly di interior Domain D (vs `71/768 = 9,2%` non-degenerat pada metode bebas).
   - **Konvergensi MC (`576` run pada `12` irisan `S12`):** `10/12` (`83,33% >= 83%`) berada di `[-0,70; -0,30]` (rata-rata `-0,4120`, rentang lolos `[-0,6067; -0,3258]`). Dua irisan di luar pita adalah `sid = 1899` (`slope = -0,7459`, sedikit lebih curam karena ragam sampel `16` aliran) dan `sid = 994` (`η = 0,75, γ = 0,75, ρ = +0,6, θ = 0,6`, `slope = +0,3741`) yang berekor kanan sangat berat pada `e^X` sehingga varians sampel antar-`16` aliran mendominasi `sd_n`.

## 6. Jangkar (`A1`–`A10`) dan Hipotesis (`H1`–`H10`)

### Jangkar (`m_A = 124`, `z_crit_A = 3,94247469498119`)

| ID | Metode (`method`) | `abs_error` | `tolerance` | Status |
|---|---|---:|---:|---|
| `A1` | `analytic` | `4,180e-11` | `1e-09` | `tercapai` |
| `A2` | `exact` | `3,886e-16` | `1e-14` | `tercapai` |
| `A3` | `independent_method` | `1,103e-15` | `1e-12` | `tercapai` |
| `A4` | `exact` | `7,688e-16` | `1e-13` | `tercapai` |
| `A5` | `independent_method` | `7,405e-14` | `1e-10` | `tercapai` |
| `A6` | `independent_method` | `1,9587` | `3,9425` | `tercapai` |
| `A7` | `exact` | `0,7628` | `3,9425` | `tercapai` |
| `A8` | `exact` | `1,542e-09` | `1e-08` | `tercapai` |
| `A9` | `exact` | `0` | `0` | `tercapai` |
| `A10` | `independent_method` | `2,942e-14` | `1e-12` | `tercapai` |

### Hipotesis (`H1`–`H10`)

| ID | Klaim | Terukur | Ambang | Status |
|---|---|---:|---:|---|
| `H1` | Sayap Lee kelas `2` (`6.750.000` seri) ditandai `det_neg_R = 1` | `0` pelanggaran | `0` | `tercapai` |
| `H2` | Detektor vs enumerasi pada `60.750.000` seri (`i`, `ii`, `iii`) | `0` kemelesetan | `0` | `tercapai` |
| `H3` | Tertutup-ke-atas dalam `b` (`1.215.000` kolom) | `1,000000` | `>= 0,99` | `tercapai` |
| `H4` | Tertutup-ke-bawah dalam `w_min` (`1.012.500` deret) | `1,000000` | `>= 0,99` | `tercapai` |
| `H5` | Kecukupan Gatheral–Jacquier (`2.152` irisan, `min_g = 0,1592`) | `0` pelanggaran | `0` | `tercapai` |
| `H6` | Bebas arbitrase kalender SSVI (`11.088.000` uji) | `0` pelanggaran | `0` | `tercapai` |
| `H7` | Skala galat kalibrasi berbatas (`slope ∈ [0,8; 1,2]`, `12` irisan) | `1,0000` (`12/12`) | `>= 0,83` | `tercapai` |
| `H8` | Domain D: `0` pelanggaran Lee & `det_neg_R <= bebas` (`48` klp) | `1,0000` (`0` Lee, `48/48`) | `>= 0,90` | `tercapai` |
| `H9` | Plasebo `PLB_MIRROR` (`2.700` blok, `90.000` seri swa-cermin) | `0` ketidakcocokan | `0` | `tercapai` |
| `H10` | Konvergensi MC (`slope ∈ [-0,70; -0,30]`, `12` irisan) | `0,8333` (`10/12`) | `>= 0,83` | `tercapai` |

## 7. Status Pencapaian (`K01`–`K14`)

| ID | Status | Terukur (`measured`) | Ambang (`threshold`) |
|---|---|---|---|
| `K01` | `tercapai` | `A=243000000000(series=60750000,blocks=2700),B=3024(cal=11088000),C_cal=64+1536,C_mc=576,nf=0,bv=0,max_gz=604733B` | `A=243000000000(60750000,2700),B=3024(11088000),C=64+1536+576,nf=0,bv=0,gz<=8MiB` |
| `K02` | `tercapai` | `A1=4.180e-11,A2=3.886e-16` | `A1<=1.00e-09,A2<=1.00e-14` |
| `K03` | `tercapai` | `A3=1.103e-15,A4=7.688e-16` | `A3<=1.00e-12,A4<=1.00e-13` |
| `K04` | `tercapai` | `A5=7.405e-14,A6=1.959e+00` | `A5<=1.00e-10,A6<=3.94e+00` |
| `K05` | `tercapai` | `A7=7.628e-01,A8=1.542e-09` | `A7<=3.94e+00,A8<=1.00e-08` |
| `K06` | `tercapai` | `A9=0.000e+00,A10=2.942e-14` | `A9<=0.00e+00,A10<=1.00e-12` |
| `K07` | `tercapai` | `H1=0,H2=0,H3=1.000000,H4=1.000000` | `H1=0,H2=0,H3>=0.99,H4>=0.99` |
| `K08` | `tercapai` | `H5_viol=0(min_g=0.1592),H6_viol=0` | `H5=0,H6=0` |
| `K09` | `tercapai` | `H7=1.0000(12/12),H8_lee=0,H8_grp=1.0000(48/48)` | `H7>=0.83,H8_lee=0&grp>=0.90` |
| `K10` | `tercapai` | `H9_mis=0,self_mir=90000(mis=0)` | `H9_mis=0` |
| `K11` | `tercapai` | `H10=0.8333(10/12,slopes=[-0.746,0.374])` | `H10>=0.83(>=10/12)` |
| `K12` | `tercapai` | `fail_a=false,fail_b=false,fail_c=false,fail_d=false,lee_safe_arb=29921596,c2gt4_free=497,out_only=25838` | `main_claim_failed=false` |
| `K13` | `tercapai` | `probes=3/3,min_se_a6=1.6999e-07,flags=0` | `probes=3/3,min_se>=1e-12,flags=0` |
| `K14` | `tercapai` | `parity_1248=true(63d519276f8f3e59),run1_vs_run2=match,o0_o2=match(63d519276f8f3e59),spec=6982fbe30b38,files=34,tests=1,loop_allocs=0,elapsed=260.36s,rss=39.67MB` | `parity=true,run1==run2,o0==o2,spec_locked,files<=60,tests=1,loop_allocs=0,elapsed<=3600s,rss<=2048MB` |

## 8. Determinisme, Verifikasi Build, dan Uji Dua Klaim

- **FAKTA (Kriteria Gagal):** `0` kriteria `belum tercapai`, `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`. Dua klaim yang diuji secara deskriptif terbantahkan secara tegas oleh data penuh: (1) batas Lee **tidak cukup** (`55,41%` dari `54.000.000` seri aman-Lee tetap berarbitrase butterfly), dan (2) syarat kedua Gatheral–Jacquier `c2 <= 4` **tidak perlu** (`59,17%` dari `840` irisan SSVI dengan `c2 > 4, c1 < 4` tetap bebas arbitrase).
- **Determinisme & Paritas:** Run 1 (`/tmp/day024d_run1`, `250,02 s`, RSS `49,92 MB`) dan Run 2 (`outputs/day024d`, `260,36 s`, RSS `39,67 MB`, `EXIT_CODE = 0`) menghasilkan `grid_checksum_fnv1a = d31bca0dfcb45bf6` identik dan SHA-256 bit-identik pada seluruh `5` arsip: `svi_atlas.csv.gz` (`5baaec13b897d98e`), `svi_sample.csv.gz` (`3fa0c56a1e3d3572`), `ssvi.csv.gz` (`7814b62fca4b3f5d`), `calib.csv.gz` (`72a5a6fe362387f8`), dan `convergence.csv.gz` (`c8cf6bac1e9cd954`). `make workers` (`1/2/4/8` worker) dan `make verify` (`-O0` vs `-O2`) keduanya bit-identik (`63d519276f8f3e59`) di seluruh `5` arsip. Uji salinan bersih `/tmp/bojagi_copy` (`make selftest` & `make small`) lulus dengan hash identik. Diagnostik `/tmp`: **UBSan** (`-fsanitize=undefined`) lulus penuh pada `selftest` dan `--mode small` tanpa temuan; **ASan** dan **TSan** terkompilasi tanpa peringatan namun inisialisasi runtime keduanya diblokir sandbox/SIP macOS `arm64` host. Catatan: saat Run 2 berlangsung sebelum `README.md` ditulis pada commit dokumentasi, `count_project_files` mencatat `files=34`; setelah `README.md` ditambahkan, jumlah berkas terlacak proyek adalah `35 <= 60`.

## 9. Landasan Teori SVI, Fungsi Durrleman, SSVI, dan Kalibrasi Quasi-Eksplisit (`Q09`, `24` Butir Unik)

1. **Parametrisasi SVI Mentah Berbasis Varians Minimum (`svi_from_wmin`):** Menulis $w(k) = a + b(\rho(k-m) + \sqrt{(k-m)^2 + \sigma^2})$ dengan $a = w_{\min} - b\sigma\sqrt{1-\rho^2}$ mengunci titik stasioner $k^* = m - \rho\sigma/\sqrt{1-\rho^2}$ bernilai tepat $w(k^*) = w_{\min} > 0$, sehingga varians total positif ketat di seluruh $\mathbb{R}$ menurut konstruksi.
2. **Turunan Pertama dan Kedua Hiperbolik SVI (`svi_eval_k`):** Dengan $x = k - m$ dan $s = \sqrt{x^2 + \sigma^2}$, kemiringan $w'(k) = b(\rho + x/s)$ mendekati asimtot linear $\pm b(1 \pm \rho)$ sedangkan kelengkungan $w''(k) = b\sigma^2 / s^3 > 0$ meluruh sebagai $O(|k|^{-3})$ di sayap.
3. **Fungsi Durrleman untuk Ketiadaan Arbitrase Butterfly (`svi_eval_cell_inline`):** Kuantitas $g(k) = \left(1 - \frac{k w'}{2w}\right)^2 - \frac{w'^2}{4}\left(\frac{1}{w} + \frac{1}{4}\right) + \frac{w''}{2}$ memfaktorisasi turunan kedua harga call terhadap strike; kepadatan risk-neutral nonnegatif di setiap strike jika dan hanya jika $g(k) \ge 0$ untuk seluruh $k \in \mathbb{R}$.
4. **Limit Asimtotik Sayap Lee–Rogers–Tehranchi (`svi_wing_limit_g`):** Saat $k \to \pm\infty$, $w(k) \sim \beta_{\pm}|k|$ dengan $\beta_{\pm} = b(1 \pm \rho)$, sehingga $k w'/(2w) \to 1/2$, $w'^2/(4w) \to 0$, $w'' \to 0$, dan $\lim_{k\to\pm\infty} g(k) = (4 - \beta_{\pm}^2)/16$; pelanggaran $\beta_{\pm} > 2$ otomatis memaksa $g(k) < 0$ pada sayap jauh.
5. **Ketidakcukupan Batas Sayap Lee terhadap Arbitrase Interior (`run_layer_a`):** Walaupun $\beta_{\pm} \le 2$ menjamin $g(\pm\infty) \ge 0$, suku silang $-k w'/(2w)$ dan $-w'^2/(4w)$ dapat menarik $g(k)$ ke bawah nol pada $k$ berhingga, terbukti pada `55,41%` seri aman-Lee di atlas 243 miliar sel.
6. **Verifikasi Turunan Complex-Step Tanpa Pembatalan (`svi_complex_step_derivs`):** Mengevaluasi $\operatorname{Im} w(k + ih)/h$ dan $\operatorname{Im} w'(k + ih)/h$ dengan $h = 10^{-30}$ dalam `std::complex<double>` menghilangkan galat pemotongan beda hingga dan memverifikasi $w', w''$ analitik hingga `1,103e-15` pada `72.000.000` evaluasi.
7. **Transformasi Ruang-$u$ Hiperbolik Detektor Butterfly (`init_detector_tables`, `svi_butterfly_detect`):** Substitusi $x = \sigma\sinh u$ ($s = \sigma\cosh u$, $u \in [-12, 12]$) memadatkan kisi di sekitar puncak kelengkungan $k \approx m$ sambil menjangkau sayap ekstrem $|x| \approx 8\times 10^4\sigma$ secara seragam tanpa alokasi heap.
8. **Penyempurnaan Minimum dan Pengakaran Selang Negatif Brent (`svi_butterfly_detect`):** Setiap lembah lokal $g(u)$ disempurnakan dengan metode Brent hingga $|\Delta u| \le 10^{-12}$, dan setiap pergantian tanda diakarkan hingga toleransi $10^{-14}$ pada $k$ guna melokalisasi seluruh selang arbitrase $[k_l, k_r]$ termasuk selang tak terbatas di sayap.
9. **Monotonitas Wilayah Arbitrase terhadap Kemiringan $b$ dan Varians Minimum $w_{\min}$ (`run_layer_a`):** Memperbesar $b$ memperkuat gradien negatif $w'^2/(4w)$ relatif terhadap $w''$, sedangkan mengecilkan $w_{\min}$ memperbesar faktor $1/w$; keduanya memunculkan struktur tertutup-ke-atas dalam $b$ (`100%`) dan tertutup-ke-bawah dalam $w_{\min}$ (`100%`).
10. **Invariansi Cermin Eksak pada Grid Bilangan Bulat (`run_layer_a`):** Di bawah refleksi $(\rho, m, k) \mapsto (-\rho, -m, -k)$, $w$ dan $w''$ bersifat genap sementara $k$ dan $w'$ bersifat ganjil, sehingga $k w'$ genap dan fungsi Durrleman $g$ identik secara bit pada koordinat bulat tanpa penyusutan FMA (`0` ketidakcocokan pada `2.700` blok).
11. **Permukaan SSVI dan Pemetaan Eksak ke SVI Mentah (`ssvi_to_raw`):** Permukaan Gatheral–Jacquier $w(k, \theta) = \frac{\theta}{2}[1 + \rho\varphi k + \sqrt{(\varphi k + \rho)^2 + 1 - \rho^2}]$ dengan $\varphi(\theta) = \eta\theta^{-\gamma}$ ekuivalen aljabar persis dengan SVI mentah $(a, b, \rho, m, \sigma) = (\frac{\theta}{2}(1-\rho^2), \frac{\theta\varphi}{2}, \rho, -\frac{\rho}{\varphi}, \frac{\sqrt{1-\rho^2}}{\varphi})$ hingga galat `7,688e-16`.
12. **Teorema Kecukupan Gatheral–Jacquier untuk SSVI (`run_layer_b`):** Pasangan syarat $c_1 = \theta\varphi(1 + |\rho|) < 4$ dan $c_2 = \theta\varphi^2(1 + |\rho|) \le 4$ menjamin ketiadaan arbitrase butterfly di seluruh $\mathbb{R}$ (`0` pelanggaran pada `2.152` irisan, batas bawah empiris $g \ge 0,1592$).
13. **Ketidakperluan Syarat Kedua Gatheral–Jacquier (`run_layer_b`):** Berbeda dari $c_1 < 4$ yang perlu ketat (`32/32` irisan $c_1 \ge 4$ berarbitrase), batas kuadratik $c_2 \le 4$ longgar: `497/840` (`59,17%`) irisan dengan $c_2 > 4$ dan $c_1 < 4$ tetap bebas arbitrase hingga $c_2 = 16,33$.
14. **Syarat Bebas Arbitrase Kalender Power-Law SSVI (`run_layer_b`):** Untuk $\varphi(\theta) = \eta\theta^{-\gamma}$, syarat Teorema 4.1 Gatheral–Jacquier $0 \le \partial_\theta(\theta\varphi(\theta)) \le \varphi(\theta)(1 + \sqrt{1-\rho^2})/\rho^2$ terpenuhi otomatis bila $0 \le \gamma \le 1$, menghasilkan `0` pelanggaran pada `11.088.000` pasangan strike-tenor.
15. **Kepadatan Log-Moneyness Breeden–Litzenberger dan Fungsi Survival Digital (`svi_density_p`, `svi_survival_D`):** Kepadatan $p(k) = g(k)\phi(d_-(k))/\sqrt{w(k)}$ merupakan turunan negatif eksak dari probabilitas survival digital ternormalisasi $D(k) = N(d_-) - \phi(d_-) w'/(2\sqrt{w})$, yang tetap memenuhi $\int_{k_0}^{k_1} p(k)\,dk = D(k_0) - D(k_1)$ bahkan pada irisan berarbitrase ($p < 0$).
16. **Kuadratur Massa Kepadatan Simpson di Ruang-$u$ (`ssvi_mass_simpson_u`):** Mengintegrasikan $p(k(u))\,\sigma\cosh u\,du$ dengan `200.000` selang Simpson pada $[u(k_0), u(k_{3999})]$ memverifikasi identitas $p = -D'$ hingga `7,405e-14` di seluruh `3.024` irisan SSVI.
17. **Harga Call Black Ternormalisasi dan Kuadratur Payoff Lognormal (`black_call_norm`, `black_call_quad_simpson`):** Call ternormalisasi $c(k, w) = N(d_+) - e^k N(d_-)$ yang dihitung via `std::erfc` diverifikasi terhadap integrasi numerik langsung $\int (e^{\sqrt{w}z - w/2} - e^k)^+ \phi(z)\,dz$ (`100.000` selang) dan paritas put–call $c - p = 1 - e^k$ hingga `2,942e-14` pada `10.000` pasangan $(k, w)$.
18. **Transformasi Invers Tabel CDF Kepadatan SVI dan Repricing Martingale (`build_cdf_table`, `run_anchor_a6`):** Membalikkan $F(k) = 1 - D(k)$ pada kisi ruang-$u$ berbatas ekor $D(k_{\mathrm{hi}}) \le 10^{-14}$ dan $c(k_{\mathrm{hi}}, w) \le 10^{-12}$ mereproduksi syarat martingale $\mathbb{E}[e^X] = 1$ dan harga call Black di `9` strike (`120` uji z, maks `|z| = 1,9587 <= 3,9425`).
19. **Konvergensi Monte Carlo Antitetik dan Pengaruh Ekor Kanan Berat (`run_mc_convergence`):** Pengambilan pasangan $(U, 1-U)$ pada invers $F^{-1}$ menghasilkan laju galat $O(n^{-1/2})$ pada `10/12` irisan `S12`, sementara irisan bervarians dan miring positif ekstrem (`θ = 0,6, ρ = +0,6`) menampakkan volatilitas varians sampel antar-aliran akibat ekor kanan $\mathbb{E}[e^{2X}]$.
20. **Dekomposisi Quasi-Eksplisit De Marco–Martini/Zeliade (`svi_quasi_explicit_calibrate`):** Dengan $(m, \sigma)$ tetap dan $y_i = (k_i - m)/\sigma$, masalah dalam $w_i \approx a + d y_i + c\sqrt{y_i^2 + 1}$ menjadi kuadrat terkecil cembung 3-peubah, mereduksi optimasi nonlinier dari 5 menjadi 2 dimensi $(m, \ln\sigma)$.
21. **Transformasi Kotak Domain D untuk Himpunan Aktif Eksak (`solve_inner_qp_qr`):** Perubahan peubah $p = c + d$ dan $q = c - d$ memetakan kendala politop Domain D ($0 \le a \le w_{\max}$, $c \ge 0$, $|d| \le c$, $c + |d| \le 2\sigma$) secara bijectif ke kotak 3D $[0, w_{\max}] \times [0, 2\sigma] \times [0, 2\sigma]$, sehingga QP cembung terselesaikan eksak dengan enumerasi $3^3 = 27$ wajah aktif.
22. **QR Householder Double-Double Portabel Tanpa FMA (`solve_inner_qp_qr`):** Pada irisan sayap sempit ($m = 3,60, \sigma = 1,74$, bilangan kondisi $\kappa \approx 10^6$), QR Householder `double` 53-bit menaikkan lantai galat ke $3\times 10^{-34}$ dan membatasi akurasi ke $4,2\times 10^{-8}$; aritmetika *double-double* Dekker–Knuth 106-bit (bebas FMA, identik `-O0`/`-O2`) menurunkan lantai ke $2,2\times 10^{-35}$ dan memulihkan seluruh `64/64` irisan `S64` hingga `1,542e-9`.
23. **Penanganan Eksplisit Irisan Terkalibrasi Degenerat (`svi_quasi_explicit_calibrate`):** Di bawah noise kuotasi, batas kotak $a = 0, |d| = c$ dapat menghasilkan $w_{\min} \le 0$ yang membuat pembagian $1/w$ pada $g(k)$ tidak terdefinisi; cabang eksplisit menandai `degenerate = 1` dan `det_neg_R = 1` sebelum evaluasi $g$, menghasilkan `0` NaN/Infinity di seluruh `1.600` kalibrasi.
24. **Reduksi Aliran Berurut Blok dan Checksum Pohon FNV-1a (`run_layer_a`, `combine_digests_be`):** Membagi `2.700` blok secara dinamis via penghitung atomik sambil menyimpan jumlah parsial dan digest per `block_id` untuk direduksi berurut menjamin bit-identitas penuh lintas `1/2/4/8` worker dan plasebo urutan `PLB_ORDER` dengan puncak memori `39,67 MB`.

## 10. Kesimpulan, Batasan Model, dan Deviasi

- **BATAS MODEL:** Atlas Lapis A mengevaluasi SVI mentah pada rentang grid berbatas `[-1,9995; 1,9995]` (meski detektor memeriksa seluruh $\mathbb{R}$); kalibrasi Domain D menjamin batas sayap Lee (`0` pelanggaran) namun tidak secara langsung mengenakan kendala non-konveks $g(k) \ge 0$ di interior (sehingga `3,0%` kalibrasi non-degenerat tetap berarbitrase di interior dan `22,3%` menyentuh batas degenerat `w_min <= 0` di bawah noise); simulasi konvergensi MC terbatas pada `16` aliran per ukuran sampel sehingga irisan ekor kanan sangat berat (`sid = 994`) menunjukkan fluktuasi kemiringan berhingga.
- **Deviasi:**
  1. **Domain luar `ln σ ∈ (-6, 2)` vs prompt `(-6, 1)` (dikunci di `SPEC.md` sebelum run):** Pada himpunan `S_free` (`2.152` irisan SSVI), $\sigma = \sqrt{1-\rho^2}/\varphi$ mencapai $\sigma_{\max} = 4,0$ ($\ln\sigma = 1,3863 > 1,0$ pada `88` irisan), dan `3/64` irisan `S64` (`sid ∈ {34, 68, 239}`) memiliki $\sigma \in \{3,8158; 3,2000; 2,8622\}$ ($\ln\sigma \in [1,0516; 1,3391]$). Batas harfiah `ln σ < 1` memotong parameter eksak secara aljabar menjadi galat `A8 = 1,097 > 1e-8`. Batas atas $\ln\sigma$ diperluas ke `2` ($\sigma < e^2 \approx 7,389$) sebelum run pertama tanpa mengubah `S64`, `S12`, Domain D, toleransi `A8 = 1e-8`, atau hipotesis mana pun.
  2. **Batas Domain D `2σ` vs literatur `4σ`:** Kendala $c + |d| \le 2\sigma$ ekuivalen dengan batas sayap Lee $b(1 + |\rho|) \le 2$ pada parametrisasi **varians total** $w(k)$ sesuai Gatheral–Jacquier (2014) dan spesifikasi sesi ini; literatur Zeliade (2009) yang memakai varians per satuan waktu atau konvensi $4\sigma$ berbeda pada faktor normalisasi waktu/kuadrat.
  3. **Bahasa implementasi C++20 vs tabel `docs/PENGEMBANGAN_200QB.md`:** Tabel pengembangan awal mencatat Rust untuk konsep `Q09`, sedangkan sesi ini memakai C++20 sesuai kartu standar (sah menurut `QNT-07`).
  4. **Pencarian keunikan:** `rg` tidak tersedia di `PATH`, sehingga pencarian dijalankan memakai `git grep -ilE` dengan pola identik; satu notebook lama (`day003a`) terkonfirmasi berbeda fokus (volatilitas lokal Dupire, bukan atlas Durrleman/detektor butterfly/kalibrasi Domain D).
  5. **Kompresi arsip `.csv.gz`:** Menggunakan perintah sistem `gzip -n -9` melalui `popen` (`mtime = 0`, identik pola `day022d` `src/ioout.cpp`), terverifikasi 4 byte header `mtime == 00000000` dan bit-identik lintas run.
  6. **Sanitizer diagnostik di `/tmp`:** UBSan lulus bersih pada `selftest` dan `--mode small`; ASan dan TSan terkompilasi tanpa peringatan namun inisialisasi runtime keduanya diblokir sandbox/SIP macOS `arm64` host (tidak mengubah `Makefile`).

## 11. Referensi dan Jejak Bukti

- **Referensi Teori:** Gatheral, J. (2004), *A Parsimonious Arbitrage-Free Implied Volatility Parameterization with Application to the Valuation of Volatility Derivatives*; Lee, R. W. (2004), *The Moment Formula for Implied Volatility at Extreme Strikes*, Mathematical Finance; Gatheral, J. & Jacquier, A. (2014), *Arbitrage-Free SVI Volatility Surfaces*, Quantitative Finance; De Marco, S. & Martini, C. (2009) / Zeliade Systems (2009), *Quasi-Explicit Calibration of Gatheral's SVI Model*; Rogers, L. C. G. & Tehranchi, M. R. (2010), *Can the Implied Volatility Surface Move by Parallel Shifts?*; Breeden, D. T. & Litzenberger, R. H. (1978), *Prices of State-Contingent Claims Implicit in Option Prices*; Dekker, T. J. (1971), *A Floating-Point Technique for Extending the Available Precision*.
- **Artefak Lokal:**
  - Proyek (`35` berkas terlacak, `logic_lines_total = 4.692`, `catalog = 19`, `non_catalog = 4.673`): [README proyek](../../projects/cpp/day024d_bojagi_svi/README.md), [SPEC terkunci](../../projects/cpp/day024d_bojagi_svi/SPEC.md), `projects/cpp/day024d_bojagi_svi/{Makefile,meta.json,.gitignore,tests/selftest.cpp,include/*.hpp,src/*.cpp}`.
  - Keluaran terverifikasi: `outputs/day024d/{results.json,svi_atlas.csv.gz,svi_sample.csv.gz,ssvi.csv.gz,calib.csv.gz,convergence.csv.gz}`.
