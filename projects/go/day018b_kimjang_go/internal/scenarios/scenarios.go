package scenarios

import (
	"fmt"

	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/distribution"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/donation"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/rng"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/stock"
)

const TotalScenarios = stock.NumDisruptions *
	distribution.NumNeedRegimes *
	donation.NumDonationRegimes *
	stock.NumCapacityLevels *
	distribution.NumRules *
	stock.NumPolicies // 10 * 9 * 5 * 4 * 6 * 9 = 97,200

// ScenarioSpec defines one point in the 97,200-scenario factorial grid.
type ScenarioSpec struct {
	ID         int
	Code       string
	BaseCellID int
	CRNSeed    uint64
	Disruption stock.DisruptionProfile
	Need       distribution.NeedRegime
	Donation   donation.DonationRegime
	CapLevel   stock.CapacityLevel
	Rule       distribution.OperationRule
	Policy     stock.PolicyID
}

// DecodeScenario maps an index in [0, 97199] to its ScenarioSpec with CRN seed.
func DecodeScenario(id int) ScenarioSpec {
	rem := id
	pol := stock.PolicyID(rem % stock.NumPolicies)
	rem /= stock.NumPolicies
	rule := distribution.OperationRule(rem % distribution.NumRules)
	rem /= distribution.NumRules
	capLvl := stock.CapacityLevel(rem % stock.NumCapacityLevels)
	rem /= stock.NumCapacityLevels
	don := donation.DonationRegime(rem % donation.NumDonationRegimes)
	rem /= donation.NumDonationRegimes
	need := distribution.NeedRegime(rem % distribution.NumNeedRegimes)
	rem /= distribution.NumNeedRegimes
	disr := stock.DisruptionProfile(rem % stock.NumDisruptions)

	baseCell := id / stock.NumPolicies
	seed := rng.SplitMix64Hash(uint64(baseCell+1) ^ 0x9e3779b97f4a7c15)

	return ScenarioSpec{
		ID:         id,
		Code:       fmt.Sprintf("sc_%05d", id),
		BaseCellID: baseCell,
		CRNSeed:    seed,
		Disruption: disr,
		Need:       need,
		Donation:   don,
		CapLevel:   capLvl,
		Rule:       rule,
		Policy:     pol,
	}
}

// SmallGrid returns a representative 108-scenario subset for `make small` and `-race` testing.
func SmallGrid() []ScenarioSpec {
	disrs := []stock.DisruptionProfile{stock.D0Nominal, stock.D1ColdChainFailure, stock.D5TransportDisruption}
	needs := []distribution.NeedRegime{distribution.NeedLowStable, distribution.NeedSchoolWeekdays}
	rules := []distribution.OperationRule{distribution.RuleFreshnessFirst, distribution.RuleNeedFirst}
	out := make([]ScenarioSpec, 0, len(disrs)*len(needs)*len(rules)*stock.NumPolicies)
	idx := 0
	for _, d := range disrs {
		for _, n := range needs {
			for _, r := range rules {
				baseCell := int(d)*100 + int(n)*10 + int(r)
				seed := rng.SplitMix64Hash(uint64(baseCell+1) ^ 0x9e3779b97f4a7c15)
				for p := 0; p < stock.NumPolicies; p++ {
					out = append(out, ScenarioSpec{
						ID:         idx,
						Code:       fmt.Sprintf("sc_%05d", idx),
						BaseCellID: baseCell,
						CRNSeed:    seed,
						Disruption: d,
						Need:       n,
						Donation:   donation.DonModerateVar,
						CapLevel:   stock.CapBaseline,
						Rule:       r,
						Policy:     stock.PolicyID(p),
					})
					idx++
				}
			}
		}
	}
	return out
}
