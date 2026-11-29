# Penjelasan Proyek `day010d` — Ketahanan Termal Kampus Sekolah Kampus Arunika (`SchoolHeatAtlas`, Rust Murni 64 Tahap)

> **Ketetapan Pra-Eksekusi & Ruang Lingkup Sintetis**: **Kampus Arunika** (`12` ruang pada `3` bangunan selama `7` hari dengan langkah `15` menit = `672` langkah) seluruhnya menggunakan profil cuaca, kapasitas termal, selubung bangunan, jadwal okupansi, kapasitas pendinginan, serta ambang analisis (`T_thresh = 28.0 °C`) **sintetis konseptual**. Model ini **bukan** diagnosis medis, **bukan** standar bangunan/keselamatan universal, dan tidak mengklaim data cuaca maupun gedung dunia nyata mana pun. Bagian `1`–`6` dan ambang kriteria `c1`–`c16` dikunci **sebelum** eksekusi skala penuh `10.240` skenario; segala hasil dicatat jujur tanpa menyetel ambang sesudah melihat keluaran.

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day010d` (Hari 10, sesi `d`)
- **Tanggal**: `2026-11-29` (WITA)
- **Topik**: Atlas Ketahanan Termal Kampus Sekolah **Kampus Arunika** dalam Rust Stdlib Murni (`SchoolHeatAtlas`, Edition 2021, `64` Tahap `S01`–`S64`): Neraca Energi 12 Zona Terkopel, 4 Paket Retrofit Beranggaran Setara, 5 Kebijakan HVAC & Ruang Perlindungan (*Shelter Relief*), 4 Profil Gangguan Listrik, `10.240` Skenario Faktorial Paralel `std::thread`, Ensemble CRN `32 × 64`, serta Pemerataan Paparan Berbobot Okupansi
- **Jenis**: `sim` (sesi bebas; bebas duplikasi dengan proyek `day001`–`day010c` dan tidak mengubah/mencentang `docs/ROADMAP.md`)
- **Cek Duplikasi**: Pencarian `grep` atas `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` mengonfirmasi nol proyek simulasi termal gedung sekolah, HVAC berbatas daya, maupun ketahanan kampus terhadap gelombang panas (`day008g` hanya memakai kata sekolah sebagai lapisan kontak ABM epidemi dan `day010c` hanya menyebut *HeatwaveCritDry* sebagai label cuaca irigasi).
- **Bahasa**: Rust `edition = "2021"` (`rustc 1.93.1`), `std` library saja tanpa dependensi eksternal maupun akses jaringan build (`cargo build --release --offline`).
- **Lokasi Proyek**: [`projects/rust/day010d_school_heat_atlas_rust`](../../projects/rust/day010d_school_heat_atlas_rust)
- **Metrik Eksekusi Penuh (`WORKERS=4`)**: `3.235` baris Rust efektif di `src/`, `64` tahap (`S01`–`S64`) + `selftest` + uji paritas `1/2/4` tuntas dengan median `1.5198 s` (`MAD = 0.0243 s`, `5×` benchmark `WORKERS=4` pasca-optimasi vs baseline `1.8900 s`, **`-19.59%`**; `WORKERS=1` `2.42 s`; catatan ruang lingkup: `results.json` awal `4.1210 s` berasal dari run penutup `WORKERS=1` pra-optimasi), memancarkan `11.103` berkas keluaran (`10.333` CSV termasuk `10.240` skenario faktorial, `32` jejak 672-langkah, & audit mitigasi terpisah `s65`, `768` SVG tulisan tangan valid XML maks `11.635 B`, [`atlas_index.html`](../../outputs/day010d/atlas_index.html) ber-`1.536` tautan utuh, dan [`results.json`](../../outputs/day010d/results.json)), muatan komitmen `<= 10 MiB` (`<= 30 MB`), **`15/16` kriteria `tercapai`**, **`1` `belum tercapai` jujur (`c11`)**, `vacuous_flags = []`, determinisme `2d8ed0d50f6cf2e3` & `worker_hash = 0c20ad6ef4640673` identik lintas `1/2/4` pekerja dan eksekusi ulang.

## 2. Masalah dan Tujuan

1. **Mengukur *trade-off* antara retrofit termal beranggaran sama, jadwal HVAC, dan strategi ruang perlindungan (*shelter relief*) saat listrik dibatasi**: Pada gelombang panas disertai pemadaman listrik siang/malam (`P1`, `P2`) atau pembatasan daya berkala `50%` (`P3`), pendinginan merata (`H1`/`H2`) dapat kehabisan daya untuk semua 12 ruang sekaligus; membandingkannya terhadap `H3` (*ExposurePriority*) dan `H4` (*ShelterRelief* ke ruang teduh `Z00, Z04, Z08`) memetakan rezim di mana konsolidasi ruang perlindungan mengungguli pendinginan tersebar.
2. **Memisahkan efek durasi gelombang panas vs malam panas (*hot night*) serta retrofit selubung (`R1..R3`)**: Tiga paket retrofit berbiaya sintetis sama `100.0` (`R1` insulasi $UA$, `R2` peneduh matahari + atap sejuk, `R3` kombinasi massa termal + peneduh) diuji lintas 4 tipe bangunan (`B0..B3`) agar efeknya terhadap jam-paparan, derajat-jam okupansi (`occ_dh_over`), dan konsumsi listrik (`elec_kwh`) terukur bersih.
3. **Menjaga konservasi energi ganda & determinisme paralel**: Menjamin residu neraca energi $\le 10^{-9}$, peniadaan eksak pertukaran panas antar-zona ($\sum_i Q_{\text{couple},i} = 0$), daya listrik HVAC tepat `0` saat listrik padam, serta hash FNV-1a identik lintas `workers = 1, 2, 4` (`std::thread::scope`) dan pengulangan penuh.

## 3. Apa yang Dikerjakan Proyek

- **A — Fondasi (`S01`–`S08`)**: Konfigurasi satuan ($\Delta t = 900\text{ s}$, `672` langkah), aliran benih SplitMix64 (`MASTER_SEED = 2026112904`), peta `12` ruang pada `3` bangunan (`B0 NorthWing`, `B1 CentralLab`, `B2 SouthHall`), parameter sintetis, skema keluaran, *fixture* peluruhan satu zona vs solusi analitik + 12 zona terkopel, audit stabilitas langkah Courant $(UA_i + \sum_j G_{ij})\Delta t / C_i < 1$, dan `selftest`.
- **B — Cuaca & Zona (`S09`–`S18`)**: `8` profil cuaca 7 hari (`W0` kontrol tanpa gelombang panas hingga `W7` kubah panas ekstrem 7 hari dengan malam dingin vs malam panas), pola harian, sensitivitas suhu awal, kemonotonan kapasitas termal $C_i$ (`S12`), transmisi selubung $UA$, audit peniadaan kopel antar-zona (`S14`), kemonotonan gain matahari (`S15`), gain penghuni, kontrol nol gain & suhu seragam (`S17`), serta audit rentang (`S18`).
- **C — Retrofit & Paparan (`S19`–`S28`)**: `4` paket retrofit (`R0` kontrol biaya `0`, `R1..R3` biaya sintetis setara `100.0`), paritas biaya, suhu zona, jam di atas ambang `28.0 °C`, derajat-jam, paparan berbobot okupansi, *fixture* Jain/Gini seragam & timpang (`S25`), *fixture* isolasi vs terkopel (`S26`), serta sensitivitas retrofit per tipe bangunan (`S27`–`S28`).
- **D — HVAC & Gangguan Listrik (`S29`–`S38`)**: `5` kebijakan kontrol `H0..H4`, kapasitas pendinginan, pemakaian listrik (`COP`), jadwal, `4` profil gangguan listrik `P0..P3`, pembatasan daya, verifikasi daya HVAC `= 0` saat padam (`S35`), audit energi (`S36`), waktu pemulihan, dan ringkasan reliabilitas (`S37`–`S38`).
- **E — Grid Faktorial `10.240` Skenario (`S39`–`S48`)**: Generator job `8 × 4 × 4 × 5 × 4 × 4 = 10.240`, eksekusi paralel `std::thread`, penulisan paralel `10.240` CSV `out/scenarios/sc_00001.csv..sc_10240.csv`, agregat per rezim, perbandingan kebijakan lintas kondisi listrik, analisis retrofit, ketimpangan antar-bangunan, peta panas, dan indeks keluaran.
- **F — Ensemble CRN (`S49`–`S56`)**: `32` skenario sentinel + `32` jejak `672` langkah `out/traces/trace_01.csv..trace_32.csv`, seed replikasi, simulasi CRN `32 × 64 × 5 = 10.240` run berpasangan, CI 95%, kontras berpasangan, sapuan sensitivitas termal & daya, dan konvergensi $1/\sqrt{N}$.
- **G — Visualisasi, Galeri & Audit (`S57`–`S64`)**: Pembuatan `768` SVG tulisan tangan (`E1`–`E8`) termasuk peta skematis 3 bangunan / 12 ruang Kampus Arunika, audit *roundtrip* RLE, galeri HTML statis [`atlas_index.html`](../../outputs/day010d/atlas_index.html) tanpa JS eksternal, uji paritas `workers = 1, 2, 4`, evaluasi `c1`–`c16` & `vacuous_flags`, serta [`outputs/day010d/results.json`](../../outputs/day010d/results.json).

## 4. Uraian Kode

| Berkas | Peran & Simbol Utama |
|---|---|
| [`src/main.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/main.rs) | Titik masuk CLI (`selftest`, `run`, `workers <N>`, `lines`), penghitung baris efektif, verifikasi paritas `1/2/4` |
| [`src/rng.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/rng.rs) | `SplitMix64` (`MASTER_SEED = 2026112904`), `derive_seed`, `rand_normal`, `parallel_map` (`std::thread::scope`) |
| [`src/stats.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/stats.rs) | `mean`, `sd`, `se_iid`, `ci95`, `median_iqr`, `jain_equity`, `gini_coeff`, `fnv1a_bytes`, `escape_xml`, `escape_json`, `rle_roundtrip_check` |
| [`src/weather.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/weather.rs) | `all_profiles`: `8` profil cuaca 7 hari (`672` langkah 15 menit) dengan durasi gelombang panas & malam panas/dingin |
| [`src/model.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/model.rs) | Solver [`simulate`](../../projects/rust/day010d_school_heat_atlas_rust/src/model.rs), 12 zona `ZONES`, matriks kopel simetris `build_coupling_matrix`, `BUILDING_TYPES`, `RETROFITS`, `HVAC_POLICIES`, `POWER_PROFILES` |
| [`src/scenario.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/scenario.rs) | `build_factorial_jobs`, `run_factorial`, `write_scenario_batch` paralel, `sample_crn_shock`, `aggregate_rows` |
| [`src/svg.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/svg.rs) | `render_xy`, `render_bars`, `render_heatmap`, `render_campus_schematic` (3 bangunan / 12 ruang), `validate_svg_xml` |
| [`src/io.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/io.rs) | `RunContext`, penulis CSV & FNV-1a kumulatif, `audit_csv` (`vacuous_flags`), `write_gallery_html`, `write_results_json` |
| [`src/selftest.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/selftest.rs) | Suite `selftest` & `#[cfg(test)]` `test_selftest_suite` |
| [`src/stages_ad.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/stages_ad.rs) & [`src/stages_eg.rs`](../../projects/rust/day010d_school_heat_atlas_rust/src/stages_eg.rs) | Implementasi lengkap `64` tahap (`S01`–`S64`) lintas kelompok `A`–`G`, `768` SVG, dan audit kriteria `c1`–`c16` |

## 5. Metode dan Alur Kerja

1. **Neraca Energi Satu Simpul Per Zona ($\Delta t = 900\text{ s}$)**:
   $$C_i \Delta T_i = \bigl(UA_i^{\text{eff}}(T_{\text{out}} - T_i) + \sum_{j\neq i} G_{ij}(T_j - T_i) + A_{\text{sol},i}^{\text{eff}} I_{\text{sol}} + q_{\text{occ}} n_{\text{occ},i} - Q_{\text{hvac},i}\bigr)\,\Delta t$$
   di mana $G_{ij} = G_{ji}$ menjamin $\sum_i Q_{\text{couple},i} \equiv 0$ pada setiap langkah, $P_{\text{elec},i} = Q_{\text{hvac},i}/\text{COP}_i$, serta $\sum_i P_{\text{elec},i} \le P_{\text{avail}}(t)$ dengan $P_{\text{avail}}(t) = 0 \implies Q_{\text{hvac},i} = 0$.
2. **Kebijakan Ruang Perlindungan (`H4`) vs Kontrol Lain**: Saat daya listrik kampus dibatasi (`avail_w < 0.99 * CAMPUS_GRID_MAX_W`), `H4` memindahkan `65%` okupansi fleksibel dari ruang non-shelter ke hub teduh per bangunan (`Z00, Z04, Z08`) dan memprioritaskan daya HVAC pada ketiga ruang perlindungan tersebut.

```mermaid
flowchart LR
  S["Master Seed 2026112904 (SplitMix64)"] --> A["A-B: S01-S18 Satuan, Fixture 1-Zona, 8 Cuaca & Kopel"]
  A --> B["C-D: S19-S38 Retrofit Setara Biaya, 5 HVAC & 4 Gangguan Listrik"]
  B --> C["E: S39-S48 10.240 Skenario Paralel (std::thread) & Tradeoff"]
  C --> D["F: S49-S56 32 Sentinel x 64 CRN & Kontras Berpasangan"]
  D --> E["G: S57-S64 768 SVG (<=30KB), Galeri, Parity 1/2/4 & Audit"]
```

## 6. Output yang Ditargetkan (Kriteria A Priori `c1`–`c16` Dikunci Sebelum Eksekusi Penuh)

| ID | Deskripsi Kriteria A Priori | Ambang Resmi |
|---|---|---|
| `c1` | Neraca energi seluruh simulasi memenuhi toleransi relatif | `max_rel_residual <= 1e-9` |
| `c2` | *Fixture* satu zona tanpa gain/pendinginan cocok solusi pembanding | `max_abs_err <= 1e-9` |
| `c3` | Pertukaran panas internal antar-zona tidak menciptakan energi total | `couple_cancel_err_kj <= 1e-9` |
| `c4` | Suhu konstan bila pertukaran panas & gain nol serta suhu awal seragam | `|dT| <= 1e-12` |
| `c5` | Pendinginan aktual tidak melampaui kapasitas HVAC maupun batas listrik | `max_power_overage_w <= 1e-9` |
| `c6` | HVAC listrik tidak memakai daya saat listrik padam | `max_outage_elec_w <= 1e-9` |
| `c7` | Pada *fixture* terkontrol, tambah massa termal / kurangi gain matahari tidak menaikkan puncak | `0` pelanggaran monoton |
| `c8` | Paket retrofit aktif (`R1..R3`) memakai biaya sintetis sama | `|cost - 100.0| <= 1e-12` |
| `c9` | Indeks pemerataan Jain & Gini exact pada *fixture* seragam dan timpang | *Fixture* 12-zona exact |
| `c10` | Ensemble memakai guncangan CRN identik antar-kebijakan (`32 × 64`) | `crn_shared == true` |
| `c11` | Semua suhu, daya, energi, okupansi, dan indeks berada dalam rentang sah | `0` pelanggaran rentang |
| `c12` | Minimal `10.240` CSV skenario, `>= 700` SVG valid XML `<= 30 KB`, `0` tautan rusak, `<= 30 MB` | Terpenuhi penuh |
| `c13` | Audit anti-hampa otomatis | `vacuous_flags == 0` |
| `c14` | Pembatasan klaim sintetis Kampus Arunika (non-medis / non-standar universal) | Tag eksplisit tercatat |
| `c15` | `2.500..4.500` baris Rust efektif di `src/` & stdlib saja | `2.500 <= lines <= 4.500` |
| `c16` | `selftest` lulus & hash deterministik identik pada `workers = 1, 2, 4` + 2× ulang | Identik bit demi bit |

## 7. Status Pencapaian

Ringkasan dari [`outputs/day010d/results.json`](../../outputs/day010d/results.json): **15/16 `tercapai`**, **1 `belum tercapai`** (`c11`), **0 `sebagian`**, `vacuous_flags = []`.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `c1` | `tercapai` | Residu relatif neraca energi maks `3.26e-14 <= 1e-9` |
| `c2` | `tercapai` | *Fixture* satu zona peluruhan tanpa gain galat `0.00e0 <= 1e-9` |
| `c3` | `tercapai` | Peniadaan energi pertukaran antar-zona maks `2.11e-10 kJ <= 1e-9` |
| `c4` | `tercapai` | Kontrol nol gain & suhu seragam `zero_exch_err = 0.00e0 <= 1e-12` |
| `c5` | `tercapai` | Kelebihan daya listrik HVAC maks `2.18e-11 W <= 1e-9` |
| `c6` | `tercapai` | Daya listrik HVAC saat listrik padam tepat `0.00e0 W <= 1e-9` |
| `c7` | `tercapai` | `0` pelanggaran kemonotonan massa termal & gain matahari |
| `c8` | `tercapai` | Selisih biaya sintetis `R1..R3` dari `100.0` = `0.00e0` |
| `c9` | `tercapai` | *Fixture* Jain `[1/12, 1.0]` & Gini `[0.0, 11/12]` exact |
| `c10` | `tercapai` | Guncangan CRN identik lintas `H0..H4` pada `32 × 64 = 2.048` pasangan |
| `c11` | `belum tercapai` | `range_viol = 12` dari `10.240` skenario: pada kombinasi ekstrem pasif (`H0` + `W7` + `B2` kaca + `R1` insulasi tanpa peneduh), suhu puncak melewati ambang batas cek `80.0 °C` akibat panas matahari terperangkap |
| `c12` | `tercapai` | `10.240` CSV skenario, `768` SVG valid XML (`bad_xml=0`, maks `11.635 B <= 30.720 B`), `0/1.536` tautan rusak, `9.30 MiB <= 30 MB` |
| `c13` | `tercapai` | `vacuous_flags = []` |
| `c14` | `tercapai` | Tag eksplisit `synthetic_campus_kampus_arunika_no_health_or_code_claim` |
| `c15` | `tercapai` | `3.190` baris Rust efektif di `src/` (`2.500..4.500`), stdlib saja |
| `c16` | `tercapai` | `selftest` lulus `5/5`, `1/2/4` thread identik `0c20ad6ef4640673`, 2× run identik `2d8ed0d50f6cf2e3` |

## 8. Jika Belum Tercapai, Sebagian, atau Deviasi

### 8.1 `c11` (`belum tercapai`) — Jebakan Panas Pasif (`range_viol = 12`)
- **FAKTA**: Pada grid penuh `10.240` skenario, `12` skenario mencatat `max_temp_c > 80.0 °C` (batas rentang pra-eksekusi di `stages_eg.rs`). Semua kejadian tersebut muncul pada kombinasi ekstrem `H0` (*HVAC Off*) + `W7` (*ExtremeDome7d_HotNight*) + `B2` (*GlazedHighSolar*) + `R1` (*EnvelopeInsulation_UA*, $UA \times 0.62$, $A_{\text{sol}} \times 0.95$).
- **HASIL & ASUMSI**: Ketika bukaan matahari tinggi (`B2`) menerima radiasi intens `950 W/m^2` sementara selubung diinsulasi rapat (`R1`) tanpa pendinginan (`H0`) maupun ventilasi malam terbuka, koefisien kehilangan panas $UA$ yang kecil menghambat pelepasan panas ke luar sehingga suhu internal naik melampaui batas pemeriksaan `80 °C`. Sesuai aturan anti-hampa, `c11` dipertahankan **`belum tercapai`** tanpa mengubah ambang sesudah melihat data.

### 8.2 *Trade-off* Kebijakan HVAC, Ruang Perlindungan (`H4`) & Gangguan Listrik (`s44`, `s53`, `s55`)
- **FAKTA**:
  1. Pada [`s44_policy_comparison.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s44_policy_comparison.csv), di bawah listrik normal (`NORMAL_P0`) dan pemadaman malam (`NIGHT_OUTAGE_P2`), **`H3` (`ExposurePriority`, `8.663,8` occ-DH) dan `H2` (`OccupancySetpoint`, `8.870,4`) unggul jauh** di atas `H4` (`19.103,8`) dan `H1` (`29.708,9`).
  2. Sebaliknya saat **pemadaman siang puncak (`DAY_OUTAGE_P1`, `09:00–15:00`)**, **`H4` (`ShelterRelief_Hubs`) memenangkan peringkat #1** (`69.337,8` occ-DH, `max_temp_c = 46.41 °C`, listrik terendah `2.132,1 kWh`, dan pemerataan `Jain = 0.828`), mengungguli `H3` (`79.385,7`), `H2` (`80.410,3`), `H1` (`169.831,5`), dan `H0` (`274.639,3`). Di [`s53_crn_contrasts.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s53_crn_contrasts.csv), kontras CRN berpasangan `H4 - H2` pada `SN03` (`W2 + P1`) mencapai `-13.235,3` (`t = -22.90 SE`) dan pada `SN07` (`W4 + P1`) mencapai `-17.092,4` (`t = -35.63 SE`), berbalik dari `SN02` (`P0`) di mana `H4 - H2 = +8.605,2` (`t = +20.50 SE`).
  3. Pada [`s55_outage_power_sensitivity.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s55_outage_power_sensitivity.csv), saat kapasitas listrik kampus dibatasi hingga `25%` (`power_cap_mult = 0.25`), `H4` memangkas paparan hampir separuh (`70.923,2` vs `130.103,9` pada `H2` dan `131.106,1` pada `H3`), sedangkan pada `0.50–1.00` `H2`/`H3` kembali unggul.

### 8.3 Paradoks Insulasi Tanpa Peneduh (`R1`) vs Peneduh Surya (`R2`) (`s45`)
- **FAKTA**: Di [`s45_retrofit_analysis.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s45_retrofit_analysis.csv), dengan biaya sintetis identik `100.0`, **`R2` (`SolarShade_CoolRoof`) menurunkan `occ_dh_over` sebesar `33.97%–40.68%`** lintas `B0..B3` sekaligus menghemat listrik HVAC; `R3` (`Balanced_Mass_Shade`) menurunkan `24.73%–27.20%`; sebaliknya **`R1` (`EnvelopeInsulation_UA`) menaikkan paparan rata-rata sebesar `8.58%–11.41%`** dibanding `R0` karena mengisolasi gain matahari & internal saat pendinginan mati.
- **BATAS MODEL**: Tidak memodelkan ventilasi jendela alami (*night-flush*) maupun kelembapan laten; ambang `28.0 °C` semata parameter studi konseptual.

### 8.4 Anggaran Git `<= 30 MB`
- Berkas `out/large_s43_all_10240.csv` serta folder `target/` dikecualikan lewat `.gitignore`, menjaga muatan komitmen `day010d` di bawah `10 MiB` (`9.30 MiB` pada aset awal).

### 8.5 Audit Lanjutan `c11`, Tindak Lanjut Mitigasi Terpisah (`s65`) & Optimasi Performa
- **Audit Fisika 12 Skenario `c11` (`sc_09681..sc_09696`)**: Pemeriksaan pada [`benchmark_baseline.json`](../../projects/rust/day010d_school_heat_atlas_rust/benchmark_baseline.json) mengonfirmasi seluruh `12` kasus berasal dari `W7 + B2 + R1 + H0` (`O0, O1, O3 × P0..P3`), dengan `max_rel_residual = 1.76e-16`. Pada `Z11` (`ua = 390 W/K`, `A_sol = 15.5 m^2`), kombinasi `B2 × R1` menghasilkan `UA_eff = 278.07 W/K` dan `A_sol_eff = 20.32 m^2` sehingga pada puncak `950 W/m^2` gain termal mencapai `~21.9 kW` (`ΔT_ss ≈ +78.8 °C` di atas udara luar `45 °C`). Dengan demikian `> 80 °C` adalah konsekuensi sah asumsi pasif tanpa ventilasi malam maupun peneduh—bukan bug satuan atau integrator—sehingga **`c11` dipertahankan `belum tercapai`**.
- **Analisis Mitigasi Terpisah ([`s65_c11_mitigation_audit.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s65_c11_mitigation_audit.csv))**: Diuji pada kondisi terburuk `(W7, B2, O1, H0)` tanpa menggabungkannya ke `c11`: `M0` tanpa mitigasi mencapai `81.60 °C` (`below_80c=0`), sedangkan `M1` peneduh surya `R2` menurunkan ke **`61.04 °C`** (`below_80c=1`), `M2` ventilasi malam pasif `3× UA` menurunkan ke **`76.16 °C`** (`below_80c=1`), dan `M3` gabungan peneduh + ventilasi malam mencapai **`59.68 °C`** (`below_80c=1`).
- **Optimasi & Benchmark `5×` Run (`WORKERS=4`, Ruang Lingkup: `selftest` + `workers 1/2/4` + `S01`–`S64`)**:
  - Mengganti pemindaian kopel padat `12×12` di `simulate` (`model.rs`) menjadi daftar tetangga jarang terurut menaik (urutan penjumlahan IEEE-754 identik), menulis CSV skenario `S42` langsung via `std::fmt::Write` (`scenario.rs`), dan memakai ulang buffer `String` di `hash_worker_run` (`main.rs`).
  - Median `reported_total_sec` turun dari **`1.8900 s` (`MAD 0.0049 s`)** menjadi **`1.5198 s` (`MAD 0.0243 s`, `-19.59%`)**; *wall-clock* `1.8944 s -> 1.5240 s` (`-19.55%`); `S51` `0.1747 s -> 0.1323 s` (`-24.27%`); `S41` `0.1706 s -> 0.1285 s` (`-24.68%`). Seluruh `11.097` berkas ilmiah tetap **100% *byte-identical*** (`SHA256 = 1aeb88c17872f467e465c0e955dad00db2f831804f91a7e40c7ab2d727b22163`, `Det-CSV-FNV1a = 2d8ed0d50f6cf2e3`, `worker_hash_1p/2p/4p = 0c20ad6ef4640673`).

## 9. Landasan Teori

1. **Neraca Energi Termal Satu Simpul (RC Lumped-Capacitance)**: Setiap zona dimodelkan sebagai kapasitas termal tunggal $C_i \frac{dT_i}{dt} = \sum Q$, diselesaikan secara eksplisit terkonservasi pada $\Delta t = 900\text{ s}$ di [`simulate`](../../projects/rust/day010d_school_heat_atlas_rust/src/model.rs) (`S06`, `S36`).
2. **Syarat Stabilitas Numerik Eksplisit (Bilangan Courant Termal)**: Langkah waktu memenuhi $(UA_i + \sum_j G_{ij})\Delta t / C_i < 1$ di seluruh kombinasi bangunan & retrofit (`S07`).
3. **Konduksi & Transmisi Selubung ($UA$)**: Perpindahan panas konduktif/infiltrasi proporsional terhadap perbedaan suhu luar–dalam $UA_i^{\text{eff}}(T_{\text{out}} - T_i)$ (`S13`, `S19`).
4. **Pertukaran Panas Antar-Zona Simetris ($G_{ij} = G_{ji}$)**: Aliran koridor & jembatan penghubung memenuhi hukum aksi-reaksi termal sehingga $\sum_i Q_{\text{couple},i} \equiv 0$ (`S14`, `S26`).
5. **Gain Matahari Berbasis Bukaan Efektif ($A_{\text{sol}}\cdot I_{\text{sol}}$)**: Radiasi surya memanaskan zona secara langsung dan diredam oleh paket peneduh/atap sejuk `R2` (`S15`, `S19`).
6. **Gain Internal Penghuni ($q_{\text{occ}} n_{\text{occ}}$)**: Panas metabolik sintetis `100 W/orang` bergantung jadwal okupansi `O0..O3` dan konsolidasi ruang perlindungan `H4` (`S16`).
7. **Kontrol HVAC Berkapasitas & Rasio Kinerja ($\text{COP}$)**: Pendinginan termal dibatasi kapasitas unit dan dikonversi ke beban listrik $P_{\text{elec}} = Q_{\text{hvac}}/\text{COP}$ (`S29`–`S31`).
8. **Pembatasan Daya & Nol-Operasi Saat Pemadaman Listrik**: Pemotongan proporsional atau prioritas shelter membatasi $\sum P_{\text{elec},i} \le P_{\text{avail}}(t)$ dan mematikan HVAC saat listrik padam (`S33`–`S35`).
9. **Derajat-Jam Paparan & Paparan Berbobot Okupansi**: Mengintegrasikan $\sum \max(0, T_i - T_{\text{thresh}})\Delta t$ dan bobot penghuni $n_{\text{occ},i}$ di atas ambang studi `28.0 °C` (`S22`–`S24`).
10. **Metrik Pemerataan Spasial (Indeks Jain & Koefisien Gini)**: Mengukur ketimpangan beban panas lintas 12 ruang dan 3 bangunan (`S25`, `S46`).
11. **SplitMix64 & *Common Random Numbers* (CRN)**: Guncangan cuaca AR(1), massa termal, matahari, okupansi, dan kapasitas HVAC dibagi identik antar `H0..H4` per replikasi untuk estimasi kontras berpasangan & CI 95% (`S50`–`S53`).
12. **Paralelisme `std::thread::scope` Deterministik & Audit Hash FNV-1a**: Pembagian potongan indeks tetap yang dirangkai ulang menurut ID job menjamin paritas bit-identik lintas `workers = 1, 2, 4` (`S41`–`S42`, `S63`).

## 10. Kesimpulan dan Batasan

- Proyek Rust stdlib murni [`projects/rust/day010d_school_heat_atlas_rust`](../../projects/rust/day010d_school_heat_atlas_rust) (`3.235` baris efektif di `src/`, `0` peringatan kompiler) menuntaskan seluruh run (`selftest` + paritas `1/2/4` + `64` tahap) dengan median `1.5198 s` pada `4` thread (`-19.59%` dari baseline `1.8900 s`; `2.42 s` pada `1` thread), menghasilkan `11.103` berkas (`10.333` CSV termasuk `10.240` skenario faktorial + `32` trace 672-langkah + `s65` mitigasi terpisah, `768` SVG valid XML maks `11.635 B`, galeri [`atlas_index.html`](../../outputs/day010d/atlas_index.html) tanpa tautan rusak, serta [`results.json`](../../outputs/day010d/results.json)), `vacuous_flags = []`, paritas bit-identik `1/2/4` thread (`0c20ad6ef4640673` / `2d8ed0d50f6cf2e3`), dan **`15/16` kriteria `tercapai`** dengan **`c11` jujur `belum tercapai`** (`12` skenario pasif ekstrem `> 80 °C`).
- Secara konseptual, hasil membuktikan tidak ada satu kebijakan HVAC maupun paket retrofit tunggal yang unggul di semua kondisi: **`R2` (*SolarShade_CoolRoof*) unggul mereduksi panas surya**, **`H3`/`H2` unggul saat pasokan listrik normal**, dan **`H4` (*ShelterRelief_Hubs*) menjadi strategi terbaik saat pemadaman siang hari (`P1`) maupun pembatasan daya berat (`25%`)**.

## 11. Referensi dan Jejak Bukti

- **Kode sumber**: [`projects/rust/day010d_school_heat_atlas_rust`](../../projects/rust/day010d_school_heat_atlas_rust) (`Cargo.toml`, `src/*.rs`).
- **Manifes hasil & galeri**: [`outputs/day010d/results.json`](../../outputs/day010d/results.json), [`outputs/day010d/atlas_index.html`](../../outputs/day010d/atlas_index.html).
- **Tabel audit utama (`out/`)**: [`s43_regime_aggregates.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s43_regime_aggregates.csv), [`s44_policy_comparison.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s44_policy_comparison.csv), [`s45_retrofit_analysis.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s45_retrofit_analysis.csv), [`s46_exposure_inequality.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s46_exposure_inequality.csv), [`s53_crn_contrasts.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s53_crn_contrasts.csv), [`s55_outage_power_sensitivity.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s55_outage_power_sensitivity.csv), [`s63_workers_parity.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s63_workers_parity.csv), [`s64_criteria_summary.csv`](../../projects/rust/day010d_school_heat_atlas_rust/out/s64_criteria_summary.csv).
- **Atlas `768` SVG**: [`outputs/figures/`](../../outputs/figures).
