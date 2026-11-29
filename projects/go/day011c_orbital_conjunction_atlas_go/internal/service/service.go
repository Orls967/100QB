package service

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

type ServiceContinuitySummary struct {
	PolicyID        int
	PolicyCode      string
	Count           int
	MeanNavAvail    float64
	MeanGeoConflict float64
	MeanSvcConflict float64
	MeanServicing   float64
}

func SummarizeServiceContinuity(results []sim.ScenarioResult) []ServiceContinuitySummary {
	out := make([]ServiceContinuitySummary, config.NumCoordPolicies)
	for cp := 0; cp < config.NumCoordPolicies; cp++ {
		var nSum, gSum, sSum, svSum float64
		cnt := 0
		for i := range results {
			r := &results[i]
			if r.CoordPolicy == cp {
				nSum += float64(r.E7NavServiceAvailFp) / float64(config.FpScale)
				gSum += float64(r.E8GeoSlotConflictFp) / float64(config.FpScale)
				sSum += float64(r.ServiceConflicts)
				svSum += float64(r.E11ServicingEffFp) / float64(config.FpScale)
				cnt++
			}
		}
		d := float64(cnt)
		if d == 0 {
			d = 1
		}
		out[cp] = ServiceContinuitySummary{
			PolicyID:        cp,
			PolicyCode:      config.CoordPolicyNames[cp],
			Count:           cnt,
			MeanNavAvail:    nSum / d,
			MeanGeoConflict: gSum / d,
			MeanSvcConflict: sSum / d,
			MeanServicing:   svSum / d,
		}
	}
	return out
}

func FormatServiceContinuityCSV(rows []ServiceContinuitySummary) string {
	var sb strings.Builder
	sb.WriteString("policy_id,policy_code,count,mean_nav_avail,mean_geo_conflict,mean_svc_conflicts,mean_servicing_eff\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%.4f,%.4f,%.4f,%.4f\n",
			r.PolicyID, r.PolicyCode, r.Count, r.MeanNavAvail, r.MeanGeoConflict, r.MeanSvcConflict, r.MeanServicing))
	}
	return sb.String()
}
