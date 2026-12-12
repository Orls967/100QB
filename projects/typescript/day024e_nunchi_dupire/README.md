# Nunchi (`day024e` — Q08: Inversi Volatilitas Lokal Dupire & Ill-Posedness)

Proyek quant skala penuh berbasis TypeScript (Node `>= 20`, `0` dependensi runtime) untuk klasifikasi eksak volatilitas lokal Gatheral–Dupire atas `12.150.000.000.000.000` (`1,215 × 10^16`) sel permukaan SSVI berstruktur waktu, verifikasi brute force pada `243.000.000.000` sel, PDE Dupire maju (Crank–Nicolson + Rannacher), serta analisis *ill-posedness* kurva penguatan noise beda hingga.

> Catatan kejujuran skala: seluruh `12.150.000.000.000.000` sel diklasifikasikan secara eksak lewat pengakaran `g(k)` dan `∂_θ w` di ruang-`u` ditambah penghitungan titik grid integer dan verifikasi langsung `±3` sel di sekitar akar/ekstremum; subset `243.000.000.000` sel (`2.430` baris) dievaluasi brute force sel demi sel.

## Perintah

```bash
npm ci
npm run build
npm test
npm run small
npm run verify
npm run run
```

Lihat `SPEC.md` untuk seluruh rumus, grid, ambang terkunci, dan kriteria `K01`–`K14`. Ringkasan angka final dari `outputs/day024e/results.json` akan diperbarui setelah full run deterministik selesai.
