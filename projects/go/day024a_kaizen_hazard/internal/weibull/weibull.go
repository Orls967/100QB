package weibull

import (
	"day024a_kaizen_hazard/internal/rng"
	"math"
)

// Sample draws T ~ Weibull(shape k, rate 1) using inverse transform.
func Sample(r *rng.Xoshiro256PP, k float64) float64 {
	u := r.UnitOpen()
	return math.Pow(-math.Log(u), 1.0/k)
}

// Survival returns the true Weibull(shape k, rate 1) survival probability exp(-t^k).
func Survival(t, k float64) float64 {
	if t <= 0 {
		return 1.0
	}
	return math.Exp(-math.Pow(t, k))
}

// Mean returns E[T] = Gamma(1 + 1/k) for Weibull(shape k, rate 1).
func Mean(k float64) float64 {
	return rng.GammaLanczos(1.0 + 1.0/k)
}
