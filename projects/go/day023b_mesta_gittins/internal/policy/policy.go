package policy

import (
	"mesta/internal/beta"
	"mesta/internal/twoarm"
)

// DecisionSummary summarizes first-pull decisions and tie-breaking consistency.
type DecisionSummary struct {
	PullGi     int
	PullGr     int
	Arm1Mean   float64
	Arm2Mean   float64
	Arm1Index  float64
	Arm2Index  float64
}

// DecideFirstPull returns the deterministic Gittins and greedy arm selection at root state (0,0,0,0).
func DecideFirstPull(p1, p2 beta.Prior, nu1Root, nu2Root float64) DecisionSummary {
	m1 := beta.PosteriorMean(p1.A, p1.B, 0, 0)
	m2 := beta.PosteriorMean(p2.A, p2.B, 0, 0)
	gi := 0
	if nu2Root > nu1Root+twoarm.TieTol {
		gi = 1
	}
	gr := 0
	if m2 > m1+twoarm.TieTol {
		gr = 1
	}
	return DecisionSummary{
		PullGi:    gi,
		PullGr:    gr,
		Arm1Mean:  m1,
		Arm2Mean:  m2,
		Arm1Index: nu1Root,
		Arm2Index: nu2Root,
	}
}
