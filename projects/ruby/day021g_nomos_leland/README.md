# Day 021g — Nomos (Q12: Hedging Diskret dengan Biaya Transaksi Proporsional dan Volatilitas Modifikasi Leland)

Proyek quant Ruby 3.3+ (`4.0.9`, stdlib murni, `0` gem eksternal, `data_source: "synthetic"`, `seed = 2026121051`).

## Pertanyaan Tunggal
*Apakah delta-hedging diskret dengan volatilitas termodifikasi Leland ($\sigma_L$) menghilangkan defisit replikasi rata-rata di bawah biaya transaksi proporsional, bagaimana distribusi penuh dan ekor biaya hedging berubah terhadap tarif biaya $k$ serta frekuensi rebalancing $N$, dan di rezim bilangan Leland ($Le$) berapa aproksimasi Leland mulai meleset?*

## Ringkasan Hasil (`outputs/day021g/results.json`)
- **Status kriteria (`criteria_summary`):** `14/14 tercapai`, `0/14 sebagian`, `0/14 belum tercapai`, `0/14 hampa`, `0/14 belum diketahui`.
- **`spec_sha256`:** `c31ae449f3d3e52450d59596d5388170e758c43448baa1966948b1ae158a5368`
- **`grid_checksum_fnv1a`:** `0x85b31d5f86e6a200` (deterministik antar-run; paritas worker `1/2/4/8` pada mode `small`: `0x758b9d951911c99d`).
- **Klaim harga Leland (`K04` & `K05`, $k=0.01, N=52$, interior):** `HEDGE_LELAND` `mean_int = +0.0095` (`se = 0.0132`), sedangkan `HEDGE_BS` mengalami defisit `mean_int = -1.0695` (`t_stat = 181.80 >= 2.5758`).
- **Hukum skala biaya transaksi (`K06`):** `alpha_N = 0.4871` ($\in [0.40, 0.60]$) dan `alpha_k = 0.9187` ($\in [0.90, 1.10]$).
- **Rezim $Le \ge 1$ (`K08`):** pada $k=0.04, N=252$, $Le = 2.5332 > 1$ ($\sigma_{L,\text{long}}$ `NaN`) dan galat short call membesar (`t_stat = 4.77 >= 2.5758`).
- **Audit biaya interior vs penuh (`K11`):** pada $k=0.01, N=52$, biaya inisialisasi + penutupan menambah beban sebesar `0.6386` (`mean_full = -0.6291`).

## Perintah
```bash
ruby -Ilib:test test/test_selftest.rb
rake
ruby -Ilib bin/nomos --check-parity
ruby -Ilib bin/nomos --workers 4 --out ../../../outputs/day021g
```
