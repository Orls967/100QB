# SPEC — Hutong (`day022b`, S47, Go 1.22+)

- **Nomor Hari/Sesi:** `day022b`
- **Nama Proyek:** Hutong (`S47` — Keselamatan kebakaran kota padat: gang sempit, akses pemadam, air, dan evakuasi)
- **Jenis / Skala:** `sim` / `11e15`
- **Bahasa:** Go `1.22+` (library standar saja; `0` dependensi eksternal)
- **Versi Standar:** `847d6f922062ab9993bedfa433ff71d7e8feba8ebd05a0beb97f20c3fcdb9b56`
- **Tanggal WITA:** `2026-12-11`
- **Lingkup Sintetis:** Seluruh entitas, bahan bangunan, lebar gang, hidran, tangki air, jadwal evakuasi, parameter distribusi, dan hasil adalah **asumsi model sintetis** (`data_source: "synthetic"`, `seed = 2026121147`), bukan data kebakaran, standar bangunan, atau kebijakan pemadam dunia nyata.

---

## 1. Unit Akuntansi dan Tiga Neraca Independen

Unit diskret sintetis (bilangan bulat `int64`): `building-unit`, `water-unit`, `resident-unit`; `tick` adalah langkah abstrak selama 630 tick (3 musim kebakaran sintetis × 210 tick).

1. **Neraca Bangunan** (tiap suku dihitung dari prosesnya sendiri):
   `initial_intact_building_unit = final_intact_building_unit + burning_final_building_unit + burned_out_building_unit + extinguished_building_unit`
2. **Neraca Air**:
   `initial_water_unit + refill_unit = used_water_unit + leak_lost_water_unit + final_water_unit`
3. **Neraca Penghuni** (transfer internal antar-tempat-berlindung tidak dihitung ganda):
   `exposed_resident_unit = evacuated_resident_unit + trapped_resident_unit + unharmed_in_place_unit`

---

## 2. Topologi 30 Ekosistem × 34 Entitas = 1.020 Entitas & 330 Peran

- **4 Ekosistem Awal Terkunci:** `OldAlleys`, `TimberRows`, `MarketLanes`, `CourtyardHomes`.
- **26 Komponen Sintetis Terkunci:** `FireStations`, `HydrantNetworks`, `WaterTanks`, `LaneWardens`, `AlleyGates`, `RoofCommons`, `StorageYards`, `CookingStalls`, `ElectricalPanels`, `NightWatches`, `VolunteerBrigades`, `EvacuationRoutes`, `ClinicPosts`, `SchoolShelters`, `TempleCourts`, `CanalIntakes`, `FirebreakWalls`, `InspectionDesks`, `DispatchCenters`, `AlarmBells`, `RepairGuilds`, `InsuranceMutuals`, `DemolitionCrews`, `LandlordAssociations`, `TenantCommittees`, `SmokeWatchers`.
- **1.020 Entitas:** `ENT_0000` s.d. `ENT_1019` (`30 × 34`), dibagi ke 10 klaster spasial (`CLU_0`..`CLU_9`).
- **330 Peran:** `22` fungsi kebakaran kota × `15` tingkat/varian peran.
- **Graf Eksplisit:** `RouteMatrix` menyimpan rute berarah (`lane_adjacent`, `shared_roof`, `water_link`, `dispatch_route`, `evacuation_route`) serta `no_process_route` untuk pasangan tanpa jalur proses; pasangan tanpa jalur tetap dievaluasi pada `EvaluateAllPairs` (1.039.380 pasangan berarah per skenario).

---

## 3. Lima Mekanisme Inti (Go 1.22+)

1. `SpreadFireAcrossLanes` (`internal/fire`): penjalaran api antar-bangunan tetangga menurut kepadatan, kategori bahan, lebar gang, angin, sekat api (`POL_3`), inspeksi listrik (`POL_5`), dan atap tahan api (`POL_7`), ditambah lompatan percikan berekor berat.
2. `DispatchAndReachFire` (`internal/access`): pemilihan prioritas regu (`RULE_0`..`RULE_5`), waktu tempuh gamma melintasi gang sempit, hambatan pasar/gerbang (`POL_1`), alarm palsu jaga malam (`POL_4`), dan konflik jalur evakuasi (`POL_6`).
3. `DrawWaterAndSuppress` (`internal/water`): penarikan air dari hidran, tangki komunal (`POL_2`), dan intake kanal; pemadaman berhasil bila debit suplai melampaui ambang intensitas nyala lokal.
4. `EvacuateResidents` (`internal/evacuation`): perpindahan penghuni terpapar ke sekolah/kuil/klinik melalui gang yang tersisa; penghuni yang terhalang api atau macet dicatat sebagai `trapped_resident_unit`.
5. `EvaluateAllPairs` (`internal/pairs`): evaluasi seluruh `1.039.380` pasangan berarah dengan bitmap `[]uint64` terpraalokasi (`loop_allocs = 0`), derau deterministik `PairNoise(i, j, scenarioID)`, sensitivitas atribut entitas, dan deteksi lubang `(holeI, holeJ)`.

---

## 4. Grid Skenario 97.200 & 9 Kebijakan

Grid 6-sumbu (`9 × 5 × 4 × 6 × 10 × 9 = 97.200` skenario):
- **9 Rezim Penyulutan (`IGN_0`–`IGN_8`):** rendah stabil; sedang stabil; puncak jam memasak; musim kering; festival/pasar malam; berekor kanan; pola mingguan; pergeseran tren; penyulutan berkorelasi pada satu klaster kelistrikan.
- **5 Rezim Angin & Penjalaran (`WND_0`–`WND_4`):** tenang; angin sedang; musiman kencang; lompatan percikan berekor panjang; angin berkorelasi pada satu koridor gang.
- **4 Kelas Kepadatan & Kapasitas (`CAP_0`–`CAP_3`):** rendah-renggang, sedang-campuran, padat-kayu, sangat-padat-gang-sempit.
- **6 Aturan Pengiriman & Prioritas (`RULE_0`–`RULE_5`):** terdekat, kepadatan tertinggi, beban penghuni tertinggi, dekat hidran, hibrida risiko-evakuasi, giliran klaster.
- **10 Rezim Gangguan (`D0`–`D9`):** `D0` dasar; `D1` gang pasar tertutup; `D2` tekanan hidran jatuh; `D3` hujan musiman & banjir gang; `D4` listrik padam & gagal deteksi; `D5` angin kencang berkepanjangan; `D6` regu terpecah dua fokus; `D7` festival malam & arus evakuasi padat; `D8` tangki komunal bocor; `D9` guncangan majemuk.
- **9 Kebijakan (`POL_0`–`POL_8`):**
  - `POL_0`: Dasar (tanpa intervensi tambahan).
  - `POL_1`: Pelebaran akses gang & pembatasan lapak pasar (`lane_access_clearance`).
  - `POL_2`: Tangki air komunal bertekanan di persimpangan gang (`communal_pressure_tanks`).
  - `POL_3`: Pembongkaran selektif & dinding sekat api (`targeted_firebreak_demolition`).
  - `POL_4`: Jaga malam & lonceng deteksi dini (`night_watch_early_alarm`).
  - `POL_5`: Inspeksi panel listrik & pengurangan bahan bakar (`electrical_fuel_inspection`).
  - `POL_6`: Prioritas penuh jalur evakuasi di atas akses mobil pemadam (`evacuation_first_corridor`).
  - `POL_7`: Pelapisan atap tahan percikan (`roof_spark_retrofit`).
  - `POL_8`: Paket terpadu gang-air-sekat (`integrated_alley_package`).

---

## 5. Hipotesis Terkunci (`H1`–`H3`), Interaksi, dan Plasebo

Koreksi multiplisitas Bonferroni untuk `m = 18` uji utama: `z_crit = NormalInvCdf(1 - 0.05 / (2 * 18)) = 2.9912817...` (dihitung penuh oleh fungsi Acklam di `internal/stats`).

1. `H1_POL1_LaneAccessRevenue`: Pembukaan paksa jalur gang (`POL_1`) menurunkan `dispatch_delay_ticks` ≥ `8%` dibanding `POL_0` sekaligus menaikkan `market_stall_disruption_ratio` ≥ `5%` (`|t| >= z_crit`).
2. `H2_POL2_TankLeak`: Tangki air komunal (`POL_2`) menurunkan `water_shortage_ratio` ≥ `10%` dibanding `POL_0` sekaligus menaikkan `water_leak_ratio` ≥ `3%` (`|t| >= z_crit`).
3. `H3_POL3_FirebreakDensityReversal` *(pembalikan tanda menurut kepadatan)*: Pembongkaran/sekat api (`POL_3`) menurunkan `total_building_loss_ratio` (terbakar + dibongkar) ≥ `6%` pada kuartil kepadatan tertinggi (`CAP_3`/kepadatan atas), tetapi **menaikkan** `total_building_loss_ratio` ≥ `2%` pada kuartil kepadatan terendah (`CAP_0`/kepadatan bawah) karena pembongkaran membuang lebih banyak bangunan dibanding api yang jarang menjalar (`|t| >= z_crit` di kedua kuartil dengan tanda berlawanan).
4. **Interaksi `POL_1 × POL_6`:** Mengukur selisih efek gabungan akses gang + prioritas evakuasi dibanding penjumlahan efek tunggal (`|t| >= z_crit`).
5. **Kontrol Negatif Plasebo:** Pelabelan semu `POL_0_PLAC` identik parameter dengan `POL_0` menggunakan urutan konsumsi PRNG identik; efek selisih `<= z_crit` (`|t| < z_crit`).

---

## 6. Lima Belas Kriteria Evaluasi (`C01`–`C15`)

Semua status (`tercapai`, `sebagian`, `belum tercapai`, `hampa`) dihitung dari nilai terukur oleh `EvaluateCriteria` tanpa literal boolean:

- `C01`: Konservasi 3 neraca independen (residu bangunan, air, penghuni `== 0`).
- `C02`: Pencacahan semua-pasangan (`1.039.380` pasangan, `self_pairs == 0`, `missing_pairs == 0`, `hole_detected == true`).
- `C03`: Sensitivitas atribut & derau pasangan (`attr_sensitivity > 0` dan `pair_noise_std > 0`).
- `C04`: Determinisme 2× full run identik (`run1_hash == run2_hash == det_csv_fnv1a`).
- `C05`: Paritas multi-worker (`1`, `2`, `4`, `8` worker menghasilkan hash CSV mode small identik).
- `C06`: Delapan tuas kebijakan hidup (`8/8` kebijakan `POL_1`–`POL_8` mengubah metrik nyata di luar `SE`).
- `C07`: Hipotesis H1, H2, dan H3 pembalikan tanda kepadatan terbukti dengan `|t| >= z_crit`.
- `C08`: Interaksi `POL_1 × POL_6` & kontrol negatif plasebo (`|t_plac| < z_crit`, tidak `hampa`).
- `C09`: Kekhasan 30 ekosistem (`30/30` benchmark kontrol unik dan konsisten).
- `C10`: Kelengkapan keluaran (`97.200` baris CSV, `>= 6.555` SVG pada `>= 6` tipe, `>= 127.020` entri manifest, `23.040` rekaman trace sentinel, semua skrip verifikasi lulus).
- `C11`: Uji alokasi nol (`loop_allocs == 0`) & jaminan tidak ada kolom konstan tak terduga.
- `C12`: Detektor kondisi `hampa` (`3/3` probe pemicu terdeteksi).
- `C13`: Verifikasi `trace_sentinel_022b.csv.gz` (jumlah baris & kecocokan FNV-1a/neraca).
- `C14`: Uji fixture hitung-tangan (`3/3` skenario kecil cocok dengan toleransi `1e-9`).
- `C15`: Portabilitas compiler (`-gcflags="all=-N -l"` cocok dengan biner standar pada mode small) & volume logika produksi (`logic_lines_non_catalog >= 3.071` tanpa `*_test.go`).
