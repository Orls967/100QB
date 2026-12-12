package entropic

import (
	"math"
	"wuxing/internal/quad"
)

// Eval computes stable log-sum-exp entropic risk rho_theta(L), mean_loss, tilted_mean E_{Q*}[L],
// and returns (rho, meanLoss, tiltedMean, hasNaN).
func Eval(m quad.DiscreteMeasure, theta float64) (rho, meanLoss, tiltedMean float64, hasNaN bool) {
	n := len(m.X)
	if n == 0 || len(m.W) != n {
		return math.NaN(), math.NaN(), math.NaN(), true
	}

	// Find max(theta * x_i) among positive-weight atoms
	mStar := math.Inf(-1)
	for i := 0; i < n; i++ {
		if m.W[i] < 0 || math.IsNaN(m.W[i]) || math.IsNaN(m.X[i]) {
			return math.NaN(), math.NaN(), math.NaN(), true
		}
		meanLoss += m.W[i] * m.X[i]
		if m.W[i] > 0 {
			tx := theta * m.X[i]
			if tx > mStar {
				mStar = tx
			}
		}
	}

	sumExp := 0.0
	numTilted := 0.0
	for i := 0; i < n; i++ {
		if m.W[i] == 0.0 {
			continue
		}
		wExp := m.W[i] * math.Exp(theta*m.X[i]-mStar)
		sumExp += wExp
		numTilted += wExp * m.X[i]
	}
	if sumExp <= 0.0 || math.IsNaN(sumExp) || math.IsInf(sumExp, 0) {
		return math.NaN(), meanLoss, math.NaN(), true
	}

	rho = (mStar + math.Log(sumExp)) / theta
	tiltedMean = numTilted / sumExp
	if math.IsNaN(rho) || math.IsInf(rho, 0) || math.IsNaN(tiltedMean) {
		return rho, meanLoss, tiltedMean, true
	}
	return rho, meanLoss, tiltedMean, false
}

// EvalNaive computes direct (non-shifted) (1/theta)*ln(sum w_i exp(theta*x_i)) for Anchor A2.
func EvalNaive(m quad.DiscreteMeasure, theta float64) float64 {
	sum := 0.0
	for i := range m.X {
		sum += m.W[i] * math.Exp(theta*m.X[i])
	}
	return math.Log(sum) / theta
}
