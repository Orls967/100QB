package tests

import (
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/audit"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/benchmark"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/catalog"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/crn"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/maneuver"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/orbit"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/risk"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/selftest"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/svg"
)

func TestRegistry432And136Roles(t *testing.T) {
	reg := &registry.CanonicalRegistry
	if err := reg.Validate(); err != nil {
		t.Fatalf("registry validation failed: %v", err)
	}
	seenIDs := make(map[string]bool)
	seenRoles := make(map[int]bool)
	for _, e := range reg.Entities {
		if seenIDs[e.EntityID] {
			t.Fatalf("duplicate entity id: %s", e.EntityID)
		}
		seenIDs[e.EntityID] = true
		seenRoles[e.RoleID] = true
	}
	if len(seenIDs) != config.NumEntities || len(seenRoles) != config.NumRoles {
		t.Fatalf("count mismatch: entities=%d roles=%d", len(seenIDs), len(seenRoles))
	}
	if !strings.Contains(catalog.FormatFamilyCharters17CSV(), "F16") {
		t.Fatalf("missing F16 family charter")
	}
}

func TestAllPairs186192AndDeterminism(t *testing.T) {
	reg := &registry.CanonicalRegistry
	var scratch sim.SimScratch
	p := sim.ScenarioParams{
		ScNum: 7, ScenarioID: "test_7", EncProfile: 3, WeatherReg: 2,
		UncertLevel: 1, FuelBudget: 2, CoordPolicy: 2, TrafficMix: 5, Seed: 0x11C7,
	}
	trace := make([]interaction.InteractionEvent, 0, config.DirectedPairs)
	r1 := sim.SimulateScenario(p, reg, &scratch, &trace)
	r2 := sim.SimulateScenario(p, reg, &scratch, nil)
	if r1.ExpectedPairs != config.DirectedPairs || r1.ObservedPairs != config.DirectedPairs || r1.MissingPairs != 0 || r1.SelfPairs != 0 {
		t.Fatalf("all-pairs mismatch: %+v", r1)
	}
	if len(trace) != config.DirectedPairs {
		t.Fatalf("trace len %d != %d", len(trace), config.DirectedPairs)
	}
	if r1.InteractionDigest != r2.InteractionDigest || r1.FuelUsedFp != r2.FuelUsedFp {
		t.Fatalf("determinism failed")
	}
}

func TestWorkerParity1248AndEcosystems(t *testing.T) {
	jobs := scenario.BuildFactorialJobs(true)
	if len(jobs) != 256 {
		t.Fatalf("expected 256 small jobs, got %d", len(jobs))
	}
	w1 := scenario.RunFactorial(jobs, 1)
	w2 := scenario.RunFactorial(jobs, 2)
	w4 := scenario.RunFactorial(jobs, 4)
	w8 := scenario.RunFactorial(jobs, 8)
	for i := range jobs {
		if w1[i].InteractionDigest != w2[i].InteractionDigest ||
			w1[i].InteractionDigest != w4[i].InteractionDigest ||
			w1[i].InteractionDigest != w8[i].InteractionDigest {
			t.Fatalf("worker parity mismatch at %d", i)
		}
	}
	reps := benchmark.ComputeEcosystemBenchmarks(w4)
	for _, rep := range reps {
		if !rep.NonConstant {
			t.Fatalf("ecosystem %s benchmark is constant", rep.Code)
		}
	}
	diag := ecosystems.ComputeAllDiagnostics(w4)
	if len(diag) != config.NumEcosystems {
		t.Fatalf("diag len %d != %d", len(diag), config.NumEcosystems)
	}
	inv := audit.VerifyScenarioInvariants(w4)
	if !inv.AllPassed {
		t.Fatalf("invariants failed: %+v", inv)
	}
}

func TestOrbitFixturesRiskManeuverCrnAndSVG(t *testing.T) {
	st, err := selftest.RunSelftest()
	if err != nil || !st.AllOK {
		t.Fatalf("selftest failed: %v", err)
	}
	for _, f := range orbit.VerifyOrbitFixtures() {
		if !f.Passed {
			t.Fatalf("orbit fixture failed: %s", f.FixtureID)
		}
	}
	ra := risk.AssessConjunctionRisk(5000, 10000, 4000)
	if !ra.AboveThreshold || ra.RiskProbFp <= 0 {
		t.Fatalf("risk assessment failed: %+v", ra)
	}
	dec := maneuver.EvaluateManeuver(1000, 300, 8000, 3, false)
	if !dec.Executed || dec.FuelUsedFp <= 0 {
		t.Fatalf("maneuver decision failed: %+v", dec)
	}
	sent := scenario.BuildSentinels32()
	recs := scenario.RunCrnEnsemble(sent, 4, 4)
	contrasts := crn.AnalyzeCrnContrasts(sent, recs, 4)
	if len(contrasts) != config.NumCoordPolicies-1 {
		t.Fatalf("contrasts len %d", len(contrasts))
	}
	if !svg.ValidateSVGXML(svg.RenderBarSVG("T", "S", "Y", []svg.BarItem{{Label: "A", Value: 1, Color: "#2563eb"}})) {
		t.Fatalf("bar svg invalid")
	}
}
