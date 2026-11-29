package evidence

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type ClaimAudit struct {
	ScenarioID      string
	TrueSignalFp    int64
	MethodQualityFp int64
	NoiseBiasFp     int64
	UpdatedBeliefFp int64
	WithinBounds    bool
}

func UpdateBeliefBounded(priorFp, evidenceQfp, noiseFp int64) int64 {
	signal := evidenceQfp - noiseFp/3
	delta := (signal - priorFp) / 4
	return rng.FpClamp(priorFp+delta, 0, config.FpScale)
}

func VerifyHandComputedFixtures() []ClaimAudit {
	fixtures := []struct {
		id     string
		truth  int64
		method int64
		noise  int64
		prior  int64
	}{
		{"FIX_PERFECT_EVIDENCE", 8500, 9500, 0, 5000},
		{"FIX_MODERATE_NOISE", 7200, 7600, 2600, 5000},
		{"FIX_SEVERE_NOISE", 6400, 6200, 6200, 5000},
		{"FIX_LOW_PRIOR_HIGH_Q", 8000, 9200, 1200, 2500},
	}
	out := make([]ClaimAudit, len(fixtures))
	for i, f := range fixtures {
		upd := UpdateBeliefBounded(f.prior, f.method, f.noise)
		ok := upd >= 0 && upd <= config.FpScale
		out[i] = ClaimAudit{
			ScenarioID:      f.id,
			TrueSignalFp:    f.truth,
			MethodQualityFp: f.method,
			NoiseBiasFp:     f.noise,
			UpdatedBeliefFp: upd,
			WithinBounds:    ok,
		}
	}
	return out
}

func FormatClaimAuditsCSV(rows []ClaimAudit) string {
	var sb strings.Builder
	sb.WriteString("fixture_id,true_signal,method_quality,noise_bias,updated_belief,within_bounds\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%s,%s,%s,%s,%s,%t\n",
			r.ScenarioID, rng.FmtFp4(r.TrueSignalFp), rng.FmtFp4(r.MethodQualityFp),
			rng.FmtFp4(r.NoiseBiasFp), rng.FmtFp4(r.UpdatedBeliefFp), r.WithinBounds))
	}
	return sb.String()
}

func SummarizeChallengeResults(results []sim.ScenarioResult) string {
	var sb strings.Builder
	sb.WriteString("challenge_id,code,count,mean_validated,mean_fp_rate,mean_repeatability,mean_replications\n")
	for ch := 0; ch < config.NumChallenges; ch++ {
		var valSum, repCount int
		var fpSum, repSum int64
		var cnt int64
		for i := range results {
			r := &results[i]
			if r.Challenge == ch {
				valSum += r.ValidatedClaims
				repCount += r.ReplicationsCount
				fpSum += r.FalsePositiveFp
				repSum += r.RepeatabilityFp
				cnt++
			}
		}
		if cnt == 0 {
			cnt = 1
		}
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%.2f,%s,%s,%.2f\n",
			ch, config.Challenges[ch].Code, cnt, float64(valSum)/float64(cnt),
			rng.FmtFp4(fpSum/cnt), rng.FmtFp4(repSum/cnt), float64(repCount)/float64(cnt)))
	}
	return sb.String()
}
