package traffic

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

type TrafficMixSummary struct {
	MixID          int
	Count          int
	MeanEncounters float64
	MeanManeuvers  float64
	MeanCoordTime  float64
	MeanRisk       float64
}

func SummarizeTrafficMixes(results []sim.ScenarioResult) []TrafficMixSummary {
	out := make([]TrafficMixSummary, config.NumTrafficMixes)
	for tm := 0; tm < config.NumTrafficMixes; tm++ {
		var eSum, mSum, cSum, rSum float64
		cnt := 0
		for i := range results {
			r := &results[i]
			if r.TrafficMix == tm {
				eSum += float64(r.EncountersAboveThresh)
				mSum += float64(r.ManeuversDone)
				cSum += float64(r.CoordTimeFp) / float64(config.FpScale)
				rSum += float64(r.AccumulatedRiskFp) / float64(config.FpScale)
				cnt++
			}
		}
		d := float64(cnt)
		if d == 0 {
			d = 1
		}
		out[tm] = TrafficMixSummary{
			MixID:          tm,
			Count:          cnt,
			MeanEncounters: eSum / d,
			MeanManeuvers:  mSum / d,
			MeanCoordTime:  cSum / d,
			MeanRisk:       rSum / d,
		}
	}
	return out
}

func FormatTrafficMixesCSV(rows []TrafficMixSummary) string {
	var sb strings.Builder
	sb.WriteString("traffic_mix,count,mean_encounters,mean_maneuvers,mean_coord_time,mean_risk\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%d,%.4f,%.4f,%.4f,%.4f\n",
			r.MixID, r.Count, r.MeanEncounters, r.MeanManeuvers, r.MeanCoordTime, r.MeanRisk))
	}
	return sb.String()
}
