package scenarios

const (
	NumDisruptions = 10
	NumHeatRegimes = 9
	NumClimRegimes = 5
	NumCapacities  = 4
	NumRules       = 6
	NumPolicies    = 9
	TotalScenarios = NumDisruptions * NumHeatRegimes * NumClimRegimes * NumCapacities * NumRules * NumPolicies // 97,200
	NumTicks       = 630
	CycleTicks     = 210
	WinterTicks    = 120
)

// ScenarioSpec defines one factorial grid point in the 97,200-scenario Ondol design.
type ScenarioSpec struct {
	ID         int
	Disruption uint8
	HeatRegime uint8
	ClimRegime uint8
	Capacity   uint8
	Rule       uint8
	Policy     uint8
	IsPlacebo  bool
	Replicate  uint8
	BaseSeed   uint64
}

var DisruptionNames = [NumDisruptions]string{
	"D0_Nominal", "D1_ColdSnap", "D2_BoilerOutage", "D3_PipeLeakCluster", "D4_InsulationShortage",
	"D5_PowerTariffSpike", "D6_HeatPumpIcing", "D7_MildWinterDrop", "D8_CrewStrike", "D9_CompoundColdOutage",
}

var HeatNames = [NumHeatRegimes]string{
	"HEAT_0_LowSteady", "HEAT_1_MedSteady", "HEAT_2_MorningEveningPeak",
	"HEAT_3_WinterPeak", "HEAT_4_ShortColdBurst", "HEAT_5_RightTailSpike",
	"HEAT_6_WeekendPattern", "HEAT_7_SeasonalShift", "HEAT_8_OldClusterCorrelated",
}

var ClimNames = [NumClimRegimes]string{
	"CLIM_0_MildStable", "CLIM_1_ModerateCold", "CLIM_2_PeriodicSeasonal",
	"CLIM_3_LongTailFreeze", "CLIM_4_NorthCorrelatedFreeze",
}

var CapNames = [NumCapacities]string{
	"CAP_0_Constrained", "CAP_1_Baseline", "CAP_2_Expanded", "CAP_3_Abundant",
}

var RuleNames = [NumRules]string{
	"RULE_0_FirstCome", "RULE_1_ColdestBlockFirst", "RULE_2_WorstInsulationFirst",
	"RULE_3_FairDistrictShare", "RULE_4_OldBlockPriority", "RULE_5_AdaptiveThermal",
}

var PolicyNames = [NumPolicies]string{
	"POL_0_Control", "POL_1_PeakTariff", "POL_2_OldBlockSchedule",
	"POL_3_ThermalBuffers", "POL_4_HeatPumpPeakExpand", "POL_5_PrebookRetrofit",
	"POL_6_WorstOldPriority", "POL_7_HeatingSubsidy", "POL_8_PackagePOL2POL3",
}

// DecodeScenario maps a linear scenario index [0, 97200) to its factorial coordinates.
// Notice BaseSeed depends on the non-policy cell so all 9 policies share Common Random Numbers (CRN).
func DecodeScenario(id int) ScenarioSpec {
	rem := id
	pol := uint8(rem % NumPolicies)
	rem /= NumPolicies
	rule := uint8(rem % NumRules)
	rem /= NumRules
	capLvl := uint8(rem % NumCapacities)
	rem /= NumCapacities
	clim := uint8(rem % NumClimRegimes)
	rem /= NumClimRegimes
	heat := uint8(rem % NumHeatRegimes)
	rem /= NumHeatRegimes
	disr := uint8(rem % NumDisruptions)

	cellID := uint64(id / NumPolicies)
	baseTag := uint64(0x21a09720)
	seed := baseTag*6364136223846793005 + cellID*1442695040888963407 + 1

	return ScenarioSpec{
		ID:         id,
		Disruption: disr,
		HeatRegime: heat,
		ClimRegime: clim,
		Capacity:   capLvl,
		Rule:       rule,
		Policy:     pol,
		IsPlacebo:  false,
		Replicate:  0,
		BaseSeed:   seed,
	}
}

// SmallGrid returns a compact 180-scenario grid covering all disruptions, rules, and 9 policies.
func SmallGrid() []ScenarioSpec {
	out := make([]ScenarioSpec, 0, 180)
	idx := 0
	for d := 0; d < NumDisruptions; d++ {
		for c := 0; c < 2; c++ {
			heat := uint8((d*3 + c*2) % NumHeatRegimes)
			clim := uint8((d + c*2) % NumClimRegimes)
			capLvl := uint8((c + d) % NumCapacities)
			rule := uint8((d + c) % NumRules)
			cellSeed := uint64(0x21a05001) + uint64(d*10+c)*0x9e3779b97f4a7c15
			for p := 0; p < NumPolicies; p++ {
				out = append(out, ScenarioSpec{
					ID:         idx,
					Disruption: uint8(d),
					HeatRegime: heat,
					ClimRegime: clim,
					Capacity:   capLvl,
					Rule:       rule,
					Policy:     uint8(p),
					BaseSeed:   cellSeed,
				})
				idx++
			}
		}
	}
	return out
}

// SentinelCells returns 40 diverse non-policy cells × 9 policies = 360 scenarios for CRN & trace analysis.
func SentinelCells() []ScenarioSpec {
	out := make([]ScenarioSpec, 0, 40*NumPolicies)
	for cell := 0; cell < 40; cell++ {
		d := uint8(cell % NumDisruptions)
		h := uint8((cell*3 + 1) % NumHeatRegimes)
		cl := uint8((cell*2 + 1) % NumClimRegimes)
		cp := uint8((cell / 10) % NumCapacities)
		rl := uint8(cell % NumRules)
		baseID := (((int(d)*NumHeatRegimes+int(h))*NumClimRegimes+int(cl))*NumCapacities+int(cp))*NumRules + int(rl)
		for p := 0; p < NumPolicies; p++ {
			sc := DecodeScenario(baseID*NumPolicies + p)
			sc.Replicate = uint8(cell)
			out = append(out, sc)
		}
	}
	return out
}
