# Onggi (`day024f` — Konsep Q13: Opsi Rusia Perpetual Shepp–Shiryaev & Penghentian Optimal)

Proyek quant skala penuh berbasis TypeScript (`Node v24.21.0`, `arm64`, `0` dependensi runtime; hanya modul bawaan Node dan `devDependencies` terpin eksak `typescript@5.8.2`, `@types/node@22.13.10`) untuk klasifikasi eksak batas bebas opsi Rusia perpetual Shepp–Shiryaev pada **`607.500.000.000.000.000.000`** (`6,075 × 10^20`) sel (`121.500.000` baris × `5 × 10^{12}` titik `y = ln ψ`), verifikasi brute force sel demi sel pada **`243.000.000.000`** sel (`2.430` jendela × `10^8` sel), kuantifikasi lebar kabur *smooth fit*, batas bebas numerik LCP vs tertutup (`12 × 4`), batas berjatuh tempo terhingga (`12 × 9`), dan kebijakan ambang Monte Carlo (`576 + 24` run).

> **Catatan Kejujuran Skala:** Seluruh `607.500.000.000.000.000.000` sel (`cells_classified`) diklasifikasikan secara eksak lewat batas bebas tertutup `b*`, penghitungan indeks bilangan bulat, dan verifikasi langsung `h'(ψ)` pada `±3` indeks di sekitar batas (`BigInt` di luar hot-loop, karena melampaui `2^64`). Hanya subset `243.000.000.000` sel (`cells_evaluated_bruteforce`) yang dievaluasi satu per satu secara brute force. Pertambahan ukuran `50.000×` dari `day024e` (dan `2.500.000.000×` dari `day024d`) berasal dari penghalusan grid `y = ln ψ` (`Δy = 10^{-12}`), bukan dari biaya komputasi yang naik `50.000×`.

## Ringkasan Hasil Final (`outputs/day024f/results.json`)

| Metrik | Nilai Terukur (Run 2 Final) |
|---|---|
| `spec_sha256` | `5b2e07cae37432bdb235f11aa8a41ff738ff18a8be542418a764b88fdaecc712` |
| `grid_checksum_fnv1a` | `d2d3f686b872dcce` (identik 2× full run & `5/5` arsip `.csv.gz`) |
| Paritas worker `1/2/4/8` & `--jitless` vs JIT | `3c90ab32b3d2cfc8` (grid mini, identik bit-demi-bit) |
| `cells_classified` / `rows_layer_a` | `607.500.000.000.000.000.000` / `121.500.000` (`549.212.118.403.016.391.360` berhenti = `90,41%`, `58.287.881.596.983.608.640` lanjut = `9,59%`) |
| `cells_evaluated_bruteforce` / `rows_bruteforce` | `243.000.000.000` / `2.430` (`H1 = 0` berselisih, `H2 = 0` pelanggaran dominansi, `n_boundary_fixed = 6.902`) |
| Kriteria (`criteria_summary`) | **`13/14` `tercapai`**, `0` `sebagian`, **`1` `belum tercapai` (`K09`: `H7`)**, `0` `hampa`, `vacuous_flags = []` |
| Jangkar (`A1`–`A10`) | **`10/10` `tercapai`** (`A1 = 8,527e-14`, `A2 = 5,684e-14`, `A3 = 1,957e-16`, `A4 = 3,553e-15`, `A5 = 0,980 <= 2,0`, `A6 = 2,359 <= 3,570`, `A7 = 2,587 <= 3,570`, `A8 = 0`, `A9 = 0`, `A10 = 3,735e-12`) |
| Hipotesis (`H1`–`H10`) | **`9/10` `tercapai`** (`H1 = 0`, `H2 = 0`, `H3 = 1,0`, `H4 = 1,0`, `H5 = 11/12`, `H6 = 12/12`, `H8 = 0`, `H9 = 0`, `H10 = 12/12`), **`1/10` `belum tercapai`** (`H7 = 0/2.426` untuk uji literal `V_ext <= ψ`, sedangkan zona `fuzzy_count / fuzzy_pred ∈ [1/3, 3]` tercapai pada `2.426/2.426 = 100%`) |
| Klaim utama (`K12`) | `tercapai` (`main_claim_failed = false`; keempat syarat gagal (a)–(d) `false`) |
| Runtime (`4` worker, `nice -n 10`) | `1.924,42 s` (`classify = 80,85 s` = `2,66 µs/baris` 1-inti; `bruteforce = 682,00 s` = `11,23 ns/sel` 1-inti; `Lapis B = 1,45 s`; `Lapis C = 849,74 s`; `jangkar = 16,58 s`; Run 1 `1.874,97 s`) |
| Memori puncak & GC | `1.718,48 MB` (`<= 2.048 MB`), `loop_allocs = 0` (proksi GC, `heap_delta = 150.568 B`) |
| Volume & tes | `26` berkas terlacak (`<= 60`), `1` tes (`tests/selftest.test.ts`), `logic_lines_total = 4.390` (`catalog = 44`, `non_catalog = 4.346`), `theory_items = 24/24` |

## Perintah

```bash
npm ci
npm run build
npm test
npm run small
npm run workers
npm run verify
npm run run
```

CLI mendukung `--mode small|full`, `--workers N`, `--out DIR`, `--check-parity`, `--compare-with PATH`, `--dump-rows PATH`, dan `--dump-cells ROW I0 N`.

## Artefak Keluaran (`outputs/day024f/`)

- `results.json` (`15.343` B)
- `russian_atlas.csv.gz` (`7.765.545` B, `227.800` baris agregat `by_sigma_lambda` & `by_mu_beta`)
- `russian_rows_sample.csv.gz` (`1.027.420` B, `20.000` sampel baris deterministik)
- `bruteforce.csv.gz` (`76.011` B, `2.430` jendela × `10^8` sel)
- `free_boundary.csv.gz` (`4.282` B, `156` titik LCP perpetual & jatuh tempo terhingga)
- `mc_policy.csv.gz` (`20.788` B, `600` run konvergensi & jangkar `10^6` lintasan)

Lihat `SPEC.md` untuk spesifikasi terkunci dan `docs/project-explanations/day024f_quant_onggi-russian.md` untuk penjelasan lengkap 11 bagian.
