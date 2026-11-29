package telemetry

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

// SensorNetworkProfile models synthetic ground/space-based tracking coverage
// for each of the 12 orbital ecosystems.
type SensorNetworkProfile struct {
	EcoID           int
	EcoCode         string
	RadarShareFp    int64
	OpticalShareFp  int64
	GnssShareFp     int64
	MeanLatencyStep int
	TrackQualityFp  int64
}

var NetworkProfiles12 = [config.NumEcosystems]SensorNetworkProfile{
	{0, "E0_VLEO_DRAG", 6500, 1000, 2500, 2, 8200},
	{1, "E1_LEO_EQUATORIAL", 5800, 1200, 3000, 2, 8600},
	{2, "E2_LEO_POLAR", 6200, 1400, 2400, 1, 8900},
	{3, "E3_LEO_SSO", 6000, 1500, 2500, 1, 9100},
	{4, "E4_LEO_MID_INC", 5900, 1300, 2800, 2, 8700},
	{5, "E5_LEO_TRANSFER", 5500, 1500, 3000, 3, 7900},
	{6, "E6_MEO_LOWER", 2500, 5500, 2000, 4, 8400},
	{7, "E7_MEO_NAV", 1500, 6000, 2500, 4, 9200},
	{8, "E8_GEO_OPS", 500, 8500, 1000, 5, 9300},
	{9, "E9_GEO_GRAVEYARD", 500, 8800, 700, 6, 8100},
	{10, "E10_HEO_ECCENTRIC", 3500, 5000, 1500, 4, 8000},
	{11, "E11_SERVICING_CORR", 4500, 2500, 3000, 1, 9400},
}

// TelemetryAuditRow summarizes tracking quality and coordination latency across
// weather regimes.
type TelemetryAuditRow struct {
	WeatherReg        int
	WeatherCode       string
	Count             int
	MeanCoordTimeFp   int64
	MeanTrackQualFp   int64
	DegradedTrackRate int64
}

// SummarizeTelemetry computes tracking quality and latency by weather regime.
func SummarizeTelemetry(results []sim.ScenarioResult) []TelemetryAuditRow {
	rows := make([]TelemetryAuditRow, config.NumWeatherReg)
	for w := 0; w < config.NumWeatherReg; w++ {
		rows[w] = TelemetryAuditRow{
			WeatherReg:  w,
			WeatherCode: config.WeatherNames[w],
		}
	}
	var sumCoord, degradedCnt [config.NumWeatherReg]int64
	var baseQual int64
	for _, p := range NetworkProfiles12 {
		baseQual += p.TrackQualityFp
	}
	baseQual /= config.NumEcosystems

	for _, r := range results {
		w := r.WeatherReg
		if w < 0 || w >= config.NumWeatherReg {
			continue
		}
		rows[w].Count++
		sumCoord[w] += r.CoordTimeFp
		if r.UncertLevel >= 2 || r.WeatherReg >= 3 {
			degradedCnt[w]++
		}
	}
	for w := 0; w < config.NumWeatherReg; w++ {
		c := int64(rows[w].Count)
		if c > 0 {
			rows[w].MeanCoordTimeFp = sumCoord[w] / c
			rows[w].MeanTrackQualFp = baseQual - int64(w*350)
			rows[w].DegradedTrackRate = (degradedCnt[w] * config.FpScale) / c
		}
	}
	return rows
}

// FormatNetworkProfilesCSV formats the 12 sensor network profiles as CSV.
func FormatNetworkProfilesCSV() string {
	var sb strings.Builder
	sb.WriteString("eco_id,eco_code,radar_share_fp,optical_share_fp,gnss_share_fp,mean_latency_step,track_quality_fp\n")
	for _, p := range NetworkProfiles12 {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%d,%d\n",
			p.EcoID, p.EcoCode, p.RadarShareFp, p.OpticalShareFp, p.GnssShareFp, p.MeanLatencyStep, p.TrackQualityFp))
	}
	return sb.String()
}

// FormatTelemetryAuditCSV formats weather-stratified telemetry audit rows as CSV.
func FormatTelemetryAuditCSV(rows []TelemetryAuditRow) string {
	var sb strings.Builder
	sb.WriteString("weather_reg,weather_code,count,mean_coord_time_fp,mean_track_qual_fp,degraded_track_rate_fp\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%d\n",
			r.WeatherReg, r.WeatherCode, r.Count, r.MeanCoordTimeFp, r.MeanTrackQualFp, r.DegradedTrackRate))
	}
	return sb.String()
}
