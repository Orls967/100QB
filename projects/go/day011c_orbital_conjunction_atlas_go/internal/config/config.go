package config

const (
	NumEntities      = 432
	NumRoles         = 136
	NumRoleFamilies  = 17
	RolesPerFamily   = 8
	NumEcosystems    = 12
	EntitiesPerEco   = 36 // 12 * 36 = 432
	NumSteps         = 256
	DirectedPairs    = NumEntities * (NumEntities - 1) // 186,192
	NumEncProfiles   = 8
	NumWeatherReg    = 5
	NumUncertLevels  = 4
	NumFuelBudgets   = 4
	NumCoordPolicies = 4
	NumTrafficMixes  = 16
	NumScenarios     = 40960 // 8*5*4*4*4*16
	NumSentinels     = 32
	CrnReps          = 64
	FpScale          = 10000
)

type EcosystemSpec struct {
	ID            int
	Code          string
	Name          string
	EntityCount   int
	PrimaryMetric string
	Goal          string
	NomAltKm      int64
	NomIncDegFp   int64
	NomEccFp      int64
	BaseDensityFp int64
}

type EncProfileSpec struct {
	ID          int
	Code        string
	Name        string
	BaseRiskFp  int64
	RelVelScale int64
	ZeroControl bool
}

var Ecosystems = [NumEcosystems]EcosystemSpec{
	{0, "E0_VLEO_DRAG", "VLEO Drag-Sensitive", 36, "decay_penalty", "Minimize altitude decay penalty under drag", 320, 530000, 12, 9200},
	{1, "E1_LEO_EQUATORIAL", "LEO Equatorial", 36, "eq_encounter_load", "Minimize low-inclination encounter load", 550, 80000, 15, 7800},
	{2, "E2_LEO_POLAR", "LEO Polar", 36, "polar_cross_risk", "Minimize high-latitude crossing risk", 720, 890000, 18, 9600},
	{3, "E3_LEO_SSO", "LEO Sun-Synchronous", 36, "sso_maneuver_rate", "Balance local density and maneuver demand", 680, 980000, 14, 10400},
	{4, "E4_LEO_MID_INC", "LEO Mid-Inclination", 36, "plane_cross_freq", "Minimize inter-plane crossing frequency", 840, 550000, 20, 8800},
	{5, "E5_LEO_TRANSFER", "LEO Transfer Corridor", 36, "transfer_risk", "Minimize injection and transfer phase risk", 480, 420000, 350, 9900},
	{6, "E6_MEO_LOWER", "MEO Lower Band", 36, "meo_coord_cost", "Minimize encounter coordination cost", 8000, 520000, 40, 5400},
	{7, "E7_MEO_NAV", "MEO Upper/Navigation Band", 36, "nav_service_avail", "Maximize navigation service reliability vs CAM", 20200, 550000, 25, 4800},
	{8, "E8_GEO_OPS", "GEO Operational Arc", 36, "geo_slot_conflict", "Minimize longitudinal drift and slot conflict", 35786, 2000, 5, 6200},
	{9, "E9_GEO_GRAVEYARD", "GEO Disposal/Graveyard", 36, "disposal_compliance", "Maximize disposal compliance and low interaction", 36100, 15000, 10, 5100},
	{10, "E10_HEO_ECCENTRIC", "HEO/Eccentric Traffic", 36, "heo_repeat_enc", "Minimize repeated eccentric-orbit encounters", 18000, 634000, 6800, 7600},
	{11, "E11_SERVICING_CORR", "Servicing Corridor", 36, "servicing_fuel_eff", "Maximize servicing coordination and fuel efficiency", 620, 516000, 30, 8400},
}

var EncProfiles = [NumEncProfiles]EncProfileSpec{
	{0, "EP0_ZERO_MANEUVER_CTRL", "Zero-Threat Baseline Control", 0, 1000, true},
	{1, "EP1_COPLANAR_GRADUAL", "Coplanar Gradual Catch-Up", 5200, 4200, false},
	{2, "EP2_POLAR_CROSSING", "High-Latitude Polar Crossing", 7800, 9400, false},
	{3, "EP3_HEAD_ON_OPPOSITE", "Opposite-Direction Head-On", 9600, 13800, false},
	{4, "EP4_SHELL_TRANSIT", "Multi-Shell Transfer Transit", 8400, 8600, false},
	{5, "EP5_DEBRIS_SQUALL", "Fragmentation Cluster Squall", 9200, 11200, false},
	{6, "EP6_GEO_DRIFT_CONFLICT", "GEO Arc Drift Conflict", 6800, 3400, false},
	{7, "EP7_SERVICING_PROXIMITY", "Servicing Proximity Approach", 7400, 4800, false},
}

var WeatherNames = [NumWeatherReg]string{
	"W0_QUIET", "W1_MODERATE", "W2_ACTIVE", "W3_STORM", "W4_SEVERE_DRAG",
}

var UncertNames = [NumUncertLevels]string{
	"U0_TIGHT", "U1_NOMINAL", "U2_ELEVATED", "U3_DEGRADED",
}

var FuelBudgetNames = [NumFuelBudgets]string{
	"FB0_CONSTRAINED", "FB1_STANDARD", "FB2_ELEVATED", "FB3_SURGE",
}

var CoordPolicyNames = [NumCoordPolicies]string{
	"CP0_UNCOORDINATED", "CP1_BILATERAL_CDM", "CP2_PRIORITY_TIERED", "CP3_FEDERATED_OPT",
}
