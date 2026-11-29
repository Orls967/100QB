package servicing

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

// ServicingSummary evaluates E11 Servicing Corridor rendezvous efficiency,
// fuel budget headroom, and proximity encounter safety.
type ServicingSummary struct {
	FuelBudget        int
	FuelCode          string
	Count             int
	MeanServicingEff  int64
	MeanFuelUsedFp    int64
	MeanDenialsFp     int64
	ProximitySafetyFp int64
}

// SummarizeServicing aggregates servicing corridor metrics by fuel budget.
func SummarizeServicing(results []sim.ScenarioResult) []ServicingSummary {
	out := make([]ServicingSummary, config.NumFuelBudgets)
	for fb := 0; fb < config.NumFuelBudgets; fb++ {
		out[fb] = ServicingSummary{
			FuelBudget: fb,
			FuelCode:   config.FuelBudgetNames[fb],
		}
	}
	var sumEff, sumFuel, sumDenials, sumProx [config.NumFuelBudgets]int64
	var proxCnt [config.NumFuelBudgets]int64
	for _, r := range results {
		fb := r.FuelBudget
		if fb < 0 || fb >= config.NumFuelBudgets {
			continue
		}
		out[fb].Count++
		sumEff[fb] += r.E11ServicingEffFp
		sumFuel[fb] += r.FuelUsedFp
		sumDenials[fb] += int64(r.ManeuversDenied) * config.FpScale
		if r.EncProfile == 7 { // EP7_SERVICING_PROXIMITY
			proxCnt[fb]++
			sumProx[fb] += r.MeanMissDistKmFp
		}
	}
	for fb := 0; fb < config.NumFuelBudgets; fb++ {
		c := int64(out[fb].Count)
		if c > 0 {
			out[fb].MeanServicingEff = sumEff[fb] / c
			out[fb].MeanFuelUsedFp = sumFuel[fb] / c
			out[fb].MeanDenialsFp = sumDenials[fb] / c
		}
		if proxCnt[fb] > 0 {
			out[fb].ProximitySafetyFp = sumProx[fb] / proxCnt[fb]
		}
	}
	return out
}

// FormatServicingCSV renders servicing summaries as CSV.
func FormatServicingCSV(items []ServicingSummary) string {
	var sb strings.Builder
	sb.WriteString("fuel_budget,fuel_code,count,mean_servicing_eff_fp,mean_fuel_used_fp,mean_denials_fp,proximity_safety_fp\n")
	for _, it := range items {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%d,%d\n",
			it.FuelBudget, it.FuelCode, it.Count,
			it.MeanServicingEff, it.MeanFuelUsedFp,
			it.MeanDenialsFp, it.ProximitySafetyFp))
	}
	return sb.String()
}
