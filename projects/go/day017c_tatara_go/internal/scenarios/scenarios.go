// Package scenarios defines the 97,200-scenario factorial grid, 10 disturbances,
// 9 tailings regimes, 5 seepage regimes, 4 capacity levels, 6 operation rules,
// and 9 policy levers for Tatara (S15).
package scenarios

const (
	NumDisturbances = 10
	NumTailings     = 9
	NumSeepage      = 5
	NumCapacities   = 4
	NumRules        = 6
	NumPolicies     = 9
	TotalScenarios  = NumDisturbances * NumTailings * NumSeepage * NumCapacities * NumRules * NumPolicies
	TicksPerCycle   = 210
	NumCycles       = 3
	TotalTicks      = TicksPerCycle * NumCycles
)

type PolicyLevers struct {
	ID                         int
	Code                       string
	PriorityClosureAccel       float64 // POL_1: accelerates priority closure, uses early crew/funds
	SeepageCollectionBoost     float64 // POL_2: boosts collection, can overflow if treatment limited
	TreatmentRedundancyBoost   float64 // POL_3: boosts treatment capacity, adds op cost/assurance need
	CapBeforeRevegOrder        bool    // POL_4: lowers seepage, delays revegetation stage
	UpfrontAssuranceBoost      float64 // POL_5: boosts contributions, locks early work credit
	EarlyWorkCreditPenalty     float64
	FrequentVerificationDelay  float64 // POL_6: reduces premature bond release, adds wait tick
	ScheduledReclaimRemoval    float64 // POL_7: removes reclaimable tailings, uses haul cap
	SharedBudgetCap            float64 // POL_8: shared budget cap for POL_2 + POL_5
}

func LeversForPolicy(polID int) PolicyLevers {
	switch polID {
	case 0:
		return PolicyLevers{ID: 0, Code: "POL_0_Control", SharedBudgetCap: 1.0}
	case 1:
		return PolicyLevers{ID: 1, Code: "POL_1_PriorityClosure", PriorityClosureAccel: 0.42, SharedBudgetCap: 1.0}
	case 2:
		return PolicyLevers{ID: 2, Code: "POL_2_SeepageCollection", SeepageCollectionBoost: 0.48, SharedBudgetCap: 1.0}
	case 3:
		return PolicyLevers{ID: 3, Code: "POL_3_TreatmentRedundancy", TreatmentRedundancyBoost: 0.45, SharedBudgetCap: 1.0}
	case 4:
		return PolicyLevers{ID: 4, Code: "POL_4_CapBeforeReveg", CapBeforeRevegOrder: true, SharedBudgetCap: 1.0}
	case 5:
		return PolicyLevers{ID: 5, Code: "POL_5_UpfrontAssurance", UpfrontAssuranceBoost: 0.52, EarlyWorkCreditPenalty: 0.22, SharedBudgetCap: 1.0}
	case 6:
		return PolicyLevers{ID: 6, Code: "POL_6_FrequentVerify", FrequentVerificationDelay: 0.44, SharedBudgetCap: 1.0}
	case 7:
		return PolicyLevers{ID: 7, Code: "POL_7_ScheduledReclaim", ScheduledReclaimRemoval: 0.38, SharedBudgetCap: 1.0}
	default:
		return PolicyLevers{
			ID:                       8,
			Code:                     "POL_8_CollectPlusAssurePkg",
			SeepageCollectionBoost:   0.36,
			UpfrontAssuranceBoost:    0.38,
			EarlyWorkCreditPenalty:   0.25,
			SharedBudgetCap:          0.72,
		}
	}
}

func CapacityFactor(capIdx int) float64 {
	switch capIdx {
	case 0:
		return 0.55
	case 1:
		return 0.80
	case 2:
		return 1.05
	default:
		return 1.40
	}
}

// RuleWeights returns (containMult, seepMult, treatMult, closureMult, assureMult).
func RuleWeights(ruleIdx, cycle int) (float64, float64, float64, float64, float64) {
	switch ruleIdx {
	case 0: // ContainmentFirst
		return 1.24, 0.96, 0.95, 0.98, 0.96
	case 1: // SeepageFirst
		return 0.98, 1.25, 1.04, 0.96, 0.98
	case 2: // TreatmentFirst
		return 0.96, 1.04, 1.26, 0.98, 0.96
	case 3: // ClosureMilestoneFirst
		return 1.02, 0.96, 0.98, 1.24, 1.04
	case 4: // AssuranceFirst
		return 0.95, 0.96, 0.98, 1.04, 1.26
	default: // AdaptiveRiskQueue
		switch cycle % 3 {
		case 0:
			return 1.15, 1.08, 1.02, 0.98, 1.00
		case 1:
			return 1.00, 1.12, 1.16, 1.06, 1.02
		default:
			return 0.98, 1.02, 1.06, 1.18, 1.14
		}
	}
}

type ScenarioSpec struct {
	ID             uint32
	DisturbanceIdx int
	TailingsIdx    int
	SeepageIdx     int
	CapacityIdx    int
	CapacityFactor float64
	RuleIdx        int
	PolicyID       int
	CRNSeed        uint64
}

func DecodeScenario(id uint32) ScenarioSpec {
	rem := int(id)
	pol := rem % NumPolicies
	rem /= NumPolicies
	rule := rem % NumRules
	rem /= NumRules
	capIdx := rem % NumCapacities
	rem /= NumCapacities
	seep := rem % NumSeepage
	rem /= NumSeepage
	tail := rem % NumTailings
	rem /= NumTailings
	dist := rem % NumDisturbances

	baseCombo := uint64(id) / uint64(NumPolicies)
	seed := uint64(0x5441_5441_5241_0001) ^ (baseCombo * 0x9e3779b97f4a7c15)

	return ScenarioSpec{
		ID:             id,
		DisturbanceIdx: dist,
		TailingsIdx:    tail,
		SeepageIdx:     seep,
		CapacityIdx:    capIdx,
		CapacityFactor: CapacityFactor(capIdx),
		RuleIdx:        rule,
		PolicyID:       pol,
		CRNSeed:        seed,
	}
}
