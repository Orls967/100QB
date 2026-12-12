# Wuxing (`day023f`) — Ukuran Risiko Entropik, Dual KL, & Sensitivitas Ekor Berat

Proyek quant skala penuh (konsep **Q49**, Go 1.22+ standard library murni) yang menyelidiki ukuran risiko entropik $\rho_\theta(L) = \frac{1}{\theta} \ln \mathbb{E}[e^{\theta L}]$ pada `17` distribusi kerugian, `28` pasangan aditivitas independen, `9` penyeberangan CVaR Gaussian, dan `3` sel sensitivitas ekor berat $t_3$ terpotong.

## Pertanyaan Tunggal

> Untuk kerugian $L$ dan ukuran risiko entropik $\rho_\theta(L) = \frac{1}{\theta} \ln \mathbb{E}[e^{\theta L}]$, apakah $\rho_\theta$ berada di antara $\mathbb{E}[L]$ dan batas atas esensial, naik dalam $\theta$, aditif untuk risiko independen, sama dengan nilai maksimum dual $\max_Q \{ \mathbb{E}_Q[L] - \text{KL}(Q\|P)/\theta \}$ yang dicapai oleh distribusi miring $Q^* \propto e^{\theta L} P$, dan seberapa sensitif terhadap pemotongan ekor ketika momen eksponensial tak terbatas?

## Ringkasan Hasil (`results.json`)

- **Sel grid:** `756` sel (`408` sel dasar: `17` distribusi $\times$ `24` $\theta$; `336` sel aditivitas: `28` pasangan $\times$ `12` $\theta$; `9` sel penyeberangan CVaR Gaussian; `3` sel ekor berat $t_3$ terpotong di $\theta = 0,5$).
- **Kriteria:** **`14/14` `tercapai`** (`0` belum tercapai, `0` sebagian, `0` hampa, `0` belum diketahui).
- **Jangkar `A1`–`A10`:** `10/10` tercapai (`A1` rasio maks `0,0146 <= 1,0`: `bern = 1,459e-14`, `gauss = 1,616e-13`, `unif = 5,639e-12`, `gamma = 2,679e-11`; `A2 = 6,051e-13`; `A3 = 8,059e-9`; `A4 = 1,243e-13`; `A5 = 1,210e-7`; `A6 = 8,080e-7`; `A7 = 4,075e-14`; `A8 = 0`; `A9 = 2,102 <= 2,498`; `A10 = 0`).
- **Hipotesis `H1`–`H10`:** `10/10` tercapai (`H1`–`H3`, `H5`–`H7`, `H9`–`H10` seluruhnya `0` pelanggaran; `H4 max_err = 1,116e-8 <= 1e-7`; `H8` rasio $\rho(40)/\rho(10) = 19,37 >= 5$).
- **Checksum & Kinerja:** `grid_checksum_fnv1a = 8a309e4c76dd228d`, `worker_parity_checksum = b1c7f6ec9eb3b8c8` (identik `1/2/4/8` worker), runtime `3,190 s` (`workers = 2`), puncak RSS `12,56 MB`.
- **Arsip keluaran:** `outputs/day023f/cells.csv.gz` (`15.238` B, `408` baris data), `outputs/day023f/additive.csv.gz` (`6.783` B, `336` baris data), dan `outputs/day023f/results.json`.
- **Volume & Standar:** `logic_lines_total = 1803` (`136` catalog + `1667` non-catalog), `theory_items_total = theory_items_unique = 22`, `1` berkas tes (`selftest_test.go`).

## Cara Menjalankan

```bash
cd projects/go/day023f_wuxing_entropic
go vet ./...
go test -v -count=1 ./...
go run ./cmd/wuxing --mode small
go run ./cmd/wuxing --check-parity
go run ./cmd/wuxing --mode full --workers 2 --out ../../../outputs/day023f
```
