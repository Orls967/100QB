package fuel

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

type FuelBudgetSummary struct {
	BudgetID      int
	Code          string
	Count         int
	MeanFuelUsed  float64
	MeanDenied    float64
	MeanExecuted  float64
	MeanDisposal  float64
	FuelSafetyIdx float64
}

func SummarizeFuelBudgets(results []sim.ScenarioResult) []FuelBudgetSummary {
	out := make([]FuelBudgetSummary, config.NumFuelBudgets)
	for fb := 0; fb < config.NumFuelBudgets; fb++ {
		var fSum, dSum, eSum, dispSum float64
		cnt := 0
		for i := range results {
			r := &results[i]
			if r.FuelBudget == fb {
				fSum += float64(r.FuelUsedFp) / float64(config.FpScale)
				dSum += float64(r.ManeuversDenied)
				eSum += float64(r.ManeuversDone)
				dispSum += float64(r.E9DisposalCompFp) / float64(config.FpScale)
				cnt++
			}
		}
		d := float64(cnt)
		if d == 0 {
			d = 1
		}
		execRate := 1.0
		if (eSum + dSum) > 0 {
			execRate = eSum / (eSum + dSum)
		}
		out[fb] = FuelBudgetSummary{
			BudgetID:      fb,
			Code:          config.FuelBudgetNames[fb],
			Count:         cnt,
			MeanFuelUsed:  fSum / d,
			MeanDenied:    dSum / d,
			MeanExecuted:  eSum / d,
			MeanDisposal:  dispSum / d,
			FuelSafetyIdx: execRate * (dispSum / d),
		}
	}
	return out
}

func FormatFuelBudgetsCSV(rows []FuelBudgetSummary) string {
	var sb strings.Builder
	sb.WriteString("budget_id,code,count,mean_fuel_used,mean_denied,mean_executed,mean_disposal,fuel_safety_idx\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%.4f,%.4f,%.4f,%.4f,%.4f\n",
			r.BudgetID, r.Code, r.Count, r.MeanFuelUsed, r.MeanDenied, r.MeanExecuted, r.MeanDisposal, r.FuelSafetyIdx))
	}
	return sb.String()
}
