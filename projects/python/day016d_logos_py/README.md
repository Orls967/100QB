# Logos (`day016d_logos_py`)

Simulasi federasi kapasitas bahasa, pelatihan kompetensi jenuh, dan antrean tinjauan mutu **100% sintetis** (Konsep `S10`, Skala `11e15r`) dalam Python 3.11+ + NumPy.

## Perintah (`SIM-17`, `SLB-04`)

- `make` : kompilasi bytecode `run.py`, `logos/*.py`, `tests/test_selftest.py`
- `make selftest` : jalankan `.venv/bin/pytest -q tests/test_selftest.py` (tepat 1 fungsi tes)
- `make small` : jalankan mode kecil ke `OUT_DIR` (default `out/`)
- `make run` : jalankan penuh `9.720` skenario ke `RUN_DIR` (`../../../outputs/day016d`) dan buat arsip `.csv.gz`
- `make workers` : uji paritas worker `1/2/4/8` (`multiprocessing` `spawn`)
- `make verify` : bundel SVG, verifikasi arsip bit-per-bit, dan finalisasi `results.json`
