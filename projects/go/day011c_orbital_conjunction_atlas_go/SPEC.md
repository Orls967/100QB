# SPEC.md — `day011c`: Atlas Manajemen Lalu Lintas Orbit Sintetis (Go)

> Seluruh orbit, ketidakpastian posisi, kendaraan, gangguan cuaca antariksa, dan ambang risiko dalam proyek ini bersifat **100% sintetis**. Proyek ini **bukan** prediksi konjungsi atau panduan operasional untuk satelit nyata.
> Berbeda dari `day010e` (visibilitas ground-station & handover konstelasi LEO tunggal), `day011c` memodelkan **penilaian konjungsi orbit lintas 12 rezim, koordinasi manuver penghindaran tabrakan, konsumsi bahan bakar, risiko pascamanuver, dan dampak layanan misi**.

---

## 1. Skala & Upscale dari `day011b` (Semua > +25%)

- **Entitas**: `432` (`ENT_000`–`ENT_431`, `+28,57%` dari `336`), tepat `36` entitas per ekosistem.
- **Peran Kanonis**: `136` (`RL000`–`RL135`, `17` keluarga × `8` peran, `+30,77%` dari `104`).
- **Ekosistem Orbit**: `12` (`E0`–`E11`, `+33,33%` dari `9`).
- **Horison Waktu**: `256` langkah waktu per skenario.
- **Interaksi All-Pairs Berarah**: `432 × 431 = 186.192` pasangan berarah per skenario (`+65,47%` dari `112.560`), `expected_pairs=186192`, `observed_pairs=186192`, `missing_pairs=0`, `self_pairs=0`.
- **Grid Faktorial**: `8 × 5 × 4 × 4 × 4 × 16 = 40.960` skenario (`sc_00000`–`sc_40959`, `+33,33%` dari `30.720`).
- **Keluaran**: `40.960` CSV skenario, benchmark terpisah 12 ekosistem, trace referensi `186.192` baris + 32 sentinel, minimal `2.688` SVG valid XML (`≤ 15 KB`), galeri HTML statis, dan `results.json` (`≥ 43.000` berkas total).

---

## 2. Dua Belas Ekosistem Orbit Sintetis

| ID | Kode | Nama Ekosistem | Entitas | Fokus Benchmark | Metrik Utama |
| :---: | :--- | :--- | :---: | :--- | :--- |
| `0` | `E0_VLEO_DRAG` | VLEO Drag-Sensitive | 36 | Perubahan ketinggian & penalti decay sintetis | `decay_penalty` |
| `1` | `E1_LEO_EQUATORIAL` | LEO Equatorial | 36 | Beban encounter pada inklinasi rendah | `eq_encounter_load` |
| `2` | `E2_LEO_POLAR` | LEO Polar | 36 | Perlintasan lintang tinggi & konflik silang | `polar_cross_risk` |
| `3` | `E3_LEO_SSO` | LEO Sun-Synchronous | 36 | Kepadatan lokal & kebutuhan manuver | `sso_maneuver_rate` |
| `4` | `E4_LEO_MID_INC` | LEO Mid-Inclination | 36 | Frekuensi crossing antarbidang | `plane_cross_freq` |
| `5` | `E5_LEO_TRANSFER` | LEO Transfer Corridor | 36 | Risiko fase injeksi/transfer sintetis | `transfer_risk` |
| `6` | `E6_MEO_LOWER` | MEO Lower Band | 36 | Encounter & biaya koordinasi | `meo_coord_cost` |
| `7` | `E7_MEO_NAV` | MEO Upper/Navigation Band | 36 | Trade-off reliabilitas layanan vs manuver | `nav_service_avail` |
| `8` | `E8_GEO_OPS` | GEO Operational Arc | 36 | Drift posisi & konflik slot sintetis | `geo_slot_conflict` |
| `9` | `E9_GEO_GRAVEYARD` | GEO Disposal/Graveyard | 36 | Risiko interaksi & kepatuhan disposal | `disposal_compliance` |
| `10` | `E10_HEO_ECCENTRIC` | HEO/Eccentric Traffic | 36 | Encounter berulang pada lintasan eliptis | `heo_repeat_enc` |
| `11` | `E11_SERVICING_CORR` | Servicing Corridor | 36 | Koordinasi kendaraan servis & biaya manuver | `servicing_fuel_eff` |

---

## 3. Katalog 136 Peran Kanonis (17 Keluarga × 8 Peran)

1. `F00` **Operator Misi** (`RL000`–`RL007`): `MISSION_DIRECTOR`, `FLIGHT_OPS_LEAD`, `PAYLOAD_SCHEDULER`, `ORBIT_SLOT_STEWARD`, `CONTINGENCY_CONTROLLER`, `CONSTELLATION_DISPATCHER`, `ECLIPSE_POWER_PLANNER`, `MISSION_SLA_MONITOR`.
2. `F01` **Navigasi** (`RL008`–`RL015`): `GNC_FILTER_ENGINEER`, `ATTITUDE_NAV_LEAD`, `GNSS_TIMING_ANALYST`, `EPHEMERIS_INTEGRATOR`, `STATE_VECTOR_FUSER`, `RELATIVE_NAV_PILOT`, `DRIFT_ESTIMATOR`, `NAV_RESIDUAL_AUDITOR`.
3. `F02` **Penentuan Orbit** (`RL016`–`RL023`): `OD_BATCH_ESTIMATOR`, `COVARIANCE_MODELER`, `DRAG_BALLISTIC_FITTER`, `SRP_PERTURBATION_ANALYST`, `MANEUVER_RECON_ANALYST`, `TRACK_ASSOCIATION_LEAD`, `BIAS_CALIBRATION_LEAD`, `OD_CONSISTENCY_CHECKER`.
4. `F03` **Analisis Konjungsi** (`RL024`–`RL031`): `CA_SCREENING_OFFICER`, `MISS_DISTANCE_ANALYST`, `PC_INTEGRATION_LEAD`, `COVARIANCE_REALISM_AUDITOR`, `SECONDARY_CONJUNCTION_WATCH`, `HIGH_INTEREST_EVENT_LEAD`, `SHELL_CROSSING_ANALYST`, `CA_THRESHOLD_TUNER`.
5. `F04` **Perencana Manuver** (`RL032`–`RL039`): `CAM_TRAJECTORY_PLANNER`, `PHASING_BURN_DESIGNER`, `LOW_THRUST_SPIRAL_LEAD`, `STATION_KEEPING_PLANNER`, `POST_CAM_RECOVERY_PLANNER`, `MULTI_THREAT_OPTIMIZER`, `BURN_WINDOW_SCHEDULER`, `NO_GROWTH_RISK_CHECKER`.
6. `F05` **Sistem Propulsi** (`RL040`–`RL047`): `CHEMICAL_THRUSTER_ENG`, `ELECTRIC_HALL_ENG`, `COLD_GAS_RCS_LEAD`, `VALVE_FEED_MONITOR`, `BURN_EXECUTION_VERIFIER`, `ISP_EFFICIENCY_ANALYST`, `THRUST_VECTOR_ALIGNER`, `PLUME_IMPINGEMENT_GUARD`.
7. `F06` **Sensor & Pelacakan** (`RL048`–`RL055`): `PHASED_ARRAY_RADAR_OP`, `OPTICAL_TELESCOPE_SCHED`, `LASER_RANGING_TECH`, `PASSIVE_RF_TRACKER`, `SPACE_BASED_SENSOR_LEAD`, `FENCE_DETECTION_OP`, `CATALOG_MAINTENANCE_TECH`, `SENSOR_TASKING_BROKERS`.
8. `F07` **Pengelolaan Bahan Bakar** (`RL056`–`RL063`): `DELTA_V_BUDGET_STEWARD`, `PROPELLANT_GAUGE_ANALYST`, `END_OF_LIFE_RESERVE_GUARD`, `FUEL_MARGIN_ALLOCATOR`, `DEPLETION_FORECAST_LEAD`, `REENTRY_BURN_RESERVIST`, `GRAVEYARD_BOOST_PLANNER`, `TANK_THERMAL_KEEPER`.
9. `F08` **Koordinasi Trafik** (`RL064`–`RL071`): `STM_TRAFFIC_BROKER`, `RIGHT_OF_WAY_ARBITER`, `BILATERAL_CAM_LIAISON`, `COORDINATED_BURN_SYNC`, `CONJUNCTION_CLEARING_DESK`, `OWNERSHIP_CONFLICT_MEDIATOR`, `CORRIDOR_PRIORITY_CLERK`, `FEDERATED_STM_DISPATCHER`.
10. `F09` **Komunikasi** (`RL072`–`RL079`): `TELEMETRY_LINK_OP`, `GROUND_PASS_SCHEDULER`, `CROSSLINK_RELAY_COORD`, `ALERT_DISSEMINATION_LEAD`, `CDM_MESSAGE_ROUTER`, `ENCRYPTED_CMD_VERIFIER`, `ANTENNA_HANDOFF_TECH`, `EMERGENCY_BEACON_WATCH`.
11. `F10` **Servicing & Removal** (`RL080`–`RL087`): `RENDEZVOUS_PROXIMITY_LEAD`, `CAPTURE_MECHANISM_OP`, `LIFE_EXTENSION_DOCK_ENG`, `DEORBIT_TUG_OPERATOR`, `DRAG_SAIL_DEPLOYER`, `DEBRIS_INSPECTION_PILOT`, `GRAVEYARD_TOW_PLANNER`, `SERVICING_CORRIDOR_WARDEN`.
12. `F11` **Peluncuran** (`RL088`–`RL095`): `LAUNCH_WINDOW_SCREEN`, `COLA_ASCENT_ANALYST`, `INJECTION_DISPERSION_LEAD`, `FAIRING_DEBRIS_TRACKER`, `UPPER_STAGE_PASSIVATOR`, `EARLY_ORBIT_HANDOFF`, `RIDESHARE_SEPARATION_LEAD`, `LAUNCH_CORRIDOR_CLEARING`.
13. `F12` **Keselamatan** (`RL096`–`RL103`): `COLLISION_RISK_OFFICER`, `CASUALTY_EXPECTATION_LEAD`, `PASSIVATION_SAFETY_GUARD`, `BREAKUP_ANOMALY_RESPONDER`, `DEBRIS_CLOUD_MODELER`, `SAFE_MODE_RECOVERY_LEAD`, `HAZARD_THRESHOLD_WARDEN`, `RANGE_SAFETY_LIAISON`.
14. `F13` **Assurance Data** (`RL104`–`RL111`): `CDM_SCHEMA_VALIDATOR`, `EPHEMERIS_QUALITY_AUDITOR`, `SENSOR_BIAS_VERIFIER`, `LINEAGE_PROVENANCE_KEEPER`, `COVARIANCE_PSD_CHECKER`, `OUTLIER_REJECTION_LEAD`, `CATALOG_CORRELATION_QA`, `ARCHIVE_INTEGRITY_AUDITOR`.
15. `F14` **Pengelolaan Layanan** (`RL112`–`RL119`): `PAYLOAD_UPTIME_STEWARD`, `DOWNTIME_PENALTY_ANALYST`, `COVERAGE_GAP_MITIGATOR`, `CUSTOMER_SLA_COORDINATOR`, `REVISIT_CADENCE_PLANNER`, `NAV_ACCURACY_STEWARD`, `GEO_SLOT_CONTINUITY_OP`, `SERVICE_RESTORE_LEAD`.
16. `F15` **Kebijakan** (`RL120`–`RL127`): `ORBITAL_CHARTER_ARBITER`, `DEBRIS_MITIGATION_ENFORCER`, `DISPOSAL_COMPLIANCE_CLERK`, `TRANSPARENCY_MANDATE_LEAD`, `SPECTRUM_ORBIT_LIAISON`, `PRIORITY_TIER_POLICY_MAKER`, `COST_SHARING_GOVERNOR`, `REGULATORY_SANDBOX_CHAIR`.
17. `F16` **Audit** (`RL128`–`RL135`): `POST_EVENT_AUDIT_LEAD`, `MANEUVER_LOG_ARCHIVER`, `FUEL_ACCOUNTING_AUDITOR`, `ALL_PAIRS_COVERAGE_AUDITOR`, `FALSE_ALARM_REVIEWER`, `POLICY_COMPLIANCE_INSPECTOR`, `DETERMINISM_HASH_VERIFIER`, `ATLAS_REPORT_CERTIFIER`.

---

## 4. Rancangan 64 Tahap (`S01`–`S64`) & 12 Kriteria A Priori

- **A (`S01`–`S08`)**: Fondasi, 136 peran, 432 entitas, 12 ekosistem, selftest.
- **B (`S09`–`S18`)**: Elemen orbit sintetis, propagasi, ketidakpastian, cuaca antariksa, fixture hitung tangan.
- **C (`S19`–`S28`)**: Screening konjungsi, jarak minimum, probabilitas risiko, manuver, bahan bakar, penalti layanan.
- **D (`S29`–`S38`)**: Interaksi all-pairs `186.192` pasangan berarah, kontrol self-pair, trace referensi `186.192` baris.
- **E (`S39`–`S48`)**: Grid `40.960` skenario, `40.960` CSV, 12 berkas ekosistem terpisah, manifest.
- **F (`S49`–`S56`)**: 32 sentinel, CRN berpasangan (`32 × 64 × 4 = 8.192`), CI95, sensitivitas cuaca/ketidakpastian/anggaran/trafik.
- **G (`S57`–`S64`)**: `>= 2.688` SVG valid XML, galeri HTML statis, paritas `1/2/4/8`, kriteria & `vacuous_flags`.
