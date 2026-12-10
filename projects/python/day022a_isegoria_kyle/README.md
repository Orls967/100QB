# Isegoria (`day022a_isegoria_kyle`)

Studi kuantitatif sintetis skala setengah (`Q27`) mengenai ekuilibrium **Kyle (1985)** dengan satu pelaku berinformasi, pedagang derau, dan pembuat pasar ketika periode perdagangan dipecah menjadi $N$ lelang berurutan (`Python 3.11+`, hanya `numpy` dan `scipy`).

## Struktur & Perintah

- `SPEC.md`: spesifikasi rumus, jangkar `A1`–`A5`, hipotesis `H1`–`H4`, bagian unik `QNT-06`, dan kriteria `K01`–`K10`.
- `isegoria/`: tiga mesin ekuilibrium independen (`kyle_closed`, `kyle_recursion`, `kyle_independent`), simulator `kyle_mc`, metrik, grid paralel `multiprocessing` (`spawn`), evaluator `QNT-11..19`, dan penulis CSV/JSON deterministik.
- `tests/test_selftest.py`: tepat `1` fungsi `def test_selftest()`.

```bash
.venv/bin/pytest -q tests/test_selftest.py
.venv/bin/python run.py --mode small
.venv/bin/python run.py --check-parity
.venv/bin/python run.py --workers 8 --out ../../../outputs/day022a
```
