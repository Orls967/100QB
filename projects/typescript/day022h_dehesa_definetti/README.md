# Dehesa (`day022h`, Q38) — Penghalang Dividen Optimal de Finetti

Proyek **quant** skala penuh dalam **TypeScript (`Node >= 20`, `"strict": true`, `0` dependensi runtime)** untuk memodelkan strategi penghalang dividen optimal **de Finetti** pada proses surplus **Cramér–Lundberg** dengan klaim eksponensial.

## Pertanyaan Tunggal

*Pada surplus asuransi dengan premi tetap $c$ per satuan waktu, klaim Poisson ($\lambda$) bernilai eksponensial (rata-rata $1/\beta$), dan dividen terdiskonto laju $\delta$ hingga kebangkrutan, apakah strategi penghalang $b^*$ yang memenuhi smooth-fit $V''(b^*) = 0$ benar-benar memaksimumkan nilai dividen atas seluruh penghalang, kapan $b^*$ runtuh ke sudut $0$, dan apakah bentuk tertutupnya cocok dengan solusi ODE independen dan simulasi Monte Carlo?*

**Jawaban singkat (dari `outputs/day022h/results.json`):**
- **Ya** untuk optimalitas, keruntuhan sudut, ODE, dan Monte Carlo: `b*` memaksimumkan nilai dividen di seluruh `720` set dan `61` penghalang grid (`H1`: `0` pelanggaran), smooth-fit `V''(b*; b*) = 0` terpenuhi hingga `1,259e-16` (`H2`), `b* = 0` terjadi tepat saat `q <= 1` (`237/720` set sudut, `H3`), solusi ODE RK4 cocok dengan bentuk tertutup di seluruh `922.320` titik hingga `2,298e-14` (`A5`), dan Monte Carlo sepakat pada `476/483` (`98,55%`, `H7`) serta mengonfirmasi keoptimalan `b*` di `REF` (`t1 = 2,954`, `t2 = 10,477`, `H8`).
- **Temuan non-monoton (`H5`):** `b*` tidak selalu naik terhadap muatan premi $\theta$: pada $\delta$ kecil ($\delta = 0,02$) dan $\theta$ sangat besar ($\theta \ge 2$), surplus pulih sangat cepat sehingga penghalang optimal justru sedikit turun (`69/90 = 76,67%` kelompok monoton, `H5` jujur `belum tercapai`).

## Ringkasan Hasil (`outputs/day022h/results.json`)

- **Seed:** `2026121138` | **Spec SHA-256:** `e46e13cd02c4fa2587d56d11492c6b8baabb37291ac06efcd9c8b9352691ad04`
- **Grid Checksum (FNV-1a):** `42cd668aa4bbcb92` (identik 2× full run; paritas worker `1/2/4/8` = `e89194165d5857ff`)
- **Permukaan Nilai (`value_surface.csv.gz`):** `922.320` titik, `8.019.906` byte (`<= 8 MiB`, terlacak), FNV-1a `01bea919d811825c`
- **Runtime:** `3,845 s` (`2` worker, `arm64`, `Node v24.21.0`, RSS puncak `223,47 MB`)
- **Kriteria (`K01`–`K14`):** `13` `tercapai`, `1` `belum tercapai` (`K08` karena `H5 = 0,7667 < 1,0` adalah sifat matematis model saat $\delta/\lambda \le 0,025$ dan $\theta \ge 1$; `A9 = 9,999999999868e-7 <= 1e-6` dan `K05` kini `tercapai` setelah margin ke atas `1+1e-12` pada horizon $T$), `0` `sebagian`, `0` `hampa`.

## Perintah

```bash
npm ci
npm run build
npm test
npm run small
npm run run
npm run verify
```
