package replication

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type BudgetReplicationSummary struct {
	BudgetLevel       int
	Code              string
	Count             int
	MeanReplications  float64
	MeanRepeatability float64
	MeanCost          float64
	Efficiency        float64
}

func SummarizeReplicationBudgets(results []sim.ScenarioResult) []BudgetReplicationSummary {
	out := make([]BudgetReplicationSummary, config.NumReplBudgets)
	for rb := 0; rb < config.NumReplBudgets; rb++ {
		var repSum, rptSum, costSum float64
		cnt := 0
		for i := range results {
			r := &results[i]
			if r.ReplBudget == rb {
				repSum += float64(r.ReplicationsCount)
				rptSum += float64(r.RepeatabilityFp) / float64(config.FpScale)
				costSum += float64(r.CostFp) / float64(config.FpScale)
				cnt++
			}
		}
		d := float64(cnt)
		if d == 0 {
			d = 1
		}
		mc := costSum / d
		mr := rptSum / d
		eff := 0.0
		if mc > 1e-6 {
			eff = mr / mc
		}
		out[rb] = BudgetReplicationSummary{
			BudgetLevel:       rb,
			Code:              config.ReplBudgetNames[rb],
			Count:             cnt,
			MeanReplications:  repSum / d,
			MeanRepeatability: mr,
			MeanCost:          mc,
			Efficiency:        eff,
		}
	}
	return out
}

func FormatReplicationBudgetsCSV(rows []BudgetReplicationSummary) string {
	var sb strings.Builder
	sb.WriteString("budget_level,code,count,mean_replications,mean_repeatability,mean_cost,efficiency\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%.2f,%.4f,%.4f,%.6f\n",
			r.BudgetLevel, r.Code, r.Count, r.MeanReplications, r.MeanRepeatability, r.MeanCost, r.Efficiency))
	}
	return sb.String()
}
