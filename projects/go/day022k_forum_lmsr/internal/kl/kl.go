package kl

import (
	"forum/internal/special"
	"math"
)

// Divergence computes KL(p || q) = sum_i p_i * ln(p_i / q_i).
func Divergence(p, q []float64) float64 {
	sum := 0.0
	for i := range p {
		pi := p[i]
		if pi > 0 {
			sum += pi * math.Log(pi/q[i])
		}
	}
	return sum
}

// ExpectedKLDirichlet computes exact E[b * KL(p || p0)] for p ~ Dirichlet(alpha * 1):
// b * [psi(alpha + 1) - psi(n*alpha + 1) - (1/n) * sum_i ln(p0_i)].
// For uniform p0_i = 1/n, this reduces identically to b * [ln(n) + psi(alpha+1) - psi(n*alpha+1)].
func ExpectedKLDirichlet(alpha, b float64, p0 []float64) float64 {
	n := len(p0)
	sumLogP0 := 0.0
	for _, v := range p0 {
		sumLogP0 += math.Log(v)
	}
	meanNegLogP0 := -sumLogP0 / float64(n)
	return b * (meanNegLogP0 + special.Digamma(alpha+1.0) - special.Digamma(float64(n)*alpha+1.0))
}

// ExpectedLossUnderP computes E_p[loss] = sum_i p_i * loss_i.
func ExpectedLossUnderP(p, loss []float64) float64 {
	sum := 0.0
	for i := range p {
		sum += p[i] * loss[i]
	}
	return sum
}
