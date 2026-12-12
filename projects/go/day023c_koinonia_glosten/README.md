# Koinonia (`day023c`) — Spread Glosten–Milgrom & Pembelajaran Harga

Proyek quant skala penuh (konsep **Q28**, Go 1.22+ standard library murni) yang menyelidiki mekanisme pembentukan spread *bid–ask* akibat seleksi merugikan (*adverse selection*) pada model Glosten–Milgrom dua keadaan $V \in \{0, 1\}$.

## Pertanyaan Tunggal

> Pada model Glosten–Milgrom dengan nilai aset dua keadaan $V \in \{0, 1\}$, apakah kuotasi tertutup $\text{ask} = \mathbb{E}[V \mid \text{beli}]$ dan $\text{bid} = \mathbb{E}[V \mid \text{jual}]$ menghasilkan spread positif yang meningkat dalam proporsi trader berinformasi $\mu$, apakah posterior pembuat pasar merupakan martingale yang konvergen ke nilai sebenarnya, dan bagaimana laju keuntungan harapan trader berinformasi $\mu \cdot G(\mu)$ bergantung pada $\mu$ (menyimpang dari monotonitas)?

## Ringkasan Hasil (`results.json`)

- **Sel grid:** `858` sel (`13` nilai $\mu \times 11$ prior $p_0 \times 3$ arah tak berinformasi $q \times 2$ nilai sebenarnya $V \in \{0, 1\}$), masing-masing dievaluasi secara eksak untuk $t = 0 \dots 300$ perdagangan menggunakan bobot $\text{Binomial}(t, b_V)$.
- **Kriteria:** `14/14` **tercapai** (`0` belum tercapai, `0` sebagian, `0` hampa, `0` belum diketahui).
- **Jangkar `A1`–`A10`:** `10/10` tercapai (`A1 = 0`, `A2 = 1.110e-16`, `A3 = 1.665e-15`, `A4 = 1.521e-14`, `A5 = 0.7933 <= 2.6901`, `A6 = 9.075e-17`, `A7 = 1.229e-16`, `A8 = 1.776e-15`, `A9 = 0.9515 <= 2.6901`, `A10 = 0`).
- **Hipotesis `H1`–`H10`:** `10/10` tercapai (`H1`–`H5`, `H7`, `H9`–`H10` masing-masing `0` pelanggaran; `H6 = 770/792 = 97,22% >= 95%`; `H8 = 33/33 = 100% >= 95%`, puncak interior $\mu \in \{0,50; 0,60; 0,70\}$).
- **Checksum & Kinerja:** `grid_checksum_fnv1a = 5141ab3182642bfe`, `worker_parity_checksum = 1e4d170ff41d2155` (identik untuk 1/2/4/8 worker), runtime `0,631 s` (`workers = 2`), puncak RSS `13,72 MB`.
- **Arsip keluaran:** `outputs/day023c/cells.csv.gz` (`38.416` B, `858` baris data), `outputs/day023c/paths.csv.gz` (`231.640` B, `8.580` baris data), dan `outputs/day023c/results.json`.
- **Volume & Standar:** `logic_lines_total = 1613` (`42` catalog + `1571` non-catalog), `theory_items_total = theory_items_unique = 22`, `1` berkas tes (`selftest_test.go`).

## Cara Menjalankan

```bash
cd projects/go/day023c_koinonia_glosten
go vet ./...
go test -v -count=1 ./...
go run ./cmd/koinonia --mode small
go run ./cmd/koinonia --check-parity
go run ./cmd/koinonia --mode full --workers 2 --out ../../../outputs/day023c
```
