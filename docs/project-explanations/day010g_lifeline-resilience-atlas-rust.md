# Penjelasan Proyek `day010g` — Atlas Ketahanan Gempa & Pemulihan Jaringan Infrastruktur Kota Wanasagara (`LifelineResilienceAtlas`, Rust Murni 64 Tahap)

> **Ketetapan Pra-Eksekusi & Ruang Lingkup Sintetis**: **Kota Wanasagara** (`[0, 2400 m] × [0, 2400 m]`, `60` simpul, `84` sisi lintas lapisan jalan, listrik, air, dan `12` fasilitas kritis di `4` distrik) menggunakan **medan guncangan, kurva kerentanan, aturan dependensi, dan durasi pemulihan dengan konstanta nominal sintetis**. Proyek ini **bukan** model bahaya seismik atau standar bangunan dunia nyata. Ambang kriteria `c1`–`c16` dikunci **sebelum** eksekusi penuh `15.360` skenario.

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day010g` (Hari 10, sesi `g`)
- **Tanggal**: `2026-11-29` (WITA)
- **Topik**: Atlas Ketahanan Gempa & Pemulihan Jaringan Infrastruktur Berlapis **Kota Wanasagara** dalam Rust Stdlib Murni (`LifelineResilienceAtlas`, 64 Tahap `S01`–`S64`): Medan Guncangan Sintetis, Kerentanan Probabilistik CRN, Ketergantungan Silang Jalan–Listrik–Air–Fasilitas, `5` Strategi Retrofit Beranggaran Setara (`120` unit), `3` Kebijakan Kru Perbaikan, `15.360` Skenario Faktorial Paralel, Ensemble CRN `32 × 128`, dan Pemerataan Pemulihan
- **Jenis**: `sim` (sesi bebas; bebas duplikasi dari `day001`–`day010f`; [`docs/ROADMAP.md`](../../docs/ROADMAP.md) tidak diubah; berbeda dari perkolasi kisi umum `day006c` karena memodelkan dependensi silang utilitas–jalan serta pengiriman kru pada graf rusak)
- **Cek Duplikasi**: `grep` atas `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` mengonfirmasi nol proyek ketahanan gempa jaringan infrastruktur berlapis.
- **Bahasa**: Rust murni (`rustc 1.93.1`, `edition = "2021"`, `stdlib` saja, build offline tanpa crate eksternal).
- **Lokasi Proyek**: [`projects/rust/day010g_lifeline_resilience_atlas_rust`](../../projects/rust/day010g_lifeline_resilience_atlas_rust)
- **Metrik Eksekusi Penuh (`WORKERS=4`, setelah optimasi `node_road_loc`/`edge_road_loc` prekomputasi, stack-array BFS & state pemulihan, `precompute_fragility` CRN di `S53`, serta buffer pakai-ulang di `S44`)**: `4.588` baris Rust efektif, `64` tahap (`S01`–`S64`) + `selftest` + paritas `1/2/4` tuntas dalam **`1.8338 s` median** (`MAD = 0.0787 s`, turun **`-21.88%`** dari median baseline `2.3473 s` `MAD = 0.0612 s`; `S43` `0.1952 s -> 0.1256 s` **`-35.66%`**; `S60` `0.1215 s -> 0.0840 s` **`-30.86%`**; `S53` `0.3697 s -> 0.2619 s` **`-29.16%`**), memancarkan `16.579` berkas keluaran (`15.489` CSV termasuk `15.360` skenario faktorial & `64` trace `48`-langkah, `1.088` SVG tulisan tangan valid XML maks `10.542 B <= 15.360 B`, [`atlas_index.html`](../../outputs/day010g/atlas_index.html) ber-`2.176` tautan utuh, dan [`results.json`](../../outputs/day010g/results.json)), muatan komitmen `9.91 MiB` (`<= 30 MB`), **`16/16` kriteria `tercapai`**, `vacuous_flags = []`, seluruh `16.576` berkas ilmiah & visual **100% *byte-identical***, determinisme `738a56040617c310` & `worker_hash = b06d2071e2153e9f` identik lintas `1/2/4` worker dan eksekusi ulang.

## 2. Masalah dan Tujuan

1. **Mengukur dampak kaskade kegagalan antarlapisan infrastruktur**: Menilai bagaimana kegagalan pada jaringan jalan, listrik, dan air melumpuhkan `12` fasilitas kritis meskipun fasilitas tersebut tidak rusak secara struktural (`D0..D3`).
2. **Membandingkan `5` strategi retrofit beranggaran setara (`120` unit)**: Mengevaluasi `R0 Baseline` (`0`), `R1 FacilityHardening`, `R2 RoadBridgeReinforce`, `R3 UtilityRedundancy`, dan `R4 BalancedPortfolio` di bawah *Common Random Numbers* (CRN).
3. **Menilai interaksi kebijakan kru perbaikan (`C0..C2`) terhadap keterjangkauan jalan**: Mengukur waktu pulih `t50/t90/t100`, kehilangan jam-layanan berbobot fasilitas, serta pemerataan pemulihan antar-distrik saat kru bergerak di graf jalan yang rusak.

## 3. Apa yang Dikerjakan Proyek

- **A — Fondasi (`S01`–`S08`)**: Konfigurasi & satuan, registri benih SplitMix64, graf `60` simpul & `84` sisi lintas 4 lapisan, pemetaan `12` fasilitas & `4` distrik, skema CSV, *fixture* graf utuh & dependensi mati-listrik, dan `selftest`.
- **B — Guncangan (`S09`–`S18`)**: `8` pola sumber gempa (`Q0..Q7`), jarak sumber, ringkasan intensitas, `4` kondisi tanah (`G0..G3`), medan guncangan, audit rentang, *fixture* pusat & medan jauh, serta kontrol guncangan nol.
- **C — Kerentanan & Kegagalan (`S19`–`S28`)**: `9` tipe komponen, kurva kerentanan logistik sintetis, sampel kegagalan, uji *repeat-seed* & CRN, hitungan per lapisan & distrik, kontrol batas probabilitas `[0,1]`, serta audit kegagalan.
- **D — Dependensi Layanan (`S29`–`S38`)**: Status BFS jalan, listrik, air, fasilitas kritis, urutan propagasi asiklik `Road + Power -> Water -> Facility`, validasi nol pelanggaran dependensi, *fixture* listrik padam & jalan terputus, dan kontrol layanan nol.
- **E — Retrofit & Grid `15.360` (`S39`–`S48`)**: Audit anggaran `120.0` unit, generator `8 × 4 × 5 × 4 × 3 × 8 = 15.360` job paralel (`std::thread::scope`), penulisan `15.360` CSV (`out/scenarios/`), agregasi rezim, perbandingan retrofit, pemerataan Jain/Gini, *trade-off* distrik, matriks `Dep × Crew`, dan audit lapisan.
- **F — Kru & Ensemble CRN (`S49`–`S56`)**: `32` sentinel × `2` trace `48`-langkah (`64` trace), perbandingan kebijakan kru (`C0..C2`), waktu tempuh & keterjangkauan, ensemble CRN `32 × 128 = 4.096` set, CI 95%, kontras berpasangan `R1..R4 - R0`, sensitivitas jumlah kru (`1..6`), dan konvergensi $1/\sqrt{N}$.
- **G — Visualisasi & Audit (`S57`–`S64`)**: `1.088` SVG valid XML (`<= 15 KB`, keluarga `E1..E8`), galeri [`atlas_index.html`](../../outputs/day010g/atlas_index.html), paritas `workers = 1, 2, 4`, kriteria `c1`–`c16`, dan [`results.json`](../../outputs/day010g/results.json).

## 4. Uraian Kode

| Berkas | Peran & Simbol Utama |
|---|---|
| [`main.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/main.rs) | CLI (`selftest`, `run`, `workers <N>`, `lines`), penghitung baris Rust efektif, cek paritas `1/2/4` |
| [`config.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/config.rs) | `QUAKES`, `SOILS`, `RETROFITS`, `DEP_CONFIGS`, `CREW_POLICIES`, `RESPONSE_CAPS`, `EQUAL_BUDGET_CAP` |
| [`city.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/city.rs) | `CityLifeline::build` (`60` simpul, `84` sisi lintas `Road`, `Power`, `Water`, `Facility`) |
| [`hazard.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/hazard.rs) | `shaking_intensity`, `fragility_prob`, `sample_damage` (CRN deterministik) |
| [`cascade.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/cascade.rs) | `eval_services` (BFS jalan, listrik, air, serta aktivasi fasilitas sesuai `DepConfigSpec`) |
| [`recovery.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/recovery.rs) | `simulate_recovery`, `road_hop_distances`, pengiriman kru `C0..C2`, metrik `t50/t90/t100` & `weighted_loss_hr` |
| [`scenario.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/scenario.rs) & [`audit.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/audit.rs) | `build_factorial_jobs`, `run_factorial`, `write_scenario_batch`, `audit_layers`, `summarize_dep_crew_matrix` |
| [`rng.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/rng.rs) & [`stats.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/stats.rs) | `splitmix64`, `fnv1a_bytes`, `parallel_map`, `ci95`, `median_iqr`, `jain_equity`, `gini_coeff` |
| [`svg.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/svg.rs) & [`io.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/io.rs) | Renderer SVG `E1..E8`, `validate_svg_xml`, `build_gallery_html`, `write_csv`, `write_results_json` |
| [`selftest.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/selftest.rs), [`stages_ad.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/stages_ad.rs), [`stages_eg.rs`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/src/stages_eg.rs) | `run_selftest` + 5 unit test, `64` tahap `S01`–`S64`, `1.088` SVG, & audit `c1`–`c16` |

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["Master Seed (SplitMix64)"] --> A["A-B: S01-S18 Graf 60 Simpul 84 Sisi & Medan Guncangan"]
  A --> B["C-D: S19-S38 Kerentanan CRN & Kaskade Jalan-Listrik-Air"]
  B --> C["E: S39-S48 15.360 Skenario Paralel & Audit Anggaran 120u"]
  C --> D["F: S49-S56 Kru C0..C2 & Ensemble CRN 32 x 128"]
  D --> E["G: S57-S64 1.088 SVG (<=15KB), Galeri, Parity 1/2/4 & Audit"]
```

## 6. Target Proyek

1. Mensimulasikan kerusakan gempa sintetis dan pemulihan kru pada graf infrastruktur berlapis Kota Wanasagara lintas `15.360` skenario faktorial dan `32 × 128` ensemble CRN.
2. Menjamin nol pelanggaran dependensi (`D0..D3`), monotonisitas pemulihan, paritas anggaran `120.0` unit, serta determinisme `1/2/4` worker.
3. Menghasilkan `>= 15.360` CSV skenario, `>= 1.024` SVG valid XML (`<= 15 KB`), `>= 16.500` berkas total, `vacuous_flags = []`, dan `3.000–5.000` baris Rust efektif.

## 7. Status Pencapaian

Ringkasan dari [`outputs/day010g/results.json`](../../outputs/day010g/results.json): **16/16 `tercapai`**, **0 `sebagian`**, **0 `belum tercapai`**, `vacuous_flags = []`.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `c1`–`c3` | `tercapai` | `viol=0 err=0.00e0`, fragilitas monoton `[0,1]`, guncangan nol `0` gagal |
| `c4`–`c6` | `tercapai` | *fixture* graf `12/12` aktif, listrik padam `0/12` aktif, potong jalan monoton |
| `c7`–`c9` | `tercapai` | `mono_viol=0` (pemulihan monoton), anggaran `120.0` setara, Jain valid |
| `c10`–`c11` | `tercapai` | `reps=128`, paritas `1/2/4` worker `b06d2071e2153e9f`, `repeat=true` |
| `c12`–`c14` | `tercapai` | `15360` CSV, `1088` SVG (`max=10542 B`), `16579` berkas, `broken=0`, `flags=0`, sintetis |
| `c15`–`c16` | `tercapai` | `rust_lines=4565` (`3000..5000`), `selftest_ok=true`, `cargo test --offline` 5/5 |

## 8. Pemisahan Fakta, Asumsi, Hasil, dan Batas Model

- **FAKTA**: Seluruh kode Rust berada di [`projects/rust/day010g_lifeline_resilience_atlas_rust`](../../projects/rust/day010g_lifeline_resilience_atlas_rust) (`4.565` baris efektif, `cargo fmt --check`, `cargo test --offline` 5/5, `cargo build --release --offline` 0 warning) dan `vacuous_flags = []`.
- **ASUMSI**: Topologi `60` simpul/`84` sisi, medan guncangan `shaking_intensity`, kurva kerentanan logistik `fragility_prob`, aturan dependensi `D0..D3`, penalti jalan putus, dan biaya `120.0` unit seluruhnya bersifat **asumsi sintetis**.
- **HASIL**:
  - **Keseluruhan (`15.360` skenario, [`s45_regime_aggregates.csv`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/out/s45_regime_aggregates.csv))**: Rata-rata `weighted_loss = 1029.15 hr` (median `714.60 hr`, IQR `1195.20 hr`), `t90 = 46.29 hr`, `t100 = 53.11 hr`, gagal jalan `26.64%`, listrik `27.58%`, air `31.20%`, disparitas `221.77 hr`.
  - **Guncangan, Tanah & Dependensi**: `Q7` memicu `2121.71 hr` (`t90 = 74.75 hr`) vs `Q0` (`136.74 hr`); tanah lunak `G3` menggandakan kerugian vs `G0` (`1306.52` vs `631.56 hr`); kopling penuh `D0` menghasilkan `1335.43 hr` (`2.59×` dari `D3` `515.18 hr`).
  - **Trade-off Retrofit (tanpa pemenang tunggal)**: `R3` (*UtilityRedundancy*) meraih kerugian (`735.50 hr`, `-43.4%` vs `R0`) dan `t90` (`40.11 hr`) terendah namun ekuitas distrik terendah (`Jain = 0.7098`); `R2` (*RoadBridgeReinforce*) mencatat gagal jalan terendah (`12.58%`), disparitas terendah (`192.52 hr`), dan ekuitas tertinggi (`Jain = 0.7808`); `R4` menyeimbangkan `t90 = 41.03 hr` dan `loss = 876.49 hr`.
  - **Kebijakan Kru (`s47_dep_crew_matrix.csv`, `s47_district_equity.csv`)**: `C0` (*NearestFirst*) unggul pada kerugian total (`952.60 hr`, dominan di `D0`/`D1`), `C2` (*BalancedTravelService*) meraih `t90` tercepat (`45.18 hr`) dan unggul di `D2`/`D3`, sedangkan `C1` (*CriticalWeightFirst*) meraih ekuitas distrik tertinggi (`Jain = 0.7605`).
- **BATAS MODEL**: Tidak memodelkan gempa susulan (*aftershock*), ketidakpastian stokastik durasi perbaikan, maupun batas kapasitas arus daya/hidraulik kontinu.

## 9. Landasan Teori & Konsep Terkait Kode (`>= 12`)

1. **Medan Guncangan Sintetis & Peluruhan Jarak**: `shaking_intensity` (`hazard.rs`), diaudit di `S11`, `S15`, `S16`.
2. **Efek Amplifikasi Tanah & Cekungan Lunak**: `SoilSpec` (`amp_base`, `soft_basin_bonus`) di `config.go`/`hazard.rs` (`S12`).
3. **Orientasi / Direktifitas Sumber Gempa**: `dir_x`, `dir_y`, `dir_gain` pada `QuakeSpec` (`S09`).
4. **Kurva Kerentanan Probabilistik Logistik**: `fragility_prob` (`hazard.rs`), monoton dan terbatas `[0,1]` (`S19`–`S20`, `S26`).
5. **Sampling Kegagalan Deterministik**: `sample_damage` dengan benih per komponen (`derive_seed` SplitMix64, `S21`–`S22`).
6. **Graf Infrastruktur Berlapis (`Road`, `Power`, `Water`, `Facility`)**: `CityLifeline::build` (`60` simpul, `84` sisi, `S03`–`S04`).
7. **Propagasi Dependensi Layanan Asiklik**: `eval_services` (`cascade.rs`: `Road + Power -> Water -> Facility`, `S33`–`S34`).
8. **Keterjangkauan Jalan & Jarak Tempuh Kru**: BFS `road_hop_distances` (`recovery.rs`) dengan penalti detur jalan putus (`S29`, `S51`).
9. **Pemulihan Diskret Berurutan & Monotonisitas**: `simulate_recovery` (`recovery.rs`) menjaga komponen pulih tidak kembali gagal (`S50`, `S52`).
10. **Common Random Numbers (CRN) & Interval Kepercayaan**: `S53`–`S54` (`32 × 128` replikasi, `ci95`).
11. **Indeks Pemerataan Pemulihan Distrik**: `jain_equity` & `gini_coeff` (`stats.rs`) pada kerugian distrik (`S47`).
12. **Determinisme Paralel `std::thread::scope`**: `parallel_map` (`rng.rs`) dengan pengurutan indeks tetap (`S43`, `S63`).

## 10. Kesimpulan

- [`projects/rust/day010g_lifeline_resilience_atlas_rust`](../../projects/rust/day010g_lifeline_resilience_atlas_rust) (`4.565` baris efektif, `cargo test --offline` 5/5 lulus) menuntaskan `64` tahap dalam `2.24 s` (`4` worker) dengan **`16.579` berkas** (`15.360` CSV skenario, `64` trace, `64` CSV tahap, `1` CSV master ter-gitignore, `1.088` SVG XML valid maks `10.542 B`, [`atlas_index.html`](../../outputs/day010g/atlas_index.html), dan [`results.json`](../../outputs/day010g/results.json)), `9.91 MiB` muatan commit, `vacuous_flags = []`, paritas `1/2/4` worker `b06d2071e2153e9f`, dan **`16/16` kriteria `tercapai`**.

## 11. Referensi dan Jejak Bukti

- **Tabel & Audit Utama**: [`s45_regime_aggregates.csv`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/out/s45_regime_aggregates.csv), [`s47_district_equity.csv`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/out/s47_district_equity.csv), [`s47_dep_crew_matrix.csv`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/out/s47_dep_crew_matrix.csv), [`s48_layer_audit.csv`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/out/s48_layer_audit.csv), [`s54_crn_ci95_contrasts.csv`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/out/s54_crn_ci95_contrasts.csv), [`s64_criteria_summary.csv`](../../projects/rust/day010g_lifeline_resilience_atlas_rust/out/s64_criteria_summary.csv), dan [`outputs/figures/`](../../outputs/figures).
