package integrity

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type IntegrityAuditSummary struct {
	DataPolicy       int
	PolicyCode       string
	Count            int
	MeanFalsePos     float64
	HighFpScenarios  int
	LowRepeatCount   int
	MeanConsensusLag float64
}

func AuditConsortiumIntegrity(results []sim.ScenarioResult) []IntegrityAuditSummary {
	out := make([]IntegrityAuditSummary, config.NumDataPolicies)
	for dp := 0; dp < config.NumDataPolicies; dp++ {
		var fpSum, conSum float64
		var highFp, lowRep, cnt int
		for i := range results {
			r := &results[i]
			if r.DataPolicy == dp {
				fp := float64(r.FalsePositiveFp) / float64(config.FpScale)
				rp := float64(r.RepeatabilityFp) / float64(config.FpScale)
				fpSum += fp
				conSum += float64(r.ConsensusStepFp) / float64(config.FpScale)
				if fp > 0.15 {
					highFp++
				}
				if rp < 0.50 {
					lowRep++
				}
				cnt++
			}
		}
		d := float64(cnt)
		if d == 0 {
			d = 1
		}
		out[dp] = IntegrityAuditSummary{
			DataPolicy:       dp,
			PolicyCode:       config.DataPolicyNames[dp],
			Count:            cnt,
			MeanFalsePos:     fpSum / d,
			HighFpScenarios:  highFp,
			LowRepeatCount:   lowRep,
			MeanConsensusLag: conSum / d,
		}
	}
	return out
}

func FormatIntegrityAuditCSV(rows []IntegrityAuditSummary) string {
	var sb strings.Builder
	sb.WriteString("data_policy,policy_code,count,mean_fp,high_fp_scenarios,low_repeat_count,mean_consensus_lag\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%.4f,%d,%d,%.4f\n",
			r.DataPolicy, r.PolicyCode, r.Count, r.MeanFalsePos, r.HighFpScenarios, r.LowRepeatCount, r.MeanConsensusLag))
	}
	return sb.String()
}
