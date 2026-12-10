# Day 021h — Techne (Q14: Ekstraksi Kerapatan Risk-Neutral Breeden–Litzenberger, Amplifikasi Noise, dan Regularisasi Bebas Arbitrase)

Proyek quant TypeScript (`ES2022`, Node `24.21.0`, `0` runtime dependencies, `data_source: "synthetic"`, `seed = 2026121061`).

## Pertanyaan Tunggal
*Seberapa cepat laju kerapatan negatif ($q(K) < 0$) melonjak akibat noise harga opsi $\sigma_\varepsilon$ dan pemadatan jarak strike $\Delta K$ (efek ill-posed $\propto \sigma_\varepsilon/\Delta K^2$), serta seberapa efektif regularisasi Tikhonov dan proyeksi konveks bebas butterfly menekan kerapatan negatif tanpa merusak momen distribusi?*

## Ringkasan Hasil (`outputs/day021h/results.json`)
- **Status kriteria (`criteria_summary`):** `14/14 tercapai`, `0/14 sebagian`, `0/14 belum tercapai`, `0/14 hampa`, `0/14 belum diketahui`.
- **`spec_sha256`:** `34d73223e9a96f3dd1d258b37da2881dd9028e0ee02b3111ce9efa205968bdab`
- **`grid_checksum_fnv1a`:** `0xdb4cacc100cf1824` (deterministik antar-run; paritas worker `1/2/4/8` pada mode `small`: `0x454787783e51b63d`).
- **Hukum pangkat amplifikasi (`K04` & `K06`):** rasio SD empiris/teoretis `1.0244` ($\in [0.90, 1.10]$), eksponen `sigma_eps = 1.0012`, eksponen `dK = -2.0036`.
- **Efektivitas regularisasi (`K08` at $\sigma_\varepsilon=2\times 10^{-3}, \Delta K=1.0$):** `CONVEX_PROJ` memberi `neg_rate = 0.0000`, `TIKHONOV` menurunkan `l2_err` dari `7.16e-2` menjadi `2.17e-3` (`t = 73.69` pada `LOGNORMAL`, `81.18` pada `MIX_LN`).
- **Kontrol negatif (`K09`, $\sigma_\varepsilon=0$):** `neg_rate = 0`, laju konvergensi $O(\Delta K^2)$ dengan kemiringan `1.9981`.

## Perintah
```bash
npm ci
npm run build
npm test
npm run small
npm run verify
npm run run
```
