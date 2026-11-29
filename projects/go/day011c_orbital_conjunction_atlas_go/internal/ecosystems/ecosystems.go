package ecosystems

import (
	"fmt"
	"math"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

type EcoDiagnostics struct {
	EcosystemID   int
	Code          string
	Name          string
	PrimaryMean   float64
	SecondaryIdx  float64
	ServiceImpact float64
}

func fpD(v int64) float64 {
	return float64(v) / float64(config.FpScale)
}

func EvaluateEcoSecondary(r *sim.ScenarioResult, e int) float64 {
	switch e {
	case 0:
		return math.Max(0, 1.0-fpD(r.E0DecayPenaltyFp)/5.0)
	case 1:
		return math.Max(0, 1.0-fpD(r.E1EqEncounterFp)/5.0)
	case 2:
		return math.Max(0, 1.0-fpD(r.E2PolarCrossRiskFp)/5.0)
	case 3:
		return math.Min(1.0, fpD(r.E3SsoManeuverRateFp))
	case 4:
		return math.Max(0, 1.0-fpD(r.E4PlaneCrossFreqFp)/5.0)
	case 5:
		return math.Max(0, 1.0-fpD(r.E5TransferRiskFp)/5.0)
	case 6:
		return math.Max(0, 1.0-fpD(r.E6MeoCoordCostFp)/10.0)
	case 7:
		return fpD(r.E7NavServiceAvailFp)
	case 8:
		return math.Max(0, 1.0-fpD(r.E8GeoSlotConflictFp)/5.0)
	case 9:
		return fpD(r.E9DisposalCompFp)
	case 10:
		return math.Max(0, 1.0-fpD(r.E10HeoRepeatEncFp)/5.0)
	case 11:
		return math.Min(1.0, fpD(r.E11ServicingEffFp)/2.0)
	default:
		return 0
	}
}

func ComputeAllDiagnostics(results []sim.ScenarioResult) []EcoDiagnostics {
	out := make([]EcoDiagnostics, config.NumEcosystems)
	n := float64(len(results))
	if n == 0 {
		n = 1
	}
	for e := 0; e < config.NumEcosystems; e++ {
		var pSum, sSum, svcSum float64
		for i := range results {
			r := &results[i]
			sSum += EvaluateEcoSecondary(r, e)
			svcSum += float64(r.ServiceConflicts)
			switch e {
			case 0:
				pSum += fpD(r.E0DecayPenaltyFp)
			case 1:
				pSum += fpD(r.E1EqEncounterFp)
			case 2:
				pSum += fpD(r.E2PolarCrossRiskFp)
			case 3:
				pSum += fpD(r.E3SsoManeuverRateFp)
			case 4:
				pSum += fpD(r.E4PlaneCrossFreqFp)
			case 5:
				pSum += fpD(r.E5TransferRiskFp)
			case 6:
				pSum += fpD(r.E6MeoCoordCostFp)
			case 7:
				pSum += fpD(r.E7NavServiceAvailFp)
			case 8:
				pSum += fpD(r.E8GeoSlotConflictFp)
			case 9:
				pSum += fpD(r.E9DisposalCompFp)
			case 10:
				pSum += fpD(r.E10HeoRepeatEncFp)
			case 11:
				pSum += fpD(r.E11ServicingEffFp)
			}
		}
		out[e] = EcoDiagnostics{
			EcosystemID:   e,
			Code:          config.Ecosystems[e].Code,
			Name:          config.Ecosystems[e].Name,
			PrimaryMean:   pSum / n,
			SecondaryIdx:  sSum / n,
			ServiceImpact: svcSum / n,
		}
	}
	return out
}

func FormatDiagnosticsCSV(rows []EcoDiagnostics) string {
	var sb strings.Builder
	sb.WriteString("ecosystem_id,code,name,primary_mean,secondary_idx,mean_service_conflicts\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%q,%.4f,%.4f,%.4f\n",
			r.EcosystemID, r.Code, r.Name, r.PrimaryMean, r.SecondaryIdx, r.ServiceImpact))
	}
	return sb.String()
}
