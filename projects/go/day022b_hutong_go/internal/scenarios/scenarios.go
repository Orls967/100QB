package scenarios

import "fmt"

const (
	NumIgnitions   = 9
	NumWinds       = 5
	NumCapacities  = 4
	NumRules       = 6
	NumDisruptions = 10
	NumPolicies    = 9
	TotalScenarios = NumIgnitions * NumWinds * NumCapacities * NumRules * NumDisruptions * NumPolicies // 97200

	SmallScenarioCount    = 180
	SentinelScenarioCount = 360
	SentinelTicks         = 64
	TotalSentinelRecords  = SentinelScenarioCount * SentinelTicks // 23040
)

var IgnitionLabels = [NumIgnitions]string{
	"IGN_0_LowSteady",
	"IGN_1_MedSteady",
	"IGN_2_CookingPeak",
	"IGN_3_DrySeason",
	"IGN_4_NightMarket",
	"IGN_5_RightTail",
	"IGN_6_WeeklyCycle",
	"IGN_7_TrendShift",
	"IGN_8_ElectricalCluster",
}

var WindLabels = [NumWinds]string{
	"WND_0_Calm",
	"WND_1_Moderate",
	"WND_2_SeasonalGust",
	"WND_3_HeavyEmberJump",
	"WND_4_CorridorCorrelated",
}

var CapacityLabels = [NumCapacities]string{
	"CAP_0_SparseBrick",
	"CAP_1_MixedMedium",
	"CAP_2_DenseTimber",
	"CAP_3_HyperDenseNarrow",
}

var RuleLabels = [NumRules]string{
	"RULE_0_Nearest",
	"RULE_1_HighestDensity",
	"RULE_2_HighestOccupancy",
	"RULE_3_HydrantProximity",
	"RULE_4_EvacHybrid",
	"RULE_5_ClusterRotation",
}

var DisruptionLabels = [NumDisruptions]string{
	"D0_Baseline",
	"D1_MarketBlockedLanes",
	"D2_HydrantPressureDrop",
	"D3_MonsoonAlleyFlood",
	"D4_BlackoutAlarmLoss",
	"D5_SustainedGale",
	"D6_SplitBrigadeLoad",
	"D7_FestivalCrowdJam",
	"D8_TankLeakSpike",
	"D9_CompoundShock",
}

var PolicyLabels = [NumPolicies]string{
	"POL_0_Baseline",
	"POL_1_LaneAccessClearance",
	"POL_2_CommunalPressureTanks",
	"POL_3_TargetedFirebreakDemolition",
	"POL_4_NightWatchEarlyAlarm",
	"POL_5_ElectricalFuelInspection",
	"POL_6_EvacuationFirstCorridor",
	"POL_7_RoofSparkRetrofit",
	"POL_8_IntegratedAlleyPackage",
}

// ScenarioParams holds decoded 6-axis configuration for one scenario ID.
type ScenarioParams struct {
	ID            int
	Code          string
	IgnitionID    int
	WindID        int
	CapacityID    int
	RuleID        int
	DisruptionID  int
	PolicyID      int
	DensityIndex  float64 // normalized [0.15, 1.0]
	IgnitionRate  float64
	WindStrength  float64
	EmberJumpProb float64
	BlockageMean  float64
	WaterStress   float64
}

// Decode maps id in [0, 97200) to its 6-axis ScenarioParams.
// Ordering places Policy as the innermost axis (id % 9) so CRN blocks share base regimes.
func Decode(id int) ScenarioParams {
	p := id % NumPolicies
	rem := id / NumPolicies
	d := rem % NumDisruptions
	rem /= NumDisruptions
	r := rem % NumRules
	rem /= NumRules
	c := rem % NumCapacities
	rem /= NumCapacities
	w := rem % NumWinds
	ign := rem / NumWinds

	dens := 0.22 + 0.24*float64(c) + 0.008*float64(ign)
	if dens > 1.0 {
		dens = 1.0
	}
	ignRate := 0.8 + 0.22*float64(ign)
	if ign == 3 || ign == 4 || ign == 8 {
		ignRate += 0.35
	}
	windStr := 0.35 + 0.28*float64(w)
	ember := 0.02 + 0.03*float64(w)
	if w == 3 {
		ember = 0.19
	}
	block := 0.10 + 0.035*float64(d)
	if d == 1 || d == 7 || d == 9 {
		block += 0.14
	}
	waterStress := 1.0
	if d == 2 || d == 8 || d == 9 {
		waterStress = 0.68
	}

	return ScenarioParams{
		ID:            id,
		Code:          fmt.Sprintf("SC_%05d", id),
		IgnitionID:    ign,
		WindID:        w,
		CapacityID:    c,
		RuleID:        r,
		DisruptionID:  d,
		PolicyID:      p,
		DensityIndex:  dens,
		IgnitionRate:  ignRate,
		WindStrength:  windStr,
		EmberJumpProb: ember,
		BlockageMean:  block,
		WaterStress:   waterStress,
	}
}

// SmallScenarioIDs returns 180 stratified scenario IDs covering all 9 policies and 4 capacities.
func SmallScenarioIDs() []int {
	ids := make([]int, 0, SmallScenarioCount)
	// 5 base configurations x 4 capacities x 9 policies = 180
	for b := 0; b < 5; b++ {
		ign := (b * 2) % NumIgnitions
		w := b % NumWinds
		r := b % NumRules
		d := (b * 2) % NumDisruptions
		for c := 0; c < NumCapacities; c++ {
			for p := 0; p < NumPolicies; p++ {
				id := (((((ign*NumWinds+w)*NumCapacities+c)*NumRules+r)*NumDisruptions + d) * NumPolicies) + p
				ids = append(ids, id)
			}
		}
	}
	return ids
}

// SentinelScenarioIDs returns 360 deterministic scenario IDs for 23,040 tick-level trace records.
func SentinelScenarioIDs() []int {
	ids := make([]int, 0, SentinelScenarioCount)
	stride := TotalScenarios / SentinelScenarioCount // 270
	for i := 0; i < SentinelScenarioCount; i++ {
		ids = append(ids, i*stride)
	}
	return ids
}
