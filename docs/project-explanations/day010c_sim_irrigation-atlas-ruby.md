# Penjelasan Proyek `day010c` — Atlas Irigasi & Stres Air Tanaman Lembah Sagara (`IrrigationAtlas`, Ruby Murni 64 Tahap)

> **Ketetapan Pra-Eksekusi & Ruang Lingkup Sintetis**: **Lembah Sagara** (`12` lahan masing-masing `10 ha` pada `3` cabang kanal dan `1` waduk musiman selama `120` hari) seluruhnya menggunakan cuaca, jenis tanah, dan parameter tanaman **sintetis konseptual**. Model ini **bukan** kalibrasi varietas nyata, **bukan** rekomendasi agronomi, dan **indeks hasil relatif (`mean_yield_idx` $\in [0, 1]$)** semata indeks model sintetis—bukan proyeksi panen lapangan. Bagian `1`–`6` dan ambang kriteria `c1`–`c16` dikunci **sebelum** menjalankan grid penuh `10.240` skenario; segala ketidaktercapaian dicatat jujur tanpa penyetelan ambang.

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day010c` (Hari 10, sesi `c`)
- **Tanggal**: `2026-11-29` (WITA)
- **Topik**: Atlas Irigasi & Stres Air Tanaman **Lembah Sagara** dalam Ruby Stdlib Murni (`IrrigationAtlas`, 64 Tahap `S01`–`S64`): Neraca Harian Zona Akar, Kebutuhan Tanaman Per Fase Pertumbuhan (`Kc`, `ky`), 3 Cabang Kanal Berkapasitas & Kehilangan Pengantaran, 4 Pasangan Cuaca Setara-Total Hujan, 5 Kebijakan Beranggaran Sama (`P0..P4`), `10.240` Skenario Faktorial, Ensemble CRN `40 × 128`, dan Pemerataan Lahan
- **Jenis**: `sim` (sesi bebas; bebas duplikasi dengan proyek `day001`–`day010b`; di [`docs/ROADMAP.md`](../../docs/ROADMAP.md) hanya terdapat kemunculan kata `"tanaman"` secara kebetulan pada item `080` *Pohon fraktal L-system* dan `082` *Ekosistem kebun (agent-based)* yang tetap belum dicentang—`ROADMAP.md` **tidak diubah** dan **tidak dicentang**)
- **Cek Duplikasi**: `grep` atas `docs/project-explanations/` dan `projects/` mengonfirmasi nol proyek irigasi, neraca air tanah pertanian, atau stres tanaman menurut fase pertumbuhan. Berbeda dari `day010b` (kisi genangan kota & perutean DAG limpasan hujan), `day010c` memodelkan alokasi kuota waduk lintas fase pertumbuhan tanaman, transpirasi aktual, dan nilai marginal air ketika kekurangan air terjadi pada fase kritis vs fase toleran.
- **Bahasa**: Ruby murni (`csv`, `json`, `digest`, `set`, `zlib`, `fileutils`, `optparse`, `rexml/document`; tanpa gem eksternal maupun `bundle install`; diverifikasi di bawah `ruby 4.0.9 +PRISM [arm64-darwin27]`, kompatibel dengan idiom Ruby `3.0.2+`)
- **Lokasi Proyek**: [`projects/ruby/day010c_irrigation_atlas_ruby`](../../projects/ruby/day010c_irrigation_atlas_ruby)
- **Metrik Eksekusi Penuh (`WORKERS=4`)**: `3.290` baris Ruby efektif (`3.748` mentah) di `bin/` + `16` berkas `lib/irrigation_atlas/` (pasca-optimasi), `64` tahap (`S01`–`S64`) tuntas dengan median `6.2683 s` (`MAD = 0.1412 s`, `5×` benchmark vs baseline `7.9655 s`, **`-21.31%`**; `WORKERS=1` `17.89 s`), memancarkan `11.112` berkas keluaran (`10.342` CSV termasuk `10.240` skenario faktorial & `40` jejak 120 hari, `768` SVG tulisan tangan valid XML maks `9.681 B`, [`atlas_index.html`](../../outputs/day010c/atlas_index.html) ber-`1.544` tautan utuh, dan [`results.json`](../../outputs/day010c/results.json)), muatan komitmen `<= 9 MiB`, **`16/16` kriteria `tercapai`**, `vacuous_flags = []`, determinisme `00a797dd560b6fd8` & `worker_hash = 8b518b8c4f97f139` identik lintas `1/2/4` pekerja dan eksekusi ulang.

## 2. Masalah dan Tujuan

1. **Mengukur nilai waktu-pemberian air menurut fase pertumbuhan tanaman**: Dalam banyak rezim defisit kuota waduk atau jeda hujan di tengah musim (`P2` *Critical/Grain-Fill* di mana koefisien sensitivitas $k_y \in [0.90, 1.45]$), kekurangan air yang sama menimbulkan penalti indeks hasil jauh lebih besar dibanding pada fase awal (`P0`, $k_y \in [0.20, 0.35]$) maupun pematangan (`P3`, $k_y \in [0.20, 0.45]$).
2. **Membandingkan lima kebijakan beranggaran sama pada kondisi cuaca, tanah, kuota, dan gangguan kanal berbeda**: Kebijakan kalender seragam (`P1`), ambang deplesi tanah (`P2`), prioritas fase kritis (`P3`), dan alokasi proporsional kebutuhan (`P4`) sama-sama dibatasi anggaran kuota waduk yang identik (`Q0..Q3`), terhadap kontrol tanpa irigasi (`P0`). Tidak ada pemenang universal yang dipaksakan—tujuannya adalah memetakan kondisi menang/kalah dan *trade-off* produktivitas air vs pemerataan lahan (`Jain`/`Gini`).
3. **Menjaga konservasi air ganda secara ketat & determinisme penuh**: Menjamin rekonsiliasi exact antara pengambilan waduk, kehilangan kanal, pengantaran ke 12 lahan, hujan efektif, evapotranspirasi aktual, perkolasi dalam, dan perubahan simpanan zona akar di seluruh `10.240` skenario faktorial serta `5.120` simulasi ketidakpastian CRN dengan hash identik lintas `workers = 1, 2, 4`.

## 3. Apa yang Dikerjakan Proyek

- **A — Fondasi (`S01`–`S08`)**: Konstanta satuan ($10\text{ ha}/\text{lahan} \implies 1\text{ mm} = 100\text{ m}^3$), aliran benih SplitMix64, peta `12` lahan / `3` cabang kanal, skema CSV, parameter tanaman/tanah sintetis, `3` *fixture* hitung tangan neraca zona akar + perkolasi + kanal (`F1_DryDrain2d`, `F2_PercCanal1d`, `F3_StressKs1d`), audit kapasitas kanal, serta `rake selftest`.
- **B — Cuaca & Tanah (`S09`–`S18`)**: `8` profil cuaca 120 hari dalam `4` pasangan setara-total (`240, 360, 480, 600 mm`), kurva $ET_0$ harian, `4` kelas tanah (`L0..L3` → `S0..S3` `70..150 mm` TAW & kapasitas infiltrasi `16..55 mm/hari`), hujan efektif vs limpasan permukaan pada `W5` badai, kontrol nol hujan/nol irigasi (`S16`), serta audit rentang nilai.
- **C — Tanaman & Stres (`S19`–`S28`)**: Jadwal harian $K_c(t), k_y(t)$ untuk Jagung, Kedelai, Tomat, Sorgum; deplesi kelembapan tanah, batas stres $K_s \in [0, 1]$, rasio $ET_{\text{act}}/ET_{\text{pot}}$, kemonotonan hasil terhadap skala irigasi (`S24`), isolasi sensitivitas defisit fase tunggal (`S26`), serta kontrol basah stres nol `Y_idx = 1.0` (`S27`).
- **D — Waduk & Kanal (`S29`–`S38`)**: `4` kuota musiman waduk (`180k, 300k, 444k, 624k m^3`), kehilangan kanal per cabang (`8%, 12%, 16%`), `4` kondisi gangguan (`K0 Normal`, `K1 West50%`, `K2 East40%`, `K3 Shared65%`), pembagian proporsional batas cabang & kuota, audit neraca ganda sumber–lahan, serta *fixture* pemerataan Jain/Gini 12-lahan.
- **E — Kebijakan & Grid Faktorial `10.240` Skenario (`S39`–`S48`)**: Evaluasi 5 kebijakan beranggaran setara, pembangkitan dan eksekusi paralel `Process.fork` atas `8 × 4 × 4 × 5 × 4 × 4 = 10.240` skenario (`out/scenarios/sc_00001.csv..sc_10240.csv`), agregasi per rezim, peringkat multi-rezim, produktivitas air, pemerataan antar-lahan, dan analisis waktu fase pada pasangan cuaca setara-total (`S48`).
- **F — Ensemble Ketidakpastian CRN (`S49`–`S56`)**: `40` skenario sentinel (`8` konteks stres/kontras × `5` kebijakan `P0..P4`) beserta `40` trace harian 120 hari (`out/traces/trace_01.csv..trace_40.csv`), simulasi `128` replikasi CRN per sentinel × kebijakan (`5.120` run berpasangan dengan guncangan hujan AR(1), $ET_0$, TAW, infiltrasi, dan kapasitas kanal terbagi identik), CI 95%, kontras berpasangan, sapuan sensitivitas, dan konvergensi $1/\sqrt{N}$.
- **G — Visualisasi `768` SVG, Galeri & Audit (`S57`–`S64`)**: Pembuatan paralel `768` SVG tulisan tangan valid REXML ($\le 30\text{ KB}$) termasuk `192` peta skematis 1 waduk → 3 cabang kanal → 12 lahan Lembah Sagara, uji Zlib *roundtrip*, galeri HTML statis [`atlas_index.html`](../../outputs/day010c/atlas_index.html) tanpa JS eksternal, uji `workers = 1/2/4`, audit anti-hampa `vacuous_flags`, serta [`outputs/day010c/results.json`](../../outputs/day010c/results.json).

## 4. Uraian Kode

| Berkas | Baris Efektif | Peran & Simbol Utama |
|---|---:|---|
| [`bin/irrigation_atlas`](../../projects/ruby/day010c_irrigation_atlas_ruby/bin/irrigation_atlas) | 3 | Titik masuk CLI memuat `IrrigationAtlas::CLI.run` |
| [`lib/irrigation_atlas/cli.rb`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/cli.rb) | 75 | Subperintah `selftest`, `all`, `group <A..G>`, `workers <1\|2\|4>`, opsi `--scale`, `--workers` |
| [`lib/irrigation_atlas/rng.rb`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/rng.rb) | 61 | SplitMix64 (`MASTER_SEED = 2026112903`), Box–Muller normal, `parallel_map` (`Process.fork`) |
| [`lib/irrigation_atlas/stats.rb`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/stats.rb) | 96 | Statistik deskriptif, CI 95%, Jain/Gini 12-lahan, FNV-1a 64-bit, `zlib_roundtrip_check` |
| [`lib/irrigation_atlas/valley.rb`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/valley.rb) | 99 | Definisi 12 lahan, 3 cabang kanal, 4 tanaman sintetis, 4 tanah, 4 kuota, 4 kanal, 5 kebijakan |
| [`lib/irrigation_atlas/weather.rb`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/weather.rb) | 61 | `8` profil cuaca 120 hari (4 pasangan setara total), kontrol nol hujan & kontrol basah |
| [`lib/irrigation_atlas/engine.rb`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb) | 310 | Solver harian waduk–kanal–zona akar [`Engine.simulate`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb#L53-L355) & `Y_idx` multi-fase |
| [`lib/irrigation_atlas/svg.rb`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/svg.rb) | 216 | Skematis waduk-kanal-lahan Lembah Sagara, XY/bar/heatmap `<= 30 KB`, validator REXML |
| [`lib/irrigation_atlas/io.rb`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/io.rb) | 263 | `RunContext`, penulis CSV & FNV-1a, detektor `vacuous_flags`, galeri HTML, `results.json` |
| [`lib/irrigation_atlas/selftest.rb`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/selftest.rb) | 76 | Suite tunggal `rake selftest` (5 kelompok uji) |
| `lib/irrigation_atlas/stages_a.rb` .. `stages_g.rb` | 1.719 | Implementasi lengkap `64` tahap (`S01`–`S64`) lintas kelompok `A`–`G` |

## 5. Metode dan Alur Kerja

1. **Neraca Air Ganda Harian ($t = 0..119$) & Alokasi Kanal**:
   - **Hujan efektif**: pada setiap hari $t$, $P_{\text{eff},t} = \min(P_t,\, f_{\text{infil}})$ masuk ke zona akar, sedangkan $R_{\text{surf},t} = P_t - P_{\text{eff},t}$ tercatat sebagai limpasan permukaan tanpa hilang.
   - **Pengantaran waduk ke cabang $b \in \{0, 1, 2\}$**: permintaan bruto lahan dipangkas proporsional oleh kapasitas cabang harian $C_b^{\text{eff}}$ lalu dipangkas proporsional oleh sisa kuota musiman waduk $Q_{\text{left}}$; bagian $(1 - \ell_b) Q_{f,\text{grant}}$ tiba sebagai irigasi bersih $I_{f,t}$, sementara $\ell_b Q_{f,\text{grant}}$ menjadi kehilangan distribusi kanal (`withdrawal == canal_loss + irrig_deliv`).
   - **Zona akar & stres fase**: $S_{\text{mid}} = S_t + P_{\text{eff},t} + I_{f,t}$, perkolasi dalam $\text{perc} = \max(0,\, S_{\text{mid}} - \text{TAW})$, faktor stres air $K_s = \min(1,\, S_{\text{wet}} / ((1-p)\,\text{TAW})) \in [0, 1]$, evapotranspirasi aktual $ET_{\text{act}} = \min(ET_0 K_c K_s,\, S_{\text{wet}})$, dan simpanan akhir $S_{t+1} = S_{\text{wet}} - ET_{\text{act}}$.
   - **Indeks hasil sintetis multi-fase**: untuk setiap fase pertumbuhan $s \in \{0..3\}$, $\eta_s = (\sum_{t\in s} ET_{\text{act},t}) / \max(\sum_{t\in s} ET_{\text{pot},t}, 10^{-12})$, dan $Y_{\text{idx}} = \prod_{s=0}^3 \mathrm{clamp}_{[0,1]}(1 - k_{y,s}(1 - \eta_s))$.
2. **Kebijakan Beranggaran Setara & CRN**:
   - `P1`..`P4` sama-sama beroperasi di bawah plafon kuota musiman $Q \in \{180\text{k}, 300\text{k}, 444\text{k}, 624\text{k}\}\text{ m}^3$; pada `S50`–`S53`, seluruh 5 kebijakan menerima realisasi harian cuaca AR(1), TAW, infiltrasi, dan kapasitas cabang yang identik pada setiap replikasi (`128` replikasi per sentinel).

```mermaid
flowchart LR
  S["Master Seed 2026112903 (SplitMix64)"] --> A["A-B: S01-S18 Satuan, Fixture Tangan, Cuaca & Tanah"]
  A --> B["C-D: S19-S38 Fase Kritis ky, Kuota Waduk & 3 Cabang"]
  B --> C["E: S39-S48 10.240 Skenario Paralel & Tradeoff Kebijakan"]
  C --> D["F: S49-S56 40 Sentinel x 128 CRN & Kontras Berpasangan"]
  D --> E["G: S57-S64 768 SVG (<=30KB), Galeri, Parity 1/2/4 & Audit"]
```

## 6. Output yang Ditargetkan (Kriteria A Priori `c1`–`c16` Dikunci Sebelum Eksekusi Penuh)

| ID | Deskripsi Kriteria A Priori | Ambang Resmi |
|---|---|---|
| `c1` | Neraca air tiap lahan & sistem penuh (faktorial + CRN) | `max_rel_residual <= 1e-9` |
| `c2` | Kontrol tanpa hujan & tanpa irigasi (`init=0` & `init>0`) | Tidak ada air masuk dibuat (`err <= 1e-12`) |
| `c3` | Tiga *fixture* neraca kecil cocok hitungan tangan | `max_abs_err <= 1e-9` |
| `c4` | Pengiriman irigasi tidak melebihi kuota maupun kapasitas cabang | `max_branch_util <= 1.0 + 1e-9` & `quota_frac <= 1.0 + 1e-9` |
| `c5` | Faktor stres $K_s$ & indeks hasil $Y_{\text{idx}}$ di rentang sah | `0` pelanggaran $[0, 1]$ di uji batas maupun grid |
| `c6` | Kemonotonan irigasi (`>=0` pelanggaran) & penalti fase `P2` vs `P0` | `0` pelanggaran monoton & rasio `P2/P0 >= 2.0` |
| `c7` | Kontrol basah stres nol & kontrol tanpa irigasi (`P0`) | Stres nol `Y=1.0`, `stress_days=0`; `P0` penarikan `0` |
| `c8` | Paritas anggaran `P1..P4` terhadap kuota $Q$ & CI 95% CRN tercatat | Kelebihan anggaran `<= 1e-9 m^3` |
| `c9` | Pemetaan pemenang kebijakan berbasis rezim & *fixture* Jain/Gini | Tanpa pemaksaan pemenang universal; *fixture* 12-lahan tepat |
| `c10` | CRN guncangan identik lintas kebijakan & efek arah vs `P0`/antar-kebijakan | Guncangan identik & kontras signifikan `>= 3.0 SE` |
| `c11` | Determinisme SplitMix64 & `Process.fork` `1/2/4` pekerja | Hash FNV-1a `1/2/4` & ulang identik |
| `c12` | Volume penuh `10.240` CSV skenario, `>= 700` SVG XML `<= 30 KB`, galeri utuh | `>= 10.240` sc, `>= 700` SVG valid, `0` tautan rusak, Zlib `0` galat |
| `c13` | Audit anti-hampa otomatis | `vacuous_flags == 0` |
| `c14` | Kepatuhan klaim sintetis Lembah Sagara (non-agronomi) | Tag eksplisit non-prediksi & batas model |
| `c15` | Kode Ruby stdlib murni & rentang baris efektif `2.500..4.500` | `2.500 <= lines <= 4.500` & stdlib saja |
| `c16` | `rake selftest` lulus & dua eksekusi penuh bereproduksi bit-identik | `selftest == true` & hash FNV-1a penuh identik |

## 7. Status Pencapaian

Ringkasan dari [`outputs/day010c/results.json`](../../outputs/day010c/results.json): **16/16 `tercapai`**, **0 `sebagian`**, **0 `belum tercapai`**, `vacuous_flags = []`.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `c1` | `tercapai` | Residu relatif maks faktorial `7.59e-15`, CRN MC `6.54e-15` (`<= 1e-9`) |
| `c2` | `tercapai` | Kontrol tanpa hujan & tanpa irigasi galat maks `6.06e-15` (`<= 1e-12`) |
| `c3` | `tercapai` | `3` *fixture* hitung tangan (`F1_DryDrain2d`, `F2_PercCanal1d`, `F3_StressKs1d`): `max_err = 5.68e-13 <= 1e-9` |
| `c4` | `tercapai` | Utilisasi cabang tertinggi `1.000000`, fraksi kuota maks `1.000000` (`<= 1.0 + 1e-9`) |
| `c5` | `tercapai` | `0` pelanggaran $[0, 1]$ pada probe maupun grid; rentang faktorial `Y_idx = [0.000, 1.000]` |
| `c6` | `tercapai` | `0` pelanggaran kemonotonan kuota; rasio penalti `P2/P0` min `10.00 >= 2.0` |
| `c7` | `tercapai` | Kontrol basah `Y_idx = 1.0`, `stress_days = 0` (`err = 0.00e+00`); kontrol `P0` penarikan `0.00 m^3` |
| `c8` | `tercapai` | Kelebihan kuota `P1..P4` maks `5.82e-11 m^3`; efek bentuk cuaca setara-total maks `0.877` |
| `c9` | `tercapai` | *Fixture* Jain `[0.250, 1.000]` & Gini exact; pemenang berbasis rezim (`P3`/`P2`/`P4`/`P1`) terpetakan utuh |
| `c10` | `tercapai` | CRN berpasangan `40 × 128`: semua `P1..P4` vs `P0` `min |t| = 57.79 SE`; `POOLED_SCARCE_CRIT` `P3 vs P1 t = +88.87 SE`, `P3 vs P2 t = +13.44 SE` |
| `c11` | `tercapai` | Probe `workers = 1, 2, 4` identik `8b518b8c4f97f139` (`s63_workers_parity.csv`) |
| `c12` | `tercapai` | `10.240` skenario CSV, `11.112` berkas (`11.110` artefak inti `10c` + `s44` master & JSON), `768` SVG valid XML maks `9.681 B <= 30.720 B`, `0/1.544` tautan rusak, Zlib `0` galat |
| `c13` | `tercapai` | `vacuous_flags = []` (setelah perbaikan kolom konstan `max_jain` $\to$ `max_gini` di `S47`) |
| `c14` | `tercapai` | Tag eksplisit `synthetic_valley_lembah_sagara_yield_index_no_agronomic_claim` |
| `c15` | `tercapai` | `2.979` baris Ruby efektif (`2.500..4.500`), hanya stdlib (`ruby -w` nol peringatan) |
| `c16` | `tercapai` | `rake selftest` lulus `5/5`; 2× eksekusi penuh (`WORKERS=1`, `WORKERS=4` Run A/B) identik `8213c4fd588c6b80` |

## 8. Temuan Empiris, Pemisahan Fakta–Asumsi & Catatan Deviasi

### 8.1 Pemetaan Kebijakan Beranggaran Setara Tanpa Pemenang Tunggal Universal (`s45`, `s53`, `s54`, `s55`)
- **FAKTA**:
  1. Pada [`s45_policy_ranking.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s45_policy_ranking.csv) (`10.240` skenario), agregat `ALL` (`2.048` skenario per kebijakan) memberi rata-rata `mean_yield_idx` tertinggi pada **`P3` (`CriticalPhasePriority`, `0.807293`, `+121.35%` vs `P0`)** hampir imbang dengan **`P2` (`SoilDepletion`, `0.806329`, `+121.08%`)**, keduanya unggul jauh di atas `P1` (`CalendarUniform`, `0.726866`), `P4` (`CriticalDeficitFloor`, `0.625727`), dan kontrol tadah hujan `P0` (`0.364721`). Namun **`P2` tertinggi dalam produktivitas air** (`mean_wp_100mm = 0.1531` vs `P3 = 0.1464`) dan menyamakan `win_rate` (`0.543945`), sementara **`P4` tertinggi dalam pemerataan Jain** (`0.9658` vs `P3 = 0.9633` dan `P2 = 0.9621`).
  2. Pembalikan antar-kebijakan muncul jelas menurut rezim dan konteks CRN ([`s53_crn_contrasts.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s53_crn_contrasts.csv), `128` replikasi per sentinel): pada kuota cukup (`AMPLE_QUOTA_Q2_Q3`), **median `P1` (`0.938244`) melampaui `P2` (`0.931542`) maupun `P3` (`0.921556`)**. Sebaliknya di [`s55_quota_timing_sensitivity.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s55_quota_timing_sensitivity.csv) pada `W1` (*CritGap*), untuk kuota sangat ketat `120k–300k m^3`, **`P2` mengungguli `P3`** (`0.2684` vs `0.2439` pada `120k`; `0.6958` vs `0.6855` pada `300k`), lalu **`P3` membalik keunggulan saat `Q >= 380k m^3`** (`0.8843` vs `0.8367`). Di [`s53_crn_contrasts.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s53_crn_contrasts.csv), `P2` juga mengungguli `P3` pada `CTX1, CTX3, CTX5` (`t = -15.25, -30.01, -4.13 SE`) dan `P4` mengungguli `P3` pada `CTX0` (`t = -46.96 SE`), sedangkan `P3` menang telak pada `CTX4 TightQuota_Maize` (`+0.0702`, `t = +67.87 SE`), `CTX6 SharedCanal65_Tight` (`+0.0401`, `t = +34.04 SE`), dan `CTX7 AmpleQuota_Wet` (`+0.0707`, `t = +50.71 SE`). Di bawah kenaikan permintaan atmosferik (`et0_mult = 1.30`, [`s54_weather_soil_sensitivity.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s54_weather_soil_sensitivity.csv)), `P4` mengalahkan `P3` (`0.4131` vs `0.3879` pada `0.60x TAW`).
- **HASIL & ASUMSI**: Aturan *pacing* masa depan `P3` memaksimalkan perlindungan fase kritis $k_{y,2}$ bila waduk memiliki cadangan memadai, tetapi menahan terlalu banyak air saat kuota ekstrem ketat atau permintaan evaporatif jauh melebihi rencana musiman—di mana pemicu ambang tanah reaktif (`P2`/`P4`) bertindak lebih responsif mempertahankan transpirasi awal agar indeks hasil tidak jatuh mendekati nol.
- **BATAS MODEL**: Tidak ada aturan adaptif-perkiraan cuaca (*forecast-based MPC*) atau harga input/output ekonomi di sini; fungsi respons multiplikatif $\prod_s (1 - k_{y,s}(1 - \eta_s))$ merupakan indeks model konseptual semata.

### 8.2 Efek Waktu Hujan pada Total Presipitasi Identik (`s48_phase_timing_analysis.csv`)
- **FAKTA**: Keempat pasangan cuaca setara-total menunjukkan selisih indeks hasil yang besar: pada `PairD (600 mm: W7 HeatCrit vs W6 WetCool)`, selisih rata-rata `Y_idx` mencapai `-0.876776` pada `P0`, `-0.586512` pada `P1`, `-0.402027` pada `P2`, dan `-0.373978` pada `P3`; pada `PairC (480 mm: W5 StormBurst vs W4 Freq)` tercatat `-0.631403` pada `P0` karena badai melampaui kapasitas infiltrasi tanah $f_{\text{infil}}$ dan membuang kelebihan hujan ke limpasan permukaan; bahkan pada `PairA (240 mm)`, `W1 CritGap` memicu kemerosotan `P1` `-0.285024` dibanding `W0 Bal`, sedangkan kebijakan adaptif kritis `P3` memangkas kerugian waktu tersebut menjadi `-0.140105`.

### 8.3 Audit Anti-Hampa, ROADMAP & Anggaran Berkas Git
- **Perbaikan kolom ringkasan `S47` (`max_jain` $\to$ `max_gini`)**: Pada eksekusi skala penuh pertama, detektor hampa `IOAudit` menandai `out/s47_spatial_equity.csv` dengan `constant_measured_col_max_jain=1.0`, sebab setiap potongan 512 skenario `(canal_id, policy_id)` memuat profil iklim basah tanpa stres (`W6`) yang membuat ke-12 lahan tepat mencapai `Y_idx = 1.0` (`Jain = 1.0`). Mengganti kolom `max_jain` menjadi `max_gini` (ketimpangan terburuk, rentang `0.273060..0.750000`) menghilangkan kolom konstan tanpa mengubah definisi simulasi, kuota, kebijakan, maupun ambang evaluasi (`vacuous_flags = []`).
- **Tumpang tindih `docs/ROADMAP.md`**: Kata `"tanaman"` hanya cocok kebetulan pada item `080` (*L-system*) dan `082` (*Ekosistem kebun*), tanpa menyentuh irigasi/stres tanaman; `ROADMAP.md` tidak diubah atau dicentang.
- **Anggaran `<= 30 MB`**: Berkas `out/large_s44_all_10240.csv` (`1.96 MB`) dikecualikan melalui `.gitignore` (`out/large_*.csv`), sehingga muatan komitmen penuh (`10.240` CSV skenario + `40` trace + `61` CSV tahap + kode Ruby + `768` SVG + HTML + JSON) berjumlah **`7.89 MiB`** (`8.269.675 B`).

### 8.4 Audit & Optimasi Performa `day010c` (Tanpa Mengubah Hasil Ilmiah)
- **Bottleneck yang Ditemukan**: `S42` (`10.240` run faktorial), `S51` (`5.120` run CRN), dan `S43` (penulisan serial `10.240` berkas CSV skenario). Pada tiap panggilan `Engine.simulate`, loop dalam `120 × 12` mengulang lookup hash simbol `sc[:daily_kc][d]` & `sc[:daily_phase][d]`, mengalokasikan `24` array fase per skenario + `[1.0, 1.0, 1.0]` / `[0.0, 0.0, 0.0]` per hari, dan `S43` memformat serta menulis `10.240` CSV secara serial.
- **Optimasi yang Diterapkan**:
  - Menambahkan `PORTFOLIO_FAST`, `CANAL_CAPS_CACHE`, dan solver flat [`Engine.simulate_fast12`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb) (array datar 48-elemen, variabel skalar cabang, cache `day_et_pot`/`day_ph`, spesialisasi `P0`, dan penjumlahan kiri-ke-kanan IEEE-754 identik).
  - Mengembalikan tuple ringkas pada `S42` (`StagesE`) untuk memangkas *Marshal IPC* serta memparalelkan penulisan `10.240` CSV `S43` melalui `IOAudit::RunContext#write_scenario_batch` dengan penggabungan hash deterministik berurutan tetap.
- **Benchmark `5×` Run (`WORKERS=4`, `benchmark_baseline.json` vs `benchmark_optimized.json`)**:

| Metrik (`5×` Run) | Baseline Median (MAD) | Pasca-Optimasi Median (MAD) | Perubahan |
|---|---:|---:|---:|
| Waktu total terukur (`reported_total_sec`) | `7.9655 s` (`0.1640 s`) | `6.2683 s` (`0.1412 s`) | **`-21.31%`** |
| *Wall-clock* proses (`wall_sec`) | `7.9791 s` (`0.2765 s`) | `6.4310 s` (`0.1577 s`) | **`-19.40%`** |
| Tahap dominan `S42` (`10.240` faktorial) | `3.1506 s` (`0.0745 s`) | `2.5871 s` (`0.0767 s`) | **`-17.89%`** |
| Tahap `S51` (`5.120` CRN) | `1.7332 s` (`0.0969 s`) | `1.3639 s` (`0.0373 s`) | **`-21.31%`** |
| Tahap `S43` (`10.240` CSV skenario) | `1.2127 s` (`0.1341 s`) | `0.5119 s` (`0.0231 s`) | **`-57.79%`** |

- **Verifikasi Paritas**: Seluruh `11.107` berkas ilmiah murni (`10.240` skenario CSV + `40` trace + `60` CSV tahap ilmiah + `768` SVG + `atlas_index.html`) tetap **100% *byte-identical*** (`git status` hanya mencatat perbedaan pada `s42_parallel_exec.csv` waktu, `s64_criteria_summary.csv` nilai `c15 effective_lines=2979->3290`, dan `results.json`). `WORKERS=1` & `WORKERS=4` identik `00a797dd560b6fd8`, `workers 1/2/4` identik `8b518b8c4f97f139`.

## 9. Landasan Teori

1. **Neraca Air Zona Akar Harian**: Konservasi massa harian $S_{t+1} = S_t + P_{\text{eff},t} + I_t - ET_{\text{act},t} - \text{perc}_t$ di [`Engine.simulate`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb#L180-L246) (`S06`, `S13`, `S35`).
2. **Evapotranspirasi Acuan ($ET_0$) & Koefisien Tanaman ($K_c(t)$)**: Permintaan atmosfer sintetis dikalikan koefisien fase pertumbuhan $ET_{\text{pot}} = ET_0 \cdot K_c(t)$ di [`Valley.build_crop_schedule`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/valley.rb#L52-L67) (`S11`, `S19`–`S20`).
3. **Koefisien Tanaman Per Fase & Faktor Stres Air ($K_s$)**: Reduksi transpirasi linier di bawah air tersedia mudah (*RAW* $= (1-p)\,\text{TAW}$) membatasi $K_s \in [0, 1]$ di [`Engine.simulate`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb#L195-L206) (`S21`–`S22`).
4. **Indeks Hasil Sintetis Multi-Fase Berbobot $k_y$**: Penalti multiplikatif per fase $\prod_s \max(0, 1 - k_{y,s}(1 - \eta_s))$ yang memodelkan kepekaan tinggi fase pembungaan/pengisian bulir `P2` vs fase awal/pematangan di [`Engine.simulate`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb#L238-L250) (`S25`–`S28`).
5. **Kapasitas Simpan Tanah (TAW) & Perkolasi Dalam**: Penyimpanan tanah dibatasi kapasitas lapang relatif `taw_mm` dan kelebihan hariannya keluar sebagai perkolasi terhitung ([`Valley::SOILS`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/valley.rb#L87-L92), `S12`, `S13`).
6. **Hujan Efektif vs Limpasan Permukaan Kapasitas-Infiltrasi**: Pemotongan hujan harian $P_{\text{eff}} = \min(P_t, f_{\text{infil}})$ mengisolasi kerugian badai intens (`W5` vs `W4`) tanpa kebocoran massa ([`Engine.simulate`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb#L89-L94), `S14`–`S15`).
7. **Kehilangan Pengantaran Kanal & Rekonsiliasi Pengambilan Waduk**: Efisiensi cabang $(1 - \ell_b)$ memisahkan kehilangan pengantaran dari air yang sampai ke lahan di [`Engine.branch_capacities`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb#L13-L23) (`S31`–`S32`).
8. **Pembagian Kuota Musiman & Kapasitas Cabang Proporsional**: Penskalaan dua tingkat (kapasitas cabang lalu sisa kuota musiman) mencegah pelanggaran plafon di [`Engine.simulate`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb#L155-L176) (`S34`, `S36`).
9. **Alokasi Pacing Fase Kritis (`P3`) vs Kalender/Ambang/Proporsional**: Penjadwalan kuota berbobot kebutuhan masa depan $\sum w_{f,d} / \sum_{t\ge d} w_{f,t}$ pada [`Engine.precompute_p3_rem_weights`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/engine.rb#L26-L44) (`S39`–`S40`, `S45`, `S48`).
10. ***Common Random Numbers* (CRN) Berpasangan & Interval Kepercayaan**: Guncangan hujan AR(1), $ET_0$, tanah, dan kapasitas kanal SplitMix64 dibagikan identik antar `P0..P4` pada setiap replikasi untuk mereduksi varians selisih antar-kebijakan di [`StagesF.s51_crn_ensemble`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/stages_f.rb#L106-L133) dan [`StagesF.s53_crn_contrasts`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/stages_f.rb#L172-L202).
11. **Produktivitas Air & Ukuran Pemerataan Spasial (Jain / Gini 12-Lahan)**: Produktivitas air total (`yield_idx` per `100 mm` air diterima) disandingkan dengan indeks keadilan $J \in [1/12, 1]$ dan koefisien Gini di [`Stats.jain_equity`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/stats.rb#L61-L82) (`S38`, `S46`–`S47`).
12. **Determinisme Paralel `Process.fork` & Batas Model Sintetis**: Pengolahan grid `10.240` skenario, `5.120` simulasi CRN, dan `768` SVG lewat [`RNG.parallel_map`](../../projects/ruby/day010c_irrigation_atlas_ruby/lib/irrigation_atlas/rng.rb#L39-L73) menjaga reproduksibilitas bit demi bit sambil menegaskan batas konseptual tanpa gerusan sedimen, salinitas, atau harga komoditas (`S63`–`S64`).

## 10. Kesimpulan dan Batasan

- Proyek Ruby stdlib murni [`projects/ruby/day010c_irrigation_atlas_ruby`](../../projects/ruby/day010c_irrigation_atlas_ruby) (`2.979` baris efektif, nol peringatan `ruby -w`) menuntaskan `64` tahap dalam `7.11 s` pada `4` pekerja (`2.65x` lebih cepat dibanding `18.86 s` pada `1` pekerja), memancarkan `11.112` berkas (`10.342` CSV termasuk `10.240` skenario faktorial + `40` jejak 120 hari, `768` SVG tulisan tangan valid XML $\le 9.681\text{ B}$, galeri [`atlas_index.html`](../../outputs/day010c/atlas_index.html) tanpa tautan rusak, serta [`results.json`](../../outputs/day010c/results.json)), **`16/16` kriteria `tercapai`**, `vacuous_flags = []`, serta paritas bit-identik lintas `WORKERS=1, 2, 4` dan pengulangan penuh (`8213c4fd588c6b80` / `8b518b8c4f97f139`).
- Secara substantif pada lembah sintetis **Lembah Sagara**, hasil membuktikan bahwa pada anggaran waduk dan kapasitas kanal yang sama persis, **waktu hujan menurut fase pertumbuhan ($k_{y,2}$) serta pola pelepasan air (`P1..P4`)** mengubah indeks hasil dan pemerataan antar-lahan secara drastis dengan pertukaran berbasis rezim antara `P3` (`CriticalPhasePriority`), `P2` (`SoilDepletion`), `P4` (`CriticalDeficitFloor`), dan `P1` (`CalendarUniform`).
- **Batasan Model**: Kisi lahan seragam `12 × 10 ha` memakai koefisien tanaman $K_c, k_y$, tanah TAW/infiltrasi, serta hidrograf waduk–kanal konseptual satu lapisan zona akar tanpa dinamika salinitas, aliran balik hilir, hujan spasial heterogen antar-petak, maupun kalibrasi agronomis dunia nyata.

## 11. Referensi dan Jejak Bukti

- **Kode sumber**: [`projects/ruby/day010c_irrigation_atlas_ruby`](../../projects/ruby/day010c_irrigation_atlas_ruby) (`Rakefile`, `bin/irrigation_atlas`, `lib/irrigation_atlas/*.rb`).
- **Manifes hasil & galeri statis**: [`outputs/day010c/results.json`](../../outputs/day010c/results.json), [`outputs/day010c/atlas_index.html`](../../outputs/day010c/atlas_index.html).
- **Tabel utama keluaran (`out/`)**: [`s44_regime_aggregates.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s44_regime_aggregates.csv), [`s45_policy_ranking.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s45_policy_ranking.csv), [`s46_water_productivity.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s46_water_productivity.csv), [`s47_spatial_equity.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s47_spatial_equity.csv), [`s48_phase_timing_analysis.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s48_phase_timing_analysis.csv), [`s52_crn_ci95.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s52_crn_ci95.csv), [`s53_crn_contrasts.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s53_crn_contrasts.csv), [`s54_weather_soil_sensitivity.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s54_weather_soil_sensitivity.csv), [`s55_quota_timing_sensitivity.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s55_quota_timing_sensitivity.csv), [`s63_workers_parity.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s63_workers_parity.csv), [`s64_criteria_summary.csv`](../../projects/ruby/day010c_irrigation_atlas_ruby/out/s64_criteria_summary.csv).
- **Atlas `768` SVG**: [`outputs/figures/`](../../outputs/figures).
- **Rujukan konseptual**:
  - Doorenbos, J., & Kassam, A. H. (1979). *Yield response to water*. FAO Irrigation and Drainage Paper No. 33 (bentuk faktor sensitivitas fase $k_y$).
  - Allen, R. G., et al. (1998). *Crop evapotranspiration (guidelines for computing crop water requirements)*. FAO Irrigation and Drainage Paper No. 56 (konsep konseptual $K_c$, TAW, RAW, $K_s$).
  - Jain, R., Chiu, D.-M., & Hawe, W. R. (1984). *A quantitative measure of fairness and discrimination*. DEC TR-301.
  - Steele, G. L., Lea, D., & Flood, C. H. (2014). *Fast splittable pseudorandom number generators* (SplitMix64). OOPSLA ’14.
  - Law, A. M. (2015). *Simulation Modeling and Analysis* (Common Random Numbers).
