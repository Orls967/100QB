# Day 014f — Volatilitas Lokal-Stokastik (LSV) dengan Metode Partikel & Risiko Model Eksotik (Python)

Proyek Python murni (`numpy` + `scipy` + stdlib saja, tanpa instalasi paket baru, tanpa jaringan, tanpa `matplotlib`) yang mengimplementasikan kalibrasi fungsi *leverage* $L(S, t)$ via **metode partikel Guyon–Henry-Labordère** dan mengukur **risiko model pada produk eksotik** setelah seluruh model dikalibrasi ke permukaan vanilla PDE Crank–Nicolson yang sama.

## Verifikasi & Eksekusi

```bash
cd projects/python/day014f_lsv_particle_calibration
../../../.venv/bin/python -m compileall -q .
../../../.venv/bin/python -m pytest -q
../../../.venv/bin/python run.py --check-parity --small
../../../.venv/bin/python run.py --workers 4 --out-dir ../../../outputs/day014f
```

## Struktur Kode

- [lsv/rng.py](lsv/rng.py) — `PCG64` deterministik berbasis hash SHA-256 dan FNV-1a
- [lsv/bs.py](lsv/bs.py) & [lsv/implied.py](lsv/implied.py) — Harga Black–Scholes, vega, dan *implied volatility* (biseksi + Newton)
- [lsv/heston_fourier.py](lsv/heston_fourier.py) — Gil–Pelaez (*little trap* + rasionalisasi `b-d` untuk $\xi \to 0$) dan Lewis (2001)
- [lsv/pde.py](lsv/pde.py) — Solver PDE Crank–Nicolson + 4 *half-step* Rannacher untuk permukaan target $\sigma_{\text{loc}}(S,t)$
- [lsv/qe.py](lsv/qe.py), [lsv/kernel.py](lsv/kernel.py), [lsv/leverage.py](lsv/leverage.py) — Skema QE Andersen, regresi kernel Nadaraya–Watson *binned*, dan kalibrasi partikel LSV
- [lsv/products.py](lsv/products.py) — *Forward-start call*, *up-and-out barrier call* (+ info BGK), *cliquet* kuartalan, *forward skew*
- [lsv/exact.py](lsv/exact.py), [lsv/mc.py](lsv/mc.py), [lsv/grid.py](lsv/grid.py), [lsv/stats.py](lsv/stats.py), [lsv/svg.py](lsv/svg.py), [lsv/jsonout.py](lsv/jsonout.py)
- [tests/test_selftest.py](tests/test_selftest.py) — Satu fungsi tes `test_selftest`

## Ringkasan Hasil (`seed = 20261203`, `workers = 4`, `153,275 s`)

- **Anchor A1–A7**: Semua anchor lulus (`gp_lw=1,73e-12`, `par=7,11e-15`, `bs=2,54e-9`, A2 `max|z|=1,728`, A3 kalibrasi `max_rms=0,0585`, A4 `max|z|=1,825`, A5 `max|z|=1,763`, A6 `2,08e-17`).
- **Kriteria**: **`12 tercapai`**, **`2 belum tercapai`** (`C08` & `C10`, karena *up-and-out barrier* naik monoton terhadap $\eta$ akibat $\rho = -0{,}70$ menurunkan volatilitas saat reli, dan laju $N$ sudah jenuh di lantai diskretisasi `0,046`), **`0 hampa`**.
- **Determinisme**: *checksum* `0x9d78b9cc927d6459` identik lintas `workers 4` vs `2`; mode `--small` identik `0xdefb5c408c92a7bc` lintas `1/2/4`.

Artefak: [SPEC.md](SPEC.md), [results.json](../../../outputs/day014f/results.json), [grid_results.csv](../../../outputs/day014f/grid_results.csv), dan [lsv_gallery.html](../../../outputs/day014f/lsv_gallery.html).
