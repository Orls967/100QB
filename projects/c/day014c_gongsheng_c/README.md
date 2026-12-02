# day014c — Gongsheng: Federasi Alokasi Hunian Sewa dan Layanan Permukiman Perkotaan Sintetis (C11)

Proyek simulasi C11 murni (`libc`/`libm` + `pthreads` saja, tanpa pustaka eksternal, tanpa jaringan) yang memodelkan penawaran, pencocokan, kelayakan huni, keterjangkauan sewa, penjatahan antrian, dan konservasi unit hunian-bulan sintetis pada skala baseline `day011e`:
- `680` entitas (`ENT_000`–`ENT_679`), `220` peran kanonis (`22 × 10`), `20` ekosistem (`34` entitas/ekosistem)
- `64.800` skenario faktorial (`10 × 9 × 5 × 4 × 4 × 9`)
- `461.720` interaksi pasangan berarah per skenario pada `420` langkah waktu
- `110` tahap (`S001`–`S110`), `15` kriteria a priori (`C01`–`C15`), `4.370` SVG valid XML

> **Cakupan Sintetis**: Seluruh pemilik, pengelola, penyewa, bangunan, parameter, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis** dan bukan data atau nasihat kebijakan perumahan atau hukum sewa dunia nyata.

## Perintah

```sh
make selftest
make small
make run WORKERS=10
make bench
make verify
make lines
```
