# Mesta (`day023b`, Q50) — Indeks Gittins Bandit Bernoulli Berdiskon

Proyek **quant** skala penuh dalam **Go (`go 1.22+`, stdlib murni, `0` `require` eksternal)** untuk mengkalibrasi indeks Gittins $\nu(s, f)$ bandit Bernoulli berdiskon $\beta \in \{0,3; 0,5; 0,7; 0,8\}$ dengan `6` prior Beta (`16.872` sel indeks untuk $s+f \le 36$) dan mengevaluasi secara eksak (pemrograman dinamik dua lengan) nilai optimum $V^*$, nilai kebijakan indeks Gittins $V_{\text{Gi}}$, serta nilai kebijakan serakah $V_{\text{Gr}}$ pada `432` sel kebijakan ($N \in \{24, 30, 36\}$).

## Pertanyaan Tunggal

*Pada bandit Bernoulli berdiskon $\beta$ dengan prior Beta, apakah indeks Gittins $\nu(s, f)$ (nilai pensiun $M$ yang membuat pemain tak peduli antara melanjutkan dan pensiun) memenuhi $\nu \ge \text{rata-rata posterior}$, naik dalam $s$, turun dalam $f$, naik dalam $\beta$; apakah kebijakan "tarik lengan berindeks tertinggi" pada dua lengan mencapai nilai harapan mendekati optimum pemrograman dinamik; dan seberapa jauh kebijakan serakah (rata-rata posterior tertinggi) tertinggal?*

**Jawaban singkat (dari `outputs/day023b/results.json`):**
- **Sifat indeks Gittins (`16.872` sel indeks):** Seluruhnya terpenuhi tanpa satu pun pelanggaran: $\nu \ge m$ (`min_bonus = 2,474e-4`, `H1`), naik dalam $s$ (`H2`), turun dalam $f$ (`H3`), naik dalam $\beta$ (`H4`), dan bonus eksplorasi $\nu - m$ menurun tegas di sepanjang diagonal $s = f$ (`H5`). Kalibrasi pensiun cocok dengan metode *restart-in-state* Katehakis–Veinott hingga `6,095e-14` (`A1`) serta nilai terbitan $\beta = 0,9, \text{Beta}(1,1) = 0,7029$ (`0,702889`, galat `1,081e-5`, `A4`).
- **Kebijakan indeks vs optimum vs serakah (`432` sel kebijakan):** Kebijakan indeks Gittins mencapai nilai mendekati $V^*$ di seluruh `432/432` sel (`max_gap_gi = 1,207e-5 <= 1e-3`, `H6`; dan untuk horizon $N = 36$, `max_gap_gi <= 6,073e-7`), serta selalu tidak lebih buruk daripada kebijakan serakah (`432/432`, `H7`). Sebaliknya, kebijakan serakah tertinggal jauh (`max_gap_gr = 0,07495` pada $\beta = 0,8, N = 36$) karena gagal mengeksplorasi lengan berketidakpastian tinggi yang memiliki rata-rata posterior awal lebih rendah atau sama.

## Ringkasan Hasil (`outputs/day023b/results.json`)

- **Seed:** `2026121250` | **Spec SHA-256:** `038f619dd3925634ec461aeee9171a0b7eeb5c667795a6acf78a0815aa010d65`
- **Grid Checksum (FNV-1a):** `9770b726adb36fa9` (identik 2× full run; paritas worker `1/2/4/8` in-run `145fd454b229af48`, CLI `--check-parity` `145fd454b229af48`)
- **Arsip:** `index.csv.gz` (`401.888` byte, `16.872` baris) dan `policy.csv.gz` (`12.131` byte, `432` baris), keduanya `<= 8 MiB` dan terlacak; `results.json` (`22.948` byte)
- **Runtime:** `1,980 s` (`2` worker, `arm64`, `go1.27.4`, RSS puncak `21,94 MB`)
- **Volume Kode:** `logic_lines_total = 1.943` (`catalog = 43`, `non_catalog = 1.900`), `theory_items_total = theory_items_unique = 22`, `tests_count = 1` (`TestMestaSelftest`)
- **Kriteria (`K01`–`K14`):** **`14/14` `tercapai`**, `0` `belum tercapai`, `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`.

## Perintah

```bash
go test ./...
go vet ./...
go test -race ./...
go run ./cmd/mesta --mode small
go run ./cmd/mesta --check-parity
go run ./cmd/mesta --workers 2 --out ../../../outputs/day023b
```
