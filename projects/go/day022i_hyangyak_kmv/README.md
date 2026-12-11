# Hyangyak (`day022i`, Q35) — Jarak ke Gagal Bayar Merton/KMV

Proyek **quant** skala penuh dalam **Go (`go 1.22+`, stdlib murni, `0` `require` eksternal)** untuk memodelkan inversi **Merton/KMV** $(V, \sigma_V)$ dari $(E, \sigma_E)$ lewat iterasi titik tetap pada `43.200` set parameter dan **`26.827.200` penyelesaian titik tetap**.

## Pertanyaan Tunggal

*Pada model Merton ekuitas $E$ adalah opsi beli atas aset perusahaan $V$ dengan utang $D$ jatuh tempo $T$; bila hanya $E$ dan $\sigma_E$ teramati, apakah iterasi titik tetap KMV untuk $(V, \sigma_V)$ selalu konvergen, bagaimana jumlah iterasinya bergantung pada leverage $L = D/V$, $\sigma_V$, dan $T$, dan seberapa besar galat pengukuran $E$ dan $\sigma_E$ merambat ke jarak ke gagal bayar $d_2$?*

**Jawaban singkat (dari `outputs/day022i/results.json` & `diagnostics.json`):**
- **Konvergensi lambat sah pada sudut *deep-OTM*:** `43.092/43.200` set tanpa derau konvergen dalam `<= 1.000` iterasi; tepat `108` set pada $L \ge 1,2, \sigma_V \le 0,10, T \le 1,5$ ($d_1 \in [-16,21; -6,15]$, $|g'| \le 0,9963$) membutuhkan `1.002`–`5.701` iterasi (`diagnostics.json`: seluruh `108/108` konvergen dalam batas `100.000`, `max_err_100k = 2,84e-9`, dan Newton 2D log-domain konvergen pada seluruh `43.200/43.200` set dengan `max_err = 1,49e-9`). Di bawah derau, `58.386` dari `26.784.000` penyelesaian melampaui plafon `1.000` iterasi (`max_wilson = 2,58e-3 > 1e-4`, `H9`: `belum tercapai`).
- **Ketergantungan iterasi:** `iter_exact` monoton naik terhadap leverage $L$ pada **`100%` (`1.440/1.440`)** kelompok (`H2` `tercapai`), namun **tidak** monoton turun terhadap $\sigma_V$ (`26,39%`, `H3`) atau $T$ (`43,61%`, `H4`) karena untuk $L < 1$ kenaikan $\sigma_V$ atau $T$ memperbesar nilai waktu opsi dan memperlambat kontraksi.
- **Perambatan galat linear:** kemiringan log-log `dd_err_sd` terhadap $\nu$ rata-rata `~1,00` (`99,77%` set di `[0,85; 1,15]`, `H5` `tercapai`) dan tak bias pada orde utama (`99,34%`, `H6` `tercapai`).

## Ringkasan Hasil (`outputs/day022i/results.json`)

- **Seed:** `2026121135` | **Spec SHA-256:** `a156e2087c4f93010c598c50c6f297751cdaf7f7217955ada4ffd137e43a15f2`
- **Grid Checksum (FNV-1a):** `e96fc4e6adf9b410` (identik 2× full run; paritas worker `1/2/4/8` pada grid mini = `44e450930e97ed36`)
- **Arsip `grid.csv.gz`:** `259.200` baris, `11.715.777` byte (`> 8 MiB`, tetap tak terlacak di `outputs/day022i/`); diagnostik `outputs/day022i/diagnostics.json` terlacak.
- **Runtime:** `36,746 s` (`4` worker, `arm64`, `go1.27.4`, RSS puncak `87,41 MB`; turun dari `80,206 s`, percepatan `2,18×`)
- **Kriteria (`K01`–`K14`):** `9` `tercapai`, `5` `belum tercapai` (`K03`, `K06`, `K07`, `K11`, `K12`; `A5 = 4,44e-5`, `H2 = 1,0`, `H8 = 0` dan `K10` kini `tercapai`), `0` `sebagian`, `0` `hampa`.

## Perintah

```bash
go test ./...
go vet ./...
go test -race ./...
go run ./cmd/hyangyak --check-parity
go run ./cmd/hyangyak --workers 4 --out ../../../outputs/day022i
```
