# Pnyx (`day023a`, Q31) — Lelang Harga Pertama, Ekuilibrium Bayes–Nash, dan Dinamika Respons Terbaik

Proyek **quant** skala penuh dalam **Go (`go 1.22+`, stdlib murni, `0` `require` eksternal)** untuk memverifikasi ekuilibrium Bayes–Nash tertutup $b(v) = \kappa v$ pada lelang harga pertama nilai privat independen ($F(v) = v^\alpha$), kesetaraan pendapatan terhadap lelang harga kedua $\mathbb{E}[b(V_{(1)})] = \mathbb{E}[V_{(2)}]$, serta peta kekonvergenan vs osilasi dinamika respons terbaik diredam $\sigma \leftarrow (1-\lambda)\sigma + \lambda \cdot \text{BR}$ pada versi diskret (`896` sel × `3` titik awal = `2.688` run, masing-masing `1.500` ronde).

## Pertanyaan Tunggal

*Pada lelang harga pertama dengan $n$ penawar simetris bernilai independen $F(v) = v^\alpha$ di $[0, 1]$, apakah strategi $b(v) = \kappa v$ dengan $\kappa = \frac{(n-1)\alpha}{(n-1)\alpha + 1}$ adalah ekuilibrium Bayes–Nash dengan pendapatan sama dengan lelang harga kedua, dan seberapa sering dinamika respons terbaik yang diredam dengan faktor $\lambda$ konvergen ke strategi itu pada versi diskret (nilai dan tawaran pada kisi), dibandingkan gagal menetap (berosilasi) pada $\lambda$ besar?*

**Jawaban singkat (dari `outputs/day023a/results.json`):**
- **BNE tertutup & kesetaraan pendapatan (terkonfirmasi eksak):** Optimasi pencarian emas mengonfirmasi $b(v) = \kappa v$ hingga `4,912e-9` (`A1`), kesetaraan pendapatan $\kappa n\alpha/(n\alpha+1) = \mathbb{E}[V_{(2)}]$ cocok hingga `1,248e-11` di seluruh `32` pasangan `(n, α)` (`A4`/`H5`), dan $\kappa$ naik tegas dalam $n$ maupun $\alpha$ (`H7`: `0` pelanggaran).
- **Dinamika diredam vs tanpa peredam:** Peredam kecil $\lambda = 0,02$ menetap pada `331/384 = 86,20%` run (`100%` atau `240/240` pada $n \cdot \alpha < 15$ dengan `err_final ≈ 0,0026–0,0058`, namun gagal menetap pada `53` run ber-ekor curam $n \cdot \alpha \ge 15$ akibat diskretisasi kisi, sehingga `H1` `< 0,95` dan syarat gagal `(b)` pada `K12` jujur berstatus `belum tercapai`). Sebaliknya, tanpa peredam ($\lambda = 1$, $n \ge 3$) berosilasi pada `308/336 = 91,67%` run (`H2`), peredam menurunkan galat akhir pada `99,22%` kelompok (`H3`), resolusi tawaran $B = 80$ mengungguli $B = 40$ pada `91,67%` kelompok (`H4`), dan di antara `1.430` run konvergen, pendapatan dekat BNE (`97,97%`, `H6`), strategi monoton (`98,95%`, `H8`), serta independen titik awal (`456/459 = 99,35%`, `H10`).
- **Temuan plasebo `H9` (`n = 2, α = 1`):** Dari titik awal seragam `S0`, seluruh $\lambda$ (termasuk $\lambda = 1$) menetap tepat di BNE (`err_final <= 0,00625`), namun dari titik awal acak Dirichlet `S1`/`S2` pada $\lambda \ge 0,10$ muncul siklus batas diskret (`26/84` pelanggaran, `max_err_final = 0,0792`), sedangkan pada $\lambda \le 0,05$ seluruh `36/36` run lulus.

## Ringkasan Hasil (`outputs/day023a/results.json`)

- **Seed:** `2026121231` | **Spec SHA-256:** `9cb212dfbc61d085694c4f98f938a40bdf35cd0e605c2202e0876c6c8313d303`
- **Grid Checksum (FNV-1a):** `26bf4f681a096f08` (identik 2× full run; paritas worker `1/2/4/8` in-run `6a608fe0d33262d9`, CLI `--check-parity` `83c748fb5f55ee1b`)
- **Arsip:** `grid.csv.gz` (`45.895` byte, `896` baris) dan `runs.csv.gz` (`109.852` byte, `2.688` baris), keduanya `<= 8 MiB` dan terlacak; `results.json` (`26.393` byte)
- **Runtime:** `9,917 s` (`2` worker, `arm64`, `go1.27.4`, RSS puncak `9,38 MB`)
- **Volume Kode:** `logic_lines_total = 1.997` (`catalog = 48`, `non_catalog = 1.949`), `theory_items_total = theory_items_unique = 22`, `tests_count = 1` (`TestPnyxSelftest`)
- **Kriteria (`K01`–`K14`):** `11` `tercapai`, `3` `belum tercapai` (`K06` via `H1 = 0,8620 < 0,95`, `K10` via `H9 = 26/84`, `K12` karena syarat gagal `(b)` `b_small_damping_failed = true`), `0` `sebagian`, `0` `hampa`, `vacuous_flags = []`.

## Perintah

```bash
go test ./...
go vet ./...
go test -race ./...
go run ./cmd/pnyx --mode small
go run ./cmd/pnyx --check-parity
go run ./cmd/pnyx --workers 2 --out ../../../outputs/day023a
```
