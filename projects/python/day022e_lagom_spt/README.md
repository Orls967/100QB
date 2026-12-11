# Lagom (`day022e_lagom_spt`)

Studi teori portofolio stokastik Fernholz: portofolio berbobot sama (`EW`) dan berbobot diversitas (`DW(p)`, `p in {0.25, 0.50, 0.75}`) terhadap pasar (`M`) pada **480** sel grid (`R = 500` lintasan/sel) dalam **Python** (`numpy` dan `scipy` saja, `PCG64`, `OMP_NUM_THREADS=1`).

## Struktur Proyek

- `lagom/`: paket modul (`rng`, `weights`, `market`, `identity`, `stationary`, `metrics`, `grid`, `eval`, `ioout`).
- `run.py`: CLI runner (`--mode pilot|small|full`, `--workers`, `--out`, `--check-parity`).
- `tests/test_selftest.py`: 1 fungsi `test_lagom_selftest` (`PY-04`).
- `SPEC.md`: terkunci (`spec_sha256 = 8d9a6347f1e18cbd1266b3cc2a7f1f32efe31448b235379c4e62af819e3de63f`).

## Perintah

```bash
.venv/bin/pytest -q tests/test_selftest.py
.venv/bin/python run.py --mode small --workers 8 --out out
.venv/bin/python run.py --check-parity
.venv/bin/python run.py --mode full --workers 8 --out ../../../outputs/day022e
```

## Ringkasan Hasil (`outputs/day022e/results.json`)

- **Determinisme:** `grid_checksum_fnv1a = 47c7589fc3f1dd60` (identik 2× full run), paritas worker `1/2/4/8` = `4fcc7bacdd3be5fd`.
- **Kriteria (`criteria_summary`):** **`14/14` `tercapai`** (`0` `sebagian`, `0` `belum tercapai`, `0` `hampa`).
