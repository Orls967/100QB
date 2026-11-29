package config

const (
	NumEntities      = 336
	NumRoles         = 104
	NumRoleFamilies  = 13
	RolesPerFamily   = 8
	NumEcosystems    = 9
	NumSteps         = 192
	DirectedPairs    = NumEntities * (NumEntities - 1) // 112,560
	NumChallenges    = 8
	NumNoiseRegimes  = 5
	NumFundingDists  = 4
	NumReviewerLoads = 4
	NumDataPolicies  = 4
	NumReplBudgets   = 3
	NumCoordIncent   = 4
	NumScenarios     = 30720 // 8*5*4*4*4*3*4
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
	BaseNoiseFp   int64
	BaseCapFp     int64
}

type ChallengeSpec struct {
	ID            int
	Code          string
	Name          string
	TrueSignalFp  int64
	ComplexityFp  int64
	BiasRiskFp    int64
	ZeroNoiseCtrl bool
}

var Ecosystems = [NumEcosystems]EcosystemSpec{
	{0, "E0_CLIMATE_SYSTEMS", "Climate Systems", 38, "calib_error", "Calibrate predictions against synthetic ground truth", 3500, 9200},
	{1, "E1_OCEAN_CRYOSPHERE", "Ocean & Cryosphere", 38, "obs_coverage", "Maximize observation coverage and synthetic field reconstruction", 4200, 8800},
	{2, "E2_BIODIVERSITY_METHODS", "Biodiversity Methods", 38, "detect_recall", "Maximize detection recall and observation replication", 3900, 9000},
	{3, "E3_AGRICULTURE_TRIALS", "Agriculture Trials", 37, "trial_repro_rate", "Maximize reproducibility of synthetic experimental trials", 4500, 8600},
	{4, "E4_PUBLIC_HEALTH_MODELS", "Public Health Models", 37, "param_est_error", "Minimize parameter estimation error on synthetic data (non-clinical)", 3800, 9400},
	{5, "E5_ENERGY_SYSTEMS", "Energy Systems", 37, "model_repro_rate", "Maximize model reproducibility and minimize synthetic estimation error", 3200, 9600},
	{6, "E6_MATERIALS_SCIENCE", "Materials Science", 37, "prop_repl_rate", "Maximize replication rate of model-predicted material properties", 4100, 8900},
	{7, "E7_AI_COMPUTING", "AI & Computing", 37, "leakage_detect_rate", "Maximize benchmark leakage detection and result reproduction", 3600, 9500},
	{8, "E8_DISASTER_RESILIENCE", "Disaster Resilience", 37, "consensus_step", "Minimize time to verified consensus and calibrate synthetic models", 4400, 9100},
}

var Challenges = [NumChallenges]ChallengeSpec{
	{0, "CH0_ZERO_NOISE_CTRL", "Synthetic Zero-Noise Control", 8500, 2000, 0, true},
	{1, "CH1_SPARSE_OBS", "Sparse Observational Coverage", 7200, 5800, 3200, false},
	{2, "CH2_CONFOUNDED_CAUSAL", "Confounded Causal Identification", 6800, 7400, 4800, false},
	{3, "CH3_BENCH_LEAKAGE", "Benchmark Leakage & Overfit", 7600, 6200, 5600, false},
	{4, "CH4_NONSTATIONARY_DRIFT", "Non-Stationary Instrument Drift", 6400, 7900, 4200, false},
	{5, "CH5_HIGH_DIM_INFERENCE", "High-Dimensional Parameter Inference", 7000, 8300, 3900, false},
	{6, "CH6_REPLICATION_CRISIS", "Low-Power Publication Bias", 6200, 7100, 6400, false},
	{7, "CH7_CROSS_DOMAIN_SYNTH", "Cross-Discipline Synthesis Shock", 7400, 8800, 5100, false},
}

var NoiseRegimeNames = [NumNoiseRegimes]string{
	"N0_IDEAL", "N1_LOW", "N2_MODERATE", "N3_HIGH", "N4_SEVERE",
}

var FundingDistNames = [NumFundingDists]string{
	"FD0_CONCENTRATED", "FD1_COMPETITIVE", "FD2_BALANCED", "FD3_EQUITY_FLOOR",
}

var ReviewerLoadNames = [NumReviewerLoads]string{
	"RL0_LIGHT", "RL1_NOMINAL", "RL2_HEAVY", "RL3_OVERLOADED",
}

var DataPolicyNames = [NumDataPolicies]string{
	"DP0_CLOSED", "DP1_EMBARGOED", "DP2_FAIR_OPEN", "DP3_LIVE_STREAM",
}

var ReplBudgetNames = [NumReplBudgets]string{
	"RB0_MINIMAL", "RB1_STANDARD", "RB2_SURGE",
}

var CoordIncentNames = [NumCoordIncent]string{
	"CI0_NONE", "CI1_BILATERAL", "CI2_CONSORTIUM", "CI3_FEDERATED_BONUS",
}
