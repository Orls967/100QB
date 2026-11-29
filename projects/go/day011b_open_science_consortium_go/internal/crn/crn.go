package crn

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/stats"
)

type PolicyContrast struct {
	DataPolicy        int
	PolicyCode        string
	MeanDiffRepeat    float64
	Ci95Lo            float64
	Ci95Hi            float64
	MeanDiffFalsePos  float64
	MeanDiffConsensus float64
	MeanDiffTransfer  float64
	SentinelsImproved int
}

func AnalyzeCrnContrasts(sentinels []scenario.SentinelDef, records []scenario.CrnRecord, reps int) []PolicyContrast {
	out := make([]PolicyContrast, 0, config.NumDataPolicies-1)
	n := len(sentinels) * reps
	repDiffs := make([]float64, n)
	fpDiffs := make([]float64, n)
	conDiffs := make([]float64, n)
	trDiffs := make([]float64, n)

	for dp := 1; dp < config.NumDataPolicies; dp++ {
		k := 0
		improved := 0
		for si := range sentinels {
			sSum := 0.0
			for r := 0; r < reps; r++ {
				idx0 := (si*reps + r) * config.NumDataPolicies
				idxp := idx0 + dp
				dr := float64(records[idxp].RepeatFp-records[idx0].RepeatFp) / float64(config.FpScale)
				df := float64(records[idxp].FalsePosFp-records[idx0].FalsePosFp) / float64(config.FpScale)
				dc := float64(records[idxp].ConsensusFp-records[idx0].ConsensusFp) / float64(config.FpScale)
				dt := float64(records[idxp].TransferFp-records[idx0].TransferFp) / float64(config.FpScale)
				repDiffs[k] = dr
				fpDiffs[k] = df
				conDiffs[k] = dc
				trDiffs[k] = dt
				sSum += dr
				k++
			}
			if sSum > 1e-6 {
				improved++
			}
		}
		stR := stats.ComputeSummary(repDiffs)
		stF := stats.ComputeSummary(fpDiffs)
		stC := stats.ComputeSummary(conDiffs)
		stT := stats.ComputeSummary(trDiffs)
		out = append(out, PolicyContrast{
			DataPolicy:        dp,
			PolicyCode:        config.DataPolicyNames[dp],
			MeanDiffRepeat:    stR.Mean,
			Ci95Lo:            stR.Ci95Lo,
			Ci95Hi:            stR.Ci95Hi,
			MeanDiffFalsePos:  stF.Mean,
			MeanDiffConsensus: stC.Mean,
			MeanDiffTransfer:  stT.Mean,
			SentinelsImproved: improved,
		})
	}
	return out
}

func FormatPolicyContrastsCSV(rows []PolicyContrast) string {
	var sb strings.Builder
	sb.WriteString("data_policy,policy_code,mean_diff_repeat,ci95_lo,ci95_hi,mean_diff_fp,mean_diff_consensus,mean_diff_transfer,sentinels_improved\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d\n",
			r.DataPolicy, r.PolicyCode, r.MeanDiffRepeat, r.Ci95Lo, r.Ci95Hi,
			r.MeanDiffFalsePos, r.MeanDiffConsensus, r.MeanDiffTransfer, r.SentinelsImproved))
	}
	return sb.String()
}
