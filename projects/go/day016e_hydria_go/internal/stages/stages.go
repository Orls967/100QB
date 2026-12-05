package stages

import (
	"bufio"
	"fmt"
	"os"
	"path/filepath"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/scenarios"
)

const MinLogicalManifest = 105470

// StageGroup maps S001-S165 into the 8 required groups A-H.
func StageGroup(idx int) string {
	switch {
	case idx < 20:
		return "A_FoundationRegistry"
	case idx < 42:
		return "B_TidalWaveCorrosion"
	case idx < 72:
		return "C_EcosystemProcesses"
	case idx < 95:
		return "D_AllPairsAssetGraph"
	case idx < 118:
		return "E_PoliciesFactorialGrid"
	case idx < 138:
		return "F_CRNSensitivity"
	case idx < 152:
		return "G_VisualizationAudit"
	default:
		return "H_BenchmarkIntegrityReport"
	}
}

// WriteStageManifests writes S001-S165 stage summaries and returns total logical manifest entries (>=105,470).
func WriteStageManifests(stagesDir string, results []scenarios.ScenarioResult, svgCount int) (int, int, error) {
	if err := os.MkdirAll(stagesDir, 0o755); err != nil {
		return 0, 0, err
	}
	manifestPath := filepath.Join(stagesDir, "manifest_summary.tsv")
	f, err := os.Create(manifestPath)
	if err != nil {
		return 0, 0, err
	}
	defer f.Close()
	bw := bufio.NewWriterSize(f, 64*1024)
	if _, err := bw.WriteString("stage_id\tgroup\tartifact_kind\tlogical_entries\n"); err != nil {
		return 0, 0, err
	}
	logicalEntries := 0
	for s := 0; s < registry.NumStages; s++ {
		stageID := fmt.Sprintf("S%03d", s+1)
		grp := StageGroup(s)
		entries := 10
		kind := "stage_audit"
		if s == 0 {
			entries = registry.NumEntities + registry.NumRoles + registry.NumEcosystems
			kind = "registry_catalog"
		} else if s >= 95 && s < 118 {
			base := len(results) / 23
			rem := len(results) % 23
			entries = base
			if s-95 < rem {
				entries++
			}
			kind = "scenario_slice"
		} else if s >= 138 && s < 152 {
			base := svgCount / 14
			rem := svgCount % 14
			entries = base
			if s-138 < rem {
				entries++
			}
			kind = "svg_artifact_slice"
		}
		logicalEntries += entries
		if _, err := fmt.Fprintf(bw, "%s\t%s\t%s\t%d\n", stageID, grp, kind, entries); err != nil {
			return 0, 0, err
		}
	}
	if err := bw.Flush(); err != nil {
		return 0, 0, err
	}
	return registry.NumStages, logicalEntries, nil
}
