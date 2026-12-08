package scenarios

// Dimensions of the 11e15 factorial scenario grid (97,200 scenarios).
const (
	NumDisruptions = 10
	NumDemands     = 9
	NumSupplies    = 5
	NumCapacities  = 4
	NumRules       = 6
	NumPolicies    = 9
	TotalScenarios = NumDisruptions * NumDemands * NumSupplies * NumCapacities * NumRules * NumPolicies
)

// Disruption represents D0..D9 shock profiles.
type Disruption uint8

const (
	D0Nominal Disruption = iota
	D1HarvestSeason
	D2MentorShortage
	D3EmployerClosure
	D4CertifierBacklog
	D5StipendCut
	D6FloodClosure
	D7CohortGraduation
	D8SkillMismatch
	D9CompoundHarvestShortage
)

// DisruptionNames maps Disruption enum to canonical SPEC names.
var DisruptionNames = [NumDisruptions]string{
	"D0_Nominal",
	"D1_HarvestSeason",
	"D2_MentorShortage",
	"D3_EmployerClosure",
	"D4_CertifierBacklog",
	"D5_StipendCut",
	"D6_FloodClosure",
	"D7_CohortGraduation",
	"D8_SkillMismatch",
	"D9_CompoundHarvestShortage",
}

// DemandRegime represents DEM_0..DEM_8 apprentice registration regimes.
type DemandRegime uint8

const (
	DemLowStable DemandRegime = iota
	DemModerateStable
	DemAcademicPeak
	DemHarvestPeak
	DemGradPulse
	DemRightTailSpike
	DemSemesterWave
	DemSeasonalShift
	DemClusterCorrelated
)

// DemandNames maps DemandRegime enum to canonical names.
var DemandNames = [NumDemands]string{
	"DEM_0_LowStable",
	"DEM_1_ModerateStable",
	"DEM_2_AcademicPeak",
	"DEM_3_HarvestPeak",
	"DEM_4_GradPulse",
	"DEM_5_RightTailSpike",
	"DEM_6_SemesterWave",
	"DEM_7_SeasonalShift",
	"DEM_8_ClusterCorrelated",
}

// SupplyRegime represents SKL_0..SKL_4 seat & mentor supply regimes.
type SupplyRegime uint8

const (
	SklLooseStable SupplyRegime = iota
	SklTightStable
	SklSeasonalSupply
	SklHeavyTailDisruption
	SklCorrelatedEmployerShock
)

// SupplyNames maps SupplyRegime enum to canonical names.
var SupplyNames = [NumSupplies]string{
	"SKL_0_LooseStable",
	"SKL_1_TightStable",
	"SKL_2_SeasonalSupply",
	"SKL_3_HeavyTailDisruption",
	"SKL_4_CorrelatedEmployerShock",
}

// CapacityLevel represents CAP_0..CAP_3 synthetic capacity classes.
type CapacityLevel uint8

const (
	CapLow CapacityLevel = iota
	CapBaseline
	CapExpanded
	CapPeak
)

// CapacityMultipliers maps CAP_0..CAP_3 to synthetic seat/mentor/budget multipliers.
var CapacityMultipliers = [NumCapacities]float64{0.75, 1.00, 1.28, 1.56}

// CapacityNames maps CapacityLevel enum to canonical names.
var CapacityNames = [NumCapacities]string{
	"CAP_0_Low",
	"CAP_1_Baseline",
	"CAP_2_Expanded",
	"CAP_3_Peak",
}

// PlacementRule represents RULE_0..RULE_5 seat assignment rules.
type PlacementRule uint8

const (
	RuleFirstCome PlacementRule = iota
	RuleBestSkillFit
	RuleMentorAware
	RuleFairShare
	RuleSchoolReferralPriority
	RuleAdaptiveStipend
)

// RuleNames maps PlacementRule enum to canonical names.
var RuleNames = [NumRules]string{
	"RULE_0_FirstCome",
	"RULE_1_BestSkillFit",
	"RULE_2_MentorAware",
	"RULE_3_FairShare",
	"RULE_4_SchoolReferralPriority",
	"RULE_5_AdaptiveStipend",
}

// Policy represents POL_0..POL_8 policy levers.
type Policy uint8

const (
	POL0Control Policy = iota
	POL1DynamicStipend
	POL2MentorRotation
	POL3ReserveMentors
	POL4FarmExpansion
	POL5PreMatchReservation
	POL6SchoolReferralTrack
	POL7TransportHousingSubsidy
	POL8BundlePol2Pol3
)

// PolicyNames maps Policy enum to canonical names.
var PolicyNames = [NumPolicies]string{
	"POL_0_Control",
	"POL_1_DynamicStipend",
	"POL_2_MentorRotation",
	"POL_3_ReserveMentors",
	"POL_4_FarmExpansion",
	"POL_5_PreMatchReservation",
	"POL_6_SchoolReferralTrack",
	"POL_7_TransportHousingSubsidy",
	"POL_8_BundlePol2Pol3",
}

// ScenarioSpec defines one factorial scenario cell.
type ScenarioSpec struct {
	ID         int
	Disruption Disruption
	Demand     DemandRegime
	Supply     SupplyRegime
	Capacity   CapacityLevel
	Rule       PlacementRule
	Policy     Policy
	Seed       uint64
	CRNSeed    uint64
}

// DecodeScenario maps a linear scenario index [0, 97199] to its factorial coordinates.
// Policies share the same CRNSeed across identical (Disruption, Demand, Supply, Capacity, Rule).
func DecodeScenario(id int) ScenarioSpec {
	rem := id
	pol := Policy(rem % NumPolicies)
	rem /= NumPolicies
	rule := PlacementRule(rem % NumRules)
	rem /= NumRules
	capLvl := CapacityLevel(rem % NumCapacities)
	rem /= NumCapacities
	sup := SupplyRegime(rem % NumSupplies)
	rem /= NumSupplies
	dem := DemandRegime(rem % NumDemands)
	rem /= NumDemands
	dis := Disruption(rem % NumDisruptions)

	crnCell := id / NumPolicies
	crnSeed := uint64(crnCell+1)*0x9e3779b97f4a7c15 ^ 0x20a0b077e9a00001
	seed := crnSeed ^ uint64(pol)*0xbf58476d1ce4e5b9

	return ScenarioSpec{
		ID:         id,
		Disruption: dis,
		Demand:     dem,
		Supply:     sup,
		Capacity:   capLvl,
		Rule:       rule,
		Policy:     pol,
		Seed:       seed,
		CRNSeed:    crnSeed,
	}
}

// SmallGrid returns a representative subset (90 scenarios) covering all disruptions,
// demand/supply regimes, capacities, rules, and all 9 policies for fast verification.
func SmallGrid() []ScenarioSpec {
	out := make([]ScenarioSpec, 0, 90)
	for cell := 0; cell < 10; cell++ {
		dis := Disruption(cell % NumDisruptions)
		dem := DemandRegime(cell % NumDemands)
		sup := SupplyRegime(cell % NumSupplies)
		capLvl := CapacityLevel(cell % NumCapacities)
		rule := PlacementRule(cell % NumRules)
		baseID := ((((int(dis)*NumDemands+int(dem))*NumSupplies+int(sup))*NumCapacities+int(capLvl))*NumRules + int(rule)) * NumPolicies
		for p := 0; p < NumPolicies; p++ {
			out = append(out, DecodeScenario(baseID+p))
		}
	}
	return out
}

// SentinelCells returns 40 CRN cells (40 * 9 = 360 scenarios) used for statistical
// hypothesis testing, confidence intervals, and placebo negative control.
func SentinelCells() []ScenarioSpec {
	out := make([]ScenarioSpec, 0, 40*NumPolicies)
	for d := 0; d < NumDisruptions; d++ {
		for rep := 0; rep < 4; rep++ {
			dem := DemandRegime((d + rep*2) % NumDemands)
			sup := SupplyRegime((d + rep) % NumSupplies)
			capLvl := CapacityLevel(rep % NumCapacities)
			rule := PlacementRule((d + rep) % NumRules)
			baseID := (((d*NumDemands+int(dem))*NumSupplies+int(sup))*NumCapacities+int(capLvl))*NumRules + int(rule)
			baseID *= NumPolicies
			for p := 0; p < NumPolicies; p++ {
				out = append(out, DecodeScenario(baseID+p))
			}
		}
	}
	return out
}
