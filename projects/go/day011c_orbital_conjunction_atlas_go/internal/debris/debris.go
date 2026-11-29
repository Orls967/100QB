package debris

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

// DisposalSummary captures synthetic GEO graveyard compliance, breakup squall
// exposure, and VLEO natural decay clearance per coordination policy.
type DisposalSummary struct {
	CoordPolicy        int
	PolicyCode         string
	Count              int
	MeanDisposalCompFp int64
	MeanGeoSlotConfFp  int64
	MeanDecayPenaltyFp int64
	SquallResilienceFp int64
}

// SummarizeDisposal computes synthetic debris & disposal compliance by policy.
func SummarizeDisposal(results []sim.ScenarioResult) []DisposalSummary {
	out := make([]DisposalSummary, config.NumCoordPolicies)
	for p := 0; p < config.NumCoordPolicies; p++ {
		out[p] = DisposalSummary{
			CoordPolicy: p,
			PolicyCode:  config.CoordPolicyNames[p],
		}
	}
	var sumComp, sumSlot, sumDecay, sumSquall [config.NumCoordPolicies]int64
	var squallCnt [config.NumCoordPolicies]int64
	for _, r := range results {
		p := r.CoordPolicy
		if p < 0 || p >= config.NumCoordPolicies {
			continue
		}
		out[p].Count++
		sumComp[p] += r.E9DisposalCompFp
		sumSlot[p] += r.E8GeoSlotConflictFp
		sumDecay[p] += r.E0DecayPenaltyFp
		if r.EncProfile == 5 { // EP5_DEBRIS_SQUALL
			squallCnt[p]++
			res := config.FpScale - (r.PostCamRiskFp / 10)
			if res < 0 {
				res = 0
			}
			sumSquall[p] += res
		}
	}
	for p := 0; p < config.NumCoordPolicies; p++ {
		c := int64(out[p].Count)
		if c > 0 {
			out[p].MeanDisposalCompFp = sumComp[p] / c
			out[p].MeanGeoSlotConfFp = sumSlot[p] / c
			out[p].MeanDecayPenaltyFp = sumDecay[p] / c
		}
		if squallCnt[p] > 0 {
			out[p].SquallResilienceFp = sumSquall[p] / squallCnt[p]
		}
	}
	return out
}

// FormatDisposalCSV formats debris and disposal summaries as CSV.
func FormatDisposalCSV(items []DisposalSummary) string {
	var sb strings.Builder
	sb.WriteString("coord_policy,policy_code,count,mean_disposal_comp_fp,mean_geo_slot_conflict_fp,mean_decay_penalty_fp,squall_resilience_fp\n")
	for _, it := range items {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%d,%d\n",
			it.CoordPolicy, it.PolicyCode, it.Count,
			it.MeanDisposalCompFp, it.MeanGeoSlotConfFp,
			it.MeanDecayPenaltyFp, it.SquallResilienceFp))
	}
	return sb.String()
}
