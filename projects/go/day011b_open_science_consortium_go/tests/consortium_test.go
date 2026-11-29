package tests

import (
	"testing"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/benchmark"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/interaction"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/scenario"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/selftest"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/svg"
)

func TestRegistryAndEntities(t *testing.T) {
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
	if len(seenIDs) != config.NumEntities {
		t.Fatalf("expected %d entities, got %d", config.NumEntities, len(seenIDs))
	}
	if len(seenRoles) != config.NumRoles {
		t.Fatalf("expected %d roles used, got %d", config.NumRoles, len(seenRoles))
	}
}

func TestAllPairs112560AndDeterminism(t *testing.T) {
	reg := &registry.CanonicalRegistry
	var scratch sim.SimScratch
	p := sim.ScenarioParams{
		ScNum: 7, ScenarioID: "test_7", Challenge: 3, NoiseRegime: 2,
		FundingDist: 2, ReviewerLoad: 1, DataPolicy: 2, ReplBudget: 1, CoordIncent: 2, Seed: 0x11B7,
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
	if r1.InteractionDigest != r2.InteractionDigest || r1.RepeatabilityFp != r2.RepeatabilityFp {
		t.Fatalf("determinism failed")
	}
}

func TestWorkerParity1248(t *testing.T) {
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
		if w1[i].ObservedPairs != config.DirectedPairs || w1[i].MissingPairs != 0 || w1[i].SelfPairs != 0 {
			t.Fatalf("missing pairs at %d", i)
		}
	}
	reps := benchmark.ComputeEcosystemBenchmarks(w4)
	for _, rep := range reps {
		if !rep.NonConstant {
			t.Fatalf("ecosystem %s benchmark is constant", rep.Code)
		}
	}
}

func TestSelftestAndSVG(t *testing.T) {
	st, err := selftest.RunSelftest()
	if err != nil || !st.AllOK {
		t.Fatalf("selftest failed: %v", err)
	}
	if rng.FpMul(5000, 5000) != 2500 || rng.FmtFp4(12345) != "1.2345" {
		t.Fatalf("fixed point failed")
	}
	bar := svg.RenderBarSVG("Test", "Sub", "Y", []svg.BarItem{{Label: "A", Value: 1.5, Color: "#2563eb"}})
	if !svg.ValidateSVGXML(bar) {
		t.Fatalf("invalid bar svg")
	}
}
