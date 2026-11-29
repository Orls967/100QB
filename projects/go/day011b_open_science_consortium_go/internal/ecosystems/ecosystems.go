package ecosystems

import (
	"fmt"
	"math"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type EcosystemDiagnostics struct {
	EcosystemID    int
	Code           string
	Name           string
	PrimaryMean    float64
	SecondaryScore float64
	TransferScore  float64
	SlaCompliance  float64
}

func fpD(v int64) float64 {
	return float64(v) / float64(config.FpScale)
}

func EvaluateClimateSystems(r *sim.ScenarioResult) float64 {
	calib := 1.0 - fpD(r.E0CalibErrorFp)
	return math.Max(0, math.Min(1, calib*0.7+fpD(r.RepeatabilityFp)*0.3))
}

func EvaluateOceanCryosphere(r *sim.ScenarioResult) float64 {
	return math.Max(0, math.Min(1, fpD(r.E1ObsCoverageFp)*0.65+fpD(r.CrossEcoTransferFp)*0.35))
}

func EvaluateBiodiversityMethods(r *sim.ScenarioResult) float64 {
	return math.Max(0, math.Min(1, fpD(r.E2DetectRecallFp)*0.6+fpD(r.RepeatabilityFp)*0.4))
}

func EvaluateAgricultureTrials(r *sim.ScenarioResult) float64 {
	return math.Max(0, math.Min(1, fpD(r.E3TrialReproRateFp)*0.7+(1.0-fpD(r.FalsePositiveFp))*0.3))
}

func EvaluatePublicHealthModels(r *sim.ScenarioResult) float64 {
	acc := 1.0 - fpD(r.E4ParamEstErrorFp)
	return math.Max(0, math.Min(1, acc*0.65+(1.0-fpD(r.FalsePositiveFp))*0.35))
}

func EvaluateEnergySystems(r *sim.ScenarioResult) float64 {
	return math.Max(0, math.Min(1, fpD(r.E5ModelReproRateFp)*0.7+fpD(r.FundingEquityFp)*0.3))
}

func EvaluateMaterialsScience(r *sim.ScenarioResult) float64 {
	return math.Max(0, math.Min(1, fpD(r.E6PropReplRateFp)*0.75+fpD(r.RepeatabilityFp)*0.25))
}

func EvaluateAIComputing(r *sim.ScenarioResult) float64 {
	return math.Max(0, math.Min(1, fpD(r.E7LeakageDetectFp)*0.65+fpD(r.RepeatabilityFp)*0.35))
}

func EvaluateDisasterResilience(r *sim.ScenarioResult) float64 {
	speed := 1.0 - (fpD(r.E8ConsensusStepFp) / float64(config.NumSteps))
	return math.Max(0, math.Min(1, speed*0.6+fpD(r.CrossEcoTransferFp)*0.4))
}

func ComputeAllEcosystemDiagnostics(results []sim.ScenarioResult) []EcosystemDiagnostics {
	out := make([]EcosystemDiagnostics, config.NumEcosystems)
	n := float64(len(results))
	if n == 0 {
		n = 1
	}
	for e := 0; e < config.NumEcosystems; e++ {
		var pSum, sSum, tSum float64
		slaOK := 0
		for i := range results {
			r := &results[i]
			tSum += fpD(r.CrossEcoTransferFp)
			var sec float64
			switch e {
			case 0:
				pSum += fpD(r.E0CalibErrorFp)
				sec = EvaluateClimateSystems(r)
			case 1:
				pSum += fpD(r.E1ObsCoverageFp)
				sec = EvaluateOceanCryosphere(r)
			case 2:
				pSum += fpD(r.E2DetectRecallFp)
				sec = EvaluateBiodiversityMethods(r)
			case 3:
				pSum += fpD(r.E3TrialReproRateFp)
				sec = EvaluateAgricultureTrials(r)
			case 4:
				pSum += fpD(r.E4ParamEstErrorFp)
				sec = EvaluatePublicHealthModels(r)
			case 5:
				pSum += fpD(r.E5ModelReproRateFp)
				sec = EvaluateEnergySystems(r)
			case 6:
				pSum += fpD(r.E6PropReplRateFp)
				sec = EvaluateMaterialsScience(r)
			case 7:
				pSum += fpD(r.E7LeakageDetectFp)
				sec = EvaluateAIComputing(r)
			case 8:
				pSum += fpD(r.E8ConsensusStepFp)
				sec = EvaluateDisasterResilience(r)
			}
			sSum += sec
			if sec >= 0.55 {
				slaOK++
			}
		}
		out[e] = EcosystemDiagnostics{
			EcosystemID:    e,
			Code:           config.Ecosystems[e].Code,
			Name:           config.Ecosystems[e].Name,
			PrimaryMean:    pSum / n,
			SecondaryScore: sSum / n,
			TransferScore:  tSum / n,
			SlaCompliance:  float64(slaOK) / n,
		}
	}
	return out
}

func FormatEcosystemDiagnosticsCSV(rows []EcosystemDiagnostics) string {
	var sb strings.Builder
	sb.WriteString("ecosystem_id,code,name,primary_mean,secondary_score,transfer_score,sla_compliance\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%q,%.4f,%.4f,%.4f,%.4f\n",
			r.EcosystemID, r.Code, r.Name, r.PrimaryMean, r.SecondaryScore, r.TransferScore, r.SlaCompliance))
	}
	return sb.String()
}
