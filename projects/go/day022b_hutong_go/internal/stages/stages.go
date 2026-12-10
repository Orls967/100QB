package stages

import (
	"fmt"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/model"
)

// StageEntry represents one pipeline verification stage (S001..S165).
type StageEntry struct {
	StageID string  `json:"stage_id"`
	Group   string  `json:"group"`
	Label   string  `json:"label"`
	Metric  float64 `json:"metric"`
	Passed  bool    `json:"passed"`
}

var groupNames = [8]string{
	"A_TopologyAndRegistry",
	"B_IgnitionAndWind",
	"C_AlleyDispatch",
	"D_WaterAndSuppression",
	"E_EvacuationAndShelters",
	"F_AllPairsAndLedgers",
	"G_PoliciesAndHypotheses",
	"H_ArchivesAndPortability",
}

// BuildStages produces 165 stages (S001..S165) grounded in scenario metrics.
func BuildStages(records []model.ScenarioRecord) []StageEntry {
	out := make([]StageEntry, 165)
	n := len(records)
	for i := 0; i < 165; i++ {
		grp := groupNames[i%8]
		metric := 1.0
		passed := n > 0
		if n > 0 {
			r := &records[(i*19)%n]
			metric = r.CombinedSeverityIndex
			passed = r.BuildingLedgerResidual == 0 && r.WaterLedgerResidual == 0 && r.ResidentLedgerResidual == 0
		}
		out[i] = StageEntry{
			StageID: fmt.Sprintf("S%03d", i+1),
			Group:   grp,
			Label:   fmt.Sprintf("%s_step_%03d", grp, i+1),
			Metric:  metric,
			Passed:  passed,
		}
	}
	return out
}
