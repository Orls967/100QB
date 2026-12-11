# Hyangyak (`day022i`, Q35) — Jarak ke Gagal Bayar Merton/KMV

Proyek **quant** skala penuh dalam **Go (`go 1.22+`, stdlib murni, `0` `require` eksternal)** untuk memodelkan inversi **Merton/KMV** $(V, \sigma_V)$ dari $(E, \sigma_E)$ lewat iterasi titik tetap pada `43.200` set parameter dan **`26.827.200` penyelesaian titik tetap**.

## Pertanyaan Tunggal

*Pada model Merton ekuitas $E$ adalah opsi beli atas aset perusahaan $V$ dengan utang $D$ jatuh tempo $T$; bila hanya $E$ dan $\sigma_E$ teramati, apakah iterasi titik tetap KMV untuk $(V, \sigma_V)$ selalu konvergen, bagaimana jumlah iterasinya bergantung pada leverage $L = D/V$, $\sigma_V$, dan $T$, dan seberapa besar galat pengukuran $E$ dan $\sigma_E$ merambat ke jarak ke gagal bayar $d_2$?*

**Jawaban singkat (dari `outputs/day022i/results.json`):**
- **Tidak selalu konvergen pada batas ekstrem OTM:** `43.092/43.200` set tanpa derau konvergen eksak, namun `108` set pada $L \ge 1,2, \sigma_V \le 0,10, T \le 1,5$ (*deep out-of-the-money*, $E \ll 10^{-12}$) gagal konvergen dalam `1.000` iterasi (`H1`: `belum tercapai`). Di bawah derau, `14.497` dari `26.784.000` penyelesaian gagal (`max_wilson = 6,57e-4 > 1e-4`, `H9`: `belum tercapai`).
- **Ketergantungan iterasi:** `iter_exact` naik terhadap leverage $L$ (`98,33%` kelompok, `H2`), namun **tidak** monoton turun terhadap $\sigma_V$ (`22,33%`, `H3`) atau $T$ (`42,47%`, `H4`) karena untuk perusahaan *in-the-money* ($L < 1$), kenaikan $\sigma_V$ atau $T$ justru memperbesar nilai waktu opsi dan memperlambat kontraksi!
- **Perambatan galat linear:** kemiringan log-log `dd_err_sd` terhadap $\nu$ rata-rata `1,0003` (`99,83%` set di `[0,85; 1,15]`, `H5` `tercapai`) dan tak bias pada orde utama (`99,19%`, `H6` `tercapai`).

## Ringkasan Hasil (`outputs/day022i/results.json`)

- **Seed:** `2026121135` | **Spec SHA-256:** `a156e2087c4f93010c598c50c6f297751cdaf7f7217955ada4ffd137e43a15f2`
- **Grid Checksum (FNV-1a):** `e0e1aef9e0647251` (paritas worker `1/2/4/8` pada grid mini = `f79b63d6046c2261`)
- **Arsip `grid.csv.gz`:** `259.200` baris, `11.690.328` byte (`> 8 MiB`, disimpan tak terlacak di `outputs/day022i/`)
- **Runtime:** `80,206 s` (`4` worker, `arm64`, `go1.27.4`, RSS puncak `88,73 MB`)
- **Kriteria (`K01`–`K14`):** `8` `tercapai`, `6` `belum tercapai` (`K03`, `K06`, `K07`, `K10`, `K11`, `K12`), `0` `sebagian`, `0` `hampa`.

## Perintah

```bash
go test ./...
go vet ./...
go test -race ./...
go run ./cmd/hyangyak --check-parity
go run ./cmd/hyangyak --workers 4 --out ../../../outputs/day022i
```
