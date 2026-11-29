package crn

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/stats"
)

type PolicyContrast struct {
	CoordPolicy     int
	PolicyCode      string
	MeanDiffPostCam float64
	Ci95Lo          float64
	Ci95Hi          float64
	MeanDiffFuel    float64
	MeanDiffAvail   float64
}

func AnalyzeCrnContrasts(sentinels []scenario.SentinelDef, records []scenario.CrnRecord, reps int) []PolicyContrast {
	out := make([]PolicyContrast, 0, config.NumCoordPolicies-1)
	n := len(sentinels) * reps
	postDiffs := make([]float64, n)
	fuelDiffs := make([]float64, n)
	availDiffs := make([]float64, n)

	for cp := 1; cp < config.NumCoordPolicies; cp++ {
		k := 0
		for si := range sentinels {
			for r := 0; r < reps; r++ {
				idx0 := (si*reps + r) * config.NumCoordPolicies
				idxp := idx0 + cp
				postDiffs[k] = float64(records[idxp].PostCamFp-records[idx0].PostCamFp) / float64(config.FpScale)
				fuelDiffs[k] = float64(records[idxp].FuelFp-records[idx0].FuelFp) / float64(config.FpScale)
				availDiffs[k] = float64(records[idxp].NavAvailFp-records[idx0].NavAvailFp) / float64(config.FpScale)
				k++
			}
		}
		stP := stats.ComputeSummary(postDiffs)
		stF := stats.ComputeSummary(fuelDiffs)
		stA := stats.ComputeSummary(availDiffs)
		out = append(out, PolicyContrast{
			CoordPolicy:     cp,
			PolicyCode:      config.CoordPolicyNames[cp],
			MeanDiffPostCam: stP.Mean,
			Ci95Lo:          stP.Ci95Lo,
			Ci95Hi:          stP.Ci95Hi,
			MeanDiffFuel:    stF.Mean,
			MeanDiffAvail:   stA.Mean,
		})
	}
	return out
}

func FormatPolicyContrastsCSV(rows []PolicyContrast) string {
	var sb strings.Builder
	sb.WriteString("coord_policy,policy_code,mean_diff_postcam,ci95_lo,ci95_hi,mean_diff_fuel,mean_diff_nav_avail\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%d,%s,%.4f,%.4f,%.4f,%.4f,%.4f\n",
			r.CoordPolicy, r.PolicyCode, r.MeanDiffPostCam, r.Ci95Lo, r.Ci95Hi, r.MeanDiffFuel, r.MeanDiffAvail))
	}
	return sb.String()
}
