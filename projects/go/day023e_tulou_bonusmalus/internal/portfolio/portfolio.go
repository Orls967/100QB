package portfolio

import (
	"math"
	"tulou/internal/bms"
	"tulou/internal/quad"
	"tulou/internal/stationary"
)

// RelativitiesSlope defines linear commercial scale rho_c = 1 + 0.15 * c for Loimaranta efficiency.
const RelativitiesSlope = 0.15

// Result holds portfolio class shares p_c, optimal relativities r_c = E[lambda | c],
// financial balance error, and explained variance R^2.
type Result struct {
	PC         []float64
	RC         []float64
	BalanceErr float64
	R2         float64
	VarLambda  float64
	VarRC      float64
	ExpSqDiff  float64
}

// EvalLoimarantaEta computes eta(lambda) = d ln E_pi[rho] / d ln lambda via central difference in ln(lambda)
// with step h, where rho_c = 1 + 0.15*c.
func EvalLoimarantaEta(lambda float64, S, k int, h float64, bSc *bms.Scratch, stSc *stationary.Scratch, piBuf []float64) (float64, bool) {
	dim := S + 1
	lnLam := math.Log(lambda)
	evalMeanRho := func(lam float64) (float64, bool) {
		bms.BuildTransitionMatrix(lam, S, k, bSc)
		if !stationary.SolveGauss(bSc.P, S, piBuf, stSc) {
			return math.NaN(), false
		}
		mean := 0.0
		for c := 0; c < dim; c++ {
			rho := 1.0 + RelativitiesSlope*float64(c)
			mean += piBuf[c] * rho
		}
		return math.Log(mean), true
	}

	fPlus, ok1 := evalMeanRho(math.Exp(lnLam + h))
	fMinus, ok2 := evalMeanRho(math.Exp(lnLam - h))
	if !ok1 || !ok2 {
		return math.NaN(), false
	}
	return (fPlus - fMinus) / (2.0 * h), true
}

// Evaluate integrates stationary distributions over a precomputed Gamma-Simpson quadrature rule.
func Evaluate(rule quad.Rule, S, k int, bSc *bms.Scratch, stSc *stationary.Scratch, piBuf []float64) (Result, bool) {
	dim := S + 1
	pc := make([]float64, dim)
	num := make([]float64, dim)

	for j, lam := range rule.Lambdas {
		w := rule.Weights[j]
		if w == 0.0 {
			continue
		}
		bms.BuildTransitionMatrix(lam, S, k, bSc)
		if !stationary.SolveGauss(bSc.P, S, piBuf, stSc) {
			return Result{}, false
		}
		for c := 0; c < dim; c++ {
			contrib := w * piBuf[c]
			pc[c] += contrib
			num[c] += contrib * lam
		}
	}

	rc := make([]float64, dim)
	sumPR := 0.0
	varRC := 0.0
	sumPR2 := 0.0
	for c := 0; c < dim; c++ {
		if pc[c] > 1e-18 {
			rc[c] = num[c] / pc[c]
		} else {
			rc[c] = 0.0
		}
		sumPR += pc[c] * rc[c]
		diff := rc[c] - rule.M
		varRC += pc[c] * diff * diff
		sumPR2 += pc[c] * rc[c] * rc[c]
	}

	varLam := (rule.M * rule.M) / rule.A
	r2 := varRC / varLam
	expLambda2 := varLam + rule.M*rule.M
	mseDirect := expLambda2 - sumPR2
	mseFormula := varLam * (1.0 - r2)

	return Result{
		PC:         pc,
		RC:         rc,
		BalanceErr: math.Abs(sumPR - rule.M),
		R2:         r2,
		VarLambda:  varLam,
		VarRC:      varRC,
		ExpSqDiff:  math.Abs(mseDirect - mseFormula),
	}, true
}
