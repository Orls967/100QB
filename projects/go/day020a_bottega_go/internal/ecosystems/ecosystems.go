package ecosystems

import (
	"fmt"
	"math"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
)

// EcoProfile defines domain-specific parameters, benchmarks, and fixtures for each of the 30 ecosystems.
type EcoProfile struct {
	ID                int
	Name              string
	ClusterID         int
	Goal              string
	PrimaryMetric     string
	BenchmarkTarget   float64
	ArrivalRate       float64
	SkillThreshold    float64
	DropoutAlpha      float64
	DropoutBeta       float64
	TurnoverWeibullK  float64
	TurnoverScale     float64
	MentorShareWeight float64
}

// EcoBenchmark holds evaluated control benchmark outputs per ecosystem.
type EcoBenchmark struct {
	EcoID             int
	Name              string
	ControlScore      float64
	CapacityIndex     float64
	ExpectedPlacement float64
}

// Profiles returns the 30 distinct synthetic ecosystem profiles.
func Profiles(reg *registry.Registry) [registry.NumEcosystems]EcoProfile {
	var out [registry.NumEcosystems]EcoProfile
	goals := [5]string{
		"maximize_certified_seat_placement",
		"minimize_mentor_overload_and_backlog",
		"stabilize_applicant_intake_and_stipends",
		"reduce_matching_wait_and_queue_dropouts",
		"contain_turnover_and_idle_mentor_loss",
	}
	metrics := [5]string{
		"placed_apprentice_unit",
		"certified_skill_unit",
		"dropped_apprentice_unit",
		"placement_wait_tick",
		"turnover_lost_skill_unit",
	}

	for e := 0; e < registry.NumEcosystems; e++ {
		meta := reg.Ecosystems[e]
		cat := int(meta.Category)
		out[e] = EcoProfile{
			ID:                e,
			Name:              meta.Name,
			ClusterID:         meta.ClusterID,
			Goal:              goals[cat],
			PrimaryMetric:     metrics[(e+cat)%5],
			BenchmarkTarget:   12.0 + 1.15*float64(e) + 0.45*float64(meta.ClusterID),
			ArrivalRate:       3.2 + 0.18*float64(e%9) + 0.25*float64(meta.ClusterID%4),
			SkillThreshold:    18.0 + 0.65*float64(e%7) + 0.50*float64(cat),
			DropoutAlpha:      1.35 + 0.08*float64(e%6),
			DropoutBeta:       5.20 + 0.25*float64((e+2)%7),
			TurnoverWeibullK:  1.25 + 0.06*float64(e%5),
			TurnoverScale:     140.0 + 7.5*float64(e%10),
			MentorShareWeight: 0.75 + 0.04*float64(e%8),
		}
	}
	return out
}

// EvaluateEcosystemBenchmarks computes a substantive control benchmark score for each ecosystem.
func EvaluateEcosystemBenchmarks(reg *registry.Registry) [registry.NumEcosystems]EcoBenchmark {
	profs := Profiles(reg)
	var out [registry.NumEcosystems]EcoBenchmark
	for e := 0; e < registry.NumEcosystems; e++ {
		p := profs[e]
		meta := reg.Ecosystems[e]
		capIdx := float64(meta.BaseSeats)*0.55 + float64(meta.BaseHours)*0.32
		dropProb := p.DropoutAlpha / (p.DropoutAlpha + p.DropoutBeta)
		expPlace := p.ArrivalRate * (1.0 - dropProb) * (capIdx / (capIdx + p.SkillThreshold))
		score := expPlace*10.0 + p.BenchmarkTarget*0.35 + meta.WageIndex*4.5
		out[e] = EcoBenchmark{
			EcoID:             e,
			Name:              meta.Name,
			ControlScore:      math.Round(score*10000.0) / 10000.0,
			CapacityIndex:     capIdx,
			ExpectedPlacement: expPlace,
		}
	}
	return out
}

// VerifyEcosystemDistinctness confirms all 30 ecosystems produce distinct control benchmarks.
func VerifyEcosystemDistinctness(benches []EcoBenchmark) (int, error) {
	if len(benches) != registry.NumEcosystems {
		return 0, fmt.Errorf("expected %d benchmarks, got %d", registry.NumEcosystems, len(benches))
	}
	seen := make(map[int64]bool, len(benches))
	for _, b := range benches {
		key := int64(math.Round(b.ControlScore * 1000.0))
		seen[key] = true
	}
	if len(seen) < registry.NumEcosystems {
		return len(seen), fmt.Errorf("only %d distinct ecosystem benchmarks out of %d", len(seen), registry.NumEcosystems)
	}
	return len(seen), nil
}

// VerifyAllEcosystemFixtures checks that every ecosystem fixture satisfies finite bounds.
func VerifyAllEcosystemFixtures(reg *registry.Registry) (int, error) {
	profs := Profiles(reg)
	passed := 0
	for e := 0; e < registry.NumEcosystems; e++ {
		p := profs[e]
		if p.ArrivalRate <= 0 || p.SkillThreshold <= 0 || p.TurnoverScale <= 0 {
			return passed, fmt.Errorf("invalid fixture parameters for eco %d (%s)", e, p.Name)
		}
		if p.DropoutAlpha <= 0 || p.DropoutBeta <= 0 {
			return passed, fmt.Errorf("invalid beta dropout parameters for eco %d", e)
		}
		passed++
	}
	return passed, nil
}
