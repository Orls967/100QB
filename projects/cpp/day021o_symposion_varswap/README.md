# Symposion — Replikasi Variance Swap dengan Strike Diskret terhadap Varians Wajar Heston (`day021o`)

**Bahasa:** C++20 (pustaka standar + `std::thread`, `0` pustaka eksternal, `-ffp-contract=off`)  
**Konsep:** Q10 — Replikasi variance swap lewat portofolio opsi OTM pada strike diskret terhadap varians wajar Heston tertutup $K_{\text{var}}(T)$.  
**Sumber data:** `data_source: "synthetic"`, `seed = 2026121015`, tanpa data pasar nyata dan tanpa jaringan.

## Pertanyaan Tunggal

*Seberapa besar bias replikasi variance swap muncul dari jarak strike yang diskret dan dari sayap yang dipotong, apakah bias itu mengikuti prediksi yang ditulis di muka, dan bagaimana parameter Heston (vol-of-vol, korelasi, kecepatan reversi) menggeser pemotongan yang dibutuhkan?*

## Struktur Proyek

```text
projects/cpp/day021o_symposion_varswap/
├── Makefile
├── .gitignore
├── meta.json
├── SPEC.md
├── README.md
├── include/
│   ├── rng.hpp          # SplitMix64 -> xoshiro256++, gamma/poisson/ncx2, FNV-1a 64-bit
│   ├── special.hpp      # norm_pdf, norm_cdf, inv_norm_cdf, BS & solver IV
│   ├── heston.hpp       # Parameter P0-P5, CF "little trap" Albrecher, K_var & turunan CF
│   ├── gil_pelaez.hpp   # Mesin 1: Gil-Pelaez + kuadratur Gauss-Legendre 64-titik
│   ├── cos_pricer.hpp   # Mesin 2: COS Fang-Oosterlee + CosPlan terpra-hitung
│   ├── replication.hpp  # Replikasi Demeterfi-Derman-Kamal-Zou + prediksi ekor & Euler-Maclaurin
│   ├── qe_mc.hpp        # Skema QE Andersen untuk varians terintegrasi CIR (loop_allocs == 0)
│   ├── metrics.hpp      # OLS slope & EvaluateCriterion + detektor hampa
│   ├── grid.hpp         # Grid 500 sel + 20 MC QE + P0 plasebo (std::thread)
│   ├── eval.hpp         # Evaluasi A1-A8, H1-H8, K01-K14
│   └── io_out.hpp       # SHA-256, RFC 1952 GZIP, results.json & grid.csv.gz
├── src/                 # Implementasi C++20 (*.cpp + main.cpp)
├── tests/selftest.cpp   # 1 berkas tes mandiri (9 suite + loop_allocs == 0)
└── out/
```

## Cara Menjalankan & Menguji

```bash
cd projects/cpp/day021o_symposion_varswap
make selftest
make small WORKERS=4
make verify
make run WORKERS=8
```

## Ringkasan Hasil (`outputs/day021o/results.json`)

- **Skala Grid:** `500` sel replikasi (`{P1..P5}` $\times 4$ tenor $\times 5$ $\Delta K/S_0$ $\times 5$ $L$) + `20` kombinasi MC QE (`R = 48, M = 2000, 1008*T` langkah) + plasebo `P0` ($\xi=0$).
- **Determinisme & Paritas:** `workers = 8`, `grid_checksum_fnv1a = 0xc481b485acd75ed8` (identik 2× full run), paritas `1/2/4/8` worker & `-O0/-O2` bit-identik (`0x2cb0c2448213781a`).
- **Kriteria (`14` total):** **`8/14 tercapai`**, **`3 sebagian`** (`K05`: `fine = 3.78e-6` di `P2 T=2.0` vs `1e-6`, `P0 = 7.75e-8`; `K08`: `max_rel = 0.2657` di sel kasar `dK=4, L=0.5`, `mono = true`; `K14`: paritas `1` vs `4` dan `loop_allocs == 0` diverifikasi nyata di jalur `run`, sedangkan perbandingan `-O0/-O2` hanya dibuktikan via kompilasi terpisah/selftest), **`3 belum tercapai`** (`K03`: `A3 = 1.97e-7` vs `1e-7`; `K07`: `H1` di `P2 T=2.0` `-0.075` & `P3 T=2.0` `0.491` karena ekor `L=3` belum habis; `K12`: `fail=true` karena `(a)` & `(b)`), **`0 hampa`** pada `criteria` (hipotesis `H8_Placebo_P0` berstatus `hampa` dan tercatat di `vacuous_flags` sesuai `QNT-14`).

## Errata / Catatan Audit Day 21

- **F-01 (`QNT-14`):** `H8_Placebo_P0` (`xi=0`, `se=0 < se_floor`) kini mempertahankan status `hampa` sesuai `vacuous_flags`; `K11` menilai keberhasilan deteksi plasebo (`hampa_ok`) dan simetri put/call.
- **F-02 (`QNT-18`):** Jalur `run` kini menjalankan uji paritas mode `small` (`1` vs `4` worker) dan hook `loop_allocs == 0` secara nyata; karena uji `-O0` vs `-O2` membutuhkan kompilasi terpisah, `K14` jujur berstatus `sebagian` (`o0_o2=selftest_only`).
- **F-07:** Jangkar `A3` menguji independensi metode inversi Fourier (COS vs kuadratur Gil–Pelaez) atas fungsi karakteristik Heston `char_func_log_fwd` yang sama; independensi penuh terhadap CF dibuktikan oleh `A4` (`fair_variance` tertutup) dan `A7` (Andersen QE MC).
- **F-10:** Bidang numerik `anchor_value`, `estimate`, `abs_error`, dan `tolerance` di `results.json` kini diformat dalam notasi ilmiah `%.12e` sehingga galat `< 5e-13` (`A4`, `A8`) tidak terbulatkan menjadi `0.0`.
