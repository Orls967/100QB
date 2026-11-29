package weather

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

type WeatherImpactSummary struct {
	WeatherID      int
	Code           string
	Count          int
	MeanVleoDecay  float64
	MeanHeoRepeat  float64
	MeanMissDistKm float64
}

func SummarizeWeatherImpacts(results []sim.ScenarioResult) []WeatherImpactSummary {
	out := make([]WeatherImpactSummary, config.NumWeatherReg)
	for w := 0; w < config.NumWeatherReg; w++ {
		var dSum, hSum, mSum float64
		cnt := 0
		for i := range results {
			r := &results[i]
			if r.WeatherReg == w {
				dSum += float64(r.E0DecayPenaltyFp) / float64(config.FpScale)
				hSum += float64(r.E10HeoRepeatEncFp) / float64(config.FpScale)
				mSum += float64(r.MeanMissDistKmFp) / float64(config.FpScale)
				cnt++
			}
		}
		d := float64(cnt)
		if d == 0 {
			d = 1
		}
		out[w] = WeatherImpactSummary{
			WeatherID:      w,
			Code:           config.WeatherNames[w],
			Count:          cnt,
			MeanVleoDecay:  dSum / d,
			MeanHeoRepeat:  hSum / d,
			MeanMissDistKm: mSum / d,
		}
	}
	return out
}

func FormatWeatherImpactsCSV(rows []WeatherImpactSummary) string {
	var sb strings.Builder
	sb.WriteString("weather_id,code,count,mean_vleo_decay,mean_heo_repeat,mean_miss_km\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%.4f,%.4f,%.4f\n",
			r.WeatherID, r.Code, r.Count, r.MeanVleoDecay, r.MeanHeoRepeat, r.MeanMissDistKm))
	}
	return sb.String()
}
