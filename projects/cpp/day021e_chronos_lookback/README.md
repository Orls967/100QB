# Day 021e — Chronos (Q02: Opsi Lookback Floating/Fixed, Bias Monitoring Diskret, dan Koreksi Jembatan Brownian)

Proyek quant C++20 skala penuh (hanya stdlib C++20 & `std::thread`, `data_source: "synthetic"`, `seed = 2026121031`).

## Pertanyaan Tunggal
*Seberapa besar bias monitoring diskret pada opsi lookback floating-strike dan fixed-strike terhadap harga kontinu Goldman–Sosin–Gatto, apakah bias menyusut mengikuti orde $\Delta t^{1/2}$, dan apakah koreksi jembatan Brownian menghilangkan bias diskretisasi hingga berada di dalam galat baku Monte Carlo?*

## Ringkasan Hasil (`outputs/day021e/results.json`)
- **Status kriteria (`criteria_summary`):** `14/14 tercapai`, `0/14 sebagian`, `0/14 belum tercapai`, `0/14 hampa`, `0/14 belum diketahui`.
- **`spec_sha256`:** `74b19500d2cd1a9ccef76a74a7a7a0a752189f7c6ff1c1ccfa7f940be5c8b9d5`
- **`grid_checksum_fnv1a`:** `0xe4f98694202a0409` (identik untuk dua full run; paritas worker `1/2/4/8` dan `-O0` vs `-O2` identik pada mode `small`: `0x6c5192853577b0f9`).
- **Jangkar GSG vs kuadratur refleksi 2D:** galat maksimum `1.066e-13` (`float`) dan `2.096e-13` (`fixed` & `r=0`), jauh di bawah toleransi `1e-6`.
- **`H1_SqrtDtScaling`:** kemiringan empiris $\hat{\alpha} = 0.4793$ (`float_call`) dan `0.4650` (`fix_call`), keduanya monoton dan berada di dalam `[0.42, 0.58]`.
- **`H2_BridgeUnbiased` ($m=16, 64$):** rasio reduksi bias minimum `56.23x >= 5.0` dengan `max |z| = 1.862 <= 3.469454`.
- **`H3_BGKCorrection` ($m=32, 64$):** reduksi bias minimum `93.78% >= 70%` (`bgk_beta1 = 0.5825971579`).
- **Kontrol negatif:** plasebo Eropa `max_abs_path_diff = 0` (`z = -1.303`); plasebo simetri refleksi `z = 0.722`.

## Perintah
```bash
make selftest
make small
make workers
make verify
make run
```
