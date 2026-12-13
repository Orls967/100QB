# Xunhuan (`day024g` — Konsep Q45: Perdagangan OU Optimal Leung–Li & Ambang Likuidasi)

Proyek quant skala penuh berbasis TypeScript (Node `>= 20`, `0` dependensi runtime; `devDependencies` terpin eksak `typescript@5.8.2` & `@types/node@22.13.10`) untuk klasifikasi eksak ambang likuidasi optimal Leung–Li pada proses Ornstein–Uhlenbeck di atas `30.375.000.000.000.000.000.000.000` (`3,0375 × 10^{25}`) sel (`22.500` kelas tak berdimensi × `1.350.000` penempatan lokasi-skala = `30.375.000.000` baris × `10^{15}` titik `x`), verifikasi brute force polinomial Taylor lokal sel demi sel pada `243.000.000.000` sel, lebar kabur *smooth fit*, ambang numerik LCP Brennan–Schwartz, dan Monte Carlo kebijakan ambang.

> **Catatan Kejujuran Skala:** Seluruh `30.375.000.000.000.000.000.000.000` sel **diklasifikasikan secara eksak** dengan menyelesaikan ambang tak berdimensi `z*` sekali per kelas (`22.500` kelas), memetakan tiap baris lewat invariansi lokasi-skala OU eksak `b* = θ + z*/s` (`rows_share_class_solution = true`), lalu menghitung `n_sell`/`n_hold` lewat aritmetika indeks bilangan bulat dan pemeriksaan langsung `±3` indeks (`BigInt` di luar hot-loop). Hanya `243.000.000.000` sel (`2.430` jendela × `10^8` sel berurutan) yang **dievaluasi brute force sel demi sel**. Pertambahan skala `50.000×` dari `day024f` berasal dari resolusi kisi `Δx = 10^{-15}` dan sumbu penempatan `(θ, s)`, bukan kenaikan biaya komputasi `50.000×`.

## Ringkasan Hasil Final (`outputs/day024g/results.json`)

- **Kriteria:** **`13/14 tercapai`** (`0` sebagian, `1` belum tercapai [`K09`/`H7`], `0` hampa, `0` belum diketahui; `vacuous_flags = []`). Klaim utama (`K12`, `main_claim_failed = false`) **`tercapai`**.
- **Hash & Integritas:** `spec_sha256 = ebf7235d6d38db2cd25327a14801852697a40422c8e71ca011d90573e8744638`, `grid_checksum_fnv1a = 50114ad210a6ba50` (identik 2× full run & seluruh `6/6` arsip `.csv.gz` `cmp -s`, `MTIME = 00000000`), paritas worker `1/2/4/8` & `--jitless` vs JIT = `b9b4960abd1f8cc3`.
- **Skala & Klasifikasi Lapis A:** `cells_classified = 30.375.000.000.000.000.000.000.000` (`total_sell_cells = 14.788.379.246.521.297.949.415.348` [`48,6860%`], `total_hold_cells = 15.586.620.753.478.702.050.584.652` [`51,3140%`]), `boundary_outside_grid_rows = 574.249.762` (`1,8905%`), `n_boundary_fixed_total = 1.141.668.745` (`3,7586%`), `z* ∈ [-1,4209; 3,4073]`.
- **Brute Force (`243.000.000.000` sel):** `H1 = 0` jendela gagal (`62` sel selisih dari `243` miliar sel, maks `1` sel / `0,9992 Δx`), `H2 = 0` pelanggaran dominansi. Pita tak-terbedakan *smooth fit* `fuzzy_count / fuzzy_pred` lulus `[1/3; 3]` pada `2.187/2.196` jendela (`99,59%`, median `1,0078×`), sedangkan uji literal `V_ext <= x - c` (`H7`) gagal (`33/2.196 = 1,50%`, `belum tercapai`) karena akar ganda cembung membuat `V_ext > x - c` pada kedua sisi `b*`.
- **Jangkar & Hipotesis Lain:** Seluruh `10/10` jangkar lulus (`A1 = 1,773e-14`, `A2 = 4,340e-15`, `A3 = 2,065e-13`, `A4 = 6,651e-8`, `A5 = 0,9480`, `A6 = 2,1618`, `A7 = 1,6348`, `A8 = 0`, `A9 = 0`, `A10 = 7,201e-13`), plus `H3 = 0`, `H4 = 1,0` (`150/150`), `H5 = 11/12` (`0,9167`), `H6 = 0` (`22.500/22.500`), `H8 = 1,0` (`33.750.000/33.750.000`), `H9 = 0` (`30.375.000` baris `PLB_TIMESCALE`), `H10 = 10/12` (`0,8333`, `mc_min_se = 4,046e-5`, `mc_max_trunc_bias_bound = 2,464e-11`).
- **Kinerja & Volume:** Runtime final `1.626,86 dtk` (`27,11` menit, `4` worker; kelas `28,22 s`, klasifikasi `502,97 s` [`66,23 ns/baris` 1-inti], brute force `651,19 s` [`10,72 ns/sel` 1-inti], LCP `0,031 s`, MC `394,44 s`, jangkar `0,264 s`), puncak RSS `690,41 MB` (`<= 2.048 MB`), `loop_allocs = 0` (proksi GC, `heap_delta = 246.616 B`), `27` berkas terlacak, `1` tes, `logic_lines_total = 4.827` (`catalog = 34`, `non_catalog = 4.793`), `theory_items_total = theory_items_unique = 24`.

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

Lihat `SPEC.md` untuk spesifikasi terkunci dan `../../../docs/project-explanations/day024g_quant_xunhuan-leungli.md` untuk analisis lengkap.
