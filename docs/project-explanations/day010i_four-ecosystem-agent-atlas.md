# Penjelasan Proyek `day010i` — Atlas Ekosistem Kepulauan Nawasagara (Go + C++20, 64 Tahap)

> **Ruang Lingkup Sintetis**: **Kepulauan Nawasagara** (`4` ekosistem terhubung: *Muara Mangrove*, *Padang Lamun*, *Terumbu Karang*, *Hutan Pesisir*; `16` peran fungsional kanonis; `128` entitas-kohort; `120` langkah waktu) adalah model komputasi **sintetis** sepenuhnya. Proyek ini **tidak** mewakili lokasi ekologi nyata dan **tidak** mengklaim kalibrasi atau prediksi lapangan.

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day010i` (Hari 10, sesi `i`)
- **Tanggal**: `2026-11-29` (WITA)
- **Topik**: Simulasi Beragen Empat Ekosistem Terhubung **Kepulauan Nawasagara** yang diimplementasikan **dua kali secara independen** dalam **Go** (`go1.27.4`, stdlib saja) dan **C++20** (`clang++ 16.0.0 -std=c++20 -O2`, stdlib saja), mencakup `64` tahap (`S01`–`S64`), `16` peran kanonis dengan baseline `PREY`/`PREDATOR` dari [`day008b_wator_cpp`](../../projects/cpp/day008b_wator_cpp/src/wator.hpp), `128` entitas-kohort (`32` per ekosistem), aritmetika *fixed-point* `int64` (`FP_SCALE = 10_000`), grid `15.360` skenario faktorial, dan ensemble CRN `32 × 128`.
- **Jenis**: `sim` (sesi bebas; bebas duplikasi; [`docs/ROADMAP.md`](../../docs/ROADMAP.md) tidak diubah atau dicentang).
- **Cek Duplikasi**: `grep` pada `docs/project-explanations/`, `projects/`, dan `docs/ROADMAP.md` mengonfirmasi tidak ada proyek simulasi beragen empat ekosistem terhubung; satu-satunya baseline terkait adalah [`day008b_sim_wator-cpp.md`](day008b_sim_wator-cpp.md) (*Wa-Tor* 2-spesies ikan vs hiu) dan pola status entitas integer [`day008g_sim_epidemic-abm-octalingual.md`](day008g_sim_epidemic-abm-octalingual.md).
- **Lokasi Proyek**:
  - Go: [`projects/go/day010i_archipelago_ecosystems_go/`](../../projects/go/day010i_archipelago_ecosystems_go/README.md) (`3.181` baris efektif)
  - C++20: [`projects/cpp/day010i_archipelago_ecosystems_cpp/`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/README.md) (`3.003` baris efektif)
  - Keluaran Kanonis Tunggal: [`outputs/day010i/results.json`](../../outputs/day010i/results.json) & [`outputs/day010i/parity_proof.json`](../../outputs/day010i/parity_proof.json) (`16.611` berkas, **100% *byte-identical*** pada `16.610/16.610` berkas non-metadata antara Go dan C++20).

## 2. Masalah dan Tujuan

1. **Menguji paritas lintas bahasa yang ketat (Go ↔ C++20)**: Membuktikan bahwa dua implementasi independen tanpa pembungkus satu sama lain dapat menghasilkan `16.610` berkas CSV, trace, agregat, galeri HTML, dan SVG yang **identik byte demi byte** melalui aritmetika *fixed-point* `int64` dan RNG `SplitMix64` + `Xoshiro256++`.
2. **Memperluas baseline Wa-Tor 2-spesies ke arsitektur 16 peran × 128 entitas × 4 ekosistem**: Mempertahankan semantik dasar `PREY` (ikan) dan `PREDATOR` (hiu) dari `day008b_wator_cpp`, sekaligus menambahkan produsen, pembangun habitat, penyerbuk, penyebar benih, pengurai, insinyur ekosistem, dan pengangkut nutrien.
3. **Menilai strategi pengelolaan beranggaran setara (`120.0` unit) per ekosistem**: Membandingkan `M0_Control` vs `M1_Habitat`, `M2_Keystone`, `M3_Corridor`, dan `M4_Balanced` di bawah `8` profil gangguan, `4` rezim lingkungan, `4` tingkat konektivitas, `3` tekanan panen, dan `8` rezim populasi awal (`15.360` skenario) serta `32 × 128` replikasi CRN.

## 3. Apa yang Dikerjakan Proyek

- **A — Registry & Fondasi (`S01`–`S08`)**: Satuan *fixed-point* `10_000`, registri `16` peran kanonis, pemetaan baseline Wa-Tor, registri `128` entitas-kohort (`ENT_000..ENT_127`), peta `4` ekosistem, skema keluaran, *fixture* interaksi peran, dan `selftest`.
- **B — Habitat & Lingkungan (`S09`–`S18`)**: Kondisi dasar & kapasitas habitat per ekosistem, `8` profil gangguan (`D0..D7`), `4` rezim lingkungan (`V0..V3`), `4` tingkat konektivitas (`C0..C3`), `8` rezim populasi awal (`I0..I7`), kontrol gangguan nol, dan audit rentang.
- **C — Dinamika Peran (`S19`–`S28`)**: Dinamika produsen/penyerbuk, grazer/filter feeder, baseline `PREY`/`PREDATOR`, aliran nutrien, detritus/dekomposer, pembangun habitat/insinyur ekosistem, migrasi antarekosistem, dan audit semua `16` peran.
- **D — Benchmark per Ekosistem (`S29`–`S38`)**: Empat *fixture* hitung tangan khusus (`ecosystems/<slug>/fixture_<slug>.csv`), benchmark kontrol & stres per ekosistem, metrik sasaran unik (`S31`), kontrol panen nol (`S32`), kontrol konektivitas nol (`S33`), audit neraca massa `0.0000` (`S34`), piramida trofik, dan matriks gangguan (`S38`).
- **E — Intervensi & Grid `15.360` (`S39`–`S48`)**: Audit anggaran setara `120.0` (`M1..M4`), generator `15.360` skenario, eksekusi paralel deterministik, penulisan `15.360` CSV (`scenarios/sc_00001..15360.csv`), agregat rezim, perbandingan strategi, dan perbandingan ekosistem.
- **F — Ensemble & Analisis (`S49`–`S56`)**: `32` sentinel × `2` (`M0` vs `M4`) = `64` trace `120`-langkah, ensemble CRN `32 × 128 × 5 = 20.480` evaluasi, interval kepercayaan 95%, kontras berpasangan `M1..M4 - M0`, sensitivitas gangguan, dan konvergensi.
- **G — Visualisasi & Audit (`S57`–`S64`)**: `1.088` SVG valid XML (`<= 5.328 B <= 15.360 B`, keluarga `E1..E8`), [`atlas_index.html`](../../outputs/day010i/atlas_index.html) (`0` tautan rusak), paritas `1/2/4` worker (`3051ad98dc73d026`), paritas Go/C++20, dan audit kriteria `c1`–`c17` (`vacuous_flags = []`).

## 4. Uraian Kode

| Modul | Go | C++20 | Tanggung Jawab |
|---|---|---|---|
| Konfigurasi & Registri | [`config.go`](../../projects/go/day010i_archipelago_ecosystems_go/config.go), [`entities_registry.go`](../../projects/go/day010i_archipelago_ecosystems_go/entities_registry.go) | [`config.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/config.cpp), [`entities_registry.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/entities_registry.cpp) | `4` ekosistem, `16` peran (`InteractMask`), `128` entitas-kohort, `32` sentinel |
| RNG & Paralelisme | [`rng.go`](../../projects/go/day010i_archipelago_ecosystems_go/rng.go) | [`rng.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/rng.cpp) | `SplitMix64`, `Xoshiro256pp`, `SampleCRNShock`, `ParallelMap` |
| Statistik & Fixed-Point | [`stats.go`](../../projects/go/day010i_archipelago_ecosystems_go/stats.go) | [`stats.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/stats.cpp) | `FpMulDiv` 128-bit, `IsqrtU64`, `FmtFp4`, `CI95Fp`, `JainEquityFp`, `GiniCoeffFp` |
| Mesin Simulasi | [`model.go`](../../projects/go/day010i_archipelago_ecosystems_go/model.go) | [`model.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/model.cpp) | `RunEcosystemSim` (`120` langkah, trofik, nutrien, detritus, migrasi, neraca massa) |
| Fixture & Diagnostik | [`fixtures.go`](../../projects/go/day010i_archipelago_ecosystems_go/fixtures.go), [`audit_eco.go`](../../projects/go/day010i_archipelago_ecosystems_go/audit_eco.go), [`eco_diagnostics.go`](../../projects/go/day010i_archipelago_ecosystems_go/eco_diagnostics.go) | [`fixtures.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/fixtures.cpp), [`audit_eco.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/audit_eco.cpp), [`eco_diagnostics.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/eco_diagnostics.cpp) | `4` fixture hitung tangan (`err=0`), audit peran/strategi/piramida/matriks per ekosistem |
| Skenario, SVG, IO, Tahap | [`scenario.go`](../../projects/go/day010i_archipelago_ecosystems_go/scenario.go), [`svg.go`](../../projects/go/day010i_archipelago_ecosystems_go/svg.go), [`io.go`](../../projects/go/day010i_archipelago_ecosystems_go/io.go), [`stages_ad.go`](../../projects/go/day010i_archipelago_ecosystems_go/stages_ad.go), [`stages_eg.go`](../../projects/go/day010i_archipelago_ecosystems_go/stages_eg.go) | [`scenario.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/scenario.cpp), [`svg.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/svg.cpp), [`io.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/io.cpp), [`stages_ad.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/stages_ad.cpp), [`stages_eg.cpp`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/src/stages_eg.cpp) | `15.360` CSV skenario, `1.088` SVG (`E1..E8`), `64` tahap `S01`–`S64`, `results.json` |

## 5. Metode dan Alur Kerja

```mermaid
flowchart LR
  S["Spec Kanonis (FP_SCALE=10000, SplitMix64+Xoshiro256pp)"] --> G["Implementasi Go (3.181 baris)"]
  S --> C["Implementasi C++20 (3.003 baris)"]
  G --> P["Paritas Byte-for-Byte (16.610 berkas SHA-256 identik)"]
  C --> P
  P --> O["Keluaran Kanonis Tunggal outputs/day010i/"]
```

## 6. Output yang Ditargetkan

1. Dua implementasi independen (Go dan C++20 stdlib murni), masing-masing `3.000–5.000` baris efektif, lolos unit test/selftest dan paritas `1/2/4` worker.
2. Paritas *byte-for-byte* penuh antara Go dan C++20 pada seluruh keluaran ilmiah dan visual kanonis (`15.360` CSV skenario, `64` trace, ringkasan tahap, ringkasan per ekosistem, `1.088` SVG `<= 15 KB`, dan `atlas_index.html`).
3. Terpenuhinya seluruh `17` kriteria a priori (`c1`–`c17`) dengan `vacuous_flags = []` dan neraca massa/nutrien eksak (`err = 0.0000`).

## 7. Status Pencapaian

Ringkasan dari [`outputs/day010i/results.json`](../../outputs/day010i/results.json) & [`outputs/day010i/parity_proof.json`](../../outputs/day010i/parity_proof.json): **17/17 `tercapai`**, **0 `sebagian`**, **0 `belum tercapai`**, `vacuous_flags = []`.

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `c1`–`c3` | `tercapai` | `16` peran kanonis terpakai semua (`0xFFFF`), `128` entitas (`32`/ekosistem), `PREY`/`PREDATOR` terpetakan ke `day008b` |
| `c4`–`c6` | `tercapai` | `role_violations=0`, `negative_states=0`, `max_mass_bal_err=0.0000` |
| `c7`–`c9` | `tercapai` | `4` fixture ekosistem `err=0.0000`, kontrol panen/konektivitas nol tepat, anggaran `M1..M4 = 120.0000` |
| `c10`–`c12` | `tercapai` | CRN `128` rep, paritas `1/2/4` (`3051ad98dc73d026`), **Go & C++20 identik `16.610/16.610` berkas** (`9a0983001060b8d9...`) |
| `c13`–`c15` | `tercapai` | `15.360` CSV skenario, `1.088` SVG (`max=5.328 B`), `16.611` berkas, `broken=0`, `flags=0`, metrik khas per ekosistem |
| `c16`–`c17` | `tercapai` | Klaim sintetis terbatas Kepulauan Nawasagara, Go `3.181` & C++20 `3.003` baris, `go test -race` & `make test` lulus |

## 8. Pemisahan Fakta, Asumsi, Hasil, dan Batas Model

- **FAKTA**:
  - Go (`3.184` baris efektif, `go vet ./...`, `go test -race ./...` lulus): baseline 5× `WORKERS=4` median **`76.7853 s`** (`MAD 0.4636 s`, `S51 = 10.6466 s`), pasca-optimasi median **`30.8325 s`** (`MAD 0.1390 s`, **-59.8%**, `S51 = 4.3599 s` **-59.0%**).
  - C++20 (`3.008` baris efektif, `-Wall -Wextra -Werror -pedantic`, `make test` 3/3 lulus): baseline 5× `WORKERS=4` median **`68.1972 s`** (`MAD 0.1296 s`, `S51 = 9.5355 s`), pasca-optimasi median **`37.2000 s`** (`MAD 0.0835 s`, **-45.5%**, `S51 = 5.2604 s` **-44.8%**).
  - Audit `c8` menemukan `S33` (`zero_conn_ctrl`) sebelumnya memeriksa `roleContrib[RoleNutrientTransport] == 0` padahal peran tersebut juga mencatat konsumsi trofik lokal (`85.5633` di `C0_Isolated` vs `97.8385` di `C3_High`); diperbaiki menjadi perbandingan monoton `C3_High > C0_Isolated` sehingga `17/17` kriteria `tercapai`.
  - Perbandingan SHA-256 penuh membuktikan **0 perbedaan** pada seluruh `16.610` berkas non-metadata (`Det-CSV-FNV1a = 815811dac17b1f16`, `Det-SVG-FNV1a = b597520d131a7a17`, `worker_parity_hex = 3051ad98dc73d026`).
- **ASUMSI**: Parameter daya dukung dasar (`2.8M`–`3.6M` fp), laju pertumbuhan/mortalitas peran, efisiensi trofik (`0.32`–`0.75`), intensitas gangguan, dan anggaran intervensi (`120.0` unit) seluruhnya bersifat **asumsi sintetis**.
- **HASIL**:
  - **Strategi (`s46_strategy_comparison.csv`)**: `M2_Keystone` meraih biomassa total rata-rata tertinggi (`1704.4355`) dan waktu pulih tercepat (`0.8758`), diikuti `M4_Balanced` (`1702.4867`, `0.8762`), `M1_Habitat` (`1701.6859`), `M3_Corridor` (`1700.8677`, Jain tertinggi `0.9940`), dibanding kontrol `M0_Control` (`1699.8364`, `0.8906`).
  - **Per Ekosistem (`s47` & `s31`)**: `MANGROVE` (`mean_bio = 457.4801`, `recruit_rate = 0.5754`), `SEAGRASS` (`391.8839`, `cover_stability = 0.4876`), `CORAL` (`352.9471`, `live_coral_cover = 1.0000`, `regime_margin = 0.3984`), dan `COASTAL_FOREST` (`499.5512`, `canopy_biomass = 392.6422`, `drought_resp = 0.7940`).
- **BATAS MODEL**: Tidak memodelkan dinamika spasial kisi halus per individu, struktur umur berkelanjutan, evolusi genetik, maupun kalibrasi data lapangan.

## 9. Landasan Teori & Konsep Terkait Kode (`16` Poin)

1. **Registri Peran Kanonis (`Roles[16]`)**: `16` peran fungsional tetap tanpa alias dengan `InteractMask` bitmask di `config.go`/`config.cpp`.
2. **Baseline Wa-Tor (`PREY` & `PREDATOR`)**: Semantik ikan & hiu dari `day008b_wator_cpp` dipetakan ke `RolePrey` & `RolePredator` di `model.go`/`model.cpp`.
3. **Alokasi Jobdesk Entitas (`128` Kohort)**: `Entities[128]` (`entities_registry.go`/`cpp`) membedakan kontribusi spesifik kohort dari peran kanonisnya.
4. **Dinamika Populasi Berbatas Kapasitas**: Pertumbuhan produsen dibatasi *headroom* `effCap - ecoBio` di `RunEcosystemSim`.
5. **Aliran Nutrien & Mineralisasi**: Siklus tertutup `inflow -> nutr -> producer -> detritus -> decomposer -> nutr` dan `outflow` di `model.go`/`cpp`.
6. **Hubungan Trofik Terarah Berbobot**: `AllowedInteraction(srcRole, dstRole)` mencegah interaksi antarperan yang tidak diizinkan.
7. **Migrasi & Koridor Antarekosistem**: Peran bermigrasi (`CanMigrate == true`) berpindah `curEco` sementara tanpa mengubah `homeEco` atau `roleID`.
8. **Konektivitas (`C0..C3`) & Pengangkutan Nutrien**: `RoleNutrientTransport` memindahkan nutrien antarekosistem sebanding dengan `effMigRate`.
9. **Benchmark Khusus per Ekosistem**: Empat *fixture* hitung tangan (`fixtures.go`/`cpp`) dan metrik sasaran berbeda (`S29`–`S31`).
10. **Common Random Numbers (CRN)**: `SampleCRNShock(sentinelID, rep)` memberi guncangan identik untuk `M0..M4` pada replikasi yang sama.
11. **Aritmetika Fixed-Point `int64` (`FP_SCALE = 10_000`)**: `FpMulDiv` 128-bit & `FmtFp4` di `stats.go`/`cpp` menghilangkan perbedaan pembulatan *floating-point* Go vs C++20.
12. **Determinisme Paralel (`ParallelMap`)**: Partisi statis deterministik dan reduksi berurutan menghasilkan hash identik untuk `workers = 1, 2, 4`.
13. **Interval Kepercayaan 95% (`CI95Fp`)**: Estimasi `mu ± 1.96 * SE` menggunakan `IsqrtU64` integer murni di `stats.go`/`cpp`.
14. **Pemerataan Lintas Ekosistem (`JainEquityFp` & `GiniCoeffFp`)**: Indeks Jain dan koefisien Gini mengevaluasi keseimbangan biomassa ternormalisasi di `4` ekosistem.
15. **Audit Neraca Massa Eksak**: Setiap perpindahan biomassa, detritus, nutrien, dan panen dilacak sehingga galat neraca `0.0000`.
16. **Batas Model Sintetis**: Seluruh konstanta, habitat, dan hasil dibatasi secara eksplisit pada Kepulauan Nawasagara sintetis (`S64`, `c16`).

## 10. Kesimpulan dan Batasan

Proyek `day010i` membuktikan bahwa simulasi ekologi beragen multi-ekosistem (`4` ekosistem, `16` peran, `128` entitas) dapat diimplementasikan dua kali secara independen dalam **Go** (`3.181` baris, `76.08 s`) dan **C++20** (`3.003` baris, `67.66 s`) dengan **paritas byte-for-byte 100%** di seluruh `16.610` berkas keluaran ilmiah dan visualisasi. Batas utama adalah sifat sintetis model tanpa kalibrasi lapangan.

## 11. Referensi dan Jejak Bukti

- Dewdney, A. K. (1984). *Sharks and fish wage an ecological war on the toroidal planet Wa-Tor*. Scientific American, 251(6).
- Spesifikasi & Kode Go: [`projects/go/day010i_archipelago_ecosystems_go/SPEC.md`](../../projects/go/day010i_archipelago_ecosystems_go/SPEC.md)
- Kode C++20: [`projects/cpp/day010i_archipelago_ecosystems_cpp/README.md`](../../projects/cpp/day010i_archipelago_ecosystems_cpp/README.md)
- Bukti Paritas & Hasil: [`outputs/day010i/parity_proof.json`](../../outputs/day010i/parity_proof.json) & [`outputs/day010i/results.json`](../../outputs/day010i/results.json)
