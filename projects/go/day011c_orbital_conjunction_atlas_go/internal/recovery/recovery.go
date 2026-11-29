package recovery

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

// SlotRecoverySummary tracks synthetic post-CAM orbit restoration efficiency
// across coordination policies and fuel budgets.
type SlotRecoverySummary struct {
	CoordPolicy      int
	PolicyCode       string
	FuelBudget       int
	FuelCode         string
	Count            int
	MeanManeuversFp  int64
	MeanDenialsFp    int64
	RecoveryScoreFp  int64
	ResidualRiskDrop int64
}

// SummarizeSlotRecovery computes the 4 x 4 = 16 policy-by-fuel-budget
// post-CAM slot recovery table.
func SummarizeSlotRecovery(results []sim.ScenarioResult) []SlotRecoverySummary {
	n := config.NumCoordPolicies * config.NumFuelBudgets
	out := make([]SlotRecoverySummary, n)
	for cp := 0; cp < config.NumCoordPolicies; cp++ {
		for fb := 0; fb < config.NumFuelBudgets; fb++ {
			idx := cp*config.NumFuelBudgets + fb
			out[idx] = SlotRecoverySummary{
				CoordPolicy: cp,
				PolicyCode:  config.CoordPolicyNames[cp],
				FuelBudget:  fb,
				FuelCode:    config.FuelBudgetNames[fb],
			}
		}
	}

	var sumMan, sumDen, sumAcc, sumPost [config.NumCoordPolicies * config.NumFuelBudgets]int64
	for _, r := range results {
		if r.CoordPolicy < 0 || r.CoordPolicy >= config.NumCoordPolicies || r.FuelBudget < 0 || r.FuelBudget >= config.NumFuelBudgets {
			continue
		}
		idx := r.CoordPolicy*config.NumFuelBudgets + r.FuelBudget
		out[idx].Count++
		sumMan[idx] += int64(r.ManeuversDone) * config.FpScale
		sumDen[idx] += int64(r.ManeuversDenied) * config.FpScale
		sumAcc[idx] += r.AccumulatedRiskFp
		sumPost[idx] += r.PostCamRiskFp
	}

	for idx := 0; idx < n; idx++ {
		c := int64(out[idx].Count)
		if c > 0 {
			out[idx].MeanManeuversFp = sumMan[idx] / c
			out[idx].MeanDenialsFp = sumDen[idx] / c
			drop := (sumAcc[idx] - sumPost[idx]) / c
			if drop < 0 {
				drop = 0
			}
			out[idx].ResidualRiskDrop = drop
			score := config.FpScale - (out[idx].MeanDenialsFp / 10)
			if score < 0 {
				score = 0
			}
			out[idx].RecoveryScoreFp = score
		}
	}
	return out
}

// FormatSlotRecoveryCSV exports the 16-cell recovery matrix as CSV.
func FormatSlotRecoveryCSV(items []SlotRecoverySummary) string {
	var sb strings.Builder
	sb.WriteString("coord_policy,policy_code,fuel_budget,fuel_code,count,mean_maneuvers_fp,mean_denials_fp,recovery_score_fp,residual_risk_drop_fp\n")
	for _, it := range items {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%s,%d,%d,%d,%d,%d\n",
			it.CoordPolicy, it.PolicyCode, it.FuelBudget, it.FuelCode,
			it.Count, it.MeanManeuversFp, it.MeanDenialsFp,
			it.RecoveryScoreFp, it.ResidualRiskDrop))
	}
	return sb.String()
}
