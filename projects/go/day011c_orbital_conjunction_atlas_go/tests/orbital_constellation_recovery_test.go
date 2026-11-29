package tests

import (
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/constellation"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/maneuver"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/recovery"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/risk"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

func TestConstellationTopologyAndSlotRecovery(t *testing.T) {
	reg := registry.BuildCanonicalRegistry()
	shells := constellation.AnalyzeShellTopologies(&reg)
	if len(shells) != config.NumEcosystems {
		t.Fatalf("expected %d shells, got %d", config.NumEcosystems, len(shells))
	}
	for _, s := range shells {
		if s.SpacecraftCount != config.EntitiesPerEco {
			t.Fatalf("shell %s count=%d, want %d", s.EcoCode, s.SpacecraftCount, config.EntitiesPerEco)
		}
		if s.PhaseSpacingDeg <= 0 {
			t.Fatalf("shell %s phase spacing <= 0", s.EcoCode)
		}
	}
	if !strings.Contains(constellation.FormatShellTopologiesCSV(shells), "E8_GEO_OPS") {
		t.Fatalf("missing E8_GEO_OPS in shell topologies CSV")
	}

	design := scenario.BuildFactorialJobs(true)
	if len(design) != 256 {
		t.Fatalf("expected 256 small scenarios, got %d", len(design))
	}

	var scratch sim.SimScratch
	results := make([]sim.ScenarioResult, 0, 32)
	for i := 0; i < 32; i++ {
		results = append(results, sim.SimulateScenario(design[i], &reg, &scratch, nil))
	}
	rec := recovery.SummarizeSlotRecovery(results)
	if len(rec) != config.NumCoordPolicies*config.NumFuelBudgets {
		t.Fatalf("expected 16 recovery cells, got %d", len(rec))
	}
	if !strings.Contains(recovery.FormatSlotRecoveryCSV(rec), "CP3_FEDERATED_OPT") {
		t.Fatalf("missing CP3_FEDERATED_OPT in recovery CSV")
	}
}

func TestRiskAssessmentsAndManeuverPolicies(t *testing.T) {
	closeHit := risk.AssessConjunctionRisk(500, 4000, 1000)
	if !closeHit.AboveThreshold || closeHit.RiskProbFp <= 0 {
		t.Fatalf("expected close encounter to trigger threshold: %+v", closeHit)
	}
	farPass := risk.AssessConjunctionRisk(90000, 4000, 1000)
	if farPass.AboveThreshold || farPass.RiskProbFp != 0 {
		t.Fatalf("expected far encounter to have zero risk: %+v", farPass)
	}
	if !strings.Contains(risk.FormatRiskThresholdsCSV(), "weather_regime") {
		t.Fatalf("unexpected risk thresholds CSV header")
	}

	z := maneuver.EvaluateManeuver(5000, 400, 8000, 3, true)
	if z.Executed || z.Denied || z.FuelUsedFp != 0 {
		t.Fatalf("zero-ctrl maneuver should do nothing: %+v", z)
	}
	denied := maneuver.EvaluateManeuver(100, 400, 8000, 2, false)
	if !denied.Denied || denied.Executed {
		t.Fatalf("insufficient fuel should deny maneuver: %+v", denied)
	}
	uncoord := maneuver.EvaluateManeuver(5000, 400, 8000, 0, false)
	fed := maneuver.EvaluateManeuver(5000, 400, 8000, 3, false)
	if !fed.Executed || fed.FuelUsedFp >= uncoord.FuelUsedFp || fed.PostCamRiskFp >= uncoord.PostCamRiskFp {
		t.Fatalf("federated policy should outperform uncoordinated: uncoord=%+v fed=%+v", uncoord, fed)
	}
}

func TestParallelWorkerParitySmallBatch(t *testing.T) {
	jobs := scenario.BuildFactorialJobs(true)[:32]
	r1 := scenario.RunFactorial(jobs, 1)
	r4 := scenario.RunFactorial(jobs, 4)
	if len(r1) != len(r4) {
		t.Fatalf("worker parity length mismatch: %d vs %d", len(r1), len(r4))
	}
	for i := range r1 {
		if r1[i].InteractionDigest != r4[i].InteractionDigest || r1[i].PostCamRiskFp != r4[i].PostCamRiskFp {
			t.Fatalf("scenario %d mismatch between 1 and 4 workers", i)
		}
	}
}
