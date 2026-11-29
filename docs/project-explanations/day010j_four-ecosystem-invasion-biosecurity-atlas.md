# Hari 010j — Atlas Biosekuriti Invasi Kepulauan Nawasagara (Rust + Python Independen, 64 Tahap)

**Implementasi ganda independen**:
- Rust (stdlib saja, edition 2021): [proyek Rust](../../projects/rust/day010j_invasion_biosecurity_atlas_rust/README.md)
- Python (stdlib saja, `.venv/bin/python`): [proyek Python](../../projects/python/day010j_invasion_biosecurity_atlas_python/README.md)
- Keluaran kanonis & bukti paritas: [results.json](../../outputs/day010j/results.json), [parity_proof.json](../../outputs/day010j/parity_proof.json), [galeri SVG](../../outputs/day010j/atlas_index.html)

---

## 1. Masalah & Tujuan Eksperimen

**FAKTA**: Pada `day010i`, empat ekosistem Kepulauan Nawasagara (`MANGROVE`, `SEAGRASS`, `CORAL`, `COASTAL_FOREST`) dimodelkan untuk dinamika trofik dan restorasi umum dengan `16` peran (`R00`–`R15`), `128` entitas-kohort (`ENT_000`–`ENT_127`), `120` langkah, dan `15.360` skenario. Pada `day010j`, studi kasus bergeser ke **biosekuriti invasi biologis sintetis lintas habitat**: bagaimana propagul invasif masuk, terdeteksi secara tertunda, menyebar antarekosistem melalui koridor migrasi, dan dikendalikan dengan 8 strategi yang memiliki biaya operasional serta risiko dampak non-target.

**Tujuan**:
1. Mempertahankan seluruh `16` peran kanonis dan `128` entitas-kohort baseline dari `day010i`, lalu menambah `64` entitas-kohort baru (`ENT_128`–`ENT_191`) sehingga total `192` entitas unik (`48` per ekosistem).
2. Meng-upscale simulasi menjadi `128` langkah waktu, `8` strategi biosekuriti (`B0_NoAction`..`B7_Integrated`), `16.384` skenario faktorial, `32 × 128 × 8 = 32.768` evaluasi CRN, dan `1.184` grafik SVG valid (`<= 15 KB` per berkas).
3. Mengimplementasikan simulasi dua kali secara independen (Rust dan Python) menggunakan *fixed-point* deterministik (`SCALE = 10_000`, `SplitMix64`) agar seluruh `17.717` berkas non-metadata identik **100% byte demi byte**.

---

## 2. Desain Model & Pemetaan Baseline (`day008b` → `day010i` → `day010j`)

**ASUMSI**: Seluruh habitat, parameter, dinamika invasi, deteksi, dan pengendalian bersifat **sintetis** untuk keperluan eksperimen biosekuriti komparatif—bukan prediksi ekologi nyata.

1. **Warisan Peran & Entitas (`16` Peran, `192` Entitas)**:
   - Peran dasar mangsa (`fish` / `R01`, `R02`, `R04`) dan predator (`shark` / `R05`–`R07`) dari `day008b_wator_cpp` dipertahankan dalam `16` peran kanonis `day010i` (`R00_PRODUCER` .. `R15_HABITAT_ENGINEER`).
   - `128` entitas baseline (`ENT_000`–`ENT_127`) dipertahankan persis ID, peran, dan ekosistem rumahnya; `64` entitas tambahan (`ENT_128`–`ENT_191`) didistribusikan merata `16` per ekosistem untuk memperkuat representasi sentinel, koridor migrasi, dan pemulihan habitat.
2. **Dinamika Invasi & Deteksi**:
   - Setiap skenario memiliki 8 pola introduksi (sumber muara, lamun, karang, pesisir, multi-titik, atau nol introduksi), 4 level invasibilitas lingkungan, 4 level konektivitas koridor, 4 level cakupan surveilans, 4 latensi respons, dan 8 strategi biosekuriti (`B0`–`B7`).
   - *Fixed-point* `i64` dengan skala `10.000` (`FP_SCALE = 10000`) dan pembagian bulat *round-half-away-from-zero* menjamin bebas *drift* floating-point antara Rust dan Python.
3. **Delapan Strategi Biosekuriti**:
   - `B0_NoAction` (baseline tanpa intervensi), `B1_PathwayInspect` (inspeksi jalur masuk), `B2_SourceQuarant` (karantina sumber), `B3_EarlyRemoval` (pembersihan dini berisiko non-target), `B4_CorridorClamp` (penyekatan koridor antarekosistem), `B5_HabitatResist` (penguatan resistensi habitat asli), `B6_JointSurv` (surveilans gabungan lintas habitat), dan `B7_Integrated` (paket terpadu).

---

## 3. Verifikasi Independen & Paritas Byte Rust ↔ Python

**HASIL**: Kedua implementasi diuji pada level unit test, `selftest`, `workers 1/2/4`, dan *full run* `16.384` skenario (`WORKERS=4`):

| Aspek Verifikasi | Rust (`edition 2021`) | Python (`.venv/bin/python`) | Status Paritas |
| :--- | :--- | :--- | :--- |
| Baris efektif | `4.652` | `3.025` | Dalam rentang `3.000–5.000` |
| Unit tests & `selftest` | `3/3` passed, `rng=434e8d98219ec9af` | `3/3` passed (`5,765 s`) | Identik |
| Worker parity (`1/2/4` full) | `234f0ecefd9b6689` | `234f0ecefd9b6689` | Identik (`1/2/4` small: `9105f715a6199a76`) |
| Median waktu penuh (3× run, `WORKERS=4`) | `10,1880 s` (`MAD 0,0110 s`) | `300,0628 s` (`MAD 0,0413 s`) | Python ~29,45× lebih lambat (expected untuk loop murni stdlib) |
| Hash CSV deterministik (`det_csv_fnv1a`) | `7f0d76720821ef65` | `7f0d76720821ef65` | Identik |
| Hash SVG deterministik (`det_svg_fnv1a`) | `987709ef2c7b66e2` | `987709ef2c7b66e2` | Identik |
| Berkas non-metadata dibandingkan | `17.717` berkas | `17.717` berkas | **0 perbedaan** (`diff -u` bersih) |
| Manifest SHA-256 pohon keluaran | `8c973aefc19ae416...cdec62274` | `8c973aefc19ae416...cdec62274` | **100% byte-identik** |

---

## 4. Hasil Perbandingan 8 Strategi Biosekuriti (`S46`)

**HASIL**: Dari [s46_strategy_comparison.csv](../../outputs/day010j/s46_strategy_comparison.csv) (`16.384` skenario):

| Strategi | Prob. Kemapanan (`mean_est_prob`) | Langkah Deteksi (`mean_detect_step`) | Dampak Native (`mean_native_impact`) | Dampak Non-Target (`mean_nontarget`) | Biaya (`mean_cost`) |
| :--- | ---: | ---: | ---: | ---: | ---: |
| `B0_NoAction` | `0,7519` | `70,7672` | `222,9093` | `0,0000` | `10,8735` |
| `B1_PathwayInspect` | `0,7436` | `57,4805` | `236,8035` | `0,0000` | `141,8338` |
| `B2_SourceQuarant` | `0,7280` | `58,0485` | `235,1165` | `0,0000` | `144,9448` |
| `B3_EarlyRemoval` | `0,7385` | `52,1032` | `246,5374` | `9,2268` | `147,4664` |
| `B4_CorridorClamp` | `0,7149` | `56,8813` | `240,4636` | `0,0000` | `143,3193` |
| `B5_HabitatResist` | `0,7268` | `58,6050` | `371,8217` | `0,0000` | `138,0897` |
| `B6_JointSurv` | `0,7321` | `52,1071` | `253,3586` | `0,0000` | `158,8844` |
| `B7_Integrated` | `0,7036` | `54,8388` | `294,9375` | `0,0000` | `148,0018` |

---

## 5. Benchmark Spesifik Per Ekosistem (`S47`) & Ensemble CRN (`S50`–`S52`)

**HASIL**: Dari [s47_ecosystem_tradeoffs.csv](../../outputs/day010j/s47_ecosystem_tradeoffs.csv):
- **Muara Mangrove** (`invasion_spread`): rata-rata biomassa native akhir `363,3897`, puncak invasi `44,7087`.
- **Padang Lamun** (`surviving_seagrass_cover`): rata-rata tutupan native akhir `323,5064`, puncak invasi `48,9559`.
- **Terumbu Karang** (`invader_establishment`): rata-rata tutupan native akhir `343,6426`, puncak invasi `47,1912`.
- **Hutan Pesisir** (`invaded_node_area`): rata-rata biomassa native akhir `402,7546`, puncak invasi `51,1068`.

Pada ensemble *Common Random Numbers* (`32` sentinel × `128` replikasi × `8` strategi = `32.768` evaluasi, [s51_crn_ci95.csv](../../outputs/day010j/s51_crn_ci95.csv) & [s52_crn_paired_contrasts.csv](../../outputs/day010j/s52_crn_paired_contrasts.csv)), strategi `B3_EarlyRemoval` dan `B7_Integrated` konsisten menurunkan indeks invasi secara signifikan terhadap `B0_NoAction` (mis. `SN01`: `B0 = 298,3878` vs `B3 = 2,5968` dan `B7 = 8,4668`), sementara `SN31` (kontrol nol introduksi) mencatat kontras `0,0000` di seluruh strategi.

---

## 6. Audit Visual & Keluaran Kanonis (`S57`–`S64`)

**HASIL**: Dari [s62_gallery_audit.csv](../../outputs/day010j/s62_gallery_audit.csv) dan [results.json](../../outputs/day010j/results.json):
- Total berkas keluaran: `17.718` (`16.532` CSV senilai `10.782.528` byte + `1.184` SVG senilai `3.921.738` byte + `atlas_index.html` + `results.json`).
- Audit XML galeri SVG: `svg_count = 1184`, `bad_xml = 0`, `max_svg_bytes = 7965` (`<= 15 KB`), `broken_links = 0`.
- `vacuous_flags = []` (nol indikator hampa).

---

## 7. Ringkasan Kriteria Evaluasi (`c1`–`c17`)

| Kriteria Evaluasi | Status | Bukti & Nilai Terukur |
| :--- | :---: | :--- |
| `c1` Baseline 16 peran + 128 entitas `day010i` & upscale 64 entitas → 192 | `tercapai` | `192` entitas (`48`/ekosistem), `16` peran |
| `c2` 4 ekosistem sintetis terhubung dengan benchmark khusus | `tercapai` | `MANGROVE`, `SEAGRASS`, `CORAL`, `COASTAL_FOREST` (`S47`) |
| `c3` Horison 128 langkah waktu | `tercapai` | `STEPS = 128` di Rust & Python |
| `c4` Kontrol nol introduksi bersih (`SN31` / `S15`) | `tercapai` | `zero_inv = 0.0000`, kontras CRN `0.0000` |
| `c5` 8 strategi biosekuriti terukur biaya & dampaknya | `tercapai` | `B0`..`B7` teraudit di `S46` & `S40` |
| `c6` Dampak non-target terukur pada pembersihan dini | `tercapai` | `B3_EarlyRemoval`: `mean_nontarget = 9.2268` |
| `c7` Surveilans dini mempercepat langkah deteksi | `tercapai` | `B0 = 70.7672` vs `B3 = 52.1032` / `B6 = 52.1071` |
| `c8` Penyekatan koridor menurunkan probabilitas kemapanan | `tercapai` | `B4 = 0.7149`, `B7 = 0.7036` vs `B0 = 0.7519` |
| `c9` Penguatan resistensi habitat meningkatkan ketahanan native | `tercapai` | `B5_HabitatResist`: `mean_native_impact = 371.8217` |
| `c10` Sweep faktorial `16.384` skenario lengkap | `tercapai` | `16.384` berkas `scenarios/sc_*.csv` |
| `c11` Ensemble CRN `32 × 128 × 8 = 32.768` evaluasi + CI95 | `tercapai` | `S50`–`S52` terisi penuh |
| `c12` Analisis sensitivitas konektivitas, surveilans, & latensi | `tercapai` | `S53`–`S55` terisi |
| `c13` `>= 1.152` SVG valid XML tanpa tautan rusak (`<= 15 KB`) | `tercapai` | `1.184` SVG, `bad_xml = 0`, `max = 7965 B` |
| `c14` Paritas worker `1/2/4` & determinisme pengulangan | `tercapai` | `234f0ecefd9b6689` (`parity_ok = true`, `repeat_ok = true`) |
| `c15` Nol `vacuous_flags` | `tercapai` | `vacuous_flags = []` |
| `c16` Implementasi ganda independen (Rust + Python stdlib saja) | `tercapai` | `4.652` baris Rust, `3.025` baris Python |
| `c17` Paritas byte 100% lintas bahasa (`17.717` berkas non-metadata) | `tercapai` | `parity_proof.json`: `byte_identical = true` |

---

## 8. Keterbatasan & Batas Model

**BATAS MODEL**:
- Seluruh parameter introduksi, daya saing, deteksi, dan biaya biosekuriti adalah **sintetis**; tidak boleh ditafsirkan sebagai kalibrasi lapangan spesies atau ekosistem nyata.
- Interaksi antar-entitas diagregasi pada tingkat kohort dalam 4 simpul ekosistem, bukan simulasi spasial berbasis sel 2D beresolusi tinggi.
- Eksekusi Python stdlib murni memerlukan ~`300 s` (`300,0628 s`) karena loop numerik *fixed-point* murni tanpa C-extension eksternal, jauh lebih lambat dibanding Rust (`10,1880 s`), namun tetap identik byte demi byte.

---

## 9. Konsep Utama yang Dipakai (16 Konsep)

1. **Biosekuriti Invasi Sintetis**: Pemodelan eksperimental jalur masuk, deteksi tertunda, penyebaran lintas habitat, dan intervensi pengendalian propagul invasif.
2. **Aritmetika Fixed-Point Deterministik**: Representasi `i64` berskala `10_000` dengan pembulatan *round-half-away-from-zero* untuk menghilangkan perbedaan floating-point antar bahasa.
3. **PRNG SplitMix64**: Pembangkit bilangan acak deterministik 64-bit berbasis *seed* eksplisit agar urutan acak di Rust dan Python identik.
4. **Registri Peran Kanonis (16 Peran)**: Pemetaan peran fungsional ekologis (`R00`–`R15`) yang berakar dari baseline `fish`/`shark` `day008b`.
5. **Upscale Kohort Terstruktur (192 Entitas)**: Perluasan 128 entitas baseline `day010i` dengan 64 entitas baru tanpa mengubah ID atau ekosistem rumah entitas lama.
6. **Jaringan Metapopulasi 4 Ekosistem**: Pengaitan `MANGROVE`, `SEAGRASS`, `CORAL`, dan `COASTAL_FOREST` melalui matriks konektivitas koridor.
7. **Deteksi Tertunda & Surveilans**: Pemodelan probabilitas deteksi kumulatif berbasis cakupan pengawasan (`surv`) dan pertumbuhan populasi invasif.
8. **Latensi Respons Operasional**: Jeda langkah waktu antara momen deteksi dan aktifnya tindakan karantina atau pembersihan.
9. **Dampak Non-Target (`nontarget_impact`)**: Kuantifikasi efek samping ekologis dari tindakan pembersihan agresif (`B3_EarlyRemoval`) terhadap kohort native.
10. **Penyekatan Koridor (`CorridorClamp`)**: Strategi pembatasan aliran propagul antarekosistem untuk menekan laju invasi sekunder.
11. **Resistensi Habitat (`HabitatResist`)**: Penguatan kapasitas penyangga biomassa native terhadap tekanan kolonisasi invasif.
12. **Desain Faktorial Penuh (`16.384` Skenario)**: Eksplorasi sistematis kombinasi pola introduksi, lingkungan, konektivitas, surveilans, latensi, dan strategi.
13. **Common Random Numbers (CRN)**: Penguncian *seed* replikasi lintas 8 strategi pada 32 sentinel (`32.768` evaluasi) untuk mengurangi varians kontras berpasangan.
14. **Worker Pool Deterministik**: Eksekusi paralel berurutan tetap (*seed* per indeks skenario) sehingga hasil `WORKERS=1/2/4` identik bit demi bit.
15. **Paritas Byte Lintas Bahasa**: Verifikasi SHA-256 penuh terhadap `17.717` berkas CSV, trace, HTML, dan SVG antara Rust dan Python.
16. **Audit Anti-Hampa (`vacuous_flags`)**: Pemeriksaan otomatis terhadap keluaran konstan, jenuh, XML rusak, atau tautan galeri terputus.

---

## 10. Artefak & Cara Menjalankan Ulang

- **Rust**: `cd projects/rust/day010j_invasion_biosecurity_atlas_rust && cargo test --offline && cargo build --release --offline && WORKERS=4 OUT_DIR=../../../outputs/day010j ./target/release/invasion_biosecurity_atlas run`
- **Python**: `cd projects/python/day010j_invasion_biosecurity_atlas_python && ../../../.venv/bin/python -m unittest test_day010j.py && WORKERS=4 OUT_DIR=/tmp/day010j_full_py ../../../.venv/bin/python main.py run`
- **Bukti Paritas**: [outputs/day010j/parity_proof.json](../../outputs/day010j/parity_proof.json)

---

## 11. Daftar Cek Kepatuhan

- [x] `16` peran kanonis dan `128` entitas `day010i` dipertahankan utuh; `64` entitas baru ditambahkan (`192` total).
- [x] `4` ekosistem sintetis, `128` langkah, `8` strategi biosekuriti, `16.384` skenario, `32 × 128 × 8` CRN, `1.184` SVG valid XML.
- [x] Implementasi independen Rust dan Python (stdlib saja), diuji penuh dan identik 100% byte demi byte (`17.717` berkas).
- [x] Benchmark 3× run (`benchmark_rust.json`, `benchmark_python.json`) & paritas worker `1/2/4` tercatat.
