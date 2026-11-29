# Spesifikasi Kanonis `day010j` — Atlas Biosekuriti Invasi Kepulauan Nawasagara

> **Ruang Lingkup Sintetis**: **Atlas Biosekuriti Invasi Kepulauan Nawasagara** (`4` ekosistem terhubung, `16` peran kanonis dari `day010i`, `192` entitas-kohort = `128` baseline `10i` + `64` tambahan, `128` langkah waktu) adalah model komputasi **sintetis** untuk studi deteksi, penyebaran, dan pengendalian invasi biologis. Model ini tidak mewakili lokasi nyata atau prediksi ekologi lapangan.

## 1. Representasi Fixed-Point & RNG Lintas Bahasa

- **Skala Fixed-Point**: `FP_SCALE = 10_000` (`1.0000` = `10_000` unit basis integer bertanda 64-bit).
- **Aturan Pembulatan**: `fp_mul_div(a, b, d)` memakai pembagian bulat menuju nol (`trunc_div`) dengan fast-path `|a|, |b| < 1_000_000_000` dan fallback 128-bit (`i128` di Rust, `int` presisi arbitrer di Python).
- **RNG**: `SplitMix64` + `Xoshiro256++` (`MASTER_SEED = 2026112902`), dengan vektor uji referensi lintas bahasa pada `selftest`.
- **Format Angka & CSV**: `fmt_fp4(v)` memformat tepat 4 angka desimal; `fmt_fp2(v)` memformat 2 angka desimal untuk label SVG.

## 2. Preservasi Baseline `day010i` & Upscale `192` Entitas

- **16 Peran Kanonis (`R00`–`R15`)**: Identik dengan `day010i` (`PRODUCER`..`NUTRIENT_TRANSPORTER`), dengan `PREY` (ikan) dan `PREDATOR` (hiu) mempertahankan baseline `day008b_wator_cpp`.
- **128 Entitas Baseline (`ENT_000`–`ENT_127`)**: Mempertahankan `id`, `code`, `role_id`, `home_eco`, dan `jobdesk` dari `day010i` dengan atribut `status = "native"`.
- **64 Entitas Tambahan (`ENT_128`–`ENT_191`)**: `16` entitas baru per ekosistem (`48` total per ekosistem), terdiri dari kohort tambahan *native* dan kohort *introduced* (spesies invasif sintetis dengan atribut `status = "introduced"`, `vulnerability_fp`, `detection_rate_fp`, dan `local_status`). Status invasi adalah **atribut entitas**, bukan peran baru.

## 3. Empat Ekosistem Sintetis & Metrik Khusus

| ID | Kode | Fokus Invasi Sintetis | Metrik Sasaran Utama |
|---|---|---|---|
| `0` | `MANGROVE` | Pengganggu propagul & muara | `invasion_spread`, `native_propagule_recruit`, `nursery_bio_loss`, `detection_lag` |
| `1` | `SEAGRASS` | Kompetitor produsen di padang lamun | `expansion_speed`, `surviving_seagrass_cover`, `grazing_comp_pressure` |
| `2` | `CORAL` | Grazer/bioeroder invasi di terumbu | `invader_establishment`, `affected_coral_cover`, `local_control_ratio` |
| `3` | `COASTAL_FOREST` | Hama/kompetitor di hutan pesisir | `invaded_node_area`, `seedling_recruit_impact`, `interpatch_spread` |

## 4. Grid Faktorial (`16.384` Skenario) & Ensemble CRN (`32 × 128`)

- `8` pola introduksi (`P0..P7`) × `4` rezim lingkungan (`V0..V3`) × `4` konektivitas (`C0..C3`) × `4` cakupan surveilans (`U0..U3`) × `4` waktu respons (`L0..L3`) × `8` strategi biosekuriti (`B0..B7`) = **`16.384` skenario**, masing-masing **`128` langkah**.
- Ensemble CRN: `32` sentinel × `128` replikasi × `8` strategi = `32.768` evaluasi berpasangan.
- Keluaran: `16.384` CSV skenario, `64` trace sentinel, ringkasan/benchmark per ekosistem, `1.184` SVG valid XML (`<= 15 KB`), galeri HTML, dan `results.json` (`>= 17.500` berkas total).
