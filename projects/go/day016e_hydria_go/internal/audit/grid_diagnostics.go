package audit

import (
	"math"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/model"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/resource"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/stats"
)

// GridCoverageSummary summarizes factorial grid factor coverage and non-monotonicity.
type GridCoverageSummary struct {
	TotalScenarios      int
	DisruptionCount     int
	TidalRegimeCount    int
	WaveRegimeCount     int
	CapacityLevelCount  int
	RuleCount           int
	PolicyCount         int
	NonMonotonicPolicies int
	POL8DominatesAll    bool
}

// EvaluateGridCoverage verifies factorial dimensions and checks that POL_8 does not dominate all metrics.
func EvaluateGridCoverage(crn *stats.CRNSummary) GridCoverageSummary {
	sum := GridCoverageSummary{
		TotalScenarios:     scenarios.TotalScenarios,
		DisruptionCount:    len(resource.Disruptions),
		TidalRegimeCount:   len(resource.TidalRegimes),
		WaveRegimeCount:    len(resource.WaveRegimes),
		CapacityLevelCount: len(model.CapacityLevels),
		RuleCount:          len(model.RuleNames),
		PolicyCount:        len(model.Policies),
	}

	ctrl := crn.Policies[0]
	for p := 1; p < 9; p++ {
		cur := crn.Policies[p]
		improved := cur.MeanExport > ctrl.MeanExport+100.0 ||
			cur.MeanOutageTick < ctrl.MeanOutageTick-1.0 ||
			cur.MeanRampP95 < ctrl.MeanRampP95-0.5 ||
			cur.MeanCurtailed < ctrl.MeanCurtailed-50.0
		worsened := cur.MeanExport < ctrl.MeanExport-100.0 ||
			cur.MeanConvLoss > ctrl.MeanConvLoss+50.0 ||
			cur.MeanCurtailed > ctrl.MeanCurtailed+50.0 ||
			cur.MeanRampP95 > ctrl.MeanRampP95+0.5
		if improved && worsened {
			sum.NonMonotonicPolicies++
		}
	}

	pol8 := crn.Policies[8]
	dominatesAll := true
	for p := 0; p < 8; p++ {
		other := crn.Policies[p]
		if other.MeanExport > pol8.MeanExport ||
			other.MeanOutageTick < pol8.MeanOutageTick ||
			other.MeanRampP95 < pol8.MeanRampP95 ||
			other.MeanConvLoss < pol8.MeanConvLoss {
			dominatesAll = false
			break
		}
	}
	sum.POL8DominatesAll = dominatesAll
	return sum
}

// VerifyResourceCycleDiversity checks that all 9 tidal and 5 wave regimes have distinct parameters.
func VerifyResourceCycleDiversity() bool {
	seenT := make(map[float64]struct{}, len(resource.TidalRegimes))
	for _, t := range resource.TidalRegimes {
		key := t.PhaseOffset*100.0 + t.SlackRatio*10.0 + t.SpringAmp + t.WindowWidth
		if math.IsNaN(key) {
			return false
		}
		seenT[key] = struct{}{}
	}
	seenW := make(map[float64]struct{}, len(resource.WaveRegimes))
	for _, w := range resource.WaveRegimes {
		key := w.WeibullShape*100.0 + w.WeibullScale*10.0 + w.BurstProb
		if math.IsNaN(key) {
			return false
		}
		seenW[key] = struct{}{}
	}
	return len(seenT) == len(resource.TidalRegimes) && len(seenW) == len(resource.WaveRegimes) && registry.NumStages == 165
}

// VerifyDisruptionAmplitudes checks that slow corrosion/calm disruptions differ from short bursts.
func VerifyDisruptionAmplitudes() bool {
	if len(resource.Disruptions) != 10 {
		return false
	}
	shortBurst := resource.Disruptions[4] // D4_StormWaveBurst (dur=45)
	slowCorr := resource.Disruptions[7]   // D7_CorrosionAcceleration (dur=280)
	if slowCorr.Duration <= shortBurst.Duration*3 {
		return false
	}
	if shortBurst.WaveMult <= slowCorr.WaveMult {
		return false
	}
	if slowCorr.CorrAccelMult <= shortBurst.CorrAccelMult {
		return false
	}
	for _, d := range resource.Disruptions {
		if d.Duration < 0 || d.StartStep < 0 || d.WaveMult <= 0 || d.ExportCapMult <= 0 {
			return false
		}
	}
	return true
}

// VerifyCapacityAndRuleMonotonicity verifies capacity levels increase monotonically and 6 rules exist.
func VerifyCapacityAndRuleMonotonicity() bool {
	if len(model.CapacityLevels) != 4 || len(model.RuleNames) != 6 {
		return false
	}
	for i := 1; i < len(model.CapacityLevels); i++ {
		if model.CapacityLevels[i] <= model.CapacityLevels[i-1] {
			return false
		}
	}
	for _, p := range model.Policies {
		if p.SharedCapCeiling <= 0 || p.MaintCapLimitFrac <= 0 {
			return false
		}
	}
	return true
}
