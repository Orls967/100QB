# Day 014g — Deteksi Titik Perubahan Bayesian Online (BOCPD) vs CUSUM (Ruby Murni)

Proyek **Ruby murni** (Ruby ≥ 3.0, hanya stdlib tanpa gem eksternal) yang mengimplementasikan **Bayesian Online Changepoint Detection (BOCPD, Adams–MacKay 2007)**, **Forward-Backward Offline (Fearnhead 2006)**, **Optimal Partitioning DP**, dan **CUSUM / GLR-CUSUM** dengan jangkar eksak enumerasi $2^{T-1}$ konfigurasi, kuadratur 2D Gauss–Legendre, serta persamaan integral **Brook–Evans / Nyström**.

## Struktur Berkas

- `SPEC.md`: Spesifikasi terkunci (model, prior, toleransi anchor A1–A7, grid MC, hipotesis H1–H3, falsifier, dan 14 kriteria a priori).
- `lib/bocpd_change_point/`:
  - `rng.rb`: SplitMix64 → xoshiro256++ (64-bit bertopeng), Box–Muller, Gamma Marsaglia–Tsang, Student-$t$.
  - `special.rb`: `log_sum_exp`, `norm_pdf`, `norm_cdf`, `norm_ppf`, `student_t_logpdf`.
  - `quad.rb`: Kuadratur Gauss–Legendre 1D/2D dan eliminasi Gauss *partial pivoting*.
  - `nig.rb`: Model NIG konjugat (+ kuadratur 2D independen), Gaussian varians diketahui, Poisson–Gamma, Student-$t$ kokoh, dan model datar (A4).
  - `hazard.rb`: Hazard konstan dan hazard Weibull diskret bergantung *run-length*.
  - `bocpd.rb`: Rekursi online BOCPD penuh $O(T^2)$ dan streaming.
  - `offline.rb`: Forward-backward Fearnhead dan DP *optimal partitioning*.
  - `brute.rb`: Enumerasi eksak $2^{T-1}$ konfigurasi titik perubahan.
  - `cusum.rb`: CUSUM dua sisi, satu sisi, dan GLR-CUSUM.
  - `arl.rb`: Persamaan integral Brook–Evans/Nyström, aproksimasi Siegmund, dan bisection ambang $h_c$.
  - `detectors.rb`: Buffer datar `FastBocpdStream` dan generator aliran sintetis (`gaussian_iid`, `student_t_nu3`, `student_t_nu5`, `garch_1_1`, `ar1`).
  - `mc.rb`, `grid.rb`, `stats.rb`, `svg.rb`, `jsonout.rb`: Eksekutor paralel `Process.fork` + pipa deterministik, statistik berpasangan CRN, generator 14 SVG + galeri HTML, dan evaluator kriteria.
- `test/test_selftest.rb`: Satu tes `test_selftest` (`Minitest::Test`) yang memverifikasi seluruh anchor A1–A7, PRNG, paritas worker `1/2/4/8`, dan kontrol negatif plasebo.

## Cara Menjalankan

```bash
cd projects/ruby/day014g_bocpd_change_point
rake test                                    # 1 tes: test_selftest
ruby bin/run --small --workers 8             # mode kecil
ruby bin/run --workers 8                     # full run ke ../../outputs/day014g
```
