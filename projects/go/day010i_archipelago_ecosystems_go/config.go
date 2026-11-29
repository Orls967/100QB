package main

import "fmt"

const (
	NEcos          = 4
	NRoles         = 16
	NEntities      = 128
	EntitiesPerEco = 32
	NSteps         = 120
)

const (
	EcoMangrove = 0
	EcoSeagrass = 1
	EcoCoral    = 2
	EcoForest   = 3
)

const (
	RoleProducer          = 0
	RoleHabitatBuilder    = 1
	RolePollinator        = 2
	RoleSeedDisperser     = 3
	RoleGrazer            = 4
	RoleFilterFeeder      = 5
	RolePlanktivore       = 6
	RoleDetritivore       = 7
	RoleDecomposer        = 8
	RolePrey              = 9
	RoleOmnivore          = 10
	RoleMesopredator      = 11
	RolePredator          = 12
	RoleApexPredator      = 13
	RoleEcosystemEngineer = 14
	RoleNutrientTransport = 15
)

type EcosystemSpec struct {
	ID              int
	Code            string
	Slug            string
	Name            string
	BaseCapFp       int64
	InitNutrientFp  int64
	InitDetritusFp  int64
	InflowRateFp    int64
	OutflowRateFp   int64
	SalinityBaseFp  int64
	TempSensFp      int64
	BenchmarkTarget int64
	TargetName      string
}

var Ecosystems = [NEcos]EcosystemSpec{
	{
		ID: 0, Code: "MANGROVE", Slug: "mangrove", Name: "Muara Mangrove",
		BaseCapFp: 3200000, InitNutrientFp: 450000, InitDetritusFp: 300000,
		InflowRateFp: 22000, OutflowRateFp: 450, SalinityBaseFp: 18000, TempSensFp: 9000,
		BenchmarkTarget: 7500, TargetName: "recruit_rate",
	},
	{
		ID: 1, Code: "SEAGRASS", Slug: "seagrass", Name: "Padang Lamun",
		BaseCapFp: 2800000, InitNutrientFp: 380000, InitDetritusFp: 220000,
		InflowRateFp: 18000, OutflowRateFp: 500, SalinityBaseFp: 32000, TempSensFp: 10500,
		BenchmarkTarget: 8000, TargetName: "cover_stability",
	},
	{
		ID: 2, Code: "CORAL", Slug: "coral", Name: "Terumbu Karang",
		BaseCapFp: 3000000, InitNutrientFp: 320000, InitDetritusFp: 180000,
		InflowRateFp: 14000, OutflowRateFp: 550, SalinityBaseFp: 35000, TempSensFp: 13000,
		BenchmarkTarget: 7000, TargetName: "live_coral_cover",
	},
	{
		ID: 3, Code: "COASTAL_FOREST", Slug: "coastal_forest", Name: "Hutan Pesisir",
		BaseCapFp: 3600000, InitNutrientFp: 500000, InitDetritusFp: 360000,
		InflowRateFp: 24000, OutflowRateFp: 400, SalinityBaseFp: 2000, TempSensFp: 8500,
		BenchmarkTarget: 7800, TargetName: "canopy_biomass",
	},
}

type RoleSpec struct {
	ID              int
	Code            string
	Jobdesk         string
	CanMigrate      bool
	IsWaTorBaseline bool
	WaTorOrigin     string
	GrowthFp        int64
	MortFp          int64
	FeedEffFp       int64
	InteractMask    uint16
	AuditMetric     string
}

func maskRoles(roles ...int) uint16 {
	var m uint16
	for _, r := range roles {
		m |= uint16(1) << uint(r)
	}
	return m
}

var Roles = [NRoles]RoleSpec{
	{
		ID: 0, Code: "PRODUCER",
		Jobdesk:    "Menghasilkan biomassa autotrof sintetis dari nutrien tersedia",
		CanMigrate: false, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 1450, MortFp: 220, FeedEffFp: 7200, InteractMask: 0, AuditMetric: "autotrophy_gain",
	},
	{
		ID: 1, Code: "HABITAT_BUILDER",
		Jobdesk:    "Membentuk struktur habitat persisten yang menaikkan daya dukung lokal",
		CanMigrate: false, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 850, MortFp: 140, FeedEffFp: 6800, InteractMask: 0, AuditMetric: "habitat_struct",
	},
	{
		ID: 2, Code: "POLLINATOR",
		Jobdesk:    "Memindahkan serbuk sari untuk mendukung laju reproduksi produsen pesisir",
		CanMigrate: true, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 620, MortFp: 310, FeedEffFp: 5500, InteractMask: maskRoles(RoleProducer, RoleHabitatBuilder), AuditMetric: "pollination_boost",
	},
	{
		ID: 3, Code: "SEED_DISPERSER",
		Jobdesk:    "Memindahkan benih atau propagul antarlokasi untuk pemulihan kanopi dan muara",
		CanMigrate: true, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 580, MortFp: 290, FeedEffFp: 5600, InteractMask: maskRoles(RoleProducer, RoleHabitatBuilder), AuditMetric: "propagule_flux",
	},
	{
		ID: 4, Code: "GRAZER",
		Jobdesk:    "Mengonsumsi produsen dan mengendalikan dominasi alga atau biomassa berlebih",
		CanMigrate: false, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 740, MortFp: 340, FeedEffFp: 4200, InteractMask: maskRoles(RoleProducer), AuditMetric: "grazing_flux",
	},
	{
		ID: 5, Code: "FILTER_FEEDER",
		Jobdesk:    "Menyaring partikel tersuspensi dan detritus halus dari kolom perairan",
		CanMigrate: false, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 680, MortFp: 280, FeedEffFp: 4500, InteractMask: maskRoles(RolePlanktivore), AuditMetric: "filtration_flux",
	},
	{
		ID: 6, Code: "PLANKTIVORE",
		Jobdesk:    "Memindahkan biomassa plankton dan nutrien mikro ke tingkat trofik menengah",
		CanMigrate: true, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 780, MortFp: 360, FeedEffFp: 4300, InteractMask: maskRoles(RoleProducer), AuditMetric: "plankton_transfer",
	},
	{
		ID: 7, Code: "DETRITIVORE",
		Jobdesk:    "Memakan detritus organik dan mempercepat penguraian mekanis",
		CanMigrate: false, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 640, MortFp: 270, FeedEffFp: 4800, InteractMask: 0, AuditMetric: "detritus_intake",
	},
	{
		ID: 8, Code: "DECOMPOSER",
		Jobdesk:    "Mengembalikan detritus organik menjadi nutrien tersedia bagi produsen",
		CanMigrate: false, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 720, MortFp: 250, FeedEffFp: 7500, InteractMask: 0, AuditMetric: "nutrient_mineralized",
	},
	{
		ID: 9, Code: "PREY",
		Jobdesk:    "Baseline ikan Wa-Tor: bereproduksi cepat dari produsen dan menjadi sumber energi pemangsa",
		CanMigrate: true, IsWaTorBaseline: true, WaTorOrigin: "day008b_fish",
		GrowthFp: 960, MortFp: 350, FeedEffFp: 4600, InteractMask: maskRoles(RoleProducer, RolePlanktivore), AuditMetric: "prey_turnover",
	},
	{
		ID: 10, Code: "OMNIVORE",
		Jobdesk:    "Mengonsumsi produsen dan mangsa kecil sesuai aturan interaksi trofik",
		CanMigrate: true, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 650, MortFp: 310, FeedEffFp: 4000, InteractMask: maskRoles(RoleProducer, RoleGrazer, RoleDetritivore, RolePrey), AuditMetric: "omnivory_flux",
	},
	{
		ID: 11, Code: "MESOPREDATOR",
		Jobdesk:    "Memangsa kelompok mangsa menengah dan dikendalikan oleh predator puncak",
		CanMigrate: true, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 540, MortFp: 330, FeedEffFp: 3600, InteractMask: maskRoles(RoleGrazer, RolePlanktivore, RolePrey, RoleFilterFeeder), AuditMetric: "meso_predation",
	},
	{
		ID: 12, Code: "PREDATOR",
		Jobdesk:    "Baseline hiu Wa-Tor: memangsa ikan/mangsa untuk kendali populasi dan mati bila energi habis",
		CanMigrate: true, IsWaTorBaseline: true, WaTorOrigin: "day008b_shark",
		GrowthFp: 480, MortFp: 410, FeedEffFp: 3400, InteractMask: maskRoles(RolePrey, RoleGrazer, RolePlanktivore, RoleOmnivore), AuditMetric: "shark_predation",
	},
	{
		ID: 13, Code: "APEX_PREDATOR",
		Jobdesk:    "Memberi kendali top-down pada mesopredator dan predator di seluruh jaringan trofik",
		CanMigrate: true, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 360, MortFp: 290, FeedEffFp: 3200, InteractMask: maskRoles(RoleMesopredator, RolePredator, RoleOmnivore), AuditMetric: "apex_control",
	},
	{
		ID: 14, Code: "ECOSYSTEM_ENGINEER",
		Jobdesk:    "Mengubah sedimen dan stabilitas fisik substrat tanpa membangun struktur karang/kanopi utama",
		CanMigrate: false, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 520, MortFp: 210, FeedEffFp: 6000, InteractMask: 0, AuditMetric: "substrate_stability",
	},
	{
		ID: 15, Code: "NUTRIENT_TRANSPORTER",
		Jobdesk:    "Memindahkan nutrien antarekosistem melalui migrasi lintas koridor",
		CanMigrate: true, IsWaTorBaseline: false, WaTorOrigin: "extension",
		GrowthFp: 510, MortFp: 280, FeedEffFp: 5000, InteractMask: maskRoles(RoleProducer, RolePlanktivore), AuditMetric: "nutrient_export",
	},
}

type EntitySpec struct {
	ID            int
	Code          string
	RoleID        int
	HomeEco       int
	InitBiomassFp int64
	AffinityFp    int64
	Jobdesk       string
}

// Per-ecosystem 32-entity role allocation tables.
// Every ecosystem uses an appropriate subset; all 16 roles are covered across the atlas.
var ecoRoleTemplates = [NEcos][EntitiesPerEco]int{
	// E0: MANGROVE (no CORAL-only planktivore heavy? Actually uses 14 roles: all except POLLINATOR? Wait: mangrove has pollinators too! Let's include 14 roles in mangrove, omit PLANKTIVORE & FILTER_FEEDER? Or include them!)
	{
		RoleProducer, RoleProducer, RoleProducer, RoleProducer,
		RoleHabitatBuilder, RoleHabitatBuilder, RoleHabitatBuilder,
		RolePollinator, RolePollinator,
		RoleSeedDisperser, RoleSeedDisperser, RoleSeedDisperser,
		RoleGrazer, RoleGrazer,
		RoleFilterFeeder, RoleFilterFeeder,
		RoleDetritivore, RoleDetritivore, RoleDetritivore,
		RoleDecomposer, RoleDecomposer, RoleDecomposer,
		RolePrey, RolePrey, RolePrey,
		RoleOmnivore, RoleOmnivore,
		RoleMesopredator, RolePredator, RoleApexPredator,
		RoleEcosystemEngineer, RoleNutrientTransport,
	},
	// E1: SEAGRASS (13 roles: no POLLINATOR, no SEED_DISPERSER, no APEX_PREDATOR? Or has SEED_DISPERSER/PREY/GRAZER)
	{
		RoleProducer, RoleProducer, RoleProducer, RoleProducer, RoleProducer,
		RoleHabitatBuilder, RoleHabitatBuilder,
		RoleGrazer, RoleGrazer, RoleGrazer, RoleGrazer,
		RoleFilterFeeder, RoleFilterFeeder, RoleFilterFeeder,
		RolePlanktivore, RolePlanktivore,
		RoleDetritivore, RoleDetritivore,
		RoleDecomposer, RoleDecomposer, RoleDecomposer,
		RolePrey, RolePrey, RolePrey, RolePrey,
		RoleOmnivore, RoleOmnivore,
		RoleMesopredator, RolePredator, RolePredator,
		RoleEcosystemEngineer, RoleNutrientTransport,
	},
	// E2: CORAL (13 roles: marine reef, no POLLINATOR, no SEED_DISPERSER)
	{
		RoleProducer, RoleProducer, RoleProducer,
		RoleHabitatBuilder, RoleHabitatBuilder, RoleHabitatBuilder, RoleHabitatBuilder,
		RoleGrazer, RoleGrazer, RoleGrazer,
		RoleFilterFeeder, RoleFilterFeeder, RoleFilterFeeder,
		RolePlanktivore, RolePlanktivore, RolePlanktivore,
		RoleDetritivore, RoleDetritivore,
		RoleDecomposer, RoleDecomposer,
		RolePrey, RolePrey, RolePrey, RolePrey,
		RoleOmnivore, RoleOmnivore,
		RoleMesopredator, RoleMesopredator,
		RolePredator, RoleApexPredator,
		RoleEcosystemEngineer, RoleNutrientTransport,
	},
	// E3: COASTAL_FOREST (12 roles: terrestrial, no FILTER_FEEDER, no PLANKTIVORE)
	{
		RoleProducer, RoleProducer, RoleProducer, RoleProducer, RoleProducer,
		RoleHabitatBuilder, RoleHabitatBuilder, RoleHabitatBuilder,
		RolePollinator, RolePollinator, RolePollinator,
		RoleSeedDisperser, RoleSeedDisperser, RoleSeedDisperser,
		RoleGrazer, RoleGrazer,
		RoleDetritivore, RoleDetritivore, RoleDetritivore,
		RoleDecomposer, RoleDecomposer, RoleDecomposer,
		RolePrey, RolePrey, RolePrey,
		RoleOmnivore, RoleOmnivore,
		RoleMesopredator, RolePredator, RoleApexPredator,
		RoleEcosystemEngineer, RoleNutrientTransport,
	},
}

var Entities = buildEntities()

func buildEntities() [NEntities]EntitySpec {
	var out [NEntities]EntitySpec
	var roleCount [NEcos][NRoles]int
	for e := 0; e < NEcos; e++ {
		for k := 0; k < EntitiesPerEco; k++ {
			id := e*EntitiesPerEco + k
			r := ecoRoleTemplates[e][k]
			roleCount[e][r]++
			seq := roleCount[e][r]
			baseBio := int64(50000)
			switch r {
			case RoleProducer, RoleHabitatBuilder:
				baseBio = 110000 + int64(seq*5000)
			case RoleDecomposer, RoleDetritivore, RoleGrazer, RoleFilterFeeder, RolePlanktivore:
				baseBio = 55000 + int64(seq*3000)
			case RolePrey:
				baseBio = 68000 + int64(seq*3500)
			case RolePredator, RoleApexPredator, RoleMesopredator:
				baseBio = 28000 + int64(seq*2000)
			default:
				baseBio = 42000 + int64(seq*2500)
			}
			aff := int64(9000 + ((id * 313) % 2001))
			out[id] = EntitySpec{
				ID:            id,
				Code:          fmt.Sprintf("ENT_%03d_%s", id, cohortName(e, k)),
				RoleID:        r,
				HomeEco:       e,
				InitBiomassFp: baseBio,
				AffinityFp:    aff,
				Jobdesk:       cohortJobdesk(e, k, r),
			}
		}
	}
	return out
}

type DisturbanceSpec struct {
	ID         int
	Code       string
	StartStep  int
	Duration   int
	SeverityFp int64
	TargetEco  int // -1 for archipelago-wide
}

var Disturbances = [8]DisturbanceSpec{
	{0, "D0_None", 0, 0, 0, -1},
	{1, "D1_MildPulse", 30, 8, 1800, -1},
	{2, "D2_StormSurge", 28, 12, 3500, EcoMangrove},
	{3, "D3_HeatBleach", 40, 18, 4200, EcoCoral},
	{4, "D4_TurbidRunoff", 25, 16, 3600, EcoSeagrass},
	{5, "D5_CoastalDrought", 35, 20, 3800, EcoForest},
	{6, "D6_DoubleShock", 22, 14, 4000, -1},
	{7, "D7_SevereCyclone", 45, 22, 5500, -1},
}

type EnvRegimeSpec struct {
	ID          int
	Code        string
	TempShiftFp int64
	SalShiftFp  int64
	NutrientMul int64
}

var EnvRegimes = [4]EnvRegimeSpec{
	{0, "V0_Baseline", 0, 0, 10000},
	{1, "V1_Warming", 2000, 500, 9500},
	{2, "V2_Eutrophic", 800, -1500, 14500},
	{3, "V3_Oligotrophic", 1200, 1000, 7200},
}

type StrategySpec struct {
	ID              int
	Code            string
	Name            string
	CostUnitsFp     int64
	HabitatCostFp   int64
	KeystoneCostFp  int64
	CorridorCostFp  int64
	HabitatBoostFp  int64
	KeystoneProtFp  int64
	CorridorBoostFp int64
}

// M1..M4 have equal auditable total budget = 120.0000 (1200000).
var Strategies = [5]StrategySpec{
	{0, "M0_Control", "ControlNoIntervention", 0, 0, 0, 0, 0, 0, 0},
	{1, "M1_Habitat", "HabitatRestoration", 1200000, 900000, 150000, 150000, 3200, 800, 600},
	{2, "M2_Keystone", "KeystoneRoleProtection", 1200000, 150000, 900000, 150000, 800, 3400, 600},
	{3, "M3_Corridor", "MigrationCorridorBoost", 1200000, 150000, 150000, 900000, 800, 800, 3600},
	{4, "M4_Balanced", "BalancedPortfolio", 1200000, 400000, 400000, 400000, 1900, 1900, 1900},
}

type ConnectivitySpec struct {
	ID        int
	Code      string
	MigRateFp int64
}

var Connectivities = [4]ConnectivitySpec{
	{0, "C0_Isolated", 0},
	{1, "C1_Low", 400},
	{2, "C2_Moderate", 1000},
	{3, "C3_High", 1800},
}

type HarvestSpec struct {
	ID     int
	Code   string
	RateFp int64
}

var Harvests = [3]HarvestSpec{
	{0, "H0_Zero", 0},
	{1, "H1_Light", 120},
	{2, "H2_Heavy", 320},
}

type InitRegimeSpec struct {
	ID      int
	Code    string
	ProdMul int64
	ConsMul int64
	PredMul int64
}

var InitRegimes = [8]InitRegimeSpec{
	{0, "I0_Balanced", 10000, 10000, 10000},
	{1, "I1_Depleted", 7000, 7500, 7500},
	{2, "I2_TopHeavy", 8500, 9000, 13500},
	{3, "I3_BottomHeavy", 13000, 11000, 7500},
	{4, "I4_GrazingPeak", 9000, 13500, 8500},
	{5, "I5_Pioneer", 11500, 6500, 6000},
	{6, "I6_Stressed", 7500, 8500, 11000},
	{7, "I7_Lush", 12500, 11500, 10500},
}

// 32 deterministic sentinels [di, vi, mi, ci, hi, ii]
var Sentinels10i = [32][6]int{
	{0, 0, 0, 2, 1, 0}, {1, 0, 0, 2, 1, 0}, {2, 0, 0, 2, 1, 0}, {3, 1, 0, 2, 1, 0},
	{4, 2, 0, 2, 1, 0}, {5, 3, 0, 2, 1, 0}, {6, 1, 0, 2, 2, 0}, {7, 1, 0, 2, 2, 0},
	{2, 1, 0, 1, 1, 1}, {3, 1, 0, 1, 1, 2}, {4, 2, 0, 3, 1, 3}, {5, 3, 0, 1, 1, 4},
	{7, 1, 0, 3, 2, 1}, {7, 2, 0, 0, 2, 6}, {6, 0, 0, 2, 0, 5}, {6, 3, 0, 3, 2, 2},
	{1, 1, 0, 2, 1, 7}, {2, 2, 0, 2, 2, 3}, {3, 2, 0, 1, 2, 4}, {4, 0, 0, 3, 1, 5},
	{5, 1, 0, 2, 2, 6}, {7, 0, 0, 1, 1, 7}, {0, 2, 0, 3, 0, 3}, {0, 3, 0, 0, 1, 1},
	{2, 3, 0, 2, 2, 6}, {3, 3, 0, 3, 1, 1}, {4, 3, 0, 1, 2, 2}, {5, 2, 0, 0, 2, 4},
	{6, 2, 0, 1, 1, 0}, {7, 3, 0, 2, 2, 6}, {1, 2, 0, 3, 2, 7}, {3, 0, 0, 3, 0, 0},
}
