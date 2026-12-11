# Tanomoshi (`day022g`, Q34) — Migrasi Kredit & Embeddability Generator Markov

Proyek **quant** skala penuh dalam bahasa **Go (`go 1.22+`, stdlib murni, `0` `require` eksternal)** untuk mengevaluasi masalah **embeddability** matriks transisi migrasi kredit dari kohort berhingga.

## Pertanyaan Tunggal

*Bila migrasi peringkat kredit dihasilkan oleh generator Markov waktu-kontinu $Q$, kapan matriks transisi $\hat{P}$ yang diestimasi dari kohort $N$ debitur per peringkat masih embeddable (mempunyai logaritma yang merupakan generator sah), bagaimana laju kegagalan embeddability bergantung pada ukuran kohort, jumlah peringkat, horizon, struktur transisi jauh, dan intensitas gagal bayar, dan apakah syarat perlu $\det(\hat{P}) > 0$ mendeteksi sebagian besar kegagalan?*

**Jawaban singkat (dari `outputs/day022g/results.json`):**
- Pada keluarga transisi jauh (`G2`, `G3`), laju kegagalan turun tajam terhadap $N$ hingga mencapai $\le 0.05$ pada kohort $N^*$ tertentu (mis. pada `G2, h=1, dscale=3`: $N^* = 2.500$ untuk $K=4$, $N^* = 10.000$ untuk $K=6$, dan $N^* = 25.000$ untuk $K=8$). Namun pada keluarga tetangga-terdekat murni (`G1`, `G4`) di mana $Q_{ij} = 0$ untuk $|i-j| > 1$ (tepat di batas kerucut embeddable), fluktuasi sampling kohort membuat entri luar-diagonal $\log(\hat{P})$ bernilai negatif hampir di seluruh replikasi ($100\%$ gagal pada $K \in \{6, 8\}$ bahkan di $N = 1.000.000$).
- **Syarat perlu $\det(\hat{P}) > 0$ TIDAK mendeteksi sebagian besar kegagalan:** dari `148.372` matriks estimasi yang gagal (dari total `230.400`), hanya `9.134` (`6,16%`) yang gagal karena $\det(\hat{P}) \le 0$ dan `669` (`0,45%`) karena logaritma tak nyata, sedangkan `138.569` (`93,39%`) memiliki $\det(\hat{P}) > 0$ dan logaritma nyata namun gagal akibat entri luar-diagonal negatif.

## Ringkasan Hasil (`outputs/day022g/results.json`)

- **Seed:** `2026121134` | **Spec SHA-256:** `d3d26a4905031f9815a1648e46401e617fc4890d052e1b11c1d49db7774ffa61`
- **Grid Checksum (FNV-1a):** `53eeac84480c13f6` (identik 2× full run; paritas worker `1/2/4/8` pada grid mini = `7f1f5c2896e02e7c`)
- **Runtime:** `2,885 s` (`2` worker, `arm64`, `go1.27.4`, RSS puncak `15,45 MB`)
- **Kriteria (`K01`–`K14`):** `12` `tercapai`, `2` `belum tercapai` (`K07`, `K12`), `0` `sebagian`, `0` `hampa`, `0` `belum diketahui`.
  - Setelah perbaikan `LogmDB` (Denman–Beavers bentuk produk + penskalaan determinan + Gauss–Jordan berpivot penuh), seluruh `768` sel populasi dan `100` matriks `A7` konvergen tanpa sentinel: `A1 = 4,65e-11`, `A7 = 4,29e-10`, `H9` `tercapai` (`min_margin = -4,16e-14`), sehingga `K02`, `K05`, dan `K11` `tercapai`.
  - `H2` (`64/96 = 66,67% < 95%`) dan `H3` (`45/96 = 46,88% < 90%`) tetap `belum tercapai` secara jujur (sifat matematis generator tridiagonal batas `G1` dan `G4`, bukan bug `logm`), sehingga `K07` dan `K12` (`c_not_monotone_in_N = true`) tetap `belum tercapai`.

## Perintah

```bash
go test ./...
go vet ./...
go test -race ./...
go run ./cmd/tanomoshi --check-parity
go run ./cmd/tanomoshi --workers 2 --out ../../../outputs/day022g
```
