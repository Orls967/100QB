package tests

import (
	"strings"
	"testing"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/audit"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/conjunction"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/ephemeris"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/orbit"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/policy"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rng"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/stats"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/svg"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/telemetry"
)

func TestTelemetryConjunctionPolicyEphemerisAndAudit(t *testing.T) {
	reg := registry.BuildCanonicalRegistry()
	var scratch sim.SimScratch
	results := make([]sim.ScenarioResult, 0, 32)
	for i := 0; i < 32; i++ {
		params := sim.ScenarioParams{
			ScNum:       i,
			ScenarioID:  "SUB_TEST",
			EncProfile:  i % config.NumEncProfiles,
			WeatherReg:  i % config.NumWeatherReg,
			UncertLevel: i % config.NumUncertLevels,
			FuelBudget:  i % config.NumFuelBudgets,
			CoordPolicy: i % config.NumCoordPolicies,
			TrafficMix:  i % config.NumTrafficMixes,
			Seed:        uint64(777 + i),
		}
		results = append(results, sim.SimulateScenario(params, &reg, &scratch, nil))
	}

	telRows := telemetry.SummarizeTelemetry(results)
	if len(telRows) != config.NumWeatherReg {
		t.Fatalf("expected %d telemetry rows, got %d", config.NumWeatherReg, len(telRows))
	}
	if !strings.Contains(telemetry.FormatNetworkProfilesCSV(), "E11_SERVICING_CORR") {
		t.Fatalf("missing E11_SERVICING_CORR in network profiles CSV")
	}

	gates := conjunction.EvaluateScreeningGates(results)
	if len(gates) != config.NumEncProfiles {
		t.Fatalf("expected %d screening gates, got %d", config.NumEncProfiles, len(gates))
	}
	for _, g := range gates {
		if g.GatePassRatioFp != config.FpScale {
			t.Fatalf("gate %s did not pass 100%% all-pairs: %d", g.EncCode, g.GatePassRatioFp)
		}
	}

	tradeoffs := policy.AnalyzePolicyTradeoffs(results)
	if len(tradeoffs) != config.NumCoordPolicies {
		t.Fatalf("expected %d policy tradeoffs, got %d", config.NumCoordPolicies, len(tradeoffs))
	}
	paretoCount := 0
	for _, tr := range tradeoffs {
		if tr.ParetoOptimal {
			paretoCount++
		}
	}
	if paretoCount == 0 {
		t.Fatalf("expected at least 1 Pareto-optimal coordination policy")
	}

	bulletins := ephemeris.GenerateSampleBulletins(&reg, 128)
	if len(bulletins) != config.NumEcosystems {
		t.Fatalf("expected 12 ephemeris bulletins, got %d", len(bulletins))
	}

	rep := audit.RunStructuralAudit()
	if !rep.AllMatricesValid {
		t.Fatalf("structural audit failed: %s", rep.FirstViolationReason)
	}
}

func TestOrbitFixturesStatsAndSvgValidation(t *testing.T) {
	fixtures := orbit.VerifyOrbitFixtures()
	if len(fixtures) != 5 {
		t.Fatalf("expected 5 orbit fixtures, got %d", len(fixtures))
	}
	for _, fx := range fixtures {
		if !fx.Passed {
			t.Fatalf("orbit fixture %s failed: obs=%.4f exp=%.4f", fx.FixtureID, fx.ObservedDist, fx.ExpectedDist)
		}
	}

	vals := []float64{10, 20, 30, 40, 50}
	sm := stats.ComputeSummary(vals)
	if sm.Mean != 30 || sm.Median != 30 || sm.MinVal != 10 || sm.MaxVal != 50 {
		t.Fatalf("unexpected summary stats: %+v", sm)
	}

	chart := svg.RenderBarSVG("Test Bar", "Sub", "Metric", []svg.BarItem{
		{Label: "A", Value: 1.5, Color: "#2563eb"},
		{Label: "B", Value: 2.5, Color: "#16a34a"},
	})
	if len(chart) == 0 || len(chart) > 15360 || !strings.Contains(chart, "<svg") {
		t.Fatalf("invalid SVG output length=%d", len(chart))
	}

	if rng.HexU64(0x1234) != "0000000000001234" {
		t.Fatalf("HexU64 mismatch")
	}
}
