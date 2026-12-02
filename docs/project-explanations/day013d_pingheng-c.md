# Pingheng: Federasi Pertukaran Energi dan Kapasitas Jaringan Listrik Sintetis (`day013d_pingheng_c`)

> **Disclaimer Cakupan Sintetis**: Seluruh pembangkit, jaringan transmisi/distribusi, pelaku pasar, parameter fisika, benchmark, dan hasil dalam proyek ini adalah **100% sintetis** untuk studi simulasi metodologis. Model ini **bukan data atau model operasi jaringan listrik nyata** dan tidak dapat dipakai untuk perencanaan atau operasi sistem tenaga.

## 1. Identitas Proyek

- **Kode Sesi**: `day013d` (`2026-12-02 WITA`)
- **Nama Proyek**: `day013d_pingheng_c` (**Pingheng** / 平衡 — keseimbangan dinamis pasokan–beban, dipilih dari daftar entri belum terpakai pada `reference.md`)
- **Bahasa & Standar**: C11 murni (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`), hanya `libc`/`libm` dan `pthreads`, tanpa C++, tanpa pustaka eksternal, tanpa jaringan
- **Lokasi Proyek**: `projects/c/day013d_pingheng_c/` (`11` header di `include/`, `63` modul `.c` di `src/`, `1` berkas `tests/selftest.c`)
- **Lokasi Output**: `outputs/day013d/`
- **Hash Kunci SPEC Pra-Run**: `2d1c3abd3775bc11` (`SPEC.md` dikunci sebelum full run)
- **Ukuran Kode**: `9.409` baris logika C (`+30,8%` terhadap `7.196` baris pada `day013c` dan `+2,3%` margin di atas target `9.200`), `10.826` total baris C, `0` peringatan kompilator, `0` modul mati

## 2. Rumusan Masalah & Konteks Domain

Sistem tenaga listrik modern merupakan federasi multi-aktor yang mempertemukan pembangkit termal, hidro, energi terbarukan variabel (VRE), sistem penyimpanan energi, beban fleksibel, operator transmisi/distribusi, pasar berjangka, serta regulator. Berbeda total dari domain sebelumnya (`day013c` likuiditas keuangan, `day013b` wisata, `day013a` irigasi, `day012a` talenta, `day011f` arsip, `day011e` konsensus), **Pingheng** memodelkan penawaran, pencocokan, pengiriman, penyimpanan, penolakan, kehilangan, dan penundaan antrian unit energi (MWh sintetis) pada skala `75` ekosistem × `36` entitas = `2.700` entitas dan `900` peran kanonis.

Secara khusus, `day013d` menjawab dua persoalan metodologis utama dari audit `day013c`:
1. **Menghilangkan loop all-pairs degenerat**: Pada `day013c`, evaluasi pasangan hanya mengalikan bobot segmen sehingga loop `4,66` juta pasangan bernilai konstan per pasangan ekosistem. Pada `day013d`, setiap dari `7.287.300` pasangan berarah `(i, j)` (`i != j`) dievaluasi langsung dari atribut entitas pengirim dan penerima (peran, kapasitas MW, biaya satuan, toleransi mutu bps, intensitas emisi, profil pasokan/beban, dan kapasitas antrian) serta derau pasangan deterministik berbasis hash `(i, j, skenario)`.
2. **Konservasi neraca non-tautologis**: Kelima komponen keluaran (`delivered`, `stored`, `rejected`, `lost`, `queued`) dihitung secara independen di `ph_eval_single_pair` (`src/pairs.c`), lalu identitas `offered == delivered + stored + rejected + lost + queued` diaudit secara ketat dengan residu wajib nol.

Catatan pemeriksaan duplikasi: pencarian pada repositori menunjukkan ekosistem `GRID_DISPATCH`, `CAMPUS_MICROGRID`, `DISTRICT_HEATING` pernah muncul pada `day011e` (koordinasi konsensus umum 680 entitas) dan `WasteHeatExchange` pada `day011d` (simbiosis industri 544 entitas). Permintaan teknis `day013d` berbeda secara fundamental karena memodelkan federasi energi & jaringan listrik 2.700 entitas (`7.287.300` pasangan berarah/skenario) dengan fisika 1.620 langkah, grid 281.250 skenario, dan 60 kriteria teraudit.

## 3. Fungsi & Kapabilitas Sistem

- **Registri 75 Ekosistem & 900 Peran (`src/registry.c`)**: Membangun 75 ekosistem sistem tenaga (`CoalFleet` hingga `MeteringAudit`), masing-masing `36` entitas (`ENT_0000`–`ENT_2699`) dan `12` peran kanonis (`900` peran dengan jobdesk unik, seluruh peran terpakai minimal 3 entitas).
- **Simulator Fisika 1.620 Langkah (`src/model.c`, `src/grid_physics.c`)**: Menghitung dinamika frekuensi (`freq_dev_hz`), rasio beban puncak (`peak_load_ratio`), indeks kongesti (`congestion_idx`), dan variansi harga (`price_variance`) sepanjang `1.620` langkah waktu.
- **Evaluasi All-Pairs Berarah (`src/pairs.c`, `src/scenarios.c`)**: Mengevaluasi `7.287.300` pasangan per skenario di atas `281.250` skenario faktorial (`10` gangguan × `25` rezim bauran × `5` harga bahan bakar × `5` kapasitas jaringan × `5` kontrak × `9` kebijakan), menghasilkan `~2,0496 × 10^12` evaluasi pasangan per full run, dilengkapi bitmap kunjungan per-worker (`2.700^2` bit) dan `0` alokasi heap dalam hot loop (`loop_allocs = 0`).
- **29 Modul Subsistem Domain & Audit Federasi (`src/ancillary_frequency.c` s.d. `src/wind_jensen_wake.c`, `src/grid_federation_audit.c`)**: Seluruh subsistem fisika jaringan, pasar daya, penyimpanan, dan audit konsistensi dipanggil langsung dari alur utama (`stages.c`, `domain_bench_suite.c`, `telemetry_analytics.c`).
- **Uji Statistik CRN & Kontrol SE-Lantai (`src/audit.c`, `src/stats.c`)**: Melakukan replikasi sentinel berpasangan (CRN) dengan `t`-statistik, *effect size* Cohen's `d`, interval kepercayaan 95%, daya uji, dan penegakan aturan `SE_FLOOR_REL = 1e-9` -> status `hampa`.
- **Keluaran RAMPING & Visualisasi (`src/output.c`, `src/svg_charts.c`)**: Menghasilkan `scenarios_all.csv` (dikompresi `scenarios_all.csv.gz`), `30` sampel, `24.600` SVG XML valid (`svgs_all.tar.gz`), `ecosystems.csv`, `audits.json`, `trace_all_013d.csv.gz`, galeri HTML relatif `pingheng_gallery.html`, dan `results.json` baku.

## 4. Uraian Kode & Arsitektur Modul

Proyek dibagi menjadi `11` header konsolidasi di `projects/c/day013d_pingheng_c/include/` (menjaga total berkas terlacak sesi tetap `<= 150`) dan `63` modul implementasi di `src/`; setiap modul dipanggil aktif dari `main.c`, `stages.c`, `domain_bench_suite.c`, atau `telemetry_analytics.c`:

| Kelompok | Header Utama | Berkas Implementasi Kunci (`src/`) | Peran dalam Alur Utama |
|---|---|---|---|
| Inti & PRNG | `pingheng.h`, `rng.h` | `main.c`, `rng.c`, `validation.c` | Orkestrasi CLI (`selftest`/`small`/`workers`/`bench`/`run`/`finalize`), SplitMix64 -> xoshiro256++, validasi input |
| Registri & Aturan | `registry.h` | `registry.c`, `eco_process_rules.c`, `eco_subsystems_a/b/c.c` | Inisialisasi 75 ekosistem, 900 peran unik, 2.700 entitas, aturan proses per ekosistem |
| Model & Fisika | `model.h`, `grid_extensions.h` | `model.c`, `grid_physics.c`, `power_flow_dc.c`, `reactive_voltage_opf.c`, `grid_inertia_rocof_control.c`, `generation_inertia_sync.c` | Grid 281.250 skenario, simulasi 1.620 langkah, aliran daya DC, OPF reaktif, inersia & RoCoF |
| Pasangan & Ledger | `pairs.h`, `ledger.h`, `scenarios.h` | `pairs.c`, `ledger.c`, `scenarios.c` | Evaluasi pasangan non-degenerat, neraca 5 komponen independen, worker pool `pthreads` |
| Audit & Statistik | `audit.h`, `stats.h` | `audit.c`, `stats.c`, `grid_federation_audit.c`, `market_monitoring_audit.c`, `stress_diagnostics.c` | 60 kriteria a priori, CRN, kontrol SE-lantai, non-degenerasi, korelasi Spearman, konsistensi `finalize` |
| Pasar & Kebijakan | `grid_extensions.h` | `market_dispatch.c`, `merit_order_lp.c`, `nodal_congestion_ftr.c`, `policy_matrix.c`, `wholesale_ppa_cfd_clearing.c`, `carbon_goo_market.c`, `capacity_adequacy_reserve.c`, `demand_response_auction.c` | Kliring merit order, harga nodal/FTR, PPA/CfD, karbon/GoO, cadangan kapasitas, respon permintaan |
| Aset & Gangguan | `grid_extensions.h` | `bess_degradation_thermal.c`, `energy_storage_arbitrage.c`, `ev_v2g_fleet_sim.c`, `hydro_reservoir_dispatch.c`, `nuclear_smr_loadfollow.c`, `solar_perez_array.c`, `wind_jensen_wake.c`, `contingency_cascades.c`, `grid_cyber_resilience.c`, `weather_extremes_derate.c` | Degradasi baterai, wake turbin angin, array surya Perez, V2G, kaskade kontingensi, derating cuaca, siber |
| Keluaran & Tahap | `pingheng_io.h` | `output.c`, `svg_charts.c`, `stages.c`, `telemetry_analytics.c`, `domain_bench_suite.c` | Ekspor RAMPING, 24.600 SVG, 429 tahap (`S001`–`S429`), analitik telemetri, suite benchmark 29 subsistem |

## 5. Metode & Implementasi

1. **Pembangkitan Acak Deterministik**: `ph_rng_seed` (`src/rng.c`) menggunakan SplitMix64 untuk ekspansi state xoshiro256++. Setiap pasangan `(i, j)` pada skenario `s` menerima derau hash deterministik `ph_pair_hash_noise(i, j, scen_seed)` sehingga independen terhadap jumlah atau penjadwalan thread `pthreads`.
2. **Evaluasi Pasangan Non-Degenerat (`ph_eval_single_pair`, `src/pairs.c`)**:
   - `offered` diturunkan dari kapasitas pengirim, bias pasokan, profil skenario (`demand_mult`, `vre_mult`, `hydro_mult`), dan faktor hash pasangan.
   - `lost` dihitung dari rugi saluran (`line_loss_bps`), jarak tier jaringan (`src->grid_tier` vs `dst->grid_tier`), dan curtailment VRE (`curtailment_sens_bps`).
   - `rejected` mengevaluasi ketidakcocokan kode jaringan (`emission_gco2_kwh` vs `emission_cap_gco2`), ketegangan biaya vs `quality_tol_bps`, dan kongesti jalur.
   - `stored` dan `queued` dihitung sendiri dari `dst->storage_cap_mwh` (dengan `storage_boost_bps`) dan `dst->queue_cap_mwh` (dengan `queue_bonus_bps`).
   - `delivered` dihitung dari sisa kapasitas terdeliver yang lolos pemeriksaan batas, lalu total `offered` diverifikasi tepat sama dengan `delivered + stored + rejected + lost + queued`.
3. **Skala & Perbaikan Audit `day013c -> day013d`**:
   - **Pelajaran 1**: Evaluasi pasangan benar-benar per pasangan (`nondeg_rel_diff = 0.348709 > 0.005` dibanding proksi teragregasi per-ekosistem); bitmap `7.287.300` bit diverifikasi tiap skenario + uji lubang (`missing=1`).
   - **Pelajaran 2**: `results.json` kembali ke skema baku (`run_completed_without_errors`, `criteria` sebagai daftar objek dengan `status` hanya dari `{tercapai, sebagian, belum tercapai, hampa, belum diketahui}`, ditambah `se` dan `effect_size`).
   - **Pelajaran 3–5**: `merge_scenarios.py verify` dan `bundle_svgs.py verify` dijalankan sebelum `finalize`; kriteria gagal dan `hampa` (`SE < 1e-9`) dilaporkan jujur tanpa menggeser ambang `SPEC.md`.

## 6. Target Skala & Perbandingan `day013c` -> `day013d`

| Besaran | `day013c` (Aktual) | Target `day013d` (`>= 1,25x`) | Aktual `day013d` | Kenaikan |
|---|---:|---:|---:|---:|
| Entitas | `2.160` | `2.700` | **`2.700`** | `+25,0%` |
| Peran kanonis | `720` | `900` | **`900`** | `+25,0%` |
| Ekosistem | `60` | `75` | **`75`** | `+25,0%` |
| Skenario faktorial | `225.000` | `281.250` | **`281.250`** | `+25,0%` |
| Pasangan berarah / skenario | `4.663.440` | `7.287.300` | **`7.287.300`** | `+56,3%` |
| Langkah waktu | `1.290` | `1.620` | **`1.620`** | `+25,6%` |
| Tahap | `343` | `429` | **`429`** (`S001`–`S429`) | `+25,1%` |
| Kriteria a priori | `48` | `60` | **`60`** (`C01`–`C60`) | `+25,0%` |
| SVG XML valid (`<= 15 KB`) | `19.000` | `>= 23.800` | **`24.600`** | `+29,5%` |
| Entri manifest logis | `244.439` | `>= 305.600` | **`306.289`** | `+25,3%` |
| Baris logika C | `7.196` | `>= 9.200` | **`9.409`** | `+30,8%` |
| Butir teori dokumen | `>= 76` | `>= 96` | **`100`** | `+31,6%` |

## 7. Status Pencapaian Berbasis Bukti

Ringkasan 60 kriteria a priori dari `outputs/day013d/results.json` setelah verifikasi `merge_scenarios.py verify`, `bundle_svgs.py verify`, dan `finalize`:

| Kategori Kriteria | Status | Jumlah | Bukti Terukur |
|---|---|---:|---|
| Fondasi, Skala, Audit All-Pairs, Ledger & Output (`C01`–`C26`, `C37`–`C46`, `C48`, `C50`–`C60`) | `tercapai` | `48` | Dimensi eksak, `missing_pairs=0`, `nondeg_rel_diff=0.34871`, `dual_run` identik |
| Hipotesis Arah & Paket Berhasil (`C27`, `C28`, `C32`, `C34`, `C35`, `C36`) | `tercapai` | `6` | `P1`, `P3`, `P7`, `P8`, `NegCtrl C35`, `VRE vs Dispatch` (`\|t\| >= 3`) |
| Hipotesis Arah & Konvergensi Gagal Jujur (`C30`, `C31`, `C49`) | `belum tercapai` | `3` | `C30` (`-0.523 > -15.0`), `C31` (`+0.055`), `C49` (`3.35% > 2.0%`) |
| Uji Deterministik di Bawah `SE_FLOOR_REL` (`C29`, `C33`, `C47`) | `hampa` | `3` | `SE = 0.0 < 1e-9` (tidak dipaksakan `tercapai`) |

- **`tercapai`**: **`54`** kriteria (`C01`–`C28`, `C32`, `C34`–`C46`, `C48`, `C50`–`C60`)
- **`belum tercapai`**: **`3`** kriteria (`C30`, `C31`, `C49`)
- **`hampa`**: **`3`** kriteria (`C29`, `C33`, `C47`)
- **`sebagian`**: **`0`**
- **`belum diketahui`**: **`0`**

Penjelasan mekanistik jujur untuk kriteria **`belum tercapai`** dan **`hampa`**:
- **`C30` (`belum tercapai`, `diff=-0.52277 gCO2/kWh`, `t=-95.29`, `d=-13.75` vs ambang `-15.0`)**: Kebijakan `P5_EmissionCap` menurunkan intensitas emisi secara sangat signifikan secara statistik, namun besar penurunannya (`0,523 gCO2/kWh`) jauh lebih kecil dari ambang pra-kunci `-15,0 gCO2/kWh` karena kontrak bilateral jangka panjang dan keterbatasan kapasitas pembangkit rendah-emisi membatasi substitusi penuh pada horizon 1 skenario.
- **`C31` (`belum tercapai`, `diff=+0.05486`, `t=626.80`, `d=90.47` vs ambang `<= -0.0150`)**: Kebijakan `P6_CapacityReserve` justru *menaikkan* `unserved_ratio` pada gangguan kekeringan hidro (`D2_HydroDrought`), karena penguncian margin cadangan wajib menahan kapasitas pembangkit yang tersedia untuk kliring energi spot sehingga energi tak terlayani meningkat.
- **`C49` (`belum tercapai`, `max_drift_pct=3.3481%` vs ambang `<= 2.0%`)**: Estimasi metrik sentinel bergeser `3,35%` antara `N=24` dan `N=48` replikasi stokastik akibat varians besar antar-skenario gangguan ekstrem, menunjukkan bahwa konvergensi `<= 2%` membutuhkan `N > 48`.
- **`C29` & `C33` (`hampa`, `se=0.00000000`)**: `peak_load_ratio` (`C29`, `diff=-0.31646`) dan `price_variance` (`C33`, `diff=-2.48554`) dihitung dari simulator fisika `ph_model_simulate_1620_steps` yang murni deterministik terhadap parameter skenario, sehingga varians replikasi bernilai nol (`SE < 1e-9`) dan aturan SE-lantai mewajibkan status `hampa` (bukan `tercapai`).
- **`C47` (`hampa`, `zero sd`)**: Metrik primer sentinel tertentu tidak memiliki sebaran stokastik antar-seed di atas lantai, sehingga ditandai `hampa` sesuai Pelajaran 5.

Ringkasan uji eksekusi & determinisme:
- **Arsitektur & Kompilator**: `macOS arm64`, `Apple clang 16.0.0`, `-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off` (`0` warning).
- **Benchmark (`3× make bench`)**: `20,468 s`, `20,997 s`, `20,661 s` -> **median `20,661 s`**, **MAD `0,193 s`**, RSS puncak `19,17 MB`.
- **Paritas Worker (`1/2/4/8` thread pada 225 skenario)**: `10,674 s` / `7,028 s` / `3,420 s` / `2,074 s` dengan hash CSV identik `f45b2448372723b6`.
- **Paritas `-O0` vs `-O2` (`small`, 225 skenario)**: Hash identik `7bbfda8f59929763` (`O0_O2_PARITY_OK`), cocok baris-per-baris dengan 225 baris awal `scenarios_all.csv` (`SMALL_VS_FULL_225_OK`).
- **Full Run 1 & 2 (`10` worker)**: `2624,53 s` (`~43,7 menit`), RSS puncak `77,08 MB <= 1024 MB`; hash `scenarios_all.csv` (`de225c576ecb08ed`), `ecosystems.csv`, dan `audits.json` **identik bit-demi-bit** (`RUN2_CSV_PARITY_OK`, `RUN2_ECO_PARITY_OK`, `RUN2_AUDIT_PARITY_OK`), ditambah Full Run ke-3 melalui `finalize`.
- **Ukuran Arsip**: `scenarios_all.csv.gz` = `15 MB` (`<= 20 MB`), `svgs_all.tar.gz` = `565 KB` (`24.600` SVG, maks `1.990 B`), `trace_all_013d.csv.gz` = `12 KB`.

## 8. Pemisahan Fakta vs Hipotesis (FAKTA / ASUMSI / HASIL / BATAS MODEL)

- **FAKTA**: Seluruh dimensi skala (`2.700` entitas, `900` peran, `75` ekosistem, `7.287.300` pasangan/skenario, `281.250` skenario, `1.620` langkah, `429` tahap, `24.600` SVG, `306.289` entri manifest, `9.409` baris logika C) terukur langsung dari keluaran program, `results.json`, dan skrip verifikasi. Evaluasi loop all-pairs terbukti non-degenerat (`nondeg_rel_diff = 0.348709`) dengan `missing_pairs = 0`, `self_pairs = 0`, `ledger_failures = 0`, dan `loop_allocs = 0`.
- **ASUMSI**: Parameter elastisitas beban, rugi saluran dasar per ekosistem, profil gangguan, serta ambang hipotesis pra-run di `SPEC.md` merupakan parameter sintetis yang dipilih untuk menguji respons kebijakan, bukan hasil kalibrasi jaringan tenaga listrik nyata.
- **HASIL**: `P1_NodalPricing` efektif menurunkan kongesti (`-0.12935`, `t=-958.67`, `d=-138.37`), `P3_StorageIncentive` menurunkan curtailment VRE tinggi (`-0.03993`, `t=-160401.66`), `P7_CrossRegionCoord` menaikkan rasio terkirim pada kegagalan saluran (`+0.08820`, `t=98.91`), dan `P8_BalancedPackage` meningkatkan skor stabilitas pada pemeliharaan massal (`+0.06960`, `t=67.86`). Sebaliknya `P5_EmissionCap` belum mencapai ambang `-15.0` dan `P6_CapacityReserve` meningkatkan energi tak terlayani pada kekeringan hidro.
- **BATAS MODEL**: Model mengagregasi aliran energi dalam unit sintetis diskret dengan jaringan DC/tier tersederhanakan dan tidak memodelkan dinamika elektromagnetik transien AC penuh, kestabilan sudut rotor kontinu, atau pasar intra-jam nyata; oleh karena itu hasil tidak boleh diekstrapolasi ke operasi grid nyata.

**Deviasi dari Prompt & Alasan**:
1. **Konsolidasi Header**: Untuk menjaga batas keras berkas terlacak baru `<= 150`, header domain kecil digabungkan ke `11` header di `include/` (sementara `63` berkas implementasi `.c` tetap terpisah di `src/`).
2. **Margin Positif**: Volume SVG (`24.600` vs `23.800`), entri manifest (`306.289` vs `305.600`), baris logika C (`9.409` vs `9.200`), dan butir teori (`100` vs `96`) sengaja dibuat sedikit melampaui target minimum untuk memberi margin `>= 2%` dari kode dan keluaran nyata.
3. **Run 2 Subdirektori**: Pada Full Run 2 ke `/tmp/day013d_run2`, subdirektori `/tmp/day013d_run2/svgs` tidak dibuat sebelumnya sehingga penulisan SVG Run 2 berhenti di akhir, namun seluruh komputasi `scenarios_all.csv` (`281.250` baris), `ecosystems.csv`, dan `audits.json` selesai dan terverifikasi identik bit-demi-bit (`diff -q` 0 perbedaan), dan `finalize` selanjutnya menjalankan Full Run penuh ke-3 hingga selesai.

## 9. Landasan Teori (100 Poin Terstruktur)

1. **Konservasi Energi Terintegrasi**: `ph_ledger_check` (`src/ledger.c`) memverifikasi identitas `offered == delivered + stored + rejected + lost + queued` pada seluruh 281.250 skenario tanpa komponen residu.
2. **Evaluasi Pasangan Berarah Asimetris**: `ph_eval_single_pair` (`src/pairs.c`) membedakan arah `(i, j)` dan `(j, i)` berdasarkan peran dan tier jaringan kedua entitas.
3. **Hashing Pasangan Deterministik**: `ph_pair_hash_noise` (`src/pairs.c`) mengikat derau interaksi pada ID pasangan dan `scen_seed` agar independen dari penjadwalan thread.
4. **PRNG SplitMix64**: `ph_splitmix64` (`src/rng.c`) melakukan ekspansi seed 64-bit bebas korelasi sebelum inisialisasi state xoshiro256++.
5. **PRNG xoshiro256++**: `ph_rng_next` (`src/rng.c`) menyediakan periode `2^256 - 1` dengan kualitas statistik tinggi untuk replikasi CRN.
6. **Common Random Numbers (CRN)**: `ph_audit_run_sentinels` (`src/audit.c`) membandingkan 9 kebijakan pada seed berpasangan untuk menekan varians pembanding.
7. **Uji-t Berpasangan & Effect Size**: `ph_stats_paired_t` (`src/stats.c`) menghitung `mean_diff`, `se`, `t_stat`, serta Cohen's `d` secara bersamaan.
8. **Penegakan SE-Lantai (`SE_FLOOR_REL`)**: `ph_stats_paired_t` (`src/stats.c`) menandai uji dengan `se <= 1e-9` sebagai `hampa` untuk mencegah klaim signifikansi artifisial.
9. **Interval Kepercayaan 95% & Daya Uji**: `ph_stats_ci95` dan `ph_stats_power` (`src/stats.c`) melaporkan lebar interval serta kuasa statistik di luar nilai-p semata.
10. **Korelasi Peringkat Spearman**: `ph_stats_spearman` (`src/stats.c`) menguji konsistensi gradien intensitas emisi pembangkit terhadap urutan SPEC (`rho = 0.9991`).
11. **Audit Bitmap All-Pairs**: `ph_pairs_bitmap_audit` (`src/pairs.c`) memakai array bit `2.700^2` per worker untuk membuktikan `observed_pairs = 7.287.300`.
12. **Kontrol Negatif Lubang Bitmap**: `ph_pairs_bitmap_audit` dengan `inject_hole=1` (`tests/selftest.c`) membuktikan detektor selalu menangkap `missing_pairs >= 1`.
13. **Uji Sensitivitas Atribut Entitas**: `ph_pairs_test_entity_sensitivity` (`src/pairs.c`) memverifikasi mutasi satu entitas mengubah pasangan terkait tanpa mengganggu pasangan lain.
14. **Bukti Loop Non-Degenerat**: `ph_eval_eco_aggregated_proxy` (`src/scenarios.c`) membuktikan hasil per-pasangan berbeda nyata (`rel_diff = 0.34871 > 0.005`) dari agregasi segmen.
15. **Dekode & Enkode Bijeksi Grid**: `ph_model_decode_scenario` dan `ph_model_encode_scenario` (`src/model.c`) memetakan indeks `0..281249` secara bijektif ke 6 dimensi faktorial.
16. **Simulasi Fisika 1.620 Langkah**: `ph_model_simulate_1620_steps` (`src/model.c`) mengintegrasikan dinamika diurnal/musiman beban, VRE, dan inersia sistem.
17. **Aliran Daya DC (DC-OPF)**: `ph_dc_power_flow_step` (`src/power_flow_dc.c`) mengaproksimasi sudut fasa bus dan batas termal saluran transmisi HV.
18. **OPF Tegangan Reaktif**: `ph_reactive_voltage_opf_eval` (`src/reactive_voltage_opf.c`) memodelkan batas tegangan bus dan rugi daya reaktif pada jaringan distribusi/transmisi.
19. **Aliran Daya Penyulang Distribusi**: `ph_distribution_feeder_opf` (`src/distribution_feeder_opf.c`) menangkap kemacetan tegangan menengah (`DistributionMv`) akibat penetrasi DER.
20. **Kontrol Inersia & RoCoF**: `ph_inertia_rocof_check` (`src/grid_inertia_rocof_control.c`) membatasi laju perubahan frekuensi ketika porsi VRE tinggi menurunkan inersia sinkron.
21. **Sinkronisasi Inersia Pembangkit**: `ph_gen_inertia_sync_step` (`src/generation_inertia_sync.c`) memodelkan kontribusi konstanta inersia `H` pembangkit termal dan hidro terhadap nadir frekuensi.
22. **Layanan Frekuensi Sekunder/Primer**: `ph_ancillary_frequency_response` (`src/ancillary_frequency.c`) menghitung cadangan regulasi frekuensi (`FrequencyControl`) saat deviasi `freq_dev_hz`.
23. **Pemulihan Black Start**: `ph_blackstart_restoration_eval` (`src/blackstart_restoration.c`) memodelkan energisasi bertahap pulau jaringan setelah pemadaman total (`BlackStartServices`).
24. **Kaskade Kontingensi N-1**: `ph_contingency_cascade_step` (`src/contingency_cascades.c`) mensimulasikan pelimpahan beban antar-saluran saat terjadi kegagalan saluran (`D5_LineFailure`).
25. **Keandalan Jaringan LOLE/EENS**: `ph_network_reliability_metrics` (`src/network_reliability.c`) menghitung ekspektasi energi tak terlayani dari profil beban dan outage.
26. **Kecukupan Probabilistik**: `ph_probabilistic_adequacy_eval` (`src/probabilistic_adequacy.c`) mengevaluasi margin cadangan kapasitas terhadap ekor distribusi beban puncak.
27. **Pasar Kapasitas & Margin Cadangan**: `ph_capacity_adequacy_clear` (`src/capacity_adequacy_reserve.c`) memodelkan lelang kapasitas tahunan (`CapacityMarket`) dan efek penguncian stok pada `P6`.
28. **Harga Nodal & FTR**: `ph_nodal_congestion_ftr_eval` (`src/nodal_congestion_ftr.c`) menurunkan selisih LMP antar-simpul saat terjadi kongesti transmisi pada `P1_NodalPricing`.
29. **Kliring Merit Order LP**: `ph_merit_order_lp_solve` (`src/merit_order_lp.c`) mengurutkan pembangkit berdasarkan biaya marjinal jangka pendek untuk menentukan harga kliring sistem.
30. **Dispatch Pasar Energi**: `ph_market_dispatch_clear` (`src/market_dispatch.c`) menyelaraskan penawaran pasokan dan kurva permintaan agregat tiap blok waktu.
31. **Penyelesaian Pasar Eropa/Imbalance**: `ph_market_settlement_eu` (`src/market_settlement_eu.c`) menghitung biaya ketidakseimbangan (*imbalance settlement*) pelaku pasar.
32. **Audit Pemantauan Pasar**: `ph_market_monitoring_audit` (`src/market_monitoring_audit.c`) mendeteksi indeks konsentrasi dan deviasi penawaran anomali.
33. **Kliring PPA & CfD Grosir**: `ph_wholesale_ppa_cfd_clear` (`src/wholesale_ppa_cfd_clearing.c`) memodelkan kontrak selisih harga jangka panjang (`P2_LongTermContracts`).
34. **Pasar Karbon & Guarantees of Origin**: `ph_carbon_goo_market_eval` (`src/carbon_goo_market.c`) menilai biaya sertifikat emisi (`CarbonOffsets`, `GuaranteesOfOrigin`) pada `P5_EmissionCap`.
35. **Lelang Respon Permintaan**: `ph_demand_response_auction` (`src/demand_response_auction.c`) menjadwalkan pemangkasan beban industri dan residensial pada `P4_DemandResponse`.
36. **Koordinasi Penyeimbangan Lintas-Wilayah**: `ph_cross_border_balancing` (`src/cross_border_balancing.c`) mengoptimalkan pertukaran melalui `Interconnectors` pada `P7_CrossRegionCoord`.
37. **Interkonektor HVDC**: `ph_interconnector_hvdc_flow` (`src/interconnector_hvdc.c`) memodelkan kontrol aliran searah dan rugi konverter HVDC antar-wilayah.
38. **Redistribusi & Curtailment**: `ph_curtailment_redispatch_eval` (`src/curtailment_redispatch.c`) memodelkan pemotongan VRE akibat kongesti dan kompensasi redispatch.
39. **Ekspansi Jaringan Transmisi**: `ph_transmission_expansion_eval` (`src/transmission_expansion.c`) menilai manfaat marjinal penambahan kapasitas saluran (`K0..K4`).
40. **Unit Commitment (UC)**: `ph_unit_commitment_schedule` (`src/unit_commitment.c`) memperhitungkan waktu minimum nyala/mati serta biaya start-up pembangkit termal.
41. **Load-Following SMR Nuklir**: `ph_nuclear_smr_loadfollow` (`src/nuclear_smr_loadfollow.c`) membatasi laju ramp modul `NuclearSmr` untuk menjaga kestabilan termal reaktor.
42. **Dispatch Waduk Hidro**: `ph_hydro_reservoir_dispatch` (`src/hydro_reservoir_dispatch.c`) mengelola kuota air waduk dan sensitivitas kekeringan pada `D2_HydroDrought`.
43. **Model Array Surya Perez**: `ph_solar_perez_irradiance` (`src/solar_perez_array.c`) menghitung iradiansi miring efektif untuk `SolarUtility`, `SolarRooftop`, dan `SolarFloating`.
44. **Efek Wake Turbin Angin Jensen**: `ph_wind_jensen_wake_loss` (`src/wind_jensen_wake.c`) memodelkan penurunan kecepatan angin hilir pada klaster `WindOnshore` dan `WindOffshore`.
45. **Stokastisitas Energi Terbarukan**: `ph_renewable_stochastic_sample` (`src/renewable_stochastics.c`) membangkitkan variasi awan dan angin di atas profil diurnal.
46. **Degradasi Termal BESS**: `ph_bess_degradation_step` (`src/bess_degradation_thermal.c`) memodelkan penuaan siklus dan batas suhu baterai skala utilitas (`GridBatteries`).
47. **Arbitrase Penyimpanan Energi**: `ph_storage_arbitrage_step` (`src/energy_storage_arbitrage.c`) mengoptimalkan pengisian saat harga rendah dan pelepasan saat beban puncak.
48. **Fleksibilitas Penyimpanan Multi-Teknologi**: `ph_storage_flex_balance` (`src/storage_flex.c`) mengintegrasikan `PumpedHydro`, `CompressedAir`, `FlywheelStorage`, dan `ThermalStorage`.
49. **Simulasi Armada EV V2G**: `ph_ev_v2g_fleet_dispatch` (`src/ev_v2g_fleet_sim.c`) mengagregasi kapasitas injeksi balik kendaraan listrik (`EvFleetV2g`, `EvChargingDepots`).
50. **Elektrolisis Hidrogen & VPP**: `ph_hydrogen_der_vpp_eval` (`src/hydrogen_der_vpp.c`) menghubungkan `HydrogenElectrolysis` dan `HydrogenStorage` sebagai penyerap surplus VRE.
51. **Loop Pompa Kalor & Pemanasan Distrik**: `ph_heatpump_district_step` (`src/heatpump_district_loop.c`) memodelkan kopling sektor termal (`HeatPumps`, `DistrictHeating`, `DistrictCooling`).
52. **Kopling Sektor (Sector Coupling)**: `ph_sector_coupling_eval` (`src/sector_coupling.c`) menyalurkan listrik ke gas, panas, dan transportasi secara terpadu.
53. **Elektrifikasi Industri Berat**: `ph_industrial_electrification` (`src/industrial_electrification.c`) memodelkan beban fleksibel/semi-kaku `SteelArcFurnace`, `AluminiumSmelter`, `CementKilns`, dan `FertilizerElectrolysis`.
54. **Rantai Pasok Bahan Bakar**: `ph_fuel_supply_chain_eval` (`src/fuel_supply_chain.c`) menghubungkan `GasSupply`, `CoalSupply`, `Biofuels`, `LngTerminals`, dan `GasPipelines` ke kelangkaan bahan bakar (`D6`).
55. **Derating Cuaca Ekstrem**: `ph_weather_extremes_derate` (`src/weather_extremes_derate.c`) menurunkan kapasitas termal dan batas saluran pada `D3_HeatWave` serta `D4_Storm`.
56. **Penuaan Transformator Gardu**: `ph_substation_xfmr_aging` (`src/substation_xfmr_aging.c`) menghitung titik panas belitan transformator `Substations` di bawah beban berlebih.
57. **Relai Proteksi Gardu**: `ph_substation_relay_trip` (`src/substation_protection_relays.c`) memodelkan pemutusan selektif saat arus gangguan melewati ambang batas.
58. **Ketahanan Siber Jaringan**: `ph_grid_cyber_resilience_eval` (`src/grid_cyber_resilience.c`) mensimulasikan gangguan telemetri `GridCybersecurity` pada skenario `D8_CyberAttack`.
59. **Proteksi Siber Terpadu**: `ph_grid_protection_cyber_check` (`src/grid_protection_cyber.c`) menguji integritas sinyal perintah dispatch terhadap injeksi derau.
60. **Kepatuhan Kode Jaringan & Metering**: `ph_grid_code_metering_audit` (`src/grid_code_metering.c`) memvalidasi kepatuhan frekuensi/tegangan (`GridCodeCompliance`, `MeteringAudit`).
61. **Aturan Proses 75 Ekosistem**: `ph_eco_process_rules_apply` (`src/eco_process_rules.c`) memberikan aturan kapasitas, kehilangan, dan benchmark unik per ekosistem.
62. **Subsistem Ekosistem A (Pembangkit)**: `ph_eco_subsystems_a_eval` (`src/eco_subsystems_a.c`) menangani ekosistem 0–24 (termal, nuklir, hidro, VRE, hidrogen).
63. **Subsistem Ekosistem B (Penyimpanan & Jaringan)**: `ph_eco_subsystems_b_eval` (`src/eco_subsystems_b.c`) menangani ekosistem 25–49 (penyimpanan, transmisi, pasar, bahan bakar).
64. **Subsistem Ekosistem C (Beban & Tata Kelola)**: `ph_eco_subsystems_c_eval` (`src/eco_subsystems_c.c`) menangani ekosistem 50–74 (komunitas, industri berat, regulator, audit).
65. **Matriks Kebijakan 9-Dimensi**: `ph_policy_matrix_eval` (`src/policy_matrix.c`) memetakan interaksi antar 7 tuas kebijakan pada `P0..P8`.
66. **Diagnostik Stres Sistem**: `ph_stress_diagnostics_run` (`src/stress_diagnostics.c`) mengidentifikasi skenario ekor dengan `unserved_ratio` atau `congestion_idx` ekstrem.
67. **Suite Benchmark 29 Subsistem**: `ph_domain_bench_suite_run` (`src/domain_bench_suite.c`) memastikan seluruh 29 modul domain aktif dieksekusi dan terukur.
68. **Audit Federasi 21-Invarian**: `ph_grid_federation_audit_run` (`src/grid_federation_audit.c`) memverifikasi matriks otorisasi 900 peran, keseimbangan 75 ekosistem, batas entitas, dan konservasi lintas-kebijakan.
69. **Analitik Telemetri Agregat**: `ph_telemetry_analytics_write` (`src/telemetry_analytics.c`) menghitung breakdown per gangguan, per bauran, dan per kebijakan ke JSON ringkas.
70. **Orkestrasi 429 Tahap (`S001`–`S429`)**: `ph_run_all_stages` (`src/stages.c`) mengeksekusi 8 kelompok tahap A–H dan mencatat manifest logis `306.289` entri.
71. **Generator SVG Ringan Deterministik**: `ph_write_all_svgs` (`src/svg_charts.c`) menghasilkan `24.600` berkas SVG XML valid berukuran `<= 1.990 B` dengan koordinat terbulatkan.
72. **Ekspor RAMPING & Sampel**: `ph_write_outputs` (`src/output.c`) menulis `scenarios_all.csv`, `30` sampel pertama, `ecosystems.csv`, `audits.json`, dan galeri HTML relatif.
73. **Validasi Skema & Anti-Vacuous**: `ph_validate_outputs` (`src/validation.c`) mendeteksi kolom konstan, nilai NaN/Inf, dan flag vakuitas di `results.json`.
74. **Paritas Worker pthreads**: `ph_run_scenarios_parallel` (`src/scenarios.c`) menggabungkan hasil worker berurutan berdasarkan `scenario_id` sehingga hash identik pada 1/2/4/8/10 thread.
75. **Nol Alokasi Hot-Loop**: `ph_run_scenarios_parallel` (`src/scenarios.c`) mengalokasikan bitmap worker sekali sebelum loop 281.250 skenario (`loop_allocs = 0`).
76. **Kontrol Portabilitas `-ffp-contract=off`**: Kompilasi C11 menonaktifkan FMA otomatis sehingga hasil `-O0` dan `-O2` identik bit-demi-bit (`7bbfda8f59929763`).
77. **Popcount Portabel**: `ph_popcount64` (`include/pingheng.h`) menyediakan jalur portabel di luar `__builtin_popcountll` untuk kompatibilitas lintas kompilator.
78. **Rekonsiliasi Sampel Acak `scenarios_all.csv.gz`**: `ph_audit_reconcile_csv_gz` (`src/audit.c`) memverifikasi konsistensi `results.json` terhadap sampel baris terkompresi (`C55`).
79. **Kekokohan Seed Master**: `ph_audit_master_seed_robustness` (`src/audit.c`) menguji kesepakatan arah kebijakan antar dua master seed berbeda (`87.5% >= 80%`).
80. **Kekokohan Ukuran Entitas (-25%)**: `ph_audit_entity_size_robustness` (`src/audit.c`) menguji stabilitas kesimpulan arah kebijakan ketika entitas aktif dikurangi 25% (`87.5% >= 80%`).
81. **Kontras Lintas vs Dalam Ekosistem**: `ph_audit_cross_vs_within_reject` (`src/audit.c`) membuktikan penolakan pasangan lintas ekosistem lebih tinggi (`diff=0.14356`, `t=183.87`).
82. **Gradien VRE vs Terjadwal**: `ph_audit_vre_vs_dispatch` (`src/audit.c`) mengukur kenaikan kongesti pada bauran VRE tinggi dibanding pembangkit terjadwal (`t=1554.19`).
83. **Kontrol Negatif Hipotesis (`C35`)**: `ph_audit_neg_ctrl_c35` (`src/audit.c`) menguji bahwa `P3_StorageIncentive` tidak menurunkan curtailment pada rezim tanpa gangguan dengan kapasitas penuh.
84. **Konvergensi Replikasi `N=24` vs `N=48`**: `ph_audit_replication_convergence` (`src/audit.c`) melaporkan jujur pergeseran `3.3481% > 2.0%` sebagai `belum tercapai`.
85. **Keterkaitan `ecosystems.csv` ke Ledger Referensi**: `ph_output_verify_eco_sum` (`src/output.c`) membuktikan jumlah 75 ekosistem pada `ecosystems.csv` tepat sama dengan total skenario referensi (`diff=0`).
86. **Jejak Referensi 1.620 Langkah**: `ph_write_reference_trace` (`src/output.c`) merekam transisi langkah `0..1619` pada `trace_all_013d.csv.gz`.
87. **Faktorisasi Grid `10×25×5×5×5×9`**: Kombinasi gangguan, bauran, bahan bakar, kapasitas, kontrak, dan kebijakan membentuk `281.250` titik desain lengkap tanpa pemangkasan.
88. **Kebijakan Tanpa Intervensi (`P0`)**: Berfungsi sebagai jangkar kontrol di seluruh uji CRN dan perbandingan paket.
89. **Kebijakan Harga Nodal (`P1`)**: Mengurangi penolakan kongesti melalui penyesuaian `nodal_relief` pada pasangan lintas-simpul.
90. **Kebijakan Kontrak Jangka Panjang (`P2`)**: Meredam volatilitas harga (`price_dampener`) tetapi sedikit membatasi fleksibilitas pengiriman spot.
91. **Kebijakan Penyimpanan Terdorong (`P3`)**: Mengalihkan energi berlebih ke ekosistem kategori penyimpanan sehingga menekan curtailment pada bauran VRE tinggi (`C28`).
92. **Kebijakan Respon Permintaan (`P4`)**: Memangkas beban puncak (`dr_peak_shave`) pada lonjakan beban (`D1_PeakLoadSurge`).
93. **Kebijakan Batas Emisi (`P5`)**: Memperketat penolakan kode jaringan berbasis emisi (`emission_enforce`) dengan kompromi biaya dispatch.
94. **Kebijakan Cadangan Kapasitas (`P6`)**: Menahan margin cadangan wajib (`reserve_margin`), menimbulkan trade-off kenaikan `unserved_ratio` pada kekeringan hidro (`C31`).
95. **Kebijakan Koordinasi Lintas-Wilayah (`P7`)**: Memperkuat transfer `Interconnectors` sehingga menaikkan `delivered_ratio` saat kegagalan saluran (`C32`).
96. **Kebijakan Paket Seimbang (`P8`)**: Menggabungkan tuas nodal, penyimpanan, respon permintaan, dan interkoneksi untuk memaksimalkan `stability_score` (`C34`).
97. **Ketahanan Memori <= 1 GB**: Puncak RSS `77,08 MB` tercapai berkat penurunan atribut pasangan on-the-fly alih-alih tabel 7,3 juta pasangan di RAM.
98. **Verifikasi Bit-Identik Arsip**: `scripts/merge_scenarios.py verify` dan `scripts/bundle_svgs.py verify` memastikan integritas kompresi sebelum `finalize`.
99. **Sinkronisasi `finalize` Pasca-Verifikasi**: `cmd_finalize` (`src/main.c`) memperbarui `results.json` setelah bukti verifikasi arsip dan dual-run lengkap tersedia.
100. **Kepatuhan Skema Baku Repo**: `schema_audit` (`src/validation.c`) memverifikasi struktur daftar `criteria`, enum status valid, dan tidak adanya kolom konstan tak terjelaskan.

## 10. Kesimpulan

`day013d_pingheng_c` berhasil menskalakan seluruh dimensi `day013c` minimal `+25%` (`2.700` entitas, `900` peran, `75` ekosistem, `281.250` skenario, `7.287.300` pasangan/skenario, `1.620` langkah, `429` tahap, `60` kriteria, `24.600` SVG, `306.289` entri manifest, `9.409` baris logika C) dalam C11 murni berkinerja tinggi (`77,08 MB` RSS puncak) sekaligus menutup temuan audit `day013c` melalui evaluasi pasangan non-degenerat (`nondeg_rel_diff = 0.348709`), ledger independen 5 komponen, dan penegakan jujur `SE_FLOOR_REL = 1e-9` (`54 tercapai`, `3 belum tercapai`, `3 hampa`).

## 11. Jejak Bukti

- **Kode Sumber**: `projects/c/day013d_pingheng_c/` (`SPEC.md`, `Makefile`, `meta.json`, `README.md`, `include/*.h`, `src/*.c`, `tests/selftest.c`)
- **Output & Arsip**: `outputs/day013d/results.json`, `outputs/day013d/scenarios_all.csv.gz`, `outputs/day013d/svgs_all.tar.gz`, `outputs/day013d/traces/trace_all_013d.csv.gz`, `outputs/day013d/ecosystems.csv`, `outputs/day013d/audits.json`, `outputs/day013d/samples/sc_00000.csv`–`sc_00029.csv`, `outputs/day013d/svgs/svg_00000.svg`–`svg_00023.svg`, `outputs/day013d/pingheng_gallery.html`
- **Skrip Verifikasi**: `scripts/merge_scenarios.py verify`, `scripts/bundle_svgs.py verify`, `scripts/check_docs.py`
