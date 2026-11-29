package peerreview

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type ReviewLoadProfile struct {
	LoadLevel       int
	Code            string
	MeanReviewDelay float64
	MeanMaxRoleLoad float64
	MeanRepeat      float64
	Count           int
}

func SummarizeReviewLoads(results []sim.ScenarioResult) []ReviewLoadProfile {
	out := make([]ReviewLoadProfile, config.NumReviewerLoads)
	for lv := 0; lv < config.NumReviewerLoads; lv++ {
		var dSum, lSum, rSum float64
		cnt := 0
		for i := range results {
			r := &results[i]
			if r.ReviewerLoad == lv {
				dSum += float64(r.ReviewDelayFp) / float64(config.FpScale)
				lSum += float64(r.MaxRoleLoadFp) / float64(config.FpScale)
				rSum += float64(r.RepeatabilityFp) / float64(config.FpScale)
				cnt++
			}
		}
		d := float64(cnt)
		if d == 0 {
			d = 1
		}
		out[lv] = ReviewLoadProfile{
			LoadLevel:       lv,
			Code:            config.ReviewerLoadNames[lv],
			MeanReviewDelay: dSum / d,
			MeanMaxRoleLoad: lSum / d,
			MeanRepeat:      rSum / d,
			Count:           cnt,
		}
	}
	return out
}

func FormatReviewLoadCSV(rows []ReviewLoadProfile) string {
	var sb strings.Builder
	sb.WriteString("load_level,code,count,mean_review_delay,mean_max_role_load,mean_repeatability\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%.4f,%.4f,%.4f\n",
			r.LoadLevel, r.Code, r.Count, r.MeanReviewDelay, r.MeanMaxRoleLoad, r.MeanRepeat))
	}
	return sb.String()
}

func ComputeReviewQueueDelay(loadLevel, coordIncent int) int64 {
	mult := [config.NumReviewerLoads]int64{7500, 10000, 13000, 16500}
	return rng.FpClamp(mult[loadLevel]*2-int64(coordIncent*1100), 1000, 40000)
}
