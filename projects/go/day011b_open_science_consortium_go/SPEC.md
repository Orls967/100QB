# SPEC.md — `day011b`: Atlas Konsorsium Sains Terbuka Nawasagara (Go)

> Seluruh aktor, data, benchmark, ekosistem riset, dan hasil dalam proyek ini bersifat **100% sintetis** untuk simulasi konsorsium sains terbuka. Proyek ini tidak membuat klaim tentang mutu riset atau performa disiplin nyata.

---

## 1. Skala & Upscale dari `day011a` (Semua ≥ +25%)

- **Entitas Unik**: `336` (`ENT_000`–`ENT_335`, `+31,25%` dari `256`).
- **Peran Kanonis**: `104` (`RL000`–`RL103`, `13` keluarga × `8` peran, `+33,33%` dari `78`).
- **Ekosistem Riset**: `9` (`E0`–`E8`, `+28,57%` dari `7`), dibagi `38` entitas pada `3` ekosistem (`E0`–`E2`) dan `37` entitas pada `6` ekosistem (`E3`–`E8`).
- **Horison Waktu**: `192` langkah waktu per skenario.
- **Interaksi All-Pairs Berarah**: `336 × 335 = 112.560` pasangan berarah per skenario (`+72,43%` dari `65.280`), `expected_pairs=112560`, `observed_pairs=112560`, `missing_pairs=0`, `self_pairs=0`.
- **Grid Faktorial**: `8 × 5 × 4 × 4 × 4 × 3 × 4 = 30.720` skenario (`sc_00000`–`sc_30719`, `+50,00%` dari `20.480`).
- **Keluaran**: `30.720` CSV skenario, benchmark terpisah 9 ekosistem, trace sentinel & referensi all-pairs, minimal `2.048` SVG valid XML (`≤ 15 KB`), galeri HTML statis, dan `results.json` (`≥ 32.800` berkas total).

---

## 2. Sembilan Ekosistem Riset Sintetis & Benchmark Khusus

| ID | Kode | Nama Ekosistem | Entitas | Fokus Benchmark | Metrik Utama |
| :---: | :--- | :--- | :---: | :--- | :--- |
| `0` | `E0_CLIMATE_SYSTEMS` | Climate Systems | 38 | Kalibrasi prediksi terhadap kebenaran sintetis | `calib_error`, `truth_alignment` |
| `1` | `E1_OCEAN_CRYOSPHERE` | Ocean & Cryosphere | 38 | Cakupan observasi & rekonstruksi medan sintetis | `obs_coverage`, `field_recon_rmse` |
| `2` | `E2_BIODIVERSITY_METHODS` | Biodiversity Methods | 38 | Recall deteksi & replikasi pengamatan | `detect_recall`, `obs_repl_rate` |
| `3` | `E3_AGRICULTURE_TRIALS` | Agriculture Trials | 37 | Reprodusibilitas hasil eksperimen sintetis | `trial_repro_rate`, `yield_var` |
| `4` | `E4_PUBLIC_HEALTH_MODELS` | Public Health Models | 37 | Ketepatan estimasi parameter sintetis (non-klinis) | `param_est_error`, `ci_coverage` |
| `5` | `E5_ENERGY_SYSTEMS` | Energy Systems | 37 | Reproduksibilitas model & galat estimasi sintetis | `model_repro_rate`, `energy_est_error` |
| `6` | `E6_MATERIALS_SCIENCE` | Materials Science | 37 | Tingkat replikasi sifat material prediksi model | `prop_repl_rate`, `synth_band_err` |
| `7` | `E7_AI_COMPUTING` | AI & Computing | 37 | Deteksi kebocoran benchmark & reproduksi hasil | `leakage_detect_rate`, `compute_repro_rate` |
| `8` | `E8_DISASTER_RESILIENCE` | Disaster Resilience | 37 | Waktu konsensus terverifikasi & kalibrasi sintetis | `consensus_step`, `resilience_calib` |

---

## 3. Katalog 104 Peran Kanonis (13 Keluarga × 8 Peran)

1. **Keluarga 01 — Perencanaan Riset (`RL000`–`RL007`)**: `HYPOTHESIS_ARCHITECT`, `GAP_SURVEY_LEAD`, `PREREGISTRATION_EDITOR`, `SCOPE_BOUNDARY_PLANNER`, `POWER_BUDGET_ANALYST`, `CONSORTIUM_ROADMAP_LEAD`, `PRIOR_EVIDENCE_SYNTHESIST`, `FEASIBILITY_ASSESSOR`.
2. **Keluarga 02 — Desain Eksperimen (`RL008`–`RL015`)**: `RANDOMIZATION_DESIGNER`, `FACTORIAL_GRID_PLANNER`, `BLINDING_PROTOCOL_LEAD`, `CONTROL_ARM_ARCHITECT`, `CONFOUNDER_STRATIFIER`, `SAMPLE_FRAME_DESIGNER`, `CALIBRATION_TARGET_SETTER`, `AB_BENCHMARK_DESIGNER`.
3. **Keluarga 03 — Pengumpulan Data & Instrumentasi (`RL016`–`RL023`)**: `SENSOR_CALIBRATION_TECH`, `FIELD_SAMPLING_COLLECTOR`, `TELEMETRY_INGEST_OPERATOR`, `ASSAY_ACQUISITION_LEAD`, `SURVEY_INSTRUMENT_STEWARD`, `DRIFT_CORRECTION_OPERATOR`, `RAW_SIGNAL_LOGGER`, `MEASUREMENT_QA_INSPECTOR`.
4. **Keluarga 04 — Statistik & Metode Kausal (`RL024`–`RL031`)**: `CAUSAL_DAG_MODELER`, `BAYESIAN_POSTERIOR_ANALYST`, `ROBUST_INFERENCE_AUDITOR`, `MULTIPLE_TEST_CONTROLLER`, `SENSITIVITY_BOUNDS_ANALYST`, `MISSING_DATA_IMPUTER`, `HIERARCHICAL_MODEL_LEAD`, `FALSE_DISCOVERY_GUARD`.
5. **Keluarga 05 — Perangkat Lunak & Komputasi (`RL032`–`RL039`)**: `REPRODUCIBLE_PIPELINE_ENG`, `CONTAINER_ENV_PINNER`, `DETERMINISTIC_SEED_STEWARD`, `BENCHMARK_HARNESS_DEV`, `LEAKAGE_DETECTION_AUDITOR`, `WORKFLOW_ORCHESTRATOR`, `ARTIFACT_HASH_VERIFIER`, `NUMERICAL_STABILITY_TESTER`.
6. **Keluarga 06 — Kurasi Data & Metadata (`RL040`–`RL047`)**: `SCHEMA_METADATA_CURATOR`, `PROVENANCE_LINEAGE_KEEPER`, `ANONYMIZATION_STEWARD`, `FAIR_REPOSITORY_ARCHIVIST`, `VERSIONED_DATASET_PUBLISHER`, `LICENSE_ACCESS_CLASSIFIER`, `CHECKSUM_CATALOG_AUDITOR`, `ONTOLOGY_ALIGNMENT_LEAD`.
7. **Keluarga 07 — Peer Review (`RL048`–`RL055`)**: `METHODOLOGY_REVIEWER`, `STATISTICAL_REFEREE`, `CODE_ARTIFACT_REFEREE`, `DOMAIN_EXPERT_REFEREE`, `ASSOCIATE_HANDLE_EDITOR`, `CONSTRUCTIVE_SYNTHESIS_CHAIR`, `BLIND_REVIEW_COORDINATOR`, `REBUTTAL_ARBITER`.
8. **Keluarga 08 — Replikasi & Verifikasi (`RL056`–`RL063`)**: `DIRECT_REPLICATION_LEAD`, `CONCEPTUAL_REPLICATION_LEAD`, `CROSS_LAB_VALIDATION_TECH`, `PRECOMPUTED_CHECK_VERIFIER`, `OUT_OF_SAMPLE_TESTER`, `ADVERSARIAL_RED_TEAMER`, `CONSENSUS_RECONCILER`, `ERRATUM_CORRECTION_LEAD`.
9. **Keluarga 09 — Etika & Integritas (`RL064`–`RL071`)**: `CONFLICT_DISCLOSURE_AUDITOR`, `P_HACKING_DETECTOR`, `FABRICATION_ANOMALY_SCREEN`, `DATA_PRIVACY_COMPLIANCE`, `PRE_REG_DEVIATION_REVIEWER`, `WHISTLEBLOWER_OMBUDSMAN`, `RETRACTION_BOARD_OFFICER`, `ETHICS_CHARTER_STEWARD`.
10. **Keluarga 10 — Pendanaan & Tata Kelola (`RL072`–`RL079`)**: `GRANT_ALLOCATION_CHAIR`, `REPLICATION_FUND_STEWARD`, `MILESTONE_DISBURSEMENT_LEAD`, `EQUITY_PORTFOLIO_BALANCER`, `INFRASTRUCTURE_POOL_MANAGER`, `OPEN_MANDATE_ENFORCER`, `PROGRAM_EVALUATION_AUDITOR`, `CHARTER_GOVERNANCE_COUNCIL`.
11. **Keluarga 11 — Penerbitan & Komunikasi (`RL080`–`RL087`)**: `PREPRINT_MODERATION_DESK`, `OPEN_MONOGRAPH_EDITOR`, `NULL_RESULT_PUBLISHER`, `LIVING_EVIDENCE_CURATOR`, `PLAIN_SUMMARY_WRITER`, `CITATION_GRAPH_INDEXER`, `RETRACTION_NOTICE_DISPATCHER`, `PRESS_ACCURACY_REVIEWER`.
12. **Keluarga 12 — Operasi Laboratorium/Lapangan (`RL088`–`RL095`)**: `LAB_CAPACITY_SCHEDULER`, `REAGENT_COMPUTE_QUOTA_LEAD`, `SAFETY_PROTOCOL_WARDEN`, `FIELD_STATION_COORDINATOR`, `INSTRUMENT_UPTIME_ENGINEER`, `SAMPLE_CUSTODY_HANDLER`, `CRISIS_SURGE_OPERATOR`, `FACILITY_THROUGHPUT_OPTIMIZER`.
13. **Keluarga 13 — Liaison & Koordinasi Lintas Ekosistem (`RL096`–`RL103`)**: `CROSS_DISCIPLINE_ENVOY`, `CONSORTIUM_SYNTHESIS_LIAISON`, `SHARED_STANDARD_DIPLOMAT`, `INTER_ECO_DATA_BROKER`, `JOINT_REPLICATION_CONVENER`, `EVIDENCE_HANDOFF_COORDINATOR`, `FEDERATED_CONSENSUS_SCRIBE`, `GLOBAL_ATLAS_INTEGRATOR`.

---

## 4. Rancangan 64 Tahap (`S01`–`S64`) & 12 Kriteria A Priori

- **A (`S01`–`S08`)**: Fondasi & registry (`336` entitas, `104` peran, `9` ekosistem, selftest).
- **B (`S09`–`S18`)**: Benchmark & kebenaran sintetis (9 benchmark, 8 tantangan, noise nol, kontrol).
- **C (`S19`–`S28`)**: Bukti & reproduksi (klaim, kualitas metode, review, replikasi, koreksi, keyakinan, fixture hitung tangan).
- **D (`S29`–`S38`)**: Interaksi all-pairs (`112.560` pasangan berarah, kontrol self-pair, audit per skenario, trace referensi).
- **E (`S39`–`S48`)**: Grid `30.720` skenario, eksekusi deterministik, `30.720` CSV, hasil per 9 ekosistem, manifest.
- **F (`S49`–`S56`)**: Sentinel, trace, replikasi CRN, CI95, kontras berpasangan, sensitivitas noise/review/akses/pendanaan.
- **G (`S57`–`S64`)**: `>= 2.048` SVG, galeri HTML, audit XML/tautan/hash, kriteria & `vacuous_flags`.
