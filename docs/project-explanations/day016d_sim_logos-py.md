# Penjelasan Proyek `day016d` — Logos: Simulasi Federasi Kapasitas Bahasa, Pelatihan, dan Tinjauan Mutu Sintetis (Python 3.11+ + NumPy, Konsep `S10`, Skala `11e15r`)

## 1. Identitas dan Ringkasan Proyek

- **ID Progres**: `day016d` (sesi README ke-`112`, tanggal WITA `2026-12-05`).
- **Nama Proyek & Konsep**: **Logos** (`projects/python/day016d_logos_py`), konsep resmi `S10` (*Penerjemah dan juru bahasa*), jenis `sim`, bahasa `Python 3.11.18` + `NumPy 2.4.6` (`OMP_NUM_THREADS=1`, `OPENBLAS_NUM_THREADS=1`).
- **FAKTA**: Proyek ini mensimulasikan federasi kapasitas bahasa sintetis pada skala `11e15r` (`1.020` entitas, `330` peran kanonis dalam `22` keluarga, `30` ekosistem, `630` langkah, `165` tahap `S001`–`S165`, `1.039.380` pasangan berarah per skenario, dan `9.720` skenario faktorial `10×6×3×2×3×9`).
- **BATAS MODEL**: Seluruh permintaan, kapasitas, skor mutu, pelatihan, entitas, dan hasil bersifat **100% sintetis**; bukan standar mutu terjemahan/juru bahasa nyata dan bukan nasihat operasional.

## 2. Masalah dan Tujuan

- **Pertanyaan yang dijawab**: Bagaimana pelatihan tertarget pasangan bahasa langka (`POL_1`), review buta berisiko (`POL_2`), pool fleksibel lintas pasangan (`POL_3`), spesialis dahulu (`POL_4`), batching dokumen (`POL_5`), memori istilah (`POL_6`), cadangan reviewer (`POL_7`), dan paket seimbang (`POL_8`) memengaruhi mutu lulus pertama, cacat pasca-review, throughput, dan latensi antrean.
- **Pembeda dari Tiga Sim Terbaru**:
  - `projects/go/day016c_dugnad_go`: jadwal sukarela, akumulasi/pemulihan kelelahan, dan dispatch panggilan bersamaan.
  - `projects/cpp/day016b_stoa_cpp`: antrean pinjam-antar perpustakaan, salinan fisik, keausan, dan drift katalog.
  - `projects/c/day016a_cursus_c`: pengiriman hub-spoke, jadwal relai, dan titik serah terlewat.
  - **`day016d_logos_py`**: graf bipartit berarah permintaan-bahasa $\leftrightarrow$ kompetensi penerjemah, pembelajaran jenuh per pasangan bahasa, serta antrean tinjauan buta berkapasitas terbatas yang mengubah mutu dan latensi.
- **Cek Duplikasi**: Pencarian pada `docs/project-explanations/` dan `docs/ROADMAP.md` (untuk kata kunci `penerjemah`, `juru bahasa`, `interpreter`, `translation`, `language-pair`, `competency training`, `blind review`, `terminology memory`, dan empat label S10) hanya menemukan satu baris perbandingan performa bahasa di `day008f_sim_supply-chain-octalingual.md`. Tidak ada proyek sebelumnya untuk kasus `S10` Logos.

## 3. Apa yang Dikerjakan Proyek

- **FAKTA**: Skrip `run.py` mengeksekusi mode `small` (`270` skenario), `run` (`9.720` skenario penuh via `multiprocessing` konteks `spawn`), `workers` (`1/2/4/8`), `bench`, dan `finalize`.
- **Keluaran utama di `outputs/day016d/`**:
  - `scenarios_all.csv.gz` (`363 KB`, `9.720` baris dengan kolom pertama `_scenario` dan kolom wajib `observed_pairs`, `missing_pairs`, `self_pairs`).
  - `samples/sc_00000.csv`–`sc_00059.csv` (`60` sampel terlacak).
  - `traces/trace_all_016d.csv.gz` (`154 KB`, trace referensi dan skenario sentinel).
  - `svgs_all.tar.gz` (`577 KB`, `6.555` SVG valid XML dari `6` jenis grafik berbeda) + `24` sampel SVG terlacak (`fig_00000.svg`–`fig_00023.svg`).
  - `stages/manifest_summary.tsv` (`165` tahap `S001`–`S165`, `19.687` entri manifest logis).
  - `results.json` (`10 KB`, `15` kriteria dan `9` ringkasan CRN kebijakan).

## 4. Uraian Kode

| Berkas | Fungsi / Kelas Nyata | Tanggung Jawab |
|---|---|---|
| `logos/rng.py` | `splitmix64`, `derive_seed`, `make_generator`, `fnv1a_bytes`, `vectorized_pair_noise` | Seeding `PCG64`, derau pasangan `uint64` vektor, dan hash FNV-1a 64-bit (`PY-05`, `SLB-07`). |
| `logos/registry.py` | `build_registry`, `audit_registry` | Membangun `330` peran (`22×15`), `30` ekosistem (`4` terkunci S10 + `26` sintetis), dan `1.020` entitas (`34` per ekosistem). |
| `logos/capability.py` | `init_competencies`, `UpdateSaturatingCompetency`, `TRAINING_REGIMES` | Kompetensi Beta-terbatas dan pembelajaran jenuh `eta * effort * (1 - comp)` dengan pengurangan kapasitas kini. |
| `logos/quality_queue.py` | `ProcessBlindReviewQueue`, `ReviewLedger` | Antrean review buta berkapasitas terbatas yang menurunkan cacat pasca-review dan menambah latensi + ledger independen. |
| `logos/model.py` | `BuildDirectedLanguagePairGraph`, `generate_language_pair_demands`, `RequestLedger`, `DISRUPTIONS`, `POLICIES` | Graf bipartit berarah, `3` pola permintaan (`Balanced`, `Zipf/Pareto`, `DeterministicBurst`), `10` gangguan, `9` kebijakan, dan ledger permintaan. |
| `logos/pairs.py` | `PairsWorkspace`, `EvaluateAllPairsVectorized` | Evaluasi vektor NumPy atas `1.039.380` pasangan berarah dengan bitmap `uint8` pra-alokasi per worker. |
| `logos/scenarios.py` | `run_one`, `run_batch`, `build_full_grid`, `run_ecosystem_benchmarks` | Grid `9.720` skenario, paralelisme `multiprocessing` `spawn` berurut ID, dan benchmark `30` ekosistem. |
| `logos/stats.py` | `evaluate_crn`, `paired_stats`, `median_and_mad` | Kontras CRN `R=30` replikasi, `H1`–`H3`, uji interaksi `POL_8`, dan plasebo bit-identik. |
| `logos/eco_rules.py`, `ecosystem_profiles.py` | `build_ecosystem_rules`, `audit_all_ecosystem_profiles` | Aturan operasi, dinamika, dan audit profil untuk `E00`–`E29`. |
| `logos/domain_diagnostics.py`, `policy_analysis.py` | `run_full_grid_diagnostics`, `detect_policy_tradeoffs`, `evaluate_pol8_interaction_stress` | Diagnostik invarian grid, detektor trade-off non-monoton, dan stress-test interaksi `POL_8`. |
| `logos/bipartite_metrics.py`, `queue_analytics.py`, `federation_ledger.py` | `compute_bipartite_coverage`, `compute_queue_stability`, `compute_federation_balance` | Entropi cakupan graf bipartit, Hukum Little antrean, dan rekonsiliasi neraca federasi. |
| `logos/competency_curves.py`, `review_triage.py`, `terminology_memory.py`, `dispatch_rules.py`, `schedule_capacity.py`, `routing_latency.py`, `complexity_model.py` | `simulate_competency_trajectory`, `evaluate_risk_triage`, `update_terminology_memory`, `allocate_by_rule`, `compute_shift_availability`, `compute_routing_latency`, `sample_complexity_mix` | Modul analitik domain untuk kurva jenuh, triage tingkat-2, memori istilah, aturan matching, shift overlap, latensi routing, dan kompleksitas diskret. |
| `logos/output.py`, `report_svg.py`, `stages.py`, `audit.py`, `trace_audit.py` | `write_scenarios_csv`, `generate_all_svgs`, `write_stage_manifests`, `check_hand_fixtures`, `validate_trace_csv` | Penulis CSV deterministik, `6.555` SVG (`6` jenis), manifest `165` tahap, fixture, dan validator trace. |
| `tests/test_selftest.py` | `test_logos_selftest` | Tepat `1` fungsi tes (`PY-04`, `UMM-01`) memverifikasi PRNG, registry, fixture, all-pairs + lubang, sensitivitas, paritas `1` vs `4` (`spawn`), dan plasebo bit-identik. |

## 5. Metode dan Alur Kerja

1. **ASUMSI Model Sintetis**: Seluruh parameter grid (`10×6×3×2×3×9`), gangguan (`D0`–`D9`), pelatihan (`TR_0`–`TR_5`), pola permintaan (`DEM_0`–`DEM_2`), kebijakan (`POL_0`–`POL_8`), dan `26` ekosistem tambahan dikunci di `projects/python/day016d_logos_py/SPEC.md` (`spec_lock_hash`: `5a83c9dd65502f90fe80fce4b58cc133f8aa8fd23ef67cb4dfd68d28ee21a7ae`) sebelum *full run*.
2. **Alur Eksekusi**: `OMP_NUM_THREADS=1` dan `OPENBLAS_NUM_THREADS=1` disetel sebelum impor `numpy`; setiap sel lingkungan memakai seed `PCG64` deterministik; `630` tick mensimulasikan pelatihan jenuh (`UpdateSaturatingCompetency`), graf bipartit berarah (`BuildDirectedLanguagePairGraph`), dan antrean review (`ProcessBlindReviewQueue`), diikuti evaluasi vektor `1.039.380` pasangan berarah (`EvaluateAllPairsVectorized`).
3. **Verifikasi Arsip**: `bundle_svgs.py bundle/verify 016d` dan `merge_scenarios.py verify 016d` dijalankan sebelum `finalize` menulis `outputs/day016d/results.json`.

## 6. Output yang Ditargetkan

- `15` kriteria a priori (`C01`–`C15`) untuk skala `11e15r` (`9.720` skenario), `330` peran, bitmap all-pairs (`self_pairs=0`), trace valid, dua ledger independen (`residual=0`), metrik finite, fixture hitung tangan, `>=20/30` ekosistem berbeda, determinisme 2 full run & worker `1/2/4/8`, volume output (`>=6.555` SVG `<=15.360 B`, `>=19.440` manifest), `0` kolom konstan, `vacuous_flags=[]`, CRN `8/8` tuas hidup + `H1`–`H3` + interaksi `POL_8` + plasebo, verifikasi arsip bit-per-bit, serta portabilitas Python (`OMP=1`, `/tmp`, `>=2.775` baris logika).

## 7. Status Pencapaian

| Kriteria | Status | Bukti Terukur |
|---|---|---|
| `C01_ExactDimensions` | `tercapai` | `ent=1020 role=330 eco=30 steps=630 stages=165 sc=9720` (`results.json`) |
| `C02_RoleCoverage` | `tercapai` | `unused=0 min_role=3 dup=0 eco_mis=0` |
| `C03_AllPairsBitmap` | `tercapai` | `observed_pairs=1039380 missing=0 self_pairs=0`; kontrol lubang `missing=1` & sensitivitas lulus |
| `C04_ReferenceTrace` | `tercapai` | `traces/trace_all_016d.csv.gz` (`154 KB`, `trace_valid=True`) |
| `C05_IndependentLedgers` | `tercapai` | `ledger_fail=0` (`request_residual=0`, `review_residual=0` pada seluruh `9.720` skenario) |
| `C06_FiniteBounds` | `tercapai` | `non_finite=0 oob=0` |
| `C07_HandFixtures` | `tercapai` | `fixtures=True` (`check_hand_fixtures`) |
| `C08_EcosystemDistinct` | `tercapai` | `distinct=30/30` ekosistem |
| `C09_DeterminismParity` | `tercapai` | `det_csv_fnv1a=362cff89ad13d01f`, `run1_hash=362cff89ad13d01f`, `run2_hash=362cff89ad13d01f`, `small_csv_fnv1a=c589eb31fbf684a3`, `workers 1/2/4/8=c589eb31fbf684a3` |
| `C10_OutputVolumes` | `tercapai` | `9.720` baris, `6.555` SVG (`6` jenis, `998`–`4.697 B`, `6.555` hash unik), `19.687` entri manifest |
| `C11_NoConstantColumns` | `tercapai` | `constant_columns=0` pada `9` kolom metrik |
| `C12_AntiVacuous` | `tercapai` | `vacuous_flags=[]`, lantai `SE >= 1e-6` |
| `C13_CRNAndHypotheses` | `tercapai` | `live=8/8`, `H1 t=3.70`, `H2 t=-18.03 (rev_wait t=16.74)`, `H3 t=7.14 (req_wait t=9.77)`, `INT_POL8 t=-5.90`, `Placebo t=0.00` |
| `C14_ArchiveAndSchema` | `tercapai` | `bundle_svgs.py verify 016d` OK (`6555` berkas), `merge_scenarios.py verify 016d` OK (`9720` baris, `0` mismatch), `spec_lock_hash` cocok |
| `C15_ScopePortabilityDocs` | `tercapai` | `logical_lines=2784`, `total_lines=3283`, `OMP_NUM_THREADS=1`, uji `/tmp` lulus (`c589eb31fbf684a3`), `report.ipynb` valid `SLB-06` |

## 8. Catatan Deviasi dan Kegagalan

- **HASIL**: Seluruh `15/15` kriteria berstatus `tercapai` dan `0` kolom `hampa`.
- **Deviasi `scripts/compare_sim_code.py`**: Skrip bawaan repo hanya memindai `src/*.c` dan `src/*.cpp` sehingga mengembalikan `baris=0, domain_spesifik=0.0%` saat dijalankan langsung pada proyek Python. Pembandingan langsung baris logika Python yang dinormalisasi terhadap `day016c_dugnad_go`, `day016b_stoa_cpp`, dan `day016a_cursus_c` menghasilkan **`95,86%`** (vs Go) dan **`100,00%`** (vs C++/C) domain-spesifik.
- **Deviasi `samples/sc_*.csv`**: Kolom `_scenario` pada `scenarios_all.csv` dipisahkan dari `samples/sc_00000.csv`–`sc_00059.csv` agar konsisten dengan `scripts/merge_scenarios.py verify 016d`.

## 9. Landasan Teori (36 Poin Terkait Kode Nyata)

1. **PRNG PCG64** (`logos.rng.make_generator`): Generator *Permuted Congruential* 64-bit bebas state global yang aman untuk pekerja `multiprocessing` `spawn` (`PY-05`).
2. **SplitMix64 Seed Derivation** (`logos.rng.derive_seed`): Fungsi pencampur 64-bit untuk menurunkan benih independen per sel lingkungan tanpa korelasi antar-skenario.
3. **Vectorized Pair Hashing** (`logos.rng.vectorized_pair_noise`): Hash `uint64` tervektorisasi di NumPy atas `(sc_id, i, j)` untuk derau pasangan deterministik tanpa loop Python.
4. **FNV-1a 64-bit Checksum** (`logos.rng.fnv1a_bytes`): Hash integritas byte-demi-byte atas CSV dan SVG (`offset=14695981039346656037`, `prime=1099511628211`).
5. **Isolasi Thread BLAS (`OMP_NUM_THREADS=1`)** (`run.py`, `tests/test_selftest.py`): Pembatasan thread OpenMP/OpenBLAS sebelum impor NumPy mencegah non-determinisme reduksi paralel (`PY-06`).
6. **Distribusi Beta untuk Kompetensi Awal** (`logos.capability.init_competencies`): Penarikan kompetensi pasangan bahasa berbatas pada $[0.05, 0.98]$ dengan bentuk $(\alpha_i, \beta_i)$ per entitas.
7. **Pembelajaran Jenuh (Saturating Competency)** (`logos.capability.UpdateSaturatingCompetency`): Persamaan $\Delta c = \eta \cdot \text{effort} \cdot (1 - c)$ yang menunjukkan hasil marjinal menurun saat kompetensi mendekati batas atas.
8. **Asimtotik Kurva Kompetensi** (`logos.competency_curves.simulate_competency_trajectory`): Keseimbangan jangka panjang antara laju pembelajaran $\eta \cdot \text{effort}$ dan peluruhan keterampilan tidak terlatih.
9. **Trade-off Kapasitas Pelatihan Kini vs Mutu Masa Depan** (`logos.capability.UpdateSaturatingCompetency`): Alokasi usaha pelatihan menyusutkan kapasitas layanan aktif pada tick berjalan (`cap_shrink_frac`).
10. **Graf Bipartit Berarah Pasangan Bahasa** (`logos.model.BuildDirectedLanguagePairGraph`): Pemetaan permintaan $(l_{\text{src}} \to l_{\text{dst}})$ ke penerjemah/juru bahasa berkompetensi sesuai dan berkapasitas tersedia.
11. **Distribusi Permintaan Seimbang vs Zipf/Pareto Terpotong** (`logos.model.generate_language_pair_demands`): Model ekor berat diskret ($w_k \propto k^{-1.35}$) untuk merepresentasikan pasangan bahasa langka (`DEM_1`).
12. **Rotasi Burst Deterministik** (`logos.model.generate_language_pair_demands`): Pola lonjakan periodik yang menggeser pasangan bahasa panas setiap `15` tick (`DEM_2`).
13. **Kompleksitas Dokumen Diskret** (`logos.complexity_model.sample_complexity_mix`): Penarikan multinomial atas `4` kelas kompleksitas (`Routine`–`Critical`) dengan ramp lambat `D7_ComplexitySpike`.
14. **Antrean Tinjauan Buta Berkapasitas Terbatas** (`logos.quality_queue.ProcessBlindReviewQueue`): Penyaringan keluaran berisiko di bawah ambang $\tau_q$ yang menurunkan `postreview_defect_rate` dengan biaya latensi `review_wait_p95_tick`.
15. **Triage Risiko & Eskalasi Reviewer Kedua** (`logos.review_triage.evaluate_risk_triage`): Stratifikasi beban tinjauan ke tingkat reviewer kedua berdasarkan skor risiko gabungan kompleksitas dan mutu awal.
16. **Memori Istilah Sintetis & Penalti Usang** (`logos.terminology_memory.update_terminology_memory`): Peningkatan konsistensi pada dokumen berulang (`POL_6`) disertai penalti keusangan glosarium saat kompleksitas melonjak.
17. **Batching Dokumen & Trade-off Throughput-Latensi** (`logos.model.BuildDirectedLanguagePairGraph`, `POL_5`): Peningkatan throughput penyelesaian per tick dengan konsekuensi kenaikan waktu tunggu median batch.
18. **Pool Fleksibel Lintas Pasangan** (`logos.model.BuildDirectedLanguagePairGraph`, `POL_3`): Realokasi kapasitas berlebih dari pasangan berkompetensi tinggi (`>= 0.58`) dengan biaya koordinasi.
19. **Aturan Matching Berbasis Kompetensi & Eskalasi** (`logos.dispatch_rules.allocate_by_rule`): Perbedaan alokasi antara `RULE_0_FIFO`, `RULE_1_HighestCompetency`, dan `RULE_2_CapacityBoundedEscalation`.
20. **Hukum Kekekalan Ledger Permintaan** (`logos.model.RequestLedger`): Neraca independen `opened = completed + rejected + cancelled + backlog_end` (`residual = 0`).
21. **Hukum Kekekalan Ledger Review** (`logos.quality_queue.ReviewLedger`): Neraca independen `flagged = completed + unresolved + expired` (`residual = 0`).
22. **Hukum Little pada Antrean Penerjemahan** (`logos.queue_analytics.compute_queue_stability`): Hubungan $\text{WIP} \approx \lambda \cdot W$ antara throughput penyelesaian dan waktu tunggu median.
23. **Evaluasi All-Pairs Berarah Tervektorisasi** (`logos.pairs.EvaluateAllPairsVectorized`): Penilaian seluruh $1.039.380$ pasangan `(i, j)`, `i != j`, menggunakan penyiaran array NumPy (`SLB-04`).
24. **Audit Bitmap `uint8` $1020^2$** (`logos.pairs.PairsWorkspace`): Verifikasi cakupan `missing_pairs == 0` dan `self_pairs == 0` dari bitmap pra-alokasi per worker.
25. **Kontrol Negatif Lubang & Sensitivitas Pasangan** (`tests/test_selftest.py`): Penghilangan 1 bit pasangan (`missing=1`) dan perturbasi atribut entitas membuktikan audit all-pairs sensitif dan tidak ditulis statis.
26. **Entropi Cakupan Pasangan Bipartit** (`logos.bipartite_metrics.compute_bipartite_coverage`): Pengukuran keragaman distribusi pasangan bahasa $H = -\sum p_k \log_2 p_k$ dalam bit.
27. **Ketidaktersediaan Pergantian Shift** (`logos.schedule_capacity.compute_shift_availability`): Pemodelan penurunan kapasitas serentak saat jendela pergantian shift (`D6_ScheduleOverlap`).
28. **Propagasi Latensi Routing Node** (`logos.routing_latency.compute_routing_latency`): Kenaikan tunda komunikasi simpul koordinasi dan peluang pelanggaran SLA saat `D8_RoutingLatency`.
29. **Common Random Numbers (CRN)** (`logos.scenarios.run_one`, `logos.stats.evaluate_crn`): Pengendalian varians lintas `9` kebijakan dengan sel acak identik per replikasi (`R=30`).
30. **Uji-t Berpasangan & Lantai SE** (`logos.stats.paired_stats`): Uji signifikansi dengan batas bawah $\text{SE} \ge 10^{-6}$ dan deteksi klaim `hampa` ($|t| > 10^3$ atau $|d| > 50$).
31. **Uji Interaksi Kebijakan `POL_8`** (`logos.stats.evaluate_crn`, `logos.policy_analysis.evaluate_pol8_interaction_stress`): Pengukuran deviasi sub-aditif akibat batas kapasitas bersama antara `POL_1` dan `POL_2`.
32. **Kontrol Negatif Plasebo Bit-Identik** (`tests/test_selftest.py`, `logos.stats.evaluate_crn`): Permutasi label kebijakan dengan aliran `PCG64` identik `POL_0` (`t=0.00`).
33. **Paralelisme `multiprocessing` Konteks `spawn`** (`logos.scenarios.run_batch`): Pembagian blok skenario statis dan penggabungan terurut ID skenario untuk paritas `1/2/4/8` worker.
34. **Reduksi Deterministik `math.fsum`** (`logos.stats.paired_stats`, `logos.queue_analytics`): Penjumlahan floating-point presisi penuh bebas urutan paralel.
35. **Enam Struktur Grafik SVG Berbeda** (`logos.report_svg.generate_all_svgs`): Pembuatan `6.555` berkas SVG valid XML dengan `<rect>`, `<polyline>`+`<polygon>`, `<circle>`, graf bipartit `<line>`+`<path>`, whisker CI, dan heatmap.
36. **Kompresi Arsip Deterministik** (`Makefile`, `bundle_svgs.py`, `merge_scenarios.py`): Pengarsipan `.csv.gz` (`gzip -n -9`) dan `.tar.gz` (`mtime=0`) terverifikasi bit-per-bit.

## 10. Kesimpulan dan Batasan

- **HASIL**: Simulasi **Logos** (`day016d_logos_py`) berhasil diimplementasikan dalam Python 3.11+ + NumPy, menyelesaikan dua *full run* `9.720` skenario dalam `78,65 s` dan `80,95 s` (`8` `spawn` worker, RSS `115,05 MB` / `115,25 MB`), dengan hash FNV-1a identik `362cff89ad13d01f`, `8/8` tuas kebijakan hidup, `3/3` hipotesis & `2` trade-off terkonfirmasi, plasebo `t=0.00`, serta **`15/15` kriteria `tercapai`**.
- **BATAS MODEL**: Seluruh parameter kompetensi, kompleksitas dokumen, dan `26` ekosistem tambahan adalah konstruksi sintetis untuk pengujian mekanisme antrean dan pembelajaran jenuh, bukan data atau standar layanan bahasa nyata.

## 11. Referensi dan Jejak Bukti

- Spesifikasi terkunci: `projects/python/day016d_logos_py/SPEC.md` (SHA-256: `5a83c9dd65502f90fe80fce4b58cc133f8aa8fd23ef67cb4dfd68d28ee21a7ae`)
- Kode sumber Python: `projects/python/day016d_logos_py/run.py`, `projects/python/day016d_logos_py/logos/*.py`, `projects/python/day016d_logos_py/tests/test_selftest.py`, `projects/python/day016d_logos_py/report.ipynb`
- Keluaran & bukti audit: `outputs/day016d/results.json` (`det_csv_fnv1a`: `362cff89ad13d01f`, `run1_hash`: `362cff89ad13d01f`), `outputs/day016d/scenarios_all.csv.gz`, `outputs/day016d/svgs_all.tar.gz`, `outputs/day016d/traces/trace_all_016d.csv.gz`
- Standar acuan: `docs/standar/UMUM.md`, `docs/standar/SIM.md`, `docs/standar/SIM_BAHASA.md`, `docs/standar/BAHASA_PYTHON.md`, `docs/PENGEMBANGAN_200QB.md` (baris `S10`).
