# Harmonia (`day021l` — Q16, Ruby 3.3+)

Proyek quant skala penuh dalam **Ruby 3.3+** (stdlib murni, 0 gem eksternal) yang mengkaji **Risk Parity / Equal Risk Contribution (ERC), keunikan global formulasi konveks Spinu, dan stabilitas bobot sampel terbatas**.

## Pertanyaan Proyek

> *Apakah solusi Equal Risk Contribution (ERC) atas kovarian SPD bersifat unik secara global di bawah formulasi konveks Spinu (diuji lewat multi-start acak dan dua solver independen Newton–Spinu vs Cyclical Coordinate Descent), bagaimana sifat perantara ERC di antara Equal-Weight ($1/N$) dan Global Minimum Variance (GMV) dalam risiko serta konsentrasi bobot, dan seberapa stabil bobot ERC terhadap ketidakpastian estimasi sampel terbatas?*

## Struktur Berkas

- [SPEC.md](SPEC.md) — Spesifikasi terkunci (grid 36 sel, `R = 32` replikasi `xoshiro256++`, 14 kriteria `K01`–`K14`, Bonferroni $m_{\text{fam}}=5$).
- `Rakefile` — Default task menjalankan `test/test_selftest.rb`.
- `bin/harmonia` — CLI runner dengan paralelisme `Process.fork` + `IO.pipe` (`--workers 1|2|4|8`).
- `lib/harmonia/` — `rng`, `analytic` (Cholesky, jangkar 2-aset & korelasi seragam), `solvers` (Newton–Spinu & CCD), `metrics`, `grid`, `eval` (satu fungsi `evaluate_criterion`), `io_out`.
- `test/test_selftest.rb` — Tepat 1 `def test_selftest` (`minitest/autorun`).

## Perintah Reproduksi

```bash
ruby -Ilib:test test/test_selftest.rb
rake
ruby -Ilib bin/harmonia --check-parity
ruby -Ilib bin/harmonia --workers 4 --out ../../../outputs/day021l
```

## Ringkasan Hasil (`outputs/day021l/results.json`)

- **Checksum deterministik:** `grid_checksum_fnv1a = 0x9fb09adb7cc007a4` (mode `full`, `workers = 4`, `6.00 dtk`; paritas `1/2/4/8` worker bit-identik di mode `small`: `0x6cad068ced286da6`).
- **Kriteria (`criteria_summary`):** **`13/14 tercapai`**, **`1/14 sebagian` (`K05`)**, `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`.
  - Lintas 32 titik awal acak $\text{LogUniform}(10^{-3}, 10^3)$, `max_multistart_diff = 1.70e-9` (jauh di bawah batas falsifier `1e-8`, sedikit di atas `1e-10` sehingga `K05` berstatus `sebagian`) dengan `144/144` konveksitas ketat dan `max_solver_diff = 6.91e-13`.
  - `ERC` jauh lebih stabil bobotnya dibanding `GMV` (`t = 22.94`), menurunkan konsentrasi risiko dan varians OOS dibanding `EW` (`min_t = 61.06`), dan bebas bias pada plasebo `ISO_PLB` (`pop_err = 0.0`).
