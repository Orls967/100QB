package scenarios

import (
	"fmt"

	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/demand"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/docks"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rebalance"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rng"
)

const TotalScenarios = demand.NumDisruptions *
	demand.NumFlowRegimes *
	demand.NumWeatherRegimes *
	docks.NumCapacityLevels *
	rebalance.NumRules *
	demand.NumPolicies // 10 * 9 * 5 * 4 * 6 * 9 = 97,200

// ScenarioSpec defines one point in the 97,200-scenario factorial grid.
type ScenarioSpec struct {
	ID         int
	Code       string
	BaseCellID int
	CRNSeed    uint64
	Disruption demand.DisruptionProfile
	Flow       demand.FlowRegime
	Weather    demand.WeatherRegime
	CapLevel   docks.CapacityLevel
	Rule       rebalance.OperationRule
	Policy     demand.PolicyID
}

// DecodeScenario maps an index in [0, 97199] to its ScenarioSpec with CRN seed.
func DecodeScenario(id int) ScenarioSpec {
	rem := id
	pol := demand.PolicyID(rem % demand.NumPolicies)
	rem /= demand.NumPolicies
	rule := rebalance.OperationRule(rem % rebalance.NumRules)
	rem /= rebalance.NumRules
	capLvl := docks.CapacityLevel(rem % docks.NumCapacityLevels)
	rem /= docks.NumCapacityLevels
	weather := demand.WeatherRegime(rem % demand.NumWeatherRegimes)
	rem /= demand.NumWeatherRegimes
	flow := demand.FlowRegime(rem % demand.NumFlowRegimes)
	rem /= demand.NumFlowRegimes
	disr := demand.DisruptionProfile(rem % demand.NumDisruptions)

	baseCell := id / demand.NumPolicies
	seed := rng.SplitMix64Hash(uint64(baseCell+1) ^ 0x9e3779b97f4a7c15)

	return ScenarioSpec{
		ID:         id,
		Code:       fmt.Sprintf("sc_%05d", id),
		BaseCellID: baseCell,
		CRNSeed:    seed,
		Disruption: disr,
		Flow:       flow,
		Weather:    weather,
		CapLevel:   capLvl,
		Rule:       rule,
		Policy:     pol,
	}
}

// SmallGrid returns a representative 108-scenario subset for `make small` and `-race` testing.
func SmallGrid() []ScenarioSpec {
	disrs := []demand.DisruptionProfile{demand.D0Nominal, demand.D1EventCrowdCluster, demand.D5HillImbalance}
	flows := []demand.FlowRegime{demand.FlowBalancedLow, demand.FlowDownhillDominant}
	rules := []rebalance.OperationRule{rebalance.RuleDemandFirst, rebalance.RuleBalanceFirst}
	out := make([]ScenarioSpec, 0, len(disrs)*len(flows)*len(rules)*demand.NumPolicies)
	idx := 0
	for _, d := range disrs {
		for _, f := range flows {
			for _, r := range rules {
				baseCell := int(d)*100 + int(f)*10 + int(r)
				seed := rng.SplitMix64Hash(uint64(baseCell+1) ^ 0x9e3779b97f4a7c15)
				for p := 0; p < demand.NumPolicies; p++ {
					out = append(out, ScenarioSpec{
						ID:         idx,
						Code:       fmt.Sprintf("sc_%05d", idx),
						BaseCellID: baseCell,
						CRNSeed:    seed,
						Disruption: d,
						Flow:       f,
						Weather:    demand.WeatherClearStable,
						CapLevel:   docks.CapBaseline,
						Rule:       r,
						Policy:     demand.PolicyID(p),
					})
					idx++
				}
			}
		}
	}
	return out
}
