package selftest

import (
	"fmt"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/orbit"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rng"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/sim"
)

type Outcome struct {
	AllOK            bool
	RngRefU64        uint64
	ObservedPairs    int
	MissingPairs     int
	SelfPairs        int
	ZeroCtrlManeuver int
}

func RunSelftest() (Outcome, error) {
	var out Outcome
	prng := rng.NewSplitMix64(0x11C02026)
	for i := 0; i < 8; i++ {
		out.RngRefU64 = prng.NextU64()
	}

	reg := &registry.CanonicalRegistry
	if err := reg.Validate(); err != nil {
		return out, err
	}

	for _, f := range orbit.VerifyOrbitFixtures() {
		if !f.Passed {
			return out, fmt.Errorf("orbit fixture failed: %s", f.FixtureID)
		}
	}

	var scratch sim.SimScratch
	zeroP := sim.ScenarioParams{
		ScNum: 0, ScenarioID: "selftest_zero",
		EncProfile: 0, WeatherReg: 0, UncertLevel: 0, FuelBudget: 1, CoordPolicy: 2, TrafficMix: 0, Seed: 0x11C0,
	}
	zr := sim.SimulateScenario(zeroP, reg, &scratch, nil)
	out.ObservedPairs = zr.ObservedPairs
	out.MissingPairs = zr.MissingPairs
	out.SelfPairs = zr.SelfPairs
	out.ZeroCtrlManeuver = zr.ManeuversDone

	if zr.ObservedPairs != config.DirectedPairs || zr.MissingPairs != 0 || zr.SelfPairs != 0 {
		return out, fmt.Errorf("all-pairs check failed: obs=%d miss=%d self=%d", zr.ObservedPairs, zr.MissingPairs, zr.SelfPairs)
	}
	if zr.ManeuversDone != 0 || zr.FuelUsedFp != 0 {
		return out, fmt.Errorf("zero-maneuver control failed: man=%d fuel=%d", zr.ManeuversDone, zr.FuelUsedFp)
	}

	actP := sim.ScenarioParams{
		ScNum: 1, ScenarioID: "selftest_act",
		EncProfile: 3, WeatherReg: 2, UncertLevel: 1, FuelBudget: 2, CoordPolicy: 2, TrafficMix: 5, Seed: 0x22C0,
	}
	r1 := sim.SimulateScenario(actP, reg, &scratch, nil)
	r2 := sim.SimulateScenario(actP, reg, &scratch, nil)
	if r1.InteractionDigest != r2.InteractionDigest || r1.ObservedPairs != config.DirectedPairs {
		return out, fmt.Errorf("determinism or all-pairs check failed on active scenario")
	}

	out.AllOK = true
	return out, nil
}
