# Piaohao (`day022j`, Q32) — Run Bank Diamond–Dybvig & Pohon Keputusan Bercabang

Proyek **quant** skala penuh dalam **Go (`go 1.22+`, stdlib murni, `0` `require` eksternal)** untuk memodelkan run bank **Diamond–Dybvig** dengan layanan berurutan, pohon klasifikasi ekuilibrium bercabang (`24` cabang bernama), ekuilibrium campuran simetris, dan ambang sunspot.

## Pertanyaan Tunggal

*Pada bank Diamond–Dybvig dengan layanan berurutan, kapan ekuilibrium "tidak ada run" ada, kapan ekuilibrium "semua menarik" ada, kapan keduanya ada (ekuilibrium ganda), dan pada probabilitas sunspot berapa deposan ex-ante lebih baik menyimpan sendiri daripada menitipkan ke bank; dan apakah klasifikasi bercabang yang dihitung lewat hitungan jumlah penarik selalu sama dengan enumerasi penuh seluruh profil strategi?*

**Jawaban singkat (dari `outputs/day022j/results.json`):**
- **Kesetaraan enumerasi penuh:** Klasifikasi hitungan $k$ cocok **100%** (`0` ketidakcocokan, `A3`/`H1`) dengan enumerasi penuh $2^{n_p}$ untuk seluruh konfigurasi $N \le 8$.
- **Peta ekuilibrium (`117.612` konfigurasi):** `EQ_UNIQ_NORUN` (`2.976`), `EQ_UNIQ_RUN` (`85.117`), `EQ_MULTI` (`28.440`), `EQ_NONE_STRICT` (`1.079`: `1.078` pada $W=0$ dengan $n_e \ge 1$ dan `1` pengecualian `N04_C00_R08_L06_ne03`). Ekuilibrium run penuh ketat muncul di `96,53%` konfigurasi (`H2`).
- **Ambang sunspot (`58.806` kasus):** `S_NA` (`19.092`), `S_NO_GAIN` (`16.475`), `S_ALWAYS` (`570`), `S_THRESH` (`22.669`, rata-rata $s^* = 0,6443$).

## Ringkasan Hasil (`outputs/day022j/results.json`)

- **Seed:** `2026121132` | **Spec SHA-256:** `2e700696c16ea6e9382a3d3472a5801fc3a0bb1db47ae1de550ca2599f239880`
- **Grid Checksum (FNV-1a):** `ef1071e8b7460799` (identik 2× full run; paritas worker `1/2/4/8` = `a0ebf074a8025e44`)
- **Arsip:** `grid.csv.gz` (`316.625` byte) dan `configs.csv.gz` (`709.516` byte), keduanya `<= 8 MiB` dan terlacak.
- **Runtime:** `3,805 s` (`2` worker, `arm64`, `go1.27.4`, RSS puncak `65,03 MB`)
- **Kriteria (`K01`–`K14`):** `13` `tercapai`, `1` `belum tercapai` (`K08` karena `H7` saat $W=0, n_e=0$ memberi `wait(0)=R > 0` sehingga `k=0` ketat pada `286` konfigurasi, `572` pelanggaran; `K09` kini `tercapai` dengan `H8 mono_prop = 1,0` setelah perbaikan arah ketidaksamaan nonincreasing $s^*$ terhadap $\pi$), `0` `sebagian`, `0` `hampa`.

## Perintah

```bash
go test ./...
go vet ./...
go test -race ./...
go run ./cmd/piaohao --check-parity
go run ./cmd/piaohao --workers 2 --out ../../../outputs/day022j
```
