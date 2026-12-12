package cvar

import (
	"math"
	"wuxing/internal/quad"
	"wuxing/internal/rng"
)

// GaussianClosedForm computes exact CVaR_alpha = sigma * phi(z_alpha) / (1 - alpha) for N(0, sigma^2).
func GaussianClosedForm(sigma, alpha float64) float64 {
	z := rng.InvNormCDF(alpha)
	phi := math.Exp(-0.5*z*z) / math.Sqrt(2.0*math.Pi)
	return sigma * phi / (1.0 - alpha)
}

// NumericalFromSorted computes CVaR_alpha(L) from an already-sorted DiscreteMeasure
// with boundary mass interpolation.
func NumericalFromSorted(m quad.DiscreteMeasure, alpha float64) float64 {
	tailMass := 1.0 - alpha
	cum := 0.0
	var tailSum float64
	for i := len(m.X) - 1; i >= 0; i-- {
		w := m.W[i]
		if w <= 0 {
			continue
		}
		if cum+w < tailMass {
			tailSum += w * m.X[i]
			cum += w
		} else {
			rem := tailMass - cum
			tailSum += rem * m.X[i]
			break
		}
	}
	return tailSum / tailMass
}

// SolveGaussianThetaStar finds theta* where rho_theta(N(0, sigma^2)) = CVaR_alpha via bisection.
func SolveGaussianThetaStar(sigma, alpha float64) (thetaStarBisect, thetaStarClosed, cvarVal float64) {
	cvarVal = GaussianClosedForm(sigma, alpha)
	thetaStarClosed = 2.0 * cvarVal / (sigma * sigma)
	lo := 0.01
	hi := thetaStarClosed * 2.0
	if hi < 10.0 {
		hi = 10.0
	}
	for iter := 0; iter < 80; iter++ {
		mid := 0.5 * (lo + hi)
		rhoMid := 0.5 * mid * sigma * sigma
		if rhoMid < cvarVal {
			lo = mid
		} else {
			hi = mid
		}
	}
	thetaStarBisect = 0.5 * (lo + hi)
	return thetaStarBisect, thetaStarClosed, cvarVal
}
