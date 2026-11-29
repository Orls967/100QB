# Spesifikasi Kanonis `day010i` — Atlas Ekosistem Kepulauan Nawasagara

> **Ruang Lingkup Sintetis**: Kepulauan Nawasagara (`4` ekosistem terhubung, `16` peran kanonis, `128` entitas-kohort, `120` langkah waktu) adalah model komputasi **sintetis** untuk studi perbandingan strategi pengelolaan, dinamika trofik, migrasi, dan neraca massa/nutrien. Model ini tidak mewakili lokasi nyata dan bukan alat kalibrasi/prediksi ekologi lapangan.

## 1. Representasi Fixed-Point & RNG Lintas Bahasa

- **Skala Fixed-Point**: `FP_SCALE = 10_000` (`1.0000` = `10000` unit basis `int64`). Semua state biomassa, energi/nutrien, detritus, laju pertumbuhan, peluang interaksi, dan hasil agregat dihitung dengan aritmetika `int64` deterministik.
- **Aturan Pembulatan**: Perkalian dua nilai berskala `FP_SCALE` menggunakan pembagian bulat menuju nol (truncation) atau `fp_mul(a, b) = (a * b) / FP_SCALE` (dengan batas aman `|a|, |b| <= 3_000_000_000` agar `a * b` selalu muat di `int64` bertanda tanpa overflow).
- **RNG**: `SplitMix64` menginisialisasi `Xoshiro256++` (`MASTER_SEED = 20261129`).
  - Vektor uji referensi lintas bahasa (`SplitMix64(20261129)` dan `Xoshiro256pp(20261129)`): diverifikasi identik pada `selftest` di Go dan C++20.
- **Format Angka & CSV**: Nilai `int64` berskala `10_000` diformat deterministik menjadi tepat 4 angka desimal (`fmt_fp4`, mis. `12345` -> `"1.2345"`, `-500` -> `"-0.0500"`). Tidak ada ketergantungan pada urutan iterasi hash/map runtime atau `printf`/`strconv` float yang berbeda antar bahasa.

## 2. Empat Ekosistem Sintetis (`E0`–`E3`)

| ID | Kode | Nama | Benchmark Khusus | Metrik Sasaran Utama |
|---|---|---|---|---|
| `0` | `MANGROVE` | Muara mangrove | Fixture propagul & salinitas sintetis | `recruit_rate`, `habitat_persistence`, `nursery_biomass`, `recovery_steps` |
| `1` | `SEAGRASS` | Padang lamun | Neraca tutupan & konsumsi herbivora | `cover_stability`, `grazing_pressure`, `net_productivity`, `nutrient_sensitivity` |
| `2` | `CORAL` | Terumbu karang | Neraca karang–alga sintetis | `live_coral_cover`, `herbivore_ratio`, `regime_shift_margin` |
| `3` | `COASTAL_FOREST` | Hutan pesisir | Regenerasi seedling & penyebaran benih | `canopy_biomass`, `seedling_recruitment`, `drought_frag_response` |

## 3. Registri 16 Peran Kanonis (`R00`–`R15`) & Baseline Wa-Tor

Baseline dari `day008b_wator_cpp`:
- `R09` (`PREY`) mempertahankan semantik dasar **ikan Wa-Tor**: bereproduksi dengan laju dasar saat energi/biomassa mencukupi, mengonsumsi produsen/plankton, dan menjadi sumber energi utama bagi predator.
- `R12` (`PREDATOR`) mempertahankan semantik dasar **hiu Wa-Tor**: membutuhkan energi dari mangsa (`PREY`, `GRAZER`, `PLANKTIVORE`), mengalami mortalitas kelaparan bila energi rendah, dan bermigrasi antarekosistem.
- 14 peran lainnya memperluas model dua spesies Wa-Tor menjadi jaringan trofik, pembangun habitat, penyerbuk/penyebar benih, pengurai nutrien, dan pengangkut nutrien lintas ekosistem.

Daftar 16 peran: `PRODUCER (0)`, `HABITAT_BUILDER (1)`, `POLLINATOR (2)`, `SEED_DISPERSER (3)`, `GRAZER (4)`, `FILTER_FEEDER (5)`, `PLANKTIVORE (6)`, `DETRITIVORE (7)`, `DECOMPOSER (8)`, `PREY (9)`, `OMNIVORE (10)`, `MESOPREDATOR (11)`, `PREDATOR (12)`, `APEX_PREDATOR (13)`, `ECOSYSTEM_ENGINEER (14)`, `NUTRIENT_TRANSPORTER (15)`.

## 4. 128 Entitas-Kohort (`ENT_000`–`ENT_127`)

- Tepat `128` entitas-kohort unik, `32` entitas rumah per ekosistem (`ENT_000..031` di `E0`, `ENT_032..063` di `E1`, `ENT_064..095` di `E2`, `ENT_096..127` di `E3`).
- Setiap entitas memiliki tepat satu `role_id` (`0..15`, tidak berubah), satu `home_eco` (`0..3`, tidak berubah), dan `jobdesk` spesifik.
- Semua `16` peran digunakan di tingkat atlas.

## 5. Grid Faktorial (`15.360` Skenario) & Ensemble CRN (`32 × 128`)

- `8` profil gangguan (`D0..D7`) × `4` rezim lingkungan (`V0..V3`) × `5` strategi pengelolaan (`M0..M4`, anggaran setara `120.0` unit untuk `M1..M4`) × `4` tingkat konektivitas (`C0..C3`) × `3` tekanan panen (`H0..H2`) × `8` rezim populasi awal (`I0..I7`) = **`15.360` skenario**, masing-masing `120` langkah waktu.
- Ensemble CRN: `32` sentinel × `128` replikasi = `4.096` set guncangan × `5` strategi (`20.480` simulasi) untuk CI 95% dan kontras berpasangan `M1..M4 - M0`.
