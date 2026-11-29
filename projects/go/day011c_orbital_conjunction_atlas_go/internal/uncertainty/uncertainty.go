package uncertainty

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

// CovarianceState represents a synthetic 3x3 diagonal + cross-term covariance
// tensor in fixed-point (FP_SCALE = 10000) for radial (R), in-track (I), and
// cross-track (C) axes.
type CovarianceState struct {
	SigmaRFp    int64
	SigmaIFp    int64
	SigmaCFp    int64
	CrossRICFp  int64
	RealismOK   bool
	Mahalanobis int64
}

// EvaluateCovariance computes synthetic covariance realism and Mahalanobis
// separation metric for a given uncertainty regime and weather index.
func EvaluateCovariance(uncertLevel, weatherReg int, missDistKmFp int64) CovarianceState {
	baseR := int64(1200 + uncertLevel*900 + weatherReg*450)
	baseI := int64(3800 + uncertLevel*2400 + weatherReg*1400)
	baseC := int64(1600 + uncertLevel*1100 + weatherReg*600)
	cross := int64(150 + uncertLevel*120)
	// Positive-definite check: diagonal dominates off-diagonal
	psd := baseR > cross && baseI > cross && baseC > cross
	mahal := int64(0)
	if baseI > 0 {
		mahal = (missDistKmFp * config.FpScale) / baseI
	}
	return CovarianceState{
		SigmaRFp:    baseR,
		SigmaIFp:    baseI,
		SigmaCFp:    baseC,
		CrossRICFp:  cross,
		RealismOK:   psd,
		Mahalanobis: mahal,
	}
}

// UncertSummary aggregates uncertainty regime outcomes across scenarios.
type UncertSummary struct {
	UncertLevel       int
	Code              string
	Count             int
	MeanPostCamRiskFp int64
	MeanMahalanobisFp int64
	MeanMissDistKmFp  int64
	RealismPassRateFp int64
}

// SummarizeUncertainty computes per-uncertainty-level metrics from factorial results.
func SummarizeUncertainty(results []sim.ScenarioResult) []UncertSummary {
	out := make([]UncertSummary, config.NumUncertLevels)
	for u := 0; u < config.NumUncertLevels; u++ {
		out[u] = UncertSummary{
			UncertLevel: u,
			Code:        config.UncertNames[u],
		}
	}
	var sumRisk, sumMahal, sumMiss, passCount [config.NumUncertLevels]int64
	for _, r := range results {
		u := r.UncertLevel
		if u < 0 || u >= config.NumUncertLevels {
			continue
		}
		out[u].Count++
		sumRisk[u] += r.PostCamRiskFp
		sumMiss[u] += r.MeanMissDistKmFp
		cov := EvaluateCovariance(u, r.WeatherReg, r.MeanMissDistKmFp)
		sumMahal[u] += cov.Mahalanobis
		if cov.RealismOK {
			passCount[u]++
		}
	}
	for u := 0; u < config.NumUncertLevels; u++ {
		c := int64(out[u].Count)
		if c > 0 {
			out[u].MeanPostCamRiskFp = sumRisk[u] / c
			out[u].MeanMahalanobisFp = sumMahal[u] / c
			out[u].MeanMissDistKmFp = sumMiss[u] / c
			out[u].RealismPassRateFp = (passCount[u] * config.FpScale) / c
		}
	}
	return out
}

// FormatUncertaintyCSV renders uncertainty summaries as CSV.
func FormatUncertaintyCSV(items []UncertSummary) string {
	var sb strings.Builder
	sb.WriteString("uncert_level,code,count,mean_post_cam_risk_fp,mean_mahalanobis_fp,mean_miss_dist_km_fp,realism_pass_rate_fp\n")
	for _, it := range items {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%d,%d\n",
			it.UncertLevel, it.Code, it.Count,
			it.MeanPostCamRiskFp, it.MeanMahalanobisFp,
			it.MeanMissDistKmFp, it.RealismPassRateFp))
	}
	return sb.String()
}
