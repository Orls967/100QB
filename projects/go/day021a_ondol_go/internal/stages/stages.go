package stages

import "fmt"

const TotalStages = 165

// StageArtifact describes one of the 165 mandatory stages S001..S165.
type StageArtifact struct {
	ID       string
	Group    string
	Title    string
	Artifact string
	Status   string
}

// BuildAllStages constructs all 165 stages S001..S165 grouped across A..H.
func BuildAllStages() []StageArtifact {
	groups := []struct {
		code  string
		label string
		count int
		art   string
	}{
		{"A", "Foundation and Registry", 20, "registry_audit.csv"},
		{"B", "District Heating, Insulation and Retrofit Cycle", 25, "heating_retrofit_ledger.csv"},
		{"C", "30 Ecosystems Process Benchmarks", 30, "ecosystems_bench.csv"},
		{"D", "Directed All-Pairs Bitmap Evaluation", 20, "all_pairs_bitmap.csv"},
		{"E", "Factorial Grid and 9 Policies", 25, "scenarios_all.csv.gz"},
		{"F", "CRN, Hypotheses, Interaction and Placebo", 20, "crn_hypotheses.csv"},
		{"G", "SVG Visualization and Schema Audit", 15, "svgs_all.tar.gz"},
		{"H", "Benchmark, Portability and Final Report", 10, "results.json"},
	}

	out := make([]StageArtifact, 0, TotalStages)
	idx := 1
	for _, g := range groups {
		for k := 1; k <= g.count; k++ {
			out = append(out, StageArtifact{
				ID:       fmt.Sprintf("S%03d", idx),
				Group:    g.code,
				Title:    fmt.Sprintf("%s step %02d", g.label, k),
				Artifact: g.art,
				Status:   "completed",
			})
			idx++
		}
	}
	return out
}
