package ecosystems

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type EcoBenchmarkProfile struct {
	EcosystemID   int
	Code          string
	TargetMetric  string
	IdealTarget   float64
	Tolerance     float64
	WeightNoise   float64
	WeightDataPol float64
	WeightRepl    float64
}

var CanonicalEcoProfiles = [config.NumEcosystems]EcoBenchmarkProfile{
	{0, "E0_CLIMATE_SYSTEMS", "calib_error", 0.05, 0.30, 0.60, 0.20, 0.20},
	{1, "E1_OCEAN_CRYOSPHERE", "obs_coverage", 0.90, 0.35, 0.20, 0.50, 0.30},
	{2, "E2_BIODIVERSITY_METHODS", "detect_recall", 0.88, 0.30, 0.25, 0.35, 0.40},
	{3, "E3_AGRICULTURE_TRIALS", "trial_repro_rate", 0.85, 0.30, 0.20, 0.25, 0.55},
	{4, "E4_PUBLIC_HEALTH_MODELS", "param_est_error", 0.08, 0.28, 0.55, 0.25, 0.20},
	{5, "E5_ENERGY_SYSTEMS", "model_repro_rate", 0.86, 0.30, 0.20, 0.45, 0.35},
	{6, "E6_MATERIALS_SCIENCE", "prop_repl_rate", 0.84, 0.32, 0.20, 0.25, 0.55},
	{7, "E7_AI_COMPUTING", "leakage_detect_rate", 0.92, 0.25, 0.25, 0.55, 0.20},
	{8, "E8_DISASTER_RESILIENCE", "consensus_step", 24.0, 64.0, 0.30, 0.35, 0.35},
}

func EvaluateEcoProfileCompliance(results []sim.ScenarioResult) string {
	var sb strings.Builder
	sb.WriteString("ecosystem_id,code,target_metric,ideal_target,observed_mean,within_tolerance_pct\n")
	n := float64(len(results))
	if n == 0 {
		n = 1
	}
	for e := 0; e < config.NumEcosystems; e++ {
		prof := CanonicalEcoProfiles[e]
		var sum float64
		okCnt := 0
		for i := range results {
			r := &results[i]
			var v float64
			switch e {
			case 0:
				v = fpD(r.E0CalibErrorFp)
			case 1:
				v = fpD(r.E1ObsCoverageFp)
			case 2:
				v = fpD(r.E2DetectRecallFp)
			case 3:
				v = fpD(r.E3TrialReproRateFp)
			case 4:
				v = fpD(r.E4ParamEstErrorFp)
			case 5:
				v = fpD(r.E5ModelReproRateFp)
			case 6:
				v = fpD(r.E6PropReplRateFp)
			case 7:
				v = fpD(r.E7LeakageDetectFp)
			case 8:
				v = fpD(r.E8ConsensusStepFp)
			}
			sum += v
			diff := v - prof.IdealTarget
			if diff < 0 {
				diff = -diff
			}
			if diff <= prof.Tolerance {
				okCnt++
			}
		}
		sb.WriteString(fmt.Sprintf("%d,%s,%s,%.4f,%.4f,%.4f\n",
			e, prof.Code, prof.TargetMetric, prof.IdealTarget, sum/n, float64(okCnt)/n))
	}
	return sb.String()
}
