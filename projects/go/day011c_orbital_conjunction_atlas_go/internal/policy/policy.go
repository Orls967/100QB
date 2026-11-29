package policy

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

// PolicyTradeoff captures fuel vs post-CAM residual risk vs service continuity
// for one coordination policy.
type PolicyTradeoff struct {
	CoordPolicy       int
	PolicyCode        string
	Count             int
	MeanFuelUsedFp    int64
	MeanPostCamRiskFp int64
	MeanConflictsFp   int64
	MeanCoordTimeFp   int64
	ParetoOptimal     bool
}

// AnalyzePolicyTradeoffs computes per-policy trade-off metrics and marks
// non-dominated Pareto policies on (MeanFuelUsedFp, MeanPostCamRiskFp).
func AnalyzePolicyTradeoffs(results []sim.ScenarioResult) []PolicyTradeoff {
	out := make([]PolicyTradeoff, config.NumCoordPolicies)
	for cp := 0; cp < config.NumCoordPolicies; cp++ {
		out[cp] = PolicyTradeoff{
			CoordPolicy: cp,
			PolicyCode:  config.CoordPolicyNames[cp],
		}
	}
	var sumFuel, sumRisk, sumConf, sumCoord [config.NumCoordPolicies]int64
	for _, r := range results {
		cp := r.CoordPolicy
		if cp < 0 || cp >= config.NumCoordPolicies {
			continue
		}
		out[cp].Count++
		sumFuel[cp] += r.FuelUsedFp
		sumRisk[cp] += r.PostCamRiskFp
		sumConf[cp] += int64(r.ServiceConflicts) * config.FpScale
		sumCoord[cp] += r.CoordTimeFp
	}
	for cp := 0; cp < config.NumCoordPolicies; cp++ {
		c := int64(out[cp].Count)
		if c > 0 {
			out[cp].MeanFuelUsedFp = sumFuel[cp] / c
			out[cp].MeanPostCamRiskFp = sumRisk[cp] / c
			out[cp].MeanConflictsFp = sumConf[cp] / c
			out[cp].MeanCoordTimeFp = sumCoord[cp] / c
		}
	}
	for i := 0; i < config.NumCoordPolicies; i++ {
		dominated := false
		for j := 0; j < config.NumCoordPolicies; j++ {
			if i == j {
				continue
			}
			if out[j].MeanFuelUsedFp <= out[i].MeanFuelUsedFp &&
				out[j].MeanPostCamRiskFp <= out[i].MeanPostCamRiskFp &&
				(out[j].MeanFuelUsedFp < out[i].MeanFuelUsedFp || out[j].MeanPostCamRiskFp < out[i].MeanPostCamRiskFp) {
				dominated = true
				break
			}
		}
		out[i].ParetoOptimal = !dominated
	}
	return out
}

// FormatPolicyTradeoffsCSV exports policy trade-off & Pareto status as CSV.
func FormatPolicyTradeoffsCSV(items []PolicyTradeoff) string {
	var sb strings.Builder
	sb.WriteString("coord_policy,policy_code,count,mean_fuel_used_fp,mean_post_cam_risk_fp,mean_conflicts_fp,mean_coord_time_fp,pareto_optimal\n")
	for _, it := range items {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%d,%d,%t\n",
			it.CoordPolicy, it.PolicyCode, it.Count,
			it.MeanFuelUsedFp, it.MeanPostCamRiskFp,
			it.MeanConflictsFp, it.MeanCoordTimeFp, it.ParetoOptimal))
	}
	return sb.String()
}
