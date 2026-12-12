package beta

import (
	"fmt"
	"mesta/internal/rng"
)

// Prior represents a Beta(A, B) prior distribution on a Bernoulli arm's success probability.
type Prior struct {
	Idx  int
	Code string
	A    float64
	B    float64
}

// LockedPriors defines the 6 Beta priors in canonical order.
var LockedPriors = [6]Prior{
	{Idx: 0, Code: "B11", A: 1, B: 1},
	{Idx: 1, Code: "B21", A: 2, B: 1},
	{Idx: 2, Code: "B12", A: 1, B: 2},
	{Idx: 3, Code: "B22", A: 2, B: 2},
	{Idx: 4, Code: "B13", A: 1, B: 3},
	{Idx: 5, Code: "B31", A: 3, B: 1},
}

// PosteriorMean returns E[theta | a, b, s, f] = (a + s) / (a + b + s + f).
func PosteriorMean(a, b float64, s, f int) float64 {
	num := a + float64(s)
	den := a + b + float64(s+f)
	return num / den
}

// PosteriorParams returns the updated Beta parameters (a+s, b+f).
func PosteriorParams(a, b float64, s, f int) (float64, float64) {
	return a + float64(s), b + float64(f)
}

// SampleIntBeta draws Beta(aInt, bInt) for positive integers using sum of Exp(1) variates.
func SampleIntBeta(aInt, bInt int, r *rng.Xoshiro256PP) float64 {
	var sa, sb float64
	for i := 0; i < aInt; i++ {
		sa += r.Exp1()
	}
	for j := 0; j < bInt; j++ {
		sb += r.Exp1()
	}
	return sa / (sa + sb)
}

// String returns a human-readable label for a Prior.
func (p Prior) String() string {
	return fmt.Sprintf("Beta(%.0f,%.0f)", p.A, p.B)
}
