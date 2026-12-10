# Phronesis (`day021k` — Q07, Python 3.11+)

Proyek quant skala penuh dalam **Python 3.11+** (`.venv`, stdlib + `numpy`/`scipy` saja, 0 paket eksternal lain) yang mengkaji **bias in-sample vs out-of-sample Longstaff–Schwartz (LSMC) dan batas atas dual martingale (Andersen–Broadie / Haugh–Kogan) pada opsi Bermudan**.

## Pertanyaan Proyek

> *Mengapa evaluasi aturan stopping LSMC pada jalur pelatihan yang sama menimbulkan bias ke atas (*foresight bias*) sementara evaluasi out-of-sample memberikan batas bawah sejati, bagaimana celah batas bawah–atas (*duality gap* $U - L_{\text{OOS}}$) menyempit saat ukuran basis polinomial dinaikkan, dan apakah kedua batas mengapit harga referensi PDE Bermudan?*

## Struktur Berkas

- [SPEC.md](SPEC.md) — Spesifikasi terkunci (grid 17 sel, `R = 32` replikasi `PCG64`, 14 kriteria `K01`–`K14`, Bonferroni $m_{\text{fam}}=5$).
- `run.py` — CLI runner deterministik (mengunci `OMP/OPENBLAS/MKL_NUM_THREADS=1`).
- `phronesis/` — `rng`, `pde` (1D Crank–Nicolson + 4 setengah-langkah Rannacher + proyeksi Bermudan), `lsmc` (basis Laguerre berbobot, `LSMC_INSAMPLE` & `LSMC_OOS`), `dual` (batas atas martingale Andersen–Broadie), `metrics`, `grid`, `eval` (satu fungsi `evaluate_criterion`), `io_out`.
- `tests/test_selftest.py` — Tepat 1 `def test_selftest()`.

## Perintah Reproduksi

```bash
.venv/bin/pytest -q tests/test_selftest.py
.venv/bin/python run.py --check-parity
.venv/bin/python run.py --workers 4 --out ../../../outputs/day021k
```

## Ringkasan Hasil (`outputs/day021k/results.json`)

- **Checksum deterministik:** `grid_checksum_fnv1a = 0xa4a530b515cd69c6` (mode `full`, `workers = 4`, `14.82 dtk`; paritas `1/2/4/8` worker bit-identik di mode `small`: `0x50935a9b9f450ccf`).
- **Kriteria (`criteria_summary`):** **`14/14 tercapai`**, `0 sebagian`, `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`.
- **Temuan kunci:** Pada `BERM_PUT` ($S_0=36$), *duality gap* menyempit dari `0.0614` ($B=2$) menjadi `0.0326` ($B=6$, `t = 22.66`), mengapit `V_PDE = 4.4421` oleh `[4.4414, 4.4740]`; bias *in-sample* meluruh dari `+0.2365` ($N_{\text{train}}=250$, `t = 14.41`) menjadi `+0.0112` ($N_{\text{train}}=4000$); plasebo `PLB_CALL` mengapit $C_{\text{BS}} = 4.3958$ tanpa premi eksekusi awal palsu.
