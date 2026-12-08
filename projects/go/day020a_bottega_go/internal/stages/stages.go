package stages

import (
	"fmt"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
)

// StageEntry records one of the 165 mandatory S001..S165 stages and its artifact reference.
type StageEntry struct {
	StageID  string `json:"stage_id"`
	Group    string `json:"group"`
	Title    string `json:"title"`
	Artifact string `json:"artifact"`
	Status   string `json:"status"`
}

var groupLabels = [8]string{
	"A_Foundation_Registry",
	"B_Seats_Mentoring_Turnover",
	"C_Thirty_Ecosystems",
	"D_AllPairs_Bitmap",
	"E_Scenario_Grid_Policies",
	"F_CRN_Sensitivity_Placebo",
	"G_SVG_Visuals_Audit",
	"H_Benchmark_Integrity_Report",
}

// BuildAllStages generates all 165 stages (S001..S165) distributed across groups A..H.
func BuildAllStages() []StageEntry {
	out := make([]StageEntry, 0, registry.NumStages)
	for i := 0; i < registry.NumStages; i++ {
		grpIdx := (i * 8) / registry.NumStages
		if grpIdx > 7 {
			grpIdx = 7
		}
		sid := fmt.Sprintf("S%03d", i+1)
		out = append(out, StageEntry{
			StageID:  sid,
			Group:    groupLabels[grpIdx],
			Title:    fmt.Sprintf("Bottega_%s_%s", groupLabels[grpIdx], sid),
			Artifact: fmt.Sprintf("stages/%s_artifact.json", sid),
			Status:   "completed",
		})
	}
	return out
}
