package selftest

import (
	"fmt"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/registry"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/rng"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type Outcome struct {
	AllOK           bool
	RngRefU64       uint64
	ObservedPairs   int
	MissingPairs    int
	SelfPairs       int
	ZeroCtrlFpRate  int64
	ZeroCtrlCalibEr int64
}

func RunSelftest() (Outcome, error) {
	var out Outcome
	prng := rng.NewSplitMix64(0x11B02026)
	for i := 0; i < 8; i++ {
		out.RngRefU64 = prng.NextU64()
	}

	reg := &registry.CanonicalRegistry
	if err := reg.Validate(); err != nil {
		return out, err
	}

	var scratch sim.SimScratch
	zeroP := sim.ScenarioParams{
		ScNum: 0, ScenarioID: "selftest_zero",
		Challenge: 0, NoiseRegime: 0, FundingDist: 2,
		ReviewerLoad: 1, DataPolicy: 2, ReplBudget: 1, CoordIncent: 2,
		Seed: 0x11B0,
	}
	zr := sim.SimulateScenario(zeroP, reg, &scratch, nil)
	out.ObservedPairs = zr.ObservedPairs
	out.MissingPairs = zr.MissingPairs
	out.SelfPairs = zr.SelfPairs
	out.ZeroCtrlFpRate = zr.FalsePositiveFp
	out.ZeroCtrlCalibEr = zr.E0CalibErrorFp

	if zr.ObservedPairs != config.DirectedPairs || zr.MissingPairs != 0 || zr.SelfPairs != 0 {
		return out, fmt.Errorf("all-pairs check failed: obs=%d miss=%d self=%d", zr.ObservedPairs, zr.MissingPairs, zr.SelfPairs)
	}
	if zr.FalsePositiveFp != 0 || zr.E0CalibErrorFp != 0 {
		return out, fmt.Errorf("zero-noise control failed: fp=%d calib=%d", zr.FalsePositiveFp, zr.E0CalibErrorFp)
	}

	actP := sim.ScenarioParams{
		ScNum: 1, ScenarioID: "selftest_act",
		Challenge: 3, NoiseRegime: 2, FundingDist: 2,
		ReviewerLoad: 1, DataPolicy: 2, ReplBudget: 1, CoordIncent: 2,
		Seed: 0x22B0,
	}
	r1 := sim.SimulateScenario(actP, reg, &scratch, nil)
	r2 := sim.SimulateScenario(actP, reg, &scratch, nil)
	if r1.InteractionDigest != r2.InteractionDigest || r1.ObservedPairs != config.DirectedPairs {
		return out, fmt.Errorf("determinism or all-pairs check failed on active scenario")
	}

	out.AllOK = true
	return out, nil
}
