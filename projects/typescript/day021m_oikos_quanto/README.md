# Oikos (`day021m` — Q11, TypeScript, Skala 3×)

Proyek quant skala penuh berdimensi **3× dari `day021l`** (`108` sel grid $\times$ `R = 96` replikasi = `10.368` sel-replikasi; `logic_lines_total = 3.019`, `logic_lines_non_catalog = 3.015`; `8` jangkar; `10` hipotesis) dalam **TypeScript (Node 20+, 0 runtime dependencies)** yang mengkaji **penyesuaian quanto dan compo lintas mata uang, tanda korelasi, solver PDE 2D ADI Craig–Sneyd, perubahan ukuran Girsanov $\mathbb{Q}_f \to \mathbb{Q}_d$, serta risiko *misspecification* korelasi pada dynamic hedging**.

## Pertanyaan Proyek

> *Bagaimana tanda korelasi $\rho = \text{Corr}(dW_S, dW_X)$ menentukan arah berlawanan antara penyesuaian drift quanto ($-\rho \sigma_S \sigma_X$) dan volatilitas komposit compo ($\sigma_C = \sqrt{\sigma_S^2 + \sigma_X^2 + 2\rho\sigma_S\sigma_X}$), apakah rumus tertutup quanto/compo konsisten dengan solver PDE 2D ADI dan simulasi Monte Carlo Girsanov independen, serta seberapa besar kerugian P&L dynamic hedging bila tanda korelasi keliru atau salah spesifikasi?*

## Perintah Reproduksi

```bash
npm ci
npm run build
npm test
npm run verify
npm run run
```

## Ringkasan Hasil (`outputs/day021m/results.json`)

- **Checksum deterministik:** `grid_checksum_fnv1a = 0x7de6e3bc8fe8eed3` (mode `full`, `workers = 4`, `2.34 dtk`; paritas `1/2/4/8` worker bit-identik di mode `small`: `0xef2039b95097c9fd`).
- **Kriteria (`criteria_summary`):** **`14/14 tercapai`**, `0 sebagian`, `0 belum_tercapai`, `0 hampa`, `0 belum_diketahui`.
- **Temuan kunci:**
  - `A1`–`A8`: Forward & Put–Call Parity (`7.11e-15`), Greeks beda hingga (`1.12e-8`), tanda berlawanan `cegaQ = -5.98 < 0 < cegaC = 8.23`, PDE 2D ADI (`max_err = 0.01387 <= 0.02`), dan Girsanov $\mathbb{Q}_f \to \mathbb{Q}_d$ (`z_lam = 1.87, z_q = 0.66, z_qd_qf = 0.45`) seluruhnya `tercapai`.
  - `H1`–`H10`: Tanda korelasi membalik drift & harga Quanto (`t = 60.43` di $\mathbb{Q}_d$, `33.97` di Girsanov $\mathbb{Q}_f$) berlawanan arah dengan Compo (`t = 55.53`); dynamic hedging `FLIP` ($\rho_{\text{real}}=+0.6, \rho_{\text{imp}}=-0.6$) menimbulkan defisit P&L `-9.04` (`t = 88.89`) dan memburuknya CVaR 5% (`t = 43.16`); kedua plasebo (`PLB_ZERO_CORR`, `PLB_ZERO_FXVOL`) bebas bias palsu.
