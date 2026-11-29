package catalog

import "github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"

type RoleEntry struct {
	ID             int
	FamilyID       int
	Code           string
	Name           string
	FamilyName     string
	Jobdesk        string
	AuthorityBound string
	AllowedActions string
	EvidenceWFp    int64
	ReviewWFp      int64
	ReplicateWFp   int64
	CurateWFp      int64
	CoordWFp       int64
}

func BuildRoleCatalog104() [config.NumRoles]RoleEntry {
	return [config.NumRoles]RoleEntry{
		// F00: Perencanaan Riset (RL000-RL007)
		{0, 0, "RL000", "HYPOTHESIS_ARCHITECT", "Perencanaan Riset", "Merumuskan hipotesis riset sintetis dan klaim teruji lintas disiplin", "Preregistrasi & desain awal", "PROPOSE_CLAIM|PREREGISTER", 8200, 6400, 6800, 6500, 7400},
		{1, 0, "RL001", "GAP_SURVEY_LEAD", "Perencanaan Riset", "Memetakan kesenjangan bukti pada sembilan ekosistem riset sintetis", "Preregistrasi & desain awal", "PROPOSE_CLAIM|PREREGISTER", 8000, 6800, 6400, 7100, 7600},
		{2, 0, "RL002", "PREREGISTRATION_EDITOR", "Perencanaan Riset", "Mengunci protokol preregistrasi sebelum pengumpulan data dimulai", "Preregistrasi & desain awal", "PROPOSE_CLAIM|PREREGISTER", 7600, 7400, 7200, 7800, 6900},
		{3, 0, "RL003", "SCOPE_BOUNDARY_PLANNER", "Perencanaan Riset", "Menetapkan batas ruang lingkup dan asumsi model sintetis", "Preregistrasi & desain awal", "PROPOSE_CLAIM|PREREGISTER", 7400, 7100, 6900, 7200, 7300},
		{4, 0, "RL004", "POWER_BUDGET_ANALYST", "Perencanaan Riset", "Menghitung kebutuhan ukuran sampel dan anggaran replikasi awal", "Preregistrasi & desain awal", "PROPOSE_CLAIM|PREREGISTER", 7900, 7200, 8100, 6600, 6800},
		{5, 0, "RL005", "CONSORTIUM_ROADMAP_LEAD", "Perencanaan Riset", "Menyusun peta jalan tonggak kolaborasi lintas laboratorium", "Preregistrasi & desain awal", "PROPOSE_CLAIM|PREREGISTER", 7100, 6500, 6700, 6900, 8800},
		{6, 0, "RL006", "PRIOR_EVIDENCE_SYNTHESIST", "Perencanaan Riset", "Menggabungkan bukti terdahulu menjadi prior terkalibrasi", "Preregistrasi & desain awal", "PROPOSE_CLAIM|PREREGISTER", 8400, 7300, 7500, 7700, 7200},
		{7, 0, "RL007", "FEASIBILITY_ASSESSOR", "Perencanaan Riset", "Menilai kelayakan instrumen, komputasi, dan jadwal studi", "Preregistrasi & desain awal", "PROPOSE_CLAIM|PREREGISTER", 7200, 6900, 7100, 6800, 7900},
		// F01: Desain Eksperimen (RL008-RL015)
		{8, 1, "RL008", "RANDOMIZATION_DESIGNER", "Desain Eksperimen", "Merancang skema pengacakan blok dan alokasi perlakuan sintetis", "Protokol eksperimen & kontrol", "DESIGN_ARM|SET_BLINDING", 8100, 7500, 7800, 6700, 6400},
		{9, 1, "RL009", "FACTORIAL_GRID_PLANNER", "Desain Eksperimen", "Menyusun grid faktorial multi-faktor tanpa sel kosong", "Protokol eksperimen & kontrol", "DESIGN_ARM|SET_BLINDING", 8300, 7200, 8000, 7100, 6800},
		{10, 1, "RL010", "BLINDING_PROTOCOL_LEAD", "Desain Eksperimen", "Menjaga pembutaan penilai terhadap lengan kontrol dan perlakuan", "Protokol eksperimen & kontrol", "DESIGN_ARM|SET_BLINDING", 7700, 8200, 7600, 7400, 6600},
		{11, 1, "RL011", "CONTROL_ARM_ARCHITECT", "Desain Eksperimen", "Membangun lengan kontrol nol-noise dan kontrol negatif", "Protokol eksperimen & kontrol", "DESIGN_ARM|SET_BLINDING", 8500, 7900, 8400, 7000, 6500},
		{12, 1, "RL012", "CONFOUNDER_STRATIFIER", "Desain Eksperimen", "Mengidentifikasi dan menstratifikasi perancu potensial pada desain", "Protokol eksperimen & kontrol", "DESIGN_ARM|SET_BLINDING", 8200, 7800, 7700, 7300, 6700},
		{13, 1, "RL013", "SAMPLE_FRAME_DESIGNER", "Desain Eksperimen", "Menentukan kerangka pencuplikan representatif lintas wilayah", "Protokol eksperimen & kontrol", "DESIGN_ARM|SET_BLINDING", 7800, 7100, 7500, 7600, 7000},
		{14, 1, "RL014", "CALIBRATION_TARGET_SETTER", "Desain Eksperimen", "Menetapkan target kalibrasi dan toleransi pra-eksperimen", "Protokol eksperimen & kontrol", "DESIGN_ARM|SET_BLINDING", 8400, 7400, 8200, 7200, 6900},
		{15, 1, "RL015", "AB_BENCHMARK_DESIGNER", "Desain Eksperimen", "Merancang pembanding benchmark A/B berpasangan berbasis CRN", "Protokol eksperimen & kontrol", "DESIGN_ARM|SET_BLINDING", 8600, 7600, 8500, 7100, 7100},
		// F02: Pengumpulan Data & Instrumentasi (RL016-RL023)
		{16, 2, "RL016", "SENSOR_CALIBRATION_TECH", "Pengumpulan Data & Instrumentasi", "Mengkalibrasi sensor sintetis sebelum gelombang pengamatan", "Akuisisi & QA pengukuran", "INGEST_SIGNAL|CALIBRATE_SENSOR", 8800, 6500, 7400, 7200, 6300},
		{17, 2, "RL017", "FIELD_SAMPLING_COLLECTOR", "Pengumpulan Data & Instrumentasi", "Mengumpulkan sampel observasi lapangan sesuai protokol baku", "Akuisisi & QA pengukuran", "INGEST_SIGNAL|CALIBRATE_SENSOR", 8600, 6200, 7200, 7400, 6700},
		{18, 2, "RL018", "TELEMETRY_INGEST_OPERATOR", "Pengumpulan Data & Instrumentasi", "Mengalirkan telemetri instrumen ke pipeline penyimpanan terstruktur", "Akuisisi & QA pengukuran", "INGEST_SIGNAL|CALIBRATE_SENSOR", 8200, 6100, 6900, 8100, 7100},
		{19, 2, "RL019", "ASSAY_ACQUISITION_LEAD", "Pengumpulan Data & Instrumentasi", "Menjalankan akuisisi uji laboratorium berulang dengan kontrol batch", "Akuisisi & QA pengukuran", "INGEST_SIGNAL|CALIBRATE_SENSOR", 8700, 6600, 7900, 7300, 6500},
		{20, 2, "RL020", "SURVEY_INSTRUMENT_STEWARD", "Pengumpulan Data & Instrumentasi", "Memelihara konsistensi instrumen survei lintas gelombang", "Akuisisi & QA pengukuran", "INGEST_SIGNAL|CALIBRATE_SENSOR", 8100, 6800, 7300, 7800, 7200},
		{21, 2, "RL021", "DRIFT_CORRECTION_OPERATOR", "Pengumpulan Data & Instrumentasi", "Mendeteksi dan mengoreksi pergeseran kalibrasi instrumen", "Akuisisi & QA pengukuran", "INGEST_SIGNAL|CALIBRATE_SENSOR", 8900, 7000, 7800, 7500, 6400},
		{22, 2, "RL022", "RAW_SIGNAL_LOGGER", "Pengumpulan Data & Instrumentasi", "Mencatat sinyal mentah dan timestamp secara tidak dapat diubah", "Akuisisi & QA pengukuran", "INGEST_SIGNAL|CALIBRATE_SENSOR", 8400, 6400, 7100, 8500, 6200},
		{23, 2, "RL023", "MEASUREMENT_QA_INSPECTOR", "Pengumpulan Data & Instrumentasi", "Memeriksa kelengkapan dan batas kewajaran data pengukuran", "Akuisisi & QA pengukuran", "INGEST_SIGNAL|CALIBRATE_SENSOR", 8500, 7500, 7600, 8200, 6800},
		// F03: Statistik & Metode Kausal (RL024-RL031)
		{24, 3, "RL024", "CAUSAL_DAG_MODELER", "Statistik & Metode Kausal", "Menyusun graf kausal DAG untuk mengidentifikasi jalur penyesuaian", "Validitas statistik & kausal", "AUDIT_INFERENCE|CHECK_FDR", 8700, 8600, 7900, 7100, 6800},
		{25, 3, "RL025", "BAYESIAN_POSTERIOR_ANALYST", "Statistik & Metode Kausal", "Menghitung pembaruan keyakinan posterior berbatas dari bukti baru", "Validitas statistik & kausal", "AUDIT_INFERENCE|CHECK_FDR", 8900, 8400, 8100, 7000, 6700},
		{26, 3, "RL026", "ROBUST_INFERENCE_AUDITOR", "Statistik & Metode Kausal", "Menguji kepekaan estimator terhadap outlier dan pelanggaran asumsi", "Validitas statistik & kausal", "AUDIT_INFERENCE|CHECK_FDR", 8400, 8900, 8300, 7200, 6500},
		{27, 3, "RL027", "MULTIPLE_TEST_CONTROLLER", "Statistik & Metode Kausal", "Mengendalikan laju penemuan palsu pada pengujian hipotesis majemuk", "Validitas statistik & kausal", "AUDIT_INFERENCE|CHECK_FDR", 8300, 8800, 8000, 7100, 6400},
		{28, 3, "RL028", "SENSITIVITY_BOUNDS_ANALYST", "Statistik & Metode Kausal", "Menghitung batas sensitivitas terhadap perancu tak terukur", "Validitas statistik & kausal", "AUDIT_INFERENCE|CHECK_FDR", 8500, 8500, 8200, 6900, 6600},
		{29, 3, "RL029", "MISSING_DATA_IMPUTER", "Statistik & Metode Kausal", "Menangani data hilang secara terdokumentasi tanpa kebocoran target", "Validitas statistik & kausal", "AUDIT_INFERENCE|CHECK_FDR", 8100, 8100, 7800, 7700, 6300},
		{30, 3, "RL030", "HIERARCHICAL_MODEL_LEAD", "Statistik & Metode Kausal", "Memodelkan struktur hierarkis lintas laboratorium dan ekosistem", "Validitas statistik & kausal", "AUDIT_INFERENCE|CHECK_FDR", 8600, 8200, 7900, 7200, 7400},
		{31, 3, "RL031", "FALSE_DISCOVERY_GUARD", "Statistik & Metode Kausal", "Menyaring klaim positif palsu sebelum masuk ke antrean konsensus", "Validitas statistik & kausal", "AUDIT_INFERENCE|CHECK_FDR", 8400, 9100, 8400, 7300, 6600},
		// F04: Perangkat Lunak & Komputasi (RL032-RL039)
		{32, 4, "RL032", "REPRODUCIBLE_PIPELINE_ENG", "Perangkat Lunak & Komputasi", "Membangun alur komputasi deterministik tanpa ketergantungan urutan acak", "Reprodusibilitas komputasi", "PIN_ENV|VERIFY_HASH", 8100, 7600, 9100, 8200, 7100},
		{33, 4, "RL033", "CONTAINER_ENV_PINNER", "Perangkat Lunak & Komputasi", "Mengunci versi pustaka dan lingkungan eksekusi komputasi", "Reprodusibilitas komputasi", "PIN_ENV|VERIFY_HASH", 7600, 7400, 8900, 8400, 6800},
		{34, 4, "RL034", "DETERMINISTIC_SEED_STEWARD", "Perangkat Lunak & Komputasi", "Mengelola pemisahan seed PRNG dan pasangan CRN antar eksperimen", "Reprodusibilitas komputasi", "PIN_ENV|VERIFY_HASH", 8200, 7700, 9200, 7800, 6900},
		{35, 4, "RL035", "BENCHMARK_HARNESS_DEV", "Perangkat Lunak & Komputasi", "Mengembangkan harness evaluasi terstandar untuk sembilan ekosistem", "Reprodusibilitas komputasi", "PIN_ENV|VERIFY_HASH", 8400, 7500, 8800, 7600, 7400},
		{36, 4, "RL036", "LEAKAGE_DETECTION_AUDITOR", "Perangkat Lunak & Komputasi", "Mendeteksi kebocoran data latih-uji dan kontaminasi benchmark", "Reprodusibilitas komputasi", "PIN_ENV|VERIFY_HASH", 8500, 8700, 8900, 7900, 6700},
		{37, 4, "RL037", "WORKFLOW_ORCHESTRATOR", "Perangkat Lunak & Komputasi", "Mengatur eksekusi paralel deterministik dan penggabungan hasil terurut", "Reprodusibilitas komputasi", "PIN_ENV|VERIFY_HASH", 7800, 7100, 8600, 8000, 7900},
		{38, 4, "RL038", "ARTIFACT_HASH_VERIFIER", "Perangkat Lunak & Komputasi", "Memverifikasi paritas hash artefak keluaran lintas worker dan run", "Reprodusibilitas komputasi", "PIN_ENV|VERIFY_HASH", 7900, 7900, 9300, 8500, 6800},
		{39, 4, "RL039", "NUMERICAL_STABILITY_TESTER", "Perangkat Lunak & Komputasi", "Menguji kestabilan numerik dan batas overflow fixed-point", "Reprodusibilitas komputasi", "PIN_ENV|VERIFY_HASH", 8000, 8200, 8700, 7500, 6500},
		// F05: Kurasi Data & Metadata (RL040-RL047)
		{40, 5, "RL040", "SCHEMA_METADATA_CURATOR", "Kurasi Data & Metadata", "Menetapkan skema metadata baku agar dataset dapat ditemukan dan dipakai ulang", "Kurasi FAIR & garis keturunan data", "CURATE_FAIR|ALIGN_SCHEMA", 7700, 7200, 7800, 9400, 7600},
		{41, 5, "RL041", "PROVENANCE_LINEAGE_KEEPER", "Kurasi Data & Metadata", "Mencatat silsilah transformasi data dari bahan mentah hingga hasil akhir", "Kurasi FAIR & garis keturunan data", "CURATE_FAIR|ALIGN_SCHEMA", 7900, 7600, 8200, 9300, 7200},
		{42, 5, "RL042", "ANONYMIZATION_STEWARD", "Kurasi Data & Metadata", "Menghapus pengenal sensitif sebelum data dibuka ke repositori konsorsium", "Kurasi FAIR & garis keturunan data", "CURATE_FAIR|ALIGN_SCHEMA", 7400, 7300, 7100, 9100, 6900},
		{43, 5, "RL043", "FAIR_REPOSITORY_ARCHIVIST", "Kurasi Data & Metadata", "Mengarsipkan paket bukti sesuai prinsip Findable, Accessible, Interoperable, Reusable", "Kurasi FAIR & garis keturunan data", "CURATE_FAIR|ALIGN_SCHEMA", 7600, 7100, 8000, 9500, 7500},
		{44, 5, "RL044", "VERSIONED_DATASET_PUBLISHER", "Kurasi Data & Metadata", "Menerbitkan versi dataset bernomor tetap beserta catatan perubahan", "Kurasi FAIR & garis keturunan data", "CURATE_FAIR|ALIGN_SCHEMA", 7500, 7000, 8100, 9200, 7300},
		{45, 5, "RL045", "LICENSE_ACCESS_CLASSIFIER", "Kurasi Data & Metadata", "Mengklasifikasikan tingkat akses terbuka, embargo, atau terbatas", "Kurasi FAIR & garis keturunan data", "CURATE_FAIR|ALIGN_SCHEMA", 7100, 6900, 7200, 8900, 7700},
		{46, 5, "RL046", "CHECKSUM_CATALOG_AUDITOR", "Kurasi Data & Metadata", "Memeriksa keutuhan berkas katalog data terhadap kerusakan bit", "Kurasi FAIR & garis keturunan data", "CURATE_FAIR|ALIGN_SCHEMA", 7400, 7400, 8300, 9000, 6800},
		{47, 5, "RL047", "ONTOLOGY_ALIGNMENT_LEAD", "Kurasi Data & Metadata", "Menyelaraskan istilah dan satuan antar sembilan ekosistem riset", "Kurasi FAIR & garis keturunan data", "CURATE_FAIR|ALIGN_SCHEMA", 7800, 7200, 7600, 9100, 8400},
		// F06: Peer Review (RL048-RL055)
		{48, 6, "RL048", "METHODOLOGY_REVIEWER", "Peer Review", "Menilai ketepatan desain eksperimen dan kecukupan kontrol naskah", "Keputusan editorial & review", "SCORE_REVIEW|ARBITRATE_REBUTTAL", 7500, 9400, 7900, 7400, 6900},
		{49, 6, "RL049", "STATISTICAL_REFEREE", "Peer Review", "Mengaudit klaim signifikansi, daya uji, dan interval ketidakpastian", "Keputusan editorial & review", "SCORE_REVIEW|ARBITRATE_REBUTTAL", 7700, 9500, 8100, 7300, 6700},
		{50, 6, "RL050", "CODE_ARTIFACT_REFEREE", "Peer Review", "Memeriksa keterulangan eksekusi kode dan kesesuaian terhadap hasil klaim", "Keputusan editorial & review", "SCORE_REVIEW|ARBITRATE_REBUTTAL", 7600, 9200, 8900, 7900, 6800},
		{51, 6, "RL051", "DOMAIN_EXPERT_REFEREE", "Peer Review", "Mengevaluasi kebaruan dan relevansi temuan terhadap disiplin sintetis", "Keputusan editorial & review", "SCORE_REVIEW|ARBITRATE_REBUTTAL", 7900, 9100, 7500, 7200, 7100},
		{52, 6, "RL052", "ASSOCIATE_HANDLE_EDITOR", "Peer Review", "Menugaskan penelaah dan memantau waktu antrean peer review", "Keputusan editorial & review", "SCORE_REVIEW|ARBITRATE_REBUTTAL", 7200, 8900, 7400, 7500, 8200},
		{53, 6, "RL053", "CONSTRUCTIVE_SYNTHESIS_CHAIR", "Peer Review", "Merangkum masukan penelaah menjadi daftar perbaikan yang dapat ditindaklanjuti", "Keputusan editorial & review", "SCORE_REVIEW|ARBITRATE_REBUTTAL", 7300, 9000, 7600, 7400, 8100},
		{54, 6, "RL054", "BLIND_REVIEW_COORDINATOR", "Peer Review", "Menjaga anonimitas dua arah antara penulis dan penelaah", "Keputusan editorial & review", "SCORE_REVIEW|ARBITRATE_REBUTTAL", 7000, 8800, 7200, 7700, 7600},
		{55, 6, "RL055", "REBUTTAL_ARBITER", "Peer Review", "Menilai tanggapan penulis atas kritik review dan memutuskan revisi", "Keputusan editorial & review", "SCORE_REVIEW|ARBITRATE_REBUTTAL", 7400, 9300, 7700, 7300, 7500},
		// F07: Replikasi & Verifikasi (RL056-RL063)
		{56, 7, "RL056", "DIRECT_REPLICATION_LEAD", "Replikasi & Verifikasi", "Menjalankan ulang protokol persis pada sampel baru yang independen", "Verifikasi replikasi independen", "RUN_REPLICATION|RECONCILE_CONSENSUS", 8100, 8000, 9600, 7600, 7200},
		{57, 7, "RL057", "CONCEPTUAL_REPLICATION_LEAD", "Replikasi & Verifikasi", "Menguji klaim yang sama dengan instrumen dan metode alternatif", "Verifikasi replikasi independen", "RUN_REPLICATION|RECONCILE_CONSENSUS", 8200, 8100, 9400, 7400, 7500},
		{58, 7, "RL058", "CROSS_LAB_VALIDATION_TECH", "Replikasi & Verifikasi", "Memvalidasi kesesuaian hasil antar laboratorium di berbagai wilayah", "Verifikasi replikasi independen", "RUN_REPLICATION|RECONCILE_CONSENSUS", 8000, 7800, 9500, 7700, 8100},
		{59, 7, "RL059", "PRECOMPUTED_CHECK_VERIFIER", "Replikasi & Verifikasi", "Memeriksa kesesuaian keluaran terhadap fixture hitung tangan", "Verifikasi replikasi independen", "RUN_REPLICATION|RECONCILE_CONSENSUS", 7900, 8300, 9300, 7800, 6900},
		{60, 7, "RL060", "OUT_OF_SAMPLE_TESTER", "Replikasi & Verifikasi", "Menguji generalisasi klaim pada himpunan uji di luar sampel", "Verifikasi replikasi independen", "RUN_REPLICATION|RECONCILE_CONSENSUS", 8300, 8200, 9200, 7500, 7000},
		{61, 7, "RL061", "ADVERSARIAL_RED_TEAMER", "Replikasi & Verifikasi", "Menguji batas kegagalan klaim di bawah kondisi noise dan perancu ekstrem", "Verifikasi replikasi independen", "RUN_REPLICATION|RECONCILE_CONSENSUS", 8100, 8600, 9100, 7200, 6800},
		{62, 7, "RL062", "CONSENSUS_RECONCILER", "Replikasi & Verifikasi", "Merekonsiliasi perbedaan hasil antara studi asli dan replikasi", "Verifikasi replikasi independen", "RUN_REPLICATION|RECONCILE_CONSENSUS", 7800, 8400, 9000, 7600, 8500},
		{63, 7, "RL063", "ERRATUM_CORRECTION_LEAD", "Replikasi & Verifikasi", "Menerbitkan koreksi terstruktur bila ditemukan galat pada klaim awal", "Verifikasi replikasi independen", "RUN_REPLICATION|RECONCILE_CONSENSUS", 7700, 8500, 8900, 8100, 7800},
		// F08: Etika & Integritas (RL064-RL071)
		{64, 8, "RL064", "CONFLICT_DISCLOSURE_AUDITOR", "Etika & Integritas", "Memverifikasi pengungkapan konflik kepentingan seluruh entitas", "Audit etika & pencabutan klaim", "FLAG_ANOMALY|ENFORCE_CHARTER", 7100, 8600, 7300, 8200, 7400},
		{65, 8, "RL065", "P_HACKING_DETECTOR", "Etika & Integritas", "Mendeteksi pemilihan metrik atau penghentian sampel yang bias", "Audit etika & pencabutan klaim", "FLAG_ANOMALY|ENFORCE_CHARTER", 7900, 9100, 8400, 7600, 6600},
		{66, 8, "RL066", "FABRICATION_ANOMALY_SCREEN", "Etika & Integritas", "Menyaring anomali distribusi statistik yang mengindikasikan rekayasa", "Audit etika & pencabutan klaim", "FLAG_ANOMALY|ENFORCE_CHARTER", 8000, 9200, 8500, 7800, 6500},
		{67, 8, "RL067", "DATA_PRIVACY_COMPLIANCE", "Etika & Integritas", "Memastikan kepatuhan kebijakan akses dan perlindungan data sintetis", "Audit etika & pencabutan klaim", "FLAG_ANOMALY|ENFORCE_CHARTER", 7000, 8100, 7200, 8800, 7300},
		{68, 8, "RL068", "PRE_REG_DEVIATION_REVIEWER", "Etika & Integritas", "Membandingkan analisis akhir terhadap protokol preregistrasi", "Audit etika & pencabutan klaim", "FLAG_ANOMALY|ENFORCE_CHARTER", 7600, 8900, 8300, 8100, 7000},
		{69, 8, "RL069", "WHISTLEBLOWER_OMBUDSMAN", "Etika & Integritas", "Menindaklanjuti laporan pelanggaran integritas secara rahasia", "Audit etika & pencabutan klaim", "FLAG_ANOMALY|ENFORCE_CHARTER", 6900, 8400, 7400, 7900, 7800},
		{70, 8, "RL070", "RETRACTION_BOARD_OFFICER", "Etika & Integritas", "Menetapkan pencabutan klaim yang terbukti cacat fatal atau palsu", "Audit etika & pencabutan klaim", "FLAG_ANOMALY|ENFORCE_CHARTER", 7200, 9000, 8100, 8300, 7500},
		{71, 8, "RL071", "ETHICS_CHARTER_STEWARD", "Etika & Integritas", "Memelihara piagam etika kolaborasi terbuka antar konsorsium", "Audit etika & pencabutan klaim", "FLAG_ANOMALY|ENFORCE_CHARTER", 7100, 8200, 7300, 8000, 8200},
		// F09: Pendanaan & Tata Kelola (RL072-RL079)
		{72, 9, "RL072", "GRANT_ALLOCATION_CHAIR", "Pendanaan & Tata Kelola", "Mengatur distribusi hibah riset sesuai kebijakan pemerataan", "Alokasi anggaran & mandat terbuka", "ALLOCATE_GRANT|FUND_REPLICATION", 6800, 7400, 7500, 7100, 8400},
		{73, 9, "RL073", "REPLICATION_FUND_STEWARD", "Pendanaan & Tata Kelola", "Mengelola anggaran khusus untuk studi replikasi independen", "Alokasi anggaran & mandat terbuka", "ALLOCATE_GRANT|FUND_REPLICATION", 7100, 7600, 8800, 7300, 8200},
		{74, 9, "RL074", "MILESTONE_DISBURSEMENT_LEAD", "Pendanaan & Tata Kelola", "Mencairkan pendanaan bertahap berbasis ketercapaian artefak terbuka", "Alokasi anggaran & mandat terbuka", "ALLOCATE_GRANT|FUND_REPLICATION", 6900, 7300, 7700, 7800, 8000},
		{75, 9, "RL075", "EQUITY_PORTFOLIO_BALANCER", "Pendanaan & Tata Kelola", "Menyeimbangkan alokasi sumber daya antar sembilan ekosistem", "Alokasi anggaran & mandat terbuka", "ALLOCATE_GRANT|FUND_REPLICATION", 7000, 7200, 7600, 7400, 8700},
		{76, 9, "RL076", "INFRASTRUCTURE_POOL_MANAGER", "Pendanaan & Tata Kelola", "Mengelola kolam infrastruktur komputasi dan penyimpanan bersama", "Alokasi anggaran & mandat terbuka", "ALLOCATE_GRANT|FUND_REPLICATION", 7200, 6900, 8000, 8300, 8300},
		{77, 9, "RL077", "OPEN_MANDATE_ENFORCER", "Pendanaan & Tata Kelola", "Menegakkan kewajiban pembukaan data dan kode penerima hibah", "Alokasi anggaran & mandat terbuka", "ALLOCATE_GRANT|FUND_REPLICATION", 7300, 7800, 8200, 8900, 7900},
		{78, 9, "RL078", "PROGRAM_EVALUATION_AUDITOR", "Pendanaan & Tata Kelola", "Mengevaluasi efektivitas biaya dan dampak program pendanaan", "Alokasi anggaran & mandat terbuka", "ALLOCATE_GRANT|FUND_REPLICATION", 7400, 7900, 7800, 7600, 8100},
		{79, 9, "RL079", "CHARTER_GOVERNANCE_COUNCIL", "Pendanaan & Tata Kelola", "Menetapkan aturan tata kelola dan insentif koordinasi konsorsium", "Alokasi anggaran & mandat terbuka", "ALLOCATE_GRANT|FUND_REPLICATION", 7100, 7500, 7400, 7500, 8900},
		// F10: Penerbitan & Komunikasi (RL080-RL087)
		{80, 10, "RL080", "PREPRINT_MODERATION_DESK", "Penerbitan & Komunikasi", "Memeriksa kelengkapan dasar naskah pracetak sebelum tayang", "Publikasi & komunikasi ilmiah", "PUBLISH_PREPRINT|DISPATCH_ERRATUM", 7400, 7800, 7200, 8200, 7700},
		{81, 10, "RL081", "OPEN_MONOGRAPH_EDITOR", "Penerbitan & Komunikasi", "Menyunting laporan sintesis terbuka dan tautan artefak", "Publikasi & komunikasi ilmiah", "PUBLISH_PREPRINT|DISPATCH_ERRATUM", 7500, 8000, 7300, 8400, 7900},
		{82, 10, "RL082", "NULL_RESULT_PUBLISHER", "Penerbitan & Komunikasi", "Menerbitkan hasil nol agar tidak terjadi bias publikasi", "Publikasi & komunikasi ilmiah", "PUBLISH_PREPRINT|DISPATCH_ERRATUM", 8100, 8200, 8400, 8300, 7600},
		{83, 10, "RL083", "LIVING_EVIDENCE_CURATOR", "Penerbitan & Komunikasi", "Memperbarui ringkasan bukti hidup saat replikasi baru masuk", "Publikasi & komunikasi ilmiah", "PUBLISH_PREPRINT|DISPATCH_ERRATUM", 7900, 7900, 8200, 8600, 8300},
		{84, 10, "RL084", "PLAIN_SUMMARY_WRITER", "Penerbitan & Komunikasi", "Menyusun ringkasan lintas disiplin yang jelas beserta batas model", "Publikasi & komunikasi ilmiah", "PUBLISH_PREPRINT|DISPATCH_ERRATUM", 7200, 7400, 7000, 7900, 8400},
		{85, 10, "RL085", "CITATION_GRAPH_INDEXER", "Penerbitan & Komunikasi", "Mengindeks rujukan bukti, dataset, dan studi replikasi terkait", "Publikasi & komunikasi ilmiah", "PUBLISH_PREPRINT|DISPATCH_ERRATUM", 7400, 7500, 7600, 8800, 8000},
		{86, 10, "RL086", "RETRACTION_NOTICE_DISPATCHER", "Penerbitan & Komunikasi", "Menyebarkan pemberitahuan koreksi atau pencabutan ke seluruh simpul", "Publikasi & komunikasi ilmiah", "PUBLISH_PREPRINT|DISPATCH_ERRATUM", 7300, 8300, 7800, 8500, 8200},
		{87, 10, "RL087", "PRESS_ACCURACY_REVIEWER", "Penerbitan & Komunikasi", "Memastikan pernyataan publik tidak melampaui batas klaim sintetis", "Publikasi & komunikasi ilmiah", "PUBLISH_PREPRINT|DISPATCH_ERRATUM", 7600, 8400, 7400, 8000, 7800},
		// F11: Operasi Laboratorium/Lapangan (RL088-RL095)
		{88, 11, "RL088", "LAB_CAPACITY_SCHEDULER", "Operasi Laboratorium/Lapangan", "Menjadwalkan kapasitas laboratorium untuk eksperimen dan replikasi", "Kapasitas fasilitas & instrumen", "SCHEDULE_LAB|SURGE_THROUGHPUT", 7500, 6800, 8200, 7200, 7900},
		{89, 11, "RL089", "REAGENT_COMPUTE_QUOTA_LEAD", "Operasi Laboratorium/Lapangan", "Mengatur kuota reagen dan komputasi selama lonjakan permintaan", "Kapasitas fasilitas & instrumen", "SCHEDULE_LAB|SURGE_THROUGHPUT", 7400, 6600, 8000, 7300, 7700},
		{90, 11, "RL090", "SAFETY_PROTOCOL_WARDEN", "Operasi Laboratorium/Lapangan", "Menjaga kepatuhan keselamatan operasi laboratorium dan lapangan", "Kapasitas fasilitas & instrumen", "SCHEDULE_LAB|SURGE_THROUGHPUT", 7100, 7200, 7500, 7400, 7400},
		{91, 11, "RL091", "FIELD_STATION_COORDINATOR", "Operasi Laboratorium/Lapangan", "Mengoordinasikan stasiun pengamatan lapangan lintas wilayah", "Kapasitas fasilitas & instrumen", "SCHEDULE_LAB|SURGE_THROUGHPUT", 7800, 6700, 7900, 7600, 8200},
		{92, 11, "RL092", "INSTRUMENT_UPTIME_ENGINEER", "Operasi Laboratorium/Lapangan", "Memelihara ketersediaan instrumen ukur dan klaster akuisisi", "Kapasitas fasilitas & instrumen", "SCHEDULE_LAB|SURGE_THROUGHPUT", 7900, 6500, 7800, 7500, 7300},
		{93, 11, "RL093", "SAMPLE_CUSTODY_HANDLER", "Operasi Laboratorium/Lapangan", "Menjaga rantai lacak sampel fisik dan arsip digital", "Kapasitas fasilitas & instrumen", "SCHEDULE_LAB|SURGE_THROUGHPUT", 7600, 6900, 7700, 8400, 7200},
		{94, 11, "RL094", "CRISIS_SURGE_OPERATOR", "Operasi Laboratorium/Lapangan", "Mengaktifkan kapasitas darurat saat terjadi krisis replikasi atau bencana", "Kapasitas fasilitas & instrumen", "SCHEDULE_LAB|SURGE_THROUGHPUT", 7700, 7000, 8300, 7400, 8500},
		{95, 11, "RL095", "FACILITY_THROUGHPUT_OPTIMIZER", "Operasi Laboratorium/Lapangan", "Mengoptimalkan throughput pengujian tanpa mengorbankan mutu QA", "Kapasitas fasilitas & instrumen", "SCHEDULE_LAB|SURGE_THROUGHPUT", 7500, 7100, 8100, 7500, 7800},
		// F12: Liaison & Koordinasi Lintas Ekosistem (RL096-RL103)
		{96, 12, "RL096", "CROSS_DISCIPLINE_ENVOY", "Liaison & Koordinasi Lintas Ekosistem", "Menghubungkan peneliti antar sembilan ekosistem untuk pertukaran metode", "Koordinasi & konsensus lintas ekosistem", "BROKER_EVIDENCE|SYNC_CONSORTIUM", 7800, 7400, 7900, 8000, 9400},
		{97, 12, "RL097", "CONSORTIUM_SYNTHESIS_LIAISON", "Liaison & Koordinasi Lintas Ekosistem", "Mengoordinasikan sintesis bukti multi-disiplin menuju konsensus", "Koordinasi & konsensus lintas ekosistem", "BROKER_EVIDENCE|SYNC_CONSORTIUM", 8000, 7700, 8100, 8100, 9500},
		{98, 12, "RL098", "SHARED_STANDARD_DIPLOMAT", "Liaison & Koordinasi Lintas Ekosistem", "Menyelaraskan standar pelaporan dan format bukti lintas ekosistem", "Koordinasi & konsensus lintas ekosistem", "BROKER_EVIDENCE|SYNC_CONSORTIUM", 7600, 7500, 7800, 8600, 9200},
		{99, 12, "RL099", "INTER_ECO_DATA_BROKER", "Liaison & Koordinasi Lintas Ekosistem", "Memfasilitasi pertukaran dataset terkurasi antar ekosistem riset", "Koordinasi & konsensus lintas ekosistem", "BROKER_EVIDENCE|SYNC_CONSORTIUM", 7700, 7200, 7700, 8900, 9100},
		{100, 12, "RL100", "JOINT_REPLICATION_CONVENER", "Liaison & Koordinasi Lintas Ekosistem", "Menggalang konsorsium replikasi bersama untuk klaim berdampak tinggi", "Koordinasi & konsensus lintas ekosistem", "BROKER_EVIDENCE|SYNC_CONSORTIUM", 7900, 7600, 8800, 7900, 9300},
		{101, 12, "RL101", "EVIDENCE_HANDOFF_COORDINATOR", "Liaison & Koordinasi Lintas Ekosistem", "Memastikan serah terima bukti dari laboratorium ke tim review berjalan mulus", "Koordinasi & konsensus lintas ekosistem", "BROKER_EVIDENCE|SYNC_CONSORTIUM", 7500, 7800, 8000, 8200, 9200},
		{102, 12, "RL102", "FEDERATED_CONSENSUS_SCRIBE", "Liaison & Koordinasi Lintas Ekosistem", "Mencatat pencapaian konsensus terverifikasi lintas sembilan ekosistem", "Koordinasi & konsensus lintas ekosistem", "BROKER_EVIDENCE|SYNC_CONSORTIUM", 7400, 7900, 8100, 8400, 9400},
		{103, 12, "RL103", "GLOBAL_ATLAS_INTEGRATOR", "Liaison & Koordinasi Lintas Ekosistem", "Mengintegrasikan hasil sembilan ekosistem ke dalam atlas konsorsium terpadu", "Koordinasi & konsensus lintas ekosistem", "BROKER_EVIDENCE|SYNC_CONSORTIUM", 7800, 7700, 8200, 8500, 9600},
	}
}
