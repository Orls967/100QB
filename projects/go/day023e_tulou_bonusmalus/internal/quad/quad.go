package quad

import (
	"math"
	"tulou/internal/gammafn"
)

// NumSimpsonNodes is the locked 2,001-node composite Simpson grid.
const NumSimpsonNodes = 2001

// Rule holds precomputed quadrature nodes lambda_j and composite Simpson-Gamma weights w_j.
type Rule struct {
	A         float64
	M         float64
	LambdaMax float64
	Lambdas   []float64
	Weights   []float64
}

// BuildGammaSimpsonRule constructs a 2,001-node composite Simpson rule on u = sqrt(lambda) in [0, sqrt(lambda_max)],
// where lambda_max is the 1 - 1e-12 Gamma(a, mean=m) quantile. Using u = sqrt(lambda) (dlambda = 2u du)
// removes the integrable lambda^(-1/2) singularity at lambda=0 for a = 0.5.
func BuildGammaSimpsonRule(a, m float64) Rule {
	lambdaMax := gammafn.GammaQuantile(a, m, 1.0-1e-12)
	uMax := math.Sqrt(lambdaMax)
	n := NumSimpsonNodes
	h := uMax / float64(n-1)
	beta := a / m
	logNorm := a*math.Log(beta) - gammafn.LogGamma(a)

	lambdas := make([]float64, n)
	weights := make([]float64, n)
	for j := 0; j < n; j++ {
		u := float64(j) * h
		lam := u * u
		lambdas[j] = lam

		var simp float64
		if j == 0 || j == n-1 {
			simp = 1.0
		} else if j%2 == 1 {
			simp = 4.0
		} else {
			simp = 2.0
		}
		simpWeight := simp * (h / 3.0)

		var densityJacobian float64
		if j == 0 {
			if math.Abs(2.0*a-1.0) < 1e-12 {
				densityJacobian = 2.0 * math.Exp(logNorm)
			} else {
				densityJacobian = 0.0
			}
		} else {
			logVal := math.Log(2.0) + (2.0*a-1.0)*math.Log(u) + logNorm - beta*lam
			densityJacobian = math.Exp(logVal)
		}
		weights[j] = simpWeight * densityJacobian
	}

	return Rule{
		A:         a,
		M:         m,
		LambdaMax: lambdaMax,
		Lambdas:   lambdas,
		Weights:   weights,
	}
}
