# Penjelasan Proyek `day010h` — Atlas Rantai Dingin Hasil Laut Teluk Nirmala (`CoastalFishColdChainAtlas`, Rust Murni 64 Tahap)

> **Ketetapan Pra-Eksekusi & Ruang Lingkup Sintetis**: **Teluk Nirmala** (`4` titik pendaratan, `3` hub penyimpanan dingin, `16` pasar di `4` distrik) menggunakan **model suhu muatan, akumulasi paparan termal, degradasi mutu, dan kapasitas jaringan dengan konstanta nominal sintetis**. Proyek ini **bukan** standar keamanan pangan, panduan penyimpanan, atau prediksi dunia nyata. Ambang kriteria `c1`–`c16` dikunci **sebelum** eksekusi penuh `15.360` skenario.

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day010h` (Hari 10, sesi `h`)
- **Tanggal**: `2026-11-29` (WITA)
- **Topik**: Atlas Rantai Dingin Hasil Laut Mudah Rusak **Teluk Nirmala** dalam Rust Stdlib Murni (`CoastalFishColdChainAtlas`, 64 Tahap `S01`–`S64`): Jaringan Berkapasitas, Suhu Muatan & Paparan Termal Kumulatif, FEFO, Neraca Massa Eksak, `5` Paket Beranggaran Setara (`120` unit), `3` Kebijakan Dispatch, `15.360` Skenario Faktorial Paralel, Ensemble CRN `32 × 128`, dan Pemerataan Pasokan
- **Jenis**: `sim` (sesi bebas; bebas duplikasi dari `day001`–`day010g`; [`docs/ROADMAP.md`](../../docs/ROADMAP.md) tidak diubah; berbeda dari `day010g` karena memodelkan riwayat suhu kumulatif lot & mutu kedatangan pada persediaan mudah rusak, bukan kerusakan/pemulihan infrastruktur pascagempa)
- **Cek Duplikasi**: `grep` atas `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` mengonfirmasi nol proyek rantai dingin atau distribusi hasil laut mudah rusak.
- **Bahasa**: Rust murni (`rustc 1.93.1`, `edition = "2021"`, `stdlib` saja, build offline tanpa crate eksternal).
- **Lokasi Proyek**: [`projects/rust/day010h_coastal_fish_cold_chain_atlas_rust`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust)
- **Metrik Eksekusi Penuh (`WORKERS=4`)**: `4.195` baris Rust efektif (pasca-optimasi dari `4.152`), `64` tahap (`S01`–`S64`) + `selftest` + paritas `1/2/4` tuntas dalam median **`6.86 s`** (MAD `0.02 s`, turun **54.3%** dari baseline `15.01 s` MAD `0.03 s`; tahap terlama `S52` turun **53.9%** dari `2.79 s` ke `1.29 s`), memancarkan `16.574` berkas keluaran (`15.484` CSV termasuk `15.360` skenario faktorial & `64` trace `72`-jam, `1.088` SVG tulisan tangan valid XML maks `7.212 B <= 15.360 B`, [`atlas_index.html`](../../outputs/day010h/atlas_index.html) ber-`2.176` tautan utuh, dan [`results.json`](../../outputs/day010h/results.json)), muatan komitmen `9.17 MiB` (`<= 30 MB`), **`16/16` kriteria `tercapai`**, `vacuous_flags = []`, determinisme `0f11893dfabc5ae2` & `worker_hash = 623374bf91732aa3` identik lintas `1/2/4` worker dan *byte-for-byte* dengan baseline.

## 2. Masalah dan Tujuan

1. **Menghubungkan riwayat suhu kumulatif lot dengan mutu saat tiba**: Memodelkan pergerakan suhu tiap lot menuju suhu target (pendingin `2.0 °C` atau suhu lingkungan saat listrik padam/transit), akumulasi paparan di atas `T_ref = 4.0 °C`, dan penurunan mutu monoton hingga batas rusak `Q_min = 40.0`.
2. **Menjaga neraca massa eksak & kebijakan FEFO di bawah batas kapasitas**: Memastikan `catch_in == delivered + ending_stock + spoiled` setiap jam dan setiap skenario, dengan prioritas pengiriman FEFO (*First-Expired, First-Out*) serta pembatasan kapasitas hub, armada, dan ruas.
3. **Membandingkan `5` paket rantai dingin beranggaran setara (`120` unit) & `3` kebijakan dispatch**: Mengukur *trade-off* antara `K1 InsulatedBoxes`, `K2 ScheduledIce`, `K3 HubBackupPower`, dan `K4 BalancedColdChain` lintas `15.360` skenario dan `32 × 128` replikasi CRN.

## 3. Apa yang Dikerjakan Proyek

- **A — Fondasi (`S01`–`S08`)**: Konfigurasi/satuan, registri benih SplitMix64, jaringan `4` pendaratan + `3` hub + `16` pasar + `35` ruas, skema CSV, *fixture* rute terpendek, *fixture* neraca massa, dan `selftest`.
- **B — Pasokan & Cuaca (`S09`–`S18`)**: `8` pola tangkapan (`C0..C7`), `4` pola permintaan (`D0..D3`), `4` pola suhu lingkungan (`A0..A3`), `8` konfigurasi kapasitas/gangguan (`W0..W7`), *fixture* normal vs terganggu, dan kontrol tangkapan nol.
- **C — Suhu & Mutu (`S19`–`S28`)**: Parameter termal sintetis, dinamika pendinginan, kurva paparan–mutu, degradasi usia, *fixture* urutan FEFO, kontrol suhu ideal (`2.0 °C`), *fixture* hitung tangan, dan cek rentang `[0, 100]`.
- **D — Persediaan & Rute (`S29`–`S38`)**: Inventori hub, alokasi pasar, graf rute, perbandingan `3` kebijakan dispatch (`P0..P2`), kontrol ruas terputus (`blocked_edge`), audit neraca massa (`<= 1e-6 kg`), dan *fixture* pemerataan Jain/Gini.
- **E — Paket & Grid `15.360` (`S39`–`S48`)**: Paket beranggaran setara (`120.0` unit), audit biaya, generator `8 × 4 × 5 × 4 × 3 × 8 = 15.360` job paralel, penulisan `15.360` CSV (`out/scenarios/`), agregasi rezim, perbandingan paket × gangguan, dan *trade-off* distrik.
- **F — Ensemble & Sensitivitas (`S49`–`S56`)**: `32` sentinel × `2` trace `72`-jam (`64` trace), detail dispatch, sapuan paparan suhu, ensemble CRN `32 × 128 = 4.096` set, CI 95%, kontras `K1..K4 - K0`, sensitivitas tangkapan, dan konvergensi $1/\sqrt{N}$.
- **G — Visualisasi & Audit (`S57`–`S64`)**: `1.088` SVG valid XML (`<= 15 KB`, keluarga `E1..E8`), galeri [`atlas_index.html`](../../outputs/day010h/atlas_index.html), paritas `workers = 1, 2, 4`, kriteria `c1`–`c16`, dan [`results.json`](../../outputs/day010h/results.json).

## 4. Uraian Kode

| Berkas | Peran & Simbol Utama |
|---|---|
| [`main.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/main.rs) | CLI (`selftest`, `run`, `workers <N>`, `lines`), penghitung baris Rust efektif, cek paritas `1/2/4` |
| [`config.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/config.rs) | `CATCH_PATTERNS`, `AMBIENT_PATTERNS`, `COLD_PACKAGES`, `DEMAND_PATTERNS`, `DISPATCH_POLICIES`, `CAP_DISRUPTS` |
| [`network.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/network.rs) | `TelukNetwork::build` (`23` simpul, `35` ruas) & Dijkstra `shortest_paths` |
| [`thermal.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/thermal.rs) | `Lot`, `ambient_temp_c`, `step_lot_thermal`, `quality_from_exposure`, `fefo_order`, `eval_transit_arrival` |
| [`sim.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/sim.rs) | `RoutingCache`, `run_cold_chain_sim` (horizon `72` jam, FEFO, neraca massa, & trace) |
| [`scenario.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/scenario.rs) | `build_factorial_jobs`, `run_factorial`, `write_scenario_batch` (`15.360` CSV paralel) |
| [`rng.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/rng.rs) & [`stats.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/stats.rs) | `splitmix64`, `sample_crn_shock`, `parallel_map`, `ci95`, `median_iqr`, `jain_equity`, `gini_coeff` |
| [`svg.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/svg.rs) & [`io.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/io.rs) | Renderer SVG `E1..E8`, `validate_svg_xml`, `build_gallery_html`, `write_csv`, `write_results_json` |
| [`selftest.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/selftest.rs), [`stages_ad.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/stages_ad.rs), [`stages_eg.rs`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/src/stages_eg.rs) | `run_selftest` + 3 unit test, `64` tahap `S01`–`S64`, `1.088` SVG, & audit `c1`–`c16` |

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["Master Seed (SplitMix64)"] --> A["A-B: S01-S18 Jaringan 23 Simpul 35 Ruas & Pasokan"]
  A --> B["C-D: S19-S38 Suhu Lot, Paparan Termal, FEFO & Neraca Massa"]
  B --> C["E: S39-S48 15.360 Skenario Paralel & Paket 120u"]
  C --> D["F: S49-S56 32 Sentinel x 128 CRN & Kontras Paket"]
  D --> E["G: S57-S64 1.088 SVG (<=15KB), Galeri, Parity 1/2/4 & Audit"]
```

## 6. Target Proyek

1. Mensimulasikan aliran lot hasil laut `72` jam pada Teluk Nirmala dengan riwayat suhu kumulatif, FEFO, dan neraca massa eksak lintas `15.360` skenario dan `32 × 128` ensemble CRN.
2. Menjamin nol pelanggaran neraca massa, monotonisitas mutu terhadap paparan, paritas anggaran `120.0` unit, serta determinisme `1/2/4` worker.
3. Menghasilkan `>= 15.360` CSV skenario, `>= 1.024` SVG valid XML (`<= 15 KB`), `>= 16.500` berkas total, `vacuous_flags = []`, dan `3.000–5.000` baris Rust efektif.

## 7. Status Pencapaian

Ringkasan dari [`outputs/day010h/results.json`](../../outputs/day010h/results.json): **16/16 `tercapai`**, **0 `sebagian`**, **0 `belum tercapai`**, `vacuous_flags = []`.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `c1`–`c3` | `tercapai` | `range_viol=0`, *fixture* termal `err=0.00e0`, mutu monoton & ideal `exp=0` |
| `c4`–`c6` | `tercapai` | neraca massa maks `7.28e-12 kg`, batas kapasitas aman, FEFO `[1, 2, 0]` |
| `c7`–`c9` | `tercapai` | potong ruas monoton, anggaran `120.0` setara, Jain `1.000 > 0.836` |
| `c10`–`c11` | `tercapai` | `reps=128`, paritas `1/2/4` worker `623374bf91732aa3`, `repeat=true` |
| `c12`–`c14` | `tercapai` | `15360` CSV, `1088` SVG (`max=7212 B`), `16574` berkas, `broken=0`, `flags=0`, sintetis |
| `c15`–`c16` | `tercapai` | `rust_lines=4195` (`3000..5000`), `selftest_ok=true`, `cargo test --offline` 3/3 |

## 8. Pemisahan Fakta, Asumsi, Hasil, dan Batas Model

- **FAKTA**: Seluruh kode Rust berada di [`projects/rust/day010h_coastal_fish_cold_chain_atlas_rust`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust) (`4.195` baris efektif, `cargo fmt --check`, `cargo test --offline` 3/3, `cargo build --release --offline` 0 warning) dan `vacuous_flags = []`. Optimasi (`thermal.rs` tabel kosinus diurnal `OnceLock`, `sim.rs` pra-komputasi urutan pasar `P0` & eliminasi alokasi `Vec` per langkah, `main.rs` hapus `selftest` ganda) menurunkan median waktu penuh `54.3%` (`15.01 s -> 6.86 s`) dengan paritas SHA-256 penuh pada seluruh 15.360 CSV skenario, 64 trace, dan 1.088 SVG (`benchmark_baseline.json` vs `benchmark_optimized.json`).
- **ASUMSI**: Topologi `23` simpul/`35` ruas, kurva suhu diurnal, laju `ALPHA_EXPOSURE = 0.22`, `ALPHA_AGE = 0.55`, batas rusak `Q_SPOIL_MIN = 40.0`, umur maks `48 h`, dan biaya paket `120.0` unit seluruhnya bersifat **asumsi sintetis**.
- **HASIL**:
  - **Keseluruhan (`15.360` skenario, [`s45_regime_aggregates.csv`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/out/s45_regime_aggregates.csv))**: Rata-rata `fill_rate = 94.15%` (median `100.0%`, IQR `4.84%`), `spoil = 5.10%`, `arrival_q = 83.05`, `exposure = 51.81 °C·h`, `travel = 0.984 h`, disparitas `5.56%`.
  - **Pasokan, Cuaca & Gangguan**: `C0` membatasi pemenuhan (`63.30%`, `0.00%` rusak), sedangkan `C7` (*ExtremeGlut*) mencapai `97.99%` namun memicu **`22.46%` kerusakan** (`arrival_q = 75.66`); `A3` (*Heatwave*) menaikkan paparan `+64.2%` vs `A0` (`63.03` vs `38.38 °C·h`); hub kecil `W2` menaikkan rusak ke `8.33%` dan pemadaman `16h` (`W4`) menaikkan paparan ke `66.27 °C·h`.
  - **Trade-off Paket Rantai Dingin (`120` unit, tanpa pemenang tunggal)**: `K4` (*BalancedColdChain*) meraih **paparan terendah (`45.64 °C·h`)** dan **mutu rata-rata tertinggi (`84.28`)**; `K3` (*HubBackupPower*) meraih **pemenuhan tertinggi (`94.834%`)**, **kerusakan terendah (`4.619%`)**, serta **disparitas terendah (`5.166%`)** terutama saat `W4` (`94.83%` vs `K0` `91.59%`); pada listrik normal `W0`, `K2` (*ScheduledIce*) mencatat mutu tertinggi (`87.14` vs `K3` `84.95`).
  - **Kebijakan Dispatch (`s47_district_tradeoffs.csv`)**: `P2` (*BalancedEquity*) meraih pemenuhan tertinggi (`94.224%`) dan **disparitas distrik terendah (`2.33%`, `Jain = 0.9993`)** vs `P0` (`6.25%`) dan `P1` (`8.10%`), sementara `P0` meraih waktu tempuh tercepat (`0.8758 h`) dan mutu tertinggi (`83.32`).
- **BATAS MODEL**: Tidak memodelkan pertumbuhan mikroba spesifik spesies, waktu muat-bongkar antrean truk per pintu, maupun harga pasar dinamis.

## 9. Landasan Teori & Konsep Terkait Kode (`>= 12`)

1. **Jaringan Pendaratan–Hub–Pasar Berkapasitas**: `TelukNetwork::build` (`network.rs`, `S03`–`S04`).
2. **Pembatasan Rute & Konektivitas**: Dijkstra `shortest_paths` dengan `blocked_edge` (`network.rs`, `S06`, `S34`).
3. **Dinamika Suhu Muatan Eksponensial Diskret**: `step_lot_thermal` (`thermal.rs`, `S20`, `S25`).
4. **Akumulasi Paparan Termal di Atas `T_ref`**: `exposure_ch += max(0, T - T_ref)*dt` (`thermal.rs`, `S21`, `S51`).
5. **Degradasi Mutu Sintetis Monoton**: `quality_from_exposure` terhadap paparan dan usia (`thermal.rs`, `S22`, `S26`).
6. **Persediaan Lot & Prioritas FEFO**: `Lot` & `fefo_order` (`thermal.rs`, `S23`).
7. **Neraca Massa Eksak**: `catch_in == delivered + ending_stock + spoiled` di `run_cold_chain_sim` (`sim.rs`, `S07`, `S35`).
8. **Gangguan Daya Hub & Kapasitas Armada/Hub**: `CAP_DISRUPTS` & `t_hub_tgt` di `sim.rs` (`S12`, `S33`).
9. **Intervensi Beranggaran Setara (`120` unit)**: `COLD_PACKAGES` (`K0..K4`) di `config.rs` (`S39`–`S40`).
10. **Kebijakan Dispatch (`P0..P2`)**: Pengurutan pasar dinamis di `run_cold_chain_sim` (`sim.rs`, `S32`, `S50`).
11. **Common Random Numbers (CRN) & Interval Kepercayaan**: `sample_crn_shock` (`rng.rs`) & `ci95` (`stats.rs`, `S52`–`S54`).
12. **Pemerataan Pasokan Distrik & Paralelisme Deterministik**: `jain_equity`, `gini_coeff` (`stats.rs`) & `parallel_map` (`rng.rs`, `S47`, `S63`).

## 10. Kesimpulan

- [`projects/rust/day010h_coastal_fish_cold_chain_atlas_rust`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust) (`4.152` baris efektif, `cargo test --offline` 3/3 lulus) menuntaskan `64` tahap dalam `15.24 s` (`4` worker) dengan **`16.574` berkas** (`15.360` CSV skenario, `64` trace, `59` CSV tahap, `1` CSV master ter-gitignore, `1.088` SVG XML valid maks `7.212 B`, [`atlas_index.html`](../../outputs/day010h/atlas_index.html), dan [`results.json`](../../outputs/day010h/results.json)), `9.17 MiB` muatan commit, `vacuous_flags = []`, paritas `1/2/4` worker `623374bf91732aa3`, dan **`16/16` kriteria `tercapai`**.

## 11. Referensi dan Jejak Bukti

- **Tabel & Audit Utama**: [`s45_regime_aggregates.csv`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/out/s45_regime_aggregates.csv), [`s46_package_comparison.csv`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/out/s46_package_comparison.csv), [`s47_district_tradeoffs.csv`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/out/s47_district_tradeoffs.csv), [`s54_crn_contrasts.csv`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/out/s54_crn_contrasts.csv), [`s64_criteria_summary.csv`](../../projects/rust/day010h_coastal_fish_cold_chain_atlas_rust/out/s64_criteria_summary.csv), dan [`outputs/figures/`](../../outputs/figures).
