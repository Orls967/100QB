# Day 014d — Asuransi Portofolio Dinamis (CPPI, TIPP, OBPI) dengan Risiko Gap Eksak (Rust)

Proyek Rust murni (*Rust stable, edition 2021*, `std` saja, `#![forbid(unsafe_code)]`, tanpa crate eksternal dan tanpa jaringan) yang memodelkan **CPPI**, **TIPP** ($p = 0{,}90$), dan **OBPI** di bawah proses *double lognormal jump-diffusion* sintetis dengan **risiko gap eksak**, anggaran risiko *gap* $m^*(\varepsilon)$, dan perbandingan *grid* faktorial $1{,}080$ sel per strategi dinamis.

## Build, Test & Run

```bash
cargo clippy --manifest-path projects/rust/day014d_cppi_portfolio_insurance/Cargo.toml --all-targets -- -D warnings
cargo test --release --manifest-path projects/rust/day014d_cppi_portfolio_insurance/Cargo.toml
cargo run --release --manifest-path projects/rust/day014d_cppi_portfolio_insurance/Cargo.toml --bin run -- --workers 8 --out-dir outputs/day014d
```

## Struktur Kode

- [src/rng.rs](src/rng.rs) — `SplitMix64`, `Xoshiro256Pp`, normal Box–Muller, Poisson eksak, *hash* FNV-1a
- [src/special.rs](src/special.rs) — PDF/CDF normal (Cody `erfc`), invers CDF (Acklam + Halley), biseksi, kuadratur Gauss–Legendre 128-titik
- [src/bs.rs](src/bs.rs) — Harga Black–Scholes, *put-call parity*, kalibrasi OBPI
- [src/jump.rs](src/jump.rs) — Generator jalur *jump-diffusion* diskret dan CPPI kontinu *event-driven* eksak
- [src/cppi.rs](src/cppi.rs), [src/tipp.rs](src/tipp.rs), [src/obpi.rs](src/obpi.rs) — Evaluasi strategi CPPI, TIPP ($p=0{,}90$), dan OBPI
- [src/exact.rs](src/exact.rs) — Rumus tertutup *anchor* A1–A4 dan biseksi $m^*(\varepsilon)$
- [src/mc.rs](src/mc.rs) & [src/grid.rs](src/grid.rs) — Mesin MC paralel deterministik (`BLOCK_SIZE = 1024`), *grid* faktorial, uji hipotesis H1–H3 & kontrol negatif
- [src/stats.rs](src/stats.rs), [src/svg.rs](src/svg.rs), [src/jsonout.rs](src/jsonout.rs) — Statistik sampel (Wilson CI, VaR/ES 99%, *paired t-test*), 14 grafik SVG, galeri HTML, CSV, dan `results.json`
- [tests/selftest.rs](tests/selftest.rs) — Satu tes integrasi `#[test] fn selftest()`

## Ringkasan Hasil (`seed = 20261203`, `workers = 8`, `27,959s`, `PASS = 13/14`, `FAIL = 1`)

- **Anchor Eksak**: A1 `2,054e-14` (`<= 1e-9`), A2 `max|z| = 1,562` (`<= 3,0`), A3 `0/24` *outlier* `3 SE`, A4 `max|z| = 3,007` (**FAIL** tipis pada ekor `3,0`), A5 *parity* `1,42e-14`, A6 `1,488e-14`, A7 konvergensi diskret terlapor jujur.
- **Anggaran Risiko Gap $m^*(\varepsilon)$**: biseksi residu $\le 9{,}738 \times 10^{-14}$ pada 36 sel; `0/36` *falsification* pada MC $R = 200\text{k}$.
- **Hipotesis & Kontrol Negatif**: H1 (`t_wd = 4,15`, `t_mw = 5,45`), H2 (`t_dd = -591,09`, `t_vt = -35,32`), H3 (`t = -9,64`), kontrol negatif (`err = 1,52e-14`, `0` *gap*).
- **Determinisme**: *checksum* FNV-1a `0x92dd6bc629633464` identik bit-per-bit lintas `workers` (`8` vs `4`) dan `0x3f62f6036fd8e6f2` identik lintas `1/2/4/8` pada mode `--small`.

Artefak: [SPEC.md](SPEC.md), [results.json](../../../outputs/day014d/results.json), [grid_results.csv](../../../outputs/day014d/grid_results.csv), dan [cppi_gallery.html](../../../outputs/day014d/cppi_gallery.html).
