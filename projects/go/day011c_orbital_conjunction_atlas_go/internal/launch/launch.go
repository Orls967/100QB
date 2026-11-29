package launch

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

// ColaCorridorSummary tracks synthetic launch collision avoidance (COLA) and
// transfer-corridor risk across weather regimes.
type ColaCorridorSummary struct {
	WeatherReg         int
	WeatherCode        string
	Count              int
	MeanTransferRiskFp int64
	MeanPlaneCrossFp   int64
	MeanCoordTimeFp    int64
	WindowClearRateFp  int64
}

// SummarizeLaunchCola aggregates transfer-corridor and launch COLA metrics.
func SummarizeLaunchCola(results []sim.ScenarioResult) []ColaCorridorSummary {
	out := make([]ColaCorridorSummary, config.NumWeatherReg)
	for w := 0; w < config.NumWeatherReg; w++ {
		out[w] = ColaCorridorSummary{
			WeatherReg:  w,
			WeatherCode: config.WeatherNames[w],
		}
	}
	var sumXfer, sumCross, sumCoord, clearCnt [config.NumWeatherReg]int64
	for _, r := range results {
		w := r.WeatherReg
		if w < 0 || w >= config.NumWeatherReg {
			continue
		}
		out[w].Count++
		sumXfer[w] += r.E5TransferRiskFp
		sumCross[w] += r.E4PlaneCrossFreqFp
		sumCoord[w] += r.CoordTimeFp
		if r.ManeuversDenied == 0 && r.ServiceConflicts <= 8 {
			clearCnt[w]++
		}
	}
	for w := 0; w < config.NumWeatherReg; w++ {
		c := int64(out[w].Count)
		if c > 0 {
			out[w].MeanTransferRiskFp = sumXfer[w] / c
			out[w].MeanPlaneCrossFp = sumCross[w] / c
			out[w].MeanCoordTimeFp = sumCoord[w] / c
			out[w].WindowClearRateFp = (clearCnt[w] * config.FpScale) / c
		}
	}
	return out
}

// FormatLaunchColaCSV exports launch COLA corridor metrics as CSV.
func FormatLaunchColaCSV(items []ColaCorridorSummary) string {
	var sb strings.Builder
	sb.WriteString("weather_reg,weather_code,count,mean_transfer_risk_fp,mean_plane_cross_fp,mean_coord_time_fp,window_clear_rate_fp\n")
	for _, it := range items {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%d,%d\n",
			it.WeatherReg, it.WeatherCode, it.Count,
			it.MeanTransferRiskFp, it.MeanPlaneCrossFp,
			it.MeanCoordTimeFp, it.WindowClearRateFp))
	}
	return sb.String()
}
