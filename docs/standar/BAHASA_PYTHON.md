# Standar Bahasa Python 200QB

Standar proyek Python (`>=3.11` di `.venv`) untuk sesi 103–200.

## Daftar Aturan

- **PY-01** [wajib]: Tata letak folder proyek Python memuat `SPEC.md`, `meta.json`, `README.md`, `.gitignore`, `run.py`, paket modul `<nama_paket>/`, dan `tests/test_selftest.py`. Bukti: `projects/python/day014f_lsv_particle_calibration/run.py`. Cek: otomatis (`scripts/check_project_standard.py`).
- **PY-02** [wajib]: Dependensi runtime hanya boleh memakai library standar Python, `numpy`, dan `scipy` (`0` paket eksternal lain). Bukti: `projects/python/day014f_lsv_particle_calibration/run.py`. Cek: manual (`grep -rnE "^(import|from) " <folder>`).
- **PY-03** [wajib]: Perintah eksekusi dan tes persis adalah `.venv/bin/pytest -q tests/test_selftest.py` dan `.venv/bin/python run.py`. Bukti: `projects/python/day014f_lsv_particle_calibration/tests/test_selftest.py`. Cek: manual (`.venv/bin/pytest -q tests/test_selftest.py`).
- **PY-04** [wajib]: Proyek Python hanya memiliki tepat `1` fungsi tes (`def test_...`) di `tests/test_selftest.py` dan `0` berkas `test_*.py` lainnya. Bukti: `projects/python/day014f_lsv_particle_calibration/tests/test_selftest.py`. Cek: otomatis (`scripts/check_project_standard.py`).
- **PY-05** [wajib]: PRNG deterministik wajib memakai `numpy.random.Generator(numpy.random.PCG64(derive_seed(...)))` dan skrip runner wajib menyetel `OMP_NUM_THREADS=1` serta `OPENBLAS_NUM_THREADS=1` sebelum mengimpor `numpy`/`scipy`. Bukti: `projects/python/day014f_lsv_particle_calibration/lsv/rng.py`. Cek: manual (`grep -rn "PCG64\|OMP_NUM_THREADS" <folder>`).
- **PY-06** [wajib]: Jebakan audit Python yang dicegah adalah non-determinisme thread BLAS dan pemakaian `np.random.seed` global yang tidak aman untuk multi-worker. Bukti: `projects/python/day014f_lsv_particle_calibration/run.py`. Cek: manual (`.venv/bin/python run.py --check-parity`).
- **PY-07** [wajib]: Berkas `.gitignore` proyek Python wajib mengecualikan `__pycache__/`, `*.py[cod]`, `.pytest_cache/`, dan `*.egg-info/`. Bukti: `projects/python/day014f_lsv_particle_calibration/.gitignore`. Cek: manual (`cat .gitignore`).
