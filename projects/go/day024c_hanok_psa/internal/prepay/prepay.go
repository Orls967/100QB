package prepay

import "math"

// Model enumerates Layer B prepayment models locked in SPEC.md.
type Model string

const (
	// M0 is the rate-insensitive placebo prepayment model (100 PSA baseline).
	M0 Model = "M0"
	// M1 is the interest-rate-sensitive S-curve refinancing model.
	M1 Model = "M1"
	// M2 adds balance-ratio burnout attenuation to the M1 refinancing component.
	M2 Model = "M2"
)

const (
	// MaxCPR caps monthly annualized prepayment rate for M1 and M2.
	MaxCPR = 0.99
	// RefiScale is the S-curve refinancing amplitude (55% CPR).
	RefiScale = 0.55
	// RefiSlope is the arctan responsiveness slope (400).
	RefiSlope = 400.0
	// RefiThreshold is the 50 bp refinancing threshold offset.
	RefiThreshold = 0.005
)

// CPRBaseline computes the M0 baseline CPR = 0.06 * min(monthAge/30, 1).
func CPRBaseline(monthAge int) float64 {
	ramp := float64(monthAge) / 30.0
	if ramp > 1.0 {
		ramp = 1.0
	}
	return 0.06 * ramp
}

// CPR evaluates annualized conditional prepayment rate for model M0, M1, or M2.
// monthAge is 1-based (1..360), c is gross WAC, mPrev is m(t_{i-1}), and balRatio is B_{i-1}/B_{i-1}^{sched}.
func CPR(model Model, monthAge int, c, mPrev, balRatio float64) float64 {
	base := CPRBaseline(monthAge)
	if model == M0 {
		return base
	}
	refi := RefiScale * (0.5 + math.Atan(RefiSlope*(c-mPrev-RefiThreshold))/math.Pi)
	if model == M2 {
		refi *= balRatio
	}
	cpr := base + refi
	if cpr > MaxCPR {
		cpr = MaxCPR
	}
	if cpr < 0.0 {
		cpr = 0.0
	}
	return cpr
}

// SMMFromCPR converts annualized CPR in [0, 1) to single monthly mortality SMM = 1 - (1 - CPR)^(1/12).
func SMMFromCPR(cpr float64) float64 {
	if cpr <= 0.0 {
		return 0.0
	}
	if cpr >= 1.0 {
		return 1.0
	}
	return 1.0 - math.Pow(1.0-cpr, 1.0/12.0)
}
