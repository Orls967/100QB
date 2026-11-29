package tests

import (
	"testing"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/uncertainty"
)

func TestZeroThreatControlAndAllPairsInvariant(t *testing.T) {
	reg := registry.BuildCanonicalRegistry()
	var scratch sim.SimScratch
	res := sim.SimulateScenario(sim.ScenarioParams{
		ScNum:       0,
		ScenarioID:  "ZERO_CTRL",
		EncProfile:  0, // EP0_ZERO_MANEUVER_CTRL
		WeatherReg:  1,
		UncertLevel: 1,
		FuelBudget:  1,
		CoordPolicy: 2,
		TrafficMix:  0,
		Seed:        42,
	}, &reg, &scratch, nil)

	if res.ManeuversDone != 0 {
		t.Fatalf("zero-threat control executed %d maneuvers, want 0", res.ManeuversDone)
	}
	if res.ExpectedPairs != config.DirectedPairs || res.ObservedPairs != config.DirectedPairs {
		t.Fatalf("pairs mismatch: expected=%d observed=%d want=%d", res.ExpectedPairs, res.ObservedPairs, config.DirectedPairs)
	}
	if res.MissingPairs != 0 || res.SelfPairs != 0 {
		t.Fatalf("invalid pairs: missing=%d self=%d", res.MissingPairs, res.SelfPairs)
	}
}

func TestUncertaintyCovarianceRealism(t *testing.T) {
	for u := 0; u < config.NumUncertLevels; u++ {
		for w := 0; w < config.NumWeatherReg; w++ {
			cov := uncertainty.EvaluateCovariance(u, w, 50000)
			if !cov.RealismOK {
				t.Fatalf("covariance not PSD for u=%d w=%d", u, w)
			}
		}
	}
}
