# Penjelasan Proyek `day010b` — Atlas Genangan Perkotaan Kota Arunika (`UrbanFloodAtlas`, Ruby Murni 64 Tahap)

> **Catatan Ruang Lingkup & Kejujuran Ilmiah**: **Kota Arunika** adalah kota sintetis konseptual (`16` sub-DAS dalam kisi $4\times 4$, terbagi ke `4` distrik `NW/NE/SW/SE`). Model ini dibuat untuk menganalisis ketelitian satuan, konservasi volume air, perutean berkapasitas pada graf asiklik berarah (`DAG`), pemisahan bentuk hujan dari total curah hujan, gangguan saluran, serta perbandingan penempatan infrastruktur hijau beranggaran sama — **bukan** solver CFD/hidrodinamika penuh dan **tidak mengklaim data, kalibrasi, atau validasi untuk kota nyata mana pun**. Seluruh ambang evaluasi `c1`–`c18` ditetapkan *a priori* sebelum eksekusi penuh pada [`outputs/day010b/results.json`](../../outputs/day010b/results.json); kegagalan hipotesis `c17` (`belum tercapai`) dipertahankan utuh tanpa menyetel ambang maupun kebijakan.

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day010b` (Hari 10, sesi `b`)
- **Tanggal**: `2026-11-29` (WITA)
- **Topik**: Atlas Genangan Perkotaan Kota Arunika (`UrbanFloodAtlas`, Ruby Stdlib Murni, 64 Tahap `S01`–`S64`): Profil Hujan Berpasangan Setara-Total, Imbangan Volume Eksak, 4 Topologi DAG, `5.120` Skenario Faktorial Paralel, Penempatan Intervensi Hijau Beranggaran Sama, Gangguan Drainase, Pemerataan Spasial (*Jain/Gini*), dan Ensemble Ketidakpastian *Common Random Numbers* (CRN)
- **Jenis**: `sim` (sesi bebas / *off-roadmap*; bersinggungan secara topik dengan [`docs/ROADMAP.md`](../../docs/ROADMAP.md) item `096` (*Hujan & genangan / cellular water flow*) yang masih belum dicentang — sesuai aturan repo, `ROADMAP.md` **tidak diubah** dan **tidak dicentang**)
- **Cek Duplikasi**: Pemeriksaan `grep` terhadap `docs/project-explanations/` dan `projects/` memastikan tidak ada proyek hidrologi atau pemodelan limpasan/genangan perkotaan pada `day001`–`day010a`. Pendekatan di sini berbeda dari sesi bertetangga seperti perkolasi kisi (`day006c`), antrean bandara (`day008h`), atau automata seluler (`day010a`): fokusnya adalah model imbangan volume distrik pada graf DAG drainase berkapasitas dan interaksi penempatan infrastruktur hijau beranggaran setara terhadap penyumbatan saluran.
- **Bahasa**: Ruby murni (`csv`, `json`, `digest`, `set`, `zlib`, `fileutils`, `optparse`, `rexml/document`; tanpa gem eksternal maupun `bundle install`; lolos bersih `ruby -w` di bawah `ruby 4.0.9 +PRISM [arm64-darwin27]`, kompatibel dengan idiom Ruby 3.0.2+)
- **Lokasi Proyek**: [`projects/ruby/day010b_urban_flood_atlas_ruby`](../../projects/ruby/day010b_urban_flood_atlas_ruby)
- **Metrik Eksekusi Penuh (`WORKERS=4`)**: `3.345` baris Ruby efektif di `bin/` + `16` modul `lib/urban_flood_atlas/` (pasca-optimasi), `64` tahap (`S01`–`S64`) tuntas dengan median `8.0762 s` (`MAD = 0.0612 s`, `5x` run benchmark; `8.4913 s` pada run manifes [`results.json`](../../outputs/day010b/results.json) terbaru) vs baseline pra-optimasi `14.4594 s` (`-44.15%`), memancarkan `5.985` berkas *byte-identical* (`5.215` CSV termasuk `5.120` skenario faktorial & `32` jejak temporal 288 langkah, `768` SVG tulisan tangan valid XML maks `11.691 B`, `1` [`atlas_index.html`](../../outputs/day010b/atlas_index.html), `1` [`results.json`](../../outputs/day010b/results.json)), `17/18` kriteria `tercapai`, `1` `belum tercapai` (`c17`), `vacuous_flags = []`.

## 2. Masalah dan Tujuan

1. **Mengisolasi efek temporal hujan, topologi jaringan, dan strategi penempatan hijau beranggaran tetap**: Di jaringan berkapasitas terbatas, total hujan yang sama dapat memicu puncak genangan berbeda bila distribusi waktunya berubah (seragam vs terpusat/akhir), dan anggaran intervensi hijau total `3.20` memberikan kinerja puncak maupun keadilan distrik (`Jain` / `Gini`) yang berbeda antara sebaran seragam (`G1`), prioritas hulu (`G2`), prioritas titik rawan hilir/tengah (`G3`), serta acak deterministik (`G4`).
2. **Menjamin konservasi volume dan keterlacakan satuan end-to-end**: Setiap langkah $\Delta t = 5\text{ menit}$ ($1/12\text{ jam}$) diuji dengan satuan konsisten ($\text{mm/jam} \to \text{m}^3$), tiga *fixture* DAG kecil berhitung tangan (`S06`), kontrol negatif hujan nol (`S37`), batas kapasitas saluran $\le 1.0$, dan residu imbangan volume $\le 10^{-9}$ di seluruh `5.120` skenario faktorial maupun `8.192` simulasi ketidakpastian CRN.
3. **Menyediakan atlas keluaran terverifikasi dengan audit anti-hampa & determinisme paralel**: Menggabungkan paralelisme `Process.fork` + pipa yang dirangkai deterministik menurut ID tugas (`workers = 1, 2, 4` identik bit demi bit), kontrol CRN berpasangan (`32 × 256 = 8.192` runs), `768` gambar SVG ringan tervalidasi REXML ($\le 30\text{ KB}$ per berkas), galeri HTML statis berpemeriksa tautan, dan pemeriksaan otomatis kolom konstan non-parameter (`vacuous_flags`).

## 3. Apa yang Dikerjakan Proyek

- **Fondasi, Fixture Analitik & Satuan (`A`–`D`: `S01`–`S38`)**: Deklarasi parameter satuan & kisi $4\times 4$ Kota Arunika (`S01`, `S03`), aliran benih SplitMix64 (`S02`), `3` *fixture* hitung tangan DAG kecil `F1_Serial3`, `F2_YMerge4`, `F3_SplitBlocked4` dengan galat `0.00` (`S06`), kemonotonan intensitas hujan, kedap air `L0`–`L3`, dan fraksi hijau (`S07`), `8` profil hujan dalam `4` pasangan setara total (`144, 180, 216, 288 mm`) serta verifikasi tail kering langkah `144..287` (`S09`–`S18`), validasi `4` topologi DAG `T0`–`T3` (Kahn's sort + penolakan siklus, `S19`–`S28`), konversi kedalaman genangan $> 50\text{ mm}$, `zone_hours`, *resesi*, *fixture* pemerataan Jain/Gini (`[1.0, 0.25]` dan `[0.0, 0.75]`), serta kontrol negatif hujan nol exact `0` (`S29`–`S38`).
- **Grid Faktorial Penuh `5.120` Skenario (`E`: `S39`–`S48`)**: Audit paritas anggaran hijau (`G1..G4 = 3.20` dalam galat $\le 4.44\times 10^{-16}$, batas simpul $\le 0.45$, `S39`–`S40`), karakteristik `8` kondisi gangguan drainase `D0`–`D7` (`S42`), eksekusi paralel `4 × 8 × 4 × 8 × 5 = 5.120` skenario melalui `Process.fork` (`S44`), penulisan `5.120` CSV individu `out/scenarios/sc_0001.csv..sc_5120.csv` ditambah berkas agregat `s46_grid_aggregates.csv` (`S45`–`S46`), pemeringkatan kebijakan lintas rezim `ALL`, `MILD_D0_D2`, `BLOCKED_D3_D7`, `OUTLET_SHOCK_D5_D7` (`S47`), dan kontras bentuk hujan pada total identik (`S48`).
- **Ketidakpastian CRN, Jejak Temporal & Sensitivitas (`F`: `S49`–`S56`)**: `32` skenario sentinel (`8` konteks fisik × `4` kebijakan `G0..G3`, mencakup rezim ringan yang tuntas surut $< 24\text{ jam}$ dan rezim jenuh) beserta `32` trace 288 langkah `out/traces/trace_01.csv..trace_32.csv` (`S49`–`S50`), simulasi ensemble Monte Carlo `8 × 256 × 4 = 8.192` run berpasangan CRN atas guncangan intensitas badai, AR(1) temporal, infiltrasi tanah, dan penyumbatan/kekasaran saluran (`S51`), analisis kontras berpasangan `SE` & interval kepercayaan 95% (`S52`), dekomposisi ragam `CI95` vs IQR lintas skenario (`S53`), sapuan sensitivitas tanah & hujan (`S54`–`S55`), serta konvergensi $1/\sqrt{N}$ pada $N \in \{16..256\}$ (`S56`).
- **Atlas `768` SVG, Zlib, Determinisme & Kriteria (`G`: `S57`–`S64`)**: Pembuatan `768` SVG murni lintas keluarga `E1`–`E8` (`12` `E1`, `52` `E2`, `96` `E3`, `64` `E4`, `192` `E5`, `160` `E6`, `128` `E7`, `64` `E8`) lengkap dengan validasi `REXML::Document` dan batas `<= 30 KB` (`S57`–`S61`), uji kompresi *lossless* Zlib (`S62`), uji determinisme `fork` `1/2/4` pekerja & galeri [`atlas_index.html`](../../outputs/day010b/atlas_index.html) (`S63`), serta audit kriteria `c1`–`c18` dan `vacuous_flags` menuju [`outputs/day010b/results.json`](../../outputs/day010b/results.json) (`S64`).

## 4. Uraian Kode

| Berkas | Baris Efektif | Peran & Simbol Utama |
|---|---:|---|
| [`bin/urban_flood_atlas`](../../projects/ruby/day010b_urban_flood_atlas_ruby/bin/urban_flood_atlas) | 3 | Titik masuk CLI memanggil `UrbanFloodAtlas::CLI.run` |
| [`lib/urban_flood_atlas/cli.rb`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/cli.rb) | 75 | Subperintah `selftest`, `all`, `group <A..G>`, `workers <1\|2\|4>`, opsi `--scale`, `--workers` |
| [`lib/urban_flood_atlas/rng.rb`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/rng.rb) | 61 | SplitMix64 (`MASTER_SEED = 2026112902`), `derive_seed`, Box–Muller normal, `parallel_map` (`Process.fork` + `Marshal`) |
| [`lib/urban_flood_atlas/stats.rb`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/stats.rb) | 92 | `mean`, `sd`, `se_iid`, `ci95`, `quantile`, `median_iqr`, `jain_equity`, `district_gini`, `fnv1a_bytes`, `zlib_roundtrip_check` |
| [`lib/urban_flood_atlas/city.rb`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/city.rb) | 104 | Konstanta kisi 16 sub-DAS (`250.000 m^2`), `4` tutupan lahan `L0..L3`, `8` gangguan `D0..D7`, `5` kebijakan hijau `G0..G4` |
| [`lib/urban_flood_atlas/rain.rb`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/rain.rb) | 52 | `normalize_wet` & `8` profil hujan `R0..R7` dalam 4 pasangan setara total (`144, 180, 216, 288 mm`) |
| [`lib/urban_flood_atlas/network.rb`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/network.rb) | 483 | `topological_order` (Kahn's sort), `4` topologi DAG `T0..T3`, `precompute_routing` + `simulate_fast16` & `Network.simulate` |
| [`lib/urban_flood_atlas/svg.rb`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/svg.rb) | 247 | Peta $4\times 4$ `write_city_map`/`render_city_map`, skema DAG, XY/bars/heatmap `<path>` ringkas, validator REXML |
| [`lib/urban_flood_atlas/io.rb`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/io.rb) | 282 | `RunContext`, cache direktori `@made_dirs`, jalur cepat CSV polos, FNV-1a, `audit_csv`, galeri HTML, `results.json` |
| [`lib/urban_flood_atlas/selftest.rb`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/selftest.rb) | 83 | Suite tunggal `rake selftest` (5 kelompok uji terintegrasi) |
| `lib/urban_flood_atlas/stages_a.rb` .. `stages_g.rb` | 1.863 | Implementasi 64 tahap (`S01`–`S64`), indeks faktorial $O(1)$ (`S57`–`S61`), SVG paralel via `Process.fork`, serta audit kriteria |

## 5. Metode dan Alur Kerja

1. **Kesetaraan Satuan & Persamaan Neraca Air Per Langkah ($t = 0..287$)**:
   - Pada langkah 5 menit ($\Delta t = 300\text{ s} = 1/12\text{ jam}$), volume hujan di sub-DAS $i$ dengan luas $A = 250.000\text{ m}^2$ pada intensitas $r_t$ ($\text{mm/jam}$) bernilai $V_{\text{rain},i} = A \cdot r_t / 12.000\text{ m}^3$.
   - Luas permeabel alami $(1 - f_{\text{imp}})$ menyaring maksimum kapasitas tanah $F_{\text{soil},i}$; sisanya menjadi limpasan mentah yang bertemu penyimpanan bioretensi hijau $g_i$ (kapasitas infiltrasi aktif + tampungan pori $0.030\text{ m}$ yang mengering perlahan ke tanah selama musim kering).
   - Limpasan bersih bercampur dengan aliran masuk dari simpul hulu DAG menurut urutan topologis Kahn; volume keluar $Q_{\text{tot},i} = \min(W_{\text{avail},i},\, C_{\text{out},i} + \sum_v C_{i\to v})$ dibagi proporsional kapasitas antar outlet dan cabang keluar sehingga utilisasi saluran tidak pernah melampaui $1.0$ dan total tampungan + infiltrasi + ekspor = total hujan.
2. **Desain A Priori & Uji CRN Berpasangan**:
   - Ambang `c1`–`c18` dikunci sebelum skala penuh berjalan: sisa imbangan $\le 10^{-9}$, kontrol nol $\le 10^{-12}$, galat *fixture* tangan $\le 10^{-9}$, kesetaraan pasangan hujan $\le 10^{-4}\text{ m}^3$, kemonotonan hujan/kedap/hijau `0` pelanggaran, batas kapasitas $\le 1 + 10^{-9}$, determinisme `1/2/4` pekerja & eksekusi ulang identik, $\ge 1.200$ berkas total, $\ge 700$ SVG $\le 30.720\text{ B}$, kontras kebijakan aktif vs `G0` $|t| \ge 3.0\text{ SE}$, dan hipotesis khusus `c17` bahwa `G3` mengungguli `G1` minimal $2\%$ pada guncangan outlet serta signifikan CRN pada `D6` ($|t| \ge 3\text{ SE}$).

```mermaid
flowchart LR
  M["Master Seed 2026112902 (SplitMix64)"] --> A["A-B: S01-S18 Satuan, Fixture Tangan, 8 Hujan"]
  A --> B["C-D: S19-S38 4 DAG, Kedalaman, Equity & Kontrol Nol"]
  B --> C["E: S39-S48 5.120 Skenario Paralel & Ranking Kebijakan"]
  C --> D["F: S49-S56 32 Sentinel x 256 CRN & Sensitivitas"]
  D --> E["G: S57-S64 768 SVG (<=30KB), Galeri, Hash 1/2/4 & Audit"]
```

## 6. Output yang Ditargetkan (Kriteria A Priori `c1`–`c18`)

| ID | Deskripsi Kriteria A Priori | Ambang Resmi |
|---|---|---|
| `c1` | Konservasi imbangan volume air (faktorial + Monte Carlo CRN) | `max_rel_residual <= 1e-9` |
| `c2` | Kontrol negatif hujan nol pada seluruh 4 topologi DAG | Seluruh keluaran = `0` dalam `1e-12` |
| `c3` | Pencocokan 3 *fixture* DAG hitung tangan (`F1`, `F2`, `F3`) | `max_abs_err <= 1e-9` |
| `c4` | 4 pasangan profil hujan setara total volume (`R0/R1`..`R6/R7`) | Selisih pasangan `<= 1e-4 m^3` |
| `c5` | Kemonotonan intensitas hujan & rasio skala ($2.0\times$ vs $0.5\times$) | `0` pelanggaran & rasio `>= 2.0` |
| `c6` | Kemonotonan kedap air & infiltrasi tanah lintas tutupan `L0..L3` | `0` pelanggaran |
| `c7` | Kemonotonan kapasitas hijau pada tampungan dan limpasan bersih | `0` pelanggaran |
| `c8` | Invarian batas kapasitas saluran DAG & outlet | `max_edge_util <= 1.0 + 1e-9` |
| `c9` | Kemonotonan penyumbatan terkalibrasi + pelacakan anomali lintas grid | `0` pelanggaran pada *fixture* |
| `c10` | Paritas anggaran intervensi hijau (`G1..G4`) & batas per sub-DAS | `sum(alloc) == 3.20` ($\pm 10^{-9}$), `max <= 0.45` |
| `c11` | Indeks pemerataan *Jain* $[0.25, 1.0]$ & *Gini* pada *fixture* serta grid | *Fixture* tepat & grid dalam rentang sah |
| `c12` | Efektivitas intervensi hijau & diferensiasi penempatan faktorial | Terbaik vs `G0 >= 5%` & rentang `G1..G4 >= 1%` |
| `c13` | Determinisme paralel `workers = 1, 2, 4` & pengulangan penuh | Hash CSV FNV-1a identik bit demi bit |
| `c14` | Integritas kompresi Zlib tanpa rugi pada artefak utama | `0` ketidakcocokan *roundtrip* |
| `c15` | Volume atlas berkas, validasi XML SVG ($\le 30\text{ KB}$) & galeri statis | `>= 1.200` berkas, `>= 700` SVG `<= 30.720 B`, `0` tautan rusak |
| `c16` | Uji arah CRN kebijakan aktif (`G1..G3`) vs tanpa intervensi (`G0`) | Seluruh kebijakan aktif `|t| >= 3.0 SE` |
| `c17` | Hipotesis: pada guncangan outlet (`D5..D7`/`D6`), `G3` unggul $\ge 2\%$ dari `G1` | `shock_G3vsG1 >= 2%`, `D6 diff < 0`, `|t| >= 3.0 SE` |
| `c18` | Suite `rake selftest` lulus & nol bendera hampa (`vacuous_flags`) | `selftest == true` & `vacuous_flags == 0` |

## 7. Status Pencapaian

Ringkasan dari [`outputs/day010b/results.json`](../../outputs/day010b/results.json): **17/18 `tercapai`**, **1 `belum tercapai`** (`c17`), **0 `sebagian`**, **0 `hampa`**, `vacuous_flags = []`.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `c1` | `tercapai` | Residu relatif maks faktorial `2.21e-14`, MC CRN `2.99e-14` (`<= 1e-9`) |
| `c2` | `tercapai` | Maks galat hujan nol pada `T0..T3` = `0.00e+00` (`s37_zero_rain_control.csv`) |
| `c3` | `tercapai` | `3` *fixture* (`F1_Serial3`, `F2_YMerge4`, `F3_SplitBlocked4`): `max_abs_err = 0.00e+00` (`s06_manual_fixtures.csv`) |
| `c4` | `tercapai` | Selisih volume antar pasangan `0.00e+00 m^3`; selisih puncak akibat bentuk hujan hingga `+230.829,2 m^3` pada `PairC` (`s10_rain_pairs.csv`, `s48_rain_shape_effects.csv`) |
| `c5` | `tercapai` | `0` pelanggaran kemonotonan hujan; rasio limpasan $2.0\times / 0.5\times = 4.606$ (`s07_monotonicity_fixtures.csv`) |
| `c6` | `tercapai` | `0` pelanggaran lintas `L0..L3` (`L0` `134.857 m^3` $\to$ `L3` `487.223 m^3` di `s46_grid_aggregates.csv`) |
| `c7` | `tercapai` | `0` pelanggaran kemonotonan kapasitas hijau (`s07_monotonicity_fixtures.csv`) |
| `c8` | `tercapai` | Utilisasi cabang tertinggi di seluruh `13.312+` simulasi tepat `1.000000` (`<= 1.0 + 1e-9`) |
| `c9` | `tercapai` | `0` pelanggaran pada *fixture* (`s25_blockage_fixtures.csv`); `0` penurunan di probe `T3 5->9`; terdeteksi `87` penurunan puncak *peak-shaving* di grid penuh `5.120` skenario |
| `c10` | `tercapai` | Galat anggaran `G1..G4` maks `4.44e-16`, alokasi simpul maks `0.350 <= 0.45` (`s40_budget_parity.csv`) |
| `c11` | `tercapai` | *Fixture* Jain `[0.250, 1.000]` & Gini `[0.000, 0.750]` tepat (`s34_equity_fixtures.csv`); rentang grid Jain `[0.250, 1.000]` |
| `c12` | `tercapai` | Penurunan terbaik vs `G0` = `34.28%` (`G2`: `302.444` vs `460.170 m^3`); rentang antar kebijakan aktif `2.13%` (`6.588 m^3` antara `G2` dan `G3` di `s47_policy_ranking.csv`) |
| `c13` | `tercapai` | `workers 1/2/4` identik `f873534898690334` (`s63_workers_parity.csv`); `4x` eksekusi penuh (`W=1,2,4,4`) hash CSV FNV-1a identik `906a3717ce6c655f` |
| `c14` | `tercapai` | Zlib *roundtrip* `0` ketidakcocokan pada 4 berkas target (rasio kompresi `0.144`–`0.504` di `s62_zlib_roundtrip.csv`) |
| `c15` | `tercapai` | `5.985` berkas total (`5.215` CSV + `768` SVG + HTML + JSON); maks SVG `11.691 B <= 30.720 B`; `0` XML gagal (REXML & Python ET); `0/1.544` tautan rusak (`s63_gallery_and_svg_audit.csv`) |
| `c16` | `tercapai` | Seluruh kebijakan aktif unggul telak vs `G0` secara CRN: `min |t| = 167.57 SE` (`G1_minus_G0 = -125.565 m^3`, `s52_crn_paired_contrasts.csv`) |
| `c17` | `belum tercapai` | **Hipotesis `G3` mengungguli `G1` saat outlet terganggu tidak terbukti**: pada `OUTLET_SHOCK_D5_D7`, `G1` (`320.988 m^3`) mengalahkan `G3` (`323.405 m^3`, `-0.75%`); pada `D6` CRN berpasangan `G3 - G1 = +9.217,6 m^3` (`t = +21.74 SE`), sedangkan `G2 - G1 = +6.396,4 m^3` (`t = +16.45 SE`). Hanya kedalaman puncak ekstrem (`max_depth_mm`) yang lebih rendah pada `G3` (`225.7 mm` vs `231.0 mm` pada `G1` — lihat Bagian 8) |
| `c18` | `tercapai` | `rake selftest` lulus `5/5` (exit `0`, zero warnings `-w`) & `vacuous_flags = []` |

## 8. Jika Belum Tercapai, Sebagian, atau Deviasi

### 8.1 `c17` (`belum tercapai`) — Mengapa `G3` Kalah dari `G1` saat Penutupan Outlet Timur (`D6`)
- **FAKTA**: Di [`s47_policy_ranking.csv`](../../projects/ruby/day010b_urban_flood_atlas_ruby/out/s47_policy_ranking.csv), secara agregat `ALL` (`1.024` skenario per kebijakan), **`G2` (`UpstreamPriority`) terbaik #1** (`302.444,4 m^3`, turun `34.28%` dari `G0`), disusul `G4` (`303.712,2 m^3`), `G1` (`303.956,5 m^3`, Jain tertinggi `0.902`), dan `G3` (`309.032,0 m^3`). Pada rezim normal–ringan (`MILD_D0_D2`), `G2` mengungguli `G1` (`289.868` vs `292.945 m^3`, *win rate* `43.2%`). Namun saat `OUTLET_SHOCK_D5_D7`—khususnya `D6` (`EastOutletsClosed`, outlet `14` & `15` tertutup penuh)—**`G1` (`Uniform`) memenangkan `53.1%` skenario** (`320.988 m^3`) mengalahkan `G3` (`323.405 m^3`, `D6` CRN `G3 - G1 = +9.217,6 m^3`, `t = +21.74 SE`) maupun `G2` (`323.185 m^3`, `D6` CRN `G2 - G1 = +6.396,4 m^3`, `t = +16.45 SE`). Kendati demikian, `G3` tetap menurunkan *kedalaman puncak titik terparah* (`max_depth_mm = 225.7 mm` vs `G1 = 231.0 mm` dan `G2 = 254.1 mm`, serta mempertahankan `Jain = 0.852` vs `G2 = 0.752`).
- **PENYEBAB FISIS (HASIL MODEL)**:
  1. Kebijakan `G3` mengalokasikan hanya `0.05` di empat sub-DAS paling hulu (`S0..S3`), sementara `G1` menempatkan `0.20` secara merata (`4×` lebih besar di hulu). Di bawah badai deras + gangguan hilir, kapasitas simpan tampungan hijau hilir/tengah pada `G3` (`C_green = g * A * 0.030 m`) cepat jenuh pada jam-jam awal, lalu terus dibanjiri limpasan `95%` dari hulu yang tidak ditahan; sebaliknya `G1` dan `G2` memotong volume limpasan sejak sumber hulu sebelum saluran pengumpul jenuh.
  2. Ketika outlet Timur `14` & `15` ditutup penuh (`D6`), `G2` yang hanya memberi `0.08` di baris paling hilir (`S12..S15`) membiarkan node `14` dan `15` tergenang jauh lebih dalam (`254.1 mm`, `Jain` merosot ke `0.752`), sedangkan `G1` (`0.20` di baris `12..15`) meredam genangan lokal di outlet tertutup sekaligus tetap cukup kuat di hulu (`0.20`).
  3. Di dunia gangguan jaringan asimetris, tidak ada satu penempatan statis tunggal yang mendominasi di seluruh metrik: **`G2` optimal pada saluran normal & rata-rata keseluruhan**, sedangkan **`G1` lebih tangguh secara kota dan adil di bawah penutupan outlet yang tak terduga**. Sesuai prinsip anti-hampa, status `c17` tetap dilaporkan **`belum tercapai`**.

### 8.2 Temuan Non-Monoton *Peak-Shaving* (`87` Kasus `grid_drops` pada `c9`) & Efek Bentuk Hujan (`c4`)
- **FAKTA**: Pada grid faktorial penuh (`S47`), `87` pasang `(T, R, L, G)` menunjukkan puncak genangan total *turun* tipis ketika konduit tengah/hulu diperlambat dibanding `D0`, dan pada `s48_rain_shape_effects.csv` empat pasangan bervolume hujan identik berbeda puncak genangannya hingga `+230.829,2 m^3` (`PairC`: *SharpBurst* vs *Bimodal* di `216 mm`, $100\%$ dari `640` blok lebih tinggi).
- **ASUMSI & INTERPRETASI**: Dalam graf berbuffer simpul `CHAN_BUF_M3 = 1.500 m^3`, pelambatan sebagian cabang hulu (*throttling*) dapat mencegah tibanya dua puncak hidrograf secara bersamaan di simpul pertemuan utama sehingga buffer hilir tidak langsung jenuh serentak. Pada `PairB` ($180\text{ mm}$: `R3` *LatePeak* vs `R2` *EarlyPeak*), total `rain_m3` identik (`720.000 m^3`), namun *LatePeak* menaikkan puncak agregat rata-rata `+4.121 m^3` sementara *EarlyPeak* memperpanjang `zone_hours > 50 mm` sebesar `+35.93` zona-jam karena air yang datang lebih dini terperangkap di atas ambang `50 mm` lebih lama.

### 8.3 Deviasi Arsitektur & Tumpang Tindih ROADMAP
- **Tumpang tindih `docs/ROADMAP.md`**: Item `096` (*Hujan & genangan / cellular water flow*) berdekatan secara tematik dan belum dicentang; dokumen ini mencatat tumpang tindih tersebut tanpa mengubah maupun mencentang `docs/ROADMAP.md`.
- **Kepatuhan batas git `<= 30 MB`**: Berkas `out/large_s46_all_5120.csv` (`882 KB`) masuk `.gitignore` via pola `out/large_*.csv`; seluruh proyek + `5.120` CSV skenario + `32` trace + `62` CSV ringkasan tahap + `768` SVG + [`atlas_index.html`](../../outputs/day010b/atlas_index.html) + [`results.json`](../../outputs/day010b/results.json) berada di bawah `9 MB`.

### 8.4 Audit & Optimasi Performa (Tanpa Mengubah Makna Ilmiah)
- **Bottleneck yang Ditemukan**:
  1. `S51` (ensemble CRN `8.192` run) dan `S44` (grid faktorial `5.120` run) mengulang pembangunan tabel hash `[u, v]` per langkah, membuat lambda *closure* di loop dalam, serta memanggil `Array.new(16, 0.0)` berkali-kali pada 288 langkah; padahal jaringan Kota Arunika berukuran tetap 16 simpul berderajat keluar $\le 2$ dan memiliki *dry tail* kosong di akhir hari.
  2. Tahap SVG `S57`–`S61` menjalankan ~3.000 kali pencarian linear `O(5.120)` pada array faktorial, mengulang `224+` panggilan `Network.simulate` yang sebenarnya sudah dihitung di `S44`, serta merakit + memvalidasi `768` SVG secara serial di satu proses.
- **Optimasi yang Diterapkan**:
  - Menambahkan `precompute_routing`, `STATIC_ROUTING_CACHE`, dan solver flat [`Network.simulate_fast16`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/network.rb) yang menjaga pengelompokan operasi titik-mengambang IEEE-754 identik, menghindari alokasi per langkah, melewati aritmetika hijau pada `G0`, dan berhenti dini setelah *storage* kering di ekor musim.
  - Berbagi struktur `precomp` per `(cid, rep)` di `S51` lintas `G0..G3`, mempertahankan `node_depths` dari `S44`, membangun indeks hash $O(1)$ pada `StagesG`, memparalelkan perakitan + validasi REXML `768` SVG via `RNG.parallel_map` (`Process.fork`), serta menambah cache `@made_dirs` dan penulis CSV polos cepat di [`IOAudit`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/io.rb).
- **Benchmark `5x` Run (`WORKERS=4`, `ruby 4.0.9 +PRISM [arm64-darwin27]`)**:

| Metrik (`5x` Run) | Baseline Median (MAD) | Pasca-Optimasi Median (MAD) | Perubahan |
|---|---:|---:|---:|
| Waktu total terukur (`reported_total_sec`) | `14.4594 s` (`0.0645 s`) | `8.0762 s` (`0.0612 s`) | **`-44.15%`** |
| *Wall-clock* proses (`wall_sec`) | `14.6087 s` (`0.0365 s`) | `8.2755 s` (`0.0801 s`) | **`-43.35%`** |
| Tahap dominan `S51` (Ensemble CRN `8.192` run) | `5.6694 s` (`0.0120 s`) | `3.6001 s` (`0.0233 s`) | **`-36.50%`** |
| Tahap `S44` (Grid faktorial `5.120` run) | `3.4063 s` (`0.0227 s`) | `2.0051 s` (`0.0131 s`) | **`-41.14%`** |
| Pembuatan SVG `S57`–`S61` (`768` SVG) | `2.9161 s` (`0.0392 s`) | `0.6188 s` (`0.0314 s`) | **`-78.78%`** |
| Tahap `S45` (Penulisan `5.120` CSV skenario) | `0.6643 s` (`0.0226 s`) | `0.5772 s` (`0.0237 s`) | **`-13.11%`** |
| Tahap `S63` (Paritas pekerja `1/2/4` & galeri) | `0.3475 s` (`0.0071 s`) | `0.2415 s` (`0.0039 s`) | **`-30.50%`** |

- **Verifikasi Kebenaran & Kejujuran Ilmiah Pasca-Optimasi**:
  - **100% *Byte-Identical***: SHA256 gabungan atas semua `5.983` berkas keluaran deterministik (`5.214` CSV ilmiah non-waktu + `768` SVG + `atlas_index.html`) tetap tepat `6c2438eb2a8548bfe01f4b20c3ebb41155db3a99b1c9b58068467ba78d37ca16` di kelima eksekusi.
  - **Determinisme & Paritas**: `Det-CSV-FNV1a = 906a3717ce6c655f` dan `worker_hash_1p/2p/4p = f873534898690334` tidak berubah; `rake selftest` lulus `5/5` dengan `0` peringatan `ruby -w`.
  - **Temuan `c17` Dipertahankan Utuh**: Status `c17 = belum tercapai` tidak berubah sama sekali (`shock_G3vsG1 = -0.75%`, `D6_G3vsG1_t = +21.74 SE`, `diff = +9.217,6 m^3`).

## 9. Landasan Teori

1. **Konservasi Massa / Volume Diskret Multi-Kompartemen**: Setiap sub-DAS menyetarakan $V_{\text{rain}} = V_{\text{infil}} + V_{\text{export}} + \Delta S_{\text{node}} + \Delta S_{\text{green}}$ dengan toleransi presisi mesin (`2.21e-14`), diimplementasikan di [`Network.simulate`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/network.rb#L97-L283) dan diaudit di `S06`, `S16`, `S44`, `S51`.
2. **Konversi Satuan Hidrologi ($\text{mm/jam} \to \text{m}^3/\text{langkah}$)**: Dengan luas $A = 250.000\text{ m}^2$ dan $\Delta t = 5/60\text{ jam}$, faktor $A \cdot 10^{-3} \cdot (1/12) = A / 12.000$ menjamin ketelitian dimensional tanpa skala empiris tersembunyi ([`City`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/city.rb#L9-L17), `S11`, `S29`).
3. **Infiltrasi Terbatas Kapasitas Hortonian Disederhanakan**: Lahan permeabel $(1 - f_{\text{imp}})$ menginfiltrasi $\min((1-f_{\text{imp}})V_{\text{rain}},\, F_{\text{soil}})$ pada setiap langkah sebelum membangkitkan limpasan permukaan ([`Network.simulate`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/network.rb#L167-L170), `S12`–`S14`).
4. **Detensi Bioretensi Berkapasitas & Drainase Terkekang (*Green Infrastructure*)**: Fraksi hijau $g_i$ menambah kapasitas serap aktif serta tampungan penyangga kedalaman $0.030\text{ m}$ yang meluruh proporsional $0.25 F_{\text{green}}$ ke tanah ([`Network.simulate`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/network.rb#L156-L180), `S15`, `S39`–`S40`).
5. **Graf Berarah Asiklik (`DAG`) & Pengurutan Topologis Kahn**: Jaringan drainase disyaratkan bebas siklus melalui algoritma Kahn $O(|V|+|E|)$ sehingga aliran dari seluruh simpul hulu selesai sebelum memproses simpul hilir dalam satu sapuan per langkah ([`Network.topological_order`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/network.rb#L12-L34), `S19`–`S21`).
6. **Perutean Kapasitas Proporsional pada Percabangan DAG**: Keluaran simpul $i$ dibatasi $Q_{\text{tot},i} = \min(W_{\text{avail},i}, C_{\text{tot},i})$ lalu didistribusikan menurut nisbah kapasitas $C_{i\to v}/C_{\text{tot},i}$ untuk menjamin utilisasi saluran $\le 1.0$ ([`Network.simulate`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/network.rb#L182-L202), `S22`, `S24`).
7. **Degradasi Kapasitas & Anomali Hidrologi Jaringan (*Braess / Peak-Shaving*)**: Pengurangan kapasitas parsial ($0.5\times$) atau penyumbatan total ($0.0\times$) pada konduit dan outlet (`D1..D7`) dapat memperparah genangan lokal atau menggeser sinkronisasi puncak hidrograf antar cabang ([`City.edge_multiplier`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/city.rb#L95-L119), `S25`, `S42`, `S47`).
8. **Pemisahan Pengaruh Bentuk Hietograf dari Total Presipitasi**: Normalisasi pasangan profil `R0/R1` (`144 mm`), `R2/R3` (`180 mm`), `R4/R5` (`216 mm`), `R6/R7` (`288 mm`) membuat integral waktu identik hingga presisi $10^{-14}$ agar sensitivitas terhadap intensitas puncak dan skewness dapat diukur bersih ([`Rain.normalize_wet`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/rain.rb#L11-L16), `S10`, `S48`).
9. **Klasifikasi Dampak Spasio-Temporal (`zone_hours` & Waktu Resesi)**: Ambang kedalaman $50\text{ mm}$ di luar tampon saluran `1.500 m^3` mendefinisikan keterlampauan ruang-waktu `zone_hours` dan durasi surut ke $5\%$ volume puncak pada jendela kering 12 jam ([`Network.simulate`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/network.rb#L203-L270), `S31`–`S32`).
10. **Metrik Pemerataan Spasial: Indeks Jain & Koefisien Gini Distrik**: Indeks keadilan $J = (\sum d_k)^2 / (K \sum d_k^2) \in [1/K, 1]$ dan disparitas Gini antar-distrik mengukur ketimpangan beban genangan di `NW, NE, SW, SE` ([`Stats.jain_equity`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/stats.rb#L61-L83), `S33`–`S35`).
11. **Generator Acak SplitMix64 Turunan & *Common Random Numbers* (CRN)**: Aliran acak berumpun per `(stage, context, replicate)` memastikan vektor guncangan hujan AR(1), tanah, dan saluran dibagi identik di antara kebijakan `G0..G3` untuk membuang ragam antar-replikasi ([`RNG.derive_seed`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/rng.rb), [`StagesF.s51_crn_monte_carlo`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/stages_f.rb#L104-L154)).
12. **Inferensi Berpasangan, Kuantil Non-Parametrik & Dekomposisi Ragam**: Kesalahan baku berpasangan $t = \bar{\Delta} / \mathrm{SE}(\Delta)$, interval 95%, serta perbandingan setengah-lebar CI95 (`9.714 m^3`) terhadap IQR struktural (`440.632 m^3`, $\approx 45\times$ lebih besar) memisahkan derau Monte Carlo dari variasi kebijakan ([`StagesF.s52_crn_paired_contrasts`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/stages_f.rb#L215-L249), `S52`–`S53`, `S56`).
13. **Paralelisme `Process.fork` Berurutan Tetap & Audit Hash FNV-1a**: Pekerja anak memproses bagian indeks secara terisolasi melalui pipa `IO.pipe`+`Marshal` dan menggabung menurut ID berurutan agar keluaran `1/2/4` proses identik mutlak ([`RNG.parallel_map`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/rng.rb), `S44`, `S63`).
14. **Penyandian Geometri SVG `<path>` Terkompresi & Audit Anti-Hampa**: Menggabungkan segmen konduit dan *polyline* trace ke jalur ringkas agar seluruh `768` SVG lolos `REXML::Document` $\le 11.7\text{ KB}$, bersama pemindaian kolom konstan non-parameter & pelanggaran fisik otomatis ([`SVG`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/svg.rb), [`IOAudit::RunContext`](../../projects/ruby/day010b_urban_flood_atlas_ruby/lib/urban_flood_atlas/io.rb#L127-L168)).

## 10. Kesimpulan dan Batasan

- Implementasi Ruby stdlib murni [`projects/ruby/day010b_urban_flood_atlas_ruby`](../../projects/ruby/day010b_urban_flood_atlas_ruby) (`3.345` baris efektif pasca-optimasi, nol peringatan `ruby -w`) menuntaskan `64` tahap dengan median `8.08 s` pada 4 proses (`5x` run, turun `44.15%` dari baseline `14.46 s`), menghasilkan `5.985` berkas *byte-identical* (`5.215` CSV termasuk `5.120` skenario faktorial + `32` trace 288 langkah, `768` SVG XML valid $\le 11.69\text{ KB}$, galeri [`atlas_index.html`](../../outputs/day010b/atlas_index.html) dengan `1.544` tautan utuh, serta [`results.json`](../../outputs/day010b/results.json)), `vacuous_flags = []`, dan determinisme bit-identik lintas `workers = 1, 2, 4` (`906a3717ce6c655f`).
- Sebanyak **17 dari 18** kriteria tercapai, dan **`c17` berstatus `belum tercapai`** secara jujur: penempatan hijau bertarget hilir `G3` ternyata tertinggal dari kebijakan seragam `G1` saat outlet Timur tertutup (`D6`: `+9.217,6 m^3`, `t = +21.74 SE`), membuktikan keunggulan penangkapan hulu `G2` secara rata-rata (`-34.28%` vs `G0`) dan ketangguhan sebaran merata `G1` (`53.1%` *win rate*) terhadap penutupan outlet yang tak terduga.
- **Batasan Model**: Kisi sintetis Kota Arunika menggunakan geometri seragam 16 sel, langkah waktu diskret `5 menit` tanpa persamaan momentum St. Venant atau arus balik hilir (*backwater*), profil hujan seragam secara spasial per langkah di ke-16 sub-DAS, serta kebijakan intervensi hijau statis yang belum mengoptimalkan asimetri gangguan tertentu.

## 11. Referensi dan Jejak Bukti

- **Kode sumber proyek**: [`projects/ruby/day010b_urban_flood_atlas_ruby`](../../projects/ruby/day010b_urban_flood_atlas_ruby) (`Rakefile`, `bin/urban_flood_atlas`, `lib/urban_flood_atlas/*.rb`).
- **Manifes hasil JSON & galeri HTML**: [`outputs/day010b/results.json`](../../outputs/day010b/results.json), [`outputs/day010b/atlas_index.html`](../../outputs/day010b/atlas_index.html).
- **Tabel audit & keluaran utama**: [`out/s46_grid_aggregates.csv`](../../projects/ruby/day010b_urban_flood_atlas_ruby/out/s46_grid_aggregates.csv), [`out/s47_policy_ranking.csv`](../../projects/ruby/day010b_urban_flood_atlas_ruby/out/s47_policy_ranking.csv), [`out/s48_rain_shape_effects.csv`](../../projects/ruby/day010b_urban_flood_atlas_ruby/out/s48_rain_shape_effects.csv), [`out/s51_mc_replications_summary.csv`](../../projects/ruby/day010b_urban_flood_atlas_ruby/out/s51_mc_replications_summary.csv), [`out/s52_crn_paired_contrasts.csv`](../../projects/ruby/day010b_urban_flood_atlas_ruby/out/s52_crn_paired_contrasts.csv), [`out/s64_criteria_summary.csv`](../../projects/ruby/day010b_urban_flood_atlas_ruby/out/s64_criteria_summary.csv).
- **Atlas visual (`768` SVG)**: [`outputs/figures/`](../../outputs/figures).
- **Rujukan metodologi hidrologi & komputasi**:
  - Jain, R., Chiu, D.-M., & Hawe, W. R. (1984). *A quantitative measure of fairness and discrimination for resource allocation in shared computer system*. DEC Research Report TR-301.
  - Horton, R. E. (1933). *The role of infiltration in the hydrologic cycle*. Eos, Transactions American Geophysical Union, 14(1), 446–460.
  - Kahn, A. B. (1962). *Topological sorting of large networks*. Communications of the ACM, 5(11), 558–562.
  - Steele, G. L., Lea, D., & Flood, C. H. (2014). *Fast splittable pseudorandom number generators* (SplitMix64). OOPSLA ’14, 453–472.
  - Law, A. M. (2015). *Simulation Modeling and Analysis* (Common Random Numbers variance reduction). McGraw-Hill.
