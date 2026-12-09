# Day 021f — Metis (Q03: Osilasi Crank–Nicolson pada Payoff Diskontinu dan Efek Startup Rannacher)

Proyek quant Python 3.11+ skala penuh (stdlib + `numpy`/`scipy`, `data_source: "synthetic"`, `seed = 2026121041`).

## Pertanyaan Tunggal
*Mengapa skema Crank–Nicolson murni menghasilkan osilasi tak teredam pada harga dan Greeks (Delta, Gamma) untuk opsi ber-payoff diskontinu di rasio mesh besar, dan apakah startup Rannacher (2 atau 4 setengah-langkah Implicit Euler) meredam osilasi tersebut sambil mempertahankan konvergensi orde kedua?*

## Ringkasan Hasil (`outputs/day021f/results.json`)
- **Status kriteria (`criteria_summary`):** `14/14 tercapai`, `0/14 sebagian`, `0/14 belum tercapai`, `0/14 hampa`, `0/14 belum diketahui`.
- **`spec_sha256`:** `623c4c2ac7273991a5db386441148a6d412c0fca6f90dec7d57c01e2da7f3e1c`
- **`grid_checksum_fnv1a`:** `0x9efa1c0c5650ba20` (deterministik antar-eksekusi; paritas worker `1/2/4/8` pada mode `small`: `0x2ef43de49d2a8c27`).
- **Jangkar PDE & MC+LRM:** `K01` galat harga `DIG_CALL` `3.60e-5 <= 5e-4`; `K02` galat relatif `Delta = 1.38e-3`, `Gamma = 1.83e-3`; `K03` `VAN_CALL = 8.25e-4`; `K04` MC+LRM `max_err = 1.02e-3` (`max_z = 1.904`).
- **Redaman Rannacher (`K06` / H1):** pada $\lambda \ge 4$, `RAN_4` mereduksi `tv_excess_gamma` sebesar `99.98%` dibanding `CN_PURE` (`t_stat = 31.74 >= 2.5758`).
- **Konvergensi temporal (`K07` / H2):** `RAN_4` orde `1.8774` (`[1.75, 2.25]`), `IE_PURE` orde `0.9973` (`[0.80, 1.20]`).
- **Kontrol negatif (`K10` / H5 `PLB_SMOOTH`):** `max tv_excess_gamma = 1.03e-7 <= 1e-3`.

## Perintah
```bash
.venv/bin/pytest -q tests/test_selftest.py
.venv/bin/python run.py --check-parity
.venv/bin/python run.py --workers 4 --out ../../../outputs/day021f
```
