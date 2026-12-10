# Eunomia (`day021j` — Q01, C++20)

Proyek quant skala penuh dalam **C++20** (stdlib + `std::thread` saja, 0 pustaka eksternal) yang mengkaji **bias monitoring diskret pada opsi barrier (`DOC`, `UOC`, `PLB_FAR`), rumus kontinu Reiner–Rubinstein (1991), serta koreksi pergeseran barrier Broadie–Glasserman–Kou (BGK, 1997)**.

## Pertanyaan Proyek

> *Mengapa pendekatan kontinu Reiner–Rubinstein mengalami bias konvergensi lambat $O(m^{-1/2})$ terhadap harga opsi barrier ber-monitoring diskret pada $m$ tanggal pantau, apakah koreksi pergeseran barrier BGK ($H_{\text{BGK}} = H \exp(\pm \beta \sigma \sqrt{\Delta t})$) menaikkan orde konvergensi galat dari $1/2$ ke $1$ ($O(m^{-1})$), dan di rezim mana ($H$ dekat $S_0$) aproksimasi BGK mulai meleset?*

## Struktur Berkas

- [SPEC.md](SPEC.md) — Spesifikasi terkunci (grid 48 sel, 14 kriteria `K01`–`K14`, multiplisitas Bonferroni $m_{\text{fam}}=5$).
- `Makefile` — Build standar `-std=c++20 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`.
- `include/` & `src/` — `rng`, `analytic` (Reiner–Rubinstein + $\beta$ BGK via transformasi Euler), `discrete` (kuadratur Simpson transisi Gaussian, pohon binomial CRR, MC tereplikasi dengan `xoshiro256++`), `metrics`, `grid`, `eval` (satu fungsi `evaluate_criterion`), `io_out`, dan `main`.
- `tests/selftest.cpp` — Tepat 1 `int main(` menguji determinisme PRNG, batas Reiner–Rubinstein, kuadratur vs CRR, `loop_allocs == 0`, detektor `hampa`, dan paritas multi-worker.

## Perintah Reproduksi

```bash
make clean && make && make selftest && make workers && make verify
make run
```

## Ringkasan Hasil (`outputs/day021j/results.json`)

- **Checksum deterministik:** `grid_checksum_fnv1a = 0x379b816711ae8f37` (mode `full`, `workers = 4`, `2.7s`; paritas `1/2/4/8` worker dan `-O0` vs `-O2` bit-identik di mode `small`: `0xcde4338cb15a1b20`).
- **Kriteria (`criteria_summary`):** **`13/14 tercapai`**, **`1/14 belum tercapai` (`K06`)**, `0 sebagian`, `0 hampa`, `0 belum diketahui`.
  - Pada `DOC_H90`, orde konvergensi unshifted `p_cont = 0.4180` (`tercapai` dalam `[0.40, 0.60]`), sedangkan orde konvergensi BGK mencapai `p_bgk = 1.5073` (super-konvergen $O(m^{-1.5})$, melampaui batas atas `[0.85, 1.15]` sehingga `K06` berstatus `belum tercapai` sesuai `UMM-03`, sementara pada `UOC_H125` `p_bgk = 1.0099`).
