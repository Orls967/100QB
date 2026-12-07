# Kairos (S33): Simulasi Federasi Gawat Darurat dan Dispatch Ambulans Sintetis

**Proyek:** `projects/rust/day019d_kairos_rs` · **Hari/Sesi:** `day019d` (`2026-12-08`, WITA) · **Bahasa:** Rust 2021 (tanpa crate eksternal, `#![forbid(unsafe_code)]`) · **Skala:** `11e15` (`97.200` skenario) · **Status:** `15/15` kriteria tercapai

> [!NOTE]
> **Lingkup Sintetis:** Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis abstrak; bukan data klinis, bukan protokol medis, dan bukan perencanaan layanan darurat.

---

## 1. Ringkasan Eksekutif & Lingkup Sintetis

**[FAKTA]** `day019d_kairos_rs` (*Kairos*) merupakan simulasi federasi gawat darurat dan *dispatch* ambulans sintetis (`kode_konsep: S33`) pada skala `11e15`. Model ini mengoordinasikan `1.020` entitas yang dipetakan ke `330` peran (`min = 3` entitas per peran) dan `30` ekosistem layanan darurat di atas `10` klaster selama `630` langkah waktu (*ticks*) dan `165` tahap (*stages*), menghasilkan `97.200` skenario independen dan `1.039.380` pasangan berarah per skenario (`1020 × 1019 = 1.039.380`).

**[HASIL]** Eksekusi penuh 8 *worker* selesai dalam `64.088 ms` (`~64,1` detik) tanpa galat dengan `run1_hash = run2_hash = det_csv_fnv1a = c550f7c293bac128`, `worker_parity_fnv1a = affe946cb1f29b91` (identik di 1, 2, 4, dan 8 *worker* serta mode `dev` vs `release`), `det_svg_fnv1a = 034fc639322cccaa`, `spec_lock_hash = cde98ebcf2ffb4a9d3c8916a56ba12a94749508060c484b0ebb381a5f60fdc69`, `manifest_entries = 105.500`, `svg_count = 6.600`, dan `logic_lines_non_catalog = 2.801`. Seluruh `15/15` kriteria biner (`C01`–`C15`) dan `3/3` hipotesis (`H1`–`H3`) berstatus `tercapai` / `supported = true` dengan `vacuous_flags = []`, `constant_columns = 0`, serta `max_ledger_residual = 0`.

---

## 2. Pembedaan Konsep `S33` & Pencarian Duplikasi

**[FAKTA]** Sebelum implementasi, dilakukan pencarian frasa domain pada `docs/project-explanations/` dan `docs/ROADMAP.md` untuk frasa `emergency department`, `ambulance dispatch`, `EmergencyRooms`, `AmbulanceBases`, `TraumaCenters`, dan `CallCenters`, dengan hasil `0` kecocokan.

**[ASUMSI]** Konsep `S33` berfokus pada tiga subsistem gawat darurat sintetis yang saling terkait: (1) triase dan antrean pasien di UGD (*Emergency Rooms / Trauma Centers*) dengan pemisahan pasien kritis vs non-kritis dan risiko *boarding*, (2) *dispatch* panggilan masuk di *CallCenters* menuju armada ambulans (*AmbulanceBases*) dengan penalti *under-triage* dan *unnecessary dispatch*, dan (3) transpor pra-rumah-sakit serta *handover* ambulans yang dipengaruhi oleh kemacetan jalan, *diversion* ke RS lain, dan cadangan ambulans kritis.

---

## 3. Arsitektur Graf, Registry, & 30 Ekosistem

**[FAKTA]** `KairosRegistry` (`src/registry.rs`) membangun topologi lengkap tanpa *self-pair*:
- **Entitas & Klaster:** `1.020` entitas terdistribusi merata pada `10` klaster `C0`–`C9` (`102` entitas/klaster).
- **Peran & Ekosistem:** `330` peran (`min_entitas_per_peran = 3`) tersebar di `30` ekosistem `KairosEcosystem` (`src/capacity.rs`) yang mencakup `EmergencyRooms`, `AmbulanceBases`, `TraumaCenters`, `CallCenters`, serta 26 ekosistem penunjang dan telemetri sintetis di `7` kelompok `EmsRoleGroup` (`HospitalER`, `PrehospitalFleet`, `CallDispatch`, `ClinicalSupport`, `CoordinationOps`, `FleetLogistics`, `TelemetryAlert`) dengan jumlah entitas `[136, 136, 102, 238, 170, 102, 136]`.
- **Audit All-Pairs (`src/pairs.rs`):** `evaluate_all_pairs` memindai seluruh `1.039.380` pasangan berarah per skenario memakai *workspace* pra-alokasi `PairsWorkspace` sehingga `missing_pairs = 0`, `self_pairs = 0`, dan `loop_allocs = 0`.

---

## 4. Mekanisme Inti & Tiga Neraca Independen

**[FAKTA]** Setiap langkah waktu (`0..630`) dalam `execute_kairos_scenario` (`src/model.rs`) mengeksekusi tiga modul mekanistik dengan neraca konservasi independen:
1. **`PatientLedger` (`src/triage.rs` — `triage_and_treat_patients`):** Melacak aliran pasien datang (`arrived`), tertangani kritis/non-kritis (`treated`), tertunda/menunggu (`waiting`), dialihkan (*diverted*), dan *boarding* sehingga `patient_ledger_residual = 0`.
2. **`CallLedger` (`src/dispatch.rs` — `answer_and_dispatch_calls`):** Melacak panggilan masuk, tersaring protokol triase, *under-triage*, *unnecessary dispatch*, dan antrean panggilan sehingga `call_ledger_residual = 0`.
3. **`AmbulanceLedger` (`src/transport.rs` — `transport_and_handover`):** Melacak unit armada tersedia, dalam perjalanan (*en route*), di lokasi, *handover* di UGD, serta *idle hours* sehingga `ambulance_ledger_residual = 0`.

**[HASIL]** Pada seluruh `97.200` skenario, `max_ledger_residual = 0` dan `non_finite_count = 0`.

---

## 5. Grid Skenario, Gangguan, & Sembilan Kebijakan

**[FAKTA]** `KairosScenario` (`src/scenarios.rs`) memfaktorialkan `97.200` skenario atas kombinasi:
- `9` kebijakan (`POL_0` *Baseline* hingga `POL_8` *PlaceboZeroLabel*; `10.800` skenario per kebijakan),
- `8` gangguan `EmsDisruption` (antara lain *BaselineNominal*, *RoadGridlock*, *ErBoardingSpike*, *CallStorm*, *FleetMaintenance*, *MassCasualtyPulse*, *DiversionCascade*, *CombinedCrisis*),
- rezim kedatangan panggilan (`9`), rezim keterlambatan jalan (`5`), tingkat kapasitas (`4`), dan aturan *dispatch* (`6`).

Setiap skenario memperoleh aliran PRNG deterministik terpisah (*Common Random Numbers*, `KairosRng` berbasis `KairosSplitMix` di `src/rng.rs`) sehingga perbedaan antarkebijakan bebas dari variasi *seed* acak.

---

## 6. Hasil Utama, Hipotesis `H1`–`H3`, Interaksi, & Plasebo

**[HASIL]** Ringkasan CRN per kebijakan dari `outputs/day019d/results.json`:

| Kebijakan | `treated_mean` | `dispatched_mean` | `crit_resp_mean` | `low_wait_mean` | `er_crowd_mean` | `trans_time_mean` | `unnec_disp_mean` | `under_triage_mean` | `idle_hours_mean` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `POL_0` (Baseline) | `6457.68` | `6797.70` | `5.0378` | `1.9298` | `18.8388` | `6.4776` | `1567.43` | `236.16` | `2565.22` |
| `POL_1` | `6447.97` | `6618.82` | `4.1311` | `1.3570` | `13.3208` | `6.4774` | `1525.48` | `236.20` | `2768.27` |
| `POL_2` | `6865.50` | `6857.51` | `5.0378` | `0.1731` | `1.3945` | `8.2914` | `1581.50` | `236.23` | `2497.28` |
| `POL_3` | `6294.18` | `6309.85` | `5.0379` | `0.4024` | `3.9290` | `6.4776` | `696.23` | `627.33` | `3028.35` |
| `POL_4` | `6468.91` | `6782.77` | `5.0380` | `0.9569` | `28.6035` | `6.4772` | `1563.96` | `236.14` | `2579.75` |
| `POL_5` | `5266.24` | `6767.83` | `3.8288` | `7.4617` | `58.9041` | `6.4773` | `1560.43` | `236.16` | `2609.50` |
| `POL_6` | `6457.64` | `6797.40` | `5.0382` | `1.9281` | `18.8222` | `5.3113` | `1567.47` | `236.17` | `2565.05` |
| `POL_7` | `6464.23` | `6855.07` | `5.0377` | `2.1442` | `20.8084` | `6.4774` | `1580.89` | `236.17` | `2471.93` |
| `POL_8` (Placebo) | `6453.23` | `6733.13` | `4.0303` | `1.6726` | `16.4166` | `6.4775` | `1552.22` | `236.14` | `2643.28` |

**[HASIL]** Evaluasi hipotesis dan interaksi (`evaluate_kairos_hypotheses`):
- **`H1_POL5_CriticalReserveLowWait` (`supported = true`, `vacuous = false`):** Cadangan ambulans kritis (`POL_5`) menurunkan waktu respons kritis (`crit_resp`: `5.0378 -> 3.8288`, `effect_a = 24.01%`, `t_a = 189.21`, `d_a = 5.7576`) namun menaikkan waktu tunggu kasus ringan (`low_wait`: `1.9298 -> 7.4617`, `effect_b = 290.42%`, `t_b = 96.28`, `d_b = 2.9297`, `se_min = 0.006319`).
- **`H2_POL2_DiversionTransport` (`supported = true`, `vacuous = false`):** Pengalihan beban UGD (`POL_2`) menekan *ER crowding* (`18.8388 -> 1.3945`, `effect_a = 92.60%`, `t_a = 147.72`, `d_a = 1.4215`) namun memperpanjang waktu transpor rata-rata (`6.4776 -> 8.2914`, `effect_b = 28.00%`, `t_b = 594.00`, `d_b = 5.7158`, `se_min = 0.003053`).
- **`H3_POL3_NurseTriageUnder` (`supported = true`, `vacuous = false`):** Triase perawat ketat (`POL_3`) mengurangi *unnecessary dispatch* (`1567.43 -> 696.23`, `effect_a = 55.58%`, `t_a = 805.12`, `d_a = 7.7473`) dengan konsekuensi kenaikan *under-triage* (`236.16 -> 627.33`, `effect_b = 165.64%`, `t_b = 828.11`, `d_b = 7.9685`, `se_min = 0.472370`).
- **Interaksi `POL_1 × POL_2`:** `er_crowding_non_additivity = 20.540123` (non-aditif substantif).
- **Kontrol Plasebo:** `placebo_control.bit_identical_to_control_zero_label = true`.

---

## 7. Audit 15 Kriteria & Determinisme

**[FAKTA]** Seluruh `15/15` kriteria (`C01`–`C15`) dievaluasi secara biner di `evaluate_kairos_criteria` (`src/stats.rs`) pada `outputs/day019d/results.json`:

| ID | Status | Nilai | Ambang | Catatan Verifikasi |
|---|---|---:|---:|---|
| `C01_DimensionsExact` | `tercapai` | `97200` | `97200` | `entitas=1020, peran=330, tahap=165, skenario=97200` |
| `C02_RoleCoverageAndAssignment` | `tercapai` | `3` | `3` | `min_entitas_per_peran=3` |
| `C03_AllPairsAudit` | `tercapai` | `1039380` | `1039380` | `missing_pairs=0, self_pairs=0` |
| `C04_ReferenceTraceValid` | `tercapai` | `630` | `630` | `ref_rows=630, sentinel_rows=180` |
| `C05_IndependentLedgersZeroResidual` | `tercapai` | `0` | `0` | `max_residual=0` |
| `C06_FiniteAndBoundedMetrics` | `tercapai` | `0` | `0` | `non_finite=0` |
| `C07_HandComputedFixtures` | `tercapai` | `1` | `1` | `hand_fixtures_ok=true` |
| `C08_EcosystemControlSubstantiveDiff` | `tercapai` | `30` | `30` | `30 ekosistem gawat darurat berbeda substantif` |
| `C09_DeterminismAndWorkerParity` | `tercapai` | `1` | `1` | `run1==run2=true, worker_parity_ok=true` |
| `C10_Tier11e15Volumes` | `tercapai` | `105500` | `105470` | `svg=6600 (types=6, max_b=436), manifest_entries=105500` |
| `C11_NoConstantMetricColumns` | `tercapai` | `0` | `0` | `constant_columns=0` |
| `C12_AntiVacuousAudit` | `tercapai` | `0` | `0` | `0 flag hampa` |
| `C13_CRNAndHypotheses` | `tercapai` | `3` | `3` | `policies=9, hyp_didukung=3/3, all_se_ok=true` |
| `C14_ArchiveAndSpecLockIntegrity` | `tercapai` | `1` | `1` | `archive_verified=true, spec_len=64` |
| `C15_RustPortabilityAndTheory` | `tercapai` | `2801` | `2775` | `logic_lines_non_catalog=2801` |

---

## 8. Volume Output, Arsip, & Komputasi

**[FAKTA]** Artefak keluaran di `outputs/day019d/`:
- `scenarios_all.csv.gz` (`5,3 MB`, `97.200` baris data; diverifikasi dengan `merge_scenarios.py verify 019d`: `status='OK'`, `rows=97200`, `sample_mismatch=0`).
- `svgs_all.tar.gz` (`219 KB`, `6.600` berkas SVG dalam `6` tipe bagan; `svg_min_bytes=284`, `svg_median_bytes=334`, `svg_max_bytes=436`, `svg_unique_hashes=6600`; diverifikasi `bundle_svgs.py verify 019d`: `status='OK'`, `files=6600`, `mismatch=0`).
- `manifest.txt.gz` (`254 KB`, `105.500` entri logis, `manifest_bytes=3.957.824`).
- `samples/` (`60` sampel CSV), `stages/` (`165` tahap terindeks oleh `write_stages`), dan `traces/` (`630` baris jejak referensi + `180` baris sentinel oleh `write_kairos_traces`).

---

## 9. Landasan Teori & Pemetaan ke Fungsi Nyata (`45` Butir Unik)

1. **Deterministic SplitMix64 PRNG:** `KairosSplitMix` (`src/rng.rs`) membangkitkan aliran bilangan acak pseudo-deterministik 64-bit per skenario.
2. **Common Random Numbers (CRN):** `KairosRng` (`src/rng.rs`) memisahkan stream kebisingan kebijakan agar pembandingan `POL_0`–`POL_8` bebas varian acak.
3. **FNV-1a 64-bit Output Hashing:** `fnv1a_bytes` (`src/rng.rs`) menghitung sidik jari kanonik CSV, SVG, dan paritas *worker*.
4. **Domain-Separated Pairwise Noise:** `pair_noise_u64` (`src/rng.rs`) menghasilkan gangguan pasangan berarah $(i,j)$ secara independen tanpa ketergantungan urutan *thread*.
5. **Fixed-Precision Deterministic Formatting:** `format_f6` (`src/rng.rs`) menstandarkan serialisasi numerik lintas platform dan profil `dev`/`release`.
6. **Complete Directed Graph Without Self-Loops:** `KairosRegistry` (`src/registry.rs`) membangun `1.020 × 1.019 = 1.039.380` pasangan berarah per skenario.
7. **Clustered Facility Topology:** `summarize_ems_cluster_weights` (`src/capacity.rs`) menyeimbangkan beban antar-10 klaster `C0`–`C9`.
8. **Role-Coverage Lower Bound:** `KairosRole` (`src/registry.rs`) menjamin minimal `3` entitas untuk setiap dari `330` peran gawat darurat.
9. **Multi-Ecosystem Capacity Heterogeneity:** `KairosEcosystem` (`src/capacity.rs`) memodelkan 30 ekosistem dengan bobot UGD dan kemacetan jalan berbeda.
10. **Ecosystem Spread Verification:** `check_ecosystem_spread` (`src/capacity.rs`) memastikan adanya variasi substantif antar-30 ekosistem.
11. **ER Surge Headroom Curve:** `compute_er_surge_headroom` (`src/capacity.rs`) memodelkan penurunan ruang tunggu efektif saat arus kedatangan meningkat.
12. **Fleet Availability Curve:** `compute_fleet_availability_curve` (`src/capacity.rs`) menghubungkan keterlambatan jalan dengan ketersediaan armada.
13. **Weighted EMS Pressure Index:** `compute_weighted_ems_index` (`src/capacity.rs`) mengagregasi benchmark ekosistem berbobot beban UGD.
14. **Dispatch Saturation Index:** `compute_dispatch_saturation_index` (`src/capacity.rs`) menggabungkan rasio panggilan/armada dan penalti *ER boarding*.
15. **Headroom Min-Mean-Max Profiling:** `compute_ems_headroom_profile` (`src/capacity.rs`) merangkum profil sebaran kapasitas antar-ekosistem.
16. **Surge Tier Classification:** `classify_surge_tier` (`src/capacity.rs`) mengklasifikasikan kondisi ke `GREEN_NOMINAL`, `AMBER_ELEVATED`, atau `RED_DIVERSION`.
17. **Zero-Allocation All-Pairs Audit:** `evaluate_all_pairs` bersama `PairsWorkspace` (`src/pairs.rs`) memverifikasi seluruh pasangan berarah dengan `loop_allocs = 0`.
18. **Patient Conservation Ledger:** `PatientLedger` (`src/triage.rs`) memelihara neraca masuk, tertangani, tertunda, dan dialihkan dengan residu `0`.
19. **Priority Triage & Acuity Mixing:** `triage_and_treat_patients` dan `compute_acuity_mix_metrics` (`src/triage.rs`) memisahkan penanganan kasus kritis vs non-kritis.
20. **ER Boarding Congestion Feedback:** `estimate_boarding_pressure` (`src/triage.rs`) menghitung tekanan *boarding* yang menghambat *handover* ambulans.
21. **Call Conservation Ledger:** `CallLedger` (`src/dispatch.rs`) menjamin seluruh panggilan masuk terpetakan tepat ke keputusan *dispatch* atau antrean.
22. **Under-Triage vs Over-Triage Trade-off:** `answer_and_dispatch_calls` (`src/dispatch.rs`) memodelkan kompromi penyaringan perawat antara *unnecessary dispatch* dan *under-triage*.
23. **Call Center Throughput Telemetry:** `compute_call_center_metrics` (`src/dispatch.rs`) mengevaluasi tingkat layanan dan rasio beban pusat panggilan.
24. **Triage Diversion Ratio:** `estimate_triage_diversion_ratio` (`src/dispatch.rs`) mengukur fraksi panggilan yang dialihkan akibat saturasi UGD.
25. **Ambulance Fleet Conservation Ledger:** `AmbulanceLedger` (`src/transport.rs`) menyeimbangkan total jam armada aktif, transpor, *handover*, dan *idle*.
26. **Diversion-Induced Transport Penalty:** `transport_and_handover` (`src/transport.rs`) memodelkan pertambahan waktu tempuh saat pengalihan RS aktif.
27. **Handover Turnaround Efficiency:** `compute_handover_efficiency` (`src/transport.rs`) mengukur efisiensi serah-terima pasien di UGD.
28. **Multi-Shock Disruption Taxonomy:** `EmsDisruption` (`src/scenarios.rs`) memisahkan delapan rezim gangguan operasional sintetis.
29. **Dispatch Rule Parameterization:** `DispatchRule` (`src/scenarios.rs`) memvariasikan aturan prioritas penugasan ambulans di grid faktorial.
30. **Full Factorial Scenario Grid:** `KairosScenario` (`src/scenarios.rs`) membangun seluruh `97.200` konfigurasi skenario secara deterministik.
31. **Coupled 630-Tick Discrete-Time Evolution:** `execute_kairos_scenario` (`src/model.rs`) mengintegrasikan modul triase, *dispatch*, dan transpor per langkah.
32. **Work-Stealing / Chunked Parallel Determinism:** `execute_kairos_parallel` (`src/lib.rs`) menjalankan skenario paralel tanpa ketergantungan urutan penggabungan.
33. **Hand-Computed Unit Fixtures:** `verify_ems_fixtures` (`src/audit.rs`) memvalidasi kasus uji analitik yang dihitung manual.
34. **Aggregate Bounds & Route Audit:** `audit_kairos_outcomes`, `check_route_hist`, dan `validate_kairos_bounds` (`src/audit.rs`) memeriksa batas fisik dan keterbatasan nilai.
35. **Reference & Sentinel Trace Logging:** `write_kairos_traces` (`src/audit.rs`) menuliskan `630` baris jejak skenario acuan dan `180` baris sentinel.
36. **165-Stage Partitioned Provenance:** `kairos_stage_group` dan `write_stages` (`src/stages.rs`) memetakan seluruh `165` tahap eksekusi.
37. **CRN Policy Mean & SE Aggregation:** `summarize_kairos_policies` (`src/stats.rs`) menghitung rata-rata dan *standard error* 9 kebijakan.
38. **Welch-Style Paired/CRN Effect & Cohen's d:** `evaluate_kairos_hypotheses` (`src/stats.rs`) menguji `H1`–`H3` lengkap dengan arah efek, nilai-$t$, ukuran efek $d$, dan *non-additivity* `POL_1 × POL_2`.
39. **Anti-Vacuous & Constant-Column Detection:** `evaluate_kairos_criteria` (`src/stats.rs`) mendeteksi metrik konstan maupun klaim hampa secara otomatis.
40. **Stratified Regime Breakdown:** `summarize_ems_disruptions`, `summarize_call_regimes`, `summarize_road_regimes`, `summarize_capacity_tiers`, dan `summarize_dispatch_rules` (`src/stats.rs`) merangkum profil hasil tiap faktor.
41. **Multi-Type Deterministic SVG Rendering:** `emit_kairos_svgs` (`src/report_svg.rs`) menghasilkan `6.600` bagan SVG unik (`6` tipe bagan) dengan batas ukuran ketat (`<= 436 B`).
42. **Non-Catalog Logical Line Accounting:** `count_kairos_rust_lines` (`src/output.rs`) memverifikasi pemisahan baris logis non-katalog (`2.801 >= 2.775`).
43. **Streaming CSV & Stratified Sample Writer:** `write_kairos_csv_and_samples` (`src/output.rs`) menulis keluaran penuh dan `60` berkas sampel tanpa beban memori berlebih.
44. **Manifest Provenance Indexing:** `write_kairos_manifest` (`src/output.rs`) mencatat `105.500` entri terindeks beserta panjang bita.
45. **Spec-Lock SHA-256 & Binary Criterion Serialization:** `spec_sha256_hex` dan `write_kairos_results_json` (`src/output.rs`) mengunci hash `SPEC.md` dan menulis `results.json` murni dari hasil komputasi biner.

---

## 10. Keragaman Kode & Uji Portabilitas

**[FAKTA]** Evaluasi kemiripan kode dan portabilitas:
- `scripts/compare_sim_code.py` melaporkan `baris=0, identik=0 (0.0%), domain_spesifik=0.0%` terhadap `day019c_hanami_rs`, `day018k_madang_rs`, dan `day019a_xenia_rs` (karena skrip bawaan hanya memindai berkas C/C++).
- Pemeriksaan Python baca-saja atas berkas `src/**/*.rs` setelah menghapus komentar `//` dan normalisasi spasi menunjukkan indeks Jaccard: `0.1206` vs `day019c_hanami_rs` (`shared=629`), `0.0266` vs `day018k_madang_rs` (`shared=111`), dan `0.1699` vs `day019a_xenia_rs` (`shared=605`).
- **Uji Portabilitas `/tmp`:** Salinan proyek di `/tmp/kairos_tmp_test` lulus `make selftest` (`1` tes integrasi) dan `make small` dengan `small_csv_fnv1a = affe946cb1f29b91`, identik dengan `cargo run` (mode `dev`). `cargo clippy --all-targets -- -D warnings` bersih (`0` peringatan) dan tidak ditemukan penggunaan `.mul_add(`.

---

## 11. Deviasi & Batas Model

- **Deviasi:** Tidak ada deviasi dari standar `8cfda5083bc0b7bcb9fd96485622ca2bbbf097fe308e5b55a350a652a8d635cd`; seluruh parameter `11e15`, jumlah kriteria (`15`), batas berkas (`<= 60`), dan batas commit (`<= 15`) terpenuhi.
- **Batas Model:** Seluruh dinamika triase, *dispatch*, waktu tunggu, pengalihan, dan *boarding* merupakan konstruksi matematis sintetis untuk keperluan audit komputasional dan tidak merepresentasikan sistem layanan darurat dunia nyata.
