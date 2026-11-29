# day011d — Mottainai: Manajemen Simbiosis Industri Sirkular (Python)

> **Cakupan Sintetis**: Seluruh entitas (`ENT_000`–`ENT_543`), harga, parameter mutu/kontaminasi, profil proses, emisi sintetis, benchmark, dan keluaran dalam proyek ini bersifat **100% sintetis**. Keluaran merupakan metrik model konseptual dan **bukan** data operasional pabrik dunia nyata maupun penilaian siklus hidup (LCA) dunia nyata.

---

## 1. Identitas dan Ringkasan Proyek

- **ID Progress**: `day011d`
- **Tanggal**: `2026-11-30` (WITA / `Asia/Makassar`)
- **Topik**: Mottainai: Manajemen Simbiosis Industri Sirkular
- **Jenis**: `sim`
- **Bahasa**: `python` (Python 3.11.18 + NumPy 2.4.6 lokal tanpa paket jaringan eksternal)
- **Direktori Proyek**: `projects/python/day011d_mottainai_circular_industry_python/`
- **Ringkasan Tujuan**: Membangun simulasi deterministik federasi simbiosis industri sirkular berskala **544 entitas**, **176 peran kanonis** (`22 × 8`), **16 ekosistem industri sirkular**, **51.840 skenario faktorial**, **336 langkah waktu**, **295.392 interaksi berarah per skenario** (`544 × 543`), dan **88 tahap (`S01`–`S88`)**, lengkap dengan konservasi aliran material bilangan bulat eksak serta perbandingan 9 kebijakan insentif/pengelolaan.

---

## 2. Masalah dan Tujuan

**Pertanyaan yang dijawab**:
1. Bagaimana dinamika pencocokan penawaran material sisa antarindustri (`544 × 543 = 295.392` pasangan berarah per skenario) memengaruhi rasio pemulihan, penolakan mutu, substitusi material virgin, dan pemerataan antar-ekosistem?
2. Bagaimana 9 kebijakan insentif/tata kelola (`POL_0_NoIncentive` hingga `POL_8_BalancedPackage`) berkinerja pada grid faktorial `51.840` skenario dan replikasi berpasangan *Common Random Numbers* (CRN)?
3. Apakah konservasi aliran material ($\text{in} = \text{reused} + \text{recovered} + \text{rejected} + \text{rule\_lost} + \text{stored}$) dan cakupan *all-pairs* berarah `295.392` terpenuhi secara deterministik pada seluruh skenario dan variasi jumlah worker (`1/2/4/8`)?

**Pemisahan Epistemik**:
- **FAKTA**: Seluruh struktur kode, 176 peran, 544 entitas, 16 ekosistem, 88 tahap, 39 unit test, audit bitmap `295.392`, dan dua *full run* `51.840` skenario telah diimplementasikan dan dijalankan di lingkungan lokal.
- **ASUMSI**: Parameter biaya proses, ambang kontaminasi (ppm), elastisitas substitusi virgin, serta bobot kompatibilitas lintas-ekosistem dimodelkan secara sintetis untuk menguji sensitivitas kebijakan dan integritas neraca material.
- **HASIL**: Keluaran kuantitatif terukur dari `out/results.json`, `51.840` berkas CSV skenario, `4.096` berkas SVG, serta trace referensi `295.392` baris.
- **BATAS MODEL**: Model bersifat konseptual/sintetis; tidak merepresentasikan kontrak legal aktual, regulasi EPR yurisdiksi nyata, maupun inventori emisi LCA dunia nyata.

---

## 3. Apa yang Dikerjakan Proyek

Sistem membaca konfigurasi deterministik dan membangun graf interaksi berarah lengkap untuk 544 fasilitas/organisasi di 16 ekosistem (`34` entitas per ekosistem). Untuk setiap dari `51.840` skenario, mesin mengevaluasi seluruh `295.392` pasangan berarah pada horison `336` langkah waktu menggunakan aritmetika vektorial NumPy berbasis bilangan bulat *fixed-point* (`kg_eq`), menghasilkan keluaran CSV per skenario, agregat 16 ekosistem, kontras kebijakan CRN, 4.096 grafik SVG, galeri HTML, dan `results.json`.

---

## 4. Uraian Kode

| Modul (`src/`) | Tanggung Jawab Utama |
| :--- | :--- |
| `config.py` | Konstanta skala (`NUM_ENTITIES=544`, `NUM_ROLES=176`, `NUM_ECOSYSTEMS=16`, `NUM_STEPS=336`, `TOTAL_SCENARIOS=51840`), definisi `ECOSYSTEMS`, profil gangguan, mutu, harga virgin, logistik balik, kontrak, kebijakan, dan `APRIORI_CRITERIA`. |
| `rng.py` | PRNG deterministik `DeterministicRNG` (SplitMix64), derivasi seed per-skenario/entitas (`scenario_seed`, `entity_seed`), serta `fnv1a_bytes` dan `sha256_bytes`. |
| `roles_catalog.py` | Katalog 176 peran (`build_roles_catalog`) dalam 22 keluarga × 8 peran dan matriks kompatibilitas `176 × 176` (`build_role_compat_matrix`). |
| `role_jobdesks_176.py` | Spesifikasi eksplisit `ROLE_JOBDESKS_176` berisi `RoleJobdeskSpec` unik (ID, nama, keluarga, jobdesk, KPI, SLA) untuk `RL000`–`RL175`. |
| `role_dispatch_engine.py` | Protokol aksi 22 keluarga peran (`FAMILY_INTERACTION_PROTOCOLS`, `dispatch_role_interaction`). |
| `entities_registry.py` | Registry `544` entitas (`ENT_000`–`ENT_543`) dengan `34` entitas/ekosistem (`build_entities_registry`, `audit_registry`, `build_entity_vectors`). |
| `entity_state_machine.py` | Transisi state operasional entitas (`READY`, `BUFFERED`, `HIGH_UTIL`, `AUDIT_WATCH`) melalui `transition_entity_state`. |
| `materials.py` | Kelas `MaterialFlowLedger` dan fungsi `evaluate_lot_conversion` dengan konservasi massa bilangan bulat eksak serta `verify_material_fixtures`. |
| `material_specs_db.py` | Matriks spesifikasi mutu `16 × 9 = 144` entri (`build_material_quality_matrix`). |
| `ecosystems.py` | Perhitungan metrik spesifik tiap 16 ekosistem (`compute_ecosystem_specific_metrics`) dan benchmark kontrol (`run_ecosystem_control_benchmarks`). |
| `ecosystem_simulators.py` | 16 simulator proses khusus (`simulate_steel_loop` hingga `simulate_demolition_exchange`). |
| `ecosystem_fixtures_16.py` | `HAND_FIXTURES_48` (48 fixture hitung tangan: 16 ekosistem × 3 rezim) dan `verify_48_ecosystem_fixtures`. |
| `ecosystem_benchmarks_16.py` | Ambang benchmark a priori `BENCHMARK_SPECS_16` dan `verify_16_ecosystem_benchmarks`. |
| `cross_eco_synergy.py` | 26 jalur pertukaran produk sampingan lintas-ekosistem (`CROSS_ECOSYSTEM_LINKS`). |
| `interactions.py` | Tabel statis 295.392 pasangan (`build_all_pairs_tables`), evaluator skenario vektorial (`evaluate_scenario`), dan audit bitmap (`audit_pair_bitmap`). |
| `policies.py` & `policy_mechanisms.py` | 9 kebijakan (`POLICY_SPECS`) dan perhitungan arus kas insentif/biaya (`compute_policy_cashflow`). |
| `contract_market.py` | Negosiasi kontrak, escrow, penalti kontaminasi, dan biaya pencarian (`evaluate_contract_negotiation`). |
| `disruption_shocks.py` | Trajektori 336 langkah untuk 8 profil gangguan (`build_disruption_trajectory`). |
| `temporal_scheduler.py` | Distribusi dan audit jadwal 336 langkah (`analyze_temporal_schedule`). |
| `material_flow_graph.py` | Matriks aliran 16×16 (`build_ecosystem_flow_matrix`, `compute_symbiosis_graph_summary`). |
| `scenario.py` | Generator grid `51.840` skenario (`build_factorial_jobs`), eksekusi paralel (`run_factorial`), dan studi CRN (`run_crn_sentinel_study`). |
| `analytics.py` & `circularity_metrics.py` | Sapuan sensitivitas 6 faktor, frontier Pareto kebijakan, dan `CircularityScorecard`. |
| `svg_templates.py`, `svg_gen.py`, `svg_gallery_index.py` | Generator 4.096 SVG valid XML ≤ 15 KB (`generate_svg_suite`), galeri HTML, dan auditor tautan (`verify_gallery_links`). |
| `stages_ad.py`, `stages_eh.py`, `stage_catalog_88.py`, `stage_validators.py` | Eksekusi 88 tahap (`S01`–`S88`), katalog `STAGE_CATALOG_88`, dan validator manifest/skema. |
| `audit_suite.py`, `benchmarks_report.py`, `io_ctx.py`, `selftest.py`, `main.py` | Audit batas & anti-hampa (`run_anti_vacuous_audit`), replay deterministik (`verify_scenario_replay`), `RunContext`, dan CLI `main.py`. |

---

## 5. Metode dan Alur Kerja

1. **Inisialisasi Registry**: `build_roles_catalog` membentuk 176 peran (`22 × 8`), `build_entities_registry` memetakan `544` entitas (`34`/ekosistem, setiap peran dipakai `3`–`4` kali).
2. **Prahitung All-Pairs**: `build_all_pairs_tables` membentuk seluruh `295.392` pasangan berarah `(i, j)` (`i != j`) dan menjadwalkannya secara deterministik ke `336` langkah waktu.
3. **Evaluasi Skenario**: `evaluate_scenario` menerapkan profil gangguan, kontaminasi, harga virgin, kapasitas logistik balik, aturan kontrak, dan kebijakan pada ke-295.392 pasangan menggunakan operasi array integer NumPy dengan konservasi massa eksak ($\text{residual} = 0$).
4. **Agregasi & CRN**: `run_factorial` menjalankan `51.840` skenario paralel across `8` worker, diikuti studi CRN berpasangan (`48 × 16 × 9 = 6.912` evaluasi) dan sapuan sensitivitas.
5. **Visualisasi & Audit**: `generate_svg_suite` menghasilkan `4.096` SVG tervalidasi XML, lalu `audit_output_dir` memverifikasi seluruh `51.840` CSV dan `4.096` SVG.

---

## 6. Output yang Ditargetkan

- `544` entitas, `176` peran, `16` ekosistem, `336` langkah, `88` tahap, `51.840` skenario.
- `295.392` pasangan berarah per skenario dengan `missing_pairs=0` dan `self_pairs=0`.
- Minimal `51.840` CSV skenario, `3.456` SVG valid XML ≤ 15 KB, `56.000` berkas total, dan `7.000` baris sumber efektif Python.

---

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
| :--- | :--- | :--- |
| `C01_ExactDimensions` | `tercapai` | `544` entitas, `176` peran, `16` ekosistem, `336` langkah, `88` tahap, `51.840` skenario (`out/results.json`). |
| `C02_RoleCoverage` | `tercapai` | `unused_roles=0`, `min_entities_per_role=3`, `unique_role_jobdesks=176` (`stages/S08_registry_fixture.json`). |
| `C03_AllPairsCoverage` | `tercapai` | `audit --out out`: `51.840` CSV, `bad_csvs=0` (`expected=295392, observed=295392, missing=0, self=0`). |
| `C04_ReferenceTrace` | `tercapai` | `traces/reference_trace_sc00000.csv` memuat `295.392` baris pasangan berarah + `48` trace sentinel. |
| `C05_MaterialBalance` | `tercapai` | `max_balance_residual_kg=0` pada seluruh `51.840` skenario (`out/results.json`). |
| `C06_FiniteBounds` | `tercapai` | Seluruh metrik finite dan dalam batas (`check_finite_and_bounds`). |
| `C07_HandFixtures` | `tercapai` | `verify_material_fixtures` dan `verify_48_ecosystem_fixtures` (`48/48` lulus, `mismatches=0`). |
| `C08_EcosystemDistinct` | `tercapai` | 16 rasio pemulihan ekosistem berbeda (`0.146151` pada `E7_BUILD_MINERALS` hingga `0.370246` pada `E10_WATER_REUSE`). |
| `C09_DeterminismParity` | `tercapai` | Paritas worker `1/2/4/8` (`c92b805653e5ecc3`) dan dua *full run* identik (`det_csv=3ac894d0e1f5a0cd`, `det_svg=ebb7ff4eb326211e`). |
| `C10_OutputVolumes` | `tercapai` | `51.840` CSV, `4.096` SVG (maks `2.064` byte), `56.092` berkas total, `7.072+` baris efektif Python. |
| `C11_AntiVacuous` | `tercapai` | `vacuous_flags=[]` (`out/results.json`). |
| `C12_SyntheticScope` | `tercapai` | Seluruh artefak dan laporan eksplisit dibatasi pada model sintetis. |

---

## 8. Jika Belum Tercapai atau Belum Diketahui

Seluruh 12 kriteria a priori telah berstatus `tercapai` pada implementasi lokal dan verifikasi pasca-eksekusi. Tidak ada `vacuous_flags` yang aktif.

---

## 9. Landasan Teori (20 Konsep dalam Kode)

1. **Simbiosis Industri (Industrial Symbiosis)**: Pertukaran aliran material sisa dan energi antar-fasilitas berbeda (`cross_eco_synergy.py`: `CROSS_ECOSYSTEM_LINKS`, 26 jalur pertukaran lintas-ekosistem).
2. **Konservasi Massa (Mass Balance Accounting)**: Prinsip kekekalan materi $\text{in} = \text{reused} + \text{recovered} + \text{rejected} + \text{rule\_lost} + \text{stored}$ menggunakan aritmetika integer `kg_eq` (`materials.py`: `MaterialFlowLedger`).
3. **Gerbang Kontaminasi (Contamination Threshold Gate)**: Penolakan lot ketika `eff_contam > tol_ppm` dan penalti yield proporsional rasio kontaminasi (`materials.py`: `evaluate_lot_conversion`, `interactions.py`).
4. **Degradasi Mutu Material (Downcycling / Quality Degradation)**: Penurunan fraksi hasil guna sebesar `base_degrade_bp // 3` per transfer (`config.py`, `interactions.py`).
5. **Cascading Material (Timber & Packaging Cascade)**: Pemanfaatan bertingkat sebelum pemulihan energi atau daur ulang akhir (`ecosystems.py`, `ecosystem_simulators.py`: `simulate_timber_cascade`, `simulate_pack_return`).
6. **Substitusi Material Virgin (Virgin Displacement)**: Pengurangan kebutuhan bahan baku primer dan emisi sintetis terhindarkan (`ecosystems.py`, `interactions.py`: `virgin_displaced_kg`).
7. **Graf Berarah Lengkap (Complete Directed All-Pairs Graph)**: Evaluasi seluruh $N(N-1) = 544 \times 543 = 295.392$ interaksi berarah per skenario (`interactions.py`: `build_all_pairs_tables`).
8. **Verifikasi Cakupan Bitmap (Bit-Packed Coverage Bitmap)**: Struktur `uint64` padat untuk membuktikan `observed_pairs=295392`, `missing_pairs=0`, `self_pairs=0` (`interactions.py`: `audit_pair_bitmap`).
9. **Desain Faktorial Penuh (Full Factorial Experimental Design)**: Grid $8 \times 9 \times 5 \times 4 \times 4 \times 9 = 51.840$ kombinasi skenario (`scenario.py`: `build_factorial_jobs`).
10. **Common Random Numbers (CRN)**: Pasangan evaluasi dengan seed identik lintas 9 kebijakan pada 48 sentinel × 16 replikasi untuk menurunkan varians pembanding (`scenario.py`: `run_crn_sentinel_study`).
11. **Interval Kepercayaan 95% (Wald CI95)**: Estimasi $\bar{x} \pm 1.96 \cdot s/\sqrt{n}$ untuk rata-rata dan selisih berpasangan CRN (`scenario.py`).
12. **PRNG SplitMix64**: Generator acak deterministik 64-bit tanpa ketergantungan state global OS (`rng.py`: `splitmix64_next`, `DeterministicRNG`).
13. **Hashing Deterministik FNV-1a 64-bit & SHA-256**: Verifikasi paritas bit-identik antar-worker dan antar-*run* (`rng.py`: `fnv1a_bytes`, `io_ctx.py`).
14. **Indeks Gini Pemerataan (Equity Gini Coefficient)**: Ukuran ketimpangan rasio pemulihan antar 16 ekosistem (`interactions.py`: `equity_gini`).
15. **Frontier Pareto Kebijakan (Multi-Objective Pareto Frontier)**: Identifikasi kebijakan tak-terdominasi pada ruang `(total_cost_k, recovery_ratio)` (`analytics.py`: `compute_policy_pareto_frontier`).
16. **Mekanisme Insentif Pigouvian (Subsidi & Biaya Pembuangan)**: Penyesuaian biaya bersih material sekunder vs virgin melalui `secondary_subsidy_per_t` dan `disposal_fee_per_t` (`policies.py`, `policy_mechanisms.py`).
17. **Kontrak & Escrow Simbiosis (Take-Back & Smart Clearing)**: Pemodelan friksi transaksi, jaminan escrow, dan biaya pencarian saat penawaran ditolak (`contract_market.py`: `evaluate_contract_negotiation`).
18. **Penjadwalan Temporal Deterministik**: Distribusi merata 295.392 interaksi ke 336 langkah waktu (`temporal_scheduler.py`: `analyze_temporal_schedule`).
19. **Mesin State Operasional Fasilitas**: Transisi state (`READY`, `BUFFERED`, `HIGH_UTIL`, `AUDIT_WATCH`) berbasis utilisasi dan tingkat penolakan (`entity_state_machine.py`).
20. **Audit Anti-Hampa (Anti-Vacuous Verification)**: Deteksi otomatis hasil degenerat/konstan pada skenario, ekosistem, dan kebijakan (`audit_suite.py`: `run_anti_vacuous_audit`).

---

## 10. Kesimpulan dan Batasan

Proyek `day011d` berhasil mengimplementasikan dan memverifikasi simulasi simbiosis industri sirkular berskala penuh (`544` entitas, `176` peran, `16` ekosistem, `51.840` skenario, `295.392` pasangan berarah/skenario) dengan konservasi material eksak (`residual = 0`) dan paritas deterministik lintas worker `1/2/4/8` maupun dua *full run*. Keterbatasan utama adalah sifat seluruh parameter proses, harga, dan emisi yang sepenuhnya sintetis serta evaluasi interaksi per skenario yang diagregasi secara deterministik tanpa dinamika pasar multi-tahun dunia nyata.

---

## 11. Referensi dan Jejak Bukti

- Kode sumber & tes: `projects/python/day011d_mottainai_circular_industry_python/src/` dan `tests/` (`39` tes unit lulus).
- Keluaran kanonis & `results.json`: `outputs/day011d/results.json`, `outputs/day011d/scenarios/`, `outputs/day011d/svgs/`, `outputs/day011d/traces/reference_trace_sc00000.csv`, `outputs/day011d/mottainai_gallery.html`.
- Referensi konseptual: literatur simbiosis industri (Kalundborg-style byproduct exchange), ekonomi sirkular (material circularity & cascading), dan teknik reduksi varians CRN (Law, *Simulation Modeling and Analysis*).
