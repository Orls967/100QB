# day014a — Shakkei: Federasi Lisensi Konten dan Hak Kreatif Sintetis (C11)

Proyek simulasi C11 murni (`libc`/`libm` + `pthreads` saja, tanpa pustaka eksternal, tanpa jaringan) yang memodelkan pencocokan, klirens, sublisensi, royalti, sengketa, dan konservasi unit lisensi konten sintetis pada skala baseline `day013a`:
- `1.360` entitas (`ENT_0000`–`ENT_1359`), `440` peran kanonis (`40 × 11`), `40` ekosistem (`34` entitas/ekosistem)
- `135.000` skenario faktorial (`10 × 12 × 5 × 5 × 5 × 9`)
- `1.848.240` interaksi pasangan berarah per skenario pada `825` langkah waktu
- `219` tahap (`S001`–`S219`), `30` kriteria a priori (`C01`–`C30`), `8.700` SVG valid XML

> **Cakupan Sintetis**: Seluruh entitas, karya, platform, parameter, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis** dan bukan data atau nasihat hukum hak cipta dunia nyata.

## Perintah

```sh
make selftest
make small
make run WORKERS=8
make bench
make workers
make verify
make lines
```
