# Xunhuan (`day024g` — Konsep Q45: Perdagangan OU Optimal Leung–Li & Ambang Likuidasi)

Proyek quant skala penuh berbasis TypeScript (Node `>= 20`, `0` dependensi runtime) untuk klasifikasi eksak ambang likuidasi optimal Leung–Li pada proses Ornstein–Uhlenbeck pada `30.375.000.000.000.000.000.000.000` (`3,0375 × 10^{25}`) sel (`22.500` kelas tak berdimensi × `1.350.000` penempatan = `30.375.000.000` baris × `10^{15}` titik `x`), verifikasi brute force Taylor lokal pada `243.000.000.000` sel, lebar kabur *smooth fit*, ambang numerik LCP, dan Monte Carlo kebijakan ambang.

> Catatan kejujuran skala: seluruh `30.375.000.000.000.000.000.000.000` sel diklasifikasikan secara eksak lewat solusi kelas tak berdimensi `z*` yang dipetakan dengan invariansi lokasi-skala `b* = θ + z*/s` (`rows_share_class_solution = true`) + penghitungan indeks bilangan bulat + verifikasi langsung `±3` indeks (`BigInt` di luar hot-loop); hanya `243.000.000.000` sel (`2.430` jendela × `10^8` sel) yang dievaluasi brute force sel demi sel. Pertambahan `50.000×` dari `day024f` berasal dari kisi `Δx = 10^{-15}` dan sumbu penempatan, bukan kenaikan biaya hitung `50.000×`.

## Perintah

```bash
npm ci
npm run build
npm test
npm run small
npm run workers
npm run verify
npm run run
```

Lihat `SPEC.md` untuk spesifikasi terkunci. Angka final dari `outputs/day024g/results.json` akan diperbarui setelah dua full run deterministik selesai.
