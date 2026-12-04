# SPEC.md — Stoa (`day016b_stoa_cpp`, Konsep S08, Skala 11e15)

## 1. Ruang Lingkup & Penyangkalan Sintetis

Proyek **Stoa** (`day016b_stoa_cpp`) adalah simulasi federasi pinjam-antar perpustakaan **100% sintetis** dalam bahasa C++20. Seluruh perpustakaan, judul, anggota, parameter keausan, drift katalog, benchmark, dan keluaran adalah konstruksi matematis sintetis; **bukan** data dunia nyata dan **bukan** nasihat pengelolaan perpustakaan atau kebijakan publik.

Pembeda dari proyek lain di repo:
- `16a Cursus`: pos relai hub-spoke dengan paket yang bergerak antar-simpul.
- `15e Epidosis`: bank benih dengan viabilitas dan regenerasi.
- `15f Kleroterion`: penjatahan acak.
- `16b Stoa`: **satu salinan fisik buku yang dipinjam bergantian, antrean tahanan (*hold queue*) dengan waktu tunggu, katalog bersama yang mengalami drift (menghasilkan salinan hantu), dan keausan eksponensial yang menurunkan kondisi salinan setiap kali dipinjam hingga ditarik atau hilang.**

## 2. Skala 11e15 (Terkunci oleh SIM-10)

| Besaran | Nilai Terkunci |
|---|---|
| Entitas | `1.020` (`ENT_0000`–`ENT_1019`) |
| Peran kanonis | `330` (`22` keluarga × `15` peran, tiap peran `>= 3` entitas) |
| Ekosistem | `30` (`34` entitas per ekosistem) |
| Langkah waktu | `630` |
| Tahap | `165` (`S001`–`S165`, kelompok A–H) |
| Pasangan berarah per skenario | `1.039.380` (`1020 × 1019`, `self_pairs == 0`) |
| Skenario faktorial | `97.200` (`10 × 9 × 5 × 4 × 6 × 9`) |
| Kriteria a priori | `15` (`C01`–`C15`) |
| SVG | `>= 6.555` berkas valid XML, `<= 15.360` byte, `>= 6` jenis grafik |
| Entri manifest logis | `>= 105.470` |
| Baris logika C++ | `>= 2.775` |

## 3. Grid Faktorial (97.200 Skenario)

1. **10 Profil Gangguan (`D0`–`D9`)**:
   - `D0_Nominal`: baseline tanpa gangguan ekstra
   - `D1_WarehouseFlood`: banjir gudang (kehilangan kondisi & salinan lokal)
   - `D2_ExamSurge`: lonjakan musim ujian (permintaan naik 1.45×)
   - `D3_BudgetCut`: pemotongan anggaran (kapasitas & pembelian turun)
   - `D4_CatalogSyncError`: galat sinkron katalog (drift 2.2×)
   - `D5_MoldInfestation`: infestasi jamur (laju keausan naik 1.6×)
   - `D6_CourierDisruption`: gangguan kurir (tunda pinjam-antar & kapasitas kurir turun)
   - `D7_EpidemicClosure`: penutupan wabah (penutupan parsial entitas & antrean menumpuk)
   - `D8_MassLoss`: kehilangan massal salinan
   - `D9_ArchiveFire`: kebakaran ruang arsip (kerusakan berat pada koleksi langka/arsip)
2. **9 Rezim Permintaan Zipf (`Z0`–`Z8`)**: eksponen Zipf `alpha ∈ {0.65, 0.80, 0.95, 1.10, 1.25, 1.40, 1.55, 1.70, 1.85}` (ekor berat bervariasi; tidak seragam).
3. **5 Rezim Keausan (`W0`–`W4`)**: laju keausan dasar `lambda_wear ∈ {0.018, 0.028, 0.042, 0.060, 0.085}`.
4. **4 Level Kapasitas (`CAP0`–`CAP3`)**: pengali kapasitas sirkulasi & kurir `{0.65, 0.85, 1.05, 1.30}`.
5. **6 Aturan Antrean / Pinjam-Antar (`R0`–`R5`)**:
   - `R0_FIFO`: urutan datang pertama dilayani pertama
   - `R1_ShortestWait`: prioritas waktu tunggu terpendek / jarak lokal terdekat
   - `R2_LocalFirst`: utamakan pemenuhan lokal sebelum pinjam-antar
   - `R3_RarityPriority`: prioritas judul langka dengan salinan fisik tersisa sedikit
   - `R4_SchoolCommunityBatch`: pengelompokan tahanan kolektif sekolah/komunitas
   - `R5_AdaptiveInterlibrary`: penyeimbangan beban dinamis antar-ekosistem
6. **9 Kebijakan (`POL_0`–`POL_8`)** — seluruh 8 intervensi harus hidup (mengubah parameter nyata):
   - `POL_0_Control`: kontrol dasar.
   - `POL_1_FrequentCatalogSync`: interval sinkronisasi katalog dipercepat (`sync_period` turun dari `30` ke `6` langkah) -> menurunkan `phantom_hold_ratio`.
   - `POL_2_ShorterLoanPeriod`: masa pinjam diperpendek (`loan_days_factor = 0.60`, dari 14 ke ~8 langkah) -> **trade-off non-monoton**: menaikkan perputaran & `filled_ratio`, tetapi menaikkan keausan per langkah (`damage_loss_ratio`) dan biaya penanganan (`handling_cost_idx`).
   - `POL_3_PreventiveBindingRepair`: perbaikan dan penjilidan preventif (`wear_mult = 0.62`, pemulihan kondisi `+0.08` saat inspeksi) -> menurunkan `damage_loss_ratio`.
   - `POL_4_FrequentInterlibraryCourier`: rute kurir antar-perpustakaan lebih sering (`courier_cap_mult = 1.45`, `interlib_delay_mult = 0.68`) -> menaikkan `filled_interlibrary` dan menurunkan `wait_mean`.
   - `POL_5_PopularTitleCopies`: pembelian salinan tambahan judul populer (tier atas Zipf mendapat `+0.35` pengali stok fisik) -> menaikkan `filled_ratio` dan menurunkan `wait_mean`.
   - `POL_6_MemberLoanCap`: batas pinjam per anggota (`demand_cap_mult = 0.84`, menekan permintaan berlebih pada judul populer) -> menurunkan `wait_mean` dan `damage_loss_ratio`, namun sedikit menurunkan volume mentah.
   - `POL_7_CollectivePrebooking`: pra-pemesanan kolektif sekolah/komunitas (menurunkan `rejection_prob` sebesar `0.30` & memberi prioritas batch pada antrean) -> menaikkan `filled_ratio`.
   - `POL_8_BalancedPackage`: paket seimbang (kombinasi moderat `POL_1` 0.5× + `POL_3` 0.5× + `POL_4` 0.5× + biaya koordinasi paket) -> kompetitif tanpa otomatis terbaik di seluruh metrik.

## 4. Mekanisme Inti (Nama Fungsi C++ Nyata — SIM-14)

1. **Antrean Tahanan & Waktu Tunggu**:
   - `stoa::HoldQueue::enqueue_request(...)`: memasukkan permintaan pinjam berprioritas ke antrean tahanan per tier judul (kapasitas berbatas tanpa alokasi heap).
   - `stoa::HoldQueue::advance_and_dispatch(...)`: memajukan umur antrean setiap langkah, melepas permintaan yang melampaui batas tunggu (`rejected`), dan melayani antrean sesuai aturan `R0`–`R5`.
2. **Keausan Eksponensial & Penarikan Salinan**:
   - `stoa::WearEngine::apply_loan_wear(...)`: menurunkan `condition ∈ [0, 1]` secara eksponensial `c_next = c * exp(-lambda_eff)` setiap pinjaman selesai.
   - `stoa::WearEngine::should_withdraw(...)`: menarik salinan bila `condition < withdraw_threshold` atau rusak/hilang akibat gangguan (`failed_damaged_or_lost`).
3. **Drift Katalog Bersama & Salinan Hantu**:
   - `stoa::CatalogSync::apply_drift_step(...)`: memodelkan kesalahan katalog sebagai jalan acak (*random walk*) terikat antar-sinkronisasi.
   - `stoa::CatalogSync::reconcile_sync(...)`: mengoreksi drift saat jadwal sinkronisasi tiba; selisih positif menghasilkan `phantom_hits` (tercatat di katalog, tidak ada fisik, **tidak boleh** mengisi permintaan).
4. **Distribusi Permintaan Zipf**:
   - `stoa::ZipfSampler::sample_title(...)`: membangkitkan permintaan judul berdistribusi Zipf ekor berat menggunakan transformasi deterministik buatan sendiri (`xoshiro256++`).

## 5. Neraca Integer Teraudit

Dalam unit **salinan-pinjam** (*loan-copy unit*):
```
requested = filled_local + filled_interlibrary + queued_end + rejected + failed_damaged_or_lost
```
Setiap komponen dihitung independen; residu `|requested - sum| == 0` wajib berlaku pada setiap skenario dan setiap ekosistem. `phantom_hits` dicatat terpisah dan tidak pernah dihitung sebagai `filled_local` maupun `filled_interlibrary`.

## 6. 30 Ekosistem (`E00`–`E29`, 34 Entitas Masing-Masing)

`E00_PublicLibraries`, `E01_SchoolShelves`, `E02_ArchiveRooms`, `E03_MobileLibraries`, `E04_UniversityLibraries`, `E05_LawLibraries`, `E06_MedicalLibraries`, `E07_CommunityReadingRooms`, `E08_PrisonLibraries`, `E09_HospitalLibraries`, `E10_RuralBookmobiles`, `E11_IslandDropBoxes`, `E12_CatalogHubs`, `E13_DigitizationLabs`, `E14_BindingWorkshops`, `E15_ConservationLabs`, `E16_CourierPools`, `E17_ReturnSortingCenters`, `E18_AcquisitionDesks`, `E19_RareBookVaults`, `E20_TextbookPools`, `E21_ChildrenCorners`, `E22_LanguageCollections`, `E23_MuseumLibraries`, `E24_CorporateLibraries`, `E25_PublisherDonations`, `E26_BookSwapBoxes`, `E27_DisasterRecoveryTeams`, `E28_AccessibilityCollections`, `E29_MembershipDesks`.

Tiap ekosistem memiliki profil kapasitas, laju keausan, bentuk Zipf, frekuensi drift katalog, dan benchmark kontrol sendiri.

## 7. Hipotesis, Lantai Statistik, dan 15 Kriteria

- **Lantai Statistik (SIM-08)**: `se >= 1e-6`; klaim signifikan mensyaratkan `|t| >= 3.0`; `|t| > 1e3` atau `|d| > 50` ditandai `hampa`.
- **Tiga Hipotesis Tunggal + Trade-Off + Plasebo**:
  1. `H1`: `POL_1` menurunkan `phantom_hold_ratio` vs `POL_0` (`t <= -3.0`; falsifier: `t > -3.0` atau arah berbalik).
  2. `H2`: `POL_3` menurunkan `damage_loss_ratio` vs `POL_0` (`t <= -3.0`; falsifier: `t > -3.0` atau arah berbalik).
  3. `H3` (Trade-off ganda `POL_2`): `POL_2` menaikkan `filled_ratio` (`t >= 3.0`) **dan** menaikkan `damage_loss_ratio` (`t >= 3.0`); keduanya harus terpenuhi.
  4. `Placebo` (SIM-13): kebijakan plasebo memakai aliran PRNG identik kontrol (`selftest` memverifikasi identitas bit-demi-bit pada jalur label-nol).
- **15 Kriteria (`C01`–`C15`)**: sesuai standar SIM-01..SIM-15 dan CPP-01..CPP-07.
