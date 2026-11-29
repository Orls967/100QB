package tests

import (
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/audit"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/benchmark"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/catalog"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/ioctx"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/stages"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/svg"
)

func TestScenarioInvariantsAndEcoProfiles(t *testing.T) {
	jobs := scenario.BuildFactorialJobs(true)
	res := scenario.RunFactorial(jobs, 4)

	inv := audit.VerifyScenarioInvariants(res)
	if !inv.AllPassed || inv.CheckedScenarios != len(res) {
		t.Fatalf("invariant check failed: %+v", inv)
	}

	comp := ecosystems.EvaluateEcoProfileCompliance(res)
	if !strings.Contains(comp, "E0_CLIMATE_SYSTEMS") || !strings.Contains(comp, "E8_DISASTER_RESILIENCE") {
		t.Fatalf("eco profile compliance csv missing ecosystems")
	}

	fix := benchmark.RunEcosystemFixtures(&registry.CanonicalRegistry)
	if len(fix) != config.NumEcosystems {
		t.Fatalf("fixture len %d != %d", len(fix), config.NumEcosystems)
	}
	fcsv := benchmark.FormatEcoFixturesCSV(fix)
	if !strings.Contains(fcsv, "FIX_E0") || !strings.Contains(fcsv, "FIX_E8") {
		t.Fatalf("fixture csv missing entries")
	}

	line := svg.RenderLineSVG("L", "S", "X", "Y", [][]float64{{1, 2, 3}}, []string{"A"}, []string{"#2563eb"})
	if !svg.ValidateSVGXML(line) {
		t.Fatalf("line svg invalid")
	}
	mat := svg.RenderMatrixSVG("M", "S", []string{"R0"}, []string{"C0"}, [][]float64{{1.0}})
	if !svg.ValidateSVGXML(mat) {
		t.Fatalf("matrix svg invalid")
	}
	forp := svg.RenderForestSVG("F", "S", "X", []svg.ForestPoint{{Label: "P1", Mean: 0.1, Lo: 0.05, Hi: 0.15}})
	if !svg.ValidateSVGXML(forp) {
		t.Fatalf("forest svg invalid")
	}

	var scratch sim.SimScratch
	p := sim.ScenarioParams{ScNum: 0, ScenarioID: "zero", Challenge: 0, NoiseRegime: 0, FundingDist: 2, ReviewerLoad: 1, DataPolicy: 2, ReplBudget: 1, CoordIncent: 2, Seed: 1}
	r := sim.SimulateScenario(p, &registry.CanonicalRegistry, &scratch, nil)
	if r.ObservedPairs != config.DirectedPairs || r.E0CalibErrorFp != 0 || r.E4ParamEstErrorFp != 0 {
		t.Fatalf("zero control invariant failed: %+v", r)
	}
	if interaction.InteractionTypeName(interaction.TypeConsensusSync) != "CONSENSUS_SYNC" {
		t.Fatalf("interaction type name mismatch")
	}
	if !strings.Contains(catalog.FormatFamilyChartersCSV(), "F12") {
		t.Fatalf("family charters csv missing F12")
	}
	if len(stages.CanonicalStages64) != 64 {
		t.Fatalf("expected 64 stages, got %d", len(stages.CanonicalStages64))
	}
	seenSt := make(map[string]bool)
	for _, st := range stages.CanonicalStages64 {
		if seenSt[st.ID] || st.Group == "" || st.Title == "" {
			t.Fatalf("invalid stage spec: %+v", st)
		}
		seenSt[st.ID] = true
	}
	mcsv := stages.FormatStageManifestCSV([]ioctx.StageMeta{{ID: "S01", Name: "config", ElapsedSec: 0.001, Files: 1}})
	if !strings.Contains(mcsv, "S01,A,config") {
		t.Fatalf("stage manifest csv failed: %s", mcsv)
	}
}
