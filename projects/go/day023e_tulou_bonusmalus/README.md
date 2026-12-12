# Tulou (`day023e`) — Sistem Bonus–Malus, Relativitas Optimal, & Efisiensi Loimaranta

Proyek quant skala penuh (konsep **Q37**, Go 1.22+ standard library murni) yang menyelidiki rantai Markov kelas premi sistem bonus–malus (`0..S`) dengan klaim $\text{Poisson}(\lambda)$ di bawah heterogenitas $\text{Gamma}(a, \text{rata-rata } m)$, relativitas optimal Bayes $\mathbb{E}[\lambda \mid c]$, efisiensi Loimaranta $\eta(\lambda)$, dan waktu pencampuran $t_{\text{mix}}(\lambda)$.

## Pertanyaan Tunggal

> Pada sistem bonus-malus dengan kelas `0..S` (bebas klaim turun satu kelas, tiap klaim naik `k` kelas, batas atas `S`) dan klaim Poisson $\lambda$ dengan $\lambda$ heterogen Gamma, apakah distribusi stasioner rantai kelas, relativitas optimal $\mathbb{E}[\lambda \mid \text{kelas}]$ (monoton naik dalam kelas), dan efisiensi Loimaranta $\eta(\lambda)$ berperilaku seperti teori, dan bagaimana kekuatan penalti $k$ dan jumlah kelas $S$ menentukan porsi varians $\lambda$ yang dijelaskan sistem ($R^2$) serta lamanya sistem mencapai keadaan stasioner?

## Ringkasan Hasil (`results.json`)

- **Sel grid:** `570` sel (`480` sel $\lambda$ untuk $S \in \{5, 9, 14\} \times k \in \{1..4\} \times 40$ titik $\lambda \in [0,02; 0,60]$, `72` sel portofolio $a \in \{0,5; 1; 3\} \times m \in \{0,08; 0,15\} \times S \times k$, dan `18` sel plasebo $k = 0$).
- **Kriteria:** **`12/14` `tercapai`**, **`2/14` `belum tercapai`** (`K09` & `K12` karena `H6 = 13/18 = 72,22% < 75%`), `0` sebagian, `0` hampa, `0` belum diketahui.
- **Jangkar `A1`–`A10`:** `10/10` tercapai (`A1 = 1,329e-13`, `A2 = 0`, `A3 = 3,644e-12`, `A4 = 7,922e-12`, `A5 = 2,354e-12`, `A6 = 4,441e-16`, `A7 = 4,325e-8`, `A8 = 1,926e-16`, `A9 = 1,534 <= 2,498`, `A10 = 0`).
- **Hipotesis `H1`–`H10`:** `9/10` tercapai (`H1`–`H5`, `H7`–`H10` seluruhnya `0` pelanggaran), `H6` **jujur `belum tercapai`** (`13/18 = 72,22% < 75%`: `k=1` menang di `a=0,5, m=0,15, S ∈ {5, 9}` dan `k=4` menang di `m=0,08, S` besar).
- **Checksum & Kinerja:** `grid_checksum_fnv1a = 6bf85e4de1636976`, `worker_parity_checksum = 50ee5aee995b4c2d` (identik `1/2/4/8` worker), runtime `0,180 s` (`workers = 2`), puncak RSS `9,38 MB`.
- **Arsip keluaran:** `outputs/day023e/lambda.csv.gz` (`12.630` B, `480` baris data), `outputs/day023e/portfolio.csv.gz` (`13.837` B, `930` baris kelas), dan `outputs/day023e/results.json`.
- **Volume & Standar:** `logic_lines_total = 1755` (`223` catalog + `1532` non-catalog), `theory_items_total = theory_items_unique = 22`, `1` berkas tes (`selftest_test.go`).

## Cara Menjalankan

```bash
cd projects/go/day023e_tulou_bonusmalus
go vet ./...
go test -v -count=1 ./...
go run ./cmd/tulou --mode small
go run ./cmd/tulou --check-parity
go run ./cmd/tulou --mode full --workers 2 --out ../../../outputs/day023e
```
