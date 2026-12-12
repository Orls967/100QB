package additive

import (
	"math"
	"wuxing/internal/dist"
	"wuxing/internal/entropic"
	"wuxing/internal/quad"
)

// ConvNodes is the Simpson resolution for independent 2D convolution L1 + L2.
const ConvNodes = 401

// EvalPairConvolution computes rho_theta(L1 + L2) via numerical 2D product-measure convolution
// and compares against rho_theta(L1) + rho_theta(L2) computed on full 4,001-node grids.
func EvalPairConvolution(s1, s2 dist.Spec, theta float64) (rhoSum, rho1, rho2, addErr float64, hasNaN bool) {
	m1Full, _ := quad.BuildMeasure(s1, theta, quad.NumSimpsonNodes)
	m2Full, _ := quad.BuildMeasure(s2, theta, quad.NumSimpsonNodes)
	r1, _, _, nan1 := entropic.Eval(m1Full, theta)
	r2, _, _, nan2 := entropic.Eval(m2Full, theta)

	m1Conv, _ := quad.BuildMeasure(s1, theta, ConvNodes)
	m2Conv, _ := quad.BuildMeasure(s2, theta, ConvNodes)

	// Log-sum-exp over product measure (x_i + y_j, w_i * v_j)
	mStar := math.Inf(-1)
	for i := range m1Conv.X {
		if m1Conv.W[i] <= 0 {
			continue
		}
		for j := range m2Conv.X {
			if m2Conv.W[j] <= 0 {
				continue
			}
			tx := theta * (m1Conv.X[i] + m2Conv.X[j])
			if tx > mStar {
				mStar = tx
			}
		}
	}
	sumExp := 0.0
	for i := range m1Conv.X {
		wi := m1Conv.W[i]
		if wi <= 0 {
			continue
		}
		xi := m1Conv.X[i]
		for j := range m2Conv.X {
			wj := m2Conv.W[j]
			if wj <= 0 {
				continue
			}
			sumExp += wi * wj * math.Exp(theta*(xi+m2Conv.X[j])-mStar)
		}
	}
	rhoSum = (mStar + math.Log(sumExp)) / theta
	addErr = math.Abs(rhoSum - (r1 + r2))
	hasNaN = nan1 || nan2 || math.IsNaN(rhoSum) || math.IsInf(rhoSum, 0)
	return rhoSum, r1, r2, addErr, hasNaN
}
