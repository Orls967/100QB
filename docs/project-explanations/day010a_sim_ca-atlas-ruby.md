# Penjelasan Proyek `day010a` — Atlas Automata Seluler (`ca_atlas`, Ruby Murni 85 Tahap)

> **Catatan Pra-Eksekusi vs Pasca-Eksekusi**: Seluruh kriteria `c1`–`c22`, ambang klasifikasi Wolfram (*a priori* `APRIORI_THRESHOLDS` pada `StagesB`), ambang keragaman histogram `E3` (`non_empty_bins >= 5`, `H_hist >= 1.50` bit), definisi kontrol negatif (`Rule 30/110` pada aditivitas `c3`, `Rule 30` pada lalu lintas `c4`, `{0, 8, 204, 255}` pada penyebaran kerusakan `c9`, dan $\lambda = 0$ pada `c11`), serta konstanta dari ingatan literatur (`c1`: 88 kelas; `c8`: kolom tengah aturan 30; `c10`: contoh kanonik kelas 1–4 dengan aturan 110 dipisahkan sebagai `HIPOTESIS`; `c12`: R-pentomino generasi $\approx 1103$, populasi $\approx 116$; `c13`: jalan raya semut klasik periode `104` sebelum `20.000` langkah) ditetapkan **sebelum** eksekusi penuh dijalankan. Status pencapaian pada Bagian 7 dan temuan pada Bagian 8 dicatat jujur pasca-eksekusi dari [`outputs/day010a/results.json`](../../outputs/day010a/results.json) tanpa menyetel ambang, parameter, atau benih.

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day010a` (Hari 10, sesi `a`)
- **Tanggal**: `2026-11-29` (WITA)
- **Topik**: Atlas Automata Seluler dalam Ruby Stdlib Murni (`ca_atlas`, 85 Tahap `S01`–`S85`): 256 Aturan Dasar (ECA), Totalistik 2/3 Warna, Jangkauan-2 Langton $\lambda$, 2D Life-Like *Bit-Sliced*, Semut Langton Umum, CA Reversibel Orde-Dua (Fredkin & Margolus), Graf de Bruijn, dan Simetri Burnside
- **Jenis**: `sim` (sesi bebas / *off-roadmap*; menyentuh substansi [`docs/ROADMAP.md`](../../docs/ROADMAP.md) topik `014` Game of Life Conway, `042` Rule 30 & 110, dan `088` Langton's ant, namun sesuai aturan repo **tidak mencentang** dan **tidak mengubah** `docs/ROADMAP.md`)
- **Cek Duplikasi**: Hasil `grep` atas `docs/project-explanations/` dan `projects/` mengonfirmasi tidak ada sesi automata seluler sebagai topik utama pada `day001`–`day009c`; kecocokan satu-satunya hanyalah penyebutan sampingan pada [`day008b_sim_wator-cpp.md`](day008b_sim_wator-cpp.md) (*Wa-Tor* ekologi) dan pendekatan grup abelian yang berbeda pada [`day008i_sim_sandpile-c.md`](day008i_sim_sandpile-c.md).
- **Bahasa**: Ruby murni (hanya stdlib: `json`, `zlib`, `fileutils`, `optparse`, `rbconfig`; tanpa gem eksternal; lolos bersih `ruby -w` di bawah `ruby 4.0.9 +PRISM [arm64-darwin27]`, kompatibel dengan idiom Ruby 3.0.2+)
- **Lokasi Proyek**: [`projects/ruby/day010a_ca_atlas_ruby`](../../projects/ruby/day010a_ca_atlas_ruby)
- **Metrik Eksekusi Penuh (`WORKERS=4`)**: `4.947` baris Ruby di `20` berkas, `85` tahap selesai dalam `25.57 s`, menghasilkan `1.845` berkas keluaran (`338` CSV = `1.33 MB`, `1.505` SVG tulisan tangan valid XML = `7.59 MB` dengan maks `26.8 KB`, `1` [`atlas_index.html`](../../outputs/day010a/atlas_index.html), `1` [`results.json`](../../outputs/day010a/results.json)), `20/22` kriteria `tercapai`, `2` `sebagian` (`c6`, `c21`), `vacuous_flags = []`.

## 2. Masalah dan Tujuan

1. **Menyatukan aljabar eksak dengan eksperimen atlas berskala ribuan aturan**: Daripada sekadar menggambar simulasi visual, proyek ini memverifikasi setiap hukum struktural automata seluler (jumlah kelas simetri Burnside $V_4$, segitiga Pascal mod 2 pada aturan 90, superposisi $\mathbb{F}_2$, diagram fluks lalu lintas aturan 184, jumlah pra-bayangan matriks transfer de Bruijn vs *brute force* hingga $N=14$, struktur siklus cincin hingga $N=14$, kriteria Hedlund/Welch, reversibilitas semut serta CA orde-dua) terhadap jangkar matematis eksak.
2. **Menghasilkan atlas visual dan metrik bervolume penuh dalam Ruby stdlib**: Mengimplementasikan 8 keluarga (`E1`–`E8`) dalam `85` tahap (`S01`–`S85`), memancarkan $\ge 1.200$ berkas CSV+SVG (`1.845` tercapai), $\ge 700$ SVG XML valid dengan penyandian jalur lari-panjang (*horizontal run-length* `<path>`) agar tiap berkas $\le 60\text{ KB}$, serta galeri statis [`atlas_index.html`](../../outputs/day010a/atlas_index.html) tanpa JavaScript eksternal dan dengan nol tautan rusak.
3. **Menjamin determinisme multi-proses dan audit anti-hampa otomatis**: Menggunakan aliran benih SplitMix64 turunan dari `MASTER_SEED = 20261129`, paralelisme `Process.fork` + `IO.pipe` (tanpa `Ractor`) yang dirangkai dalam urutan indeks tugas tetap sehingga `workers = 1, 2, 4` dan pengulangan penuh memberi hash FNV-1a identik bit demi bit, ditambah deteksi otomatis `vacuous_flags` untuk kolom konstan non-parameter, nilai di luar rentang, dan diagram ruang-waktu kosong/penuh tanpa alasan analitik.

## 3. Apa yang Dikerjakan Proyek

- **Fondasi & Struktur Eksak `E8` (`S01`–`S08`)**: Aliran RNG SplitMix64 (`S01`), tabel kebenaran & penyederhanaan sirkuit Boolean ANF / Quine–McCluskey untuk 256 aturan (`S02`), paritas bitset vs `Array` pada `10.000` kasus acak (`S03`), *fixture* hitung tangan (`S04`), kelas simetri $V_4$ Burnside vs enumerasi orbit (`S05`), matriks transfer $M_0, M_1$ pada graf de Bruijn $B(2,2)$ (`S06`), DFA minimal citra-pergeseran & entropi topologis via iterasi pangkat tergeser (`S07`), serta klasifikasi keseimbangan Hedlund, surjektivitas $\mathbb{Z}$, dan injektivitas $\mathbb{Z}$ (`S08`).
- **Atlas `E1` — 256 Aturan Dasar (`S09`–`S28`)**: Untuk setiap aturan `0`–`255` dihasilkan 2 SVG (`_seed.svg` & `_rand.svg`) dan 1 CSV metrik (`k=1..8` entropi blok, Zlib, Derrida, siklus/GoE $N=8$), tabel ringkasan keluarga (`S25`), klasifikasi Wolfram *a priori* (`S26`), perbandingan kanonik & hipotesis aturan 110 (`S27`), serta peta fase kerapatan (`S28`).
- **Validasi Teorema Eksak & Penyebaran Kerusakan (`S29`–`S52`)**: Segitiga Pascal mod 2 aturan 90 hingga $t=1023$ (`S29`), aditivitas $\mathbb{F}_2$ (`S30`), bijeksi geser/komplemen (`S31`), pra-bayangan matriks transfer vs *brute force* pada `8.384.512` keadaan untuk $N=4..14$ (`S32`), diagram fundamental lalu lintas aturan 184 (`S33`), set GoE dan keseimbangan pada $N=4..16$ (`S34`), dekomposisi graf fungsional siklus+pohon serta paritas refleksi $N=4..14$ (`S35`–`S37`), kolom tengah aturan 30 sepanjang $T = 2^{14}$ (`S38`–`S40`), dan metrik penyebaran kerusakan Derrida, kecepatan depan Lyapunov, peluruhan entropi blok, kompresi Zlib terhadap waktu, serta korelasi indikator (`S41`–`S52`).
- **Keluarga `E2`, `E3`, `E4`, `E5` (`S53`–`S68`)**: `64` aturan totalistik 2-warna jangkauan-2 (`S53`–`S54`), seluruh `2.187` aturan totalistik 3-warna radius-1 beserta histogram dan `400` SVG subset deterministik (`S55`–`S60`), `3.300` aturan acak jangkauan-2 berstrata menurut parameter $\lambda = k/32$ (`S61`–`S62`), mesin *Game of Life* *bit-sliced* (`blinker`, `block`, `glider`, `R-pentomino`, `Acorn` tanpa lilitan) serta `126` aturan B/S terpilih + `85` aturan acak + peta fase `|B| x |S|` (`S63`–`S68`).
- **Semut Langton `E6`, CA Reversibel `E7`, Optimasi & Penutup (`S69`–`S85`)**: Deteksi jalan raya semut klasik `RL` dan klasifikasi seluruh `254` kata `L/R` panjang $\le 7$ serta uji reversibilitas pada `40` aturan (`S69`–`S74`), CA reversibel orde-dua Fredkin (`2.560` uji) dan 2D Margolus (`48` uji) (`S75`–`S76`), tangga optimasi `V0`–`V4` dan *speedup* Life *bit-sliced* (`S77`–`S78`), *roundtrip* Zlib (`S79`), determinisme *fork* 1/2/4 proses (`S80`), audit XML SVG, audit anti-hampa, galeri HTML dengan pemeriksa tautan, dan manifes [`results.json`](../../outputs/day010a/results.json) (`S81`–`S85`).

## 4. Uraian Kode

| Berkas | Baris | Peran & Simbol Utama |
|---|---:|---|
| [`bin/ca_atlas`](../../projects/ruby/day010a_ca_atlas_ruby/bin/ca_atlas) | 8 | Titik masuk CLI yang memuat `CAAtlas::CLI.run` |
| [`lib/ca_atlas/cli.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/cli.rb) | 94 | Subperintah `selftest`, `all`, `group <A..H>`, `workers <1\|2\|4>`, opsi `--scale`, `--workers` |
| [`lib/ca_atlas/rng.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/rng.rb) | 116 | `RNG.splitmix64`, `derive_seed`, `for_stage`, `random_bits`, `random_fixed_weight_bits`, dan `parallel_map` (`Process.fork` + `IO.pipe`) |
| [`lib/ca_atlas/stats.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/stats.rb) | 214 | `popcount` tabel 16-bit, `median_mad`, `spearman_corr`, `shannon_entropy`, `block_entropy_bits`, `compress_spacetime_zlib`, `fnv1a_bytes` |
| [`lib/ca_atlas/eca.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/eca.rb) | 379 | `step_array` (`V0`), `step_array_lut` (`V1`), `step_bitset_8term` (`V2`), `anf_coeffs`/`qm_minimal_sop`/`step_bitset_min` (`V3`), `burnside_class_count`, `enumerate_orbits`, `rule90_pascal_counts`, `test_additivity`, `traffic_flux`, `measure_damage_spreading`, `ring_cycle_structure` |
| [`lib/ca_atlas/debruijn.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/debruijn.rb) | 221 | `transfer_matrices` ($M_0, M_1$), `compare_preimages_exhaustive` (split prefiks-sufiks), `hedlund_balance_info`, `subset_dfa_and_entropy` (DFA minimal + iterasi pangkat tergeser), `injective_z?` (pengelupasan graf pasangan) |
| [`lib/ca_atlas/families.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/families.rb) | 286 | `step_e2_bitset` (penjumlah 5-tetangga), `simulate_e3` (3-warna), `sample_range2_rule_for_k` & `step_e4_bitset` ($\lambda$), `verify_fredkin_roundtrip`, `MARGOLUS_RULES` & `verify_margolus_roundtrip` |
| [`lib/ca_atlas/life.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/life.rb) | 292 | `bitsliced_neighbor_bits`, `step_conway_bitsliced`, `step_bs_bitsliced`, `step_bs_array`, `selected_bs_catalog` (`126` aturan), `evolve_methuselah` |
| [`lib/ca_atlas/langton.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/langton.rb) | 303 | `all_words_upto` (`254` kata), `simulate_ant`, `verify_reversible`, `analyze_ant` (deteksi periode/perpindahan jalan raya + skor simetri $C_2$/refleksi), `simulate_two_ants` |
| [`lib/ca_atlas/svg.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/svg.rb) | 324 | `rle_path_bitset`, `rle_paths_grid`, `write_spacetime_1bit`, `write_grid_multicolor`, `write_xy`, `write_bars`, `write_heatmap`, dan validator XML murni `validate_svg_xml` |
| [`lib/ca_atlas/io.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/io.rb) | 367 | `RunContext`, `write_csv`, `register_svg`, `audit_csv` (`vacuous_flags`), `write_gallery_html`, `check_gallery_links`, `write_results_json` |
| [`lib/ca_atlas/selftest.rb`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/selftest.rb) | 119 | Suite uji tunggal `SelfTest.run` (6 pemeriksaan eksak) |
| `lib/ca_atlas/stages_a.rb` .. `stages_h.rb` | 2.124 | Implementasi 85 tahap (`S01`–`S85`) lintas 8 kelompok (`A`–`H`) |

## 5. Metode dan Alur Kerja

1. **Penentuan Ambang & Aturan A Priori (Sebelum Eksekusi)**:
   - Klasifikasi otomatis Wolfram (`StagesB::APRIORI_THRESHOLDS`, dievaluasi berurutan): **Class 1** jika $H_4/4 < 0.08$ dan aktivitas $< 0.01$; **Class 3L** jika linear $\mathbb{F}_2$ dan laju sebar Derrida $> 0.1$; **Class 3** jika $H_4/4 \ge 0.70$, laju sebar $\ge 0.30$, dan rasio Zlib $\ge 0.30$; **Class 4** jika $0.05 \le \text{spread} < 0.70$, $H_4/4 \ge 0.35$, $0.12 \le \text{zlib} < 0.55$, dan aktivitas $\ge 0.02$; sisanya **Class 2**.
   - Histogram `E3` (`StagesE`): `16` bin seragam pada $[0, 1]$ untuk skor komposit `0.5 * H2_norm + 0.5 * zlib_ratio` dengan syarat `non_empty_bins >= 5` dan entropi histogram $H_{\text{hist}} \ge 1.50$ bit.
   - Uji lalu lintas aturan 184 (`S33`): $W = 400$, transien $T_{\text{trans}} = 400$ langkah ($\ge W/2$, waktu relaksasi maksimum cincin), inisialisasi kanonik berbobot tetap $K = \mathrm{round}(\rho W)$ pada `19` kerapatan $\rho \in \{0.05, 0.10, \dots, 0.95\}$ agar $\rho$ tepat tanpa bias Jensen $\hat{\rho}$ di $\rho=0.5$ (perbandingan inisialisasi Bernoulli turut direkam di `out/s33_rule184_grand_canonical.csv`).
   - Penyeimbangan iterasi pangkat `E8`: toleransi `tol = 1e-10` pada matriks DFA minimal tergeser $A + I$ agar komponen periodik tetap konvergen ke $\rho(A) = \lambda_{\max}(A + I) - 1$.

```mermaid
flowchart LR
  S["Master Seed 20261129 -> SplitMix64"] --> A["A: S01-S08 Fondasi & E8 de Bruijn/Burnside"]
  A --> B["B: S09-S28 Atlas E1 (256 x 2 SVG + 256 CSV + Klasifikasi)"]
  B --> C["C: S29-S40 Teorema Eksak (Pascal, XOR, 184, GoE, Siklus, R30)"]
  C --> D["D: S41-S52 Derrida, Lyapunov, Entropi Blok, Zlib"]
  D --> E["E: S53-S68 E2 (64), E3 (2187/400 SVG), E4 (3300 lambda), E5 Life (211 B/S)"]
  E --> F["F: S69-S76 Semut Langton (254 kata) & CA Reversibel (Fredkin/Margolus)"]
  F --> G["G: S77-S81 Tangga V0..V4, Life Speedup, Fork 1/2/4"]
  G --> H["H: S82-S85 Audit XML/Hampa, atlas_index.html, results.json"]
```

## 6. Output yang Ditargetkan (Kriteria A Priori `c1`–`c22`)

| ID | Deskripsi Kriteria A Priori | Ambang Resmi |
|---|---|---|
| `c1` | Kelas kesetaraan ECA ($V_4$: refleksi+komplemen) | Burnside = enumerasi orbit = `88` (dari ingatan literatur) |
| `c2` | Aturan 90: $\mathrm{popcount}(\mathrm{row}_t) = 2^{\mathrm{popcount}(t)}$ | `0` selisih untuk semua $t \le 1023$ |
| `c3` | Aditivitas: aturan linear memenuhi superposisi; `30, 110` melanggar | `0` pelanggaran pada $\ge 10^4$ uji; kontrol $\ge 50\%$ |
| `c4` | Aturan 184: fluks $J(\rho)$ pada 19 kerapatan vs $\min(\rho, 1-\rho)$ | $\le 3\,\mathrm{SE}$ pada 19 titik; kontrol aturan 30 gagal |
| `c5` | Pra-bayangan: matriks transfer vs *brute force* 256 aturan, $N=4..14$ | `0` selisih di seluruh keadaan |
| `c6` | Keseimbangan = tanpa GoE di cincin $N=4..16$; injektif $\subset$ surjektif | Kesamaan himpunan & inklusi tepat |
| `c7` | Struktur siklus cincin mencakup $2^N$ keadaan ($N \le 14$); paritas refleksi | `0` selisih cakupan & `0` selisih refleksi |
| `c8` | Kolom tengah aturan 30 ($T = 2^{14}$): kerapatan & uji monobit | $\hat{p} \in [0.48, 0.52]$ dan $z \le 3$ (dari ingatan literatur) |
| `c9` | Penyebaran kerusakan: `{30,45,90,150}` $>0$ vs `{0,8,204,255}` $=0$ | Selisih terukur $> 0$ vs tepat $0$ |
| `c10` | Klasifikasi otomatis: contoh kanonik §B cocok kelas yang diharapkan | $\ge 80\%$ cocok (aturan 110 dilaporkan sebagai `HIPOTESIS`) |
| `c11` | Kurva $\lambda$: Spearman($\lambda \in [0, 0.5]$, Zlib) & selisih $\lambda$ rendah vs menengah | $\rho_S \ge 0.30$, beda $\ge 3\,\mathrm{SE}$, kontrol $\lambda=0$ seragam |
| `c12` | Life: blinker, blok, glider tepat; R-pentomino tanpa lilitan | R-pentomino $t \in [1000, 1200]$, $\text{pop} \in [100, 130]$ (ingatan literatur) |
| `c13` | Semut klasik `RL` jalan raya periodik; $\ge 20$ semut umum reversibel | `RL` periode tepat `104` (< `20.000` langkah); reversibel tepat |
| `c14` | CA reversibel orde-dua maju-mundur tepat pada $\ge 2.000$ pasangan | `0` kegagalan |
| `c15` | `E3` (`2.187` aturan) lengkap; histogram indikator tak degenerasi | $\ge 5$ bin terisi dan $H_{\text{hist}} \ge 1.50$ bit |
| `c16` | Determinisme: `2x all` identik & `1/2/4` proses identik | Hash FNV-1a CSV identik |
| `c17` | Volume berkas, validasi XML SVG, batas ukuran, & tautan galeri HTML | $\ge 1.200$ berkas, $\ge 700$ SVG $\le 60\text{ KB}$, `0` tautan rusak |
| `c18` | `rake selftest` lulus | Exit code `0` |
| `c19` | `vacuous_flags` kosong atau dijelaskan analitik | `vacuous_flags == []` |
| `c20` | Baris Ruby $\in [3.500, 5.500]$ & waktu per tahap dicatat | `3.500 <= lines <= 5.500` dan `stages >= 80` |
| `c21` | Tangga optimasi `V0`–`V4` ($\ge 5$ ulang, median $\pm$ MAD, `GC.stat`) | Monoton atau dilaporkan jujur |
| `c22` | Jalur bit-paralel = jalur `Array` pada $\ge 10^4$ kasus acak | `0` selisih |

## 7. Status Pencapaian

Ringkasan dari [`outputs/day010a/results.json`](../../outputs/day010a/results.json): **20/22 `tercapai`**, **2 `sebagian`** (`c6`, `c21`), **0 `belum tercapai`**, **0 `hampa`**, `vacuous_flags = []`.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `c1` | `tercapai` | Burnside = `88`, enumerasi orbit = `88` (`fixed = [256, 64, 16, 16]` di `s05_symmetry_burnside.csv`) |
| `c2` | `tercapai` | `t_max = 1023`, `mismatches = 0` (`s29_rule90_pascal.csv`) |
| `c3` | `tercapai` | `10.000` uji: seluruh 8 aturan linear `0` pelanggaran; aturan 30 & 110 melanggar `100.00%` (`s30_additivity.csv`) |
| `c4` | `tercapai` | $W=400, T_{\text{trans}}=400$: `max_err = 3.89e-16` (`max_z = 0.00`); kontrol aturan 30 `mean_err = 0.118` (`s33_rule184_traffic.csv`) |
| `c5` | `tercapai` | `256` aturan $\times N=4..14$ (`8.384.512` keadaan): `total_mismatches = 0` (`s32_preimage_by_n.csv`) |
| `c6` | `sebagian` | `injective_Z (6) subset surjective_Z (30) == hedlund (30)` tercapai, tetapi pada cincin hingga $N=4..16$ hanya `6` aturan bebas GoE vs `70` aturan seimbang 3-bit (`s34_balance_sets.csv`) — lihat Bagian 8 |
| `c7` | `tercapai` | $N=4..14$ seluruh 256 aturan: `coverage_mism = 0`, `reflection_mism = 0` (`s37_cycle_reflection_parity.csv`) |
| `c8` | `tercapai` | $T = 16.384$: `ones = 8277`, `density = 0.50519 ± 0.00391`, monobit `z = 1.33` (`s38_rule30_midcol_summary.csv`) |
| `c9` | `tercapai` | Positif `{30,45,90,150}` `min_speed = 0.577`, kontrol `{0,8,204,255}` `max_speed = 0.000`, selisih `0.577` (`s42_damage_controls.csv`) |
| `c10` | `tercapai` | `11/12 = 91.7%` cocok ($\ge 80\%$; aturan 90 terklasifikasi `Class 1` pada $W=128$ karena nilpotensi $2^7$); aturan 110 = `Class 3` [`HIPOTESIS`] (`s27_canonical_check.csv`) |
| `c11` | `tercapai` | `3.300` aturan: Spearman $\lambda \in [0, 0.5]$ = `0.823`, beda tengah vs rendah = `42.5 SE`, kontrol $\lambda=0$ `density = 0.0` (`s62_e4_lambda_test.csv`) |
| `c12` | `tercapai` | Blinker/blok/glider tepat (`s63_life_patterns.csv`); R-pentomino ($1024^2$, `wrap=0`) `t_pop_stab = 1103`, `t_core = 1120`, `pop = 116`; Acorn ($2816^2$, `wrap=0`) `t_pop = 5206`, `pop = 633` (`s64_life_methuselahs.csv`) |
| `c13` | `tercapai` | Semut `RL`: jalan raya `period = 104`, `disp = (-2, 2)`, `onset = 9977` (`s69_ant_classic_rl.csv`); `40/40` semut umum reversibel tepat (`s73_ant_reversibility.csv`) |
| `c14` | `tercapai` | Fredkin `2.560` uji (`fail = 0`) + Margolus `48` uji (`fail = 0`) (`s75_e7_fredkin_rev.csv`, `s76_e7_margolus_rev.csv`) |
| `c15` | `tercapai` | `2.187` aturan lengkap; `11/16` bin terisi ($\ge 5$), `H_hist = 3.237` bit ($\ge 1.50$) (`s56_e3_histogram.csv`) |
| `c16` | `tercapai` | `workers 1/2/4 = 41fe71eb3ddebb94` identik; 2× eksekusi penuh (`WORKERS=4`) & eksekusi `WORKERS=1` identik bit demi bit `c13a5b4b4e541ec6` |
| `c17` | `tercapai` | `1.845` berkas (`1.505` SVG valid XML Python+Ruby, maks `26.8 KB`, total `7.59 MB`); galeri `3.010` tautan (`broken = 0`, `s84_gallery_links.csv`) |
| `c18` | `tercapai` | `rake selftest` lulus `6/6` (exit `0`) |
| `c19` | `tercapai` | `vacuous_flags = []` (`0` bendera hampa; `13` diagram kosong/penuh analitik pada E5/E6 dijelaskan otomatis di `s83_vacuous_audit.csv`) |
| `c20` | `tercapai` | `ruby_lines = 4.947` ($\in [3.500, 5.500]$), `85` tahap terukur dalam `25.57 s` (`s81_group_timings.csv`) |
| `c21` | `sebagian` | Median `V0..V4` (`M sel/s`): `[12.45, 14.61, 1535.09, 3255.03, 2432.38, 3458.71]` (`monotonic = false`, karena `V4_fork_2p` terkena *overhead* `fork`) — lihat Bagian 8 |
| `c22` | `tercapai` | `10.000` kasus acak `(rule, W, T)`: `0` selisih antara bitset dan `Array` (`s03_bitset_vs_array.csv`) |

## 8. Jika Belum Tercapai, Sebagian, atau Deviasi

### 8.1 `c6` (`sebagian`) — Keseimbangan vs Bebas *Garden of Eden* di Cincin Hingga (`S34`)
- **FAKTA**: Pada [`out/s34_balance_sets.csv`](../../projects/ruby/day010a_ca_atlas_ruby/out/s34_balance_sets.csv), inklusi $\mathbb{Z}$-injektif (`6` aturan: `15, 51, 85, 170, 204, 240`) $\subsetneq$ $\mathbb{Z}$-surjektif (`30` aturan) $\equiv$ seimbang Hedlund blok $m \le 5$ (`30` aturan) $\subsetneq$ seimbang 3-bit (`70` aturan) berlaku eksak. Namun di atas cincin hingga $N = 4..16$, tepat `6` aturan yang bebas *Garden of Eden* pada **seluruh** $N \in [4..16]$, bukan `30` maupun `70`.
- **HIPOTESIS (Bukti Analitik Langsung)**: Untuk peta deterministik $F_N : \{0,1\}^N \to \{0,1\}^N$ pada himpunan hingga berukuran $2^N$, surjektivitas pada cincin $N$ ekuivalen dengan bijektivitas (injektivitas) pada cincin $N$. Aturan yang surjektif di $\mathbb{Z}$ seperti aturan `30` dan `90` memetakan konfigurasi seragam `0^N` maupun `1^N` ke `0^N`, sehingga pasti mengalami tumbukan dan memiliki GoE di cincin hingga; hanya 6 aturan geser/komplemen/identitas yang bijektif di setiap cincin $N$. Bagian syarat "seimbang = tanpa GoE di cincin $N=4..16$" dibiarkan berstatus `sebagian` secara jujur.

### 8.2 `c21` (`sebagian`) — Overhead `V4_fork_2p` pada Tangga Optimasi (`S77`)
- **FAKTA**: Pada [`out/s77_ladder_summary.csv`](../../projects/ruby/day010a_ca_atlas_ruby/out/s77_ladder_summary.csv), versi sekuensial naik tajam dari `V0_array_naive` (`12.45 M sel/s`), `V1_array_lut` (`14.61 M sel/s`), `V2_bitset_8term` (`1.535 B sel/s`), hingga `V3_bitset_min` (`3.255 B sel/s`, `33.2 ms` untuk `104.86 M` sel). Namun `V4_fork_2p` justru turun ke `2.432 B sel/s`, baru kembali naik di `V4_fork_4p` (`3.459 B sel/s`).
- **HIPOTESIS**: Karena representasi bitset ter-minimisasi `V3` mengeksekusi seluruh operasi per baris 8192-bit di level C *bignum* Ruby dalam ~30 ms total untuk 8 benih, biaya sistem operasi `Process.fork` + serialisasi `Marshal` antar proses ($\sim 10$–$15\text{ ms}$) menelan keuntungan pembagian 2 pekerja, dan baru terbayar tipis pada 4 pekerja. Paralelisme `fork` tetap memberikan percepatan wall-clock nyata (`43.34 s` di `WORKERS=1` vs `25.57 s` di `WORKERS=4` untuk keseluruhan 85 tahap).

### 8.3 Temuan Menarik pada `c10` (`S27`): Nilpotensi Aturan 90 di $W = 128$ dan Status Aturan 110
- **FAKTA**: `11/12` (`91.7%`) contoh kanonik masuk ke kelas harapan sehingga `c10` (`>= 80%`) berstatus `tercapai`. Satu-satunya pelanggaran di antara 12 contoh kanonik adalah aturan `90` yang terklasifikasi `Class 1` (`h4_norm = 0.0`, `activity = 0.0`) di [`out/s27_canonical_check.csv`](../../projects/ruby/day010a_ca_atlas_ruby/out/s27_canonical_check.csv) meskipun `derrida_speed = 1.0`. Secara terpisah, aturan `110` terklasifikasi `Class 3` (`h4_norm = 0.955`, `activity = 0.416`, `derrida_speed = 0.371`, `zlib_ratio = 0.846`) di bawah ambang *a priori* dan dilaporkan sebagai **HIPOTESIS**.
- **HIPOTESIS**: Untuk aturan `90` ($F(x) = (S + S^{-1})x$ di atas $\mathbb{F}_2$), karena $W = 128 = 2^7$ adalah pangkat dua, berlaku $(S + S^{-1})^{64} = S^{64} + S^{-64} = 2S^{64} \equiv 0 \pmod{2}$ pada cincin $S^{128} - 1$; akibatnya setiap konfigurasi awal acak padam tepat menjadi `0^128` sebelum $t=128$. Sementara itu, aturan `110` dari kondisi awal acak padat $\rho_0 = 0.5$ pada horizon pendek $T=128$ masih didominasi latar belakang eter padat dan interaksi partikel sehingga metrik blok & Zlibnya menyerupai batas kelas 3 pada ambang *a priori*.

### 8.4 Deviasi dari Prompt & Tumpang Tindih ROADMAP
- Jumlah tahap diperluas sedikit menjadi `85` (`S01`–`S85`, memenuhi $\ge 80$): `S09`–`S24` memecah 256 aturan E1 menjadi 16 blok beranggotakan 16 aturan agar waktu dan ukuran CSV tetap ringkas per tahap.
- **Tumpang tindih `docs/ROADMAP.md`**: Topik `014` (Game of Life Conway), `042` (Rule 30 & 110), dan `088` (Langton's ant) ada di ROADMAP dan belum dicentang; proyek ini mencakup ketiganya secara mendalam namun tetap mempertahankan `topic_no: null` dan tidak menyentuh `docs/ROADMAP.md` sesuai aturan sesi.
- **Kepatuhan berkas komitmen $\le 30\text{ MB}$**: Seluruh CSV besar berbaris ribuan (`out/large_*.csv`) diabaikan lewat `.gitignore`, sedangkan seluruh `1.505` SVG (`7.59 MB`), `82` CSV ringkas tahap, `256` CSV metrik aturan E1 (`1.0 MB`), `atlas_index.html`, dan `results.json` dicommit dengan total bersih ~`9.3 MB` ($\ll 30\text{ MB}$).

## 9. Landasan Teori

1. **Automata Seluler 1D & Penomoran Wolfram (`ECA`)**: Kisi diskret biner dengan radius $r=1$ memetakan tripel tetangga $(L,C,R) \in \{0,1\}^3$ ke indeks $k = 4L + 2C + R \in \{0..7\}$ dengan bit ke-$k$ dari nomor aturan $R \in \{0..255\}$ sebagai keluaran; diimplementasikan di [`ECA.step_array`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/eca.rb#L17-L26) dan dieksplorasi penuh pada `S09`–`S24`.
2. **Klasifikasi Kelas Wolfram (1–4) & Indikator Kompleksitas**: Pembagian kualitatif dinamika (1: homogen, 2: periodik, 3: kacau, 4: kompleks terlokalisasi) diproyeksikan menjadi kriteria kuantitatif *a priori* memakai entropi blok $H_4/4$, aktivitas temporal, kecepatan kerusakan Derrida, dan rasio kompresi Zlib di [`StagesB.classify_rule_apriori`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/stages_b.rb#L24-L40).
3. **Simetri Refleksi/Komplemen ($V_4$) & Lemma Burnside**: Grup Klein $V_4 = \{e, \sigma, \kappa, \sigma\kappa\}$ bekerja pada ruang 256 aturan dengan refleksi $\sigma(L,C,R)=(R,C,L)$ dan komplemen $\kappa(f)=\overline{f(\bar{L},\bar{C},\bar{R})}$; menurut lemma Burnside jumlah orbit adalah $\frac{1}{4}(256 + 64 + 16 + 16) = 88$, diverifikasi terhadap enumerasi eksplisit di [`ECA.burnside_class_count`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/eca.rb#L211-L214) (`S05`).
4. **Aturan Aditif, Aljabar $\mathbb{F}_2$ & Segitiga Pascal mod 2**: Aturan linear $F(x \oplus y) = F(x) \oplus F(y)$ membentuk 8 aturan di atas gelanggang polinomial $\mathbb{F}_2[S]/(S^W-1)$; aturan 90 ($S+S^{-1}$) menghasilkan koefisien binomial $\binom{t}{k} \bmod 2$ dengan bobot Hamming $2^{\mathrm{popcount}(t)}$ di [`ECA.rule90_pascal_counts`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/eca.rb#L229-L240) (`S29`, `S30`) sekaligus menjelaskan nilpotensi pada $W=2^7$.
5. **Graf de Bruijn $B(2,2)$ & Matriks Transfer**: Setiap baris berukuran $W$ pada cincin dipetakan menjadi perjalanan tertutup panjang $W$ di graf de Bruijn 4-simpul $\{00,01,10,11\}$ dengan matriks transisi terpisah $M_0, M_1$ per bit keluaran di [`DeBruijn.transfer_matrices`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/debruijn.rb#L12-L24) (`S06`).
6. **Penghitungan Pra-Bayangan Eksak & *Garden of Eden***: Banyaknya pra-bayangan suatu konfigurasi cincin $y$ tepat sama dengan $\mathrm{Tr}(M_{y_0} M_{y_1} \cdots M_{y_{W-1}})$; konfigurasi dengan jumlah pra-bayangan nol disebut *Garden of Eden*, dihitung secara eksak via pemisahan prefiks-sufiks di [`DeBruijn.compare_preimages_exhaustive`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/debruijn.rb#L48-L81) (`S32`).
7. **Teorema Hedlund, Moore–Myhill & Entropi Topologis DFA**: Surjektivitas global di $\mathbb{Z}$ setara dengan ketiadaan blok GoE (Moore–Myhill) dan keseimbangan pra-bayangan seluruh blok panjang $m$ ($=4$, Hedlund); konstruksi himpunan bagian $2^{\{0,1,2,3\}}$ ditambah pemangkasan & minimisasi Moore menghasilkan DFA minimal citra pergeseran untuk menghitung jari-jari spektral $\rho(A)$ dan entropi topologis $\log_2 \rho$ lewat iterasi pangkat tergeser di [`DeBruijn.subset_dfa_and_entropy`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/debruijn.rb#L106-L195) (`S07`, `S08`).
8. **Struktur Graf Fungsional Cincin (Transien & Siklus)**: Setiap peta hingga $F_N : \{0,1\}^N \to \{0,1\}^N$ terurai menjadi komponen siklus berarah dengan pohon transien bermuara pada siklusnya; pengelupasan topologis $O(2^N)$ di [`ECA.ring_cycle_structure`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/eca.rb#L326-L378) membuktikan cakupan penuh $2^N$ keadaan dan isomorfisme di bawah refleksi (`S35`–`S37`).
9. **Penyebaran Kerusakan Derrida & Eksponen Lyapunov Kisi**: Gangguan 1-bit di pusat kisi menghasilkan kerucut beda $\Delta_t = x_t \oplus x'_t$ yang mengukur kecepatan batas kiri/kanan (eksponen Lyapunov kisi kasar) serta amplifikasi Hamming satu langkah di [`ECA.measure_damage_spreading`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/eca.rb#L291-L324) (`S41`–`S44`).
10. **Parameter $\lambda$ Langton & Tepi Kekacauan**: Untuk aturan jangkauan-2 ber-32 entri dengan keadaan diam `00000 -> 0`, fraksi keluaran aktif $\lambda = k/32 \in [0, 1]$ mengendalikan transisi dari dinamika beku menuju kompleks hingga kacau; disampel berstrata `3.300` aturan pada [`Families.sample_range2_rule_for_k`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/families.rb#L108-L120) (`S61`–`S62`).
11. **Aturan 184, Hukum Kekekalan & Lalu Lintas**: Aturan `184` mengekalkan jumlah partikel $\rho$ dan menggerakkan partikel apabila sel kanan kosong (`C=1, R=0`), melahirkan diagram fundamental eksak $J(\rho) = \min(\rho, 1-\rho)$ pada keadaan stasioner di [`ECA.traffic_flux`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/eca.rb#L261-L289) (`S33`).
12. **Game of Life Conway & Aturan Luar-Totalistik `B/S`**: Dinamika 2D di ketetanggaan Moore-8 ditentukan oleh himpunan kelahiran $B$ dan ketahanan $S$ (`B3/S23`), diimplementasikan dengan jaringan penjumlahan boolean *half/full-adder* pada [`Life.bitsliced_neighbor_bits`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/life.rb#L66-L108) untuk memverifikasi osilator, *spaceship*, serta *methuselah* R-pentomino dan Acorn (`S63`–`S67`).
13. **Semut Langton Umum & Deteksi Jalan Raya Periodik**: Agen pada kisi $k$-warna membelok sesuai kata $w \in \{L,R\}^k$, membalik warna sel, dan bergerak maju; sistem bersifat reversibel eksak dan dideteksi otomatis periode translasi $(P, \Delta x, \Delta y) \ne (0,0)$ serta simetrinya pada [`Langton.analyze_ant`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/langton.rb#L120-L194) (`S69`–`S74`).
14. **Automata Seluler Reversibel Orde-Dua (Fredkin & Margolus)**: Konstruksi Fredkin $x_{t+1} = f_r(x_t) \oplus x_{t-1}$ menjamin inversi eksak $x_{t-1} = f_r(x_t) \oplus x_{t+1}$ untuk sebarang aturan $f_r$, sedangkan skema partisi $2\times 2$ bergantian Margolus mempermudah bijeksi lokal 2D di [`Families.verify_fredkin_roundtrip`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/families.rb#L156-L176) dan [`Families.step_margolus`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/families.rb#L204-L224) (`S75`–`S76`).
15. **Entropi Blok & Kompresibilitas Zlib sebagai Indikator Kompleksitas**: Entropi Shannon blok panjang $k=1..8$ dan rasio kompresi DEFLATE `Zlib::Deflate` mengukur keteraturan spasio-temporal serta keacakan tak-terkompresi di [`Stats.block_entropy_bits`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/stats.rb#L118-L129) dan [`Stats.compress_spacetime_zlib`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/stats.rb#L148-L168) (`S45`, `S46`, `S79`).
16. **Aritmetika *Bit-Parallel* `Integer` & Minimisasi Boolean**: Pengepakan seluruh baris sel $W$ ke satu `Integer` arbitrari-presisi Ruby dan pereduksian rumus via ANF/Quine–McCluskey di [`ECA.step_bitset_min`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/eca.rb#L156-L185) menaikkan kecepatan dari `12.45 M sel/s` (`V0`) menjadi `3.255 B sel/s` (`V3`, $\approx 261\times$) dengan lari-panjang SVG `<path>` ringkas di [`SVG.rle_path_bitset`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/svg.rb#L18-L32).
17. **Determinisme Paralel `Process.fork` & Audit Anti-Hampa**: Pembagian tugas berbasis proses [`RNG.parallel_map`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/rng.rb#L68-L114) memakai benih SplitMix64 per tugas dan penggabungan terurut indeks tugas, diverifikasi via hash FNV-1a 64-bit serta detektor hampa [`IOAudit::RunContext`](../../projects/ruby/day010a_ca_atlas_ruby/lib/ca_atlas/io.rb#L21-L214) (`S80`, `S83`).

## 10. Kesimpulan dan Batasan

- Implementasi Ruby stdlib murni [`projects/ruby/day010a_ca_atlas_ruby`](../../projects/ruby/day010a_ca_atlas_ruby) (`4.947` baris, nol peringatan `ruby -w`) menuntaskan seluruh `85` tahap dalam `25.57 s`, menghasilkan `1.845` berkas (`1.505` SVG XML valid $\le 26.8\text{ KB}$, `338` CSV, galeri [`atlas_index.html`](../../outputs/day010a/atlas_index.html) tanpa tautan rusak, serta [`results.json`](../../outputs/day010a/results.json)) dengan `vacuous_flags = []` dan determinisme penuh (`c13a5b4b4e541ec6` identik pada `WORKERS=1` serta 2× `WORKERS=4`).
- Sebanyak **20 dari 22** kriteria tercapai penuh dan **2 kriteria** berstatus `sebagian` secara jujur (`c6` karena perbedaan matematis surjektivitas $\mathbb{Z}$ vs bijektivitas cincin hingga $N=4..16$; `c21` karena *overhead* `fork` pada `V4_fork_2p`).
- Batasan: keluarga 3-warna (`E3`) membatasi visualisasi SVG pada subset deterministik `400` dari `2.187` aturan dan semut umum panjang $\le 7$ dievaluasi hingga `15.002` langkah (sehingga semut berperiode sangat panjang $> 15.000$ tidak terdeteksi jalan rayanya dalam jendela tersebut); penelusuran pra-bayangan *brute force* eksak dibatasi hingga $N \le 14$ ($2^{14}$ keadaan) demi waktu eksekusi ~25 detik.

## 11. Referensi dan Jejak Bukti

- **Kode sumber proyek**: [`projects/ruby/day010a_ca_atlas_ruby`](../../projects/ruby/day010a_ca_atlas_ruby) (`Rakefile`, `bin/ca_atlas`, `lib/ca_atlas/*.rb`).
- **Ringkasan hasil JSON & galeri HTML**: [`outputs/day010a/results.json`](../../outputs/day010a/results.json), [`outputs/day010a/atlas_index.html`](../../outputs/day010a/atlas_index.html).
- **Keluaran CSV ringkasan & per aturan**: [`projects/ruby/day010a_ca_atlas_ruby/out/`](../../projects/ruby/day010a_ca_atlas_ruby/out).
- **Atlas SVG (`1.505` berkas)**: [`outputs/figures/`](../../outputs/figures).
- **Rujukan teori klasik**:
  - Wolfram, S. (1984). *Universality and complexity in cellular automata*. Physica D, 10(1–2), 1–35.
  - Hedlund, G. A. (1969). *Endomorphisms and automorphisms of the shift dynamical system*. Mathematical Systems Theory, 3(4), 320–375.
  - Sutner, K. (1991). *De Bruijn graphs and linear cellular automata*. Complex Systems, 5(1), 19–30.
  - Langton, C. G. (1990). *Computation at the edge of chaos: phase transitions and emergent computation*. Physica D, 42(1–3), 12–37.
  - Toffoli, T., & Margolus, N. (1987). *Cellular Automata Machines: A New Environment for Modeling*. MIT Press.
  - Gardner, M. (1970). *Mathematical Games: The fantastic combinations of John Conway's new solitaire game "life"*. Scientific American, 223(4), 120–123.
