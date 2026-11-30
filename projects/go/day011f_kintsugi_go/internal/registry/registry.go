package registry

import (
	"fmt"

	"day011f_kintsugi_go/internal/rng"
)

const (
	ProjectID    = "day011f_kintsugi_go"
	ProjectTitle = "Kintsugi: Federasi Pelestarian Arsip & Warisan Budaya Sintetis"
	SessionDay   = 11
	SessionLet   = "f"

	NumEntities        = 850
	EntitiesPerEco     = 34
	NumEcosystems      = 25
	NumRoleFamilies    = 25
	RolesPerFamily     = 11
	NumRoles           = NumRoleFamilies * RolesPerFamily // 275
	MinEntitiesPerRole = 3

	NumSteps              = 525
	ExpectedDirectedPairs = NumEntities * (NumEntities - 1) // 721,650
	NumStages             = 138
	NumCriteria           = 19

	NumDisruption  = 10
	NumQuality     = 9
	NumCost        = 5
	NumCap         = 4
	NumContract    = 5
	NumPolicy      = 9
	TotalScenarios = NumDisruption * NumQuality * NumCost * NumCap * NumContract * NumPolicy // 81,000

	SmallScenarios   = 180
	SampleScenarios  = 60
	NumSentinels     = 48
	SentinelReps     = 16
	MinSVGs          = 5463
	TargetSVGs       = 5550
	MaxSVGBytes      = 15360
	MinManifestCount = 87900
	MinLogicalGo     = 2350

	MasterSeed uint64 = 0x4B494E5453554749 // "KINTSUGI"
)

type EcosystemConfig struct {
	EcoID           int
	Code            string
	Name            string
	CollectionUnit  string
	PrimaryMetric   string
	SecondaryMetric string
	AlignTarget     float64
	BaseYieldBP     int32
	BaseDegradeBP   int32
	RejectThreshPPM int32
	BaseMigrateCost int32
	BaseRiskPerK    int32
	UncoordRiskPerK int32
	CapacityBase    int32
	SynergyMask     uint32
}

type DisruptionProfile struct {
	ID     int
	Code   string
	DropBP int32
	CapBP  int32
}

type QualityRegime struct {
	ID        int
	Code      string
	DamageAdd int32
	YieldBP   int32
}

type CostRegime struct {
	ID         int
	Code       string
	CostMultBP int32
}

type CapacityRegime struct {
	ID        int
	Code      string
	CapMultBP int32
}

type ContractRule struct {
	ID           int
	Code         string
	FrictionCost int32
	MatchBonusBP int32
}

type PolicyConfig struct {
	ID               int
	Code             string
	Label            string
	MigrateSubsidy   int32
	NeglectPenalty   int32
	FixityMitigateBP int32
	CompatBoostBP    int32
	StorageCoordBP   int32
	ContractRedBP    int32
	DirectSalvageBP  int32
	AdminCost        int32
}

type CriterionSpec struct {
	ID          string
	Description string
	Threshold   string
}

type RoleSpec struct {
	RoleIdx        int
	RoleID         string
	FamilyIdx      int
	FamilyID       string
	FamilyName     string
	RoleName       string
	Jobdesk        string
	AllowedActions string
	CapTier        int32
	AuthLevel      int32
	SupplyBP       int32
	DemandBP       int32
	FixityAccBP    int32
}

type EntitySpec struct {
	EntIdx       int
	EntityID     string
	RoleIdx      int
	RoleID       string
	EcoID        int
	EcoCode      string
	CapacityObjs int32
	UnitCost     int32
	DamageTolPPM int32
	InitialObjs  int32
	OpState      string
}

type RegistryAudit struct {
	NumEntities    int
	NumRoles       int
	UnusedRoles    int
	UniqueJobdesks int
	MinPerRole     int
	MaxPerRole     int
	EcoMin         int
	EcoMax         int
	OK             bool
}

var Ecosystems = [NumEcosystems]EcosystemConfig{
	{0, "E00_PAPER_MANUSCRIPT", "PaperManuscript", "folio_bundle", "paper_integrity_idx", "acid_reject_rate", 0.84, 9200, 270, 4100, 135, 250, 1780, 4200, 0x00410401},
	{1, "E01_PHOTO_NEGATIVE", "PhotoNegative", "negative_sleeve", "emulsion_retain_rate", "vinegar_syndrome_risk", 0.80, 8850, 390, 2900, 175, 310, 2120, 3600, 0x00010005},
	{2, "E02_FILM_REEL", "FilmReel", "canister_reel", "reel_transfer_yield", "splice_loss_rate", 0.79, 8750, 420, 2700, 210, 340, 2350, 3400, 0x0080000B},
	{3, "E03_MAGNETIC_TAPE", "MagneticTape", "tape_cassette", "tape_signal_recovery", "binder_shed_rate", 0.77, 8550, 480, 2500, 225, 360, 2480, 3200, 0x0080C044},
	{4, "E04_VINYL_SHELLAC", "VinylShellac", "disc_album", "groove_fidelity_idx", "warping_reject_rate", 0.81, 8950, 340, 3300, 165, 270, 1890, 3500, 0x00808008},
	{5, "E05_OPTICAL_DISC", "OpticalDisc", "optical_spindle", "ecc_recovery_rate", "disc_rot_loss", 0.83, 9100, 310, 3100, 145, 220, 1640, 4100, 0x002003C0},
	{6, "E06_BORN_DIGITAL_DOCS", "BornDigitalDocs", "sip_package", "fixity_pass_rate", "format_drift_rate", 0.89, 9550, 160, 2200, 120, 150, 1520, 5200, 0x002603C0},
	{7, "E07_WEB_ARCHIVE", "WebArchive", "warc_shard", "warc_replay_score", "link_rot_ratio", 0.85, 9250, 260, 3600, 130, 180, 1690, 4900, 0x002083C0},
	{8, "E08_SOURCE_CODE_HERITAGE", "SourceCodeHeritage", "git_bundle", "repro_build_rate", "dep_missing_rate", 0.86, 9350, 230, 2800, 155, 195, 1820, 4600, 0x002003C0},
	{9, "E09_SCIENTIFIC_DATASETS", "ScientificDatasets", "hdf_netcdf_lot", "fair_schema_score", "bit_corrupt_rate", 0.87, 9450, 190, 2400, 160, 175, 1950, 4800, 0x004003C0},
	{10, "E10_MAPS_ATLASES", "MapsAtlases", "flat_folio", "map_flat_integrity", "fold_tear_loss", 0.82, 9000, 320, 4400, 170, 235, 1710, 3800, 0x00400C01},
	{11, "E11_ARCH_DRAWINGS", "ArchitectureDrawings", "blueprint_roll", "blueprint_contrast_idx", "trace_tear_rate", 0.80, 8800, 370, 4200, 180, 245, 1760, 3700, 0x00040C01},
	{12, "E12_TEXTILE_ARTIFACTS", "TextileArtifacts", "acidfree_box", "fiber_tensile_retain", "uv_fade_loss", 0.76, 8450, 510, 3500, 235, 290, 2180, 3100, 0x01003000},
	{13, "E13_CERAMICS_ARCHAEOLOGY", "CeramicsArchaeology", "padded_crate", "shard_rejoin_rate", "salt_effloresce_rej", 0.83, 9120, 280, 4800, 190, 260, 1940, 3900, 0x01083000},
	{14, "E14_ORAL_HISTORIES", "OralHistories", "av_interview", "transcript_align_rate", "consent_hold_rate", 0.81, 8920, 330, 3900, 150, 210, 1680, 4300, 0x0180C008},
	{15, "E15_LANGUAGE_CORPORA", "LanguageCorpora", "annotated_corpus", "corpus_coverage_idx", "encoding_corrupt_rate", 0.86, 9380, 220, 3200, 140, 165, 1590, 4700, 0x0100C040},
	{16, "E16_NEWSPAPER_MICROFILM", "NewspaperMicrofilm", "silver_reel", "microfilm_ocr_yield", "blemish_reject_rate", 0.82, 9050, 300, 4000, 145, 205, 1620, 4400, 0x00000043},
	{17, "E17_PROVENANCE_REGISTRY", "ProvenanceRegistry", "deed_dossier", "custody_chain_score", "gap_reject_rate", 0.88, 9480, 175, 2600, 185, 190, 2050, 4500, 0x01060001},
	{18, "E18_LEGAL_RECORDS", "LegalRecords", "sealed_docket", "seal_authenticity_idx", "redaction_hold_rate", 0.87, 9400, 200, 2500, 195, 185, 2100, 4400, 0x00060040},
	{19, "E19_NATURAL_HISTORY", "NaturalHistorySpecimens", "specimen_jar", "specimen_preserve_idx", "pest_damage_loss", 0.78, 8650, 440, 3700, 215, 285, 2250, 3500, 0x00182000},
	{20, "E20_HERBARIUM_SEEDBANK", "HerbariumSeedbank", "cryo_voucher", "seed_viability_rate", "moisture_breach_loss", 0.84, 9180, 290, 2800, 205, 255, 2320, 3600, 0x00180200},
	{21, "E21_SOFTWARE_GAME_PRES", "SoftwareGamePreservation", "rom_vm_image", "emulation_boot_rate", "rom_checksum_fail", 0.85, 9220, 275, 3000, 170, 215, 1840, 4200, 0x002003E0},
	{22, "E22_SATELLITE_IMAGERY", "SatelliteImagery", "geo_tiff_band", "band_calib_score", "telemetry_drop_rate", 0.86, 9320, 240, 2700, 185, 200, 1910, 4600, 0x00400600},
	{23, "E23_MUSIC_SCORES_REC", "MusicScoresRecordings", "score_master", "score_legibility_idx", "rights_clearance_hold", 0.80, 8880, 360, 3800, 165, 230, 1770, 3800, 0x01004019},
	{24, "E24_COMMUNITY_HERITAGE", "CommunityHeritageItems", "community_steward", "community_consent_rate", "access_veto_rate", 0.83, 9140, 295, 4300, 155, 225, 1860, 4000, 0x0180F001},
}

var Disruptions = [NumDisruption]DisruptionProfile{
	{0, "DIS_0_Nominal", 0, 10000},
	{1, "DIS_1_BanjirGudang", 350, 9650},
	{2, "DIS_2_KebakaranLokal", 600, 9300},
	{3, "DIS_3_PemotonganDana", 850, 8950},
	{4, "DIS_4_KeusanganFormat", 1100, 8650},
	{5, "DIS_5_SeranganSiber", 1400, 8300},
	{6, "DIS_6_KonflikAkses", 1650, 8000},
	{7, "DIS_7_BencanaIklim", 1950, 7650},
	{8, "DIS_8_KegagalanVendor", 2250, 7300},
	{9, "DIS_9_KrisisStafKombinasi", 2600, 6900},
}

var Qualities = [NumQuality]QualityRegime{
	{0, "QUAL_0_Pristine", 350, 10000},
	{1, "QUAL_1_ArchivalA", 750, 9750},
	{2, "QUAL_2_ArchivalB", 1200, 9450},
	{3, "QUAL_3_MildWear", 1700, 9100},
	{4, "QUAL_4_AcidicShift", 2250, 8700},
	{5, "QUAL_5_BrittleMedia", 2850, 8250},
	{6, "QUAL_6_ActiveDecay", 3500, 7800},
	{7, "QUAL_7_Fragmented", 4200, 7300},
	{8, "QUAL_8_SevereDecay", 4950, 6800},
}

var Costs = [NumCost]CostRegime{
	{0, "COST_0_Subsidized", 7600},
	{1, "COST_1_Moderate", 9000},
	{2, "COST_2_Baseline", 10000},
	{3, "COST_3_Elevated", 11900},
	{4, "COST_4_Crisis", 14200},
}

var Capacities = [NumCap]CapacityRegime{
	{0, "CAP_0_Constrained", 6700},
	{1, "CAP_1_Nominal", 8500},
	{2, "CAP_2_Buffered", 10400},
	{3, "CAP_3_Expanded", 12300},
}

var Contracts = [NumContract]ContractRule{
	{0, "CONT_0_AdHocLoan", 270, 9200},
	{1, "CONT_1_StandardDeposit", 205, 9650},
	{2, "CONT_2_EscrowCompact", 145, 10150},
	{3, "CONT_3_TrustConsortium", 95, 10550},
	{4, "CONT_4_OpenCommons", 60, 10900},
}

var Policies = [NumPolicy]PolicyConfig{
	{0, "POL_0_NoIntervention", "Kontrol tanpa intervensi", 0, 0, 0, 0, 0, 0, 0, 0},
	{1, "POL_1_GeoReplication", "Replikasi geografis", 26, 0, 180, 280, 240, 180, 220, 1150},
	{2, "POL_2_ScheduledMigration", "Migrasi format terjadwal", 12, 38, 320, 360, 180, 140, 260, 1050},
	{3, "POL_3_PeriodicFixityAudit", "Audit fixity berkala", 10, 22, 1080, 380, 220, 260, 460, 1450},
	{4, "POL_4_RiskPriorityDigitize", "Digitalisasi prioritas-risiko", 18, 18, 920, 460, 280, 340, 540, 1600},
	{5, "POL_5_DepositEscrowContract", "Kontrak deposit/escrow", 14, 16, 440, 520, 340, 680, 420, 1400},
	{6, "POL_6_CrossInstExchange", "Pertukaran konservasi lintas-lemb", 16, 14, 340, 940, 460, 560, 360, 1500},
	{7, "POL_7_StorageCapCoord", "Koordinasi kapasitas penyimpanan", 15, 16, 360, 560, 1240, 440, 340, 1750},
	{8, "POL_8_BalancedKintsugi", "Paket Kintsugi seimbang", 24, 28, 1050, 860, 940, 740, 640, 2300},
}

var CriteriaSpecs = [NumCriteria]CriterionSpec{
	{"C01_ExactDimensions", "850 entities, 275 roles, 25 ecosystems, 525 steps, 81,000 scenarios", "exact match"},
	{"C02_RoleCoverage", "All 275 roles used >=3x with unique jobdesks; 1 role & 1 eco/entity", "unused=0, min>=3"},
	{"C03_AllPairsComputed", "Every scenario observed_pairs computed from loop = 721,650, miss=0, self=0", "81000/81000"},
	{"C04_HoleNegControl", "Negative control: holed pair table detects missing_pairs >= 1", "missing_pairs=1"},
	{"C05_ReferenceTrace", "Reference trace has all 721,650 unique pairs with valid steps", "721650 unique"},
	{"C06_ObjectBalance", "Exact integer object ledger (in == salvaged+migrated+rejected+lost+stored)", "unbalanced=0"},
	{"C07_FiniteBounds", "All scenario metrics finite and within model bounds", "non_finite=0"},
	{"C08_HandFixtures", "Hand-calculated compatibility, rejection, yield, conversion fixtures match", "75/75 + model"},
	{"C09_EcosystemDistinct", "All 25 ecosystem benchmarks are substantively distinct", ">=15 distinct"},
	{"C10_DeterminismParity", "Two full runs and worker goroutines 1/2/4/8 produce identical hashes", "all hashes equal"},
	{"C11_OutputVolumes", ">=81,000 scenario rows, >=5,463 valid XML SVGs <=15KB, >=87,900 manifest", "all >= target"},
	{"C12_NoConstantColumns", "Zero constant columns in scenarios_all.csv", "const_cols=0"},
	{"C13_AntiVacuous", "vacuous_flags empty or explained; no always-0/1 degenerate flags", "flags=0"},
	{"C14_NegativeControls", "Negative controls fail as expected (zero-cap, high-damage, zero-offer)", "all neg fail"},
	{"C15_ArchiveParity", "scenarios_all.csv.gz & svgs_all.tar.gz pass verify; results.json synced", "verify OK"},
	{"C16_LogicalGoLines", "Logical Go source lines >= 2,350 (excluding generated tables)", ">=2350 lines"},
	{"C17_CRNSignificance", "CRN 9-policy contrast evaluated with >=3 SE threshold", "reported honestly"},
	{"C18_CleanTracked", "No /Users/, file://, reference.md, RULES.md, binaries tracked", "clean"},
	{"C19_SyntheticScope", "All outputs strictly scoped to synthetic preservation model", "disclaimer present"},
}

type roleFamilyMeta struct {
	id, name, desc, actions string
}

var roleFamilies = [NumRoleFamilies]roleFamilyMeta{
	{"F00", "KuratorKoleksi", "Kurasi & seleksi akuisisi koleksi", "OFFER_LOT,CURATE_SCOPE,SIGN_LOAN"},
	{"F01", "KonservatorFisik", "Konservasi fisik & stabilisasi Kintsugi", "RESTORE_OBJECT,STABILIZE_MEDIA,ASSESS_DAMAGE"},
	{"F02", "ArsiparisDigital", "Pengarsipan digital & pengemasan SIP/AIP", "INGEST_SIP,NORMALIZE_FORMAT,VERIFY_MANIFEST"},
	{"F03", "AuditorFixity", "Audit checksum SHA-256 & integritas bit", "AUDIT_FIXITY,FLAG_BITROT,CERTIFY_HASH"},
	{"F04", "PenilaiKerusakan", "Penilaian tingkat degradasi & rapuh", "ASSESS_DAMAGE,SCORE_RISK,REJECT_UNFIT"},
	{"F05", "SpesialisMigrasiFormat", "Migrasi format & transfer media", "MIGRATE_FORMAT,TRANSCODE_MASTER,CHECK_FIDELITY"},
	{"F06", "PenjagaPenyimpanan", "Alokasi rak vault & kapasitas buffer", "ALLOCATE_VAULT,RESERVE_BUFFER,TRACK_CAPACITY"},
	{"F07", "PengelolaHakAkses", "Kepatuhan hak cipta, lisensi & akses", "CLEAR_RIGHTS,ENFORCE_EMBARGO,APPROVE_ACCESS"},
	{"F08", "LogistikSeniTransit", "Pengepakan iklim & transit antar-lembaga", "DISPATCH_CRATE,MONITOR_SHOCK,VERIFY_HANDOFF"},
	{"F09", "KontraktorDeposit", "Kontrak deposit wajib & escrow koleksi", "DRAFT_DEPOSIT,HOLD_ESCROW,SETTLE_COVENANT"},
	{"F10", "PendanaPelestarian", "Subsidi pelestarian & hibah darurat", "DISBURSE_GRANT,COLLECT_FEE,BALANCE_BUDGET"},
	{"F11", "PengujiMediaAnalog", "Uji pita magnetik, film & shellac", "TEST_CARRIER,BAKE_TAPE,SAMPLE_GROOVE"},
	{"F12", "SpesialisReplikasiGeo", "Replikasi geografis lintas-brankas", "REPLICATE_GEO,SYNC_MIRROR,VERIFY_QUORUM"},
	{"F13", "PencatatProvenance", "Rantai kepemilikan & otentikasi asal", "TRACE_CUSTODY,LOG_PROVENANCE,SEAL_DEED"},
	{"F14", "KoordinatorKomunitas", "Persetujuan komunitas & repatriasi", "SEEK_CONSENT,MEDIATE_RETURN,HONOR_VETO"},
	{"F15", "PengelolaEmulasi", "Emulasi perangkat lunak & OS lawas", "BOOT_EMULATOR,MOUNT_ROM,VALIDATE_RUNTIME"},
	{"F16", "PengendaliIklimMikro", "Kontrol suhu, RH & bebas-hama gudang", "REGULATE_RH,FILTER_AIR,TRAP_PEST"},
	{"F17", "PengawasBencanaKoleksi", "Kesiapsiagaan banjir, api & evakuasi", "TRIGGER_SALVAGE,EVACUATE_VAULT,DRILL_RECOVERY"},
	{"F18", "AnalisRisikoHilang", "Pemodelan risiko hilang & prioritas", "MODEL_LOSS,RANK_PRIORITY,REPORT_EXPOSURE"},
	{"F19", "PemeliharaPeralatan", "Kalibrasi pemindai, proyektor & rak", "SERVICE_SCANNER,CALIBRATE_OPTICS,LOG_UPTIME"},
	{"F20", "MediatorRepatriasi", "Mediasi sengketa kepemilikan & pinjam", "MEDIATE_CLAIM,NEGOTIATE_SHARE,RESOLVE_HOLD"},
	{"F21", "PengukurMutuMetadata", "Validasi metadata PREMIS/METS/FAIR", "VALIDATE_META,ENRICH_SCHEMA,AUDIT_COMPLETENESS"},
	{"F22", "AuditorNeracaObjek", "Rekonsiliasi masuk-keluar jumlah objek", "RECONCILE_COUNT,AUDIT_BALANCE,TRACE_DISPOSAL"},
	{"F23", "PemeriksaKepatuhan", "Kepatuhan hukum deposit & standar ISO", "CHECK_MANDATE,INSPECT_VAULT,ISSUE_CLEARANCE"},
	{"F24", "SertifikasiKonsensus", "Sertifikasi cakupan & penutup federasi", "VERIFY_COVERAGE,SIGN_HASH,CERTIFY_REPORT"},
}

var subRoleSuffixes = [RolesPerFamily]string{
	"LEAD", "ANALYST", "STEWARD", "INSPECTOR", "COORDINATOR",
	"SPECIALIST", "OPERATOR", "AUDITOR", "PLANNER", "CUSTODIAN",
}

func BuildRoles275() [NumRoles]RoleSpec {
	var roles [NumRoles]RoleSpec
	idx := 0
	for fIdx, fm := range roleFamilies {
		for sIdx, suf := range subRoleSuffixes {
			rid := fmt.Sprintf("RL%03d", idx)
			rname := fmt.Sprintf("%s_%s", fm.name, suf)
			capTier := int32(1 + ((fIdx + sIdx) % 5))
			auth := int32(1 + ((fIdx*3 + sIdx) % 4))
			supBP := int32(7400 - fIdx*130 + sIdx*110)
			if fIdx <= 2 || fIdx == 5 || fIdx == 8 || fIdx == 12 {
				supBP += 1300
			}
			if supBP < 2800 {
				supBP = 2800
			}
			if supBP > 9800 {
				supBP = 9800
			}
			demBP := int32(4300 + fIdx*160 + sIdx*95)
			if fIdx == 1 || fIdx == 3 || fIdx == 6 || fIdx == 11 || fIdx == 16 {
				demBP += 1200
			}
			if demBP < 3000 {
				demBP = 3000
			}
			if demBP > 9800 {
				demBP = 9800
			}
			fixBP := int32(7300 + ((fIdx*7+sIdx*13)%25)*100)
			jobdesk := fmt.Sprintf("[%s] %s (%s) - %s: pelestarian tingkat-%d, otorisasi-%d, dan audit keutuhan koleksi.",
				rid, fm.desc, fm.name, rname, capTier, auth)

			roles[idx] = RoleSpec{
				RoleIdx:        idx,
				RoleID:         rid,
				FamilyIdx:      fIdx,
				FamilyID:       fm.id,
				FamilyName:     fm.name,
				RoleName:       rname,
				Jobdesk:        jobdesk,
				AllowedActions: fm.actions,
				CapTier:        capTier,
				AuthLevel:      auth,
				SupplyBP:       supBP,
				DemandBP:       demBP,
				FixityAccBP:    fixBP,
			}
			idx++
		}
	}
	return roles
}

func BuildRoleCompatMatrix(roles *[NumRoles]RoleSpec) [NumRoles][NumRoles]int32 {
	var mat [NumRoles][NumRoles]int32
	for i := 0; i < NumRoles; i++ {
		for j := 0; j < NumRoles; j++ {
			fi := roles[i].FamilyIdx
			fj := roles[j].FamilyIdx
			score := int32(5150)
			upI := fi <= 2 || fi == 5 || fi == 8 || fi == 13 || fi == 14
			trJ := fj == 1 || fj == 3 || fj == 5 || fj == 6 || fj == 12 || fj == 15 || fj == 16
			if upI && trJ {
				score += 2500
			} else if fi == fj {
				score += 1100
			} else {
				score += 1400
			}
			dt := roles[i].CapTier - roles[j].CapTier
			if dt >= -1 && dt <= 1 {
				score += 650
			}
			if roles[i].AuthLevel+roles[j].AuthLevel >= 5 {
				score += 450
			}
			if score > 9900 {
				score = 9900
			}
			mat[i][j] = score
		}
	}
	return mat
}

func BuildEntities850(roles *[NumRoles]RoleSpec) [NumEntities]EntitySpec {
	var ents [NumEntities]EntitySpec
	opStates := [4]string{"READY", "BUFFERED", "HIGH_UTIL", "AUDIT_WATCH"}
	for i := 0; i < NumEntities; i++ {
		ecoID := i / EntitiesPerEco
		roleIdx := i % NumRoles // 0..24 used 4x, 25..274 used 3x => 100+750=850
		eco := &Ecosystems[ecoID]
		role := &roles[roleIdx]

		prng := rng.NewXoshiro256(rng.DeriveEntitySeed(MasterSeed, uint32(i)))
		capObjs := (eco.CapacityBase*10)/EntitiesPerEco + prng.RangeInt32(-320, 720)
		if capObjs < 750 {
			capObjs = 750
		}
		unitCost := eco.BaseMigrateCost + prng.RangeInt32(-18, 28) + role.CapTier*4
		tol := eco.RejectThreshPPM + prng.RangeInt32(-300, 400)
		if tol < 650 {
			tol = 650
		}
		initObjs := prng.RangeInt32(1100, 5600)

		ents[i] = EntitySpec{
			EntIdx:       i,
			EntityID:     fmt.Sprintf("ENT_%03d", i),
			RoleIdx:      roleIdx,
			RoleID:       role.RoleID,
			EcoID:        ecoID,
			EcoCode:      eco.Code,
			CapacityObjs: capObjs,
			UnitCost:     unitCost,
			DamageTolPPM: tol,
			InitialObjs:  initObjs,
			OpState:      opStates[(i+role.FamilyIdx)%4],
		}
	}
	return ents
}

func AuditRegistry(ents *[NumEntities]EntitySpec, roles *[NumRoles]RoleSpec) RegistryAudit {
	var roleCnt [NumRoles]int
	var ecoCnt [NumEcosystems]int
	jobdeskSet := make(map[string]struct{}, NumRoles)

	for i := 0; i < NumRoles; i++ {
		jobdeskSet[roles[i].Jobdesk] = struct{}{}
	}
	for i := 0; i < NumEntities; i++ {
		roleCnt[ents[i].RoleIdx]++
		ecoCnt[ents[i].EcoID]++
	}
	unused, minR, maxR := 0, 999999, 0
	for r := 0; r < NumRoles; r++ {
		if roleCnt[r] == 0 {
			unused++
		}
		if roleCnt[r] < minR {
			minR = roleCnt[r]
		}
		if roleCnt[r] > maxR {
			maxR = roleCnt[r]
		}
	}
	ecoMin, ecoMax := 999999, 0
	for e := 0; e < NumEcosystems; e++ {
		if ecoCnt[e] < ecoMin {
			ecoMin = ecoCnt[e]
		}
		if ecoCnt[e] > ecoMax {
			ecoMax = ecoCnt[e]
		}
	}
	ok := unused == 0 && len(jobdeskSet) == NumRoles && minR >= MinEntitiesPerRole && ecoMin == EntitiesPerEco && ecoMax == EntitiesPerEco
	return RegistryAudit{
		NumEntities:    NumEntities,
		NumRoles:       NumRoles,
		UnusedRoles:    unused,
		UniqueJobdesks: len(jobdeskSet),
		MinPerRole:     minR,
		MaxPerRole:     maxR,
		EcoMin:         ecoMin,
		EcoMax:         ecoMax,
		OK:             ok,
	}
}
