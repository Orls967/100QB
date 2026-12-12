# `day024c` — Hanok (Q40: Prepayment PSA 4,86 Juta Sel, OAS Hull–White, Konveksitas Negatif, dan Punuk Biaya Opsi MBS)

Proyek quant skala penuh (Go `1.22+`, hanya standard library, `0` baris `require` eksternal) yang mengkaji sekuritas pass-through KPR (MBS) dan strip IO/PO dalam tiga lapis deterministik:

- **Lapis A (`4.860.000` sel = `50×` skala sim terbesar `97.200`, `108.000` seri):** mesin arus kas PSA deterministik dialirkan dengan tabel faktor anuitas, tabel `SMM`, dan tabel pangkat diskonto (`loop_allocs = 0`).
- **Lapis B (`810` sel × `2.048` lintasan × `360` bulan × `3` kurva):** OAS dan Z-spread di bawah Hull–White satu faktor simulasi eksak, model prepayment `M0`/`M1`/`M2` (S-curve refinancing + burnout), biaya opsi, durasi/konveksitas efektif, dan dekomposisi IO/PO dengan CRN.
- **Lapis C (`12` sel × `3` ukuran × `16` seed):** uji konvergensi Monte Carlo $O(n^{-1/2})$.

## Perintah

```bash
go vet ./...
go test -v -count=1 ./...
go test -race -count=1 ./...
go run ./cmd/hanok --mode small
go run ./cmd/hanok --check-parity
nice -n 10 go run ./cmd/hanok --workers 4 --out ../../../outputs/day024c
# Opsional (tidak dilacak git, luar repo):
# nice -n 10 go run ./cmd/hanok --workers 4 --out /tmp/hanok_out --dump-full /tmp/day024c_full.csv.gz
```

## Ringkasan Hasil (`outputs/day024c/results.json`)

- **`spec_sha256`:** `244c7387c0d5b0610d5d66257da33252641189be5b3d6440155ec8d4683204a5`
- **`grid_checksum_fnv1a`:** `1ad394ac9747791c` (identik 2× full run; digest Lapis A `26f4c9c4f6ae02a3`, B `67a1151811841d8b`, C `ba25169c6eade099`; paritas worker `1/2/4/8` = `f30a32ef40f755a5`)
- **Kriteria:** **`14/14` `tercapai`** (`0` `sebagian`, `0` `belum tercapai`, `0` `hampa`, `vacuous_flags = []`)
- **Jangkar & Hipotesis:** `10/10` jangkar (`A1`–`A10`) `tercapai`; `10/10` hipotesis (`H1`–`H10`) `tercapai`
- **Runtime:** `33,693 dtk` (`4` worker, Lapis A `4,240 s`, Lapis B `15,745 s`, Lapis C `10,400 s`, jangkar `2,871 s`, `go1.27.4`, `arm64`, puncak RSS `441,08 MB`, `loop_allocs = 0`)
- **Volume:** `logic_lines_total = 3.472` (`catalog = 130`, `non_catalog = 3.342`), `theory_items_total = theory_items_unique = 24`, `1` fungsi tes (`TestHanokSelftest`), `21` berkas terlacak (`<= 60`)
