# Petunjuk dan Templat Prompt Simulasi (`sim`) 200QB

Folder ini berada **di luar** hash `docs/standar/STANDAR.lock` dan dipakai penyusun prompt saat menyiapkan sesi simulasi baru (`sim`) untuk semua bahasa yang didukung.

## Daftar Berkas

- [PETUNJUK_PROMPT_SIM.md](PETUNJUK_PROMPT_SIM.md) — panduan lengkap penyusunan prompt `sim`, bagian TETAP vs BERUBAH, aturan keunikan, dan tabel perbedaan 7 bahasa.
- [TEMPLAT_SIM_C.md](TEMPLAT_SIM_C.md) — templat prompt `sim` C11 (`11e15`).
- [TEMPLAT_SIM_CPP.md](TEMPLAT_SIM_CPP.md) — templat prompt `sim` C++20 (`11e15`).
- [TEMPLAT_SIM_RUST.md](TEMPLAT_SIM_RUST.md) — templat prompt `sim` Rust 2021 (`11e15`).
- [TEMPLAT_SIM_GO.md](TEMPLAT_SIM_GO.md) — templat prompt `sim` Go 1.22+ (`11e15`).
- [TEMPLAT_SIM_TYPESCRIPT.md](TEMPLAT_SIM_TYPESCRIPT.md) — templat prompt `sim` TypeScript / Node (`11e15`).
- [TEMPLAT_SIM_PYTHON.md](TEMPLAT_SIM_PYTHON.md) — templat prompt `sim` Python 3.11+ + NumPy (`11e15r`, opsi `report.ipynb`).
- [TEMPLAT_SIM_RUBY.md](TEMPLAT_SIM_RUBY.md) — templat prompt `sim` Ruby 3.3+ stdlib (`11e15r`).

## Cara Memakai dan Validasi

1. Salin templat bahasa yang dipilih ke `/tmp/prompt_<dayNNNx>.md`, isi seluruh placeholder `<...>`, dan baca `versi_standar` terbaru dari `docs/standar/STANDAR.lock`.
2. Validasi sebelum mengirim prompt ke agen:
   ```bash
   .venv/bin/python scripts/preflight.py --prompt /tmp/prompt_<dayNNNx>.md
   ```
3. Catatan: petunjuk dan templat untuk sesi `quant` menyusul pada pembaruan terpisah.
