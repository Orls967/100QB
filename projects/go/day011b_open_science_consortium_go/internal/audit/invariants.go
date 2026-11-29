package audit

import (
	"fmt"

	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/config"
	"github.com/Orls967/100QB/go/day011b_open_science_consortium_go/internal/sim"
)

type ScenarioInvariantReport struct {
	CheckedScenarios int
	PairViolations   int
	BoundsViolations int
	AllPassed        bool
	FirstError       string
}

func VerifyScenarioInvariants(results []sim.ScenarioResult) ScenarioInvariantReport {
	var rep ScenarioInvariantReport
	for i := range results {
		r := &results[i]
		rep.CheckedScenarios++
		if r.ExpectedPairs != config.DirectedPairs ||
			r.ObservedPairs != config.DirectedPairs ||
			r.MissingPairs != 0 ||
			r.SelfPairs != 0 {
			rep.PairViolations++
			if rep.FirstError == "" {
				rep.FirstError = fmt.Sprintf("pair violation at %s", r.ScenarioID)
			}
		}
		if r.RepeatabilityFp < 0 || r.RepeatabilityFp > config.FpScale ||
			r.FalsePositiveFp < 0 || r.FalsePositiveFp > config.FpScale ||
			r.E0CalibErrorFp < 0 || r.E0CalibErrorFp > config.FpScale {
			rep.BoundsViolations++
			if rep.FirstError == "" {
				rep.FirstError = fmt.Sprintf("bounds violation at %s", r.ScenarioID)
			}
		}
	}
	rep.AllPassed = rep.PairViolations == 0 && rep.BoundsViolations == 0
	return rep
}
