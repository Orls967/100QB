package ecosystems

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type EcoChallengeBreakdown struct {
	EcosystemID int
	ChallengeID int
	MeanMetric  float64
	Count       int
}

func ComputeEcoChallengeBreakdown(results []sim.ScenarioResult) []EcoChallengeBreakdown {
	out := make([]EcoChallengeBreakdown, 0, config.NumEcosystems*config.NumChallenges)
	for e := 0; e < config.NumEcosystems; e++ {
		for ch := 0; ch < config.NumChallenges; ch++ {
			var sum float64
			cnt := 0
			for i := range results {
				r := &results[i]
				if r.Challenge == ch {
					switch e {
					case 0:
						sum += fpD(r.E0CalibErrorFp)
					case 1:
						sum += fpD(r.E1ObsCoverageFp)
					case 2:
						sum += fpD(r.E2DetectRecallFp)
					case 3:
						sum += fpD(r.E3TrialReproRateFp)
					case 4:
						sum += fpD(r.E4ParamEstErrorFp)
					case 5:
						sum += fpD(r.E5ModelReproRateFp)
					case 6:
						sum += fpD(r.E6PropReplRateFp)
					case 7:
						sum += fpD(r.E7LeakageDetectFp)
					case 8:
						sum += fpD(r.E8ConsensusStepFp)
					}
					cnt++
				}
			}
			d := float64(cnt)
			if d == 0 {
				d = 1
			}
			out = append(out, EcoChallengeBreakdown{
				EcosystemID: e,
				ChallengeID: ch,
				MeanMetric:  sum / d,
				Count:       cnt,
			})
		}
	}
	return out
}

func FormatEcoChallengeBreakdownCSV(rows []EcoChallengeBreakdown) string {
	var sb strings.Builder
	sb.WriteString("ecosystem_id,ecosystem_code,challenge_id,challenge_code,mean_metric,count\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%s,%.4f,%d\n",
			r.EcosystemID, config.Ecosystems[r.EcosystemID].Code,
			r.ChallengeID, config.Challenges[r.ChallengeID].Code,
			r.MeanMetric, r.Count))
	}
	return sb.String()
}
