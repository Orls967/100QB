package ecosystems

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

// EcoProfileCell holds the aggregated primary metric for one (ecosystem, encounter_profile) cell.
type EcoProfileCell struct {
	EcoID      int
	EcoCode    string
	EncProfile int
	EncCode    string
	Count      int
	MeanMetric int64
	MeanRiskFp int64
}

func extractEcoMetric(r *sim.ScenarioResult, ecoID int) int64 {
	switch ecoID {
	case 0:
		return r.E0DecayPenaltyFp
	case 1:
		return r.E1EqEncounterFp
	case 2:
		return r.E2PolarCrossRiskFp
	case 3:
		return r.E3SsoManeuverRateFp
	case 4:
		return r.E4PlaneCrossFreqFp
	case 5:
		return r.E5TransferRiskFp
	case 6:
		return r.E6MeoCoordCostFp
	case 7:
		return r.E7NavServiceAvailFp
	case 8:
		return r.E8GeoSlotConflictFp
	case 9:
		return r.E9DisposalCompFp
	case 10:
		return r.E10HeoRepeatEncFp
	case 11:
		return r.E11ServicingEffFp
	default:
		return 0
	}
}

// ComputeEcoProfileSuite computes the 12 x 8 = 96 ecosystem x encounter profile breakdown.
func ComputeEcoProfileSuite(results []sim.ScenarioResult) []EcoProfileCell {
	cells := make([]EcoProfileCell, config.NumEcosystems*config.NumEncProfiles)
	var sumMetric [config.NumEcosystems][config.NumEncProfiles]int64
	var sumRisk [config.NumEcosystems][config.NumEncProfiles]int64
	var counts [config.NumEcosystems][config.NumEncProfiles]int

	for i := range results {
		r := &results[i]
		ep := r.EncProfile
		if ep < 0 || ep >= config.NumEncProfiles {
			continue
		}
		for e := 0; e < config.NumEcosystems; e++ {
			counts[e][ep]++
			sumMetric[e][ep] += extractEcoMetric(r, e)
			sumRisk[e][ep] += r.PostCamRiskFp
		}
	}

	idx := 0
	for e := 0; e < config.NumEcosystems; e++ {
		for ep := 0; ep < config.NumEncProfiles; ep++ {
			c := counts[e][ep]
			meanM := int64(0)
			meanR := int64(0)
			if c > 0 {
				meanM = sumMetric[e][ep] / int64(c)
				meanR = sumRisk[e][ep] / int64(c)
			}
			cells[idx] = EcoProfileCell{
				EcoID:      e,
				EcoCode:    config.Ecosystems[e].Code,
				EncProfile: ep,
				EncCode:    config.EncProfiles[ep].Code,
				Count:      c,
				MeanMetric: meanM,
				MeanRiskFp: meanR,
			}
			idx++
		}
	}
	return cells
}

// FormatEcoProfileSuiteCSV exports the 12x8 ecosystem-profile suite as CSV.
func FormatEcoProfileSuiteCSV(cells []EcoProfileCell) string {
	var sb strings.Builder
	sb.WriteString("eco_id,eco_code,enc_profile,enc_code,count,mean_primary_metric_fp,mean_post_cam_risk_fp\n")
	for _, c := range cells {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%s,%d,%d,%d\n",
			c.EcoID, c.EcoCode, c.EncProfile, c.EncCode, c.Count, c.MeanMetric, c.MeanRiskFp))
	}
	return sb.String()
}
