package registry

import (
	"fmt"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/catalog"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
)

type RoleSpec struct {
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

type EntitySpec struct {
	ID            int
	EntityID      string
	RoleID        int
	EcosystemID   int
	Jobdesk       string
	CapacityFp    int64
	EvidenceQfp   int64
	ExpertiseFp   int64
	ResourcesFp   int64
	CredibilityFp int64
}

type Registry struct {
	Roles        [config.NumRoles]RoleSpec
	Entities     [config.NumEntities]EntitySpec
	RoleUsage    [config.NumRoles]int
	EcoCounts    [config.NumEcosystems]int
	CompatMatrix [config.NumRoles][config.NumRoles]int64
}

var familyNames = [config.NumRoleFamilies]string{
	"Perencanaan Riset",
	"Desain Eksperimen",
	"Pengumpulan Data & Instrumentasi",
	"Statistik & Metode Kausal",
	"Perangkat Lunak & Komputasi",
	"Kurasi Data & Metadata",
	"Peer Review",
	"Replikasi & Verifikasi",
	"Etika & Integritas",
	"Pendanaan & Tata Kelola",
	"Penerbitan & Komunikasi",
	"Operasi Laboratorium/Lapangan",
	"Liaison & Koordinasi Lintas Ekosistem",
}

var roleNames104 = [config.NumRoles]string{
	// F00: Perencanaan Riset (RL000-RL007)
	"HYPOTHESIS_ARCHITECT", "GAP_SURVEY_LEAD", "PREREGISTRATION_EDITOR", "SCOPE_BOUNDARY_PLANNER",
	"POWER_BUDGET_ANALYST", "CONSORTIUM_ROADMAP_LEAD", "PRIOR_EVIDENCE_SYNTHESIST", "FEASIBILITY_ASSESSOR",
	// F01: Desain Eksperimen (RL008-RL015)
	"RANDOMIZATION_DESIGNER", "FACTORIAL_GRID_PLANNER", "BLINDING_PROTOCOL_LEAD", "CONTROL_ARM_ARCHITECT",
	"CONFOUNDER_STRATIFIER", "SAMPLE_FRAME_DESIGNER", "CALIBRATION_TARGET_SETTER", "AB_BENCHMARK_DESIGNER",
	// F02: Pengumpulan Data & Instrumentasi (RL016-RL023)
	"SENSOR_CALIBRATION_TECH", "FIELD_SAMPLING_COLLECTOR", "TELEMETRY_INGEST_OPERATOR", "ASSAY_ACQUISITION_LEAD",
	"SURVEY_INSTRUMENT_STEWARD", "DRIFT_CORRECTION_OPERATOR", "RAW_SIGNAL_LOGGER", "MEASUREMENT_QA_INSPECTOR",
	// F03: Statistik & Metode Kausal (RL024-RL031)
	"CAUSAL_DAG_MODELER", "BAYESIAN_POSTERIOR_ANALYST", "ROBUST_INFERENCE_AUDITOR", "MULTIPLE_TEST_CONTROLLER",
	"SENSITIVITY_BOUNDS_ANALYST", "MISSING_DATA_IMPUTER", "HIERARCHICAL_MODEL_LEAD", "FALSE_DISCOVERY_GUARD",
	// F04: Perangkat Lunak & Komputasi (RL032-RL039)
	"REPRODUCIBLE_PIPELINE_ENG", "CONTAINER_ENV_PINNER", "DETERMINISTIC_SEED_STEWARD", "BENCHMARK_HARNESS_DEV",
	"LEAKAGE_DETECTION_AUDITOR", "WORKFLOW_ORCHESTRATOR", "ARTIFACT_HASH_VERIFIER", "NUMERICAL_STABILITY_TESTER",
	// F05: Kurasi Data & Metadata (RL040-RL047)
	"SCHEMA_METADATA_CURATOR", "PROVENANCE_LINEAGE_KEEPER", "ANONYMIZATION_STEWARD", "FAIR_REPOSITORY_ARCHIVIST",
	"VERSIONED_DATASET_PUBLISHER", "LICENSE_ACCESS_CLASSIFIER", "CHECKSUM_CATALOG_AUDITOR", "ONTOLOGY_ALIGNMENT_LEAD",
	// F06: Peer Review (RL048-RL055)
	"METHODOLOGY_REVIEWER", "STATISTICAL_REFEREE", "CODE_ARTIFACT_REFEREE", "DOMAIN_EXPERT_REFEREE",
	"ASSOCIATE_HANDLE_EDITOR", "CONSTRUCTIVE_SYNTHESIS_CHAIR", "BLIND_REVIEW_COORDINATOR", "REBUTTAL_ARBITER",
	// F07: Replikasi & Verifikasi (RL056-RL063)
	"DIRECT_REPLICATION_LEAD", "CONCEPTUAL_REPLICATION_LEAD", "CROSS_LAB_VALIDATION_TECH", "PRECOMPUTED_CHECK_VERIFIER",
	"OUT_OF_SAMPLE_TESTER", "ADVERSARIAL_RED_TEAMER", "CONSENSUS_RECONCILER", "ERRATUM_CORRECTION_LEAD",
	// F08: Etika & Integritas (RL064-RL071)
	"CONFLICT_DISCLOSURE_AUDITOR", "P_HACKING_DETECTOR", "FABRICATION_ANOMALY_SCREEN", "DATA_PRIVACY_COMPLIANCE",
	"PRE_REG_DEVIATION_REVIEWER", "WHISTLEBLOWER_OMBUDSMAN", "RETRACTION_BOARD_OFFICER", "ETHICS_CHARTER_STEWARD",
	// F09: Pendanaan & Tata Kelola (RL072-RL079)
	"GRANT_ALLOCATION_CHAIR", "REPLICATION_FUND_STEWARD", "MILESTONE_DISBURSEMENT_LEAD", "EQUITY_PORTFOLIO_BALANCER",
	"INFRASTRUCTURE_POOL_MANAGER", "OPEN_MANDATE_ENFORCER", "PROGRAM_EVALUATION_AUDITOR", "CHARTER_GOVERNANCE_COUNCIL",
	// F10: Penerbitan & Komunikasi (RL080-RL087)
	"PREPRINT_MODERATION_DESK", "OPEN_MONOGRAPH_EDITOR", "NULL_RESULT_PUBLISHER", "LIVING_EVIDENCE_CURATOR",
	"PLAIN_SUMMARY_WRITER", "CITATION_GRAPH_INDEXER", "RETRACTION_NOTICE_DISPATCHER", "PRESS_ACCURACY_REVIEWER",
	// F11: Operasi Laboratorium/Lapangan (RL088-RL095)
	"LAB_CAPACITY_SCHEDULER", "REAGENT_COMPUTE_QUOTA_LEAD", "SAFETY_PROTOCOL_WARDEN", "FIELD_STATION_COORDINATOR",
	"INSTRUMENT_UPTIME_ENGINEER", "SAMPLE_CUSTODY_HANDLER", "CRISIS_SURGE_OPERATOR", "FACILITY_THROUGHPUT_OPTIMIZER",
	// F12: Liaison & Koordinasi Lintas Ekosistem (RL096-RL103)
	"CROSS_DISCIPLINE_ENVOY", "CONSORTIUM_SYNTHESIS_LIAISON", "SHARED_STANDARD_DIPLOMAT", "INTER_ECO_DATA_BROKER",
	"JOINT_REPLICATION_CONVENER", "EVIDENCE_HANDOFF_COORDINATOR", "FEDERATED_CONSENSUS_SCRIBE", "GLOBAL_ATLAS_INTEGRATOR",
}

var familyActions = [config.NumRoleFamilies]string{
	"PROPOSE_CLAIM|PREREGISTER",
	"DESIGN_ARM|SET_BLINDING",
	"INGEST_SIGNAL|CALIBRATE_SENSOR",
	"AUDIT_INFERENCE|CHECK_FDR",
	"PIN_ENV|VERIFY_HASH",
	"CURATE_FAIR|ALIGN_SCHEMA",
	"SCORE_REVIEW|ARBITRATE_REBUTTAL",
	"RUN_REPLICATION|RECONCILE_CONSENSUS",
	"FLAG_ANOMALY|ENFORCE_CHARTER",
	"ALLOCATE_GRANT|FUND_REPLICATION",
	"PUBLISH_PREPRINT|DISPATCH_ERRATUM",
	"SCHEDULE_LAB|SURGE_THROUGHPUT",
	"BROKER_EVIDENCE|SYNC_CONSORTIUM",
}

var familyAuthorities = [config.NumRoleFamilies]string{
	"Preregistrasi & desain awal",
	"Protokol eksperimen & kontrol",
	"Akuisisi & QA pengukuran",
	"Validitas statistik & kausal",
	"Reprodusibilitas komputasi",
	"Kurasi FAIR & garis keturunan data",
	"Keputusan editorial & review",
	"Verifikasi replikasi independen",
	"Audit etika & pencabutan klaim",
	"Alokasi anggaran & mandat terbuka",
	"Publikasi & komunikasi ilmiah",
	"Kapasitas fasilitas & instrumen",
	"Koordinasi & konsensus lintas ekosistem",
}

func BuildCanonicalRegistry() Registry {
	var reg Registry
	roleCat := catalog.BuildRoleCatalog104()
	for r := 0; r < config.NumRoles; r++ {
		rc := roleCat[r]
		reg.Roles[r] = RoleSpec{
			ID:             rc.ID,
			FamilyID:       rc.FamilyID,
			Code:           rc.Code,
			Name:           rc.Name,
			FamilyName:     rc.FamilyName,
			Jobdesk:        rc.Jobdesk,
			AuthorityBound: rc.AuthorityBound,
			AllowedActions: rc.AllowedActions,
			EvidenceWFp:    rc.EvidenceWFp,
			ReviewWFp:      rc.ReviewWFp,
			ReplicateWFp:   rc.ReplicateWFp,
			CurateWFp:      rc.CurateWFp,
			CoordWFp:       rc.CoordWFp,
		}
	}

	// Distribute 336 entities: 38 on E0..E2 (114), 37 on E3..E8 (222)
	var ecoAssign [config.NumEntities]int
	idx := 0
	for e := 0; e < config.NumEcosystems; e++ {
		for k := 0; k < config.Ecosystems[e].EntityCount; k++ {
			ecoAssign[idx] = e
			idx++
		}
	}

	cat := catalog.BuildEntityCatalog336()
	prng := rng.NewSplitMix64(0x11B02026104)
	for i := 0; i < config.NumEntities; i++ {
		roleID := cat[i].RoleID // guarantees every role 0..103 used >= 3 times
		ecoID := cat[i].EcosystemID
		specTag := fmt.Sprintf("%s:%s:%s:%s", config.Ecosystems[ecoID].Code, reg.Roles[roleID].Name, cat[i].DisciplineTag, cat[i].LabUnit)
		reg.Entities[i] = EntitySpec{
			ID:            i,
			EntityID:      cat[i].Code,
			RoleID:        roleID,
			EcosystemID:   ecoID,
			Jobdesk:       reg.Roles[roleID].Jobdesk + " [" + specTag + "]",
			CapacityFp:    (cat[i].BaseCapFp + prng.NextFpRange(7400, 12600)) / 2,
			EvidenceQfp:   prng.NextFpRange(6800, 9800),
			ExpertiseFp:   prng.NextFpRange(7200, 12200),
			ResourcesFp:   prng.NextFpRange(7000, 12000),
			CredibilityFp: prng.NextFpRange(7500, 9900),
		}
		reg.RoleUsage[roleID]++
		reg.EcoCounts[ecoID]++
	}

	// Precompute 104x104 role compatibility matrix
	for i := 0; i < config.NumRoles; i++ {
		fi := reg.Roles[i].FamilyID
		for j := 0; j < config.NumRoles; j++ {
			fj := reg.Roles[j].FamilyID
			base := int64(8200)
			if fi == fj {
				base = 10800
			} else if fi == 12 || fj == 12 {
				base = 11200 // liaison family boosts cross-role compatibility
			} else if (fi+fj)%3 == 0 {
				base = 9600
			}
			reg.CompatMatrix[i][j] = base
		}
	}
	return reg
}

var CanonicalRegistry = BuildCanonicalRegistry()

func (r *Registry) Validate() error {
	for i := 0; i < config.NumRoles; i++ {
		if r.Roles[i].ID != i || r.RoleUsage[i] < 1 || r.Roles[i].Jobdesk == "" {
			return fmt.Errorf("invalid or unused role %d", i)
		}
	}
	totalE := 0
	for e := 0; e < config.NumEcosystems; e++ {
		if r.EcoCounts[e] != config.Ecosystems[e].EntityCount {
			return fmt.Errorf("ecosystem %d count mismatch", e)
		}
		totalE += r.EcoCounts[e]
	}
	if totalE != config.NumEntities {
		return fmt.Errorf("total entities %d != %d", totalE, config.NumEntities)
	}
	return nil
}
