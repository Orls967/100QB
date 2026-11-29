package benchmark

import (
	"fmt"
	"math"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/stats"
)

type EcoBenchmarkReport struct {
	EcosystemID   int
	Code          string
	Name          string
	PrimaryMetric string
	Mean          float64
	Median        float64
	Mad           float64
	P95           float64
	MinVal        float64
	MaxVal        float64
	NonConstant   bool
}

type EcoFixtureResult struct {
	EcosystemID   int
	FixtureID     string
	EcosystemCode string
	ObservedVal   float64
	ObservedPairs int
	Passed        bool
}

func fpD(v int64) float64 {
	return float64(v) / float64(config.FpScale)
}

func ExtractEcoMetric(r *sim.ScenarioResult, e int) float64 {
	switch e {
	case 0:
		return fpD(r.E0DecayPenaltyFp)
	case 1:
		return fpD(r.E1EqEncounterFp)
	case 2:
		return fpD(r.E2PolarCrossRiskFp)
	case 3:
		return fpD(r.E3SsoManeuverRateFp)
	case 4:
		return fpD(r.E4PlaneCrossFreqFp)
	case 5:
		return fpD(r.E5TransferRiskFp)
	case 6:
		return fpD(r.E6MeoCoordCostFp)
	case 7:
		return fpD(r.E7NavServiceAvailFp)
	case 8:
		return fpD(r.E8GeoSlotConflictFp)
	case 9:
		return fpD(r.E9DisposalCompFp)
	case 10:
		return fpD(r.E10HeoRepeatEncFp)
	case 11:
		return fpD(r.E11ServicingEffFp)
	default:
		return 0
	}
}

func ComputeEcosystemBenchmarks(results []sim.ScenarioResult) []EcoBenchmarkReport {
	out := make([]EcoBenchmarkReport, config.NumEcosystems)
	vals := make([]float64, len(results))
	for e := 0; e < config.NumEcosystems; e++ {
		for i := range results {
			vals[i] = ExtractEcoMetric(&results[i], e)
		}
		st := stats.ComputeSummary(vals)
		p95 := stats.Quantile(vals, 0.95)
		out[e] = EcoBenchmarkReport{
			EcosystemID:   e,
			Code:          config.Ecosystems[e].Code,
			Name:          config.Ecosystems[e].Name,
			PrimaryMetric: config.Ecosystems[e].PrimaryMetric,
			Mean:          st.Mean,
			Median:        st.Median,
			Mad:           st.Mad,
			P95:           p95,
			MinVal:        st.MinVal,
			MaxVal:        st.MaxVal,
			NonConstant:   math.Abs(st.MaxVal-st.MinVal) > 1e-6,
		}
	}
	return out
}

func FormatEcoBenchmarksCSV(reports []EcoBenchmarkReport) string {
	var sb strings.Builder
	sb.WriteString("ecosystem_id,code,primary_metric,mean,median,mad,p95,min,max,non_constant\n")
	for _, r := range reports {
		sb.WriteString(fmt.Sprintf("%d,%s,%s,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%t\n",
			r.EcosystemID, r.Code, r.PrimaryMetric, r.Mean, r.Median, r.Mad, r.P95, r.MinVal, r.MaxVal, r.NonConstant))
	}
	return sb.String()
}

func RunEcosystemFixtures(reg *registry.Registry) []EcoFixtureResult {
	var scratch sim.SimScratch
	out := make([]EcoFixtureResult, config.NumEcosystems)
	for e := 0; e < config.NumEcosystems; e++ {
		p := sim.ScenarioParams{
			ScNum: 90000 + e, ScenarioID: fmt.Sprintf("FIX_E%02d", e),
			EncProfile: 1 + (e % 7), WeatherReg: 2, UncertLevel: 1,
			FuelBudget: 2, CoordPolicy: 2, TrafficMix: e % 16,
			Seed: 0xE00011C + uint64(e)*131,
		}
		res := sim.SimulateScenario(p, reg, &scratch, nil)
		obs := ExtractEcoMetric(&res, e)
		out[e] = EcoFixtureResult{
			EcosystemID:   e,
			FixtureID:     p.ScenarioID,
			EcosystemCode: config.Ecosystems[e].Code,
			ObservedVal:   obs,
			ObservedPairs: res.ObservedPairs,
			Passed:        res.ObservedPairs == config.DirectedPairs && !math.IsNaN(obs) && !math.IsInf(obs, 0),
		}
	}
	return out
}

func FormatEcoFixturesCSV(rows []EcoFixtureResult) string {
	var sb strings.Builder
	sb.WriteString("ecosystem_id,fixture_id,ecosystem_code,observed_val,observed_pairs,passed\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%s,%.4f,%d,%t\n",
			r.EcosystemID, r.FixtureID, r.EcosystemCode, r.ObservedVal, r.ObservedPairs, r.Passed))
	}
	return sb.String()
}
