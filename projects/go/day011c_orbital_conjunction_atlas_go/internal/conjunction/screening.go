package conjunction

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

// ScreeningGateResult records synthetic multi-stage conjunction filtering
// statistics (altitude shell, MOID proxy, covariance overlap, and TCA gate).
type ScreeningGateResult struct {
	EncProfile         int
	EncCode            string
	Count              int
	MeanEncAboveThresh int64
	MeanMissDistKmFp   int64
	MeanPostCamRiskFp  int64
	GatePassRatioFp    int64
}

// EvaluateScreeningGates aggregates conjunction screening gate behavior
// across the 8 encounter profiles.
func EvaluateScreeningGates(results []sim.ScenarioResult) []ScreeningGateResult {
	out := make([]ScreeningGateResult, config.NumEncProfiles)
	for ep := 0; ep < config.NumEncProfiles; ep++ {
		out[ep] = ScreeningGateResult{
			EncProfile: ep,
			EncCode:    config.EncProfiles[ep].Code,
		}
	}
	var sumEnc, sumMiss, sumPost, passCnt [config.NumEncProfiles]int64
	for _, r := range results {
		ep := r.EncProfile
		if ep < 0 || ep >= config.NumEncProfiles {
			continue
		}
		out[ep].Count++
		sumEnc[ep] += int64(r.EncountersAboveThresh) * config.FpScale
		sumMiss[ep] += r.MeanMissDistKmFp
		sumPost[ep] += r.PostCamRiskFp
		if r.MissingPairs == 0 && r.SelfPairs == 0 && r.ObservedPairs == config.DirectedPairs {
			passCnt[ep]++
		}
	}
	for ep := 0; ep < config.NumEncProfiles; ep++ {
		c := int64(out[ep].Count)
		if c > 0 {
			out[ep].MeanEncAboveThresh = sumEnc[ep] / c
			out[ep].MeanMissDistKmFp = sumMiss[ep] / c
			out[ep].MeanPostCamRiskFp = sumPost[ep] / c
			out[ep].GatePassRatioFp = (passCnt[ep] * config.FpScale) / c
		}
	}
	return out
}

// FormatScreeningGatesCSV formats the 8-profile screening gate summary as CSV.
func FormatScreeningGatesCSV(items []ScreeningGateResult) string {
	var sb strings.Builder
	sb.WriteString("enc_profile,enc_code,count,mean_enc_above_thresh_fp,mean_miss_dist_km_fp,mean_post_cam_risk_fp,gate_pass_ratio_fp\n")
	for _, it := range items {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%d,%d\n",
			it.EncProfile, it.EncCode, it.Count,
			it.MeanEncAboveThresh, it.MeanMissDistKmFp,
			it.MeanPostCamRiskFp, it.GatePassRatioFp))
	}
	return sb.String()
}
