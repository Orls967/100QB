# Onggi (`day024f` — Konsep Q13: Opsi Rusia Perpetual Shepp–Shiryaev & Penghentian Optimal)

Proyek quant skala penuh berbasis TypeScript (Node `>= 20`, `0` dependensi runtime) untuk klasifikasi eksak batas bebas opsi Rusia perpetual Shepp–Shiryaev pada `607.500.000.000.000.000.000` (`6,075 × 10^20`) sel (`121.500.000` baris × `5 × 10^{12}` titik `y = ln ψ`), verifikasi brute force sel demi sel pada `243.000.000.000` sel, kuantifikasi lebar kabur *smooth fit*, batas bebas numerik LCP vs tertutup, batas berjatuh tempo terhingga, dan kebijakan ambang Monte Carlo.

> Catatan kejujuran skala: seluruh `607.500.000.000.000.000.000` sel diklasifikasikan secara eksak melalui batas bebas tertutup `b*` dan aritmetika indeks bilangan bulat + verifikasi langsung `±3` indeks di sekitar batas (`BigInt` di luar hot-loop); subset `243.000.000.000` sel (`2.430` jendela × `10^8` sel) dievaluasi brute force sel demi sel. Pertambahan ukuran `50.000×` dari `day024e` berasal dari resolusi grid `Δy = 10^{-12}`, bukan kenaikan biaya hitung `50.000×`.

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

Lihat `SPEC.md` untuk spesifikasi terkunci. Angka final dari `outputs/day024f/results.json` akan diperbarui setelah dua full run deterministik selesai.
