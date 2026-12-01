# Nagare: Federasi Likuiditas, Agunan, dan Kliring Antar-Lembaga Keuangan Sintetis (C11, 343 Tahap)

> **Catatan Domain & Batas**: Seluruh parameter, segmen lembaga, instrumen agunan, kuota margin, dan hasil simulasi pada proyek ini bersifat **100% sintetis** untuk studi arsitektur sistem federasi likuiditas; bukan data pasar riil, bukan model risiko/harga produksi, dan bukan nasihat keuangan.

---

## 1. Identitas Proyek

- **Nama Proyek**: `day013c_nagare_c` (**Nagare / 流れ** — aliran likuiditas terarah yang terkelola tanpa genangan maupun luapan).
- **Hari / Sesi**: Hari `13`, Sesi `c` (`day013c`).
- **Lokasi Kode**: [projects/c/day013c_nagare_c/](../../projects/c/day013c_nagare_c/SPEC.md)
- **Lokasi Output**: [outputs/day013c/results.json](../../outputs/day013c/results.json)
- **Bahasa & Standar**: C11 murni (`-std=c11 -O2 -Wall -Wextra -Wpedantic -ffp-contract=off`), hanya `libc`/`libm` + `pthreads` (tanpa C++, tanpa pustaka eksternal, tanpa jaringan).
- **Ukuran Kode Terukur**: `7.192` baris logika C11 (`8.420` baris total), `0` warning kompilasi.
- **Pre-Run SPEC Lock Hash (FNV-1a 64-bit)**: `6c65389c7107e84c` ([SPEC.md](../../projects/c/day013c_nagare_c/SPEC.md)).

---

## 2. Rumusan Masalah & Konteks Domain

Dalam jaringan kliring dan pendanaan multi-segmen (repo, surat berharga, derivatif OTC, CCP, RTGS, perbankan, hingga non-bank), likuiditas tidak mengalir secara seragam: guncangan likuiditas di satu segmen memicu kenaikan *haircut* agunan, lonjakan panggilan *margin* procyclical, kemacetan antrean RTGS, dan penarikan lini kredit bilateral.

Proyek `day013c` memodelkan **federasi likuiditas, agunan, dan kliring sintetis** berarah atas **2.160 entitas** (`ENT_0000`–`ENT_2159`) yang tersebar merata di **60 ekosistem segmen** (`E00_OvernightRepo` s.d. `E59_ResolutionAuthorities`, masing-masing `36` entitas) dan **720 peran kanonis** (`R000`–`R719`), membentuk tepat **`4.663.440` pasangan berarah per skenario** (`2160 × 2159`), dievaluasi pada **`225.000` skenario faktorial** dengan neraca konservasi bilangan bulat eksak:

```
offered_liq == settled_liq + netted_liq + rejected_liq + lost_liq + buffered_liq
```

---

## 3. Fungsi & Kapabilitas Sistem

1. **Grid Faktorial 225.000 Skenario**: `10` profil gangguan (`D0`–`D9`) × `20` rezim kualitas agunan/kredit (`Q00`–`Q19`) × `5` rezim harga/pendanaan (`F0`–`F4`) × `5` kapasitas kliring (`K0`–`K4`) × `5` aturan kontrak/margin (`M0`–`M4`) × `9` kebijakan (`P0`–`P8`) = **`225.000` skenario**.
2. **Simulasi Intraday 1.290 Langkah**: Setiap skenario mengevaluasi dinamika stres & latensi RTGS sepanjang `1.290` langkah waktu (`ng_model_simulate_1290_steps`).
3. **Audit Statistik Stokastik Nyata & SE-Floor**: `7` hipotesis sentinel (`C25`–`C31`) dijalankan dengan `N=48` replikasi stokastik (`NgXoshiro256`, perturbasi entitas per-seed ±2,5% likuiditas, ±60 bps *haircut*, ±2,5% limit), melaporkan `mean`, `sd`, `se`, `t_stat`, Cohen's `effect_size`, `ci95`, konvergensi `N=24` vs `N=48` (`C46`), dan aturan **SE-floor (`SE_FLOOR_REL = 1e-9`)** yang menandai metrik deterministik tanpa varians sebagai `"hampa"`.
4. **343 Tahap & 48 Kriteria A Priori**: `S001`–`S343` terkelompok dalam 7 grup (`CoreSetup`, `EcosystemBenchmark`, `RoleFamily`, `DomainAnalytics`, `FactorialSlice`, `SentinelAudit`, `ArtifactVerify`) serta `C01`–`C48`.
5. **Artefak RAMPING & Terverifikasi**: `scenarios_all.csv.gz` (`6,8 MB`, `225.000 × 20` kolom), `30` sampel (`sc_00000.csv`–`sc_00029.csv`), `svgs_all.tar.gz` (`999 KB`, `19.000` SVG XML valid), `traces/trace_all_013c.csv.gz` (`14 KB`), `ecosystems.csv`, `audits.json`, `telemetry_summary.json`, `telemetry_breakdowns.json`, `nagare_gallery.html`, dan `results.json`.

---

## 4. Uraian Kode & Arsitektur Modul

- **Inti & RNG**: [nagare.h](../../projects/c/day013c_nagare_c/include/nagare.h), [rng.c](../../projects/c/day013c_nagare_c/src/rng.c) (`NgXoshiro256`, `SplitMix64`, FNV-1a 64-bit).
- **Registri & Aturan 60 Segmen**: [eco_rules.c](../../projects/c/day013c_nagare_c/src/eco_rules.c), [registry.c](../../projects/c/day013c_nagare_c/src/registry.c), [eco_benchmarks.c](../../projects/c/day013c_nagare_c/src/eco_benchmarks.c), [eco_profiles.c](../../projects/c/day013c_nagare_c/src/eco_profiles.c).
- **Topologi All-Pairs & Mesin Skenario**: [pairs.c](../../projects/c/day013c_nagare_c/src/pairs.c), [model.c](../../projects/c/day013c_nagare_c/src/model.c), [scenarios.c](../../projects/c/day013c_nagare_c/src/scenarios.c), [entity_ledger.c](../../projects/c/day013c_nagare_c/src/entity_ledger.c).
- **Analitik Domain Keuangan Sintetis**: [collateral_haircut.c](../../projects/c/day013c_nagare_c/src/collateral_haircut.c), [collateral_pool.c](../../projects/c/day013c_nagare_c/src/collateral_pool.c), [collateral_haircut_matrix.c](../../projects/c/day013c_nagare_c/src/collateral_haircut_matrix.c), [collateral_eligibility_rules.c](../../projects/c/day013c_nagare_c/src/collateral_eligibility_rules.c), [netting_engine.c](../../projects/c/day013c_nagare_c/src/netting_engine.c), [derivatives_compression.c](../../projects/c/day013c_nagare_c/src/derivatives_compression.c), [contagion_graph.c](../../projects/c/day013c_nagare_c/src/contagion_graph.c), [network_centrality.c](../../projects/c/day013c_nagare_c/src/network_centrality.c), [matrix_solvers.c](../../projects/c/day013c_nagare_c/src/matrix_solvers.c), [systemic_contagion_stress.c](../../projects/c/day013c_nagare_c/src/systemic_contagion_stress.c), [rtgs_rails.c](../../projects/c/day013c_nagare_c/src/rtgs_rails.c), [intraday_lsm.c](../../projects/c/day013c_nagare_c/src/intraday_lsm.c), [intraday_queue_sim.c](../../projects/c/day013c_nagare_c/src/intraday_queue_sim.c), [settlement_finality.c](../../projects/c/day013c_nagare_c/src/settlement_finality.c), [repo_markets.c](../../projects/c/day013c_nagare_c/src/repo_markets.c), [repo_triparty.c](../../projects/c/day013c_nagare_c/src/repo_triparty.c), [ccp_margin.c](../../projects/c/day013c_nagare_c/src/ccp_margin.c), [clearing_waterfall.c](../../projects/c/day013c_nagare_c/src/clearing_waterfall.c), [ccp_default_management.c](../../projects/c/day013c_nagare_c/src/ccp_default_management.c), [margin_procyclicality.c](../../projects/c/day013c_nagare_c/src/margin_procyclicality.c), [liquidity_buffers.c](../../projects/c/day013c_nagare_c/src/liquidity_buffers.c), [liquidity_lcr_nsfr.c](../../projects/c/day013c_nagare_c/src/liquidity_lcr_nsfr.c), [basel_liquidity_ratios.c](../../projects/c/day013c_nagare_c/src/basel_liquidity_ratios.c), [resolution_regimes.c](../../projects/c/day013c_nagare_c/src/resolution_regimes.c), [trade_finance.c](../../projects/c/day013c_nagare_c/src/trade_finance.c), [fx_swap_basis.c](../../projects/c/day013c_nagare_c/src/fx_swap_basis.c), [digital_reserves.c](../../projects/c/day013c_nagare_c/src/digital_reserves.c), [nonbank_intermediation.c](../../projects/c/day013c_nagare_c/src/nonbank_intermediation.c), [credit_valuation.c](../../projects/c/day013c_nagare_c/src/credit_valuation.c), [treasury_cashflow.c](../../projects/c/day013c_nagare_c/src/treasury_cashflow.c), [sovereign_nexus.c](../../projects/c/day013c_nagare_c/src/sovereign_nexus.c), [bilateral_limits.c](../../projects/c/day013c_nagare_c/src/bilateral_limits.c), [counterparty_credit.c](../../projects/c/day013c_nagare_c/src/counterparty_credit.c), [funding_liquidity_risk.c](../../projects/c/day013c_nagare_c/src/funding_liquidity_risk.c), [market_microstructure.c](../../projects/c/day013c_nagare_c/src/market_microstructure.c), [procyclical_feedback.c](../../projects/c/day013c_nagare_c/src/procyclical_feedback.c), [cross_border_clearing.c](../../projects/c/day013c_nagare_c/src/cross_border_clearing.c), [federation_governance.c](../../projects/c/day013c_nagare_c/src/federation_governance.c), [supervisory_stress.c](../../projects/c/day013c_nagare_c/src/supervisory_stress.c), [macro_stress_harness.c](../../projects/c/day013c_nagare_c/src/macro_stress_harness.c).
- **Statistik, Audit, Output & Pengujian**: [stats.c](../../projects/c/day013c_nagare_c/src/stats.c), [audit.c](../../projects/c/day013c_nagare_c/src/audit.c), [audit_diagnostics.c](../../projects/c/day013c_nagare_c/src/audit_diagnostics.c), [policy_optimizer.c](../../projects/c/day013c_nagare_c/src/policy_optimizer.c), [policy_matrix.c](../../projects/c/day013c_nagare_c/src/policy_matrix.c), [scenario_analytics.c](../../projects/c/day013c_nagare_c/src/scenario_analytics.c), [stress_sweeps.c](../../projects/c/day013c_nagare_c/src/stress_sweeps.c), [telemetry_report.c](../../projects/c/day013c_nagare_c/src/telemetry_report.c), [svg_charts.c](../../projects/c/day013c_nagare_c/src/svg_charts.c), [output.c](../../projects/c/day013c_nagare_c/src/output.c), [validation.c](../../projects/c/day013c_nagare_c/src/validation.c), [stages.c](../../projects/c/day013c_nagare_c/src/stages.c), [stage_groups.c](../../projects/c/day013c_nagare_c/src/stage_groups.c), [main.c](../../projects/c/day013c_nagare_c/src/main.c), [selftest.c](../../projects/c/day013c_nagare_c/tests/selftest.c).

---

## 5. Metode & Implementasi

- **Representasi SoA & Zero-Alloc Inner Loop**: `NgPairTable` menyimpan `4.663.440` pasangan berarah dalam array `uint16_t`/`uint8_t` terpisah (~`28 MB`), diaudit dengan bitmap `72.900 × uint64_t` (`missing_pairs = 0`, `self_pairs = 0`).
- **Aritmetika Fixed-Point Bilangan Bulat**: Bobot `16384` (`>> 14`) pada `eval_scenario_core` menjamin setiap pasangan memenuhi `buffered = offer - settled - netted - rejected - lost` tanpa error pembulatan float.
- **Paralelisme Deterministik**: `pthread` membagi rentang skenario `[start_idx, end_idx)` ke `1/2/4/8/10` worker tanpa *shared mutable state* antar-thread, menghasilkan hash identik (`scenarios_hash = ad57cd540fc80974`, `global_hash = 5987e7e90a2a4dd1`).

---

## 6. Target Skala & Perbandingan `day013b` -> `day013c`

| Metrik | `day013b` (Aktual) | Target (`>= x1,25`) | `day013c` (Aktual) | Rasio |
|---|---:|---:|---:|---:|
| Ekosistem | 50 | >= 60 (+20% komp.) | **60** | 1,200x |
| Entitas / Ekosistem | 34 | >= 36 | **36** | 1,059x |
| Total Entitas | 1.700 | >= 2.125 | **2.160** | **1,271x** |
| Peran Kanonis | 550 | >= 688 | **720** | **1,309x** |
| Pasangan Berarah / Skenario | 2.888.300 | >= 3.610.375 | **4.663.440** | **1,615x** |
| Langkah Waktu | 1.032 | >= 1.290 | **1.290** | **1,250x** |
| Skenario Faktorial | 168.750 | >= 210.938 | **225.000** | **1,333x** |
| Tahap | 274 | >= 343 | **343** | **1,252x** |
| Kriteria A Priori | 38 | >= 48 | **48** | **1,263x** |
| SVG XML Valid | 14.800 | >= 18.500 | **19.000** | **1,284x** |
| Entri Manifest Logis | 183.910 | >= 229.888 | **244.439** | **1,329x** |
| Baris Logika C11 | 5.685 | >= 7.107 | **7.192** | **1,265x** |
| Peak RSS | 45,64 MB | <= 1.024 MB | **40,92 MB** | 0,040x |

### Deviasi dari Permintaan Awal
1. **Jumlah Ekosistem**: Ditetapkan tepat **60 ekosistem** (+20% dari 50 pada `13b`), dikompensasi dengan meningkatkan entitas per ekosistem dari `34` menjadi `36` sehingga total entitas menjadi `2.160` (+27,1%) dan pasangan berarah mencapai `4.663.440` (+61,5%).
2. **Falsifikasi Jujur pada 5 Kriteria (`C25`, `C26`, `C29`, `C39`, `C40`)**: Ambang batas pada `SPEC.md` dikunci sebelum eksekusi penuh (`6c65389c7107e84c`) dan tidak diubah pasca-hasil:
   - `C25` (`+0,020093` vs target `+0,060000`, `SE = 0,000212`): `P1_CentralBankRepo` menaikkan `settled_ratio`, namun lebih kecil dari ambang +0,06 karena sebagian aliran terserap ke `buffered_liq`.
   - `C26` (`-0,009927` vs target `-0,025000`, `SE = 0,000115`): `P3_HaircutFloor` menurunkan `lost_ratio` secara signifikan, namun tidak mencapai `-0,025`.
   - `C29` (`-0,005776` vs target `+0,040000`) & `C39`: `P7_EmergencySwapLine` menaikkan penyelesaian di segmen FX (`E13`–`E15`), namun secara agregat lintas 60 segmen sedikit menurunkan `settled_ratio` kotor karena pergeseran ke `netted_liq` dan `buffered_liq`.
   - `C40`: `P8_BalancedPackage` menurunkan `contagion_index` (`C28`: `-0,125949`, `tercapai`) dan `lost_ratio`, bukan menaikkan `settled_ratio` kotor di atas `P0` karena paket seimbang mengalihkan volume ke *multilateral netting* (`netted_ratio`) dan *margin buffer*.

---

## 7. Status Pencapaian Berbasis Bukti

| Kelompok Kriteria | Status | Jumlah | Ringkasan Bukti |
|---|:---:|---:|---|
| Skala & Sumber Daya (`C01`–`C12`) | `tercapai` | 12 | `2.160` entitas, `720` peran, `60` ekosistem, `4.663.440` pasang, `225.000` skenario, `343` tahap, `19.000` SVG, `7.192` baris C11, `40,92 MB` RSS |
| Integritas & Paritas (`C13`–`C24`) | `tercapai` | 12 | `0` gagal neraca, `0` NaN/Inf, paritas dual-run, `workers 1/2/4/8`, `-O0/-O2`, selftest SE-floor (`hampa`) & holed-pair |
| Hipotesis Sentinel (`C27`, `C28`, `C30`, `C31`) | `tercapai` | 4 | `C27` (`+0,068872`), `C28` (`-0,125949`), `C30` (`+0,036486`), `C31` kontrol negatif (`-0,000429`) |
| Hipotesis Sentinel (`C25`, `C26`, `C29`) | `belum tercapai` | 3 | Dilaporkan jujur (`gagal` di JSON) karena efek nyata lebih kecil dari ambang a priori yang dikunci |
| Invarian Domain (`C32`–`C38`, `C41`) | `tercapai` | 8 | Monotonisitas *haircut*, urutan kapasitas, latensi RTGS, netting CCP, stres kedaulatan/fire-sale/bank-run, 30 sampel |
| Invarian Domain (`C39`, `C40`) | `belum tercapai` | 2 | Dilaporkan jujur (`gagal` di JSON): `P7`/`P8` menggeser aliran ke *netting* dan *margin buffer* |
| Reproduksibilitas & Arsip (`C42`–`C48`) | `tercapai` | 7 | Repro 180 baris, `merge_scenarios.py`, `bundle_svgs.py`, `N=24` vs `N=48` drift `0,0591%`, SPEC hash `6c65389c7107e84c` |

- **Tahap (`S001`–`S343`)**: **`343 / 343` lulus**.
- **Kriteria (`C01`–`C48`)**: **`43` `tercapai`, `5` `gagal` (`C25`, `C26`, `C29`, `C39`, `C40`), `0` `hampa`** (kontrol negatif SE-floor di `tests/selftest.c` terbukti mendeteksi varians nol sebagai `"hampa"`).
- **Statistik Agregat 225.000 Skenario** (`telemetry_summary.json`):
  - `settled_ratio`: mean `0,28714` (`sd = 0,07719`, `p05 = 0,17632`, `p50 = 0,27846`, `p95 = 0,42950`)
  - `netted_ratio`: mean `0,32987` (`sd = 0,04966`, `p05 = 0,25386`, `p50 = 0,32346`, `p95 = 0,41068`)
  - `rejected_ratio`: mean `0,14906` (`sd = 0,03717`)
  - `lost_ratio`: mean `0,04523` (`sd = 0,01392`)
  - `contagion_index`: mean `0,27172` (`sd = 0,08825`)
  - `clearing_latency`: mean `2,02385` (`sd = 0,78300`)
- **Konvergensi Sentinel (`N=24` vs `N=48`)**: `max_drift = 0,0591% <= 2,0%` (`C46` `tercapai`).
- **Dual Full Run & Reproduksibilitas**: `scenarios_hash = ad57cd540fc80974`, `global_hash = 5987e7e90a2a4dd1`, SHA-256 `scenarios_all.csv.gz` identik bit-demi-bit antar-run, paritas `-O0` vs `-O2` CSV identik, paritas `workers 1/2/4/8` identik (`856cd3eec1db0c88`), `C42` 180 baris awal identik.

---

## 8. Pemisahan Fakta vs Hipotesis (FAKTA / ASUMSI / HASIL / BATAS MODEL)

- **FAKTA**:
  - `2.160` entitas, `720` peran, `60` ekosistem, `4.663.440` pasangan berarah/skenario, `225.000` skenario dievaluasi dengan `ledger_failures = 0` dan `nan_inf_failures = 0`.
  - Seluruh berkas `scenarios_all.csv.gz` (`6,8 MB`), `svgs_all.tar.gz` (`999 KB`, `19.000` SVG), dan `30` sampel terverifikasi oleh `bundle_svgs.py verify 013c` dan `merge_scenarios.py verify 013c`.
- **ASUMSI**:
  - Bobot interaksi `60×60` antar-segmen, jadwal *haircut* dasar, dan elastisitas guncangan `D0`–`D9` merupakan parameter kalibrasi sintetis pada `eco_rules.c` dan `model.c`.
  - Perturbasi stokastik sentinel (`±2,5%` likuiditas, `±60 bps` *haircut*, `±2,5%` limit) mengasumsikan distribusi seragam independen per replikasi.
- **HASIL**:
  - Netting multilateral (`P2` pada `C27`: `+0,068872`) dan paket seimbang (`P8` pada `C28`: `-0,125949` indeks penularan) menunjukkan efek mitigasi paling konsisten; `P8` juga mengungguli pembatasan eksposur ketat `P4` (`C30`: `+0,036486`).
- **BATAS MODEL**:
  - Model bersifat sintetis diskret, tidak menggunakan data buku pesanan riil, tidak memodelkan strategi *arbitrage* adaptif pelaku pasar secara endogen di luar aturan kebijakan `P0`–`P8`.

---

## 9. Landasan Teori (78 Poin Terstruktur)

1. **Konservasi Likuiditas Bilangan Bulat (`scenarios.c:eval_scenario_core`)**: Jumlah likuiditas ditawarkan sama dengan jumlah terselesaikan, ter-netting, tertolak, hilang (*haircut*/default), dan tersimpan di buffer margin.
2. **Aritmetika Fixed-Point `>> 14` (`scenarios.c:build_eco_pair_weights`)**: Penggunaan skala `16384` menghindari akumulasi galat pembulatan *floating-point* pada `4,66` juta pasangan.
3. **Kliring Jaringan Eisenberg–Noe (`matrix_solvers.c:ng_solve_eisenberg_noe_60`)**: Vektor pembayaran kliring titik-tetap `p = min(p_bar, Pi^T p + e)` pada matriks kewajiban `60×60`.
4. **Proportional Sharing Rule (`matrix_solvers.c:iterate_clearing_fixed_point`)**: Kewajiban antar-ekosistem diselesaikan proporsional terhadap klaim ketika kas dan arus masuk tidak mencukupi.
5. **Biaya Kebangkrutan Rogers–Veraart (`matrix_solvers.c:iterate_clearing_fixed_point`)**: Faktor `default_cost_alpha` menangkap friksi likuidasi aset saat suatu segmen gagal bayar.
6. **DebtRank Sistemik (`network_centrality.c:run_debtrank_propagation`)**: Propagasi tekanan iteratif `H_i` dari segmen pemicu (`E00`, `E25`, `E27`) tanpa penghitungan ganda.
7. **Sentralitas Vektor Eigen (`network_centrality.c:compute_eigenvector_centrality`)**: Mengidentifikasi segmen hub likuiditas melalui iterasi daya atas matriks afinitas.
8. **Sentralitas PageRank Terarah (`network_centrality.c:compute_pagerank_centrality`)**: Mengukur pengaruh relatif segmen dengan faktor redaman `0,85` dan teleportasi seragam.
9. **Sentralitas Katz (`network_centrality.c:compute_katz_concentration`)**: Menjumlahkan jalur pengaruh tertimbang dengan atenuasi `alpha = 0,01`.
10. **Indeks Herfindahl–Hirschman (`collateral_pool.c:ng_collateral_concentration_penalty`)**: Mengukur konsentrasi eksposur agunan lintas 60 segmen.
11. **Procyclicality Haircut (`collateral_haircut.c:tier_procyclical_beta`)**: Kenaikan *haircut* seiring penurunan likuiditas pasar memperketat kapasitas pendanaan.
12. **Fire-Sale Discount (`collateral_haircut.c:compute_fire_sale_discount`)**: Diskon likuidasi paksa proporsional terhadap volatilitas dan *haircut* efektif.
13. **Cliff Downgrade Risk (`collateral_haircut.c:compute_cliff_downgrade_add_on`)**: Lonjakan *haircut* non-linear saat kualitas agunan menembus ambang batas *investment grade*.
14. **Wrong-Way Risk (`collateral_pool.c:ng_collateral_wrong_way_risk_bps`)**: Korelasi positif antara probabilitas gagal bayar pemberi agunan dan penurunan nilai agunan.
15. **Kecepatan Rehipotekasi (`collateral_pool.c:compute_rehypothecation_chain`)**: Pengganda perputaran agunan Tier-1 vs Tier-4 yang teredam saat guncangan repo.
16. **Substitusi & Upgrade Agunan (`collateral_pool.c:ng_collateral_substitution_pass`)**: Transformasi agunan berkualitas rendah menjadi aset layak HQLA menurunkan *haircut* efektif.
17. **Eligibilitas Bank Sentral (`collateral_eligibility_rules.c:check_central_bank_eligibility`)**: Kriteria ketat tingkat kualitas agunan untuk fasilitas repo bank sentral.
18. **Eligibilitas CCP (`collateral_eligibility_rules.c:check_ccp_eligibility`)**: Batas *haircut* maksimum untuk margin awal di lembaga kliring sentral.
19. **Eligibilitas CSA Bilateral (`collateral_eligibility_rules.c:check_bilateral_csa_eligibility`)**: Ambang batas fleksibel dengan penyesuaian sektor non-bank.
20. **Add-on Ketidakcocokan Mata Uang (`collateral_eligibility_rules.c:currency_mismatch_addon_bps`)**: Tambahan *haircut* ketika mata uang agunan berbeda dari kewajiban.
21. **Netting Bilateral (`netting_engine.c:bilateral_offset_efficiency`)**: Saling hapus kewajiban berlawanan antar-pasangan segmen dengan peluruhan selisih tenor.
22. **Kompresi Multilateral (`netting_engine.c:multilateral_compression_gain`)**: Eliminasi siklus kewajiban tertutup lintas segmen melalui novasi CCP.
23. **Rasio Gross-to-Net (`netting_engine.c:ng_analyze_netting_engine`)**: Pengukuran efisiensi penghematan likuiditas dari kompresi multilateral.
24. **Novasi CCP (`netting_engine.c:novation_eligibility_score`)**: Pengalihan kontrak bilateral menjadi eksposur terhadap satu *central counterparty*.
25. **Kompresi Portofolio Derivatif (`derivatives_compression.c:ng_derivatives_compression_eval`)**: Pengurangan nosional kotor tanpa mengubah sensitivitas delta bersih.
26. **Waterfall Gagal Bayar CCP (`clearing_waterfall.c:ng_clearing_waterfall_run`)**: Urutan penyerapan rugi: IM defaulter, DF defaulter, SITG CCP, DF mutualisasi, *assessment*, dan VMGH.
27. **Kecukupan Cover-2 (`clearing_waterfall.c:ng_clearing_cover2_adequacy`)**: Pengujian ketahanan sumber daya kliring terhadap gagal bayar serentak 2 anggota terbesar.
28. **Variation Margin Gains Haircutting (`clearing_waterfall.c:consume_layer`)**: Pemotongan keuntungan VM sebagai lapisan akhir sebelum likuidasi CCP.
29. **Default Management Auction (`ccp_default_management.c:ng_ccp_dmp_simulate`)**: Lelang portofolio anggota gagal bayar dengan *bid shading* dan biaya lindung nilai.
30. **Partial Tear-Up (`ccp_default_management.c:ng_ccp_dmp_simulate`)**: Penghentian paksa kontrak tersisa saat pemulihan lelang di bawah ambang minimum.
31. **Anti-Procyclicality Margin (`margin_procyclicality.c:ng_margin_apc_buffer_apply`)**: Penyangga margin 25% dan lantai stres untuk meredam lonjakan panggilan margin mendadak.
32. **Margin Period of Risk (`margin_procyclicality.c:ng_margin_mpor_scale`)**: Penskalaan akar waktu `sqrt(MPOR)` dari 2 hari menjadi 10 hari untuk risiko likuidasi.
33. **Lookback Stress Window (`margin_procyclicality.c:simulate_lookback_im`)**: Pembobotan campuran periode tenang dan periode stres historis 250 hari.
34. **Liquidity Coverage Ratio (`basel_liquidity_ratios.c:ng_basel_liquidity_evaluate`)**: Rasio stok HQLA terhadap arus kas keluar bersih 30 hari dengan lantai arus masuk 75%.
35. **Kapitalisasi HQLA Level 2A/2B (`basel_liquidity_ratios.c:apply_basel_hqla_caps`)**: Batas maksimum Basel III sebesar 15% untuk Level 2B dan 40% untuk total Level 2.
36. **Net Stable Funding Ratio (`basel_liquidity_ratios.c:ng_basel_asf_factor`)**: Rasio pendanaan stabil tersedia (ASF) terhadap pendanaan stabil dibutuhkan (RSF).
37. **Basel Leverage Ratio Exposure (`basel_liquidity_ratios.c:compute_leverage_exposure_addon`)**: Pengukuran eksposur non-tertimbang risiko termasuk PFE derivatif dan SFT.
38. **Asset Encumbrance (`liquidity_buffers.c:asset_encumbrance_ratio`)**: Penurunan stok HQLA bebas akibat agunan yang telah dijaminkan pada repo/margin.
39. **Stres Arus Keluar 30 Hari (`liquidity_buffers.c:stressed_30d_outflow`)**: Akselerasi *run-off* liabilitas jangka pendek di bawah skenario penarikan dana.
40. **Tangga Arus Kas Treasuri (`treasury_cashflow.c:ng_treasury_cashflow_eval`)**: Analisis kesenjangan jatuh tempo 8 ember tenor (`O/N` s.d. `10Y`).
41. **Horizon Bertahan Hidup (`treasury_cashflow.c:classify_cfp_trigger`)**: Jumlah hari sebelum arus kas kumulatif menjadi negatif dan memicu *Contingency Funding Plan*.
42. **RTGS Liquidity-Saving Mechanism (`intraday_lsm.c:ng_intraday_lsm_solve`)**: Algoritma saling hapus antrean pembayaran *intraday* untuk mencegah *gridlock*.
43. **Profil Jendela Intraday (`rtgs_rails.c:intraday_window_multiplier`)**: Variasi kepadatan pembayaran pada pembukaan pagi, tengah hari, dan *cut-off* akhir hari.
44. **Sender-Limit Throttling (`rtgs_rails.c:sender_limit_throttle`)**: Pembatasan eksposur bilateral pengiriman pembayaran saat likuiditas mengetat.
45. **Simulasi Antrean 1.290 Tick (`intraday_queue_sim.c:ng_intraday_queue_simulate_1290`)**: Pelacakan kedalaman antrean puncak, *gridlock ticks*, dan saldo tak terselesaikan akhir hari.
46. **Finalitas DvP Model 1/2/3 (`settlement_finality.c:eval_dvp_model`)**: Perbandingan penyelesaian kotor (Model 1), bersih efek (Model 2), dan bersih ganda (Model 3).
47. **Kaskade Gagal Serah (`settlement_finality.c:ng_settlement_finality_eval`)**: Amplifikasi kegagalan berantai dan penalti *buy-in* akibat kemacetan penyelesaian.
48. **Covered Interest Parity Deviation (`fx_swap_basis.c:cip_basis_from_funding`)**: Pelebaran basis *cross-currency swap* saat likuiditas pendanaan valas tertekan.
49. **Risiko Herstatt PvP (`fx_swap_basis.c:compute_herstatt_window_risk`)**: Risiko penyelesaian lintas zona waktu ketika satu sisi transaksi valas telah dibayar.
50. **Lelang Swap Line Bank Sentral (`fx_swap_basis.c:swap_line_auction_allocation`)**: Penyaluran likuiditas lintas mata uang untuk meredam dislokasi basis FX.
51. **Struktur Tenor Repo (`repo_markets.c:repo_term_bucket_weight`)**: Kerentanan *rollover* tinggi pada segmen repo *overnight* dibandingkan tenor panjang.
52. **Spread GC vs Special (`repo_markets.c:special_vs_gc_spread_bps`)**: Premi kelangkaan agunan spesifik (*specialness*) saat terjadi *flight-to-quality*.
53. **Stigma Jendela Diskonto (`repo_markets.c:central_bank_window_uptake`)**: Friksi penggunaan fasilitas bank sentral saat *spread* pendanaan melebar.
54. **Alokasi Keranjang Tri-Party (`repo_triparty.c:gc_basket_eligibility_weight`)**: Pengelolaan keranjang *General Collateral* dan penyangga agen kliring tri-party.
55. **XVA Sintetis (`credit_valuation.c:ng_credit_valuation_eval`)**: Dekomposisi penyesuaian valuasi CVA, DVA, FVA, MVA, dan KVA lintas segmen.
56. **EPE di Bawah CSA (`credit_valuation.c:expected_positive_exposure`)**: Pengurangan eksposur positif ekspektasian seiring kenaikan *margin buffer*.
57. **Bank-Sovereign Doom Loop (`sovereign_nexus.c:ng_sovereign_nexus_eval`)**: Umpan balik antara *haircut* obligasi negara, erosi modal bank, dan imbal hasil *rollover*.
58. **Sterilisasi Kebijakan Moneter (`sovereign_nexus.c:compute_sterilization_offset`)**: Peredaman lonjakan *haircut* obligasi negara melalui fasilitas repo dan batas *haircut*.
59. **TLAC / MREL Bail-In (`resolution_regimes.c:tlac_mrel_loss_absorption`)**: Kapasitas penyerapan kerugian internal sebelum membutuhkan likuiditas *bridge bank*.
60. **Protokol Stay Resolusi (`resolution_regimes.c:resolution_stay_effectiveness`)**: Penundaan sementara hak terminasi kontrak derivatif saat lembaga masuk resolusi.
61. **Ring-Fencing Lintas Batas (`cross_border_clearing.c:compute_ringfence_trap_fraction`)**: Likuiditas terperangkap di yurisdiksi lokal mengurangi efisiensi *pooling* global.
62. **Swing Pricing & Redemption Gate (`nonbank_intermediation.c:ng_nonbank_intermediation_eval`)**: Mekanisme perlindungan dana pasar uang dan reksa dana terhadap *run* penarikan.
63. **Arbitrase AP ETF (`nonbank_intermediation.c:etf_authorized_participant_spread`)**: Pelebaran *spread* ETF saat likuiditas aset dasar dan biaya pendanaan meningkat.
64. **Cadangan Aset Digital & De-Peg (`digital_reserves.c:depeg_deviation_bps`)**: Sensitivitas deviasi nilai *stablecoin* terhadap komposisi T-bills dan kecepatan penebusan.
65. **Pembiayaan Perdagangan & SCF (`trade_finance.c:ng_analyze_trade_finance`)**: Keterkaitan antara basis FX, *rollover* L/C, dan penjaminan ECA.
66. **Spiral Leverage-Margin (`procyclical_feedback.c:ng_procyclical_feedback_run`)**: Putaran *deleveraging* paksa yang memperdalam penurunan harga dan menaikkan *haircut*.
67. **Migrasi Peringkat Kredit (`counterparty_credit.c:rating_migration_prob`)**: Transisi probabilitas gagal bayar dan pemangkasan lini kredit bilateral.
68. **Dampak Pasar Kyle's Lambda (`market_microstructure.c:ng_market_microstructure_eval`)**: Sensitivitas harga terhadap arus pesanan bersih saat kedalaman *order book* menyusut.
69. **Tata Kelola Federasi (`federation_governance.c:ng_federation_governance_audit`)**: Deteksi konflik kebijakan antara pengetatan eksposur dan penyediaan likuiditas darurat.
70. **Eskalasi Krisis Multi-Otoritas (`federation_governance.c:ng_federation_governance_audit`)**: Pemetaan tingkat eskalasi dari rutin hingga *resolution college*.
71. **Pembangkit PRNG `NgXoshiro256` (`rng.c:ng_rng_next`)**: Perioda $2^{256}-1$ dengan inisialisasi `SplitMix64` untuk independensi antar-seed.
72. **Hashing Deterministik FNV-1a (`rng.c:ng_fnv1a_bytes`)**: Verifikasi integritas baris skenario, paritas antar-run, dan penguncian `SPEC.md`.
73. **Aturan SE-Floor `1e-9` (`stats.c:ng_stats_eval_one_sample`)**: Pencegahan klaim signifikansi semu `"tercapai"` ketika galat baku mendekati nol (*determined by construction*).
74. **Ukuran Efek Cohen's $d$ (`stats.c:ng_stats_eval_paired_diff`)**: Pelaporan besaran efek terstandar bersama $t$-stat dan SE agar tidak bias oleh ukuran sampel.
75. **Uji Welch Dua-Sampel & Power (`stats.c:ng_stats_eval_welch_two_sample`)**: Validasi silang tanpa asumsi kesamaan varians serta perhitungan daya statistik.
76. **Bootstrap CI95 & Jackknife SE (`stats.c:ng_stats_bootstrap_ci95`, `audit_diagnostics.c`)**: Estimasi interval kepercayaan non-parametrik dan uji sensitivitas *leave-one-out*.
77. **Konvergensi Replikasi `N=24` vs `N=48` (`stats.c:ng_stats_convergence_drift_pct`)**: Verifikasi stabilitas rata-rata stokastik dengan batas hanyutan `<= 2,0%`.
78. **Frontir Pareto & Matriks Minimax (`policy_optimizer.c`, `policy_matrix.c`)**: Evaluasi kebijakan tak terdominasi (*Pareto-efficient*) dan meminimalkan kerugian terburuk lintas gangguan.

---

## 10. Kesimpulan

Proyek `day013c_nagare_c` berhasil mensimulasikan federasi likuiditas, agunan, dan kliring sintetis berskala `2.160` entitas, `720` peran, `60` ekosistem, `4.663.440` pasangan berarah/skenario, dan `225.000` skenario faktorial dalam C11 murni (`7.192` baris logika C11, `0` warning) dengan `peak_rss = 40,92 MB`, `0` gagal konservasi neraca, paritas deterministik dual-run, serta pelaporan jujur `43/48` kriteria `tercapai` dan `5` kriteria `gagal` terhadap ambang a priori yang dikunci sebelum eksekusi.

---

## 11. Jejak Bukti

- **Spesifikasi Terkunci**: [projects/c/day013c_nagare_c/SPEC.md](../../projects/c/day013c_nagare_c/SPEC.md) (FNV-1a: `6c65389c7107e84c`).
- **Hasil Terstruktur**: [outputs/day013c/results.json](../../outputs/day013c/results.json), [outputs/day013c/audits.json](../../outputs/day013c/audits.json), [outputs/day013c/telemetry_summary.json](../../outputs/day013c/telemetry_summary.json), [outputs/day013c/ecosystems.csv](../../outputs/day013c/ecosystems.csv).
- **Arsip & Galeri**: [outputs/day013c/scenarios_all.csv.gz](../../outputs/day013c/scenarios_all.csv.gz) (`6,8 MB`), [outputs/day013c/svgs_all.tar.gz](../../outputs/day013c/svgs_all.tar.gz) (`999 KB`), [outputs/day013c/nagare_gallery.html](../../outputs/day013c/nagare_gallery.html).
