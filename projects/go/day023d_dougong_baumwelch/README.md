# Dougong (`day023d`) — Baum–Welch untuk HMM Diskret & Batas Identifiabilitas BIC

Proyek quant skala penuh (konsep **Q43**, Go 1.22+ standard library murni) yang menyelidiki algoritma **Baum–Welch (EM)** pada model Markov tersembunyi (HMM) diskret $K = 2$ keadaan tersembunyi dan $M = 3$ simbol teramati, lengkap dengan *forward–backward* berskala, Viterbi ruang log, pelurusan label, dan pemilihan jumlah keadaan dengan **BIC** ($K = 1$ vs $K = 2$).

## Pertanyaan Tunggal

> Pada HMM diskret dengan $K = 2$ keadaan tersembunyi dan $M = 3$ simbol teramati, apakah algoritma Baum–Welch menaikkan log-likelihood secara monoton dan menemukan parameter pada atau di atas log-likelihood parameter sebenarnya, bagaimana galat pemulihan transisi $A$ dan jumlah iterasi bergantung pada persistensi $\rho$, pemisahan emisi, dan panjang data $T$, dan kapan BIC memilih $K = 2$ atas $K = 1$ (batas identifiabilitas)?

## Ringkasan Hasil (`results.json`)

- **Sel grid:** `39` sel (`36` sel HMM: $\rho \in \{0,6; 0,8; 0,9; 0,97\} \times \{\text{lemah}, \text{sedang}, \text{kuat}\} \times T \in \{100, 200, 400\}$ + `3` sel plasebo iid), masing-masing `24` dataset (`936` dataset) dan `4` mulai-ulang EM (`Dirichlet(3)`).
- **Kriteria:** `14/14` **tercapai** (`0` belum tercapai, `0` sebagian, `0` hampa, `0` belum diketahui).
- **Jangkar `A1`–`A10`:** `10/10` tercapai (`A1 = 2,665e-15`, `A2 = 3,695e-12`, `A3 = 3,553e-15`, `A4 = 1,332e-15`, `A5 = 1,898e-14`, `A6 = 4,974e-13`, `A7 = 9,263e-10`, `A8 = 1,311 <= 2,690`, `A9 = 0,448 <= 2,690`, `A10 = 0`).
- **Hipotesis `H1`–`H10`:** `10/10` tercapai (`H1 = 0` pelanggaran monotonitas, `H2 = 853/864 = 98,73% >= 95%`, `H3 = 0` pelanggaran Viterbi, `H4 = 12/12 = 100%`, `H5 = 0` pelanggaran, `H6 = 142/144 = 98,61%`, `H7 = 11/12 = 91,67%`, `H8 = 0` pelanggaran `max_err = 1,705e-13`, `H9 = 72/72 = 100%` plasebo iid memilih $K=1$, `H10 = 0/24 = 0% <= 50%` pada $\rho=0,6$, `lemah`, $T=400$).
- **Checksum & Kinerja:** `grid_checksum_fnv1a = 8d1436f18fad24c4`, `worker_parity_checksum = f7276195d60185d8` (identik `1/2/4/8` worker), runtime `2,089 s` (`workers = 2`), puncak RSS `12,42 MB`.
- **Arsip keluaran:** `outputs/day023d/cells.csv.gz` (`2.410` B, `39` baris data), `outputs/day023d/datasets.csv.gz` (`39.726` B, `936` baris data), dan `outputs/day023d/results.json`.
- **Volume & Standar:** `logic_lines_total = 1929` (`160` catalog + `1769` non-catalog), `theory_items_total = theory_items_unique = 22`, `1` berkas tes (`selftest_test.go`).

## Cara Menjalankan

```bash
cd projects/go/day023d_dougong_baumwelch
go vet ./...
go test -v -count=1 ./...
go run ./cmd/dougong --mode small
go run ./cmd/dougong --check-parity
go run ./cmd/dougong --mode full --workers 2 --out ../../../outputs/day023d
```
