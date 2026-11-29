package risk

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rng"
)

type RiskAssessment struct {
	AboveThreshold bool
	MissDistKmFp   int64
	RiskProbFp     int64
	PostCamRiskFp  int64
}

func AssessConjunctionRisk(missKmFp, sigmaKmFp, thresholdFp int64) RiskAssessment {
	// Synthetic risk proxy: Pc ~ exp(-0.5 * (miss/sigma)^2) approximated in fixed-point
	ratioFp := rng.FpDiv(missKmFp, rng.FpClamp(sigmaKmFp, 500, 50000))
	sqFp := rng.FpMul(ratioFp, ratioFp)
	pcFp := rng.FpClamp(config.FpScale-sqFp*2500/config.FpScale, 0, config.FpScale)
	if ratioFp > 20000 {
		pcFp = 0
	}
	return RiskAssessment{
		AboveThreshold: pcFp >= thresholdFp,
		MissDistKmFp:   missKmFp,
		RiskProbFp:     pcFp,
		PostCamRiskFp:  rng.FpClamp(pcFp/4, 0, config.FpScale),
	}
}

func FormatRiskThresholdsCSV() string {
	var sb strings.Builder
	sb.WriteString("weather_regime,code,uncert_mult,drag_mult\n")
	uncerts := [config.NumWeatherReg]int64{8000, 10000, 12500, 15500, 19000}
	drags := [config.NumWeatherReg]int64{7000, 10000, 14000, 19000, 25000}
	for w := 0; w < config.NumWeatherReg; w++ {
		sb.WriteString(fmt.Sprintf("%d,%s,%s,%s\n", w, config.WeatherNames[w], rng.FmtFp4(uncerts[w]), rng.FmtFp4(drags[w])))
	}
	return sb.String()
}
